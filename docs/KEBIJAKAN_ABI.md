<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Kebijakan ABI API embedding C

Berlaku untuk `src/indk.h` dan `libindk.a` sejak API 1.1. Panduan pemakaiannya
ada di [`09_EMBEDDING.md`](../website/panduan/09_EMBEDDING.md); batas satu
runtime per proses diputuskan di K22
([`03_KEPUTUSAN_DESAIN.md`](ANALISIS/03_KEPUTUSAN_DESAIN.md)).

## 1. Yang dijamin

Selama `INDK_API_MAYOR` sama, program yang sudah dikompilasi tetap berjalan
sesudah ditaut ulang dengan `libindk.a` yang lebih baru, dan sumbernya tetap
bisa dikompilasi dengan header yang lebih baru.

| Bagian | Jaminan |
|---|---|
| Fungsi `indk_*` di `src/indk.h` | Nama, tanda tangan, dan arti nilai kembali |
| `IndkHasil` | Nilai yang ada tidak berubah. Nilai baru boleh ditambah, jadi host membandingkan dengan `INDK_OK` |
| `IndkFungsiC` | Tanda tangan dan masa berlaku argumennya (§4) |
| `Value` | Ukuran 16 bita, `type` di 0, `as` di 8, dan nilai tag `VAL_BOOL` 0, `VAL_KOSONG` 1, `VAL_NUMBER` 3, `VAL_INT` 4, `VAL_OBJ` 5. Hanya platform 64-bit |
| `IS_BOOL`, `IS_KOSONG`, `IS_INT`, `IS_FLOAT`, `IS_NUMBER`, `IS_OBJ`, `AS_BOOL`, `AS_INT`, `AS_NUMBER`, `BOOL_VAL`, `INT_VAL`, `NUMBER_VAL`, `KOSONG_VAL` | Nama dan arti |

`Value` ikut dijamin karena ia dikirim menurut nilai dan makronya tertanam di
program host. Mengubah tata letaknya (misalnya NaN-boxing) berarti API mayor
baru.

**Tidak dijamin**, walau terlihat dari `indk.h` atau ada di arsip:

- isi `Obj`, `ObjString`, dan semua tipe di `object.h`/`vm.h`; variabel `vm`;
- `VAL_TAKTERISI`/`TAKTERISI_VAL`, `AS_OBJ`, `OBJ_VAL`, `ValueArray`, dan fungsi
  lain di `value.h` serta `common.h`;
- teks pesan di stderr, dan bentuk teks nilai dari `indk_ambil_global_teks`
  selain yang diatur `docs/SPESIFIKASI.md`;
- simbol tanpa awalan `indk_`. Saat ini ada sekitar 2.000 simbol global di
  `libindk.a`: SQLite, mbedTLS, miniz, dan ratusan nama internal seperti `vm`,
  `push`, `pop`, dan `compile`. Host yang mendefinisikan nama yang sama gagal
  ditaut.

## 2. Nomor versi

`INDK_API_VERSI` = `INDK_API_MAYOR` × 1000 + `INDK_API_MINOR`, terpisah dari
`INDK_VERSION` karena bahasa berubah jauh lebih sering daripada API ini.

| Pertanyaan | Cara |
|---|---|
| Header mana yang dipakai mengompilasi? | `#if INDK_API_VERSI >= 1001` |
| Header sebelum ada versi API (1.0)? | `#ifndef INDK_API_VERSI` |
| Pustaka mana yang tertaut? | `indk_api_versi()` |
| Apakah keduanya cocok? | `indk_api_cocok()`: mayor sama dan minor pustaka tidak lebih lama |

| API | Rilis | Isi |
|---|---|---|
| 1.0 | `v1.5.0` sampai `v1.8.0` | tujuh fungsi pertama |
| 1.1 | belum dirilis | `INDK_API_*`, `indk_api_versi()`, `indk_api_cocok()`; pemanggilan bersarang ditolak alih-alih merusak VM |

Versi yang belum dirilis boleh terus ditambah tanpa menaikkan minor lagi.

## 3. Aturan mengubah

**Menambah (minor):**

1. Tambahkan deklarasi di `src/indk.h` dengan awalan `indk_`/`INDK_`, nilai
   galat yang jelas, dan aturan kepemilikan di komentarnya.
2. Naikkan `INDK_API_MINOR` bila versi sekarang sudah dirilis.
3. Tambahkan barisnya ke `tests/abi/simbol.txt` dan tanda tangannya ke
   `tests/abi/tata_letak.c`.
4. Perbarui tabel §2, panduan 9.9, dan `CHANGELOG.md`.

Struct baru yang terlihat host harus *opaque*, atau diawali medan ukuran yang
diisi host, supaya bisa bertambah tanpa memutus.

**Menghapus atau mengubah arti (mayor):**

1. Tandai usang di header dan `CHANGELOG.md` (⚠️), sebutkan penggantinya, dan
   pertahankan perilakunya sedikitnya dua rilis minor bahasa.
2. Penghapusan hanya terjadi di rilis mayor bahasa (`v2.0.0`), bersama
   `INDK_API_MAYOR` baru, panduan migrasi, dan host beku baru di `tests/abi/`.

**Bug:** memperbaiki perilaku yang sebelumnya merusak memori atau tidak
terdefinisi bukan perubahan ABI, tetapi tetap dicatat di `CHANGELOG.md`.

## 4. Kepemilikan memori

| Data | Pemilik | Berlaku sampai |
|---|---|---|
| Teks yang diberikan ke `indk_*` (`sumber`, `jalur`, `nama`) | Host; pustaka menyalin yang ia perlukan | Host boleh membebaskannya begitu fungsi kembali |
| Hasil `indk_versi()` | Pustaka, statis | Selamanya; jangan dibebaskan |
| Penyangga `indk_ambil_global_teks` | Host | Selalu ber-NUL bila hasilnya `true`; dipotong per bita |
| Larik `argumen` fungsi C | VM | Fungsi kembali |
| `Value` ber-`IS_OBJ` | GC | Fungsi kembali. Tidak boleh disimpan di variabel statis, struct host, atau utas lain |
| `Value` bukan objek | Disalin menurut nilai | Selamanya |
| Penunjuk fungsi dari `indk_daftar_fungsi` | Host | Harus tetap sah sampai `indk_selesai()` |

Host tidak punya cara mengakar-kan objek GC. Ini disengaja: selama API publik
tidak bisa membuat objek, satu-satunya objek yang dipegang host adalah argumen,
dan argumen sudah diakar-kan oleh VM selama pemanggilan. API pembuat objek baru
boleh ditambah hanya bersama aturan pengakaran
([`ffi.md`](RENCANA_FITUR/ffi.md) §5).

## 5. Siklus hidup, panggilan bersarang, dan utas

- Urutannya `indk_mulai()` → pemakaian → `indk_selesai()`, boleh diulang
  berurutan. `indk_versi()`, `indk_api_versi()`, dan `indk_api_cocok()` tidak
  butuh runtime.
- **Satu utas pada satu waktu.** Memanggil bergiliran dari utas berbeda sah asal
  host yang mengunci: VM tidak memakai penyimpanan per utas. Perilaku ini diuji
  (`tests/abi/host.cpp`), jadi memakai `_Thread_local` untuk keadaan VM kelak
  adalah perubahan mayor.
- **Dari dalam fungsi C yang dipanggil skrip**, `indk_jalankan` dan
  `indk_jalankan_berkas` mengembalikan `INDK_GALAT_RUNTIME`,
  `indk_daftar_fungsi` tidak mendaftar, dan ketiganya menulis sebabnya ke
  stderr. `indk_ambil_global_teks` boleh. `indk_mulai` dan
  `indk_selesai` tidak boleh.
- **`longjmp` dan exception C++ tidak boleh melewati** frame `indk_*`.
- **Tugas kooperatif (Fase 20, K23) tidak mengubah kebijakan ini.** Semua tugas
  berjalan di utas pemanggil. Fungsi C milik host yang memblokir menahan semua
  tugas, dan larik `argumen` bisa berada di stack tugas mana pun, jadi aturan
  masa berlakunya sama.
- **Yang tetap mengakhiri proses host:** `keluar()` di skrip, kehabisan memori,
  dan bug internal VM. Skrip tidak tepercaya dijalankan sebagai proses
  terpisah, bukan di dalam host.

- **Efek di seluruh proses host:** `indk_mulai()` memanggil `srand()`, skrip yang
  memakai soket membuat `SIGPIPE` diabaikan (POSIX), dan `argumen` tidak ada.

- **Cacat yang diketahui sesudah `INDK_GALAT_RUNTIME`:** fungsi anonim yang
  disimpan ke global sebelum galat tak tertangkap kehilangan variabel lokal yang
  ditangkapnya (`resetStack()` di `src/vm.c` tidak menutup upvalue). Memanggilnya
  di `indk_jalankan` berikutnya memberi nilai yang salah. Global biasa aman.
- **`indk_jalankan_berkas` belum setara dengan `indk berkas.idk`:** berkas
  ber-BOM ditolak, CRLF tidak dinormalkan, dan jalur di luar code page ANSI
  gagal dibuka di Windows. Sampai diperbaiki, baca sendiri berkasnya lalu pakai
  `indk_jalankan`.

## 6. Kompiler dan platform

`libindk.a` adalah arsip statis, jadi host dan pustaka harus memakai ABI C
platform yang sama. Tidak ada `.so`/`.dll` yang diterbitkan.

| Lingkungan | Pustaka | Host | Dibuktikan oleh |
|---|---|---|---|
| Linux x86-64, glibc | GCC 12, Clang 18 | GCC 12/14, Clang 16/18, C dan C++ | CI, job `abi`, juga ASan + UBSan + GC stres |
| Linux x86-64, glibc | GCC 11, GCC 12 | kompiler bawaan runner | CI, job `test-linux` |
| Linux x86-64, musl | GCC Alpine | GCC/G++ Alpine | CI, job `test-musl` |
| macOS arm64 | Apple Clang | Apple Clang C dan C++ | CI, job `test-macos` |
| Windows x64 | GCC MinGW-w64 | GCC/G++ MinGW-w64 | CI, job `test-windows` |
| MSVC, `clang-cl`, 32-bit | — | — | Tidak didukung |

Standar host: C11, GNU11, C17, C23, C++11, C++17, dan C++20. Sebelum C++20,
makro `*_VAL` memakai ekstensi yang diterima GCC dan Clang, jadi
`-pedantic-errors` menolaknya. Host tidak boleh memakai `-fshort-enums` atau
`-fpack-struct`.

Dijalankan langsung pada 27 Desember 2026: GCC 14.2 MinGW-w64 di Windows 11 dan
GCC 13.3 di Ubuntu 24.04 (WSL). Baris Clang, musl, dan macOS baru terbukti
setelah CI branch ini berjalan.

## 7. Penjaga otomatis

`tests/abi.sh`, dijalankan `tests/test_all.sh` di Linux dan macOS serta job
Windows:

| Bagian | Menangkap |
|---|---|
| `tests/abi/simbol.txt` | Simbol publik yang hilang, bertambah, atau bocor tanpa awalan, dan versi yang lupa dinaikkan |
| `tests/abi/tata_letak.c` | Tanda tangan, nilai enum, dan tata letak `Value`, saat kompilasi |
| `tests/abi/host_beku_1_0.c` | Program lama: deklarasi API 1.0 disalin beku, tanpa `indk.h` |
| `tests/abi/host.cpp` | Host C++ dan pemanggilan bergiliran antar utas |
| Sabotase bawaan | Empat kerusakan header disengaja harus terdeteksi |

Bila uji ini merah, jangan menyesuaikan daftarnya lebih dulu. Putuskan dulu
apakah perubahannya memang tambahan (§3) atau pemutusan.
