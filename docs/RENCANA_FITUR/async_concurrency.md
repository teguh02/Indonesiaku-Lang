<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: I/O asinkron dan konkurensi (Fase 20)

- **Status:** disetujui (27 Desember 2026; P1, P2, P4 di §11), sedang dikerjakan
- **Target versi:** ditetapkan saat disetujui (`docs/ROADMAP.md` menyebut `v1.15.0`)
- **Pemilik:** Teguh Rijanandi
- **Cakupan dokumen:** langkah 1–3 Fase 20 di roadmap. Kemajuan per langkah ada di §9.

## 0. Ringkasan

**Rekomendasi: penjadwal tugas kooperatif di dalam VM. Setiap tugas punya
stack dan frame sendiri, dan berpindah hanya saat menunggu soket atau
`henti()`.** API-nya modul pustaka `asinkron`, tanpa kata kunci baru.

- Fungsi biasa bisa ditunda tanpa ditulis ulang. Driver `pg`, `my`, dan klien
  HTTP yang ditulis dalam `.idk` di atas `soket_*` ikut mendapat manfaatnya.
- Generator `hasilkan` **tidak cocok** jadi dasarnya: hanya satu frame yang
  dibekukan, `akhirnya` dilarang, dan ada tiga cacat yang terbukti (§3.2).
- Proses worker tetap berguna untuk memakai banyak inti CPU, tetapi tidak
  menyelesaikan klien lambat dan WebSocket. Itu lapisan berikutnya.
- Purwarupa buangan (sekitar 220 baris C) menguatkan pilihan ini. Dengan 5
  klien diam, satu `GET` turun dari 9,9 detik ke 0,6 ms. Untuk penangan yang
  menunggu layanan lain 50 ms, hasilnya naik dari 19 ke 373 permintaan/detik.
- Biayanya nyata: penangan yang berbagi keadaan bisa saling menyela, dan kerja
  CPU panjang (`hash_sandi`, 1,5 detik) tetap membekukan semua tugas.

## 1. Masalah

`app.jalankan()` di `pustaka/web.idk` melayani satu koneksi sampai selesai
sebelum memanggil `soket_terima()` lagi. Akibatnya:

1. **Klien diam menahan semua orang** sampai `batas_waktu` (bawaan 10 detik).
   Lima klien diam menahan server sampai 50 detik.
2. **Menunggu layanan lain berarti menganggur.** Kueri 50 ms membatasi server
   ke kira-kira 20 permintaan/detik walau CPU kosong.
3. **WebSocket mustahil untuk lebih dari satu klien.** Satu koneksi yang hidup
   lama memakai seluruh server.

## 2. Audit keadaan sekarang

Nama fungsi mengacu ke `main` pada commit `8b82416`.

### 2.1 VM: frame, stack, dan jalur masuk ke `run()`

| Bagian | Keadaan | Arti untuk konkurensi |
|---|---|---|
| `VM vm` (`src/vm.h`) | Global tunggal; `frames[FRAMES_MAX]` (1000) dan `stack[STACK_MAX]` (256.000 `Value`) tertanam di dalamnya | Hanya ada satu konteks eksekusi. Keputusan K22 mempertahankan satu runtime per proses |
| `CallFrame.slots`, `TryHandler.stackTop`, `ObjUpvalue.location` | Penunjuk mutlak ke `vm.stack` | Stack tugas tidak boleh dipindah atau di-`realloc` tanpa menulis ulang ketiganya |
| `run()` | Memegang `frame` lokal; panggilan `.idk` ke `.idk` tidak menambah stack C | Selama rantai panggilannya murni `.idk`, tugas bisa ditinggalkan dengan `return` biasa |
| `callFromNative()` | Memanggil `run()` lagi dari C, dibatasi `vm.exitFrame` dan `NATIVE_CALL_MAX` (200) | Selama frame C ini hidup, tugas **tidak bisa** ditunda |
| `resumeGenerator()` | Juga memanggil `run()` lagi dan menaikkan `vm.nativeCallDepth` | Sama: badan generator berjalan di atas frame C |
| `throwValue()` | Tidak melewati `vm.exitFrame` | Batas galat per konteks sudah tersedia |
| `interpret()` | Satu-satunya tempat yang mengubah `runtimeErrorPending` menjadi lompatan ke `kecuali` | Setiap konteks baru butuh gelung penggerak yang sama (lihat G1) |

Yang masuk lewat `callFromNative()` antara lain `peta`/`saring` di
`src/native.c` dan metode ajaib yang dipanggil dari C (`_teks_`, `_sama_`).
Penangan rute dan middleware `web.idk` dipanggil oleh `.idk`, jadi aman.

### 2.2 Generator `hasilkan`

`OP_YIELD` menyalin slot **satu** frame ke `ObjGenerator.slots[GEN_SLOTS_MAX]`
(64), lalu `resumeGenerator()` menyalinnya kembali. Batas yang tertulis di
`src/object.h`: `hasilkan` hanya sah langsung di badan generator, tidak di
fungsi pembantunya. `yieldStatement()` di `src/compiler.c` juga menolak
`hasilkan` di dalam `coba` yang punya `akhirnya`.

Tidak ada cara mengirim nilai atau galat **ke dalam** generator, dan nilai
`kembalikan` dibuang.

### 2.3 Akar GC

`markRoots()` di `src/memory.c` menandai `vm.stack` sampai `vm.stackTop`,
closure di `vm.frames`, dan `vm.openUpvalues`. Konteks tertunda tidak terlihat
dari sana. Setiap tugas wajib menandai stack, frame, daftar upvalue terbuka,
generator aktif, hasil, dan galatnya sendiri. Terlewat satu berarti
use-after-free yang hanya terlihat dengan `-DDEBUG_STRESS_GC`.

`ObjUpvalue` terbuka menunjuk ke stack tugas. Memori stack itu baru boleh
dibebaskan sesudah semua upvalue-nya ditutup dengan `closeUpvalues()`.

### 2.4 Operasi yang memblokir

| Operasi | Tempat | Bisa ditunggu dengan `poll`? |
|---|---|---|
| `accept`, `recv`, `send` | `nativeFnSoketTerima`, `nativeFnSoketBaca`, `nativeFnSoketBacaBita`, `nativeFnSoketBacaKepala`, `nativeFnSoketTulis` | Ya |
| `connect` | `nativeFnSoketSambung` | Ya, dengan mode nonblocking. Sekarang tanpa batas waktu sama sekali |
| `getaddrinfo` (DNS) | `nativeFnSoketSambung` | **Tidak** |
| Handshake/baca/tulis TLS | `src/tls.c` | Ya, tetapi gelung `WANT_READ`/`WANT_WRITE` di sana memakai `continue`, yang menjadi putaran sibuk pada soket nonblocking. Data yang sudah didekripsi juga tidak terlihat oleh `poll` |
| `henti()` | `nativeFnHenti` | Ya, sebagai timer |
| SQLite | `sqlite3_step`, `sqlite3_busy_timeout` di `src/db.c` | **Tidak** |
| Berkas biasa | `src/native.c`, `src/sistem.c` | **Tidak** (`poll` selalu bilang siap) |
| Proses anak | `nativeFnJalankanProses` (`waitpid`, `WaitForSingleObject(INFINITE)`) | **Tidak** secara seragam |
| PBKDF2 | `web.hash_sandi()` (600.000 iterasi) | **Tidak**, ini kerja CPU |
| PostgreSQL, MySQL | `pustaka/pg.idk`, `pustaka/my.idk`, murni di atas `soket_*` | **Ya, tanpa mengubah driver**, kecuali memakai TLS |

### 2.5 Gelung server web

- `Aplikasi._id_terakhir` ditulis `tangani()` lalu dibaca lagi untuk header
  `X-Request-ID` dan oleh `_catat()`. Aman hanya karena satu permintaan pada
  satu waktu. Dengan purwarupa, **18 dari 20** respons serentak membawa ID
  milik permintaan lain.
- `TokoSesi` dan `PembatasPercobaan` memakai kamus biasa. Potongan kode tanpa
  I/O tetap atomik pada model kooperatif, tetapi pola "baca, tunggu, tulis"
  tidak.
- `listen(s, 16)` di `nativeFnSoketDengar` terlalu kecil untuk server serentak.

## 3. Bukti: apakah generator bisa jadi dasar korutin?

### 3.1 Yang bekerja

Beralih antar-generator murah: kira-kira 570 ns per langkah.

### 3.2 Tiga cacat yang ditemukan pada `main`

> **Sudah diperbaiki** (langkah 0, `selesai/perbaikan_generator_coba_closure.md`).
> Uraian di bawah menggambarkan perilaku sebelum perbaikan.

Semua direproduksi dengan biner yang tidak diubah. Ini **bug yang sudah ada**,
bukan akibat rancangan ini, dan layak diperbaiki apa pun modelnya.

**G1. `coba` di dalam generator atau panggilan balik `peta` tidak menangkap
galat VM.** `naikkan` tertangkap, tetapi galat dari `runtimeError()` langsung
keluar ke pemanggil C, karena hanya `interpret()` yang melanjutkannya:

```indonesiaku
fungsi g() {
    coba { x = 1 // 0 } kecuali e { cetak("tertangkap") }
    hasilkan 7
}
untuk x dalam g() { cetak(x) }     # berhenti: Pembagian dengan nol.
```

**G2. Handler `coba` tidak ikut dibekukan.** `OP_YIELD` meninggalkan
`vm.tryHandlers` milik generator, sehingga galat pemanggil tertangkap di badan
generator yang sedang tertunda:

```indonesiaku
fungsi g() {
    coba {
        coba { hasilkan 1  hasilkan 2 } kecuali a { }
    } kecuali e { cetak("SALAH TANGKAP:", e) }
}
fungsi u() { untuk x dalam g() { naikkan "dari pemanggil" } }
coba { u() } kecuali e { cetak(e) }     # SALAH TANGKAP: dari pemanggil
```

Kebalikannya juga terjadi: `naikkan` di dalam `coba` sesudah generator
dilanjutkan tidak tertangkap oleh `kecuali` miliknya.

**G3. Closure terputus dari variabelnya.** `OP_YIELD` menutup upvalue, jadi
sesudah dilanjutkan, badan generator dan closure melihat dua variabel berbeda.
Python membagi satu variabel.

### 3.3 Kesimpulan

Setelah G1–G3 diperbaiki pun, batas pokoknya tetap: penundaan hanya dari satu
frame. `soket_baca()` di dalam `pg._ambil()` di dalam `kueri()` di dalam
penangan tidak bisa menunda. Semua lapisan itu harus ditulis ulang menjadi
generator, dan tanpa `akhirnya` soket tidak bisa dijamin tertutup.

## 4. Perbandingan model

| Kriteria | A. Event loop + korutin di atas generator | B. Tugas kooperatif, stack sendiri | C. Proses worker |
|---|---|---|---|
| Kerumitan VM | Sedang: perbaiki G1–G3, tambah kirim nilai/galat, `akhirnya`, delegasi antar-generator | Sedang: pisahkan konteks dari `VM`, satu objek heap baru, titik tunda di jalur panggilan native | Rendah di VM, tinggi di `sistem.c` |
| Risiko GC | Rendah (`ObjGenerator` sudah ditandai) | Sedang: akar baru per tugas. Lolos stress GC + ASan di purwarupa | Tidak ada |
| Kode pustaka lama | Harus ditulis ulang; fungsi terbelah dua jenis | **Tidak berubah** | Tidak berubah |
| Klien lambat | Selesai | Selesai | Tidak: N klien diam menghabiskan N worker |
| Banyak koneksi hidup (WebSocket) | Bisa | Bisa, sekitar 10 KB per tugas terukur | Satu proses per koneksi |
| Fungsi memblokir (DNS, SQLite, berkas) | Membekukan semua | Membekukan semua, kecuali dipindah ke pekerja C (§7) | Hanya satu worker tertahan |
| Banyak inti CPU | Tidak | Tidak | **Ya** |
| Windows | `WSAPoll` | `WSAPoll` | Tanpa `fork`; berbagi soket butuh `WSADuplicateSocket` |
| Linux/macOS | `poll` | `poll` | `fork`, sinyal, pengawas proses |
| Bahaya baru untuk pengguna | Titik sela terlihat (`hasilkan`) | Titik sela tidak terlihat di kode | Keadaan di memori tidak terbagi (sesi, pembatas) |

Alternatif yang ditolak:

- **Utas OS dengan VM bersama atau per-utas.** Menuntut GC aman-utas atau
  membongkar `VM vm` global, yaitu pilihan 1 yang sudah ditolak K22.
- **Stack C per tugas** (Fibers di Windows, `ucontext` di POSIX). Paling
  bebas, karena `peta()` pun bisa menunda. Namun butuh kode per platform dan
  anotasi ASan. Dukungan `ucontext` di musl, yang dipakai image Alpine kita,
  **belum diperiksa** dan perlu dipastikan bila opsi ini dibuka lagi.
- **`epoll`/`kqueue`/IOCP.** Tiga implementasi untuk masalah yang belum ada.
  `poll` cukup sampai kira-kira seribu koneksi.

## 5. Purwarupa dan pengukuran

Purwarupa model B dibuat di luar repo dan **tidak untuk di-merge**. Isinya
sekitar 220 baris tambahan: konteks terpisah dari `VM`, dua native
`_tugas_buat`/`_tugas_jalankan`, gelung `poll`, dan titik tunda pada
`soket_terima`, `soket_baca`, `soket_baca_bita`, `soket_tulis`, `henti`.

**Cara ukur.** WSL2 (Ubuntu 24.04, kernel 6.6, 16 inti logis), GCC `-O2`,
klien `ab` lewat loopback, `batas_waktu=10` kecuali disebut lain. Aplikasi yang
sama dijalankan lewat `app.jalankan()` dan lewat gelung tugas. `/hulu` membuka
soket ke server tiruan yang menjawab sesudah 50 ms. Mesin dipakai bersama
sesi lain, jadi angka `/hai` sangat berderau.

| Skenario | Sinkron | 4 proses sinkron | Tugas (purwarupa) |
|---|---|---|---|
| Satu `GET /hai` saat 5 klien diam (`batas_waktu=2`) | 9,87 s | – | – |
| Sama, `batas_waktu=10` | – | – | **0,6 ms** |
| Satu `GET /hai` saat 40 klien diam (`batas_waktu=2`) | – | 17,8 s | – |
| Satu `GET /hai` saat 1000 klien diam | – | – | **2,0 ms** |
| `/hulu`, 20 serentak (median 3 putaran) | 19,4/s, p50 925 ms | 68/s, p50 280 ms (1 putaran) | **373/s, p50 53 ms** |
| `/hulu`, 100 serentak + 1000 klien diam | – | – | 1364/s, p50 54 ms, p99 1070 ms |
| `/hai`, 20 serentak (median 5 putaran) | 7653/s (5262–8544) | 9811/s (1 putaran) | 5172/s (4449–9322) |

Di Windows 11 dengan 5 klien diam dan `batas_waktu=2`: 9,83 s sinkron, 5 ms
dengan tugas. macOS **belum diukur**.

Hal lain yang terbukti:

- **Mode sinkron tidak berubah:** 344 dari 344 golden dan tes galat lulus pada
  biner purwarupa. Uji CPU murni tidak melambat (233 ms lawan 278 ms; selisih
  sebesar ini kemungkinan efek tata letak kode, bukan perbaikan).
- **Galat dan pembersihan benar:** `kecuali` menangkap galat VM dan `akhirnya`
  berjalan walau tugas pernah ditunda di dalam `coba`. Closure tetap berbagi
  variabel. G1–G3 tidak muncul.
- **Memori:** 1000 koneksi diam menambah RSS sekitar 10 MB.
- **GC:** contoh tugas dan server dengan klien yang putus lolos
  `-DDEBUG_STRESS_GC` + ASan + UBSan (deteksi kebocoran dimatikan pada uji
  server karena prosesnya dihentikan paksa).
- **Beban `/hai`:** median lebih rendah dari sinkron tetapi rentangnya tumpang
  tindih. Anggap ada biaya sampai diukur ulang di mesin sepi. Jangan mengklaim
  penangan tanpa I/O menjadi lebih cepat.

Purwarupa juga menemukan dua jebakan yang mengubah rancangan:

1. **Mengulang opcode tidak aman.** Purwarupa memundurkan `ip` lalu mengulang
   `OP_CALL`. Lewat `OP_INVOKE` (`diri.tidur(0.05)` dengan `tidur = henti`,
   pola yang dipakai `pustaka/penjadwal.idk`), kode sesudahnya berjalan dua
   kali. Rancangan final memanggil ulang **native-nya**, bukan opcode-nya.
2. **`henti()` di dalam `peta()` tidak bisa ditunda.** Lima tugas yang
   masing-masing menunggu 0,2 detik selesai dalam 0,3 detik bila langsung, tetapi
   1,1 detik lewat `peta()`. Hasilnya benar, hanya tidak serentak.

## 6. Rekomendasi dan desain

**Pilih B sekarang, lalu C di atasnya bila banyak inti memang dibutuhkan.**
B menyelesaikan ketiga masalah di §1 tanpa membelah pustaka menjadi versi
sinkron dan asinkron.

### 6.1 Penundaan dan pelanjutan

- Field eksekusi `VM` (frame, stack, handler `coba`, `nativeCallDepth`,
  `currentGenerator`, `exitFrame`, `openUpvalues`) dipindah ke `KonteksVm`.
  `vm.konteks` memegang konteks aktif; menukar tugas berarti menukar isinya.
- Tugas adalah objek heap `OBJ_TUGAS` dengan stack berukuran **tetap**
  (usulan 128 frame dan 8192 slot). Ukuran tetap menjaga penunjuk di §2.1.
  Melampauinya menaikkan `GalatRekursi`.
- Native yang harus menunggu mengisi "tunggu fd/timer" pada tugas lalu kembali.
  Semua jalur pemanggil native (`OP_CALL`, `OP_CALL_BERNAMA`, `OP_INVOKE`,
  `OP_SUPER_INVOKE`) memeriksanya. Callee dan argumen tetap di stack tugas, jadi
  tetap terjangkau GC.
- Saat dilanjutkan, native yang sama dipanggil lagi dengan argumen yang sama.
  Kemajuan sebagian (byte yang sudah terkirim, kepala HTTP yang baru separuh)
  disimpan di tugas, bukan di variabel C.
- Tugas boleh ditunda hanya jika `nativeCallDepth` sama dengan nilai dasarnya.
  Selain itu operasi memblokir seperti sekarang (keputusan P3).
- Di luar tugas tidak ada yang berubah: `soket_baca()` memblokir seperti v1.

### 6.2 Penjadwalan

- Satu gelung: hitung timer terdekat, `poll`/`WSAPoll`, lalu jalankan setiap
  tugas siap satu giliran.
- Tugas yang soketnya selalu siap wajib menyerah sesudah sejumlah operasi I/O
  berturut-turut (usulan 64), supaya satu unggahan cepat tidak membuat yang lain
  kelaparan.
- Tidak ada preemption. Gelung hitung murni menahan semua tugas; `henti(0)`
  menyerahkan giliran secara sukarela. Preemption di `OP_LOOP` ditolak karena
  membuat setiap baris menjadi titik sela.
- Timer memakai jam monotonik. Bahasa ini belum punya yang cocok: `jam()` adalah
  waktu CPU dan `waktu()` beresolusi satu detik.

### 6.3 Semantik galat

- Gelung penggerak tugas memakai fungsi yang sama dengan `interpret()`, supaya
  galat VM tertangkap `kecuali` di dalam tugas. Fungsi bersama ini sekaligus
  dasar perbaikan G1.
- Galat yang tidak tertangkap disimpan di tugas dan dinaikkan di `tunggu()` atau
  kelompoknya. Tidak pernah hilang diam-diam.

**Jebakan macOS.** `send()` di macOS mengabaikan `MSG_DONTWAIT` saat buffer kirim
penuh, jadi satu pengiriman besar menghentikan seluruh gelung. Karena itu selain
di Linux, `kirimTanpaTunggu()` menyetel `O_NONBLOCK` di sekitar `send()`. Buffer
soket macOS juga jauh lebih kecil daripada Linux: dua sisi yang sama-sama menulis
data besar sampai habis sebelum membaca akan saling menunggu selamanya. Tulis dan
baca di tugas yang berbeda, seperti di golden `tugas_soket`.

`poll()` macOS juga berbeda bila satu fd muncul dua kali: hanya entri terakhir
yang dilaporkan, sehingga tugas lain di soket yang sama kelaparan. Karena itu
gelung memberi satu entri per fd dengan minat digabung, di semua OS.

`accept()` macOS yang gagal karena fd habis menutup koneksinya, bukan
mengembalikannya ke antrean. Di dalam tugas, `soket_terima()` di macOS karena itu
memeriksa dulu apakah masih ada fd, supaya "koneksi baru ditunda" tetap benar.

## 7. Fungsi yang tetap memblokir

| Operasi | V1 | V2 |
|---|---|---|
| Soket TCP polos, `henti()`, `connect` | Menunda tugas | – |
| TLS | Memblokir, didokumentasikan | Menunda tugas; periksa data tersisa di mbedTLS sebelum `poll` |
| DNS | Memblokir. Pakai IP atau cache resolver lokal | Kolam utas C |
| PBKDF2 (`hash_sandi`: 1,5 s di Windows) | Memblokir | Kolam utas C |
| Proses anak | Memblokir | Kolam utas C |
| SQLite | Memblokir; kueri pendek dan `busy_timeout` kecil | Diputuskan sesudah diukur; koneksi harus dimiliki satu pekerjaan pada satu waktu |
| Berkas biasa | Memblokir | Tidak direncanakan |

"Kolam utas C" berarti utas yang **tidak pernah menyentuh objek VM**: masukan
disalin ke memori `malloc`, hasilnya disalin balik oleh utas utama. Dengan
batas itu GC tidak perlu aman-utas dan K22 tetap berlaku. Syaratnya: konteks
acak bersama di `src/native.c`, yang komentarnya sudah menyebut butuh kunci bila
ada utas, tidak dipakai dari kolam.

## 8. Usulan API

Modul `asinkron` di `pustaka/asinkron.idk`, di atas native internal berawalan
`_tugas_`. Nama mengikuti `docs/ANALISIS/07_KATALOG_PUSTAKA_STANDAR.md`. Semua
contoh di bagian ini **rancangan** dan belum bisa dijalankan.

```indonesiaku
impor asinkron

fungsi utama() {
    hasil = asinkron.kelompok(fungsi(k) {
        a = k.mulai(fungsi() { kembalikan ambil("/pengguna") })
        b = k.mulai(fungsi() { kembalikan ambil("/pesanan") })
        kembalikan [a.tunggu(), b.tunggu()]
    })
    cetak(hasil)
}
asinkron.jalankan(utama)
```

| API | Arti |
|---|---|
| `asinkron.jalankan(kerja)` | Menjalankan gelung sampai `kerja` selesai; mengembalikan hasil atau menaikkan galatnya. Bersarang → `GalatNilai` |
| `asinkron.kelompok(kerja, batas=0)` | Memanggil `kerja(k)` dan baru kembali sesudah semua anak selesai. `batas` membatasi anak serentak; `k.mulai()` menunggu tempat kosong (backpressure) |
| `k.mulai(kerja, nama=kosong)` | Memulai tugas, mengembalikan `Tugas` |
| `t.tunggu()` | Hasil tugas, atau menaikkan galatnya |
| `t.batalkan()` | Meminta pembatalan. Aman dipanggil berulang atau sesudah selesai |
| `t.selesai()` | `benar` bila sudah berakhir |
| `asinkron.batas_waktu(detik, kerja)` | Hasil `kerja()`, atau `GalatBatasWaktu` sesudah membatalkannya |
| `asinkron.lindungi(detik, kerja)` | Menjalankan pembersihan ber-I/O (misalnya `ROLLBACK`) walau tugas dibatalkan, paling lama `detik` |
| `app.jalankan(port, ..., serentak=1)` | `1` = gelung lama persis. Lebih dari 1 = koneksi dilayani sebagai tugas, paling banyak sekian |

Aturan:

- **Tugas selalu milik kelompok.** Tidak ada tugas lepas di V1, jadi tidak ada
  tugas yatim, galat hilang, atau soket yang tertinggal.
- **Galat pertama membatalkan saudara-saudaranya**, menunggu mereka bersih, lalu
  dinaikkan apa adanya dari `kelompok()`. `kecuali GalatPg sebagai e` tetap
  bekerja. Galat lain tersedia di `k.galat_lain`. Ini beda sengaja dari
  `ExceptionGroup` Python, yang memerlukan `except*`.
- **Pembatalan** menaikkan `GalatDibatalkan` di titik tunda berikutnya, sehingga
  `akhirnya` dan `dengan` berjalan. Pembatalan **melekat**: kalau
  `kecuali e` menelannya, titik tunda berikutnya menaikkannya lagi.
- `GalatDibatalkan` **bukan** turunan `Galat`, supaya `kecuali Galat sebagai e`
  tidak menelannya. Python melakukan hal serupa dengan `BaseException`.
- **Bentuk fungsi, bukan `dengan`.** `_keluar_()` saat ini dipanggil tanpa
  argumen, jadi kelompok tidak bisa membedakan badan yang selesai dari yang
  gagal. Fungsi yang dipanggil `.idk` tidak membuat frame C dan tetap bisa
  ditunda.
- **Tanpa argumen teruskan.** Bahasa ini belum punya fungsi variadik, jadi
  argumen ditangkap lewat closure.

### 8.1 Dampak SemVer

Tidak ada kata kunci baru, jadi rilisnya **minor**. `tugas` dan `tunggu` adalah
nama yang wajar dipakai sebagai variabel (`pustaka/penjadwal.idk` memakai
`tugas`). Menjadikannya kata kunci akan mematahkan program 1.x dan harus
menunggu 2.0. Berkas pengguna bernama `asinkron.idk` tetap menang atas modul
pustaka karena urutan pencarian impor tidak berubah.

`docs/ANALISIS/02_PETA_FITUR_PYTHON.md` dan `04_TEKNIK_LANJUTAN.md` §7 masih
menyebut `asinkron`/`tunggu` sebagai kata kunci di atas generator. Keduanya
diperbarui setelah usulan ini disetujui.

## 9. Tahapan

Setiap baris satu PR. **V1 berhenti di langkah 3.**

| Langkah | Isi | Berkas utama |
|---|---|---|
| 0 ✅ | Perbaiki G1–G3 (PR perbaikan sendiri, berguna tanpa Fase 20) | `src/vm.c`, `src/object.h`, `src/memory.c` |
| 1 ✅ | `KonteksVm` dipisah dari `VM` tanpa perubahan perilaku; seluruh golden tetap identik | `src/vm.h`, `src/vm.c`, `src/memory.c` |
| 2 ✅ | `OBJ_TUGAS`, gelung `poll`, titik tunda TCP polos + `henti` + `connect`, modul `asinkron` | + `src/native.c`, `src/object.c`, `pustaka/asinkron.idk` |
| 3 ✅ | `app.jalankan(serentak=)`: ID permintaan per permintaan, `listen` lebih besar, penutupan anggun yang menunggu koneksi aktif, metrik koneksi aktif | `pustaka/web.idk`, `src/native.c` |
| V2 | TLS menunda; kolam utas C untuk DNS, PBKDF2, proses; kolam koneksi DB | `src/tls.c`, `src/sistem.c` |
| V3 | Beberapa proses worker untuk banyak inti, bila ada kebutuhan terukur | `src/sistem.c` |

**Bukan lingkup V1:** antrean/kunci antar-tugas (menyusul bila WebSocket
membutuhkannya), preemption, utas untuk kode `.idk`, HTTP keep-alive,
integrasi `indk awakutu` per tugas. Batas awakutu itu harus ditulis di panduan.

Kerja file C baru, bila ada, mengikuti daftar sumber yang disebut `AGENTS.md`
bagian Build.

## 10. Rencana uji

- **Golden** (`examples/asinkron/`): urutan selesai, `tunggu` dua kali,
  kelompok bersarang, `batas`, batas waktu, pembatalan berulang, pembatalan yang
  ditelan `kecuali`, `akhirnya`/`dengan` saat dibatalkan, closure bersama,
  generator di dalam tugas, titik tunda lewat keempat opcode pemanggil. Keluaran
  tidak boleh bergantung pada lama waktu nyata.
- **`tests/galat/`**: galat tak tertangkap dari tugas, `jalankan` bersarang,
  tugas terlalu dalam.
- **Integrasi**: klien diam, klien menetes satu byte per detik, klien putus saat
  menulis, 1000 koneksi, `serentak` penuh, penutupan anggun, dan server lama
  dengan `serentak=1`.
- **Interleaving dan race**: variabel lingkungan khusus uji yang mengacak urutan
  tugas siap dari sebuah benih. Tes diulang dengan banyak benih; benih yang gagal
  dicetak agar bisa diulang.
- **Memori**: seluruh golden dan `tests/galat/` pada `-DDEBUG_STRESS_GC` +
  ASan/UBSan; Valgrind; jumlah fd dan RSS kembali stabil sesudah 10.000 koneksi
  (mengikuti `tests/kebocoran_resource.sh`).
- **Starvation**: satu tugas menerima data tanpa henti, tugas timer tetap jalan.
- **OS**: tiga OS di CI, dan kasus baru di ketiga berkas `docs/TESTING/`.
  Kegagalan `connect` wajib diuji khusus di Windows, karena Microsoft
  mendokumentasikan perilaku `WSAPoll` untuk itu mulai Windows 10 versi 2004.
- **Benchmark**: ulangi tabel §5 di mesin sepi, sebelum dan sesudah. Syarat
  usulan: `/hai` dengan `serentak=1` tidak lebih lambat dari 3%.
- **Dokumentasi**: panduan "kapan memakai `asinkron`", `07_PUSTAKA_STANDAR.md`,
  `08_DEPLOYMENT.md`, `CHANGELOG.md`, `language-data.js` bila ada builtin publik.

### 10.1 Yang dibuka untuk fase lain

**WebSocket (Fase 21 langkah 2).** Langkah 2 sudah cukup untuk memulai: satu
tugas membaca frame per koneksi, `batas_waktu` untuk ping/pong, dan
pembatalan saat klien putus. Langkah 3 memungkinkan HTTP dan WebSocket di
proses yang sama. Yang masih dikerjakan Fase 21 sendiri: handshake, penguraian
frame, dan antrean kirim berbatas per klien supaya satu klien lambat tidak
menahan siaran. Tanpa Fase 20, server WebSocket hanya bisa melayani satu klien.

**Uji race (Fase 11 langkah 7).** Roadmap menandainya belum bermakna karena
server hanya melayani satu permintaan. Dengan langkah 3 uji itu menjadi nyata.
Bukan balapan data antar-utas, melainkan **balapan logika di titik tunda**: ID
permintaan yang tertukar (sudah terbukti, §2.5), pembaruan hilang pada pola
"baca, tunggu, tulis", rotasi sesi saat permintaan lain berjalan, dan pembatas
percobaan. ThreadSanitizer baru berguna di V2 untuk kolam utas C.

## 11. Keputusan yang dibutuhkan

P1, P2, dan P4 tercatat sebagai K23 di `docs/ANALISIS/03_KEPUTUSAN_DESAIN.md`. Label P dipakai supaya tidak tertukar dengan nomor K.

| # | Pertanyaan | Pilihan | Saran |
|---|---|---|---|
| P1 ✅ | Model konkurensi | (a) generator; (b) tugas kooperatif berstack sendiri; (c) proses worker | **(b)**, dengan (c) sebagai tambahan V3 |
| P2 ✅ | Kata kunci atau pustaka | (a) modul `asinkron` tanpa kata kunci; (b) kata kunci `asinkron`/`tunggu` di 2.0 | **(a)** |
| P3 | Operasi menunggu di dalam panggilan balik C (`peta`, `_teks_`, generator) | (a) memblokir seperti sekarang, didokumentasikan; (b) menaikkan galat | **(a)**: hasil tetap benar dan pustaka lama tidak patah |
| P4 ✅ | Bawaan `app.jalankan()` | (a) `serentak=1`, pengguna memilih; (b) langsung serentak | **(a)** untuk 1.x: penangan yang berbagi keadaan bisa berubah hasil |
| P5 | Beberapa galat dalam satu kelompok | (a) naikkan galat pertama, sisanya di `k.galat_lain`; (b) `GalatKelompok` seperti Python | **(a)** |
| P6 | Pembatalan yang ditelan `kecuali e` | (a) melekat, dinaikkan lagi; (b) sekali saja seperti asyncio | **(a)**: `kecuali e` telanjang lazim di bahasa ini |
| P7 | `GalatDibatalkan` turunan `Galat`? | (a) tidak; (b) ya | **(a)** |
| P8 | Tugas lepas tanpa kelompok | (a) tidak ada di V1; (b) ada | **(a)** |
| P9 | Utas C untuk DNS, PBKDF2, dan proses | (a) V2, tidak menyentuh objek VM; (b) tidak pernah, kerja berat ke proses lain; (c) masuk V1 | **(a)** |
| P10 | Perbaikan G1–G3 | (a) PR perbaikan sekarang, terpisah; (b) bersama Fase 20 | **(a)**: bug itu merugikan pengguna generator hari ini |

**P1(b), P2(a), dan P4(a) disetujui pemilik proyek pada 27 Desember 2026.**
P3 dan P5–P10 mengikuti saran, belum dikonfirmasi satu per satu, dan masih
bisa diubah sebelum langkah 2 dirilis.

**Penyesuaian saat langkah 2 dikerjakan** (kode: `src/tugas.c`):

- Frame per tugas 256, bukan 128. Setiap panggilan juga menyisakan 256 slot
  stack; bila tidak cukup, `GalatRekursi`.
- Badan modul yang sedang diimpor tidak bisa ditunda, supaya tugas lain tidak
  melihat modul setengah jadi.
- Semua tugas yang saling menunggu dilaporkan sebagai `GalatNilai` ("jalan
  buntu"), bukan menggantung.
- Yang membatasi pembersihan saat pembatalan adalah `asinkron.lindungi()`.

**Penyesuaian saat langkah 3 dikerjakan** (kode: `_jalankan_serentak()` di
`pustaka/web.idk`):

- Tempat kosong ditunggu **sebelum** `soket_terima()`, jadi kelebihan koneksi mengantre di kernel dan tidak memakai fd.
- Backlog menjadi argumen ketiga `soket_dengar()`, bukan angka baru untuk semua
  server: tanpa `serentak` tetap 16.
- Penutupan: port ditutup dulu, permintaan yang sudah utuh diselesaikan, dan
  klien yang masih mengirim ditunggu paling lama 5 detik. Tidak ada batas untuk
  penangan yang sedang berjalan.
- `soket_terima()` yang gagal (misalnya fd habis) dicoba lagi selama masih ada
  koneksi aktif.
- Satu koneksi `pg`, `my`, atau `redis` yang dipakai dua tugas sekaligus ditolak
  dengan galat, bukan mengantre: antrean diam-diam menyembunyikan bahwa semua
  permintaan berebut satu koneksi, dan transaksi tetap harus milik satu tugas.
  Pertukaran yang terputus di tengah menutup koneksinya. Kolam koneksi menyusul
  di V2.
- `mqtt.Klien` memakai penjaga yang sama, tetapi `terima()` yang dibatalkan
  tidak menutup koneksi: ia hanya menunggu, tidak ada jawaban yang tertinggal.
- `ftp.Klien` memakai penjaga yang sama. Pemanggilan dari `kemajuan()` tetap
  mendapat pesannya sendiri: pemakainya tugas yang sama.
- `surel.Klien` memakai penjaga yang sama: dialog SMTP dua tugas yang bercampur
  bisa mengirim isi email ke penerima tugas lain.
- Transaksi SQLite dijaga di `src/db.c`, bukan di pustaka, supaya `BEGIN` dan
  `SAVEPOINT` lewat `db_eksekusi()` ikut tercakup: SQLite sendiri yang ditanya
  (`sqlite3_get_autocommit`). Transaksi yang ditinggal tugasnya dibatalkan dengan
  satu galat; pegangannya tidak ditutup, karena itu menghapus `:memory:`.
- Menunggu kunci SQLite di dalam tugas menunda tugas itu saja: penangan sibuknya
  menyerah, pernyataannya diakhiri, lalu native dipanggil ulang. Itu aman karena
  pernyataan yang berakhir `SQLITE_BUSY` belum mengubah apa pun. Kuerinya sendiri
  tetap memblokir.

## 12. Risiko

- **Akar GC terlewat.** Risiko terbesar. Ditahan oleh langkah 1 yang terpisah
  dan stress GC pada setiap PR.
- **Titik sela tak terlihat.** Pengguna tidak melihat bahwa `soket_baca()` bisa
  menyerahkan giliran. Ditahan oleh P4 dan panduan dengan contoh pembaruan hilang.
- **Satu operasi CPU menahan semua.** Login dengan `hash_sandi` adalah kasus
  nyata pertama. Panduan V1 harus menyebutnya terang-terangan sampai V2 ada.
- **Kehabisan fd dan memori.** `batas`/`serentak` wajib berhingga pada server.
- **Klaim berlebihan.** Hasil §5 berasal dari purwarupa di loopback. Server ini
  tetap satu proses dan tetap dianjurkan di belakang reverse proxy.
