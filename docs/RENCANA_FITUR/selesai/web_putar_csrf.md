<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: token CSRF diganti saat sesi diputar

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** Fase 13, pengerasan modul `web`

## Masalah

`TokoSesi.putar()` mengganti ID sesi tetapi membawa token CSRF lama, sehingga
token dari sebelum login tetap berlaku sesudahnya. Keputusan awal di
[web_csrf.md](web_csrf.md) memang memindahkannya supaya formulir yang sudah
terbuka tetap sah.

## Perubahan

`putar()` membuang `_csrf` dari isi sesi. `token_csrf()` membuat yang baru pada
pemanggilan berikutnya. Isi sesi yang lain tetap pindah.

**Kompatibilitas:** formulir yang dimuat sebelum login lalu dikirim sesudahnya
dijawab 403. Aplikasi yang mengalihkan halaman sesudah login tidak terpengaruh.

## Pengujian

Golden `web_csrf`: token berganti, token lama ditolak, token baru sah, dan isi
sesi tetap pindah. `tests/web_csrf.sh` dan `tests/keamanan_app.sh` tetap lulus.
