<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: contoh REST API `examples/api_perpustakaan/`

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** milestone lintas fase di [ROADMAP](../../ROADMAP.md), butir 2

## 1. Masalah

`examples/api_siswa.idk` dan `api_siswa_pg.idk` membuktikan CRUD, tetapi tidak
punya autentikasi, peran, kepemilikan data, halaman, saringan, atau bentuk galat
yang seragam. Jadi belum ada bukti bahwa Fase 10, 11, 13, dan 22 cukup untuk
REST API yang dipakai sungguhan. Hasilnya dicatat di
[matriks celah](../validasi_aplikasi_nyata.md).

## 2. Bentuk API

Semua jalur di bawah `/v1` memerlukan `Authorization: Bearer <token>`.

| Metode dan jalur | Peran | Balasan |
|---|---|---|
| `GET /v1/saya` | semua | 200 |
| `DELETE /v1/saya/token` | semua | 204, token yang dipakai dicabut |
| `GET /v1/buku` | semua | 200, daftar berhalaman |
| `GET /v1/buku/:id` | semua | 200, 404 |
| `POST /v1/buku` | pustakawan, admin | 201 + `Location`, 409, 422 |
| `PUT` dan `PATCH /v1/buku/:id` | pustakawan, admin | 200, 404, 409, 422 |
| `DELETE /v1/buku/:id` | admin | 204, 404, 409 bila pernah dipinjam |
| `GET /v1/pinjaman` | semua | 200, anggota hanya melihat miliknya |
| `GET /v1/pinjaman/:id` | pemilik, petugas | 200, 404 untuk milik orang lain |
| `POST /v1/pinjaman` | semua | 201, 404, 409 |
| `POST /v1/pinjaman/:id/kembalikan` | pemilik, petugas | 200, 404, 409 |
| `POST /v1/admin/berhenti` | admin | 202, server berhenti anggun |
| `GET /metrics` | admin | 200 |
| `GET /health`, `GET /ready` | tanpa token | 200, 503 |

Saringan `GET /v1/buku`: `cari`, `penulis`, `tahun_min`, `tahun_maks`,
`halaman`, `per_halaman`, dan `urut` (`judul`, `-tahun`, dan seterusnya).

Galat selalu berbentuk seperti ini (`rincian` hanya bila ada galat per field;
`/ready` yang tidak siap menjawab status, bukan galat):

```json
{"galat": {"kode": "tidak_ditemukan", "pesan": "…", "rincian": {}, "id_permintaan": "…"}}
```

## 3. Keputusan

- **Tanpa akun dan token bawaan.** Akun dan token dibuat lewat CLI. Token
  32 bita dari CSPRNG dicetak satu kali; basis data hanya menyimpan
  SHA-256-nya. PBKDF2 tidak diperlukan karena token tidak bisa ditebak seperti
  sandi.
- **Peran dibaca dari basis data tiap permintaan**, jadi pencabutan berlaku
  seketika.
- **Data milik orang lain dijawab 404, bukan 403**, supaya ID yang ada tidak
  bisa dipetakan. 403 hanya untuk peran yang kurang.
- **Kolom `urut` diambil dari kamus izin.** Teks dari klien tidak pernah masuk
  ke SQL. Parameter daftar dan field JSON yang tidak dikenal ditolak,
  bukan diabaikan.
- **Setiap perubahan mengunci baris bukunya di awal transaksi**, jadi stok dan
  PATCH tetap benar walau beberapa server memakai basis data yang sama.
- **SQL ditulis sekali untuk SQLite dan PostgreSQL**, dengan `?` yang tidak
  pernah dipakai di dalam literal. Lapisan data mengubahnya ke `$1` untuk
  PostgreSQL.
- **Berhenti anggun lewat rute admin**, karena bahasa ini belum bisa menangkap
  SIGTERM.

## 4. Pengujian

- `tests/api_perpustakaan.sh`: alur normal dan penolakan lewat HTTP di Linux,
  macOS, dan Windows, ditutup uji beban singkat yang **hanya melaporkan** latensi
  dan memori.
- Skrip yang sama dijalankan terhadap PostgreSQL lewat
  `tests/api_perpustakaan_pg.sh`; melewati diri sendiri bila Docker tidak ada.

## 5. Risiko

Tidak ada perubahan bahasa, VM, atau pustaka. Bug pustaka yang ditemukan
diperbaiki di PR terpisah.
