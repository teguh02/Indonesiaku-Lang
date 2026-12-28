<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: lama jawaban masuk yang sama di `catatan_app.idk`

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** Fase 13, contoh aplikasi

## Masalah

Contoh ini menyamakan pesan untuk nama asing dan sandi salah, tetapi hanya
menghitung hash bila namanya terdaftar. Orang menyalin contoh ini.

## Perubahan

Nama asing dibandingkan dengan `HASH_UMPAN` yang iterasinya sama, seperti di
`examples/administrasi_mahasiswa/`. Tidak dipindahkan ke pustaka: hanya aplikasi
yang tahu iterasi hash yang disimpannya.

## Pengujian

`tests/keamanan_app.sh` membandingkan nilai tengah 7 jawaban untuk nama
terdaftar dan nama asing.
