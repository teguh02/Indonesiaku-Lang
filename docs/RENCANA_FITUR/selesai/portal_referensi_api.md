<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: portal referensi API di situs (Fase 19)

- **Status:** selesai (V1; sisa di §5)
- **Target versi:** dokumentasi situs, boleh terbit tanpa menaikkan versi interpreter
- **Pemilik:** Teguh Rijanandi

## 1. Masalah

Panduan `07_PUSTAKA_STANDAR.md` menjelaskan pustaka sebagai bacaan panjang
(hampir 4.000 baris). Untuk pertanyaan pendek seperti "apa argumen ketiga
`ambil()`?" pembaca harus menggulir atau memakai Ctrl+F, tidak ada tautan ke
satu fungsi, dan tidak ada yang memeriksa apakah daftar fungsinya lengkap.

## 2. Audit

| Bagian | Temuan |
|---|---|
| `website/docs.html` | Pembaca Markdown. Satu berkas `.md` per layar; tautan `#panduan/x.md`, tanpa anchor per judul dan tanpa pencarian. Navigasi memakai `replaceState`, jadi tombol Kembali tidak melewati riwayat antardokumen. |
| `website/assets/app.js` | Menyediakan `t18n()`, `indkLang()`, `indkSalinTeks()`, `indkVersi`, dan sinyal `indk:lang`. Semuanya dipakai ulang; tidak perlu mekanisme bahasa atau salin kedua. |
| `website/assets/i18n.json` | Kunci `id` dan `en` harus sama. Hanya teks antarmuka; isi referensi berada di katalog. |
| `07_PUSTAKA_STANDAR.md` | Hanya berbahasa Indonesia. Tabelnya menulis `terurut(d, menurun=salah)`, padahal builtin menolak argumen bernama: nama parameter builtin di C tidak ada, yang ada hanya jumlah dan urutannya. |
| `src/vm.c` | 129 builtin publik dan 36 builtin internal berawalan `_` pada saat audit, 19 kelas galat, dan variabel `argumen`. Lima tabel metode memetakan sebagian builtin ke `teks`, `daftar`, `tupel`, `himpunan`, dan `kamus`. |
| `pustaka/` | Tanda tangan bisa dibaca langsung dari baris `fungsi`/`kelas`, termasuk yang ditulis dalam beberapa baris (`Aplikasi.pantau`). |

## 3. Rancangan

**Satu sumber:** `website/referensi/katalog.json`, ditulis tangan dan dibaca
langsung oleh halaman. Tidak ada langkah build. Per entri: `nama`, `jenis`,
`kategori`, `modul`, `signature`, `parameter`, `kembali`, `galat`, `sejak`,
`sumber`, `contoh`, `sinonim`, `terkait`. Semua uraian berpasangan `id`/`en`.

**Cakupan V1:** semua builtin publik, kelas galat, `argumen`, dan sembilan
modul: `teks`, `daftar`, `kamus`, `matematika`, `json`, `berkas`, `http`,
`web`, `db`. Modul lain didaftar di `belum_tercakup` dan ditampilkan apa adanya.

**Cakupan sekarang:** semua modul publik di `pustaka/`; `belum_tercakup`
kosong dan bagiannya di beranda tidak ditampilkan. Daftar itu tetap dipakai
untuk modul baru yang referensinya menyusul. Ukuran katalog sekitar 680 KB
(115 KB dengan gzip) untuk 573 entri; di peramban, membangun beranda
23 ms dan indeks A–Z 77 ms, jadi berkasnya belum dipecah per kategori.

**Tautan permanen:** `/referensi/#<slug>`; slug builtin dan pustaka berawalan
sama dengan namanya (`#panjang`, `#teks_pisah`), anggota modul bernamespace
memakai `modul.nama` (`#web.Aplikasi`). Slug tidak berubah saat entri pindah
kategori.

**Sejak versi:** versi pertama yang tag git-nya memuat definisi itu. Yang belum
ada di tag mana pun memakai `null` dan ditampilkan sebagai "belum dirilis".

**Halaman:** `website/referensi/index.html` dan `website/assets/referensi.js`.
Isi katalog dirender lewat `textContent`, tidak pernah `innerHTML`.

## 4. Pemeriksa

`tests/referensi_api.js` (dibungkus `tests/referensi_api.sh`), dijalankan
`tests/test_all.sh` dan pekerjaan Windows di CI:

1. builtin, kelas galat, tabel metode, dan modul sama dua arah dengan sumber;
2. tanda tangan pustaka sama persis dengan kode; jumlah argumen builtin
   dibuktikan dengan memanggilnya lewat `indk`;
3. slug unik, tautan `terkait` dan berkas `sumber` ada, teks dua bahasa lengkap;
4. `sejak` dicocokkan dengan tag git bila tag tersedia;
5. setiap contoh dijalankan; stdout, stderr, dan kode keluar harus sama persis.
   Contoh yang butuh server luar memakai `contoh.tidak_dijalankan`
   (`{id, en}`, alasannya) sebagai ganti keluaran: hanya dikompilasi dengan
   `indk --dis`, dan halamannya menyebut bahwa contoh itu tidak dijalankan.

## 5. Di luar V1

- Halaman HTML terpisah per API (untuk mesin pencari). Rute `#` cukup untuk
  pembaca, tetapi mesin pencari hanya melihat satu halaman.
- `Kembali` dari halaman lain ke `/referensi/#entri` memuat ulang halaman penuh:
  Senna melakukannya untuk entri riwayat yang dibuat anchor biasa. Tujuannya
  tetap benar.
- Bagian Tutorial per topik dan tombol "coba di playground".

## 6. Risiko

- Menambah builtin atau modul tanpa entri katalog kini menggagalkan CI. Itu
  tujuannya; pesan pemeriksa menyebut apa yang harus ditambahkan.
- Aset memakai `?v=<versi>`; katalog dimuat dengan penanda yang sama. Mengubah
  katalog di antara dua rilis baru terlihat setelah cache peramban berakhir.
