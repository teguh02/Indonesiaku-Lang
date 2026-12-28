<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: modul publik `lokalisasi`

- **Status:** selesai (V1; yang belum ada di §7)
- **Target versi:** 1.9.0
- **Fase:** 24, langkah 3 dan langkah 8 (bagian aplikasi multibahasa)

## 1. Masalah

Aplikasi web Indonesiaku belum punya cara baku untuk menampilkan
`Rp 15.000` kepada pembaca Indonesia dan `$1,234.50` kepada pembaca
Amerika. `ke_teks(1234567)` tidak mengelompokkan ribuan, `tanggal_waktu`
hanya mengenal nama bulan Indonesia, dan pesan dua bahasa ditulis dengan
rantai `jika bahasa == "en"`. Menghitung uang dengan desimal biner juga
membulatkan tanpa terlihat (`0.1 + 0.2`).

## 2. API

Modul `.idk` murni, tanpa perubahan `src/`, kata kunci, atau builtin.

| Nama | Isi |
|---|---|
| `format_angka(nilai, lokal, desimal, pembulatan)` | `1.234.567,89` / `1,234,567.89` |
| `format_persen(nilai, lokal, desimal, pembulatan)` | `0.256` menjadi `26%` |
| `format_uang(jumlah, kode, lokal, desimal, pembulatan)` | `Rp 15.000`, `$1,234.50`, `¥1,500` |
| `format_tanggal(waktu, lokal, gaya)` | `lengkap`, `panjang`, `sedang`, `pendek` |
| `format_jam(waktu, lokal, gaya)` | `sedang` (dengan detik), `pendek` |
| `format_tanggal_jam(waktu, lokal, gaya, gaya_jam)` | gabungan keduanya |
| `format_pola(waktu, pola, lokal)` | pola sendiri dengan nama hari/bulan locale |
| `bentuk_jamak(nilai, lokal)` | `nol`, `satu`, `dua`, `sedikit`, `banyak`, `lain` |
| `Katalog(isi, bawaan, kunci_hilang)` | `.pesan()`, `.jamak()`, `.periksa()` |
| `daftar_lokal()`, `daftarkan()`, `daftarkan_mata_uang()` | locale dan mata uang tambahan |
| `GalatLokalisasi` | semua kegagalan modul ini |

`lokal` selalu ditulis pemanggil: bawaan tersembunyi membuat halaman berbahasa
campuran tanpa galat.

## 3. Semantik

**Locale.** Bawaan `id-ID` dan `en-US`. `id_id` dinormalkan menjadi `id-ID`,
dan `id` berarti locale pertama yang terdaftar untuk bahasa itu. Locale lain
adalah galat, termasuk `en-GB`: menebak `en-US` akan menukar hari dan bulan
pada `3/5/24`. Locale OS tidak pernah dibaca, jadi hasil sama di semua OS.

**Bilangan.** Masukan `bulat`, `desimal`, atau teks `-1234.50` (titik desimal,
tanpa pemisah ribuan dan eksponen, paling banyak 1000 digit). Semua pembulatan
dikerjakan pada digit teks. Untuk `desimal`, digitnya adalah bentuk terpendek
yang dicetak `ke_teks`, sama dengan yang dilihat pengguna. `nan` dan takhingga
ditolak. Tanpa `desimal`, paling banyak tiga angka pecahan (CLDR). Hasil nol
tidak pernah bertanda minus.

**Uang.** `jumlah` adalah `bulat` dalam satuan terkecil atau teks desimal dalam
satuan utama. Tipe `desimal` **ditolak**: nilainya bisa sudah bergeser sebelum
sampai ke modul ini. Satuan terkecil: USD 1/100, JPY 1, IDR 1 rupiah.

> IDR memakai 0 digit, bukan 2 seperti ISO 4217 dan pola baku CLDR
> (`Rp 15.000,00`): sen tidak lagi beredar, CLDR sendiri memberi 0 digit untuk
> pembayaran tunai, dan program di Indonesia menyimpan rupiah utuh. Layanan
> yang menghitung IDR dalam sen harus dibagi 100 dulu. `desimal = 2`
> menampilkan sen.

**Pembulatan** (parameter `pembulatan`): `"menjauhi_nol"` (bawaan; tepat
setengah dibulatkan menjauhi nol), `"genap"` (tepat setengah ke digit genap),
`"tolak"` (galat bila ada digit bukan nol yang akan hilang).

**Jamak.** Kategori CLDR dengan nama Indonesia. Bilangan dinilai sebagaimana
ditampilkan `format_angka`: `1.0` tampil `1`, jadi `satu`.

**Katalog.** Kamus bahasa -> kunci -> teks, atau kamus bentuk jamak yang wajib
memuat `lain`. Kurung kurawal literal ditulis `{{` dan `}}`. Semua pesan diurai
saat `Katalog` dibuat, jadi pesan rusak ketahuan saat aplikasi mulai.

- Cadangan: `id-ID` -> `id` -> bahasa bawaan. Bentuk jamak dan format `{n}`
  mengikuti bahasa pesan yang ditemukan, bukan bahasa yang diminta.
- Parameter adalah data: hanya disalin, tidak dievaluasi dan tidak diurai ulang.
  Hanya teks dan `bulat` yang diterima; nilai lain diformat pemanggil dulu.
- Parameter kurang adalah galat. Parameter berlebih diabaikan, karena
  terjemahan boleh tidak memakai semuanya.
- Kunci yang tidak ada di semua cadangan adalah galat, atau mengembalikan
  kuncinya bila `kunci_hilang = "kunci"`.
- `periksa()` mendaftar kunci dan parameter yang berbeda antarbahasa.
- Hasilnya **bukan HTML aman**. `templat` meng-escape-nya; jangan pakai `aman()`.

## 4. Rencana implementasi

| Berkas | Perubahan |
|---|---|
| `pustaka/lokalisasi.idk` | baru; memakai `tanggal_waktu` untuk memeriksa waktu |
| `examples/pustaka_lokalisasi*.idk` | golden |
| `examples/web_dwibahasa.idk`, `examples/uji_web_dwibahasa.idk` | aplikasi dan ujinya |
| `tests/lokalisasi_cldr.js` + `.sh` | pembanding dengan CLDR lewat `Intl` di Node |

Data locale dibangun di dalam fungsi karena satu chunk memuat 256 konstanta.

## 5. Pengujian

- Golden: negatif, nol, int64 terkecil, 40 digit, batas pembulatan, jamak
  0/1/2, locale tak dikenal, parameter kurang/berlebih, teks non-ASCII.
- `tests/galat/`: uang bertipe desimal, locale tak dikenal, parameter hilang.
- Pembanding CLDR: 6.146 bilangan, tanggal, dan bentuk jamak sama dengan
  **CLDR 47.0** (ICU 77.1 di Node 22.19). Tidak ada unduhan; dilewati bila Node
  tidak ada atau ICU-nya tidak memuat `id`. Untuk versi CLDR lain perbedaan
  hanya dilaporkan, supaya pembaruan Node tidak memerahkan CI.
- Pola gabungan `sedang` untuk `id` (`5 Mar 2024, 00.05`) sama di ICU 77.1 dan di
  ICU 72.1 bawaan Windows (CLDR 42), tetapi data Babel 2.18 menulisnya tanpa
  koma. Yang diikuti ICU.

## 6. Dampak dokumentasi & tooling

- [x] `website/panduan/07_PUSTAKA_STANDAR.md` §2.45, `01_PERKENALAN.md`
- [x] `website/referensi/katalog.json`
- [x] `CHANGELOG.md`, `docs/ROADMAP.md`, `docs/ANALISIS/02_PETA_FITUR_PYTHON.md`
- [x] `docs/TESTING/*.md`, `README.md`, `AGENTS.md`

Tidak ada kata kunci atau builtin baru, jadi ekstensi VS Code tidak berubah.

## 7. Batas V1 dan alternatif

- **Perbedaan sengaja dengan CLDR:** IDR 0 digit (§3), nol tanpa minus, dan
  spasi biasa sebelum `AM`/`PM` (CLDR memakai U+202F, yang sering merusak
  pembandingan teks).
- **Belum ada:** nama zona waktu, format akuntansi, bentuk ringkas (`1,2 rb`),
  pemilihan bahasa dari `Accept-Language`, pengurutan menurut bahasa, bilangan
  dalam teks ("dua belas"), pembacaan angka berformat lokal, dan kelompok digit
  selain tiga.
- **ICU MessageFormat** ditolak: bahasa mini di dalam pesan sulit dibaca
  penerjemah dan `.jamak()` sudah cukup untuk V1.
- **Locale OS** (`setlocale`) ditolak: hasilnya berbeda antar-mesin.
