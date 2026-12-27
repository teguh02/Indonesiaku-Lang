<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: penangan rute yang menaikkan nilai selain Galat

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** temuan validasi aplikasi nyata (Fase 11)

## Masalah

`app.tangani()` menangkap galat penangan dengan `kecuali Galat`. `naikkan`
menerima nilai apa pun, jadi `naikkan "teks"` lolos: `app.galat()` tidak
dipanggil, dan `app.jalankan()` menutup koneksi tanpa balasan.

## Perbaikan

Klausa tersebut menjadi `kecuali e`. `penangan(req, e)` menerima nilai yang
dinaikkan apa adanya, jadi penangan yang membaca `e.pesan` perlu memeriksa
tipenya bila aplikasinya menaikkan teks.

## Pengujian

Golden `web_galat_teks`: teks, angka, dan galat VM.
