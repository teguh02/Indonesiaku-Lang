<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: contoh otomasi server `examples/otomasi_server/`

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** milestone lintas fase di [ROADMAP](../../ROADMAP.md), butir 3

## 1. Masalah

`berkas`, `arsip`, `kripto`, `aliran`, `jaringan`, `ftp`, `penjadwal`,
`konfigurasi`, `cli`, dan `log` masing-masing sudah diuji sendiri, tetapi belum
pernah dirangkai menjadi alat yang datanya tidak boleh hilang. Contoh ini
mencadangkan direktori dan basis data SQLite yang sedang dipakai. Hasil
validasinya dicatat di [matriks celah](../validasi_aplikasi_nyata.md).

## 2. Perintah

| Perintah | Guna |
|---|---|
| `siapkan` | membuat gudang dan berkas kunci |
| `cadangkan` | mencadangkan, mengirim, lalu menerapkan retensi |
| `daftar` | menampilkan isi gudang |
| `periksa [NAMA] [--penuh]` | memeriksa hash; `--penuh` memulihkan ke direktori kerja dan mencocokkan tiap berkas |
| `pulihkan SUMBER TUJUAN` | `SUMBER`: `terbaru`, nama cadangan, atau jalur berkas `.cad` |
| `retensi [--coba-saja]` | menghapus cadangan lama; `--coba-saja` hanya menampilkan |
| `kirim` | mengirim cadangan yang belum ada di server FTPS |
| `ambil NAMA` | mengunduh cadangan lewat HTTPS ke gudang |
| `jalan` | penjadwal; memblokir |

Kode keluar: 0 berhasil, 1 gagal, 2 pemakaian atau konfigurasi salah, 3 proses
lain sedang bekerja di gudang yang sama, 4 cadangan rusak atau kuncinya salah.

## 3. Keputusan

- **Disalin dulu, baru di-hash dan diarsipkan.** Berkas sumber bisa berubah di
  antara keduanya. Akibatnya gudang butuh ruang kosong sebesar data sumber
  ditambah arsipnya.
- **Basis data disalin dengan `VACUUM INTO`**, bukan disalin berkasnya. Berkas
  basis data yang terdaftar dilewati saat direktorinya disalin.
- **Wadah `.cad`:** `INDKCAD1`, garam 32 bita, lalu blok 64 KiB AES-256-GCM.
  Kunci tiap berkas diturunkan dengan HKDF dari kunci induk dan garamnya. Nonce
  berisi nomor blok dan tanda blok terakhir, jadi blok yang hilang, tertukar,
  atau terpotong menjadi galat. Berkas `.cad` bisa dipulihkan hanya dengan
  kuncinya.
- **Catatan `.json` ber-HMAC** di samping tiap `.cad` memuat waktu, ukuran, dan
  SHA-256. Hanya pasangan yang catatannya sah yang dihitung retensi dan boleh
  dihapus.
- **Retensi tidak menghapus apa pun** sebelum satu cadangan yang akan disimpan
  lolos pemeriksaan hash penuh.
- **Pemulihan hanya ke direktori yang belum ada.** Isinya dicocokkan di
  direktori sementara, baru di-rename. Tidak ada berkas pengguna yang ditimpa
  atau dihapus.
- **Kunci antarproses memakai transaksi eksklusif SQLite**, karena bahasa ini
  belum punya `flock`. Sistem operasi melepasnya sendiri bila proses mati.
- **Berkas di server FTPS tidak pernah ditimpa atau dihapus.** Unggahan memakai
  nama `.sebagian`, lalu diganti namanya. Pembersihan di sana tugas server,
  supaya mesin yang dibobol tidak bisa menghapus salinan jauhnya.
- **`ambil` memeriksa HMAC catatan dulu**, lalu memakai ukuran dan SHA-256 dari
  sana untuk unduhan besarnya.
- **Cadangan bertanggal masa depan** (jam mesin pernah salah) tidak ikut
  menghitung retensi, dan cadangan yang baru dibuat selalu disimpan.
- **Batas yang diketahui:** tanpa `fsync`, mati listrik sesaat sesudah
  pencadangan bisa merusak cadangan terbaru.
- **SSH/SFTP tidak ditiru** lewat perintah `ssh` atau `scp`.

## 4. Pengujian

`tests/otomasi_server.sh` di Linux, macOS, dan Windows, dengan server FTPS dan
HTTPS lokal. Pengukuran memori untuk berkas besar hanya dilaporkan.

## 5. Risiko

Tidak ada perubahan bahasa, VM, atau pustaka. Bug pustaka diperbaiki di PR
terpisah.
