<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Menambah entri referensi API

Halaman [`/referensi/`](https://idk-lang.web.id/referensi/) dibaca langsung dari
`website/referensi/katalog.json`. Setiap builtin, kelas galat, fungsi, kelas,
metode, dan konstanta publik harus ada di sana; `tests/referensi_api.sh`
menggagalkan CI bila ada yang tertinggal. Alasan rancangannya ada di
[`portal_referensi_api.md`](RENCANA_FITUR/selesai/portal_referensi_api.md).

## Kapan perlu

| Perubahan | Yang dikerjakan di katalog |
|---|---|
| Modul baru `pustaka/x.idk` | Satu baris di `modul`, lalu satu entri per nama publik |
| Fungsi, kelas, atau konstanta baru di modul lama | Satu entri |
| Metode baru di kelas | Satu baris di `metode` pada entri kelasnya |
| Parameter berubah | `signature` dan `parameter` pada entri itu |
| Berkas yang bukan untuk pemakai (data, alat CLI) | Namanya di `internal`, tanpa entri |

Nama berawalan `_` tidak dianggap publik. Bila referensi sebuah modul baru
belum sempat ditulis, daftarkan di `belum_tercakup`
(`{"nama": "x", "ringkas": {"id": "...", "en": "..."}}`); modul tidak boleh
sekaligus ada di `modul`. Modul yang ada di `modul` harus lengkap: tidak bisa
baru sebagian namanya yang punya entri.

## Langkah

1. Tambahkan modulnya ke `modul`:

   ```json
   {"nama": "jalur", "impor": "impor jalur", "ringkas": {"id": "...", "en": "..."}}
   ```

2. Tulis entrinya, berdampingan dengan entri modul yang sama atau sekategori.
   Urutan di berkas adalah urutan tampil di halaman kategori. Contoh entri utuh:

   ```json
   {
     "nama": "gabung_semua",
     "jenis": "fungsi",
     "kategori": "berkas",
     "modul": "jalur",
     "signature": "gabung_semua(bagian)",
     "ringkas": {"id": "Menggabungkan daftar bagian jalur sepanjang apa pun.", "en": "Joins a list of path parts of any length."},
     "parameter": [
       {"nama": "bagian", "tipe": "daftar", "wajib": true, "ket": {"id": "Bagian jalur; kosong dilewati.", "en": "The path parts; kosong is skipped."}}
     ],
     "kembali": {"tipe": "teks"},
     "sinonim": ["join"],
     "terkait": ["jalur.gabung"],
     "sejak": null,
     "sumber": "pustaka/jalur.idk",
     "contoh": {
       "kode": ["impor jalur", "cetak(jalur.gabung_semua([\"a\", \"b\"]))"],
       "keluaran": ["a/b"]
     }
   }
   ```

3. Bangun `indk`, lalu jalankan `bash tests/referensi_api.sh`. Pesannya
   menyebut nama yang kurang atau berbeda. Untuk mencoba salinan katalog lain:
   `node tests/referensi_api.js jalur/katalog.json`.
4. Lihat halamannya: `python -m http.server 8000 -d website`, lalu buka
   `http://localhost:8000/referensi/#jalur.gabung_semua`.

## Aturan tiap bidang

- **`jenis`**: `fungsi`, `kelas`, `konstanta`, atau `variabel`.
- **`kategori`**: salah satu `id` di `kategori`. Kategori baru ditambahkan di
  sana dengan `judul` dua bahasa, dan tidak boleh kosong.
- **`signature`**: disalin dari kode, termasuk nilai bawaan. Kelas memakai
  parameter `init` tanpa kata `init`; konstanta cukup namanya.
- **`parameter`**: satu per parameter di signature. Yang punya nilai bawaan
  memakai `"wajib": false` dan `"bawaan": "..."`.
- **`metode`** (kelas): `{"signature": "...", "ringkas": {"id", "en"}}` untuk
  setiap metode publik yang ditulis di badan kelas itu. Metode warisan tidak
  ditulis ulang.
- **`galat`**: `{"nama": "GalatNilai", "ket": {"id", "en"}}`. Kelasnya harus
  punya entri: builtin, modul yang sama, atau slug lengkap (`modul.Nama`).
- **`catatan`**: daftar `{"id", "en"}` untuk batasan yang mudah terlewat.
- **`terkait`**: slug entri lain. Slug builtin adalah namanya (`panjang`),
  anggota modul memakai `modul.nama`. Slug adalah tautan permanen.
- **`sinonim`**: kata yang mungkin diketik pencari, termasuk istilah Inggris
  atau nama padanannya di Python.
- **`sejak`**: `null` sampai ada tag rilis yang memuatnya. Sesudah rilis,
  pemeriksa mencetak `CATAT` berisi jumlah entri yang harus diisi.
- **Teks**: `id` dan `en` wajib untuk semua uraian. Tulis dari kode dan panduan;
  jangan menebak.

## Contoh kode

Setiap contoh dijalankan di direktori kosong, dan stdout, stderr, serta kode
keluarnya harus sama persis. Salin keluarannya dari hasil menjalankan `indk`.

- Contoh harus memakai nama yang didokumentasikan dan keluarannya harus tetap:
  jangan mencetak waktu, port, jalur mutlak, atau hal yang berbeda antar-OS.
- `masukan` mengisi stdin (satu unsur per baris); `stderr` dan `kode_keluar`
  untuk contoh yang memang gagal.
- Bila perlu server luar (basis data, broker MQTT, SMTP), ganti `keluaran`
  dengan alasannya:

  ```json
  "tidak_dijalankan": {"id": "Butuh server PostgreSQL.", "en": "Needs a PostgreSQL server."}
  ```

  Contoh itu hanya dikompilasi, dan halamannya mengatakan demikian. Pakai hanya
  bila tidak ada cara lain: jam, kotak surel, atau koneksi tiruan dan server
  lokal dalam proses yang sama tetap bisa dijalankan. Jangan mengarang keluaran.

## Bila `katalog.json` konflik saat rebase

Entri tidak saling bergantung posisi, jadi ambil kedua sisi, lalu jalankan
pemeriksa. Dua hal yang sering tertinggal: modul yang masih tercantum di
`belum_tercakup` padahal sudah punya entri ("terdaftar dua kali"), dan koma di
batas dua blok yang digabung.
