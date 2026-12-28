<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Perbaikan: pesan templat untuk tag tanpa penutup

- **Status:** selesai
- **Target versi:** rilis berikutnya
- **Pemilik:** pemeliharaan modul `templat`

## 1. Masalah

`templat.urai("{% jika a %}y")` melaporkan `tag 'selain' tidak ditemukan`.
`selain` opsional; yang kurang adalah `akhirjika`. Penyebabnya, pesan memakai
tag pertama dari daftar tag penghenti (`["selain", "akhirjika"]`).

## 2. Perubahan

`_t_urai_blok()` di `pustaka/templat.idk` memakai tag terakhir di daftar itu,
yaitu penutup wajibnya. Tag lain hanya punya satu penghenti, jadi pesannya tetap.

## 3. Pengujian

Golden `examples/templat_dasar.idk`, `tests/templat_diagnosis.sh`, dan
`SSR-TPL-04` di ketiga berkas `docs/TESTING/`.
