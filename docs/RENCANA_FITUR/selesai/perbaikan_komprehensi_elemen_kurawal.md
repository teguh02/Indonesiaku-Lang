<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Perbaikan: komprehensi dengan elemen berakhiran `}`

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** pemeliharaan kompilator

## 1. Masalah

`fungsi f(x) { kembalikan [{"a": e} untuk e dalam x] }` membuat `indk periksa`
melaporkan `e` tidak pernah dipakai. Penyebabnya bukan di linter.
`prescanFunctionBody` mengenali pernyataan `untuk` (K21) dari token sebelumnya,
dan `}` penutup literal kamus tampak sama dengan `}` penutup blok. Akibatnya
fungsi mendapat slot lokal `e` yang tidak pernah diisi, sehingga nama global `e`
terbaca `kosong` di fungsi itu.

## 2. Perubahan

- `src/compiler.c`: prescan mencatat apakah setiap `{` yang terbuka adalah
  literal atau blok. `untuk` di dalam `(`, `[`, atau `{` literal selalu milik
  komprehensi. Badan `fungsi`/`kelas` bersarang sudah dilewati, jadi tidak ada
  pernyataan di dalam kurung. `{` sesudah `selain` adalah literal bila `selain`
  itu milik ekspresi `a jika c selain b`.
- `src/compiler.c`: pelewatan `fungsi` bersarang tidak lagi berhenti di `{` milik
  nilai bawaan parameter (`fungsi(o = {}) { ... }`).
- `src/periksa.c`: penyaring `variabelKomprehensi()` untuk gejala yang sama di
  `indk periksa --produksi` dihapus karena tidak lagi diperlukan.

## 3. Pengujian

- Golden `examples/komprehensi_elemen_kurawal.idk`: kamus di daftar, di kamus,
  di argumen, bertingkat, banyak baris, fungsi anonim, sesudah
  `selain`, dan parameter dengan bawaan kamus; juga pernyataan
  `untuk` sesudah blok, yang harus tetap mengisi variabel fungsi.
- `tests/lint/komprehensi_elemen_kurawal`.
- `indk periksa` dan `indk --dis` dibandingkan di seluruh `.idk` repo dengan
  biner sebelum perbaikan: hanya tiga berkas berbeda, masing-masing kehilangan
  satu salah lapor.
- `ULG-04` di ketiga berkas `docs/TESTING/`.

## 4. Risiko

Program yang membaca `kosong` dari nama global akibat bug ini akan membaca nilai
globalnya. Itu perilaku yang dijanjikan K3/K21.
