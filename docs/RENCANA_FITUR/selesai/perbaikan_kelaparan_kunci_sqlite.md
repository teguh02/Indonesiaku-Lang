<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Perbaikan: pekerja antrean mati "database is locked" di disk sibuk

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** Teguh Rijanandi

## 1. Masalah

`tests/antrean_pekerja.sh` kadang gagal di Linux: satu dari tiga pekerja keluar
dengan kode 70, "SQLite: database is locked", biasanya saat melaporkan tugas
yang sudah selesai. Akibatnya bagi pengguna: proses pekerja mati, dan tugas itu
dikerjakan ulang setelah sewanya habis. Ini cacat produk, bukan cacat uji.

## 2. Penyebab

Bukan `busy_timeout` yang tidak terpasang, bukan `BEGIN` *deferred*, dan bukan
WAL (antrean memakai jurnal bawaan). Diukur dengan mencatat setiap kunci di
dalam SQLite: penunggu menyerah setelah 59 kali mencoba, 5,01 detik, tepat
seperti yang diminta. Selama itu satu pekerja lain menulis 121 kali.

SQLite tidak punya antrean penunggu; tiap proses mengecek ulang sendiri, dan
penunggu bawaannya berhenti di jeda 100 ms. Pekerja yang sibuk memegang kunci
selama tiga `fsync` (30–40 ms, sampai 600 ms saat disk sibuk), lalu melepasnya
hanya 0,3–6 ms sebelum mengambilnya lagi. Penunggu kalah di setiap pengecekan.

## 3. Perbaikan

| Bagian | Perubahan |
|---|---|
| `src/db.c` | `db_batas_tunggu()` memasang penunggu sendiri yang mengecek tiap 1–5 ms secara acak, bukan `sqlite3_busy_timeout()`. Arti batasnya tidak berubah. Berlaku untuk semua pemakai `db_*`, termasuk `masukkan()` dari server web |
| `pustaka/antrean.idk` | `Pekerja` menunggu sampai 60 detik dan berhenti 10 ms sesudah setiap tugas. `masukkan()` tetap 5 detik |

Semuanya perlu. Pengecekan rapat saja masih gagal 1 dari 60 putaran, karena
disk yang tersendat bisa menghabiskan 5 detik. Batas panjang saja tidak menolong
`masukkan()`, dan tidak cukup bila penangannya sangat cepat: celahnya 0,3 ms.

**Mengapa acak.** Versi pertama mengecek tiap 5 ms tetap dan masih gagal di CI
Alpine: 16 kali 5,07 ms hampir sama dengan periode pemegang kunci (81 ms), jadi
pengecekan selalu jatuh di fase yang sama dan melewati celahnya. Simulasi dengan
timer presisi: jeda tetap gagal sampai 78%, jeda acak 0%.

**Mengapa pekerja berhenti sebentar.** Pengecekan serapat apa pun tidak menolong
bila celahnya nyaris nol. Kunci 300 ms tanpa jeda membuat `Antrean(...)` pun
gagal dibuka dalam 5 detik; dengan celah 10 ms, 0 gagal dari 20. Jedanya harus
lebih lama daripada selang cek terpanjang. Harganya: satu pekerja paling banyak
sekitar 100 tugas per detik, di atas batas V1 yang sudah tertulis.

Lama tidur diukur, bukan dijumlahkan dari yang diminta, karena Windows
membulatkan tidur 5 ms menjadi sekitar 15 ms. Jamnya jam dinding, jadi tiap
langkah dibatasi supaya penyetelan jam tidak mengakhiri atau memperpanjang
penantian.

**Konsekuensi.** Penangan yang meninggalkan transaksinya sendiri terbuka di
berkas yang sama kini membuat pekerja berhenti setelah 60 detik, bukan 5.
Membaca `PRAGMA busy_timeout` sesudah `db_batas_tunggu()` memberi 0, karena
SQLite hanya mengingat angka milik penunggu bawaannya.

**Alternatif yang ditolak:** WAL otomatis (mengubah berkas basis data milik
pengguna, lihat `sqlite_batas_tunggu.md`); mencocokkan teks "database is locked"
lalu mengulang di `antrean.idk`; melonggarkan ujinya.

## 4. Pengujian

`tests/antrean_pekerja.sh` bagian 3: satu proses memegang kunci 80 ms dan
melepasnya 1 ms terus-menerus, sementara proses lain memasukkan 8 tugas. Tidak
bergantung pada kecepatan disk.

Jeda pekerja tidak punya tes otomatis: gejalanya hanya muncul di disk yang
lambat. Angkanya di bagian 3 diukur dengan kunci buatan.

Linux (WSL). "Beban" = empat salinan uji berjalan bersamaan ditambah dua proses
yang menulis dengan `dsync`.

| Uji | Sebelum | Sesudah |
|---|---|---|
| Bagian 1–2, beban | 7 gagal dari 40 | 0 gagal dari 120 |
| Bagian 3 | 10 gagal dari 10 | 0 gagal dari 100 (Alpine) |
| Alpine (musl), batas dipersempit 1 detik, jeda tetap lawan acak | 14 gagal dari 360 | 2 gagal dari 360 |
