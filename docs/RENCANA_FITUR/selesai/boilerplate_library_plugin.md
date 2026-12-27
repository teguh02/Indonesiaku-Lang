<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: Generator Proyek `indk buat` (Fase 14 DX-01 + boilerplate pustaka/plugin)

- **Status:** selesai
- **Target versi:** rilis minor berikutnya sesudah 1.8.0
- **Pemilik:** Teguh R

## 1. Masalah

`indk paket mulai` hanya membuat `indonesiaku.toml`. Pengembang baru masih
harus menebak sendiri letak modul, konfigurasi, basis data, tes, dan CI;
`indk buat aplikasi toko` hari ini gagal dengan
`Tidak dapat membuka file "buat".` (kode 74).

## 2. Audit: yang sudah ada dan dipakai ulang

| Kebutuhan | Yang dipakai |
|---|---|
| Manifest | `indonesiaku.toml`, dibaca `pustaka/paket.idk`; generator tidak membuat format baru |
| Aturan nama paket | `paket.periksa_nama()`: huruf kecil/angka/`_`, nama perangkat Windows, modul standar |
| Kutipan TOML, pembersihan pohon | `paket._kutip()`, `paket.hapus_pohon()` (tidak mengikuti tautan) |
| Pengurai argumen dan bantuan | `pustaka/cli.idk` |
| Konfigurasi aplikasi | `konfigurasi.muat()` (`.env` + lingkungan + skema) |
| Basis data | `pustaka/db.idk` + `pustaka/migrasi.idk` |
| HTTP, health check, uji tanpa port | `web.Aplikasi`, `app.pantau()`, `pustaka/uji_http.idk` |
| Uji | `indk uji` (fungsi `uji_*`) |
| Pemuatan CLI yang tidak bisa dibajak proyek | `jalankanPustakaCli()` di `src/main.c` |

Dua hal **tidak** ada dan harus ditambah:

1. **Impor dari `tests/`.** `impor` mencari di direktori pengimpor,
   `INDK_PATH`, `pustaka/` di direktori kerja, pustaka standar, lalu
   `.indk_paket/`. Tidak satu pun menjangkau akar proyek, jadi
   `tests/uji_sapa.idk` tidak bisa `impor sapa`, padahal manajer paket
   mewajibkan `sapa.idk` di akar.
2. **Memeriksa apakah sebuah teks boleh menjadi nama.** Daftar kata kunci
   hanya ada di `src/scanner.c` dan daftar builtin hanya di `src/vm.c`.

## 3. Perintah

```text
indk buat aplikasi <nama>     aplikasi REST: modul, konfigurasi, SQLite, tes
indk buat pustaka <nama>      paket yang bisa dipasang `indk paket tambah`
indk buat plugin <nama>       paket yang memasang diri ke web.Aplikasi

  --di <direktori>     direktori induk (bawaan: direktori kerja; harus ada)
  --penulis <nama>     untuk LICENSE, README, dan manifest
  --lisensi <MIT|tanpa>  bawaan MIT; "tanpa" = tidak ada LICENSE
  --tanya              tanyakan penulis dan lisensi yang belum diberikan
```

Kode keluar: 0 berhasil, 1 ditolak/gagal (`galat: ...` di stderr), 2
pemakaian salah (dari `cli.idk`). Bawaannya tidak pernah membaca stdin, jadi
aman dipakai skrip dan CI.

"Plugin" berarti paket `.idk` yang diimpor aplikasi. Ini **bukan** pemuat
plugin native; tidak ada opsi templat C sampai Fase 15 stabil.

## 4. Semantik

### Nama

Satu aturan untuk ketiga jenis, karena nama menjadi `nama` di manifest dan
(untuk paket) nama di `impor`: `paket.periksa_nama()`, ditambah bukan kata
kunci, bukan nama builtin (`impor cetak` menutupi `cetak()` di berkas
pengimpor), dan bukan nama yang dipakai berkas templat sendiri. Nama paket
yang diawali `_` atau `uji_` juga ditolak: yang pertama berarti "internal", yang
kedua bertabrakan dengan berkas uji. Nama tidak
bisa memuat `/`, `\`, `.`, atau huruf besar, jadi path traversal tertutup
di satu tempat.

### Tidak menimpa

`buat_direktori(<di>/<nama>)` adalah satu-satunya gerbang: panggilan OS itu
gagal bila apa pun sudah ada di sana (berkas, direktori kosong sekalipun, atau
tautan simbolik), tanpa celah antara "periksa" dan "buat". Sesudahnya
direktori itu milik generator, jadi bila penulisan berkas gagal di tengah
jalan seluruhnya dihapus lagi.

### Hasil

- Berkas UTF-8 dengan akhir baris LF di semua OS.
- Milik pengguna: **tidak** memuat pemberitahuan hak cipta Indonesiaku.
  LICENSE memakai `--penulis`, atau `Kontributor <nama>` bila kosong. Nama
  penulis tidak diambil dari git config.
- `interpreter_minimum` diisi versi interpreter yang membuat proyek: hanya
  versi itulah yang terbukti menjalankan templatnya.

### Impor dari akar proyek

`findInPackages()` sudah menemukan akar proyek (direktori terdekat ke atas
yang berisi `indonesiaku.toml`). Bila modul tidak ada di `.indk_paket/`,
`<akar>/<modul>.idk` dicoba. Langkah ini **paling akhir**, jadi hanya impor
yang dulu gagal yang berubah, dan berkas proyek tidak bisa membayangi pustaka
standar maupun paket. Kode di dalam `.indk_paket/` tidak mendapat langkah ini:
paket tidak boleh bergantung pada berkas proyek yang memasangnya.

Akar dicari naik lewat teks jalur, bukan dengan menempelkan `../`: jalur hasil
resolusi adalah kunci cache modul, jadi satu berkas tetap satu modul dari
kedalaman mana pun ia diimpor.

### Perintah tidak bisa dibajak direktori kerja

`jalankanPustakaCli()` memuat skripnya lewat jalur absolut, tetapi `impor` di
dalam skrip itu masih mencari dari direktori kerja: `toml.idk` di proyek hasil
klona ikut dijalankan `indk paket`. Kini `setScriptPath()` dipasang ke skrip
perintahnya, jadi modul yang dipakai `buat`, `paket`, dan
`--periksa-pembaruan` ditemukan di sebelahnya, di pustaka standar.
`pembaruan.idk` juga berhenti memakai `impor "pustaka/x.idk"`, bentuk yang
selalu mencari di direktori kerja lebih dulu.

### Native internal `_jenis_nama(teks)`

`"kata_kunci"`, `"bawaan"`, `"pengenal"`, atau `kosong` bila bukan nama yang
sah. Memakai pemindai dan tabel builtin yang sebenarnya, jadi tidak ada
daftar kedua yang bisa tertinggal.

## 5. Struktur hasil

```text
toko/ (aplikasi)               sapa/ (pustaka)            plugin: sama, tetapi
├── indonesiaku.toml           ├── indonesiaku.toml        <nama>.idk mengekspor
├── utama.idk                  ├── sapa.idk                pasang(app, ...) dan
├── modul/                     ├── tests/                  contohnya aplikasi web
│   ├── pengaturan.idk         │   ├── uji_sapa.idk
│   ├── basis_data.idk         │   └── harapan/
│   ├── catatan.idk            ├── examples/
│   └── rute.idk               │   └── penggunaan.idk
├── tests/uji_aplikasi.idk     ├── README.md, CHANGELOG.md, CONTRIBUTING.md
├── .env.contoh                ├── LICENSE
├── README.md, LICENSE         └── .gitignore, .gitattributes,
└── .gitignore, .gitattributes,    .github/workflows/uji.yml
    .github/workflows/uji.yml
```

**Penyimpangan dari sketsa roadmap:** berkas masuk ada di akar
(`sapa.idk`), bukan `pustaka/sapa.idk`, karena itulah yang diwajibkan
`indk paket`.

**Kontrak plugin.** `pasang(app, ...)` menerima `web.Aplikasi`, memakai hanya
titik kait yang memang didukung (`app.gunakan()` dan `app.rute()`), memvalidasi
konfigurasinya saat dipasang, dan mengembalikan `app`.

## 6. Berkas yang tersentuh

| Berkas | Perubahan |
|---|---|
| `pustaka/buat.idk` (baru) | perintah, validasi, penulisan |
| `pustaka/buat_templat.idk` (baru) | isi berkas templat saja |
| `src/main.c` | `buat` diteruskan ke `pustaka/buat.idk`, pola `indk paket` |
| `src/vm.c` | langkah impor akar proyek; native `_jenis_nama` (di sini karena `scanner.h` bertabrakan dengan `windows.h` di `native.c`) |
| `pustaka/pembaruan.idk` | impor bernama |
| `tools/hak_cipta.py` | mengenal `.toml` |

## 7. Pengujian

- `tests/buat_cli.idk` lewat `tests/test_buat.{sh,ps1}`: untuk ketiga jenis,
  hasilnya **benar-benar** dijalankan (`indk <skrip>`, `indk uji`,
  `indk periksa` dan `indk rapikan --periksa` atas setiap `.idk`), dari jalur
  yang memuat spasi dan huruf non-ASCII; pustaka dan plugin dipasang ke proyek
  lain dengan `indk paket tambah --path`; server aplikasi dinyalakan dan
  dipanggil lewat HTTP.
- Negatif: kata kunci, builtin, modul standar, `../x`, `a/b`, `C:\x`, `con`,
  huruf besar, tanda hubung, kosong; berkas/direktori/tautan sudah ada;
  `--di` tidak ada; penulis berisi baris baru; lisensi tidak dikenal; proyek
  yang membawa `buat.idk` tidak bisa membajak perintah.
- Golden `impor_akar_proyek` (proyek di `examples/proyek_contoh/`) dan
  `tests/galat/impor_naik_tanpa_manifest`: tanpa manifest, `impor` tidak naik
  ke direktori induk. Bahwa paket tidak mendapat akar proyek diuji di
  `tests/buat_cli.idk`.
- Build sanitizer dengan `-DDEBUG_STRESS_GC` untuk perubahan C.

## 8. Dampak dokumentasi & tooling

- [x] `website/panduan/11_MEMBUAT_PROYEK.md`, daftar di `docs.html` dan README panduan
- [x] `website/panduan/03_PANDUAN_SINTAKS.md`, `10_MANAJER_PAKET.md`, `docs/SPESIFIKASI.md`: langkah impor akar proyek
- [x] `CHANGELOG.md`, `docs/ROADMAP.md`, `README.md`, `AGENTS.md`
- [x] `docs/TESTING/{WINDOWS,MACOS,LINUX}.md`
- [x] Ekstensi VS Code: tidak ada sintaks atau builtin publik baru

## 9. Risiko & alternatif

- **Tes di akar, tanpa mengubah `impor`:** berjalan di 1.8.0, tetapi
  mencampur tes dengan kode yang dibagikan dan menyimpang dari struktur yang
  diminta roadmap. Ditolak.
- **`sapa.idk` di akar yang meneruskan `pustaka/sapa.idk`:** setiap fungsi baru
  harus ditulis dua kali. Ditolak.
- **Templat sebagai berkas di luar `.idk`** (`pustaka/templat_proyek/...`):
  empat jalur pemasangan (installer, `.deb`, Docker, arsip) menyalin
  `pustaka/`, tetapi pencarian modul hanya mengenal `.idk` dan berkas itu akan
  terkena pemeriksa hak cipta. Teks di dalam modul lebih sederhana.
- **CI hasil generator** mengunduh rilis `v<versi>` dari GitHub, jadi baru
  hijau setelah versi interpreter pembuatnya dirilis.

Di luar cakupan: registri, publikasi, templat ekstensi native C, templat SSR.
