<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: validasi aplikasi dunia nyata

- **Status:** dikerjakan. Aplikasi 1 (administrasi mahasiswa SSR) dan 2 (REST API perpustakaan) selesai; 3 (otomasi server) selesai kecuali SSH/SFTP, yang belum ada di bahasa ini. Uji beban panjang belum.
- **Target versi:** 1.9.0
- **Pemilik:** milestone lintas fase di [ROADMAP](../ROADMAP.md)

## 1. Masalah

Fase 10–13 lulus tesnya masing-masing, tetapi belum pernah dipakai bersama
dalam satu aplikasi yang bentuknya seperti pekerjaan sehari-hari. Contoh yang
ada kecil: `web_mahasiswa.idk` hanya menampilkan data, `catatan_app.idk` tidak
punya unggahan, pencarian, atau halaman. Status "sebagian" di ROADMAP jadi
tidak bisa dibuktikan maupun dibantah.

## 2. Aplikasi 1: administrasi mahasiswa (SSR)

`examples/administrasi_mahasiswa/` mengembangkan pola `web_mahasiswa.idk`
(SQLite + templat + router) dan `catatan_app.idk` (sesi, CSRF, peran).

| Berkas | Isi |
|---|---|
| `data.idk` | migrasi skema dan **semua** kueri, berparameter `?` |
| `unggahan.idk` | jenis berkas dari isinya, nama acak di disk, batas 512 KB |
| `aplikasi.idk` | rute, middleware, validasi, peran |
| `utama.idk` | perintah `jalankan` dan `buat-pengguna` |
| `templat/`, `aset/` | HTML dan CSS, tanpa JavaScript |

Keputusan yang perlu diketahui pembaca kode:

- **Tidak ada akun bawaan.** Akun dibuat lewat `buat-pengguna`, sandinya dari stdin.
- **Sesi baru saat masuk**, bukan `toko.putar()`: tidak ada isi dari sebelum
  masuk yang perlu dibawa.
- **Peran dibaca ulang dari basis data tiap permintaan**, jadi pencabutan
  berlaku seketika.
- **Unggahan disimpan di luar direktori aset**, dilayani sebagai lampiran, dan
  tidak pernah memakai nama dari klien sebagai jalur.
- **Kuncian percobaan masuk per nama + alamat.** Di belakang proxy, alamat
  proxy wajib disebut lewat `ADMINISTRASI_PROXY`.

## 3. Matriks celah

Status: **tersedia**, **sebagian**, **belum**, **bug** (ditemukan di sini),
**tidak didukung** (keputusan sadar). Kecuali disebut lain, buktinya bagian
bernomor di `tests/administrasi_mahasiswa.sh`.

### Kebutuhan aplikasi

| Kebutuhan | Status | Bukti |
|---|---|---|
| Masuk, keluar, sesi mati di server | tersedia | bagian 1 dan 7 |
| Kuki `HttpOnly`/`SameSite`, ID dan token baru saat masuk | tersedia | bagian 1 |
| CSRF di semua POST | tersedia | bagian 1, 2, 5, 7 |
| Peran admin/petugas/pembaca, pencabutan seketika | tersedia | bagian 6 |
| CRUD SQLite berparameter, NIM unik | tersedia | bagian 2 dan 3 |
| Validasi formulir, isian lama ditampilkan lagi | tersedia | bagian 2 |
| Pencarian dan halaman | tersedia | bagian 4 |
| Unggah aman: jenis dari isi, ukuran, nama | tersedia | bagian 5 |
| Auto-escaping, XSS tersimpan dan terpantul | tersedia | bagian 3 |
| Kuncian percobaan masuk, juga di belakang proxy | tersedia | bagian 7 dan 9 |
| Data bertahan setelah mulai ulang | tersedia | bagian 8 |
| Sesi bertahan setelah mulai ulang | belum | bagian 8 memeriksa bahwa sesinya hilang |

### Bug pustaka yang ditemukan dan diperbaiki

| Bug | Penjaga regresi |
|---|---|
| Unggahan biner kuadratik: 50 KB = 13,6 detik, 200 KB tidak selesai | `tests/web_badan_performa.sh` |
| Byte 0x80–0xBF di batas potongan hilang, jadi setiap PNG rusak | golden `web_biner_unicode` |
| `%C3%A9` di formulir, query, dan parameter URL menjadi `Ã©` | golden `web_biner_unicode` |
| `filename="a;b.png"` terpotong di `;`; teks boundary di tengah baris memotong isi | golden `web_biner_unicode` |
| Badan yang terpotong diproses seolah lengkap | golden `web_biner_unicode` |
| Baris baru di nilai header atau tujuan `alihkan()` menyuntikkan header | golden `web_biner_unicode` |
| `app.statis()` selalu 404 di Windows, dan pemeriksaan tautannya tidak mengikuti symlink/junction di sana | `tests/web_statis_server.sh`, kini juga jalan di CI Windows |
| Tiap `soket_baca()` menahan 64 KB walau hanya menerima beberapa byte | pemakaian memori diukur saat peninjauan; tidak ada tes otomatis |
| `teks_pangkas()` kuadratik pada teks non-ASCII | golden `web_biner_unicode` (hasilnya) |

### Celah yang masih ada

| Celah | Status | Reproduksi | Pemilik |
|---|---|---|---|
| Sesi di memori: hilang saat mulai ulang, tidak bisa dibagi antarproses | belum | bagian 8 tes integrasi | Fase 20–21 |
| Unggahan ditahan utuh di memori, tidak mengalir ke disk | belum | kirim badan mendekati `maks_badan`, amati memori proses | Fase 11 langkah 4, Fase 23 |
| Satu permintaan pada satu waktu; race belum bisa diuji | belum | `tests/web_batas_waktu_server.sh` memakai satu gelung | Fase 20 |
| `Range` dan `Last-Modified` untuk berkas statis | belum | `curl -r 0-9 URL` dijawab 200, bukan 206 | Fase 11 langkah 5 |
| Escaper khusus URL di templat | belum | `render_teks("<a href=\"{{ u }}\">", {"u": "javascript:alert(1)"})` lolos apa adanya | Fase 12 langkah 5 |
| Pengode URL publik (untuk menyusun `?cari=`) | belum | tidak ada fungsinya di `web`/`http`; aplikasi memakai formulir GET | Fase 11 |
| Lokasi skrip yang sedang berjalan | belum | `jalur_skrip()` tidak ada; aplikasi memakai `ADMINISTRASI_KODE` | Fase 14 |
| Masukan sandi tanpa gema di terminal | belum | `buat-pengguna` menampilkan yang diketik | Fase 25 |
| Penggabungan kamus dengan `\|` | belum | `{"a": 1} \| {"b": 2}` → "Operand '\|' harus bilangan bulat." | Fase 7 |
| `naikkan "teks"` di penangan rute menutup koneksi tanpa balasan 500 | bug | rute yang menjalankan `naikkan "x"`, lalu `curl` → balasan kosong | PR terpisah |
| `indk periksa` menandai variabel komprehensi yang dipakai di dalam kamus | bug | `indk periksa examples/administrasi_mahasiswa/aplikasi.idk` | pemeriksaan simbol |
| Argon2id | tidak didukung | mbedTLS tidak menyediakannya; dipakai PBKDF2-SHA256 600.000 iterasi | Fase 18 |
| TLS di sisi server | tidak didukung | pakai reverse proxy, `08_DEPLOYMENT.md` §8.7 | — |

## 4. Aplikasi 2: REST API perpustakaan

`examples/api_perpustakaan/`, rencana dan keputusannya di
[api_perpustakaan.md](selesai/api_perpustakaan.md). Bukti di bawah menunjuk
bagian bernomor di `tests/api_perpustakaan.sh`, yang juga dijalankan terhadap
PostgreSQL 16 oleh `tests/api_perpustakaan_pg.sh`.

### Kebutuhan aplikasi

| Kebutuhan | Status | Bukti |
|---|---|---|
| Token Bearer: disimpan sebagai hash, kedaluwarsa, bisa dicabut | tersedia | bagian 1 dan 5 |
| Peran, pencabutan seketika, data milik orang lain dijawab 404 | tersedia | bagian 5 |
| CRUD JSON dengan 201/`Location`, 204, 409, 422 | tersedia | bagian 2 dan 3 |
| Halaman, saringan, dan urutan dari daftar izin; injeksi SQL | tersedia | bagian 4 |
| Galat JSON yang seragam di semua jalur | sebagian | bagian 9; aplikasi harus menimpa `tangani()` |
| Batas ukuran badan | tersedia | bagian 3 |
| Log JSON dengan ID permintaan, `/metrics` berperan | tersedia | bagian 7 |
| SQL yang sama di SQLite dan PostgreSQL | sebagian | kedua skrip; lapisan data mengubah `?` ke `$1` dan teks ke bilangan |
| Dua server atas satu basis data tanpa stok minus atau PATCH yang hilang | tersedia | bagian 6 |
| Sambungan PostgreSQL yang putus pulih sendiri | sebagian | bagian 6; ditulis aplikasi, bukan driver |
| Berhenti anggun | sebagian | bagian 7; lewat rute admin, bukan SIGTERM |

### Bug pustaka yang ditemukan

| Bug | Status |
|---|---|
| `migrasi` selalu gagal di PostgreSQL | PR terpisah #177 |
| `json_urai` dan `json_teks` kuadratik untuk teks non-ASCII | PR terpisah #176 |
| `validasi` menaikkan galat untuk `1e30` di field `bulat`, jadi balasannya 500 | PR terpisah #178 |

Aplikasinya jalan tanpa #176 dan #177. Tanpa #178, `{"buku_id": 1e30}` dijawab
500, bukan 422.

### Celah yang masih ada

| Celah | Status | Reproduksi | Pemilik |
|---|---|---|---|
| `json_urai` menerima bita yang bukan UTF-8 | bug | berkas berisi `{"a":"\xE9"}` dibaca `baca_semua()` lalu diurai tanpa galat. Menolaknya mengubah perilaku `antrean` dan `redis`, jadi perlu keputusan | Fase 24 |
| Galat sintaks di modul yang diimpor oleh modul lain tidak menyebut nama berkas | bug | `luar.idk` meng-`impor tengah`, `tengah.idk` meng-`impor dalaman`, `dalaman.idk` berisi `x = = 1` → hanya `[baris 1, kolom 5]` | Fase 14 |
| Dua server yang menaikkan migrasi bersamaan di basis data kosong: salah satunya gagal `table ... already exists` | bug | jalankan `migrasi.naikkan_semua()` dari dua proses atas berkas baru; aplikasi mencoba ulang | Fase 10 |
| Tidak ada kait untuk balasan 400/404/405/411/413 buatan `web` | belum | `curl -X POST /ada` ke rute GET → teks polos walau `app.galat()` terpasang | Fase 11 |
| Balasan galat untuk `HEAD` berbadan; 204 membawa `Content-Type` | bug | `HEAD /tidak-ada` lewat soket mentah | Fase 11 |
| Frasa status 202, 409, dan 422 | bug | `web.teks(202, "")` → `202 OK`; `web.teks(409, "")` → `409 Client Error` | Fase 11 |
| `validasi` untuk PATCH dan penolakan field asing | belum | `periksa({"x": 1}, {"n": {"tipe": "bulat"}}).sah` → `benar` | Fase 13 |
| `validasi` menerima `"5"` untuk `bulat` walau sumbernya JSON | belum | `periksa({"n": "5"}, {"n": {"tipe": "bulat"}}).nilai` → `{"n": 5}` | Fase 13 |
| `konfigurasi` tanpa batas `min`/`maks` | belum | port `70000` lolos dari `muat()` | Fase 24 |
| Galat basis data tanpa tipe dan kode yang seragam | belum | pelanggaran UNIQUE: `GalatNilai` di SQLite, `GalatPg` dengan kode di dalam teks di PostgreSQL | Fase 10 |
| PostgreSQL mengembalikan semua tipe sebagai teks | belum | `k.ambil_satu("SELECT 1 AS n")["n"]` → `"1"` | Fase 10 |
| *Pool* koneksi dan sambung ulang di driver | belum | matikan sambungan dengan `pg_terminate_backend`; aplikasi menyambung lagi sendiri | Fase 10 |
| SIGTERM | belum | `kill PID` menghentikan proses tanpa log penutup | Fase 22 |
| Zona waktu di log | belum | `"waktu":"2026-12-27T21:42:52"` tanpa offset | Fase 22 |
| Pembatas laju per klien | belum | tidak ada di `web`; hanya kuncian percobaan masuk | Fase 13 |
| `untuk a, b dalam ...` | belum | `untuk a, b dalam [[1, 2]] { cetak(a) }` → "Harapkan 'dalam'" | Fase 7 |

### Uji beban singkat

Bagian 8, 1.200 permintaan dari satu mesin (laptop, sesi lain ikut berjalan,
2026-12-27). Ini gambaran satu kali jalan, bukan angka kapasitas, dan tidak
menentukan lulus atau gagal.

| Lingkungan | Satu buku p50 / p95 | Daftar 20 buku p50 / p95 | 8 koneksi p50 / p95 / maks | Memori awal → akhir |
|---|---|---|---|---|
| Windows 11, SQLite | 2,5 / 3,8 ms | 4,0 / 5,7 ms | 14,7 / 20,6 / 39 ms | 11,9 → 12,7 MB |
| Linux (WSL 2), SQLite | 0,4 / 0,7 ms | 1,2 / 2,4 ms | 2,9 / 4,7 / 210 ms | 8,4 → 10,0 MB |
| Linux (WSL 2), PostgreSQL 16 | 1,8 / 3,0 ms | 9,0 / 15,5 ms | 19,3 / 29,4 / 1361 ms | 7,6 → 8,8 MB |

Tidak ada permintaan yang gagal. Server melayani satu klien pada satu waktu
(Fase 20), jadi koneksi yang bersamaan mengantre: latensi p50-nya naik, dan
sesekali satu permintaan menunggu sampai sekitar satu detik di Linux. Memori
diukur sesudah 100 permintaan pemanasan; uji sesingkat ini tidak bisa
membuktikan tidak ada kebocoran jangka panjang.

## 4b. Aplikasi 3: otomasi server

`examples/otomasi_server/`, rencana dan keputusannya di
[otomasi_server.md](selesai/otomasi_server.md). Bukti di bawah menunjuk bagian
`tests/otomasi_server.sh` (`lokal`, `retensi`, `proses`, `jaringan`, `jadwal`).

### Kebutuhan aplikasi

| Kebutuhan | Status | Bukti |
|---|---|---|
| Mencadangkan direktori dan SQLite yang sedang ditulis | tersedia | `lokal`; snapshot lewat `VACUUM INTO` |
| Arsip terenkripsi, dibaca ulang sebelum dianggap jadi | sebagian | `lokal`; format wadah bertahapnya ditulis aplikasi, bukan `kripto` |
| Memori tidak mengikuti ukuran berkas | tersedia | `proses`; 120 MB dengan ruang alamat 64 MB (Linux) |
| Retensi yang tidak menghapus berkas asing dan cadangan sah terakhir | tersedia | `retensi` |
| Pemulihan sama persis ke direktori baru | sebagian | `lokal`; izin, pemilik, waktu ubah, dan tautan tidak dipulihkan |
| Wadah, catatan, atau kunci rusak ditolak | tersedia | `lokal` |
| Dua proses, `kill -9` di tengah, disk penuh | tersedia | `proses`; kuncinya menumpang SQLite |
| Kirim lewat FTPS, putus, ulang dengan jeda | tersedia | `jaringan` |
| Unduh lewat HTTPS dengan SHA-256, lanjut setelah putus | tersedia | `jaringan` |
| Jadwal cron | tersedia | `jadwal` |
| Log JSON tanpa rahasia, kode keluar per sebab | tersedia | semua bagian |
| SSH/SFTP dengan verifikasi kunci host | belum | tidak ada modulnya; tidak ditiru lewat perintah `ssh` |

### Bug pustaka yang ditemukan

Tidak ada bug baru yang membuat pustaka menyimpang dari dokumentasinya. Yang
ditemukan adalah kemampuan yang belum ada, didaftar di bawah.

### Celah yang masih ada

| Celah | Status | Reproduksi | Pemilik |
|---|---|---|---|
| SSH/SFTP | belum | `impor ssh` → modul tidak ditemukan | Fase 17 |
| Kunci antarproses (`flock`) | belum | tidak ada fungsinya; aplikasi memakai `BEGIN EXCLUSIVE` SQLite | Fase 17 |
| `fsync` dan ruang disk bebas | belum | tidak ada fungsinya; mati listrik sesaat sesudah cadangan jadi bisa merusaknya | Fase 23 |
| Enkripsi berkas bertahap di `kripto` | belum | `aead_enkripsi` hanya menerima seluruh isi sekaligus | Fase 18 |
| Galat disk penuh tidak menyebut "disk penuh" | belum | `aliran.buka("/dev/full", "t")`, tulis, tutup → `gagal ditulis` | Fase 23 |
| `GalatUnduhan` tanpa kode status; sertifikat salah tidak dibedakan dari koneksi putus, juga di `ftp` | belum | unduh URL yang 404, lalu yang 503: hanya teks pesannya yang berbeda, jadi 404 ikut diulang | Fase 17 |
| `arsip.buat` menimpa tujuan yang ada, dan galat tulisnya `GalatArsip`, bukan `GalatOS` | belum | panggil dua kali dengan jalur yang sama | Fase 23 |
| `arsip.buat` melewati tautan dan berkas khusus tanpa memberi tahu | belum | arsipkan direktori berisi symlink; aplikasi menyalin sendiri supaya bisa melaporkannya | Fase 23 |
| Satu nama berisi `:`, `\`, atau bita bukan UTF-8 menggagalkan seluruh `arsip.buat` | belum | arsipkan direktori Linux yang berisi `log 10:30.txt`; aplikasi menulisnya sebagai `%3A` dan membaliknya saat memulihkan (`lokal`) | Fase 23 |
| `arsip.ekstrak` bawaannya menolak arsip sendiri yang mudah dimampatkan | belum | arsipkan 3 MB nol, lalu ekstrak → rasio melebihi 200; aplikasi menaikkan batasnya | Fase 23 |
| Arsip tidak memulihkan izin, pemilik, dan waktu ubah | belum | `chmod 700` sebuah berkas, arsipkan, ekstrak | Fase 23 |
| Membuka SQLite hanya-baca; kode galat SQLite | belum | `db_buka("salah.db")` membuat berkas kosong; "terkunci" hanya dikenali dari teksnya | Fase 10 |
| Berkas baca-saja menggagalkan `hapus_direktori_bertingkat` di Windows | tidak didukung | terdokumentasi di `07_PUSTAKA_STANDAR.md` §2.33 | Fase 17 |
| Argumen posisi yang opsional di `cli` | belum | `argumen("nama", wajib=salah)` tetap menuntut nilai; aplikasi memakai `--nama` | Fase 25 |
| `konfigurasi` tidak menolak kunci tak dikenal, dan tanpa `min`/`maks` | belum | `harain = 7` lolos dari `muat()` | Fase 24 |
| `terurut` untuk daftar berisi daftar atau tupel | belum | `terurut([[2, "a"], [1, "b"]])` → galat | Fase 19 |
| `kecuali modul.Galat` | belum | galat kompilasi; perlu `dari modul impor Galat` | Fase 7 |
| SIGTERM | belum | `kill PID` saat mencadangkan meninggalkan `.kerja-*` sampai perintah berikutnya | Fase 22 |

### Pengukuran

Satu berkas acak, satu kali jalan, laptop yang dipakai sesi lain juga
(2026-12-27). `cadangkan` mencakup verifikasi baca ulang. Hanya laporan.

| Lingkungan | Ukuran | `cadangkan` | `pulihkan` | Memori puncak |
|---|---|---|---|---|
| Windows 11 | 1 MB | 0,7 s | 0,3 s | 19,4 MB |
| Windows 11 | 100 MB | 36,3 s | 12,5 s | 16,4 MB |
| Linux (WSL 2) | 1 MB | 0,2 s | 0,1 s | 15,1 MB |
| Linux (WSL 2) | 100 MB | 16,7 s | 6,8 s | 13,3 MB |

## 5. Pengujian

- `tests/administrasi_mahasiswa.sh` lewat curl di Linux, macOS, dan Windows.
- Golden `web_biner_unicode`, kasus `WEB-01` di `docs/TESTING/`.
- Golden dan `tests/galat` di bawah ASan + UBSan + `DEBUG_STRESS_GC`, karena
  `src/native.c` dan `src/sistem.c` disentuh.
- `tests/api_perpustakaan.sh` di Linux, macOS, dan Windows;
  `tests/api_perpustakaan_pg.sh` di mesin dengan Docker.
- `tests/otomasi_server.sh` di Linux, macOS, dan Windows.
- Tampilan diperiksa di peramban pada lebar desktop dan 375 px.

Langkah 6 milestone baru sebagian: latensi dan memori REST API sudah dilaporkan
(§4), CPU dan uji beban panjang belum.

## 6. Risiko

`multipart` tanpa pemisah penutup dan badan yang lebih pendek dari
`Content-Length` kini dijawab 400. Klien yang patuh tidak terpengaruh.
