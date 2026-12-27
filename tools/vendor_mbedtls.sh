#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Mengambil ulang mbedTLS yang di-vendor ke src/vendor/mbedtls/.
#
# Kenapa skrip, bukan salin-tempel sekali jalan: kode pihak ketiga di dalam
# repo adalah utang keamanan. Saat ada CVE, seseorang harus bisa menaikkan
# versi tanpa menebak-nebak berkas mana yang dulu disalin. Jalankan:
#
#     bash tools/vendor_mbedtls.sh            # versi terkunci di bawah
#     MBEDTLS_VERSI=3.6.9 bash tools/vendor_mbedtls.sh   # menaikkan versi
#
# Sesudah menaikkan versi, WAJIB perbarui MBEDTLS_SHA256 di bawah dengan nilai
# resmi dari halaman rilis mbedTLS -- jangan menyalin nilai yang dicetak skrip
# ini, karena itu berarti mempercayai berkas yang baru saja diunduh.
set -euo pipefail

MBEDTLS_VERSI="${MBEDTLS_VERSI:-3.6.8}"
# sha256 tarball rilis resmi mbedtls-3.6.8.tar.bz2
MBEDTLS_SHA256="${MBEDTLS_SHA256:-bc54b818e87f49c0b3281dd85d24adaede0e63b4e822e3fbd49c005a38b9595b}"

akar="$(cd "$(dirname "$0")/.." && pwd)"
tujuan="$akar/src/vendor/mbedtls"
kerja="$(mktemp -d)"
trap 'rm -rf "$kerja"' EXIT

arsip="mbedtls-$MBEDTLS_VERSI.tar.bz2"
url="https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-$MBEDTLS_VERSI/$arsip"

echo "Mengunduh $url"
curl -fsSL -o "$kerja/$arsip" "$url"

echo "Memeriksa sha256"
echo "$MBEDTLS_SHA256  $kerja/$arsip" | sha256sum -c - || {
  echo "GAGAL: sha256 tidak cocok. Arsip TIDAK dipakai." >&2
  echo "Jika ini karena menaikkan versi, perbarui MBEDTLS_SHA256 dari" >&2
  echo "halaman rilis resmi, bukan dari berkas yang baru diunduh." >&2
  exit 1
}

tar xjf "$kerja/$arsip" -C "$kerja"
sumber="$kerja/mbedtls-$MBEDTLS_VERSI"

# Hanya tiga hal yang dibutuhkan: implementasi, header, dan lisensi.
# Sisanya (tes, program contoh, skrip CMake, dokumentasi) sengaja TIDAK
# di-vendor supaya permukaan audit sekecil mungkin.
rm -rf "$tujuan"
mkdir -p "$tujuan"
cp -R "$sumber/library" "$tujuan/library"
cp -R "$sumber/include" "$tujuan/include"
cp "$sumber/LICENSE" "$tujuan/LICENSE"
rm -f "$tujuan/include/CMakeLists.txt" "$tujuan/library/CMakeLists.txt"
rm -f "$tujuan/library/Makefile"

# CCM dibuang dari pohon vendor, bukan sekadar dinonaktifkan lewat
# src/mbedtls_user_config.h. Alasannya: pemindai kode statis (CodeQL) membaca
# berkas yang ADA DI REPO, bukan yang benar-benar dikompilasi, jadi ccm.c tetap
# menghasilkan temuan meski tak pernah ikut build. Temuan pada kode mati
# melatih orang mengabaikan pemindai.
#
# Aman karena klien HTTPS kita memakai TLS 1.3 (AES-GCM / ChaCha20-Poly1305);
# CCM tak pernah dipakai. Kalau suatu saat perlu, hapus baris ini DAN
# #undef MBEDTLS_CCM_C di src/mbedtls_user_config.h.
rm -f "$tujuan/library/ccm.c"

echo "$MBEDTLS_VERSI" > "$tujuan/VERSI"

echo "Selesai: $tujuan ($(ls "$tujuan"/library/*.c | wc -l) berkas .c)"
echo "Jangan lupa: jalankan 'make clean && make' lalu tests/test_all.sh"
