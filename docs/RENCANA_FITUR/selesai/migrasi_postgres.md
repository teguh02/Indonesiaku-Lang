<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Perbaikan: `pustaka/migrasi.idk` di PostgreSQL

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** temuan validasi REST API (milestone lintas fase di ROADMAP)

## 1. Masalah

Panduan menyebut migrasi aman di PostgreSQL, tetapi di sana ia tidak pernah
jalan. Golden-nya hanya memakai SQLite.

```indonesiaku
impor db
impor migrasi
variabel k = db.sambung({"jenis": "postgres", "host": "127.0.0.1", "pengguna": "postgres",
                         "sandi": ambil_lingkungan("SANDI"), "basisdata": "uji"})
migrasi.naikkan_semua(k, [migrasi.langkah("001", "a", fungsi(k) {
    k.eksekusi("CREATE TABLE a (id INTEGER)")
})])
# GalatMigrasi: migrasi '001' (a) gagal: syntax error at or near "," [42601]
```

## 2. Perbaikan

Dua kueri tabel `_migrasi_indk` yang berparameter memakai `$n` bila koneksinya
`pg.Koneksi`, selain itu `?`. Diperiksa lewat kelas, bukan `k.jenis()`, supaya
pembungkus koneksi buatan pemanggil yang tidak punya `jenis()` tetap jalan.
SQL milik langkah tetap ditulis pemanggil sesuai dialeknya.

## 3. Pengujian

`tests/db_bersama.sh` menaikkan, menurunkan, dan membaca status dua migrasi yang
sama di SQLite, PostgreSQL 16, dan MariaDB 11 sungguhan.
