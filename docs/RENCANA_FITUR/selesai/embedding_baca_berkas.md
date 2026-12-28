<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Perbaikan: `indk_jalankan_berkas` setara dengan `indk berkas.idk`

- **Status:** selesai
- **Target versi:** ditetapkan saat rilis berikutnya
- **Pemilik:** Teguh Rijanandi (dikerjakan oleh Claude Code)

## 1. Masalah

`indk_jalankan_berkas()` membaca berkas dengan `fopen` biasa. Akibatnya berkas
ber-BOM ditolak ("Karakter tidak dikenal"), `\r` bocor ke teks tiga kutip, jalur
di luar code page ANSI gagal dibuka di Windows, dan kode sesudah bita NUL
diam-diam tidak dijalankan.

## 2. Sintaks usulan

Tidak ada sintaks baru. Tanda tangan C dan kode hasil tidak berubah.

## 3. Semantik

- Jalur dalam UTF-8, isi dibaca seperti berkas skrip dan modul.
- Bita NUL menghasilkan `INDK_GALAT_KOMPILASI` dengan pesan di stderr.
- Di Windows, jalur yang gagal sebagai UTF-8 dicoba sebagai code page ANSI. Host
  API 1.0 yang meneruskan `argv[]` bergantung pada perilaku itu.

## 4. Implementasi

`src/indk_api.c` memakai `sistemBukaBerkas`, `sourceHasNul`, `stripUtf8Bom`, dan
`normalizeNewlines`. Berkas dibaca bertahap, karena di glibc direktori terbuka dengan
sukses dan `ftell` melaporkan ukuran yang tidak masuk akal.

## 5. Rencana uji

`tests/embedding.sh` bagian 3b: BOM, CRLF, jalur `日本 é/skrip ü.idk`, bita NUL,
berkas kosong, berkas 60 KB lebih, berkas tidak ada, direktori, dan jalur ANSI di Windows. Skrip itu
sudah termasuk OTO-50 di `docs/TESTING/`.
