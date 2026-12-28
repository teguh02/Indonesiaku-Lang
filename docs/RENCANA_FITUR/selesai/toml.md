<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->
# Rencana Fitur: modul publik `toml`

- **Status:** selesai (TOML; YAML ditunda, lihat §7)
- **Target versi:** rilis minor berikutnya sesudah 1.8.0
- **Fase:** 24, butir 4 (separuh TOML) dan butir 5 (sumber TOML)

## 1. Masalah

`indonesiaku.toml` dibaca pengurai kecil privat (`urai_toml` di
`pustaka/paket.idk`), tetapi program pengguna tidak punya cara membaca TOML.
`konfigurasi.muat(berkas = "aplikasi.toml")` hari ini gagal:

```text
aplikasi.toml: format .toml belum didukung (baru .env dan INI)
```

Pengurai privat itu juga hanya mengenal sebagian kecil TOML: tanpa larik,
desimal, tanggal, teks berkutip tunggal, teks multi-baris, atau kunci bertitik.

## 2. API

```text
impor toml
dari toml impor GalatTOML

data = toml.urai("judul = \"Toko\"\n[db]\nport = 5432\n")
data = toml.baca("aplikasi.toml")
teks = toml.bentuk(data)
```

| Nama | Isi |
|---|---|
| `urai(teks, sumber="<teks>", batas_ukuran, batas_kedalaman)` | kamus |
| `baca(jalur, batas_ukuran, batas_kedalaman)` | sama, dari berkas; ukuran diperiksa sebelum dibaca |
| `bentuk(data)` | teks TOML yang bila diurai lagi menghasilkan data yang sama |
| `TanggalLokal`, `WaktuLokal` | tanggal tanpa jam, jam tanpa tanggal |
| `GalatTOML` | `.pesan` (`sumber:baris:kolom: alasan`), `.alasan`, `.sumber`, `.baris`, `.kolom` |

Nama `urai`/`bentuk` mengikuti `pustaka/xml.idk`. Tidak ada kata kunci,
builtin, atau perubahan C.

## 3. Semantik

Acuan: TOML 1.0.0. Pemetaan tipe:

| TOML | Indonesiaku |
|---|---|
| string (empat bentuk) | teks |
| integer | bulat; di luar int64 adalah galat, bukan pembulatan |
| float, `inf`, `nan` | desimal |
| boolean | logika |
| array, larik tabel | daftar |
| table, tabel sebaris | kamus (urutan kunci dipertahankan) |
| offset/local date-time | `tanggal_waktu.TanggalWaktu` (ber-offset / naif) |
| local date | `toml.TanggalLokal`, turunan `TanggalWaktu` yang ditulis tanpa jam |
| local time | `toml.WaktuLokal` |

`TanggalWaktu` cocok untuk dua bentuk pertama. Tanggal saja membutuhkan
turunan agar `bentuk()` tidak menambahkan `T00:00:00`. Jam saja tidak punya
padanan di `tanggal_waktu`, jadi dibuat kelas kecil. Pecahan detik dipotong ke
mikrodetik; detik 60 dan tahun 0000 ditolak (batas `TanggalWaktu`, sama dengan
`tomllib`).

**Aturan definisi ulang.** Tiap tabel punya status: `implisit` (dibuat header
anaknya, boleh didefinisikan sekali oleh `[header]`), `eksplisit`, atau
`bertitik` (dibuat kunci bertitik, tidak boleh didefinisikan `[header]` tetapi
boleh diberi sub-tabel). Tabel sebaris dan larik statis tertutup.

**Keamanan.** Bawaan 1 MiB dan 100 tingkat. Pesan galat menyebut lokasi dan
nama kunci, tetapi **tidak pernah mengutip nilai**: `sandi = rahasia123` (lupa
kutip) tidak boleh muncul di log. UTF-8 rusak dan karakter kendali ditolak.

**Kelonggaran yang disengaja:** satu BOM UTF-8 di awal diabaikan (berkas
Notepad), seperti sumber `.idk` dan `konfigurasi`.

**Batas `bentuk()`:** `kosong` tidak punya padanan dan ditolak, begitu juga
kunci bukan teks dan objek lain. Tupel ditulis sebagai larik. Komentar dan tata
letak asli tidak dipertahankan.

## 4. Dampak pada manajer paket

`paket.urai_toml(teks, berkas)` tetap ada, tetapi hanya memanggil modul `toml`
dan mengubah `GalatTOML` menjadi `GalatPaket`. Manifest tetap **bagian kecil**
TOML: `indk paket tambah/hapus` menyunting manifest per baris, jadi bentuk yang
bisa membentang beberapa baris atau mendefinisikan `[dependensi]` dengan cara
lain akan membuat penyuntingan itu merusak berkas. Yang tetap ditolak, dengan
lokasi: larik, teks berkutip tunggal, teks multi-baris, kunci dan tabel
bertitik, desimal, tanggal.

Perbedaan yang disengaja:

- Diterima sekarang: escape `\b \f \uXXXX \UXXXXXXXX`, bulat `+5`, `1_000`,
  `0x1F`, bulat sampai int64, nama tabel berkutip, BOM di awal.
- Ditolak sekarang karena bukan TOML sah: bulat berawalan nol (`007`),
  karakter kendali di dalam teks, nama tabel dengan spasi (`[a b]`), serta
  UTF-8 rusak atau karakter kendali di mana pun, termasuk di komentar (dulu
  komentar dibuang tanpa diperiksa).
- Lokasi galat mendapat nomor kolom.
- `toml` menjadi nama modul standar, jadi paket bernama `toml` ditolak.

Pembatasan dilakukan lewat titik masuk internal `toml._urai(..., ditolak)`,
bukan opsi publik.

## 5. Konfigurasi

`konfigurasi.muat(berkas = "x.toml")`, `urai_toml`, dan `baca_toml`. Tabel
diratakan menjadi `bagian.kunci` seperti INI, sedalam apa pun; larik tetap satu
nilai. Nilai TOML sudah bertipe, sehingga skema memeriksanya tanpa konversi
teks. Bila sebuah larik berisi tabel dengan kunci yang tampak rahasia, seluruh
larik disamarkan.

## 6. Pengujian

- Golden `pustaka_toml` (urai), `pustaka_toml_bentuk` (serializer bolak-balik),
  `pustaka_toml_galat` (dokumen tidak sah), `pustaka_konfigurasi_toml`.
- `tests/galat/toml_*`: galat tak tertangkap.
- `tests/paket_cli.idk`: tetap hijau, ditambah bentuk yang ditolak.
- `tests/pustaka_performa.sh`: pertumbuhan linear untuk `urai` dan `bentuk`.
- Diferensial terhadap `tomllib` Python 3.14 saat pengembangan (Python bukan
  dependensi suite): 62 dokumen uji CPython dan 5.700 dokumen acak/mutasi.
  1.332 kali sah di keduanya dengan nilai sama, dan keluaran `bentuk()` untuk
  semuanya dibaca `tomllib` kembali ke data yang sama; sisanya ditolak
  keduanya. Tidak ada perbedaan. Perbedaan yang diketahui dan disengaja, tidak
  ikut dibandingkan: bulat di luar int64 dan `1e999` (kami menolak), serta BOM
  di awal (kami menerima).

## 7. Ditunda

- **YAML** *(kini selesai sebagai subset aman, lihat `yaml.md`)*. Spesifikasinya jauh lebih besar (anchor/alias, tag, indentasi,
  tipe implisit yang mengejutkan seperti `no`) dan alias membuka serangan
  "billion laughs". Butuh rencana tersendiri dengan subset aman; TOML, JSON,
  dan INI sudah menutup kebutuhan konfigurasi.
- TOML 1.1 (tabel sebaris multi-baris, `\e`, `\xHH`, detik opsional): ditolak
  dengan galat.
- Penyuntingan yang mempertahankan komentar.

## 8. Alternatif

- **Pengurai di C:** lebih cepat, tetapi konfigurasi berukuran kecil dan modul
  data lain (`json`, `csv`, `xml`) juga ditulis dalam Indonesiaku.
- **Memakai `pola` (regex):** token TOML bergantung konteks, dan memotong teks
  untuk tiap pencocokan membuatnya kuadratik.
- **Manifest menerima TOML penuh:** ditolak, lihat §4.
