<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Perbaikan: `jaringan.unduh` ke tujuan ber-backslash di Windows

- **Status:** selesai
- **Target versi:** 1.9.0

## Masalah

`jaringan.unduh(url, "C:\\data\\a.txt")` gagal di Windows dengan "awalan tidak
boleh memuat pemisah jalur". Modul `jalur` hanya mengenal `/`, jadi seluruh
tujuan dianggap nama berkas saat berkas sementara dibuat.

## Keputusan

- Direktori dan nama dasar dihitung dari `jalur.dari_windows(tujuan)`, sama
  seperti `ftp.Klien.unduh`. Berlaku juga untuk `lanjutkan=benar`.
- Hanya di Windows. Di POSIX `\` adalah bagian sah dari nama berkas.
- Rename akhir dan `hasil["jalur"]` tetap memakai `tujuan` apa adanya.

## Uji

`tests/unduh_server.sh`: tujuan dengan pemisah khas OS, biasa dan
`lanjutkan=benar`, checksum, dan tidak ada berkas sementara tersisa.
