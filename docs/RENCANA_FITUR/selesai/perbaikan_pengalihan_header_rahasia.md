<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Perbaikan: header rahasia saat pengalihan HTTP

- **Status:** selesai
- **Target versi:** 1.9.0

## Masalah

`http_ambil` dan `jaringan.unduh` memakai `kepala=` yang sama untuk setiap
lompatan pengalihan, termasuk ke server lain.

## Keputusan

- Asal = skema, host (tidak peka huruf besar/kecil), dan port. Pengalihan ke
  asal yang sama membawa semua header.
- Ke asal lain, `Authorization`, `Cookie`, dan `Proxy-Authorization` dibuang dan
  tidak dikembalikan, walau rantainya balik ke asal pertama. Peningkatan
  `http` -> `https` di host yang sama juga berpindah asal.
- `https` -> `http` tetap ditolak seperti sebelumnya, bukan hanya dibuang
  headernya.
- Header lain tetap diteruskan: nama header rahasia khusus aplikasi tidak bisa
  ditebak. Panduan menyarankan `maks_pengalihan=0`.
- Satu fungsi, `_http_kepala_lanjut` di `pustaka/http.idk`, dipakai keduanya.
  Kamus pemanggil tidak diubah.

## Uji

`tests/http_pengalihan_server.sh` dengan dua server: asal sama, beda port, beda
host, balik ke asal pertama, dan nama host dengan huruf besar, masing-masing
lewat kedua fungsi.
