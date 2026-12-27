<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: Melanjutkan unduhan (`Range`) di `jaringan.unduh` (Fase 17 langkah 3)

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** Teguh Rijanandi

## 1. Masalah

`jaringan.unduh` membuang semua yang sudah diterima begitu koneksi putus.
Untuk berkas besar di jaringan lambat, unduhan 2 GB yang putus di 95% harus
diulang dari nol. V1 menundanya karena menyimpan berkas parsial bertentangan
dengan jaminan "tidak ada berkas parsial" tanpa desain tersendiri
(`selesai/file_transfer_remote.md` §7). Dokumen ini desain itu.

## 2. API

```indonesiaku
h = jaringan.unduh(url, "arsip.zip", lanjutkan=benar, sha256="9f86d0...")
h["dilanjutkan_dari"]      # byte yang dipakai ulang; 0 = dari awal
```

`lanjutkan=salah` tetap bawaan: tanpa diminta, kegagalan tidak meninggalkan
apa pun, persis seperti sebelumnya.

## 3. Semantik

- **Dua berkas di direktori tujuan:** `.<nama>.unduh-parsial` (isi) dan
  `.<nama>.unduh-parsial.info` (SHA-256 URL yang diminta dan URL akhir tanpa
  kueri, validator, ukuran total, penanda pemilik). Namanya tetap, bukan acak, supaya unduhan yang
  mati karena Ctrl+C atau listrik juga bisa dilanjutkan. URL disimpan sebagai
  hash karena sering memuat token.
- **Kapan dilanjutkan.** Hanya bila respons sebelumnya memberi validator
  kuat: `ETag` tanpa `W/`, atau `Last-Modified` yang tidak sama dengan `Date`
  (RFC 9110 §8.8.2.2: tanggal yang sama berarti berkas masih bisa berubah
  dalam detik itu). Permintaan memuat `Range: bytes=N-` dan `If-Range`.
- **Kapan jawaban dipercaya.** Status 206 dengan `Content-Range: bytes
  N-(T-1)/T`, `T` sama dengan total yang dicatat, `Content-Length` (bila ada)
  sama dengan `T-N`, dan `ETag`/`Last-Modified` di 206 (bila ada) sama dengan
  validator, dari URL akhir yang sama (tanpa kueri, sebab CDN menandatangani
  ulang pengalihannya): `/latest` bisa pindah ke berkas lain yang kebetulan
  bervalidator sama. Jawaban lain:

  | Jawaban | Tindakan |
  |---|---|
  | 200 | berkas berubah atau server tak mengenal Range: parsial dibuang, badan ini dipakai dari awal |
  | 206 tidak cocok, 416 | parsial dibuang, diminta ulang **sekali** tanpa `Range` |
  | 4xx/5xx lain | `GalatUnduhan`, parsial tetap (bisa sementara) |

- **Kapan parsial disimpan sesudah gagal:** koneksi putus, batas waktu,
  dibatalkan lewat `kemajuan`, atau rename yang gagal (tujuan terkunci). Yang
  sudah lengkap tidak diunduh ulang; hanya byte terakhirnya yang diminta untuk
  membuktikan berkasnya belum berubah. **Dibuang:** SHA-256 tidak cocok, melewati
  `maks_ukuran`, badan melebihi panjang yang dijanjikan, ukuran akhir tidak
  cocok, atau tidak ada validator (tidak mungkin dilanjutkan).
- **Jaminan yang tidak berubah:** SHA-256 dihitung atas seluruh berkas,
  ukuran di disk dicocokkan, dan tujuan hanya diganti lewat rename atomik.
  `maks_ukuran` dan `kemajuan` menghitung seluruh berkas, bukan sisanya.
- **Dua unduhan ke tujuan yang sama.** Setiap proses menulis penanda acaknya
  ke `.info` dan memeriksanya sebelum menulis setiap potongan dan sebelum
  rename; proses yang kehilangan penanda berhenti dengan `GalatUnduhan`.
  Potongan ditulis dengan buka-tambah-tutup, bukan pegangan yang terus
  terbuka, supaya proses yang tersusul tidak bisa menulis ke berkas yang
  sudah selesai.
- **Direktori bersama (`/tmp`).** Parsial dibuat eksklusif dengan izin 0600.
  Parsial yang ditemukan ditolak bila bukan berkas biasa (tautan) atau bisa
  diakses pengguna lain, supaya orang lain tidak bisa menanam awal berkas.
- `kepala` yang memuat `Range`/`If-Range` bersama `lanjutkan=benar` →
  `GalatNilai`.

## 4. Rencana implementasi

`pustaka/jaringan.idk` saja; tidak ada perubahan C. Penulisan badan dipisah
menjadi dua penampung (`_Sekali`, `_Parsial`) dengan antarmuka yang sama.

## 5. Pengujian

`tests/unduh_server.sh`: server palsu yang memutus di tengah, dengan ETag
kuat, ETag lemah, Last-Modified, berkas yang berubah, Range diabaikan,
Content-Range salah, ETag 206 berbeda, 416, checksum salah, dan perebutan
penanda. Server mencatat header `Range`/`If-Range` yang benar-benar dikirim.
Golden `pustaka_jaringan` dan BRK-04 untuk validasi argumen.

## 6. Dampak dokumentasi & tooling

- [x] `website/panduan/07_PUSTAKA_STANDAR.md` §2.34
- [x] `CHANGELOG.md`, `docs/ROADMAP.md`, `docs/TESTING/*`, `AGENTS.md`
- [x] VS Code: tidak ada builtin baru

## 7. Risiko & alternatif

- **Kunci OS (`flock`/`LockFile`)** lebih kuat daripada penanda, tetapi butuh
  native baru; jendela yang tersisa (antara memeriksa penanda dan menulis)
  ditutup oleh pencocokan ukuran dan `sha256=`.
- **Pemilik berkas tidak diperiksa**, hanya izinnya: program yang berjalan
  sebagai root di direktori yang bisa ditulis orang lain bisa memakai parsial
  0600 yang ditanam di sana. Jangan mengunduh sebagai root ke direktori
  semacam itu tanpa `sha256=`.
- **Mencoba ulang otomatis** ditolak: pemanggil yang tahu kebijakan jedanya.
- Parsial yang tidak pernah dilanjutkan tertinggal di disk; itu yang diminta
  `lanjutkan=benar`, dan nama berkasnya didokumentasikan.
