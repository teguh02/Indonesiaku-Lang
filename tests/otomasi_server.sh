#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Validasi aplikasi nyata: examples/otomasi_server terhadap server FTPS dan
# HTTPS lokal, tanpa internet (docs/RENCANA_FITUR/validasi_aplikasi_nyata.md).
#
# Alur normal (cadangkan saat basis data ditulis, kirim, ambil, pulihkan sama
# persis, jadwal) DAN kegagalannya: disk penuh, proses dimatikan di tengah,
# wadah/catatan/kunci rusak, unduhan dan unggahan putus, dua proses, tautan,
# dan berkas asing di gudang.
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$AKAR" || exit 1
INDK="$AKAR/indk"
[ -x "$INDK" ] || INDK="$AKAR/indk.exe"
OS="$(uname -s)"
case "$OS" in MINGW*|MSYS*|CYGWIN*) OS=Windows ;; esac

# `python3` di Windows bisa berupa pintasan Microsoft Store yang tidak jalan.
PY=""
for p in python3 python; do
    if "$p" -c "import ssl, sqlite3" >/dev/null 2>&1; then PY="$p"; break; fi
done
if [ -z "$PY" ] || ! command -v openssl >/dev/null 2>&1; then
    # Di CI alat ini selalu dipasang; melewati di sana menyembunyikan regresi.
    if [ -n "${CI:-}" ]; then echo "GAGAL: otomasi_server butuh python3 dan openssl"; exit 1; fi
    echo "otomasi_server: DILEWATI (butuh python3 dan openssl)"
    exit 0
fi

TMP="$(mktemp -d)"
[ "$OS" = Windows ] && TMP="$(cygpath -m "$TMP")"
SKRIP="$AKAR/examples/otomasi_server/utama.idk"
BANTU="$AKAR/tests/bantu/otomasi_gudang.idk"
SANDI='S4ndi-R4hasia!'
TOKEN='t0ken-R4hasia'
bersihkan() {
    chmod -R u+rwX "$TMP" 2>/dev/null
    rm -rf "$TMP"
}
trap bersihkan EXIT

periksa() { # nama harap dapat
    if [ "$2" = "$3" ]; then echo "  ok   $1"
    else echo "  GAGAL $1: harap '$2', dapat '$3'"; GAGAL=1; fi
}
memuat() { # nama teks berkas
    if grep -qF -- "$2" "$3"; then echo "  ok   $1"
    else echo "  GAGAL $1: '$2' tidak ada di:"; tail -5 "$3"; GAGAL=1; fi
}

# oto KONFIGURASI PERINTAH... -> $KODE, $KELUAR; stderr ke ./galat dan ./log
oto() {
    local k="$1"; shift
    KELUAR="$("$INDK" "$SKRIP" -k "$k" "$@" 2>galat)"; KODE=$?
    KELUAR="${KELUAR//$'\r'/}"
    cat galat >>log
}
bantu() { INDK_PATH="$AKAR/examples/otomasi_server" "$INDK" "$BANTU" "$@" | tr -d '\r'; }

# konf NAMA_BERKAS GUDANG [baris tambahan] -> konfigurasi dengan sumber data/
konf() {
    cat >"$1" <<TOML
nama = "toko"
gudang = "$2"
berkas_kunci = "toko.kunci"
offset = "+00:00"
[direktori]
data = "data"
[basis_data]
toko = "data/toko.db"
[ulang]
percobaan = 3
jeda = 1
[simpan]
terakhir = ${3:-50}
harian = 0
mingguan = 0
bulanan = 0
TOML
}
jumlah_cad() { find "$1" -maxdepth 1 -name '*.cad' | wc -l | tr -d ' '; }
sisa() { find "$1" -maxdepth 1 -name '.kerja-*' -o -maxdepth 1 -name '.pulih-*' | wc -l | tr -d ' '; }

echo "otomasi_server.sh: validasi aplikasi otomasi server ($OS)"

# Tiap bagian punya direktori, data, kunci, dan gudang sendiri, jadi semuanya
# berjalan bersamaan.
data_uji() {
mkdir -p data/sub/kosong "data/nama ber spasi"
printf 'baris\r\nLF\n' >data/teks.txt
: >data/nol
head -c 300000 /dev/urandom >data/sub/acak.bin
head -c 3000000 /dev/zero >data/sub/berulang.bin
printf 'kopi' >"data/nama ber spasi/☕ é.txt"
"$PY" - <<'PYTHON'
import sqlite3
d = sqlite3.connect("data/toko.db")
d.execute("pragma journal_mode=wal")
d.executescript("create table a(x); create table b(x); insert into a values(0); insert into b values(0);")
d.commit()
PYTHON
konf o.toml gudang
oto o.toml siapkan
periksa "siapkan" 0 "$KODE"
}

# ------------------------------------------------- cadangkan dan pulihkan

bagian_lokal() {
mkdir satuan
periksa "aturan retensi dan format wadah" "lulus" "$(bantu uji satuan 2>&1)"

sed 's/toko.kunci/tidak_ada.kunci/' o.toml >tanpa.toml
oto tanpa.toml cadangkan
periksa "tanpa kunci: kode 2" 2 "$KODE"
mkdir isi_orang; echo penting >isi_orang/penting.txt
konf orang.toml isi_orang
oto orang.toml siapkan
periksa "direktori berisi tidak dijadikan gudang" "1 penting.txt" "$KODE $(ls -A isi_orang)"
cp toko.kunci kunci.awal
oto o.toml siapkan
periksa "siapkan diulang tidak mengganti kunci" "0 sama" "$KODE $(cmp -s toko.kunci kunci.awal && echo sama)"
if [ "$OS" != Windows ]; then
    periksa "izin kunci 0600" "-rw-------" "$(ls -l toko.kunci | cut -c1-10)"
    chmod 644 toko.kunci
    oto o.toml cadangkan
    periksa "kunci yang bisa dibaca orang lain ditolak" 2 "$KODE"
    chmod 600 toko.kunci
fi

salah() { # nama, sed
    konf salah.toml gudang; sed -i.bak "$2" salah.toml
    oto salah.toml cadangkan
    periksa "konfigurasi ditolak: $1" 2 "$KODE"
}
salah "kunci salah ketik" 's/^harian/harain/'
salah "terakhir = 0" 's/^terakhir = .*/terakhir = 0/'
salah "label menjadi jalur" 's/^data = "data"/"..\/x" = "data"/'
salah "gudang di dalam sumber" 's/^gudang = .*/gudang = "data\/gudang"/'
salah "kunci di dalam gudang" 's/^berkas_kunci = .*/berkas_kunci = "gudang\/toko.kunci"/'
mv toko.kunci simpan.kunci
oto o.toml siapkan
periksa "siapkan tidak membuat kunci baru untuk gudang lama" "2 tidak" "$KODE $([ -e toko.kunci ] && echo ada || echo tidak)"
mv simpan.kunci toko.kunci
oto tidak_ada.toml cadangkan
periksa "konfigurasi tidak ada" 2 "$KODE"

# ------------------------------------------- cadangkan saat sedang ditulis

cat >penulis.py <<'PYTHON'
import os, sqlite3
d = sqlite3.connect("data/toko.db", timeout=30)
d.execute("pragma synchronous=off")
while not os.path.exists("berhenti"):
    with d:
        d.execute("update a set x = x + 1")
        d.execute("insert into b values(1)")
PYTHON
mkdir "data/100%+"; printf pajak >"data/100%+/50%25.txt"
if [ "$OS" != Windows ]; then
    # Sah di sini, ditolak modul arsip; satu saja tidak boleh menggagalkan semua.
    mkdir "data/a:b"; printf log >"data/a:b/log 10:30\\x.txt"
    echo rahasia-luar >luar.txt
    ln -s "$PWD/luar.txt" data/taut; ln -s "$PWD" data/taut_dir; mkfifo data/pipa
fi
"$PY" penulis.py & PENULIS=$!;
oto o.toml cadangkan; A="$KELUAR"
periksa "cadangkan saat basis data ditulis" 0 "$KODE"
touch berhenti; wait "$PENULIS"
oto o.toml daftar
periksa "daftar" "$A sah" "$(echo "$KELUAR" | cut -f1,2 | tr '\t' ' ')"
oto o.toml periksa --penuh
periksa "periksa --penuh" "0 $A utuh" "$KODE $(echo "$KELUAR" | tr '\t' ' ')"
oto o.toml pulihkan terbaru pulih
periksa "pulihkan" "0 pulih" "$KODE $KELUAR"
rm -f data/pipa
periksa "hasil pemulihan sama persis" "" \
    "$(diff -r data pulih/direktori/data 2>&1 | grep -v -e 'toko\.db' -e ': taut')"
periksa "direktori kosong ikut" ada "$([ -d pulih/direktori/data/sub/kosong ] && echo ada)"
periksa "snapshot basis data konsisten" "ok" "$("$PY" - <<'PYTHON' | tr -d '\r'
import sqlite3
d = sqlite3.connect("pulih/basis_data/toko.db")
a, b = d.execute("select x from a").fetchone()[0], d.execute("select sum(x) from b").fetchone()[0]
print("ok" if a == b else f"setengah transaksi: {a} {b}")
PYTHON
)"
if [ "$OS" != Windows ]; then
    periksa "tautan dan pipa dilewati" "" "$(ls pulih/direktori/data | grep -e taut -e pipa)"
    memuat "tautan dilaporkan" "tautan simbolik" log
fi
oto o.toml pulihkan terbaru pulih
periksa "tujuan yang sudah ada ditolak" "1 baris" "$KODE $(head -c5 pulih/direktori/data/teks.txt)"
if [ "$OS" = Linux ]; then      # APFS menolak nama yang bukan UTF-8
    printf x >"data/$(printf 'rusak\351')"
    oto o.toml cadangkan
    periksa "nama bukan UTF-8 tetap tercadangkan" "0" "$KODE"
    oto o.toml pulihkan terbaru pulih_nama
    periksa "namanya dipulihkan sebagai %XX" "0 x" "$KODE $(cat "pulih_nama/direktori/data/rusak%e9")"
    rm -f data/rusak* "gudang/$(ls gudang | grep cad | tail -1)"; rm -f gudang/"$(ls gudang | grep json | tail -1)"
fi
oto o.toml pulihkan "gudang/$A.cad" pulih2
periksa "pulihkan dari berkas .cad" 0 "$KODE"

# ------------------------------------------------------------- kerusakan

cp -R gudang g_rusak; konf rusak.toml g_rusak
bantu balik "g_rusak/$A.cad" 100000
oto rusak.toml periksa
periksa "bita terbalik: periksa kode 4" "4 $A rusak" "$KODE $(echo "$KELUAR" | tr '\t' ' ')"
oto rusak.toml pulihkan terbaru gagal1
periksa "bita terbalik: pulihkan kode 4, tanpa hasil" "4 0" "$KODE $(ls -d gagal1 .pulih-* 2>/dev/null | wc -l | tr -d ' ')"
head -c 200000 "gudang/$A.cad" >"g_rusak/$A.cad"
oto rusak.toml periksa
periksa "wadah terpotong: kode 4" 4 "$KODE"
oto rusak.toml pulihkan "g_rusak/$A.cad" gagal2
periksa "wadah terpotong: tidak bisa dipulihkan" 4 "$KODE"
cp "gudang/$A.cad" g_rusak/
sed 's/"waktu":1/"waktu":2/' "gudang/$A.json" >"g_rusak/$A.json"
oto rusak.toml daftar
periksa "catatan diubah: tidak sah" "$A rusak" "$(echo "$KELUAR" | cut -f1,2 | tr '\t' ' ')"
printf '%064d\n' 7 >lain.kunci; chmod 600 lain.kunci
sed 's/toko.kunci/lain.kunci/' o.toml >lain.toml
oto lain.toml pulihkan "gudang/$A.cad" gagal3
periksa "kunci salah: kode 4" 4 "$KODE"
echo bukan-heksa >lain.kunci
oto lain.toml daftar
periksa "kunci rusak: kode 2" 2 "$KODE"
}

# --------------------------------------------------------------- retensi

bagian_retensi() {
konf r.toml g_ret 1
oto r.toml siapkan
bantu isi r.toml 1700000000 1700100000 1700200000 >nama_isi
LAMA="$(sed -n 1p nama_isi)"; TENGAH="$(sed -n 2p nama_isi)"; BARU="$(sed -n 3p nama_isi)"
echo milikku >g_ret/catatan.txt
echo palsu >g_ret/toko-20200101T000000Z-00000000.cad           # nama sah, tanpa catatan
echo '{}' >g_ret/toko-20200101T000000Z-11111111.json
mkdir g_ret/.kerja-bukan; echo x >g_ret/.kerja-bukan/isi
if [ "$OS" != Windows ]; then
    mkdir luar_dir; echo aman >luar_dir/isi
    ln -s "$PWD/luar_dir" g_ret/.kerja-0123456789abcdef
fi
ASING="$(cd g_ret && ls -A | grep -v -e "$LAMA" -e "$TENGAH" -e .kunci.db)"
oto r.toml retensi --coba-saja
periksa "--coba-saja menampilkan tanpa menghapus" "$LAMA $TENGAH 4" "$(echo $KELUAR) $(jumlah_cad g_ret)"
bantu balik "g_ret/$BARU.cad" 45
oto r.toml retensi
periksa "yang akan disimpan rusak: tidak ada yang dihapus" "4 4" "$KODE $(jumlah_cad g_ret)"
bantu balik "g_ret/$BARU.cad" 45
oto r.toml retensi
periksa "retensi menghapus dua yang lama" "0 2" "$KODE $(jumlah_cad g_ret)"
periksa "berkas asing tidak tersentuh" "$ASING" "$(cd g_ret && ls -A | grep -v .kunci.db)"
[ "$OS" = Windows ] || periksa "tautan .kerja-* tidak diikuti" aman "$(cat luar_dir/isi)"
oto r.toml retensi
periksa "cadangan sah terakhir tidak pernah dihapus" "0 ada" "$KODE $([ -f "g_ret/$BARU.cad" ] && echo ada)"
# Jam yang pernah salah: cadangan "tahun 2100" tidak menggusur yang baru, dan
# jam yang mundur tidak membuat cadangan baru langsung terhapus.
X="$(bantu isi r.toml 4102444800)"
sed 's/^terakhir = .*/terakhir = 1/' r.toml >masa_depan.toml
oto masa_depan.toml cadangkan; Y="$KELUAR"
periksa "cadangan baru bertahan di samping yang bertanggal masa depan" "0 ada ada" \
    "$KODE $([ -f "g_ret/$Y.cad" ] && echo ada) $([ -f "g_ret/$X.cad" ] && echo ada)"
oto r.toml pulihkan terbaru pulih_y
memuat "terbaru bukan yang bertanggal masa depan" "$Y" galat
rm -f "g_ret/$X".*
X="$(bantu isi r.toml $(($(date +%s) + 1800)))"       # masih dalam toleransi
oto r.toml cadangkan
periksa "yang baru dibuat tidak pernah langsung dihapus" "0 ada" "$KODE $([ -f "g_ret/$KELUAR.cad" ] && echo ada)"
rm -f "g_ret/$X".*
# Penghapusan yang terputus dituntaskan pemegang kunci berikutnya.
X="$(bantu isi r.toml 1690000000)"
mv "g_ret/$X.json" "g_ret/$X.hapus"
oto r.toml retensi
periksa "penghapusan terputus dituntaskan" "0 0" "$KODE $(ls g_ret | grep -c "$X")"
}

# ---------------------------------------------- dua proses, kill -9, disk penuh

bagian_proses() {
oto o.toml cadangkan
# `BEGIN EXCLUSIVE` dari proses lain = pemegang kunci yang pasti masih hidup.
"$PY" -c "
import os, sqlite3, time
d = sqlite3.connect('gudang/.kunci.db', isolation_level=None); d.execute('begin exclusive')
open('terkunci', 'w').close()
while not os.path.exists('lepas'): time.sleep(0.05)" & PEMEGANG=$!;
for _ in $(seq 1 100); do [ -f terkunci ] && break; sleep 0.1; done
oto o.toml cadangkan
periksa "gudang dipakai proses lain: kode 3" "3 1" "$KODE $(jumlah_cad gudang)"
touch lepas; wait "$PEMEGANG"
"$INDK" "$SKRIP" -k o.toml cadangkan >dua1 2>dua1.log & P1=$!
"$INDK" "$SKRIP" -k o.toml cadangkan >dua2 2>dua2.log & P2=$!
wait $P1; K1=$?; wait $P2; K2=$?
cat dua1.log dua2.log >>log
case "$K1$K2" in 00|03|30) periksa "dua cadangkan bersamaan" ok ok ;; *) periksa "dua cadangkan bersamaan" "00, 03, atau 30" "$K1$K2" ;; esac
oto o.toml periksa
periksa "sesudahnya semua utuh" "0" "$KODE"

head -c 40000000 /dev/urandom >besar.bin
mkdir besar; mv besar.bin besar/
sed 's/^data = "data"/besar = "besar"/' o.toml >besar.toml
N="$(jumlah_cad gudang)"
# exec: $! harus PID indk, bukan subshell-nya.
(exec "$INDK" "$SKRIP" -k besar.toml cadangkan) >/dev/null 2>&1 & MATI=$!
for _ in $(seq 1 200); do
    [ -n "$(find gudang -path '*kerja-*' -name 'isi.cad' -size +1000 2>/dev/null)" ] && break; sleep 0.05
done
periksa "proses dimatikan saat mengenkripsi" "1 $N" "$(sisa gudang) $(jumlah_cad gudang)"
kill -9 "$MATI" 2>/dev/null; wait "$MATI" 2>/dev/null
oto o.toml periksa
periksa "sesudah kill -9: semua utuh, sisa dibersihkan" "0 0" "$KODE $(sisa gudang)"

# Berkas lebih besar daripada seluruh ruang alamat yang diizinkan.
if [ "$OS" = Linux ]; then
    head -c 80000000 /dev/urandom >>besar/besar.bin
    B="$( (ulimit -v 65536; "$INDK" "$SKRIP" -k besar.toml cadangkan) 2>>log)"; KODE=$?
    periksa "cadangan 120 MB dengan ruang alamat 64 MB" 0 "$KODE"
    (ulimit -v 65536; "$INDK" "$SKRIP" -k besar.toml pulihkan "$B" besar_pulih) >/dev/null 2>>log
    periksa "pemulihannya juga" "0 sama" "$? $(cmp -s besar/besar.bin besar_pulih/direktori/besar/besar.bin && echo sama)"
    rm -rf besar_pulih
fi

# ------------------------------------------------- disk penuh, tak bisa ditulis

N="$(jumlah_cad gudang)"
if [ "$OS" != Windows ]; then
    (trap '' XFSZ; ulimit -f 4000; "$INDK" "$SKRIP" -k besar.toml cadangkan) >/dev/null 2>galat; KODE=$?
    cat galat >>log
    periksa "berkas melewati batas sistem: gagal tanpa sisa" "1 $N 0" "$KODE $(jumlah_cad gudang) $(sisa gudang)"
fi
if [ "$OS" = Linux ] && unshare -rm true 2>/dev/null; then
    mkdir penuh
    unshare -rm bash -c '
        mount -t tmpfs -o size=8m tmpfs penuh || exit 99
        sed "s/^gudang = .*/gudang = \"penuh\/g\"/" besar.toml >penuh.toml
        "$0" "$1" -k penuh.toml siapkan >/dev/null || exit 98
        "$0" "$1" -k penuh.toml cadangkan; k=$?
        [ "$(ls -A penuh/g | grep -c -e cad -e kerja)" = 0 ] || exit 97
        exit $k' "$INDK" "$SKRIP" >/dev/null 2>galat; KODE=$?
    cat galat >>log
    periksa "disk penuh sungguhan (tmpfs 8 MB): gagal tanpa sisa" 1 "$KODE"
else
    echo "  LEWAT disk penuh sungguhan (butuh unshare di Linux)"
fi
rm -rf besar
if [ "$OS" = Windows ]; then
    icacls gudang //deny '*S-1-1-0:(WD,AD)' >/dev/null
    oto o.toml cadangkan
    icacls gudang //remove:d '*S-1-1-0' >/dev/null
    periksa "gudang tidak bisa ditulis" "1 $N" "$KODE $(jumlah_cad gudang)"
elif [ "$(id -u)" -ne 0 ]; then
    chmod 500 gudang
    oto o.toml cadangkan
    chmod 700 gudang
    periksa "gudang tidak bisa ditulis" "1 $N" "$KODE $(jumlah_cad gudang)"
fi
sed 's/^data = "data"/data = "hilang"/' o.toml >hilang.toml
oto hilang.toml cadangkan
periksa "sumber hilang: gagal, tidak ada cadangan kosong" "1 $N 0" "$KODE $(jumlah_cad gudang) $(sisa gudang)"
sed 's/^toko = .*/toko = "data\/salah.db"/' o.toml >hilang.toml
oto hilang.toml cadangkan
periksa "basis data salah jalur: gagal, tidak dibuat" "1 tidak" "$KODE $([ -e data/salah.db ] && echo ada || echo tidak)"
sed 's/^toko = .*/toko = "data\/teks.txt"/' o.toml >hilang.toml
oto hilang.toml cadangkan
periksa "bukan basis data: gagal" 1 "$KODE"
}

# ----------------------------------------------------------- FTPS dan HTTPS

bagian_jaringan() {
cat >ssl.cnf <<'KONFIG'
[req]
distinguished_name = dn
x509_extensions = ext
prompt = no
[dn]
CN = localhost
[ext]
subjectAltName = DNS:localhost
KONFIG
mkdir server
for n in sertifikat:kunci lain:kunci_lain; do
    openssl req -x509 -newkey rsa:2048 -nodes -days 2 -config ssl.cnf \
        -keyout "server/${n#*:}.pem" -out "server/${n%:*}.pem" >openssl.log 2>&1 || { cat openssl.log; exit 1; }
done
"$PY" "$AKAR/tests/bantu/server_otomasi.py" server 2>server.log & PID_SERVER=$!
for _ in $(seq 1 100); do [ -f server/port.txt ] && break; sleep 0.1; done
read -r PORT_FTP PORT_HTTP <server/port.txt || { echo "  GAGAL server tidak menyala"; cat server.log; GAGAL=1; return; }
export INDK_CA_BUNDLE="$PWD/server/sertifikat.pem"

konf f.toml g_kirim 1
cat >>f.toml <<TOML
[ftps]
host = "localhost"
port = $PORT_FTP
pengguna = "toko"
direktori = "/"
[unduh]
url = "https://localhost:$PORT_HTTP/toko"
TOML
oto f.toml siapkan
periksa "ftps tanpa sandi ditolak" 2 "$KODE"
export OTOMASI_FTPS_SANDI="$SANDI" OTOMASI_UNDUH_TOKEN="$TOKEN"
oto f.toml siapkan
touch server/putus_ftp
oto f.toml cadangkan; F="$KELUAR"
periksa "unggahan putus lalu diulang" "0 $F.cad $F.json" "$KODE $(echo $(ls server/jauh))"
memuat "percobaan ulang tercatat" "akan dicoba lagi" galat
periksa "berkas di server sama" sama "$(cmp -s "g_kirim/$F.cad" "server/jauh/$F.cad" && echo sama)"
oto f.toml kirim
periksa "yang sudah terkirim dilewati" "0 " "$KODE $KELUAR"
periksa "tidak ada data lewat kanal polos" "POLOS AUTH TLS" "$(grep POLOS server/tls13.log | tr -d '\r' | sort -u)"

MASUK="$(grep -c "TLS USER" server/tls13.log)"
OTOMASI_ULANG_PERCOBAAN=1 INDK_CA_BUNDLE="$PWD/server/lain.pem" oto f.toml cadangkan; G="$KELUAR"
periksa "sertifikat salah: kode 1, sandi tidak dikirim" "1 $MASUK" "$KODE $(grep -c "TLS USER" server/tls13.log)"
memuat "sebabnya disebut" "tidak tepercaya" galat
periksa "cadangan lokal tetap ada, retensi tetap jalan" "1" "$(jumlah_cad g_kirim)"
OTOMASI_FTPS_SANDI=salah oto f.toml kirim
periksa "sandi salah: tidak diulang" "1 0" "$KODE $(grep -c 'akan dicoba lagi' galat)"
OTOMASI_FTPS_PORT=1 OTOMASI_ULANG_PERCOBAAN=2 oto f.toml kirim
periksa "server mati: diulang lalu gagal" "1 1" "$KODE $(grep -c 'akan dicoba lagi' galat)"
oto f.toml kirim; G="$KELUAR"
periksa "yang tertunda disusulkan" "0 ada" "$KODE $([ -f "server/jauh/$G.cad" ] && echo ada)"
printf x >>"server/jauh/$G.cad"
sed 's/^terakhir = .*/terakhir = 9/' f.toml >f9.toml
oto f9.toml cadangkan; H="$(ls g_kirim | grep cad | tail -1)"
periksa "berkas berbeda di server tidak ditimpa" "1 x" "$KODE $(tail -c1 "server/jauh/$G.cad")"
periksa "satu yang bermasalah tidak menahan yang lebih baru" sama "$(cmp -s "g_kirim/$H" "server/jauh/$H" && echo sama)"

konf h.toml g_ambil
sed -n '/^\[ftps\]/,$p' f.toml >>h.toml
oto h.toml siapkan
touch server/putus_http
oto h.toml ambil "$F"
periksa "unduhan putus dilanjutkan" "0 1" "$KODE $(grep -c 'cad Range' server/http.log)"
oto h.toml pulihkan "$F" pulih_jauh
periksa "salinan jauh pulih sama persis" "0 " \
    "$KODE $(diff -r data/sub pulih_jauh/direktori/data/sub 2>&1)"
bantu balik "g_ambil/$F.cad" 5000
oto h.toml ambil "$F"
periksa "ambil memperbaiki salinan lokal yang rusak" "0 sama" "$KODE $(cmp -s "g_ambil/$F.cad" "server/jauh/$F.cad" && echo sama)"
rm "g_ambil/$F.json"; : >server/http.log
oto h.toml ambil "$F"
periksa "ambil yang terputus sebelum catatan: tidak mengunduh ulang" "0 0" "$KODE $(grep -c '^\.cad' server/http.log)"
rm -f g_ambil/"$F".*
bantu balik "server/jauh/$F.cad" 5000
OTOMASI_ULANG_PERCOBAAN=2 oto h.toml ambil "$F"
periksa "SHA-256 salah: gagal, tidak masuk gudang" "1 0" "$KODE $(jumlah_cad g_ambil)"
sed -i.bak 's/"ukuran":/"ukuran":9/' "server/jauh/$F.json"
oto h.toml ambil "$F"
periksa "catatan palsu ditolak sebelum mengunduh" "4 0" "$KODE $(jumlah_cad g_ambil)"
oto h.toml ambil ../../rahasia
periksa "nama berisi jalur ditolak" 1 "$KODE"
OTOMASI_UNDUH_TOKEN=salah OTOMASI_ULANG_PERCOBAAN=1 oto h.toml ambil "$G"
periksa "token salah" 1 "$KODE"
OTOMASI_UNDUH_URL="http://localhost/toko" oto h.toml ambil "$G"
periksa "http:// ditolak" 2 "$KODE"
kill "$PID_SERVER"; wait "$PID_SERVER" 2>/dev/null
}

# ---------------------------------------------------------------- jadwal

bagian_jadwal() {
# Penjadwal cron menunggu menit berikutnya.
konf j.toml g_jadwal
printf '[jadwal]\ncron = "* * * * *"\n' >>j.toml
oto j.toml siapkan
(exec "$INDK" "$SKRIP" -k j.toml jalan) >/dev/null 2>jadwal.log & JADWAL=$!;
for _ in $(seq 1 75); do grep -q "cadangan dibuat" jadwal.log && break; sleep 1; done
kill "$JADWAL"; wait "$JADWAL" 2>/dev/null
cat jadwal.log >>log
oto j.toml periksa
periksa "jadwal menjalankan pencadangan" "0 ada" "$KODE $([ "$(jumlah_cad g_jadwal)" -ge 1 ] && echo ada)"
}

# ------------------------------------------------------------------- log

periksa_log() {
periksa "tiap baris log adalah JSON" "" "$("$PY" - <<'PYTHON' | tr -d '\r'
import json
for b in open("log", encoding="utf-8"):
    try:
        json.loads(b)
    except ValueError:
        print(b.strip())
PYTHON
)"
periksa "tidak ada rahasia di log" 0 "$(grep -c -F -e "$SANDI" -e "$TOKEN" -e "$(tr -d '\r\n' <toko.kunci)" log)"
}

BAGIAN="lokal retensi proses jaringan jadwal"
PID_BAGIAN=""
for b in $BAGIAN; do
    mkdir "$TMP/$b"
    (
        trap - EXIT
        cd "$TMP/$b" || exit 1
        GAGAL=0
        data_uji
        "bagian_$b"
        periksa_log
        exit $GAGAL
    ) >"$TMP/$b.keluar" 2>&1 &
    PID_BAGIAN="$PID_BAGIAN $!"
done
GAGAL=0
for p in $PID_BAGIAN; do wait "$p" || GAGAL=1; done
for b in $BAGIAN; do echo "-- $b"; cat "$TMP/$b.keluar"; done

if [ "$GAGAL" -eq 0 ]; then echo "otomasi_server.sh: SEMUA LULUS"; exit 0; fi
echo "otomasi_server.sh: ADA YANG GAGAL"
exit 1
