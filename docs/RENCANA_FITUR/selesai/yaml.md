<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: modul publik `yaml`

- **Status:** selesai (subset aman; yang ditunda di §8)
- **Target versi:** 1.9.0
- **Fase:** 24, butir 4 (separuh YAML) dan butir 5 (sumber YAML)

## 1. Masalah

Berkas konfigurasi dan pertukaran data di sekitar aplikasi web sering berupa
YAML. Hari ini program Indonesiaku tidak bisa membacanya, dan
`konfigurasi.muat(berkas = "aplikasi.yaml")` gagal:

```text
aplikasi.yaml: format .yaml belum didukung (baru .env, INI dan TOML)
```

### Alasan penundaan dan jawabannya

`toml.md` §7 dan `unicode_i18n_konfigurasi.md` §7 menunda YAML dengan alasan
berikut. Rencana ini hanya layak bila semuanya terjawab.

| Keberatan | Jawaban |
|---|---|
| Spesifikasi terlalu besar | Hanya subset tertulis (§3). Tidak ada bentuk yang "didukung sebagian": tiap bentuk di §3 diterima penuh atau ditolak. |
| Subset kecil akan membaca berkas nyata secara keliru **tanpa galat** | Aturan utama modul ini: bentuk di luar subset adalah **galat dengan baris dan kolom**, tidak pernah ditebak. Diperiksa dengan pembandingan diferensial (§6): nilai yang berbeda dari parser acuan adalah bug kecuali tercatat di §7. |
| Alias membuka serangan "billion laughs" | Anchor `&`, alias `*`, dan kunci gabung `<<` **ditolak seluruhnya**, bukan dibatasi. Tanpa alias, ukuran hasil selalu sebanding dengan ukuran masukan, jadi batas ukuran masukan sudah cukup. |
| Tag dapat membangun objek | Semua tag (`!x`, `!!str`, `!!python/...`) dan direktif `%` ditolak. Hasil hanya teks, bulat, desimal, logika, `kosong`, daftar, kamus. |
| Indentasi | Diikuti menurut spesifikasi; tab sebagai indentasi dan kolom yang tidak cocok adalah galat. Ini indentasi **data** YAML, bukan sintaks Indonesiaku. |
| Tipe implisit yang mengejutkan (`no`) | Skema inti YAML 1.2: `yes/no/on/off/y/n`, tanggal, `12:30`, dan `1_000` adalah **teks**. Dua kejutan yang tersisa ditolak: bulat berawalan nol dan kunci desimal (§3). |

Membatasi alias (mis. jumlah perluasan) dipertimbangkan dan ditolak: butuh
penghitungan ukuran hasil, membuat dua kunci berbagi satu daftar yang bisa
diubah, dan kegunaannya di berkas konfigurasi kecil.

## 2. API

```text
impor yaml
dari yaml impor GalatYAML

data = yaml.urai("db:\n  port: 5432\n")
data = yaml.baca("aplikasi.yaml")
teks = yaml.ke_yaml(data)
```

| Nama | Isi |
|---|---|
| `urai(teks, sumber="<teks>", batas_ukuran, batas_kedalaman)` | nilai apa pun; dokumen kosong → `kosong` |
| `baca(jalur, batas_ukuran, batas_kedalaman)` | sama, dari berkas; ukuran diperiksa sebelum dibaca |
| `ke_yaml(nilai)` | teks YAML yang bila diurai lagi menghasilkan data yang sama |
| `GalatYAML` | `.pesan` (`sumber:baris:kolom: alasan`), `.alasan`, `.sumber`, `.baris`, `.kolom` |

Tidak ada kata kunci, builtin, atau perubahan C.

## 3. Semantik

Acuan: YAML 1.2.2, skema inti.

**Diterima**

- Satu dokumen, dengan `---` di awal dan `...` di akhir yang opsional.
- Pemetaan dan daftar blok, termasuk bentuk ringkas (`- a: 1`) dan daftar
  sejajar dengan kuncinya.
- Pemetaan dan daftar alir `{...}` / `[...]`, boleh beberapa baris dan berkoma
  di akhir. Semua JSON yang kuncinya tidak ganda ikut diterima.
- Skalar polos, `'...'`, dan `"..."`, termasuk yang dilipat beberapa baris.
- Skalar blok `|` dan `>`, dengan `-`, `+`, dan angka indentasi 1–9.
- Komentar; akhir baris LF, CRLF, atau CR; satu BOM di awal.

**Tipe skalar polos**

| YAML | Indonesiaku |
|---|---|
| kosong, `~`, `null` `Null` `NULL` | `kosong` |
| `true` `True` `TRUE`, `false` `False` `FALSE` | logika |
| `[-+]?[0-9]+`, `0o17`, `0x1F` | bulat; di luar int64 adalah galat |
| `1.5`, `.5`, `5.`, `1e3`, `.inf`, `-.INF`, `.nan` | desimal; di luar jangkauan adalah galat |
| lainnya | teks |

**Ditolak dengan lokasi**

- Anchor, alias, `<<`, tag, direktif, lebih dari satu dokumen.
- Kunci ganda di pemetaan yang sama.
- Kunci eksplisit `? `, kunci berupa daftar/pemetaan, kunci yang membentang
  beberapa baris (konteks blok), dan kunci blok lebih dari
  1024 karakter. Kunci alir boleh lebih panjang (sesuai 1.2), tetapi
  `ke_yaml()` menolak menulisnya.
- Kunci selain teks, bulat, dan logika. `3.10: x` akan menjadi kunci `3.1`,
  jadi pengguna diminta memberi kutip.
- Bulat berawalan nol (`007`, `0812...`): YAML 1.1 membacanya oktal, 1.2
  desimal, dan nomor telepon kehilangan nolnya. Harus dikutip.
- Pasangan tanpa kurung di daftar alir (`[a: 1]`) dan kunci alir tanpa nilai
  (`{a}`, `{a:1}`).
- Indikator di awal teks polos yang dicadangkan spesifikasi (`@`, `` ` ``, `%`).
- Tab sebagai indentasi di konteks blok; karakter kendali; BOM di tengah;
  UTF-8 rusak; separuh surrogate (`\ud83d`).

**Kelonggaran yang disengaja:** baris lanjutan di dalam `[...]`/`{...}` boleh
berindentasi berapa pun. Kurung penutup di kolom kuncinya sangat umum dan
artinya tidak ambigu; PyYAML juga menerimanya.

**Keamanan.** Bawaan 1 MiB dan 100 tingkat. Pesan galat menyebut lokasi dan
nama kunci, tidak pernah mengutip nilai.

**`ke_yaml()`** menulis gaya blok dengan indentasi dua spasi. Teks ditulis
polos hanya bila jelas teks juga bagi pembaca YAML 1.1 (`no`, `1_000`, dan
tanggal dikutip); teks beberapa baris memakai `|` bila aman, selebihnya
`"..."`. Tupel menjadi daftar. Himpunan, objek, dan kunci di luar tipe yang
bisa dibaca kembali ditolak. Tanggal ditulis pengguna sebagai teks
(`w.iso()`), karena skema inti tidak punya tipe tanggal.

## 4. Konfigurasi

`konfigurasi.muat(berkas = "x.yaml")` (dan `.yml`), `urai_yaml`, `baca_yaml`.
Perataan `a.b.c`, larik sebagai satu nilai, dan penyamaran rahasia memakai
fungsi yang sama dengan TOML. Akar harus pemetaan; berkas kosong berarti tanpa
kunci. Semua kunci harus teks. `kunci:` tanpa nilai menghasilkan `kosong` dan
menimpa sumber sebelumnya.

## 5. Implementasi

| Berkas | Perubahan |
|---|---|
| `pustaka/yaml.idk` | baru |
| `pustaka/konfigurasi.idk` | sumber YAML; `_ratakan_toml` → `_ratakan_tabel` |

Pengurai turun-rekursif langsung di atas `daftar(teks)`, tanpa tahap token.
Satu lintasan awal memeriksa karakter dan mencari `---`/`...`, sehingga penanda
dokumen berlaku di semua konteks (juga di dalam kutipan, sesuai spesifikasi).
Tidak ada pencocokan ulang: tiap karakter dibaca sejumlah tetap kali.

## 6. Pengujian

- Golden: `pustaka_yaml`, `pustaka_yaml_bentuk` (bolak-balik),
  `pustaka_yaml_galat`, `pustaka_konfigurasi_yaml`.
- `tests/galat/yaml_*`.
- `tests/pustaka_performa.sh`: pertumbuhan linear.
- Diferensial terhadap PyYAML dengan resolver skema inti (hasil di §7).

## 7. Hasil pembandingan

Acuan: PyYAML 6.0.3 dengan resolver skema inti 1.2 dan pemeriksaan kunci ganda
(PyYAML sendiri memakai tipe YAML 1.1). Python bukan dependensi suite; ini
dijalankan saat pengembangan.

30.000 dokumen acak: keluaran `yaml.dump` dengan berbagai gaya, dokumen bergaya
tulisan tangan, dan mutasinya.

| Hasil | Jumlah |
|---|---|
| Diterima keduanya, nilai sama | 15.957 |
| Diterima keduanya, nilai berbeda | 13 (dua sebab di bawah) |
| Ditolak keduanya | 12.626 |
| Hanya kami yang menolak | 448: bentuk yang ditolak di §3, atau tidak sah menurut 1.2 (mis. `"x"#y`) |
| Hanya kami yang menerima | 241, ditambah 471 teks polos bertab |
| Memuat U+0085/U+2028/U+2029 atau pasangan surrogate | 244, tidak dibandingkan nilainya |

Setiap dokumen yang kami terima juga ditulis ulang dengan `ke_yaml()`. Hasilnya
dibaca kembali identik oleh `urai()`, oleh PyYAML skema inti, dan oleh
`yaml.safe_load` (YAML 1.1). Tidak ada perbedaan.

**Nilai yang berbeda**, keduanya karena PyYAML menyimpang dari 1.2:

- `[?x]`: kami membaca teks `?x`. PyYAML menganggap `?` di gaya alir selalu
  kunci eksplisit, walau tidak diikuti spasi.
- `|` atau `>` di akar dokumen yang isinya di kolom 0 dan diawali `#`: kami
  membacanya sebagai isi. PyYAML menganggapnya komentar.

**Hanya kami yang menerima**, sah menurut 1.2: tab di tengah teks polos, isi
`|` di akar pada kolom 0, `:x` di dalam `[...]`, URL ber-`?` di gaya alir,
kunci alir yang `:`-nya di baris berikutnya, dan dokumen yang hanya berisi
`...`.

**U+0085, U+2028, U+2029** adalah karakter biasa di 1.2 tetapi akhir baris di
1.1; `ke_yaml()` menulisnya sebagai escape. Pasangan surrogate `\ud83d\ude00`
(cara JSON menulis emoji) kami gabungkan, sedangkan PyYAML menghasilkan dua
separuh yang tidak sah.

Belum dijalankan: kumpulan uji resmi `yaml-test-suite`.

## 8. Ditunda

- Anchor/alias, tag, banyak dokumen, tipe tanggal.
- Penyuntingan yang mempertahankan komentar.
- Bentuk 1.2 yang sah tetapi ditolak §3: kunci eksplisit, pasangan tunggal di
  daftar alir, kunci desimal.

## 9. Alternatif

- **Mem-vendor libyaml:** YAML 1.1, menambah permukaan C, dan tetap butuh
  lapisan pembatas untuk alias dan tag.
- **YAML 1.1:** `no` menjadi `salah`; ditolak oleh lingkup tugas.
- **StrictYAML (semua nilai teks):** lebih aman, tetapi bukan YAML yang dibaca
  alat lain, dan `konfigurasi` sudah punya skema.

## 10. Dokumentasi

- [x] `website/panduan/07_PUSTAKA_STANDAR.md` §2.39 dan §2.23, `01_PERKENALAN.md`
- [x] `README.md`, `CHANGELOG.md`, `docs/ROADMAP.md`, `docs/ANALISIS/`, `AGENTS.md`
- [x] `docs/TESTING/{WINDOWS,MACOS,LINUX}.md`: `YML-01`, `YML-02`
- Editor: tidak berubah (tidak ada kata kunci atau builtin baru; nama modul
  tidak didaftar di `language-data.js`)
