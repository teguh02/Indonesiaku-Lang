<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: tutorial per topik di situs (Fase 19)

- **Status:** selesai
- **Target versi:** dokumentasi situs, boleh terbit tanpa menaikkan versi interpreter
- **Pemilik:** Teguh Rijanandi

## 1. Masalah

Panduan menjawab "bagaimana aturan X?" dan Referensi menjawab "apa argumen Y?".
Belum ada yang menjawab "saya baru mulai, urutannya bagaimana sampai punya
aplikasi web?". Pembaca harus menyusun sendiri jalurnya dari dua berkas
panjang.

## 2. Audit

| Bagian | Temuan |
|---|---|
| `03_PANDUAN_SINTAKS.md` | Lengkap, tersusun per fitur, sekitar 3.200 baris. Tidak ada latihan dan tidak ada urutan belajar. |
| `07_PUSTAKA_STANDAR.md` | Rujukan per modul. Contoh web, basis data, dan templat berdiri sendiri-sendiri. |
| `08_DEPLOYMENT.md`, `11_MEMBUAT_PROYEK.md` | Sudah lengkap untuk topiknya; tutorial menautkannya, tidak mengulang. |
| `tests/test_panduan.sh` | Hanya memeriksa contoh berjalan (exit 0), bukan keluarannya. |
| `website/referensi/` | Tautan permanen `#nama`, navigasi, dan pola halaman yang bisa ditiru. |
| `website/playground/` | Menjalankan satu berkas dengan `--sandbox`; belum bisa dibuka dengan kode tertentu. |

## 3. Rancangan

**Isi:** 14 pelajaran dalam empat bab (Dasar, Program yang lebih besar, Data,
Web). Mulai pelajaran 9, satu aplikasi yang sama ("rak buku") tumbuh dari
basis data sampai siap dipasang. Tiap pelajaran memuat Tujuan, contoh, Latihan
dengan jawaban yang bisa dibuka, dan tautan ke Referensi.

**Sumber:** `website/tutorial/daftar.json` (urutan, judul dan ringkasan dua
bahasa) dan satu `website/tutorial/<id>.md` per pelajaran. Isi pelajaran
berbahasa Indonesia seperti panduan; antarmuka dua bahasa.

**Pagar kode** menentukan apa yang diuji:

| Pagar | Arti |
|---|---|
| ` ```indonesiaku ` | dijalankan; harus diikuti `keluaran` atau `galat` |
| `berkas=nama` (semua bahasa) | ditulis sebagai berkas itu untuk contoh berikutnya |
| `coba` | juga lolos dengan `--sandbox`; mendapat tombol playground |
| `server=/jalur` | dijalankan sebagai server; `GET /jalur` harus 200 |
| ` ```masukan `, ` ```keluaran `, ` ```galat ` | stdin, stdout, dan stderr |
| ` ```konsol ` | baris `$ indk ...` dijalankan, keluarannya dicocokkan |
| ` ```bash `, ` ```text ` | tidak dijalankan; jumlahnya dilaporkan |

**Halaman:** `website/tutorial/index.html` + `website/assets/tutorial.js`,
rute `#<id>`. Markdown dirender `marked` seperti di `docs.html`.

**Coba di playground:** kode dititipkan di `sessionStorage`, dibaca sekali oleh
halaman playground. Tidak lewat URL dan tidak langsung dijalankan.

## 4. Pemeriksa

`tests/tutorial.js` (dibungkus `tests/tutorial.sh`), dijalankan
`tests/test_all.sh` dan pekerjaan Windows di CI:

1. struktur pelajaran, daftar dua bahasa, kunci i18n, dan navigasi lengkap;
2. semua tautan hidup: pelajaran, panduan, entri referensi, berkas repo;
3. fitur yang belum dirilis (`sejak: null` di katalog) wajib ditandai;
4. setiap contoh dan jawaban dijalankan; keluarannya sama persis, juga pada
   jalan kedua, supaya pembaca yang mengulang mendapat hasil yang sama.

## 5. Di luar cakupan

- Terjemahan isi pelajaran ke bahasa Inggris.
- MySQL/PostgreSQL, email, antrean, dan penjadwal: cukup ditautkan.
- Halaman HTML terpisah per pelajaran untuk mesin pencari (sama seperti portal
  referensi).
