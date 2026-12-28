<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: FFI (memanggil pustaka C dari Indonesiaku)

- **Status:** usulan, menunggu keputusan pemilik proyek (§9). Tidak ada kode.
- **Fase:** 15 langkah 3 dan 4 (`docs/ROADMAP.md`)
- **Tanggal:** 2026-12-27
- **Rekomendasi:** jangan membuat FFI sekarang. Kemampuan C baru tetap masuk
  lewat *vendoring* (pola K18), dan API embedding diperluas bertahap. Pintu
  untuk modul native dibuka lagi hanya bila syarat di §8 terpenuhi.

## 1. Masalah

Skrip `.idk` tidak bisa memanggil pustaka C yang belum dikompilasi ke dalam
`indk`. Sebaliknya, program C bisa memuat Indonesiaku dan mendaftarkan fungsinya
([`09_EMBEDDING.md`](../../website/panduan/09_EMBEDDING.md)), tetapi itu
menuntut program host sendiri.

Yang perlu dijawab bukan "apakah FFI bisa dibuat", melainkan "siapa yang
membutuhkannya". Kebutuhan C yang pernah muncul di proyek ini:

| Kebutuhan | Penyelesaian | Butuh FFI? |
|---|---|---|
| SQLite | `src/sqlite3.c` di-*vendor* (K18) | Tidak |
| TLS, kriptografi | mbedTLS di-*vendor* | Tidak |
| zlib/ZIP | miniz di-*vendor* | Tidak |
| MySQL, PostgreSQL, Redis, SMTP, FTP | Protokol ditulis di `.idk` di atas soket | Tidak |
| SSH/SFTP (Fase 17 langkah 5–6) | Belum ada; kandidat libssh2 | Tidak: libssh2 punya backend mbedTLS, yang sudah kita sertakan |
| Argon2id, Ed25519 (Fase 18 langkah 5) | Belum ada | Tidak: pustaka kecil, bisa di-*vendor* |
| GUI | Ditutup permanen ([`gui.md`](gui.md)) | Dulu satu-satunya alasan kuat |

Tidak ada satu pun kebutuhan terbuka yang hanya bisa diselesaikan FFI. Pencarian
di isu GitHub repo (`ffi`, `libffi`, `ctypes`, `dlopen`) juga tidak menemukan
permintaan, per 27 Desember 2026.

## 2. Pilihan

| | A. FFI umum (libffi) | B. Modul native dimuat dinamis | C. Embedding + *vendoring* | D. Proses terpisah |
|---|---|---|---|---|
| Contoh sejenis | `ctypes`, PHP FFI, `node:ffi` | Node-API, ekstensi PHP/Python | Keadaan sekarang | `proses.jalankan` |
| Yang menulis C | Tidak ada; tipe ditulis di `.idk` | Penulis modul | Proyek ini atau pemilik host | Tidak ada |
| Salah tanda tangan | Memori rusak, tidak terdeteksi | Ditangkap kompiler C | Ditangkap kompiler C | Tidak mungkin |
| Crash di pustaka C | Mematikan `indk` | Mematikan `indk` | Mematikan `indk`, tetapi kodenya kita uji | `indk` selamat |
| Biner yang dibagikan | Tidak ada, tetapi pustaka C harus terpasang | Satu per platform per modul | Tidak ada | Program harus terpasang |
| Dependensi baru | libffi, berisi assembly per arsitektur | Tidak ada | Tidak ada | Tidak ada |
| API baru yang dibekukan | Bahasa deklarasi tipe C | ABI modul | Tambahan kecil `indk_*` | Tidak ada |
| `--sandbox` | Harus ditolak seluruhnya | Harus ditolak seluruhnya | Tidak ada jalur baru | Sudah ditolak |
| WASM (Fase 16) | Tidak berlaku | Tidak berlaku | Berlaku | Tidak berlaku |

Biaya panggilan, diukur di mesin pengembangan (Ubuntu 24.04 di WSL, GCC 13.3,
`-O2`): memanggil fungsi C terdaftar sekitar 23 ns, menjalankan
proses kosong sekitar 1,1 ms (terbaik dari tiga; 20 juta dan 1.000 kali). Selisih ini penting hanya untuk panggilan kecil yang sangat
sering, dan pustaka seperti itu justru yang paling mudah di-*vendor*.

## 3. Fakta yang membentuk pilihan

1. **Biner `indk` tidak mengekspor simbol apa pun untuk modul.** Pada build
   Linux saat ini `nm -D indk` tidak memuat satu pun `indk_*`. Pilihan B
   menuntut `-rdynamic` (yang juga membocorkan sekitar 2.000 simbol internal,
   SQLite, dan mbedTLS ke modul) atau tabel fungsi yang diserahkan saat memuat.
   Windows tidak punya padanan langsung untuk cara pertama, jadi hanya tabel
   fungsi yang seragam di tiga OS.
2. **Satu modul berarti sedikitnya empat biner.** Rilis dan image kita memakai
   Linux glibc, Linux musl (Alpine), macOS arm64, dan Windows MinGW. Modul glibc
   tidak bisa dimuat di image Alpine.
3. **musl tidak pernah melepas pustaka.** `dlclose` di musl tidak melakukan
   apa-apa, dan konstruktor hanya berjalan sekali
   ([wiki musl](https://wiki.musl-libc.org/functional-differences-from-glibc.html)).
   "Muat ulang modul" tidak bisa dijanjikan.
4. **Bahasa lain membatasinya.** PHP membatasi FFI ke CLI dan berkas *preload*
   secara bawaan
   ([`ffi.enable`](https://www.php.net/manual/en/ffi.configuration.php)).
   `node:ffi` masih eksperimental dan ditolak model izin Node tanpa
   `--allow-ffi` ([Node.js](https://nodejs.org/api/ffi.html)).
5. **Callback adalah bagian terburuk di semua implementasi.** Manual PHP
   menyatakan callback FFI tidak didukung di semua platform libffi, tidak
   efisien, dan bocor sampai akhir permintaan
   ([contoh callback](https://www.php.net/manual/en/ffi.examples-callback.php)).
   Dokumentasi `ctypes` memperingatkan bahwa callback yang terkumpul GC
   menjatuhkan program
   ([ctypes](https://docs.python.org/3/library/ctypes.html)).
6. **Satu server web = satu proses.** Kesalahan memori di pustaka C mematikan
   semua permintaan, bukan satu permintaan seperti pada PHP-FPM.

## 4. Konversi nilai

Kontrak ini berlaku untuk perluasan API embedding (pilihan C) dan menjadi dasar
modul native bila kelak dibuka.

| Indonesiaku | C | Aturan |
|---|---|---|
| `kosong` | tanpa isi | Bukan `NULL` untuk teks; diperiksa terpisah |
| `logika` | `bool` | Persis; angka tidak dianggap logika |
| `bulat` | `int64_t` | Persis. Ke tipe lebih sempit wajib diperiksa, di luar rentang = `GalatLuapan` |
| `desimal` | `double` | Persis. `bulat` → `double` hanya bila diminta |
| `teks` | `const char*` + panjang bita | UTF-8, boleh memuat NUL, jadi panjang selalu ikut. Penunjuk berlaku selama fungsi berjalan |
| teks dari C | disalin | UTF-8 divalidasi; tidak sah = `GalatNilai` |
| data biner | `uint8_t*` + panjang | Daftar bulat 0..255, sama dengan modul `aliran`; disalin |
| `daftar`, `tupel` | panjang + ambil per indeks | Tidak ada penunjuk ke larik internal: ia pindah saat daftar tumbuh |
| `kamus` | ambil per kunci, telusuri per indeks | Urutan sisip. Pencarian bisa menjalankan `_hash_`/`_sama_` milik pengguna, jadi bisa menaikkan galat |
| `himpunan`, objek, fungsi, generator | pegangan buram | Hanya bisa disimpan, dikembalikan, atau dipanggil |

**Tidak ada konversi rekursif otomatis** daftar/kamus ke struct C. Struktur
bersarang bisa merujuk dirinya sendiri, dan salinan dalam tidak punya batas
memori. Pilihan A justru membutuhkannya, berikut `struct`, `union`, perataan,
dan bitfield per platform.

## 5. Galat, GC, dan callback

**Galat.** Fungsi C menaikkan galat lewat fungsi yang menandai galat tertunda
(mekanisme `nativeRaise` yang ada), lalu mengembalikan `kosong`. Tidak ada
`longjmp`: fungsi C harus sempat membebaskan sumber dayanya. Setiap operasi yang
bisa menjalankan kode pengguna mengembalikan status, dan galat tertunda pertama
tidak ditimpa. `errno`/`GetLastError` dibaca oleh kode C sendiri, bukan VM.

**Pengakaran GC.** Hari ini aturannya sederhana karena API publik tidak bisa
membuat objek ([`KEBIJAKAN_ABI.md`](../KEBIJAKAN_ABI.md) §4). Begitu bisa:

| Cara | Penilaian |
|---|---|
| Host memanggil `push`/`pop` seperti kode internal | Ditolak: satu `pop` terlupa merusak stack VM |
| **Lingkup otomatis**: semua objek yang dibuat selama satu pemanggilan diakar-kan sampai fungsi kembali | Dipilih. Sulit salah; harganya memori sementara lebih lama hidup |
| **Pegangan tetap** (`tahan`/`lepas`) untuk yang disimpan melewati pemanggilan | Dipilih sebagai pelengkap. Kebocoran menjadi tanggung jawab host dan bisa dihitung saat `indk_selesai()` |

Pembagian ini sama dengan *handle scope* dan *reference* di
[Node-API](https://nodejs.org/api/n-api.html). Lingkup itu harus menempel pada
pemanggilan, bukan pada `vm`, karena Fase 20 memberi setiap tugas stack sendiri.

**Callback** (C memanggil fungsi Indonesiaku):

1. Hanya selama fungsi C yang menerimanya masih berjalan, dan hanya di utas VM.
   Itu cukup untuk `qsort`-style dan kait kemajuan.
2. Lewat `callFromNative`, jadi terkena `NATIVE_CALL_MAX` (200) dan galatnya
   menjadi galat tertunda; kode C wajib memeriksanya sebelum melanjutkan.
3. Tidak bisa menyerahkan giliran tugas `asinkron`: ada frame C di bawahnya,
   sama dengan aturan `peta` di Fase 20.
4. Callback yang disimpan pustaka C dan dipanggil belakangan, atau dari utas
   lain, **tidak didukung**. Pustaka seperti itu dibungkus dengan antrean di
   sisi C yang diperiksa skrip.

Pilihan A tidak bisa menegakkan butir 1 dan 4: ia menyerahkan alamat fungsi
buatan ke pustaka yang perilakunya tidak diketahui.

## 6. Keamanan dan `--sandbox`

- Kode native berjalan dengan hak penuh proses. Tidak ada pemeriksaan di VM yang
  bisa membatasinya, jadi satu-satunya kebijakan `--sandbox` yang benar adalah
  **menolak pemuatan dengan `GalatIzin` sebelum pustaka dibuka**. Memeriksa
  sesudahnya terlambat: konstruktor pustaka berjalan saat dimuat.
- Playground menjalankan kode publik dengan `--sandbox`. Satu jalur yang lolos
  berarti eksekusi kode native di kontainernya.
- **FFI membatalkan jaminan modul lain.** `impor` sebuah paket yang bisa memuat
  pustaka setara dengan memasang biner. `indk paket` hari ini memverifikasi
  checksum sumber `.idk` yang bisa dibaca; biner tidak bisa ditinjau dengan cara
  itu dan butuh persetujuan per paket di manifest.
- Nama pustaka tanpa jalur lengkap membuka pembajakan DLL/`LD_LIBRARY_PATH`.
  Bila kelak dibuka: jalur absolut saja, tanpa pencarian.
- Dengan pilihan A, satu salah ketik tipe di skrip menjadi tulisan ke memori
  sembarang. Hari ini kelas bug itu hanya mungkin lewat cacat VM, bukan lewat skrip.
- Pilihan C tidak menambah permukaan serangan bagi skrip.

## 7. Beban pemeliharaan

| | A. libffi | B. Modul native | C. Embedding diperluas |
|---|---|---|---|
| Kode pihak ketiga | libffi dengan assembly x86-64 (SysV dan Win64) dan arm64 (Apple) | Tidak ada | Tidak ada |
| Perbedaan OS | ABI pemanggilan, variadik Apple arm64, memori eksekusi untuk callback | `dlopen`/`LoadLibraryW`, ekspor simbol, glibc lawan musl | Tidak ada yang baru |
| Uji baru | Matriks tipe × ABI × OS; ASan tidak melihat kesalahan tipe | Modul contoh dibangun di setiap OS, modul versi lama dimuat biner baru | `tests/abi.sh` dan `tests/embedding.sh` yang sudah ada |
| Dibekukan sampai v2.0 | Sintaks tipe, tata letak struct | ABI modul, pencarian, format paket biner | Beberapa fungsi `indk_*` |
| Laporan bug | Crash di pustaka orang lain | Crash di modul orang lain | Crash di kode kita |

## 8. Rekomendasi

**Pilih C, dengan D untuk program yang sudah ada. Tolak A. Tunda B.**

1. **Sekarang:** tidak ada FFI. Kebutuhan C berikutnya (SSH/SFTP, Argon2id)
   dinilai dengan ukuran K18: sumber bisa disertakan, lisensi cocok, terawat,
   dan dibangun di tiga OS. Hasilnya bekerja bagi semua pengguna tanpa memasang
   apa pun.
2. **Bila ada host C nyata yang memintanya:** API 1.x ditambah bertahap untuk
   membaca teks, lalu menaikkan galat, lalu membuat teks dan koleksi beserta
   lingkup pengakaran §5. Ini berguna sendiri, dan juga prasyarat pilihan B.
3. **Pilihan B dibuka lagi hanya bila semuanya terpenuhi:**
   - sedikitnya dua kebutuhan nyata yang gagal ukuran K18 (terlalu besar,
     lisensi tidak cocok, atau hanya tersedia sebagai biner) dan tidak cukup
     dengan proses terpisah;
   - langkah 2 sudah dirilis dan ABI-nya bertahan sedikitnya satu rilis minor;
   - manajer paket punya persetujuan eksplisit untuk paket berisi biner;
   - ada yang memelihara modul contoh di empat platform.
   Bentuknya: tabel fungsi berversi (`INDK_API_VERSI`) yang diserahkan ke satu
   titik masuk, tanpa ekspor simbol biner, hanya jalur absolut, ditolak
   `--sandbox`, dan tidak pernah dilepas.

**Mengapa A ditolak, bukan ditunda.** Nilainya adalah akses ke pustaka apa pun
tanpa menulis C, dan pemakai terbesarnya adalah GUI, yang sudah di luar ruang
lingkup. Untuk web/server, ia menukar satu jaminan yang dipunyai semua program
`.idk` hari ini (skrip tidak bisa merusak memori) dengan kemudahan yang belum
diminta.

**Yang dikorbankan rekomendasi ini:** pengguna yang butuh pustaka C khusus hari
ini harus menulis host C, memanggil program terpisah, atau mengusulkan
*vendoring*. Itu lebih lambat bagi mereka daripada FFI.

## 9. Keputusan untuk pemilik proyek

| No. | Pertanyaan | Saran |
|---|---|---|
| F1 | Apakah FFI umum gaya `ctypes`/libffi ditutup, seperti GUI? | Ya, tutup |
| F2 | Apakah modul native dimuat dinamis ditunda dengan syarat §8 butir 3? | Ya, tunda dengan syarat itu |
| F3 | Apakah *vendoring* (ukuran K18) menjadi jalur resmi kemampuan C baru, termasuk SSH/SFTP? | Ya |
| F4 | Apakah API embedding diperluas (baca teks, naikkan galat, lalu koleksi) sekarang atau menunggu pemakai? | Tunggu pemakai nyata |
| F5 | Bila koleksi dibuka ke C, apakah pengakarannya lingkup otomatis + pegangan tetap (§5)? | Ya |
| F6 | Apakah `--sandbox` menolak semua pemuatan kode native tanpa daftar izin? | Ya, tanpa pengecualian |
| F7 | Apakah Fase 14 langkah 5 (template ekstensi native C) diganti template **host C** sampai F2 berubah? | Ya |
| F8 | Apakah Fase 15 boleh dinyatakan selesai untuk butir FFI setelah F1–F2 disetujui? | Ya, dengan status "diputuskan tidak dibuat" |

Setelah disetujui, F1, F2, F3, dan F6 dicatat di
[`03_KEPUTUSAN_DESAIN.md`](../ANALISIS/03_KEPUTUSAN_DESAIN.md), dan
`docs/ANALISIS/04_TEKNIK_LANJUTAN.md` §11 disesuaikan.
