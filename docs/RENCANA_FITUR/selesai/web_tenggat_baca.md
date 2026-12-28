<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: tenggat total membaca permintaan

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** Fase 11, pengerasan `app.jalankan()`

## Masalah

`batas_waktu` berlaku per operasi soket. Lama membaca satu permintaan utuh
tidak dibatasi, padahal server melayani satu permintaan pada satu waktu.

## Perubahan

`web.baca_permintaan(klien, maks_badan, tenggat = 30)` memeriksa waktu yang
sudah berjalan di antara dua pembacaan dan menaikkan `GalatWeb` bila lewat.
`app.jalankan(..., tenggat = 30)` meneruskannya. `0` berarti tanpa batas.

- **`waktu()`, bukan `jam()`.** `jam()` waktu CPU dan berhenti selama menunggu.
  Ketelitian `waktu()` satu detik, jadi koneksi bisa bertahan sedikit lebih lama.
- **Batas nyatanya `tenggat` + `batas_waktu`**, karena baca yang sedang
  menunggu tidak dipotong. Memotongnya berarti menyetel ulang batas soket
  sebelum tiap baca; belum sepadan, dan rancangan server serentak (Fase 20)
  punya tenggat sendiri.
- **Koneksi ditutup tanpa balasan**, sama seperti `batas_waktu`.
- **Bawaan 30 detik** cukup untuk badan 1 MB (bawaan `maks_badan`) pada 35 KB/detik.

## Pengujian

`tests/web_jalankan_server.sh`: klien yang wajar tetap dilayani, klien yang
terlalu lambat di kepala maupun badan tidak menahan klien lain, dan tercatat di
log. Kini juga jalan di CI Windows. Golden `web_jalankan` untuk nilai negatif.
