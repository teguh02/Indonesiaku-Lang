<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Perbaikan: `coba` dan closure di dalam generator dan panggilan balik

- **Status:** selesai
- **Target versi:** ditetapkan saat rilis berikutnya
- **Pemilik:** Teguh Rijanandi (dikerjakan oleh Claude Code)

Langkah 0 dari [`async_concurrency.md`](../async_concurrency.md), tetapi berguna
tanpa fitur itu.

## 1. Masalah

`docs/SPESIFIKASI.md` §10 menjanjikan semua galat runtime dapat ditangkap.
Closure juga dijanjikan memegang variabelnya sendiri. Lima keadaan melanggarnya:

- **G1.** `coba { x = 1 // 0 } kecuali e { ... }` di badan generator, fungsi
  yang dipanggil `peta`/`saring`, metode ajaib yang dipanggil dari C, atau badan
  modul `impor nama` tidak menangkap galat VM. Hanya `naikkan` yang tertangkap.
- **G1b.** Bila modul `impor nama` gagal dimuat, program keluar 70 tanpa pesan
  dan `coba` di pengimpor tidak menangkapnya.
- **G2.** Handler `coba` generator tertinggal di VM saat `hasilkan`, sehingga
  menangkap galat pemanggil, lalu hilang setelah generator dilanjutkan.
- **G3.** `hasilkan` menutup upvalue tanpa membukanya lagi, sehingga badan
  generator dan closure melihat dua variabel berbeda.

- **G3b.** `hentikan` dan `lanjut` membuang variabel lokal badan gelung tanpa
  menutup upvalue-nya, juga di fungsi biasa. Closure lalu membaca slot stack
  yang sudah dipakai nilai lain. Perbaikan G3 bergantung pada ini: upvalue
  basi tidak boleh ikut dipindahkan ke generator.

## 2. Sintaks usulan

Tidak ada sintaks baru.

## 3. Semantik

- Galat VM di kode yang dipanggil dari C ditangkap `kecuali` terdekat di kode
  itu. Bila tidak ada, galatnya diteruskan ke pemanggil seperti sebelumnya.
- Handler `coba` milik frame generator ikut dibekukan dan dipasang lagi.
- Variabel yang ditangkap closure tetap satu, sebelum dan sesudah `hasilkan`.
- Closure dari panggilan yang gagal tetap memegang nilai terakhir variabelnya.

`hasilkan` di dalam `coba ... akhirnya` tetap ditolak kompilator.

## 4. Rencana implementasi

| Bagian | Perubahan |
|---|---|
| `src/vm.c` | `runWithHandlers()` menggantikan gelung penangkap galat yang hanya ada di `interpret()`; dipakai juga oleh `callFromNative()` dan `resumeGenerator()`. `abortNested()` menyatukan tiga salinan pembersihan dan menutup upvalue sebelum stack diturunkan. `suspendFrameState()`/`resumeFrameState()` memindahkan handler dan upvalue. `OP_IMPORT_MODULE` menaikkan galat modul. |
| `src/compiler.c` | `emitPopLocal()` dipakai `endScope()` dan `popLocalsToDepth()`, sehingga setiap jalan keluar dari lingkup menutup variabel yang ditangkap. |
| `src/object.h`, `src/object.c` | `ObjGenerator` menyimpan daftar upvalue dan handler; `ObjUpvalue.slot` mencatat slot asalnya. |
| `src/memory.c` | Upvalue milik generator ditandai; larik handler dibebaskan. |

Selama tertunda, upvalue memakai salinannya sendiri (`closed`), bukan menunjuk
ke `ObjGenerator.slots`. Dengan begitu closure tetap sah walaupun generatornya
sudah dikumpulkan GC.

## 5. Pengujian

- Golden `examples/generator_coba_closure.idk`, yang berhenti dengan kode 70
  pada kasus pertama sebelum perbaikan.
- `tests/galat/impor_modul_gagal`, yang sebelumnya keluar 70 tanpa pesan.
- `GALAT-06` di ketiga berkas `docs/TESTING/`.
- Suite Windows dan Linux, serta ASan + UBSan + `-DDEBUG_STRESS_GC`.

## 6. Dampak dokumentasi & tooling

`CHANGELOG.md`, panduan §Generator, dan catatan di `AGENTS.md`. Tidak ada kata
kunci atau builtin baru, jadi ekstensi VS Code tidak berubah.

## 7. Risiko & alternatif

Program yang tanpa sengaja bergantung pada galat yang lolos dari `kecuali`
akan berubah perilaku. Itu perilaku yang dijanjikan spesifikasi, jadi dicatat
sebagai perbaikan, bukan perubahan yang merusak.
