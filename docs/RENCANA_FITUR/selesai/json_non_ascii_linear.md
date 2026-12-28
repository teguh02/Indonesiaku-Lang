<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Perbaikan: `pustaka/json.idk` kuadratik untuk teks non-ASCII

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** temuan validasi REST API (milestone lintas fase di ROADMAP)

## 1. Masalah

`teks[i]` dan `potong()` O(1) untuk teks ASCII, tetapi O(n) begitu teks memuat
satu karakter non-ASCII. `json_urai` dan `json_escape` memakainya per karakter,
jadi biayanya O(n²). Terukur di Windows (waktu CPU): string 16.000 karakter "é"
156 ms, 32.000 karakter 718 ms.

## 2. Perbaikan

`daftar(teks)` dipanggil sekali lalu dibaca per indeks, pola yang sudah dianjurkan
`AGENTS.md` dan dipakai `pustaka/xml.idk`. API, keluaran, dan posisi di pesan
galat tidak berubah. Argumen bukan teks tetap `GalatTipe`, dengan pesan yang kini
menyebut `json_urai`, bukan fungsi dalam yang kebetulan gagal.

Harganya: teks ASCII sekitar 1,5 kali lebih lambat (120 KB: 62 ms menjadi 93 ms)
karena daftar karakternya dibangun dulu. Itu diterima; jalur khusus ASCII berarti
dua pengurai.

## 3. Pengujian

- `tests/pustaka_performa.sh` bagian "json non-ASCII": pertumbuhan 2x masukan.
- Keluaran modul lama dan baru dibandingkan pada 1.500 dokumen acak (termasuk bita
  bukan UTF-8 dan escape) serta 13 kasus galat: identik.
- Golden `json_ketat`, `json_pakai`, `log_json` tidak berubah;
  `pustaka_antrean_gagal` berubah satu baris karena pesan di atas.
