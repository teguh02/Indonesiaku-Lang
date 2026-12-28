<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: batas memori sesi dan pembatas percobaan

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** Fase 13, pengerasan modul `web`

## Masalah

`TokoSesi` dan `PembatasPercobaan` menyimpan satu entri per pengunjung atau per
nama, tanpa batas jumlah. Memori server tumbuh selama proses hidup.

## Perubahan

Keduanya dikerjakan dalam satu perubahan karena masalah dan perbaikannya sama:
kamus di memori yang perlu batas dan aturan pembuangan (`_web_ringkas`).

| Kelas | Parameter baru | Dibuang lebih dulu |
|---|---|---|
| `TokoSesi(umur, maks = 10000)` | `maks` | sesi anonim: kosong atau hanya token CSRF |
| `PembatasPercobaan(maks, jeda, maks_catatan = 10000)` | `maks_catatan` | catatan yang belum terkunci |

- Entri kedaluwarsa selalu dibuang paling dulu, dan entri penting terakhir.
- **Membuang, bukan menolak.** Menolak sesi baru saat penuh akan menghalangi
  semua orang masuk.
- Saat penuh, isinya diringkas menjadi 90%, supaya biaya telusurnya terbagi ke
  penambahan berikutnya: 100.000 sesi beruntun selesai dalam sekitar 6 detik.
- **Batas yang diterima:** sesi pengunjung yang diisi aplikasi dihitung berisi,
  dan kuncian ikut dibuang bila lebih dari 90% catatan sedang terkunci.
- Kunci pembatas di atas 64 byte disimpan sebagai SHA-256, karena biasanya
  memuat nama kiriman klien.
- Hitungan kegagalan yang lebih tua dari `jeda` dimulai dari awal. Laju tebakan
  yang diizinkan tidak bertambah: kuncian memang sudah terhapus sesudah `jeda`.

## Pengujian

Golden `web_batas_memori`. Batas laju per alamat tetap tugas reverse proxy.
