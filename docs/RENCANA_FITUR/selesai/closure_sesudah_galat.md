<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Perbaikan: closure sesudah galat tak tertangkap

- **Status:** selesai
- **Target versi:** ditetapkan saat rilis berikutnya
- **Pemilik:** Teguh Rijanandi (dikerjakan oleh Claude Code)

## 1. Masalah

REPL dan host embedding tetap hidup sesudah galat tak tertangkap. Bila sebuah
fungsi menyimpan closure ke global lalu gagal, `reportError()` mengosongkan
tumpukan tanpa menutup upvalue. Closure itu tetap menunjuk slot tumpukan lama
dan membaca nilai apa pun yang kemudian ditaruh di sana.

## 2. Sintaks usulan

Tidak ada sintaks baru.

## 3. Semantik

Closure memegang nilai terakhir variabel yang ditangkapnya, sama seperti saat
fungsinya selesai normal. Dua closure atas variabel yang sama tetap berbagi.

## 4. Implementasi

`reportError()` memanggil `closeUpvalues(vm.stack)` sebelum `resetStack()`.
Tidak ditaruh di dalam `resetStack()`, karena `initVM()` juga memanggilnya saat
`vm.openUpvalues` dapat menunjuk objek runtime sebelumnya yang sudah dibebaskan.

## 5. Rencana uji

- `tests/repl_galat.sh`: `naikkan` dan galat VM di fungsi bertingkat, lewat REPL.
- `tests/embedding.sh`: dua closure yang berbagi variabel, lewat `indk_jalankan`.
- `CLI-20` di `docs/TESTING/`.
