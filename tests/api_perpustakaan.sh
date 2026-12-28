#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Validasi aplikasi nyata: examples/api_perpustakaan lewat HTTP sungguhan
# (docs/RENCANA_FITUR/validasi_aplikasi_nyata.md).
#
# Alur normal (token, CRUD, halaman, saringan, pinjam, kembali, berhenti
# anggun, mulai ulang) DAN penolakannya (400, 401, 403, 404, 405, 409, 411,
# 413, 415, 422, SQL injection, data milik orang lain, JSON rusak, rebutan
# eksemplar terakhir dari dua proses). Bagian terakhir adalah uji beban
# singkat: latensi dan memori hanya DILAPORKAN, tidak menentukan lulus.
#
# Bawaannya SQLite. tests/api_perpustakaan_pg.sh menjalankan skrip ini
# terhadap PostgreSQL lewat PERPUSTAKAAN_JENIS dan PERPUSTAKAAN_PG_*.
#
# Badan JSON dikirim dari berkas: argumen non-ASCII ke curl.exe dirusak oleh
# code page Windows.
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
INDK="${INDK:-$AKAR/indk}"   # jalur mutlak: skrip ini pindah direktori
PORT="${IDK_PORT_PERPUSTAKAAN:-18868}"
PORT2=$((PORT + 1))
U="http://127.0.0.1:$PORT"
TMP="$(mktemp -d)"
SKRIP=examples/api_perpustakaan/utama.idk
cd "$AKAR" || exit 1

export PERPUSTAKAAN_JENIS="${PERPUSTAKAAN_JENIS:-sqlite}"
export PERPUSTAKAAN_BERKAS="$TMP/perpustakaan.db"

PID=""; PID2=""; SEMUA_PID=""
bersihkan() {
    # `wait` tanpa argumen menunggu semua anak, termasuk server yang masih hidup.
    [ -n "$SEMUA_PID" ] && { kill $SEMUA_PID; wait $SEMUA_PID; } 2>/dev/null
    rm -rf "$TMP"
}
trap bersihkan EXIT

# nyalakan PORT LOG -> PID server di $PID_BARU
nyalakan() {
    (cd "$AKAR" && PERPUSTAKAAN_PORT="$1" exec "$INDK" "$SKRIP" jalankan) 2>>"$2" &
    PID_BARU=$!; SEMUA_PID="$SEMUA_PID $PID_BARU"
    for _ in $(seq 1 100); do
        # Port yang sudah dipakai proses lain juga menjawab /health.
        kill -0 "$PID_BARU" 2>/dev/null || break
        curl -s -o /dev/null --max-time 2 "http://127.0.0.1:$1/health" && kill -0 "$PID_BARU" 2>/dev/null && return 0
        sleep 0.1
    done
    echo "GAGAL: server tidak menyala"; cat "$2"; exit 1
}

GAGAL=0
periksa() {
    if [ "$2" = "$3" ]; then echo "  ok   $1"
    else echo "  GAGAL $1: harap '$2', dapat '$3'"; GAGAL=1; fi
}
memuat() {   # memuat NAMA POLA_TETAP -> badan respons terakhir memuatnya
    if grep -qF -- "$2" res; then echo "  ok   $1"
    else echo "  GAGAL $1: '$2' tidak ada di: $(head -c 300 res)"; GAGAL=1; fi
}

# minta TOKEN METODE JALUR [BADAN] [argumen curl...] -> cetak status.
# Badan respons di res, header di kepala. Setiap galat wajib berbentuk JSON
# yang seragam; yang tidak, dicatat di bentuk_salah.
minta() {
    local token="$1" metode="$2" jalur="$3" badan="${4-}" status
    shift 3; [ $# -gt 0 ] && shift
    local arg=(-s --max-time 20 -X "$metode" -D kepala -o res -w '%{http_code}')
    [ -n "$token" ] && arg+=(-H "Authorization: Bearer $token")
    if [ -n "$badan" ]; then
        printf '%s' "$badan" > badan
        arg+=(-H 'Content-Type: application/json' --data-binary @badan)
    fi
    status="$(curl "${arg[@]}" "$@" "$U$jalur")"
    if [ "$status" -ge 400 ] && ! grep -qE '^\{"galat":\{"kode":"[a-z_]+","pesan":".+","id_permintaan":"[0-9a-f]{16}"' res; then
        echo "$metode $jalur $status: $(head -c 200 res)" >> bentuk_salah
    fi
    printf '%s' "$status"
}
header() { tr -d '\r' < kepala | sed -n "s/^$1: //p"; }
angka()  { sed -n "s/.*\"$1\":\([0-9]*\).*/\1/p" res; }
token()  { (cd "$AKAR" && "$INDK" "$SKRIP" token "$@") | tr -d '\r'; }
buku()   { printf '{"isbn":"%s","judul":"%s","penulis":"%s","tahun":%s,"stok":%s}' "$@"; }

echo "api_perpustakaan.sh: validasi REST API ($PERPUSTAKAAN_JENIS)"
command -v curl >/dev/null || { echo "GAGAL: butuh curl"; exit 1; }

# --- 0. penyiapan lewat CLI --------------------------------------------------
# Bersamaan: skema dibuat oleh empat proses yang berebut basis data kosong.
ANAK=""
for p in "ayu admin" "bima pustakawan" "citra anggota" "dewi anggota"; do
    "$INDK" "$SKRIP" pengguna ${p% *} ${p#* } >/dev/null & ANAK="$ANAK $!"
done
for p in $ANAK; do wait "$p" || { echo "GAGAL: pengguna tidak terbuat"; exit 1; }; done
A="$(token ayu)"; B="$(token bima 7)"; C="$(token citra)"; D="$(token dewi)"
periksa "token 256 bit" 43 "${#A}"
for perintah in "pengguna eka raja" "token takada" "token ayu 0" "token ayu 1.5" "hapus-semua"; do
    "$INDK" "$SKRIP" $perintah >/dev/null 2>&1; periksa "CLI menolak: $perintah" 1 "$?"
done
PERPUSTAKAAN_PORT=abc "$INDK" "$SKRIP" jalankan >/dev/null 2>"$TMP/galat"
periksa "konfigurasi salah ditolak" 1 "$?"
periksa "pesannya menyebut nama lingkungan" 1 "$(grep -c PERPUSTAKAAN_PORT "$TMP/galat")"

nyalakan "$PORT" "$TMP/server.log"; PID=$PID_BARU
cd "$TMP" || exit 1

# --- 1. autentikasi ----------------------------------------------------------
periksa "kesehatan tanpa token" "200 200" "$(minta '' GET /health) $(minta '' GET /ready)"
periksa "tanpa token" 401 "$(minta '' GET /v1/buku)"
periksa "header WWW-Authenticate" Bearer "$(header WWW-Authenticate)"
periksa "token salah" 401 "$(minta "${A%?}!" GET /v1/buku)"
periksa "token berisi SQL" 401 "$(minta "' OR '1'='1" GET /v1/buku)"
periksa "skema Basic" 401 "$(minta '' GET /v1/buku '' -H "Authorization: Basic $A")"
periksa "jalur asing tanpa token" 401 "$(minta '' GET /rahasia)"
periksa "/health/ bukan jalan pintas" 401 "$(minta '' GET /health/)"
periksa "token sah" 200 "$(minta "$C" GET /v1/saya)"; memuat "identitas dari token" '"nama":"citra","peran":"anggota"'
periksa "balasan tidak boleh di-cache" no-store "$(header Cache-Control)"
if [ "$PERPUSTAKAAN_JENIS" = sqlite ]; then
    periksa "token mentah tidak ada di basis data" 0 "$(grep -cF -- "$A" perpustakaan.db)"
fi
# langsung KODE -> jalankan KODE atas basis data yang sama, di luar server.
langsung() {
    cat > langsung.idk <<IDK
impor data
fungsi env(n, bawaan) { kembalikan ambil_lingkungan("PERPUSTAKAAN_" + n, bawaan) }
variabel k = data.buka({"jenis": env("JENIS", ""), "berkas": env("BERKAS", ""), "host": "127.0.0.1",
                        "port": ke_bulat(env("PG_PORT", "5432")), "pengguna": "postgres",
                        "sandi": env("PG_SANDI", ""), "basisdata": "perpustakaan"})
$1
k.tutup()
IDK
    INDK_PATH="$AKAR/examples/api_perpustakaan" "$INDK" langsung.idk || GAGAL=1
}
langsung 'data.simpan_token(k, sha256("sudah-lewat"), 1, ke_bulat(waktu()) - 1)'
periksa "token kedaluwarsa" 401 "$(minta sudah-lewat GET /v1/saya)"

# --- 2. CRUD buku ------------------------------------------------------------
periksa "tambah" "201 /v1/buku/1" "$(minta "$A" POST /v1/buku "$(buku 9786020000001 'Laut Bercerita ☕' 'Léila S. Chudori' 2017 2)") $(header Location)"
memuat "Unicode utuh" '"judul":"Laut Bercerita ☕","penulis":"Léila S. Chudori","tahun":2017,"stok":2,"tersedia":2}'
periksa "baca satu" 200 "$(minta "$C" GET /v1/buku/1)"; memuat "bilangan tetap bilangan" '{"id":1,'
periksa "ganti (PUT)" 200 "$(minta "$B" PUT /v1/buku/1 "$(buku 9786020000001 'Laut Bercerita' 'Leila S. Chudori' 2018 3)")"
memuat "stok dan tersedia ikut berubah" '"tahun":2018,"stok":3,"tersedia":3'
periksa "ubah sebagian (PATCH)" 200 "$(minta "$B" PATCH /v1/buku/1 '{"tahun":2017}')"
memuat "field lain tetap" '"judul":"Laut Bercerita","penulis":"Leila S. Chudori","tahun":2017,"stok":3'
periksa "ISBN ganda saat tambah" 409 "$(minta "$A" POST /v1/buku "$(buku 9786020000001 Lain Lain 2000 1)")"
memuat "kode galat konflik" '"kode":"isbn_dipakai"'
minta "$A" POST /v1/buku "$(buku 9786020000002 'Bumi Manusia' 'Pramoedya A. Toer' 1980 1)" >/dev/null
DUA="$(angka id)"   # bukan 2: INSERT yang ditolak ON CONFLICT juga memakan nomor
periksa "ISBN ganda saat ubah" 409 "$(minta "$A" PATCH "/v1/buku/$DUA" '{"isbn":"9786020000001"}')"
periksa "hapus" "204 0" "$(minta "$A" DELETE "/v1/buku/$DUA") $(wc -c < res 2>/dev/null | tr -d ' ')"
periksa "sudah terhapus" 404 "$(minta "$A" GET "/v1/buku/$DUA")"
for m in GET PUT DELETE; do
    periksa "$m yang tidak ada" 404 "$(minta "$A" $m /v1/buku/999 "$(buku 9786020000009 X X 2000 1)")"
done
for id in abc 0 -1 1%20OR%201=1 99999999999999999999 %FF; do
    periksa "id=$id" 404 "$(minta "$A" GET "/v1/buku/$id")"
done

# --- 3. masukan yang salah ---------------------------------------------------
periksa "JSON rusak" 400 "$(minta "$A" POST /v1/buku '{"isbn": ')"
periksa "JSON bersarang sangat dalam" 400 "$(minta "$A" POST /v1/buku "$(printf '%8000s' '' | tr ' ' '[')")"
periksa "JSON bukan objek" 400 "$(minta "$A" POST /v1/buku '[1, 2]')"
printf '{"judul":"L\351ila"}' > latin1
periksa "JSON bukan UTF-8" 400 "$(minta "$A" POST /v1/buku '' -H 'Content-Type: application/json' --data-binary @latin1)"
# web mengganti bita tak sah di query dengan U+FFFD: tidak cocok dengan apa pun.
periksa "query bukan UTF-8" 200 "$(minta "$A" GET '/v1/buku?cari=%FF')"; memuat "tidak ada yang cocok" '"total":0,'
periksa "tanpa badan" 415 "$(minta "$A" POST /v1/buku)"
periksa "formulir, bukan JSON" 415 "$(minta "$A" POST /v1/buku '' -d isbn=1)"
periksa "field tidak sah" 422 "$(minta "$A" POST /v1/buku "$(buku 123 '' "$(printf 'x%.0s' $(seq 201))" 99 -1)")"
memuat "rincian per field" '"isbn":["format tidak sesuai"],"judul":["wajib diisi"],"penulis":["maksimal 200 karakter"]'
periksa "field asing (mass assignment)" 422 "$(minta "$A" PATCH /v1/buku/1 '{"tersedia":999}')"
memuat "field asing disebut" '"tersedia":["tidak dikenal"]'
periksa "null pada field wajib" 422 "$(minta "$A" PATCH /v1/buku/1 '{"judul":null}')"
periksa "NUL di judul" 422 "$(minta "$A" PATCH /v1/buku/1 '{"judul":"a\u0000b"}')"
periksa "bilangan raksasa" 422 "$(minta "$A" PATCH /v1/buku/1 '{"tahun":1e400}')"
periksa "metode salah" "405 GET, HEAD" "$(minta "$A" DELETE /v1/saya) $(header Allow)"
periksa "jalur asing" 404 "$(minta "$A" GET /v1/rahasia)"
printf '{"judul":"%020000d"}' 0 > besar
periksa "badan di atas batas" 413 "$(minta "$A" POST /v1/buku '' -H 'Content-Type: application/json' --data-binary @besar)"
periksa "badan chunked" 411 "$(minta "$A" POST /v1/buku '{}' -H 'Transfer-Encoding: chunked')"
# Soket mentah: curl -I tidak pernah membaca badan, jadi tidak bisa membuktikannya.
for j in /v1/buku /v1/buku/999; do
    exec 3<>"/dev/tcp/127.0.0.1/$PORT"
    printf 'HEAD %s HTTP/1.1\r\nHost: x\r\nAuthorization: Bearer %s\r\nConnection: close\r\n\r\n' "$j" "$A" >&3
    tr -d '\r' <&3 > mentah; exec 3>&-
    periksa "HEAD $j hanya header" "HTTP/1.1 0" "$(head -c 8 mentah) $(sed '1,/^$/d' mentah | wc -c | tr -d ' ')"
done

# --- 4. halaman, saringan, urutan, injeksi -----------------------------------
for i in $(seq 10 34); do
    minta "$A" POST /v1/buku "$(buku "97860200001$i" "Seri $i" "Penulis $((i % 3))" $((1990 + i)) 1)" >/dev/null
done
periksa "halaman 1" 200 "$(minta "$C" GET '/v1/buku?per_halaman=10')"
memuat "paginasi" '"paginasi":{"halaman":1,"per_halaman":10,"total":26,"jumlah_halaman":3}'
for h in 1 2 3; do minta "$C" GET "/v1/buku?per_halaman=10&urut=penulis&halaman=$h" >/dev/null; grep -oE '"isbn":"[0-9]+"' res; done > isbn
periksa "halaman tidak tumpang tindih" "26 26" "$(wc -l < isbn | tr -d ' ') $(sort -u isbn | wc -l | tr -d ' ')"
periksa "halaman kelewatan kosong" 200 "$(minta "$C" GET '/v1/buku?halaman=99')"; memuat "data kosong" '"data":[]'
minta "$C" GET '/v1/buku?urut=-tahun&per_halaman=1' >/dev/null; memuat "urut menurun" '"judul":"Seri 34"'
minta "$C" GET '/v1/buku?penulis=Penulis%201&tahun_min=2000&tahun_maks=2005' >/dev/null
memuat "saringan digabung" '"total":2,'; memuat "isi saringan" '"judul":"Seri 13"'
minta "$C" GET '/v1/buku?cari=lAUT' >/dev/null; memuat "cari tanpa beda huruf besar" '"total":1,'
for t in % _ %25 %5C; do minta "$C" GET "/v1/buku?cari=$t" >/dev/null; memuat "'$t' bukan wildcard" '"total":0,'; done
for q in halaman=0 halaman=abc per_halaman=101 halaman=99999999999999999999 urut=stok tahun_min=x asing=1 \
         'urut=id;DROP%20TABLE%20buku' 'urut=(SELECT%20hash%20FROM%20token)' cari=%00; do
    periksa "ditolak: $q" 400 "$(minta "$C" GET "/v1/buku?$q")"
done
minta "$C" GET "/v1/buku?cari=%27%20OR%201%3D1--" >/dev/null; memuat "injeksi lewat cari" '"total":0,'
minta "$C" GET "/v1/buku?penulis=x%27%20UNION%20SELECT%20hash%20FROM%20token--" >/dev/null; memuat "injeksi lewat penulis" '"total":0,'
periksa "judul berisi SQL disimpan apa adanya" 200 "$(minta "$A" PATCH /v1/buku/1 "{\"judul\":\"x'); DROP TABLE buku;--\"}")"
periksa "tabel tetap ada" 200 "$(minta "$C" GET /v1/buku/1)"; memuat "SQL sebagai teks" "DROP TABLE buku;--"

# --- 5. peran dan kepemilikan ------------------------------------------------
periksa "anggota tidak boleh menambah" 403 "$(minta "$C" POST /v1/buku "$(buku 9786020000005 X X 2000 1)")"
periksa "anggota tidak boleh mengubah" 403 "$(minta "$C" PATCH /v1/buku/1 '{"stok":9}')"
periksa "pustakawan tidak boleh menghapus" 403 "$(minta "$B" DELETE /v1/buku/1)"
periksa "anggota tidak boleh melihat metrik" 403 "$(minta "$C" GET /metrics)"
periksa "anggota tidak boleh menghentikan server" 403 "$(minta "$C" POST /v1/admin/berhenti)"

periksa "pinjam" "201 /v1/pinjaman/1" "$(minta "$C" POST /v1/pinjaman '{"buku_id":1}') $(header Location)"
memuat "waktu ISO, belum kembali" 'Z","dikembalikan_pada":null}'
periksa "pinjam judul yang sama lagi" 409 "$(minta "$C" POST /v1/pinjaman '{"buku_id":1}')"
minta "$C" GET /v1/buku/1 >/dev/null; memuat "409 tidak mengurangi stok" '"stok":3,"tersedia":2'
S1="$(minta "$A" GET '/v1/buku?cari=Seri%2010' >/dev/null; angka id)"
minta "$C" POST /v1/pinjaman "{\"buku_id\":$S1}" >/dev/null; IDP="$(angka id)"
minta "$C" POST /v1/pinjaman "{\"buku_id\":$S1}" >/dev/null; memuat "eksemplar terakhir ada di peminjam sendiri" '"kode":"sudah_dipinjam"'
minta "$D" POST /v1/pinjaman "{\"buku_id\":$S1}" >/dev/null; memuat "eksemplar terakhir ada di orang lain" '"kode":"stok_habis"'
periksa "dikembalikan" 200 "$(minta "$C" POST "/v1/pinjaman/$IDP/kembalikan")"
periksa "pinjam buku yang tidak ada" 404 "$(minta "$C" POST /v1/pinjaman '{"buku_id":999}')"
periksa "pinjam atas nama orang lain" 422 "$(minta "$C" POST /v1/pinjaman '{"buku_id":3,"pengguna_id":4}')"
periksa "stok di bawah yang dipinjam" 409 "$(minta "$B" PATCH /v1/buku/1 '{"stok":0}')"
periksa "hapus buku yang pernah dipinjam" 409 "$(minta "$A" DELETE /v1/buku/1)"

periksa "melihat pinjaman orang lain" 404 "$(minta "$D" GET /v1/pinjaman/1)"
sed 's/"id_permintaan":"[0-9a-f]*"//' res > milik_orang
minta "$D" GET /v1/pinjaman/999 >/dev/null; sed 's/"id_permintaan":"[0-9a-f]*"//' res > tidak_ada
periksa "balasannya sama dengan yang tidak ada" sama "$(cmp -s milik_orang tidak_ada && echo sama)"
periksa "mengembalikan pinjaman orang lain" 404 "$(minta "$D" POST /v1/pinjaman/1/kembalikan)"
minta "$D" GET /v1/pinjaman >/dev/null; memuat "daftar hanya milik sendiri" '"data":[]'
minta "$B" GET /v1/pinjaman >/dev/null; memuat "pustakawan melihat semua" '"total":2,'
periksa "pemilik mengembalikan" 200 "$(minta "$C" POST /v1/pinjaman/1/kembalikan)"
periksa "mengembalikan dua kali" 409 "$(minta "$C" POST /v1/pinjaman/1/kembalikan)"
minta "$C" GET /v1/buku/1 >/dev/null; memuat "stok kembali sekali saja" '"stok":3,"tersedia":3'
periksa "pinjam lagi setelah kembali" 201 "$(minta "$C" POST /v1/pinjaman '{"buku_id":1}')"

(cd "$AKAR" && "$INDK" "$SKRIP" pengguna bima anggota >/dev/null)
periksa "peran dicabut seketika" 403 "$(minta "$B" PATCH /v1/buku/1 '{"stok":4}')"
periksa "mencabut token sendiri" 204 "$(minta "$B" DELETE /v1/saya/token)"
periksa "token yang dicabut mati" 401 "$(minta "$B" GET /v1/saya)"
D2="$(token dewi)"
(cd "$AKAR" && "$INDK" "$SKRIP" cabut dewi >/dev/null)
periksa "cabut lewat CLI mematikan semua token" "401 401" "$(minta "$D" GET /v1/saya) $(minta "$D2" GET /v1/saya)"

# --- 6. dua server, satu basis data -------------------------------------------
# Dua permintaan biasa hampir tidak pernah tumpang tindih, jadi uji tanpa kunci
# lulus juga pada kode yang salah. Di sini proses ketiga memegang kunci tulis
# sampai kedua permintaan menunggu, lalu melepasnya.
D="$(token dewi)"
nyalakan "$PORT2" "$TMP/server2.log"; PID2=$PID_BARU
di() {   # di PORT TOKEN METODE JALUR BADAN
    curl -s --max-time 20 -o /dev/null -w '%{http_code}' -X "$3" -H "Authorization: Bearer $2" \
        -H 'Content-Type: application/json' -d "$5" "http://127.0.0.1:$1$4"
}
# serentak "argumen di()" "argumen di()" -> kedua status, terurut
serentak() {
    rm -f terkunci
    langsung 'k.transaksi(fungsi() {
        k.eksekusi("UPDATE buku SET stok = stok")
        tutup(buka_berkas("terkunci", "t"))
        henti(1.5)
    })' & local kunci=$!
    for _ in $(seq 1 100); do [ -f terkunci ] && break; sleep 0.1; done
    di $1 > r1 & local p1=$!
    di $2 > r2 & local p2=$!
    wait $kunci $p1 $p2
    HASIL="$(printf '%s\n%s\n' "$(cat r1)" "$(cat r2)" | sort | tr '\n' ' ')"
}
for t in 11 12; do
    ID="$(minta "$A" GET "/v1/buku?cari=Seri%20$t" >/dev/null; angka id)"
    serentak "$PORT $C POST /v1/pinjaman {\"buku_id\":$ID}" "$PORT2 $D POST /v1/pinjaman {\"buku_id\":$ID}"
    periksa "eksemplar terakhir hanya untuk satu orang" "201 409 " "$HASIL"
    minta "$A" GET "/v1/buku/$ID" >/dev/null; memuat "stok tidak minus" '"stok":1,"tersedia":0'
done
ID="$(minta "$A" GET "/v1/buku?cari=Seri%2013" >/dev/null; angka id)"
serentak "$PORT $A PATCH /v1/buku/$ID {\"tahun\":1999}" "$PORT2 $A PATCH /v1/buku/$ID {\"stok\":7}"
periksa "dua PATCH bersamaan diterima" "200 200 " "$HASIL"
minta "$A" GET "/v1/buku/$ID" >/dev/null; memuat "keduanya tersimpan" '"tahun":1999,"stok":7,"tersedia":7'
kill "$PID2"; wait "$PID2" 2>/dev/null; PID2=""

if [ "$PERPUSTAKAAN_JENIS" = postgres ]; then
    nyalakan "$PORT2" "$TMP/server3.log"; PID2=$PID_BARU
    siap() { curl -s -o /dev/null -w '%{http_code}' "http://127.0.0.1:$PORT2/ready"; }
    langsung 'k.ambil_semua("SELECT pg_terminate_backend(pid) FROM pg_stat_activity WHERE datname = current_database() AND pid <> pg_backend_pid()")'
    periksa "sambungan putus dilaporkan, lalu tersambung lagi" "503 200" "$(siap) $(siap)"
    periksa "server utama juga pulih" 200 "$(curl -s -o /dev/null "$U/ready"; minta "$A" GET /v1/saya)"
    kill "$PID2"; wait "$PID2" 2>/dev/null; PID2=""
fi

# --- 7. pantau, log, berhenti anggun, mulai ulang ----------------------------
periksa "metrik untuk admin" 200 "$(minta "$A" GET /metrics)"
memuat "penghitung per status" 'indk_http_permintaan_total{metode="POST",status="409"}'
ID="$(minta "$A" GET /v1/buku/999 >/dev/null; header X-Request-ID)"
periksa "ID permintaan ada di badan" 1 "$(grep -c "\"id_permintaan\":\"$ID\"" res)"
periksa "ID permintaan ada di log" 1 "$(grep -c "\"request_id\":\"$ID\".*\"status\":404" server.log)"
periksa "berhenti anggun" 202 "$(minta "$A" POST /v1/admin/berhenti)"
wait "$PID"; periksa "kode keluar 0" 0 "$?"; PID=""
periksa "log penutup" 1 "$(tail -1 server.log | grep -c '"modul":"server","pesan":"server berhenti"')"
periksa "setiap baris log berupa objek JSON" 0 "$(tr -d '\r' < server.log | grep -cvE '^\{"waktu":".*\}$')"
nyalakan "$PORT" "$TMP/server.log"; PID=$PID_BARU
periksa "token dan data bertahan" 200 "$(minta "$C" GET /v1/pinjaman/1)"; memuat "isi bertahan" '"buku_id":1'

# --- 8. beban singkat (hanya laporan) ----------------------------------------
rss_kb() {   # memori fisik proses server dalam KB, kosong bila tidak terbaca
    if [ -r "/proc/$PID/winpid" ]; then
        tasklist //FI "PID eq $(cat "/proc/$PID/winpid")" //FO CSV //NH 2>/dev/null \
            | sed -n 's/.*,"\([^"]*\) K".*/\1/p' | tr -cd '0-9'
    else ps -o rss= -p "$PID" 2>/dev/null | tr -d ' '; fi
}
# putaran NAMA PARALEL URL... -> laporan latensi; kode tak terduga = gagal
putaran() {
    local nama="$1" paralel="$2"; shift 2
    local arg=(-s -H "Authorization: Bearer $C" -w '%{http_code} %{time_total}\n')
    [ "$paralel" -gt 1 ] && arg+=(--parallel --parallel-max "$paralel")
    local url; for url in "$@"; do arg+=(-o /dev/null "$url"); done
    curl "${arg[@]}" 2>/dev/null | tr ',' '.' | sort -n -k2 > latensi
    awk -v nama="$nama" -v salah="$(grep -cvE '^(200|404) ' latensi)" '{ t[NR] = $2 * 1000 }
        END { printf "  %-34s n=%d galat=%d p50=%.1f ms p95=%.1f ms maks=%.1f ms\n", nama, NR, salah,
              t[int((NR + 1) / 2)], t[int(NR * 0.95)], t[NR] }' latensi
}
echo "  beban ($(uname -s), $PERPUSTAKAAN_JENIS):"
putaran "pemanasan" 1 "$U/v1/buku?halaman=[1-100]" > /dev/null
AWAL="$(rss_kb)"; MULAI=$(date +%s)
putaran "satu buku" 1 "$U/v1/buku/1?x=[1-400]" 
periksa "semua permintaan terjawab" "400 0" "$(wc -l < latensi | tr -d ' ') $(grep -cvE '^200 ' latensi)"
putaran "daftar 20 buku" 1 "$U/v1/buku?per_halaman=20&tahun_min=[1-400]"
periksa "semua daftar terjawab" "400 0" "$(wc -l < latensi | tr -d ' ') $(grep -cvE '^200 ' latensi)"
putaran "campuran, 8 koneksi sekaligus" 8 "$U/v1/buku/[1-200]" "$U/v1/buku?halaman=[1-200]"
periksa "tidak ada yang putus saat paralel" "400 0" "$(wc -l < latensi | tr -d ' ') $(grep -cvE '^(200|404) ' latensi)"
AKHIR="$(rss_kb)"
echo "  memori: ${AWAL:-?} KB -> ${AKHIR:-?} KB setelah 1200 permintaan, $(($(date +%s) - MULAI)) detik"

# --- 9. pemeriksaan akhir ----------------------------------------------------
if [ -s bentuk_salah ]; then echo "  GAGAL balasan galat tidak seragam:"; cat bentuk_salah; GAGAL=1
else echo "  ok   semua balasan galat berbentuk sama"; fi
if grep -qF -e "$A" -e "$B" -e "$C" -e "$D" -e "$D2" server*.log; then echo "  GAGAL token bocor ke log"; GAGAL=1; else echo "  ok   log bebas token"; fi
if grep -q "galat tak terduga\|koneksi dilewati" server.log server2.log; then
    echo "  GAGAL ada galat server:"; grep -h "galat tak terduga\|koneksi dilewati" server.log server2.log; GAGAL=1; fi

if [ "$GAGAL" -eq 0 ]; then echo "api_perpustakaan.sh: SEMUA LULUS"; exit 0; fi
echo "api_perpustakaan.sh: ADA YANG GAGAL"
exit 1
