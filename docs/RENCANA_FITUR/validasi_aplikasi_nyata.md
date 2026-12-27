<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: validasi aplikasi dunia nyata

- **Status:** dikerjakan. Aplikasi 1 (administrasi mahasiswa SSR) selesai; aplikasi 2 (REST API) dan 3 (otomasi server) belum dimulai.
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
- **Sesi baru saat masuk**, bukan `toko.putar()`, supaya token CSRF dari
  sebelum masuk juga mati.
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

## 4. Aplikasi 2 dan 3

Matriksnya ditulis saat aplikasinya dibuat. Mengisinya sekarang hanya akan
menebak. Aplikasi 2 (REST API) bisa berangkat dari `examples/api_siswa_pg.idk`.

## 5. Pengujian

- `tests/administrasi_mahasiswa.sh` lewat curl di Linux, macOS, dan Windows.
- Golden `web_biner_unicode`, kasus `WEB-01` di `docs/TESTING/`.
- Golden dan `tests/galat` di bawah ASan + UBSan + `DEBUG_STRESS_GC`, karena
  `src/native.c` dan `src/sistem.c` disentuh.
- Tampilan diperiksa di peramban pada lebar desktop dan 375 px.

Uji beban dan pengukuran CPU/RAM (langkah 6 milestone) belum dilakukan.

## 6. Risiko

`multipart` tanpa pemisah penutup dan badan yang lebih pendek dari
`Content-Length` kini dijawab 400. Klien yang patuh tidak terpengaruh.
