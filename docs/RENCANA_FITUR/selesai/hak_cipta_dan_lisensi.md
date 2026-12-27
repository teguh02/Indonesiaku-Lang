<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana: penegasan hak cipta di setiap berkas

- **Status:** selesai
- **Target versi:** rilis berikutnya (tidak mengubah perilaku program)
- **Pemilik:** Teguh Rijanandi

## 1. Masalah

Indonesiaku tercatat sebagai ciptaan di DJKI (No. Pencatatan 001708421,
17 Desember 2026), tetapi repositori tidak menyebutkannya di mana pun. `LICENSE`
menulis pemiliknya "Proyek Indonesiaku", yang bukan orang maupun badan, sehingga
tidak cocok dengan pemegang hak cipta yang tercatat. Catatan tambahan di bawah teks
MIT-nya juga membuat GitHub menampilkan lisensi repo sebagai "tidak dikenal". Berkas yang disalin satu per
satu keluar dari repo tidak membawa asal-usulnya sama sekali.

Pemilik proyek ingin dua hal sekaligus: karyanya jelas dilindungi hak cipta, dan
orang lain tetap boleh mengubah serta berkontribusi.

## 2. Keputusan lisensi: tetap MIT

Lisensi proyek ini sejak awal adalah **MIT**, dan MIT sudah memenuhi kedua
keinginan itu: hak cipta tetap pada pencipta, orang lain diberi izin memakai dan
mengubah, dengan syarat pemberitahuan hak cipta dipertahankan.

| Lisensi | Boleh diubah/dikontribusi | Turunan wajib tetap terbuka | Catatan |
|---|---|---|---|
| **MIT (dipakai)** | ya | tidak | Paling sederhana; wajib menyertakan pemberitahuan |
| Apache-2.0 | ya | tidak | Tambah izin paten dan kewajiban menandai berkas yang diubah |
| MPL-2.0 | ya | hanya berkas yang diubah | Jalan tengah |
| GPL-3.0 / AGPL-3.0 | ya | ya, seluruh turunan | Mencegah versi tertutup; mengurangi pemakaian industri |

Mengganti lisensi adalah keputusan pemilik proyek dan tidak dilakukan di sini.
Hal yang perlu diketahui sebelum menggantinya: versi yang sudah terbit (sampai
1.8.0) tetap MIT selamanya bagi yang sudah menerimanya, dan bagian yang ditulis
kontributor lain perlu persetujuan mereka bila syaratnya tidak kompatibel. Bila
lisensi diganti, ubah `LISENSI` di `tools/hak_cipta.py` dan `REUSE.toml`.

## 3. Rancangan

Pemberitahuan lima baris di awal setiap berkas, dalam sintaks komentarnya:

```text
SPDX-FileCopyrightText: <tahun> Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
<tautan permanen PDKI>
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
```

- **SPDX** dipakai supaya GitHub, pemindai lisensi, dan distro bisa membacanya
  secara otomatis.
- **"dan kontributor"**: kontributor memegang hak cipta atas bagian mereka.
  Menulis satu nama saja akan keliru untuk berkas yang ikut mereka tulis.
- **Tautan**: alamat `/detail/<hash>` di peramban tidak dipakai. Hash-nya selalu
  `e3b0c442…b855` (SHA-256 dari teks kosong) untuk ciptaan apa pun, dan pengunjung
  lain dialihkan ke pencarian kosong. Bentuk `/link/<heksa>` memuat nomor
  permohonan dan membuka halaman yang benar.

### Berkas yang tidak disisipi

Ditutup oleh `REUSE.toml`, bukan dilewati diam-diam:

- JSON dan `.code-snippets` (tidak mengenal komentar), gambar, `.dat`, `.txt`;
- `tests/expected`, `tests/galat`, `tests/format`, `tests/lint`, `tests/uji`,
  `tests/data`: dibandingkan per byte atau mengunci nomor baris;
- `src/sqlite3.*` dan `src/vendor/**`: karya pihak ketiga dengan lisensinya
  sendiri. Mengklaimnya akan salah secara hukum.

## 4. Penjagaan

`tools/hak_cipta.py` memeriksa bahwa setiap berkas memuat pemberitahuan atau
tercakup `REUSE.toml`, dan gagal bila sebuah pola tidak lagi cocok dengan berkas
apa pun. Dijalankan di job *Verify Documentation*, yang menggagalkan CI. `--tulis` memasangnya di berkas
baru dengan mempertahankan shebang, doctype, BOM, dan akhir baris.

## 5. Dampak

- Nomor baris di `pustaka/*.idk` bergeser enam baris, sehingga jejak panggilan di
  `tests/galat/*.err` yang menyebut berkas pustaka diperbarui.
- Tidak ada perubahan perilaku: komentar dibuang oleh scanner.

## 6. Di luar cakupan

- Pendaftaran **merek** untuk nama dan logo Indonesiaku. Hak cipta melindungi
  kode dan dokumentasi, bukan nama; itu proses terpisah di DJKI.
- Dokumen ini bukan nasihat hukum.
