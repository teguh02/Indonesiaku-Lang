#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Validasi aplikasi nyata: examples/administrasi_mahasiswa lewat HTTP sungguhan
# (docs/RENCANA_FITUR/validasi_aplikasi_nyata.md).
#
# Alur normal (masuk, CRUD, cari + halaman, unggah/unduh byte-identik, keluar,
# data bertahan setelah server dimulai ulang) DAN penolakannya (CSRF, peran,
# XSS, SQL injection, unggahan palsu, sesi lama, kuncian).
#
# Butuh curl (ada di Git Bash). Berkas dirujuk relatif dari $TMP karena jalur
# "/tmp/..." di dalam argumen -F tidak diterjemahkan Git Bash untuk curl.
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
INDK="$AKAR/indk"
PORT="${IDK_PORT_ADMINISTRASI:-18867}"
U="http://127.0.0.1:$PORT"
TMP="$(mktemp -d)"
SERVER_PID=""
cd "$AKAR" || exit 1

export ADMINISTRASI_DATA="$TMP/data" ADMINISTRASI_ITERASI=100000
SKRIP=examples/administrasi_mahasiswa/utama.idk

hentikan_server() { [ -n "$SERVER_PID" ] && { kill "$SERVER_PID"; wait "$SERVER_PID"; } 2>/dev/null; SERVER_PID=""; }
trap 'hentikan_server; rm -rf "$TMP"' EXIT

nyalakan_server() {
    (cd "$AKAR" && exec "$INDK" "$SKRIP" jalankan "$PORT") >>"$TMP/server.log" 2>&1 &
    SERVER_PID=$!
    for _ in $(seq 1 100); do
        curl -s -o /dev/null --max-time 2 "$U/masuk" && return 0
        sleep 0.1
    done
    echo "GAGAL: server tidak menyala"; cat "$TMP/server.log"; exit 1
}

GAGAL=0
periksa() {
    if [ "$2" = "$3" ]; then echo "  ok   $1"
    else echo "  GAGAL $1: harap '$2', dapat '$3'"; GAGAL=1; fi
}
memuat() {   # memuat NAMA POLA_TETAP -> badan respons terakhir memuatnya
    if grep -qF -- "$2" "$TMP/res"; then echo "  ok   $1"
    else echo "  GAGAL $1: '$2' tidak ada di respons"; GAGAL=1; fi
}
tanpa() {
    if grep -qF -- "$2" "$TMP/res"; then echo "  GAGAL $1: '$2' ada di respons"; GAGAL=1
    else echo "  ok   $1"; fi
}

# minta SESI [argumen curl...] JALUR -> cetak status; badan di res, header di kepala.
minta() {
    local sesi="$1"; shift
    local jalur="${!#}"
    curl -s --max-time 20 -b "$sesi.kuki" -c "$sesi.kuki" -D kepala -o res \
        -w '%{http_code}' "${@:1:$#-1}" "$U$jalur"
}
token() { sed -n 's/.*name="_csrf" value="\([0-9a-f]\{64\}\)".*/\1/p' res | head -1; }
sesi()  { awk '$6 == "sesi" { print $7 }' "$1.kuki"; }
tujuan() { tr -d '\r' < kepala | sed -n 's/^Location: //p'; }
masuk() {   # masuk SESI NAMA SANDI -> cetak status
    minta "$1" /masuk >/dev/null
    minta "$1" --data-urlencode "_csrf=$(token)" --data-urlencode "nama=$2" \
        --data-urlencode "sandi=$3" /masuk
}
segarkan() { minta "$1" /mahasiswa >/dev/null; token; }
simpan() {  # simpan SESI TOKEN NIM NAMA JALUR -> cetak status
    # Lewat berkas: argumen non-ASCII ke curl.exe rusak oleh code page Windows.
    printf '%s' "$4" > nama.txt
    minta "$1" --data-urlencode "_csrf=$2" --data-urlencode "nim=$3" \
        --data-urlencode "nama@nama.txt" --data-urlencode "surel=uji@contoh.id" \
        --data-urlencode "program_studi=Informatika" --data-urlencode "angkatan=2024" \
        --data-urlencode "status=aktif" "$5"
}

echo "administrasi_mahasiswa.sh: validasi aplikasi SSR"
command -v curl >/dev/null || { echo "GAGAL: butuh curl"; exit 1; }

# --- 0. penyiapan akun -------------------------------------------------------
for p in "ayu admin" "bima petugas" "citra pembaca"; do
    printf 'sandi-%s-uji\n' "${p% *}" | "$INDK" "$SKRIP" buat-pengguna ${p% *} ${p#* } >/dev/null \
        || { echo "GAGAL: buat-pengguna $p"; exit 1; }
done
printf 'pendek\n' | "$INDK" "$SKRIP" buat-pengguna dewi admin >/dev/null 2>&1
periksa "sandi pendek ditolak" 1 "$?"
printf 'sandi-dewi-uji\n' | "$INDK" "$SKRIP" buat-pengguna dewi raja >/dev/null 2>&1
periksa "peran asing ditolak" 1 "$?"

nyalakan_server
cd "$TMP" || exit 1

# --- 1. masuk ----------------------------------------------------------------
periksa "tanpa sesi dialihkan" "303 /masuk" "$(minta tamu /mahasiswa) $(tujuan)"
periksa "POST tanpa sesi ditolak" 403 "$(minta kosong -d nim=1 /mahasiswa)"
minta ayu /masuk >/dev/null
SID_AWAL="$(sesi ayu)"; TOKEN_AWAL="$(token)"
periksa "masuk tanpa token CSRF" 403 "$(minta ayu -d 'nama=ayu&sandi=sandi-ayu-uji' /masuk)"
periksa "masuk" "303 /mahasiswa" "$(masuk ayu ayu sandi-ayu-uji) $(tujuan)"
for a in HttpOnly SameSite=Strict; do
    periksa "kuki $a" 1 "$(grep -i '^Set-Cookie: sesi=' kepala | grep -c "$a")"
done
T="$(segarkan ayu)"
periksa "ID sesi diganti saat masuk" ya "$([ "$SID_AWAL" != "$(sesi ayu)" ] && echo ya)"
periksa "token CSRF diganti saat masuk" ya "$([ -n "$T" ] && [ "$TOKEN_AWAL" != "$T" ] && echo ya)"
periksa "ID sesi sebelum masuk mati" 303 \
    "$(curl -s -o /dev/null -w '%{http_code}' -H "Cookie: sesi=$SID_AWAL" "$U/mahasiswa")"
# Halaman masuk hanya memberi kuki baru bila ID yang dikirim tidak lagi dikenal.
periksa "ID sesi sebelum masuk dilupakan server" 1 \
    "$(curl -s -o /dev/null -D - -H "Cookie: sesi=$SID_AWAL" "$U/masuk" | grep -ci '^Set-Cookie: sesi=')"
periksa "aset dilayani" "200 text/css; charset=utf-8" \
    "$(curl -s -o /dev/null -w '%{http_code} %{content_type}' "$U/aset/gaya.css")"
minta ayu /mahasiswa >/dev/null
for h in "Content-Security-Policy: default-src 'none'" "X-Frame-Options: DENY" \
         "X-Content-Type-Options: nosniff" "Cache-Control: no-store"; do
    periksa "header ${h%%:*}" 1 "$(grep -cF "$h" kepala)"
done

# --- 2. CRUD dan validasi ----------------------------------------------------
periksa "tambah tanpa token CSRF" 403 "$(simpan ayu '' 2024000001 Penyusup /mahasiswa)"
periksa "token sesi lain ditolak" 403 "$(simpan ayu "$TOKEN_AWAL" 2024000001 Penyusup /mahasiswa)"
minta ayu /mahasiswa >/dev/null; tanpa "CSRF tidak meninggalkan data" Penyusup
periksa "tambah" "303 /mahasiswa/1" "$(simpan ayu "$T" 2024000001 'José Ñúñez ☕' /mahasiswa) $(tujuan)"
minta ayu /mahasiswa/1 >/dev/null; memuat "nama non-ASCII utuh" 'José Ñúñez ☕'
periksa "NIM ganda" 422 "$(simpan ayu "$T" 2024000001 Lain /mahasiswa)"
memuat "galat NIM ditampilkan" "sudah dipakai mahasiswa lain"
periksa "NIM bukan angka" 422 "$(simpan ayu "$T" "1' OR '1'='1" 'Isian "lama"' /mahasiswa)"
memuat "isian lama ter-escape di atribut" 'value="Isian &quot;lama&quot;"'
periksa "nama ber-NUL" 422 "$(minta ayu --data-binary "_csrf=$T&nim=2024000009&nama=a%00b&surel=u@contoh.id&program_studi=Informatika&angkatan=2024&status=aktif" /mahasiswa)"
periksa "pilihan di luar daftar" 422 "$(minta ayu --data-binary "_csrf=$T&nim=2024000009&nama=Ani&surel=u@contoh.id&program_studi=Sihir&angkatan=2024&status=aktif" /mahasiswa)"
periksa "ubah" 303 "$(simpan ayu "$T" 2024000001 'Jose Baru' /mahasiswa/1)"
minta ayu /mahasiswa/1 >/dev/null; memuat "perubahan tersimpan" '<h1>Jose Baru</h1>'
for j in /mahasiswa/999 /mahasiswa/abc /mahasiswa/1%20OR%201=1 /mahasiswa/99999999999999999999 /dokumen/1; do
    periksa "tidak ada: $j" 404 "$(minta ayu "$j")"
done

# --- 3. XSS dan SQL injection ------------------------------------------------
periksa "simpan nama ber-HTML" 303 "$(simpan ayu "$T" 2024000002 '<script>alert(1)</script>' /mahasiswa)"
minta ayu /mahasiswa >/dev/null
tanpa "tanpa <script> mentah" "<script>"; memuat "nama ter-escape" "&lt;script&gt;alert(1)"
periksa "simpan nama ber-SQL" 303 "$(simpan ayu "$T" 2024000003 "x'); DROP TABLE mahasiswa;--" /mahasiswa)"
periksa "cari ber-SQL" 200 "$(minta ayu "/mahasiswa?cari=%27%20OR%201%3D1--")"
memuat "injeksi lewat cari tidak cocok apa pun" "Tidak ada mahasiswa"
periksa "tabel tetap ada" 200 "$(minta ayu /mahasiswa)"; memuat "SQL tersimpan sebagai teks" "DROP TABLE"
minta ayu "/mahasiswa?cari=%22%3E%3Cimg%20src%3Dx%3E" >/dev/null; tanpa "XSS terpantul di kotak cari" "<img"
minta ayu "/mahasiswa?cari=%25" >/dev/null; memuat "% bukan wildcard" "Tidak ada mahasiswa"

# --- 4. pencarian dan halaman ------------------------------------------------
for i in $(seq 10 21); do simpan ayu "$T" "20250000$i" "Warga $i" /mahasiswa >/dev/null; done
minta ayu "/mahasiswa?cari=Warga" >/dev/null
memuat "halaman 1 dari 2" "Halaman 1 dari 2"; memuat "isi halaman 1" "Warga 19"; tanpa "batas halaman" "Warga 20"
minta ayu "/mahasiswa?cari=Warga&halaman=2" >/dev/null; memuat "isi halaman 2" "Warga 21"; tanpa "tidak berulang" "Warga 19"
minta ayu "/mahasiswa?cari=Warga&halaman=999" >/dev/null; memuat "halaman kelewatan digeser" "Halaman 2 dari 2"
for h in 0 -1 abc 99999999999999999999; do
    periksa "halaman=$h ditolak" 400 "$(minta ayu "/mahasiswa?halaman=$h")"
done
minta ayu "/mahasiswa?cari=2024000002" >/dev/null; memuat "cari lewat NIM" "&lt;script&gt;"

# --- 5. unggah berkas --------------------------------------------------------
# PNG diawali byte 0x89, byte lanjutan UTF-8: kasus yang dulu merusak berkas.
{ printf '\211PNG\r\n\032\n'; head -c 300000 /dev/urandom; printf '\r\n--batas\r\n\r\n\200\r\n'; } > foto.png
printf '%%PDF-1.7\n%%\342\343\317\323\n' > surat.pdf
printf '<script>alert(1)</script>' > jahat.png
unggah() { minta "$1" -F "_csrf=$2" -F "dokumen=@$3;filename=\"$4\"" /mahasiswa/1/dokumen; }
AWAL=$(date +%s)
periksa "unggah PNG 300 KB" 303 "$(unggah ayu "$T" foto.png '../../aset/<b>;foto.png')"
periksa "unggah biner tidak menahan server" ya "$([ $(($(date +%s) - AWAL)) -lt 10 ] && echo ya)"
minta ayu /mahasiswa/1 >/dev/null
memuat "nama asli tanpa direktori, ter-escape" '>&lt;b&gt;;foto.png</a>'
periksa "unduh" 200 "$(minta ayu /dokumen/1)"
periksa "isi unduhan byte-identik" "$(cksum < foto.png)" "$(cksum < res)"
periksa "unduhan sebagai lampiran" 1 "$(grep -c '^Content-Disposition: attachment; filename="dokumen-1.png"' kepala)"
periksa "tipe dari isi" 1 "$(grep -c '^Content-Type: image/png' kepala)"
periksa "nama di disk acak" 1 "$(ls data/dokumen | grep -cE '^[0-9a-f]{32}$')"
periksa "HTML menyamar PNG" 415 "$(unggah ayu "$T" jahat.png foto.png)"
periksa "tanpa berkas" 422 "$(minta ayu -F "_csrf=$T" /mahasiswa/1/dokumen)"
periksa "unggah tanpa token CSRF" 403 "$(unggah ayu "" surat.pdf surat.pdf)"
{ printf '%%PDF-'; head -c 524288 /dev/zero; } > besar.pdf
periksa "berkas di atas batas" 413 "$(unggah ayu "$T" besar.pdf besar.pdf)"
periksa "yang ditolak tidak tersimpan" 1 "$(ls data/dokumen | wc -l | tr -d ' ')"
periksa "dokumen tak terbaca tanpa masuk" 303 "$(minta tamu /dokumen/1)"
periksa "dokumen bukan aset" 404 "$(curl -s -o /dev/null -w '%{http_code}' --path-as-is "$U/aset/../templat/dasar.html")"
periksa "unggah PDF" 303 "$(unggah ayu "$T" surat.pdf surat.pdf)"
periksa "hapus dokumen" 303 "$(minta ayu -d "_csrf=$T" /dokumen/2/hapus)"
periksa "dokumen terhapus dari disk" 1 "$(ls data/dokumen | wc -l | tr -d ' ')"

# --- 6. peran ----------------------------------------------------------------
periksa "petugas masuk" 303 "$(masuk bima bima sandi-bima-uji)"; TB="$(segarkan bima)"
periksa "petugas boleh ubah" 303 "$(simpan bima "$TB" 2024000001 'Diubah Bima' /mahasiswa/1)"
periksa "petugas tidak boleh hapus" 403 "$(minta bima -d "_csrf=$TB" /mahasiswa/1/hapus)"
periksa "token admin di sesi petugas" 403 "$(simpan bima "$T" 2024000001 Penyusup /mahasiswa/1)"
periksa "pembaca masuk" 303 "$(masuk citra citra sandi-citra-uji)"; TC="$(segarkan citra)"
periksa "pembaca boleh melihat" 200 "$(minta citra /mahasiswa/1)"
periksa "pembaca tidak boleh menambah" 403 "$(simpan citra "$TC" 2024000008 Selundup /mahasiswa)"
periksa "pembaca tidak boleh mengunggah" 403 "$(unggah citra "$TC" surat.pdf surat.pdf)"
periksa "pembaca tidak melihat formulir" 403 "$(minta citra /mahasiswa/baru)"
# Perubahan peran berlaku pada sesi yang sedang hidup.
(cd "$AKAR" && printf 'sandi-bima-baru\n' | "$INDK" "$SKRIP" buat-pengguna bima pembaca >/dev/null)
periksa "peran dicabut seketika" 403 "$(simpan bima "$TB" 2024000001 Lagi /mahasiswa/1)"

# --- 7. hapus, keluar, kuncian -----------------------------------------------
periksa "admin menghapus" 303 "$(minta ayu -d "_csrf=$T" /mahasiswa/1/hapus)"
periksa "mahasiswa hilang" 404 "$(minta ayu /mahasiswa/1)"
periksa "dokumennya ikut hilang" "404 0" "$(minta ayu /dokumen/1) $(ls data/dokumen | wc -l | tr -d ' ')"
SID="$(sesi ayu)"
periksa "keluar tanpa token" 403 "$(minta ayu -d x=1 /keluar)"
periksa "keluar" 303 "$(minta ayu -d "_csrf=$T" /keluar)"
periksa "sesi mati di server" 303 "$(curl -s -o /dev/null -w '%{http_code}' -H "Cookie: sesi=$SID" "$U/mahasiswa")"

masuk tebak ayu salah-sekali >/dev/null
periksa "sandi salah" 401 "$(masuk tebak ayu salah-sekali)"
periksa "nama asing" 401 "$(masuk tebak2 takdikenal salah-sekali)"
memuat "pesan tidak membedakan nama" "Nama atau sandi salah."
for _ in 1 2 3; do masuk tebak ayu salah-sekali >/dev/null; done
periksa "kuncian berlaku walau sandi benar" 429 "$(masuk tebak ayu sandi-ayu-uji)"
periksa "pengguna lain tidak terkunci" 303 "$(masuk citra2 citra sandi-citra-uji)"

# --- 8. data bertahan, sesi tidak --------------------------------------------
hentikan_server; export ADMINISTRASI_PROXY=127.0.0.1; nyalakan_server
periksa "sesi hilang setelah mulai ulang" 303 "$(minta citra2 /mahasiswa)"
masuk citra3 citra sandi-citra-uji >/dev/null
minta citra3 "/mahasiswa?cari=Warga" >/dev/null; memuat "data bertahan" "Halaman 1 dari 2"

# --- 9. di belakang reverse proxy --------------------------------------------
# Kuncian per alamat klien: penyerang tidak bisa mengunci akun orang lain.
# Entri kiri X-Forwarded-For ditulis klien, jadi memalsukannya tidak menolong.
masuk_dari() { # SESI SANDI X-Forwarded-For
    minta "$1" /masuk >/dev/null
    minta "$1" -H "X-Forwarded-For: $3" --data-urlencode "_csrf=$(token)" -d nama=ayu \
        --data-urlencode "sandi=$2" /masuk
}
for i in 1 2 3 4 5; do masuk_dari jahat salah-sekali "198.51.100.$i, 203.0.113.9" >/dev/null; done
periksa "alamat penyerang terkunci" 429 "$(masuk_dari jahat sandi-ayu-uji '198.51.100.77, 203.0.113.9')"
periksa "pemilik akun tidak ikut terkunci" 303 "$(masuk_dari ayu2 sandi-ayu-uji 192.0.2.4)"

if grep -q "sandi-\|$T" server.log; then echo "  GAGAL rahasia bocor ke log"; GAGAL=1; else echo "  ok   log bebas sandi dan token"; fi
if grep -q "aplikasi: " server.log; then echo "  GAGAL ada galat 500:"; grep "aplikasi: " server.log; GAGAL=1; fi

if [ "$GAGAL" -eq 0 ]; then echo "administrasi_mahasiswa.sh: SEMUA LULUS"; exit 0; fi
echo "administrasi_mahasiswa.sh: ADA YANG GAGAL"
exit 1
