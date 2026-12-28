<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# 11. Membuat Proyek: `indk buat`

`indk buat` membuat proyek yang **langsung jalan**: kode contoh, tes,
dokumentasi awal, dan CI. Tidak ada yang perlu disunting sebelum
`indk` dan `indk uji` bisa dipakai.

| Perintah | Hasil |
|---|---|
| `indk buat aplikasi <nama>` | Aplikasi REST: modul, konfigurasi, SQLite, tes |
| `indk buat pustaka <nama>` | Paket yang bisa dipasang dengan `indk paket tambah` |
| `indk buat plugin <nama>` | Paket yang memasang diri ke aplikasi `web` |

## 11.1 Memulai

```text
$ indk buat aplikasi toko
dibuat aplikasi 'toko' di ./toko

Langkah berikutnya:
  cd ./toko
  indk utama.idk
  indk uji tests/uji_aplikasi.idk
```

Opsi (sama untuk ketiga jenis):

| Opsi | Arti |
|---|---|
| `--di <direktori>` | Direktori induk; harus sudah ada. Bawaan: direktori kerja |
| `--penulis <nama>` | Nama untuk `LICENSE` dan manifest |
| `--lisensi MIT` atau `--lisensi tanpa` | Bawaan `MIT`; `tanpa` tidak menulis `LICENSE` |
| `--tanya` | Tanyakan penulis dan lisensi yang belum diberikan |

Tanpa `--tanya`, perintah ini tidak pernah menunggu masukan, jadi aman dipakai
di skrip dan CI. Kode keluar: `0` berhasil, `1` ditolak atau gagal, `2`
pemakaian salah.

**Nama** hanya boleh berisi huruf kecil, angka, dan `_`, karena nama itu yang
ditulis di `impor`. Kata kunci (`jika`), fungsi bawaan (`cetak`), dan nama
modul pustaka standar (`json`) ditolak.

**Tidak ada yang ditimpa.** Bila `<nama>` sudah ada, berupa apa pun, perintah
berhenti tanpa mengubah apa-apa:

```text
$ indk buat pustaka sapa
indk buat pustaka: galat: './sapa' sudah ada; tidak ada yang diubah
```

Semua berkas hasilnya milik Anda, dengan lisensi pilihan Anda.

## 11.2 Aplikasi

```text
toko/
├── indonesiaku.toml          # manifest; menandai akar proyek
├── utama.idk                 # titik masuk
├── modul/
│   ├── pengaturan.idk        # skema konfigurasi
│   ├── basis_data.idk        # koneksi SQLite dan migrasi
│   ├── catatan.idk           # validasi dan query
│   └── rute.idk              # rute HTTP
├── tests/uji_aplikasi.idk    # uji tanpa membuka port
├── .env.contoh
├── README.md, LICENSE, .gitignore, .gitattributes
└── .github/workflows/uji.yml
```

Jalankan `indk utama.idk`, lalu dari terminal lain:

```bash
curl http://127.0.0.1:8080/catatan
curl http://127.0.0.1:8080/health
```

Port, alamat, dan berkas basis data dibaca dari `.env` (salin dari
`.env.contoh`) atau variabel lingkungan; variabel lingkungan yang menang.
Contoh ini belum punya autentikasi: baca [Deployment](08_DEPLOYMENT.md)
sebelum membukanya ke internet.

## 11.3 Pustaka

```text
sapa/
├── indonesiaku.toml
├── sapa.idk                  # yang dimuat `impor sapa`
├── examples/penggunaan.idk
├── tests/
│   ├── uji_sapa.idk          # termasuk uji masukan yang salah
│   └── harapan/penggunaan.txt   # keluaran contoh yang diharapkan
├── README.md, CHANGELOG.md, CONTRIBUTING.md, LICENSE
├── .gitignore, .gitattributes
└── .github/workflows/uji.yml
```

Dari template sampai dipakai proyek lain:

```bash
indk buat pustaka sapa
cd sapa
indk uji tests/uji_sapa.idk          # tulis fungsi Anda di sapa.idk, uji di sini
cd ../toko
indk paket tambah sapa --path ../sapa
```

Setelah itu `impor sapa` bekerja di `toko`. Untuk membagikannya, unggah
repositori itu ke GitHub, beri tag, dan pemakai memasangnya dengan
`indk paket tambah sapa --git <url> --tag v0.1.0`
(lihat [Manajer Paket](10_MANAJER_PAKET.md)). Registri paket belum tersedia.

## 11.4 Plugin

Plugin adalah **pustaka biasa** dengan satu kontrak: fungsi `pasang(app, ...)`
yang menerima `web.Aplikasi`, menambah perilaku lewat titik kait yang sudah
disediakan `web`, lalu mengembalikan `app`.

| Titik kait | Kegunaan |
|---|---|
| `app.gunakan(fungsi(req, teruskan) { ... })` | *Middleware* untuk setiap permintaan |
| `app.rute(metode, pola, fungsi(req) { ... })` | Rute baru |

Contoh yang dibuat menghitung permintaan dan melaporkannya di `/<nama>`.
Aplikasi memakainya dengan:

```indonesiaku-takjalan
impor web
impor hitung

variabel app = web.Aplikasi()
hitung.pasang(app, jalur = "/statistik")
```

Ini bukan pemuat plugin native: ekstensi yang ditulis dalam C belum didukung.

## 11.5 `impor` dari `tests/` dan `examples/`

Direktori yang berisi `indonesiaku.toml` adalah **akar proyek**. Modul yang
tidak ditemukan di tempat lain dicari di sana, jadi `tests/uji_sapa.idk` bisa
menulis `impor sapa`, dan `tests/uji_aplikasi.idk` bisa menulis
`impor modul.rute`, dari direktori kerja mana pun. Urutan lengkapnya ada di
[Manajer Paket §10.5](10_MANAJER_PAKET.md).

## 11.6 CI

`.github/workflows/uji.yml` menguji di Linux, Windows, dan macOS setiap kali
ada *push* atau *pull request*. Workflow itu mengunduh rilis Indonesiaku dengan
versi yang sama dengan interpreter yang membuat proyek. Setelah menaikkan
`interpreter_minimum` di manifest, naikkan juga versi di sana.
