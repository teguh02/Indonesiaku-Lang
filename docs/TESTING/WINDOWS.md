<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana dan Hasil Uji — Windows

Rencana uji paket rilis Indonesiaku di **Windows**, beserta hasil uji
terakhirnya. Pasangannya: [`MACOS.md`](MACOS.md) dan [`LINUX.md`](LINUX.md).
Aturan memperbarui berkas ini ada di bagian 2 dan di `AGENTS.md`.

| | |
|---|---|
| Versi terakhir diuji | `1.4.0` (tag `v1.4.0`) |
| Tanggal | 2026-11-03 |
| Paket | `Indonesiaku-Setup-1.4.0.exe` (terpasang di `C:\Program Files\Indonesiaku`) |
| SHA-256 `indk.exe` terpasang | `b6da48f2b2af3b6106fcff2b653a6bf5a15fa6f19e7e7a92755dbd50601bc72a` |
| Mesin | Windows 11 Home 10.0.26300, AMD64; Windows PowerShell 5.1; Git Bash 2.51; curl 8.15 |
| Ringkasan | ⚠️ Suite rilis, katalog, dan CLI lulus semua. Uji ekstensif multi-agen: 3584/3879 pemeriksaan lulus, **140 temuan terkonfirmasi** (7 di antaranya khas Windows, termasuk 2 temuan keamanan yang dilaporkan secara privat), lihat bagian 7 |

## 1. Persiapan

1. Unduh dari [GitHub Releases](https://github.com/teguh02/Indonesiaku-Lang/releases)
   salah satu dari:
   - `Indonesiaku-Setup-<versi>.exe` — installer (disarankan untuk pengguna);
   - `indk-windows.zip` — biner portabel.
2. Cocokkan SHA-256 berkas unduhan dengan `SHA256SUMS.txt`:
   `Get-FileHash .\Indonesiaku-Setup-<versi>.exe -Algorithm SHA256`.
3. Jalankan installer. Hasil yang diharapkan: `C:\Program Files\Indonesiaku\`
   berisi `indk.exe`, `pustaka\`, `examples\`, `README.md`, `CHANGELOG.md`,
   `LICENSE`, dan `unins000.exe`; folder itu masuk `PATH`.
4. Buka **terminal baru** (PowerShell dan `cmd.exe`) supaya `PATH` baru
   terbaca, lalu pastikan `indk -v` mencetak versi rilis.
5. Buat folder kerja kosong di luar repo (mis. `%TEMP%\uji-indk`) untuk
   kasus bagian 3 dan 4. Folder itu **tidak boleh** memuat `pustaka\`.

<!-- BERSAMA:MULAI — bagian 2–4 harus identik di WINDOWS.md, MACOS.md, LINUX.md -->

## 2. Aturan rencana uji ini

Folder `docs/TESTING/` berisi tiga berkas per sistem operasi:
`WINDOWS.md`, `MACOS.md`, dan `LINUX.md`. Ketiganya adalah **rencana
sekaligus catatan hasil** uji paket rilis di sistem operasi masing-masing:
apa yang diuji, cara mengujinya, apa hasil yang diharapkan, dan apa hasil
terakhirnya.

`SKENARIO_WEB.md` di folder yang sama berdiri sendiri: ia menguji satu
aplikasi web utuh (landing page, formulir, AJAX, admin, proteksi) dan
tidak terikat sistem operasi, sehingga aturan "bagian bersama identik" di
bawah tidak berlaku untuknya.

Berbeda dengan CI (`.github/workflows/test.yml`) yang membangun dari kode
sumber, rencana ini menguji **biner yang benar-benar diterima pengguna**:
installer, `.zip`, `.tar.gz`, atau `.deb` dari GitHub Releases, dijalankan
dari baris perintah seperti pengguna biasa.

**Wajib untuk manusia maupun AI agent** (juga dicatat di `AGENTS.md` dan
`docs/ROADMAP.md`):

1. **Setiap fase atau fitur yang selesai wajib memperbarui ketiga berkas.**
   Tambahkan kasus untuk perilaku baru yang terlihat pengguna: sintaks
   baru, builtin baru, modul pustaka baru, perintah atau opsi CLI baru.
   Butir roadmap belum boleh ditandai ✅ sebelum ini dilakukan.
2. **Bagian bersama harus identik di ketiga berkas.** Bagian 2, 3, dan 4
   (di antara penanda `BERSAMA:MULAI` dan `BERSAMA:AKHIR`) disalin persis
   sama. Periksa dengan:
   `diff <(sed -n '/BERSAMA:MULAI/,/BERSAMA:AKHIR/p' docs/TESTING/WINDOWS.md) <(sed -n '/BERSAMA:MULAI/,/BERSAMA:AKHIR/p' docs/TESTING/LINUX.md)`
   (dan pasangan dengan `MACOS.md`), yang harus kosong.
3. **Keluaran yang diharapkan harus berasal dari menjalankan kode**, bukan
   ditulis dari ingatan. Jalankan setiap kasus baru dengan biner hasil
   build, lalu salin keluarannya.
4. **Kasus diberi ID tetap** (`SIN-01`, `CLI-07`, `WIN-03`, …). ID tidak
   pernah dipakai ulang; kasus yang dihapus ditandai "dihapus" beserta
   alasannya, supaya riwayat hasil antar-rilis tetap bisa dibandingkan.
5. **Bagian hasil diisi oleh orang yang benar-benar menguji di OS itu.**
   Jangan menyalin hasil dari OS lain atau dari CI. Bila belum diuji, tulis
   `⬜ belum diuji`.
6. **Setiap rilis (`vX.Y.Z`) diuji ulang di ketiga OS sebelum atau segera
   setelah dipublikasikan.** Tambahkan satu baris di "Riwayat pengujian".
   Temuan yang gagal dilaporkan sebagai issue dan ditautkan dari tabel
   temuan.
7. **Fitur yang belum dirilis** (sudah di `main` tetapi belum ada tagnya)
   boleh ditambahkan ke katalog dengan tanda `(belum dirilis)`. Kasusnya
   baru diuji pada rilis yang memuatnya.

Status: ✅ lulus · ❌ gagal (lihat temuan) · ⚠️ lulus dengan catatan ·
⬜ belum diuji.

## 3. Uji perintah CLI

Semua perintah dijalankan dari folder kerja yang **tidak** memuat folder
`pustaka/`, supaya terbukti pustaka standar diambil dari lokasi instalasi.
Siapkan berkas pendukungnya lebih dulu (isi ada di kolom "Persiapan").

| ID | Persiapan | Perintah | Hasil yang diharapkan |
|---|---|---|---|
| CLI-01 | — | `indk -v` | Nomor versi saja, mis. `1.4.0`, kode keluar 0 |
| CLI-02 | — | `indk -h` | Baris pertama `Indonesiaku <versi>`, lalu `Penggunaan: indk [--sandbox] [path] [argumen...]`, opsi `--dis`, `--periksa-pembaruan`, perintah `periksa`, `uji`, `rapikan`; kode keluar 0 |
| CLI-03 | — | `indk tidak_ada.idk` | stderr `Tidak dapat membuka file "tidak_ada.idk".`, kode keluar 74 |
| CLI-04 | `argumen.idk`: `cetak(panjang(argumen), argumen)` | `indk argumen.idk satu "dua tiga" 3` | `3 ["satu", "dua tiga", "3"]` |
| CLI-05 | `masukan.idk`: `nama = input("Nama? ")`, `umur = ke_angka(input("Umur? "))`, `cetak(f"Halo {nama}, tahun depan {umur + 1}")` | kirim `Budi` dan `16` (dua baris) ke stdin | `Nama? Umur? Halo Budi, tahun depan 17` |
| CLI-06 | — | kirim `x = 6` lalu `cetak(x * 7)` ke stdin `indk` tanpa argumen (REPL) | Prompt `>` lalu `42`; kode keluar 0 saat stdin habis |
| CLI-07 | `sb.idk`: `cetak(lingkungan())` | `indk --sandbox sb.idk` | stderr diawali `lingkungan() tidak diizinkan dalam mode --sandbox`, kode keluar 70 |
| CLI-08 | `k.idk`: `keluar(3)` | `indk k.idk` | Tanpa keluaran, kode keluar 3 |
| CLI-09 | berkas apa saja, mis. SIN-01 | `indk --dis SIN-01.idk` lalu `indk --dis` | Pertama: `== <skrip utama> ==` dan baris `OP_...`, kode 0. Kedua: `Penggunaan: indk --dis <skrip.idk>`, kode 64 |
| CLI-10 | `lint.idk`: fungsi dengan `variabel sementara = a * b` yang tak dipakai | `indk periksa lint.idk` | `lint.idk:3  variabel lokal 'sementara' tidak pernah dipakai`, `1 temuan`, kode keluar 1 |
| LNT-01 | `harga.idk`: `fungsi total(n) { kembalikan n * 1000 }` / `fungsi diskon(n) { kembalikan n * 900 }`; `toko.idk`: `impor json` / `impor harga` / baris kosong / `fungsi lama(n) { kembalikan harga.diskon(n) }` / baris kosong / `cetak(harga.total(3))` | `indk periksa --produksi toko.idk`, lalu `indk periksa toko.idk` | Pertama, stderr: `harga.idk:2  peringatan: fungsi 'diskon' hanya dipakai kode yang juga tidak terpakai; hapus, atau tandai '# periksa: abai'`, `toko.idk:1  peringatan: impor 'json' tidak pernah dipakai; hapus, atau beri alias berawalan '_'`, `toko.idk:4  peringatan: fungsi 'lama' tidak pernah dipakai; hapus, atau tandai '# periksa: abai'`, `3 temuan`, kode keluar 1. Kedua: `0 temuan`, kode keluar 0 |
| CLI-11 | berkas berisi `uji_tambah` (lulus) dan `uji_gagal` (`pastikan tambah(2, 2) == 5, "2 + 2 bukan 5"`) | `indk uji berkas.idk` | `GAGAL  uji_gagal: 2 + 2 bukan 5`, `LULUS  uji_tambah`, `1/2 uji lulus`, kode keluar 1 |
| CLI-12 | `rp.idk`: `fungsi  f( a,b ){` / `kembalikan a+b` / `}` | `indk rapikan --periksa rp.idk`, `indk rapikan --tulis rp.idk`, lalu `--periksa` lagi | `rp.idk belum rapi` (kode 1); berkas menjadi `fungsi f(a, b) {` + `    kembalikan a + b` + `}`; pemeriksaan kedua kode 0 |
| CLI-13 | butuh internet | `indk --periksa-pembaruan` | `Versi terpasang : <versi>`, `Versi terbaru   : v<versi>`; pada rilis terbaru: `Versi Anda sudah yang terbaru.` |
| CLI-14 | `impor_lokasi.idk`: `impor pola`, `impor "pustaka/json.idk"`, `cetak(pola.cocok("a+", "aaa").grup(), json_teks([1]))` | `indk impor_lokasi.idk` dari folder tanpa `pustaka/` | `aaa [1]` |
| CLI-15 | folder `kalkulator/` berisi `kalkulator.idk`: `fungsi tambah(a, b) {` / `    kembalikan a + b` / `}`; folder kosong `toko/` di sebelahnya | di `toko/`: `indk paket mulai`, `indk paket tambah kalkulator --path ../kalkulator`, lalu `main.idk` berisi `impor kalkulator` / `cetak(kalkulator.tambah(2, 3))` dijalankan dengan `indk main.idk` | `dibuat indonesiaku.toml untuk proyek 'toko'`; `  kalkulator  path ../kalkulator` + `1 paket terpasang di .indk_paket/`; lalu `5`; ketiganya kode keluar 0, dan `indonesiaku.lock` berisi `checksum = "sha256:..."` |
| CLI-16 | proyek CLI-15 | `indk paket tambah json --path ../kalkulator` | stderr `galat: nama paket 'json' sudah dipakai modul pustaka standar`, kode keluar 1; `indonesiaku.toml` tidak berubah |
| CLI-17 | folder kosong | `indk buat pustaka sapa`, lalu di `sapa/`: `indk examples/penggunaan.idk`, `indk uji tests/uji_sapa.idk`, `indk periksa sapa.idk` | `dibuat pustaka 'sapa' di ./sapa` dan tiga perintah lanjutan; `Halo, Budi!`; `3/3 uji lulus`; `0 temuan`; semuanya kode keluar 0 |
| CLI-18 | folder CLI-17 | `indk buat pustaka sapa`, `indk buat pustaka jika`, `indk buat pustaka ../luar`, `indk buat` | stderr `galat: './sapa' sudah ada; tidak ada yang diubah`; `galat: nama 'jika' adalah kata kunci bahasa, jadi tidak bisa diimpor`; `galat: nama paket '../luar' harus diawali huruf kecil atau '_'`; `galat: sub-perintah wajib diberikan (pilih dari aplikasi, pustaka, plugin)`. Kode keluar 1, 1, 1, 2; tidak ada berkas baru |
| CLI-19 | folder CLI-17 | `indk buat aplikasi toko`, lalu di `toko/`: `indk uji tests/uji_aplikasi.idk`; `indk utama.idk` dan dari terminal lain buka `http://127.0.0.1:8080/health` | `6/6 uji lulus`, kode keluar 0; server menjawab 200 |
| CLI-20 | — | kirim ke stdin `indk` (REPL), satu perintah per baris: `fungsi buat() {`, `variabel r = 42`, `global baca`, `baca = fungsi() { kembalikan r }`, `naikkan GalatNilai`, `}`, `buat()`, `sampah = [1, 2, 3]`, `cetak(baca())` | stderr diawali `Kesalahan tak tertangani.` dan `[baris 5, kolom 9] dalam buat()`; stdout memuat `42`; kode keluar 0 |

## 4. Katalog kasus bahasa

Setiap kasus adalah satu berkas `.idk` lengkap. Simpan isinya **apa adanya**
(UTF-8 tanpa BOM, lihat temuan Windows), jalankan `indk <ID>.idk`, lalu
bandingkan stdout, stderr, dan kode keluar dengan yang tertulis. Keluaran di
bawah dihasilkan oleh biner rilis sungguhan, bukan diketik dari ingatan.
Urutan stdout dan stderr di terminal bisa bercampur; bandingkan keduanya
secara terpisah.

### SIN — Sintaks dasar dan operator

#### SIN-01 — Cetak, komentar, variabel, tipe dasar

Berkas `SIN-01.idk`:

```indonesiaku
# Cetak, komentar, variabel, tipe dasar
nama = "Budi"
umur = 17
tinggi = 165.5
cetak("Halo,", nama)
cetak(umur, tinggi, benar, kosong)
cetak(jenis(umur), jenis(nama), jenis(benar), jenis(kosong))
```

Jalankan `indk SIN-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
Halo, Budi
17 165.5 benar kosong
angka teks logika kosong
```


#### SIN-02 — Aritmetika gaya Python: bulat vs desimal

Berkas `SIN-02.idk`:

```indonesiaku
# Aritmetika gaya Python: bulat vs desimal
cetak(7 + 2, 7 - 2, 7 * 2, 7 / 2)
cetak(7 // 2, -7 // 2, 7 % 3, -7 % 3, 2 ** 10)
cetak(1 == 1.0, 1 adalah 1.0, 0.1 + 0.2)
x = 10
x += 5
x *= 2
cetak(x)
```

Jalankan `indk SIN-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
9 5 14 3.5
3 -4 1 2 1024
benar salah 0.30000000000000004
30
```


#### SIN-03 — Teks: gabung, indeks, irisan, f-string, escape, Unicode

Berkas `SIN-03.idk`:

```indonesiaku
# Teks: gabung, indeks, irisan, f-string, escape, Unicode
s = "Indonesiaku"
cetak(s + "!", panjang(s), s[0], s[-1], s[0:4], s[::-1])
nama = "Ani"
cetak(f"Halo {nama}, 2 + 3 = {2 + 3}")
cetak("baris1\nbaris2\ttab \"kutip\"")
cetak(panjang("é☕"), "é☕"[1], huruf_besar("garuda"))
```

Jalankan `indk SIN-03.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
Indonesiaku! 11 I u Indo ukaisenodnI
Halo Ani, 2 + 3 = 5
baris1
baris2	tab "kutip"
2 ☕ GARUDA
```


#### SIN-04 — Logika, perbandingan berantai, dalam, bitwise

Berkas `SIN-04.idk`:

```indonesiaku
# Logika, perbandingan berantai, dalam, bitwise
cetak(benar dan salah, benar atau salah, tidak benar)
cetak(1 < 2 < 3, 3 > 2 > 5)
cetak(2 dalam [1, 2, 3], "x" tidak dalam "abc")
cetak(6 & 3, 6 | 3, 6 ^ 3, 1 << 4, ~5)
```

Jalankan `indk SIN-04.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
salah benar salah
benar salah
benar benar
2 7 5 16 -6
```


### CAB — Percabangan

#### CAB-01 — jika / jika_lain / selain

Berkas `CAB-01.idk`:

```indonesiaku
# jika / jika_lain / selain
fungsi nilai_huruf(n) {
    jika n >= 85 {
        kembalikan "A"
    } jika_lain n >= 70 {
        kembalikan "B"
    } jika_lain n >= 55 {
        kembalikan "C"
    } selain {
        kembalikan "D"
    }
}
untuk n dalam [90, 75, 60, 10] {
    cetak(n, nilai_huruf(n))
}
cetak("genap" jika 4 % 2 == 0 selain "ganjil")
```

Jalankan `indk CAB-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
90 A
75 B
60 C
10 D
genap
```


#### CAB-02 — Kebenaran gaya Python

Berkas `CAB-02.idk`:

```indonesiaku
# Kebenaran gaya Python
untuk v dalam [0, 1, "", "a", [], [0], kamus(), kosong, 0.0] {
    jika v {
        cetak(repr(v), "-> benar")
    } selain {
        cetak(repr(v), "-> salah")
    }
}
```

Jalankan `indk CAB-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
0 -> salah
1 -> benar
"" -> salah
"a" -> benar
[] -> salah
[0] -> benar
{} -> salah
kosong -> salah
0.0 -> salah
```


#### CAB-03 — cocokkan / kasus (pattern matching)

Berkas `CAB-03.idk`:

```indonesiaku
# cocokkan / kasus (pattern matching)
fungsi jelaskan(x) {
    cocokkan x {
        kasus 0 {
            kembalikan "nol"
        }
        kasus 1 atau 2 {
            kembalikan "satu atau dua"
        }
        kasus n jika n < 0 {
            kembalikan "negatif"
        }
        kasus _ {
            kembalikan "lainnya"
        }
    }
}
untuk x dalam [0, 2, -5, 99] {
    cetak(x, jelaskan(x))
}
```

Jalankan `indk CAB-03.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
0 nol
2 satu atau dua
-5 negatif
99 lainnya
```


### ULG — Perulangan

#### ULG-01 — selagi, hentikan, lanjut

Berkas `ULG-01.idk`:

```indonesiaku
# selagi, hentikan, lanjut
i = 0
selagi benar {
    i += 1
    jika i == 2 {
        lanjut
    }
    jika i > 5 {
        hentikan
    }
    cetak("i =", i)
}
```

Jalankan `indk ULG-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
i = 1
i = 3
i = 4
i = 5
```


#### ULG-02 — untuk ... dalam: rentang, daftar, teks, kamus, bersarang

Berkas `ULG-02.idk`:

```indonesiaku
# untuk ... dalam: rentang, daftar, teks, kamus, bersarang
untuk i dalam rentang(1, 10, 3) {
    cetak(i)
}
untuk huruf dalam "abc" {
    cetak(huruf)
}
nilai = {"budi": 80, "ani": 95}
untuk k dalam nilai {
    cetak(k, nilai[k])
}
untuk a dalam rentang(1, 3) {
    untuk b dalam rentang(1, 3) {
        cetak(a, "x", b, "=", a * b)
    }
}
```

Jalankan `indk ULG-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
1
4
7
a
b
c
budi 80
ani 95
1 x 1 = 1
1 x 2 = 2
2 x 1 = 2
2 x 2 = 4
```


#### ULG-03 — Komprehensi dan generator

Berkas `ULG-03.idk`:

```indonesiaku
# Komprehensi dan generator
kuadrat = [x * x untuk x dalam rentang(6) jika x % 2 == 0]
cetak(kuadrat)
cetak({k: panjang(k) untuk k dalam ["a", "bb"]})
cetak(jumlah(x untuk x dalam rentang(101)))
fungsi hitung_mundur(n) {
    selagi n > 0 {
        hasilkan n
        n -= 1
    }
}
cetak(daftar(hitung_mundur(3)))
```

Jalankan `indk ULG-03.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
[0, 4, 16]
{"a": 1, "bb": 2}
5050
[3, 2, 1]
```


#### ULG-04 — Komprehensi dengan elemen berakhiran `}` tidak membocorkan variabelnya

Berkas `ULG-04.idk`:

```indonesiaku
# Elemen komprehensi yang diakhiri '}': variabelnya tidak bocor
e = "global"
fungsi f(x) {
    hasil = [{"a": e} untuk e dalam x jika e > 1]
    kembalikan [hasil, e]
}
fungsi g(x) {
    hasil = {e: {"kuadrat": e * e} untuk e dalam x}
    kembalikan [hasil, e]
}
cetak(f([1, 2]))
cetak(g([1, 2]))
```

Jalankan `indk ULG-04.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
[[{"a": 2}], "global"]
[{1: {"kuadrat": 1}, 2: {"kuadrat": 4}}, "global"]
```

Di versi lama kedua baris berakhir dengan `kosong`. (sejak 1.9.0)

### FNG — Fungsi

#### FNG-01 — Fungsi: parameter bawaan, argumen bernama, rekursi, nilai kembali ganda

Berkas `FNG-01.idk`:

```indonesiaku
# Fungsi: parameter bawaan, argumen bernama, rekursi, nilai kembali ganda
fungsi sapa(nama, salam = "Halo") {
    kembalikan salam + ", " + nama
}
cetak(sapa("Budi"))
cetak(sapa(salam = "Selamat pagi", nama = "Ani"))
fungsi faktorial(n) {
    jika n <= 1 {
        kembalikan 1
    }
    kembalikan n * faktorial(n - 1)
}
cetak(faktorial(20))
fungsi bagi(a, b) {
    kembalikan a // b, a % b
}
h, s = bagi(17, 5)
cetak(h, s)
```

Jalankan `indk FNG-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
Halo, Budi
Selamat pagi, Ani
2432902008176640000
3 2
```


#### FNG-02 — Closure, nonlokal, global, fungsi sebagai nilai, dekorator

Berkas `FNG-02.idk`:

```indonesiaku
# Closure, nonlokal, global, fungsi sebagai nilai, dekorator
fungsi pembuat_penghitung() {
    n = 0
    fungsi tambah_satu() {
        nonlokal n
        n += 1
        kembalikan n
    }
    kembalikan tambah_satu
}
c = pembuat_penghitung()
c()
cetak(c())
total = 0
fungsi setor(x) {
    global total
    total += x
}
setor(5)
setor(7)
cetak(total)
cetak(daftar(peta(fungsi(x) { kembalikan x * 10 }, [1, 2, 3])))
fungsi catat(f) {
    fungsi bungkus(x) {
        cetak("sebelum")
        kembalikan f(x)
    }
    kembalikan bungkus
}
@catat
fungsi ganda(x) {
    kembalikan x * 2
}
cetak(ganda(21))
```

Jalankan `indk FNG-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
2
12
[10, 20, 30]
sebelum
42
```


### KOL — Koleksi

#### KOL-01 — daftar, tupel, kamus, himpunan

Berkas `KOL-01.idk`:

```indonesiaku
# daftar, tupel, kamus, himpunan
d = [3, 1, 2]
d.tambah(5)
cetak(d, panjang(d), terurut(d), d[1:3], d[-1])
t = (1, "dua", 3.0)
cetak(t, t[1])
k = {"nama": "Budi", "kelas": 10}
k["umur"] = 16
cetak(k, k["nama"], "umur" dalam k, kunci(k))
h = himpunan([1, 2, 2, 3])
cetak(terurut(h), terurut(h | himpunan([4])), terurut(h & himpunan([2, 9])))
a, b = (1, 2)
cetak(a, b)
```

Jalankan `indk KOL-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
[3, 1, 2, 5] 4 [1, 2, 3, 5] [1, 2] 5
(1, "dua", 3.0) dua
{"nama": "Budi", "kelas": 10, "umur": 16} Budi benar ["nama", "kelas", "umur"]
[1, 2, 3] [1, 2, 3, 4] [2]
1 2
```


#### KOL-02 — `buang` pada sasaran bertingkat hanya menghapus bagian terakhir

Berkas `KOL-02.idk`:

```indonesiaku
# buang pada sasaran bertingkat: hanya bagian terakhir yang dihapus
kelas K {
    init() {
        diri.k = {"a": 1, "b": 2}
        diri.d = [10, 20, 30]
    }
    buang_kunci(n) { buang diri.k[n] }
    daftarnya() { kembalikan diri.d }
}
o = K()
o.buang_kunci("b")
buang o.d[0]
buang o.daftarnya()[-1]
cetak(o.k, o.d)
d = {"x": {"y": 1, "z": 2}, "o": o}
buang d["x"]["y"]
buang d["o"].k
cetak(d["x"], punya_atribut(o, "k"), punya_atribut(o, "d"))
```

Jalankan `indk KOL-02.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
{"a": 1} [20]
{"z": 2} salah benar
```

Di v1.8.0 program ini ditolak dengan galat sintaks, dan `buang diri.k[n]`
saja menghapus atribut `k` itu sendiri. (sejak 1.9.0)


### KLS — Kelas dan OOP

#### KLS-01 — Kelas, init, diri, warisan, super, metode ajaib

Berkas `KLS-01.idk`:

```indonesiaku
# Kelas, init, diri, warisan, super, metode ajaib
kelas Hewan {
    init(nama) {
        diri.nama = nama
    }
    suara() {
        kembalikan "..."
    }
    _teks_() {
        kembalikan f"{diri.nama} berkata {diri.suara()}"
    }
}
kelas Kucing < Hewan {
    init(nama, warna) {
        super.init(nama)
        diri.warna = warna
    }
    suara() {
        kembalikan "meong"
    }
}
k = Kucing("Tom", "abu")
cetak(k)
cetak(k.warna, adalah_instansi(k, Hewan))
```

Jalankan `indk KLS-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
Tom berkata meong
abu benar
```


#### KLS-02 — Operator lewat metode ajaib, properti, kelas abstrak, dengan

Berkas `KLS-02.idk`:

```indonesiaku
# Operator lewat metode ajaib, properti, kelas abstrak, dengan
kelas Vektor {
    init(x, y) {
        diri.x = x
        diri.y = y
    }
    _tambah_(lain) {
        kembalikan Vektor(diri.x + lain.x, diri.y + lain.y)
    }
    _sama_(lain) {
        kembalikan diri.x == lain.x dan diri.y == lain.y
    }
    _teks_() {
        kembalikan f"Vektor({diri.x}, {diri.y})"
    }
    @properti
    panjang_kuadrat() {
        kembalikan diri.x ** 2 + diri.y ** 2
    }
}
v = Vektor(1, 2) + Vektor(3, 4)
cetak(v, v == Vektor(4, 6), v.panjang_kuadrat)
kelas Sumber {
    _masuk_() {
        cetak("buka")
        kembalikan diri
    }
    _keluar_() {
        cetak("tutup")
    }
}
dengan Sumber() sebagai s {
    cetak("pakai")
}
```

Jalankan `indk KLS-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
Vektor(4, 6) benar 52
buka
pakai
tutup
```


### GAL — Penanganan galat

#### GAL-01 — coba / kecuali / akhirnya, galat bertipe, galat buatan sendiri

Berkas `GAL-01.idk`:

```indonesiaku
# coba / kecuali / akhirnya, galat bertipe, galat buatan sendiri
coba {
    cetak(10 / 0)
} kecuali GalatBagiNol sebagai e {
    cetak("tertangkap:", e.pesan)
} akhirnya {
    cetak("akhirnya jalan")
}
kelas GalatSaldo < Galat {
    init(pesan) {
        diri.pesan = pesan
    }
}
coba {
    naikkan GalatSaldo("saldo kurang")
} kecuali (GalatNilai, GalatSaldo) sebagai e {
    cetak(adalah_instansi(e, GalatSaldo), e.pesan)
}
coba {
    [1, 2][5]
} kecuali GalatIndeks sebagai e {
    cetak("indeks:", e.pesan)
}
```

Jalankan `indk GAL-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
tertangkap: Pembagian dengan nol.
akhirnya jalan
benar saldo kurang
indeks: Indeks list di luar jangkauan (indeks 5, panjang 2).
```


#### GAL-02 — Galat tak tertangkap: pesan + kolom + jejak, kode keluar 70

Berkas `GAL-02.idk`:

```indonesiaku
# Galat tak tertangkap: pesan + kolom + jejak, kode keluar 70
fungsi bagi(a, b) {
    kembalikan a / b
}
cetak("sebelum")
bagi(1, 0)
cetak("tidak tercetak")
```

Jalankan `indk GAL-02.idk`. **Kode keluar: `70`.**

stdout yang diharapkan:

```text
sebelum
```

stderr yang diharapkan:

```text
Pembagian dengan nol.
[baris 3, kolom 20] dalam bagi()
        kembalikan a / b
                       ^
[baris 6, kolom 10] dalam skrip
```


#### GAL-03 — Galat kompilasi: blok tidak ditutup, kode keluar 65, tidak ada yang dijalankan

Berkas `GAL-03.idk`:

```indonesiaku
# Galat kompilasi: blok tidak ditutup, kode keluar 65, tidak ada yang dijalankan
cetak("tidak jalan")
jika benar {
    cetak(1)
```

Jalankan `indk GAL-03.idk`. **Kode keluar: `65`.**

stderr yang diharapkan:

```text
[baris 5, kolom 1] Kesalahan di akhir: Harapkan '}' setelah blok.
    
    ^
```


### MOD — Modul dan impor

#### MOD-01 — Modul bernamespace dari pustaka standar (dicari dari lokasi interpreter)

Berkas `MOD-01.idk`:

```indonesiaku
# Modul bernamespace dari pustaka standar (dicari dari lokasi interpreter)
impor statistik
dari koleksi impor Penghitung
impor jalur sebagai j
cetak(statistik.rata_rata([2, 4, 9]), statistik.median([5, 1, 3]))
cetak(Penghitung("mississippi").paling_umum(2))
cetak(j.gabung("a", "b.txt"), j.ekstensi("data.tar.gz"))
```

Jalankan `indk MOD-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
5.0 3
[["i", 4], ["s", 4]]
a/b.txt .gz
```


#### MOD-02 — Modul buatan sendiri di folder yang sama, dan __nama__

Berkas pendukung `paket_saya/hitung.idk`:

```indonesiaku
fungsi kali_dua(x) {
    kembalikan x * 2
}
```

Berkas `MOD-02.idk` (di folder yang sama dengan `paket_saya/`):

```indonesiaku
# Modul buatan sendiri di folder yang sama, dan __nama__
impor paket_saya.hitung sebagai h
cetak(h.kali_dua(21), __nama__)
```

Jalankan `indk MOD-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
42 __utama__
```


### PUS — Pustaka standar

#### PUS-01 — Fungsi bawaan: matematika, konversi, teks

Berkas `PUS-01.idk`:

```indonesiaku
# Fungsi bawaan: matematika, konversi, teks
cetak(abs(-3), min(4, 2, 8), max([4, 2, 8]), akar(16), pangkat(2, 8))
cetak(bulatkan(2.5), bulat(2.5), lantai(-2.5), atap(2.1), bulatkan(3.14159, 2))
cetak(ke_angka("42") + 1, ke_teks(3.0), ke_bulat(9.99), heksa(255), biner(5))
cetak(ganti("a-b-c", "-", "+"), potong("Indonesia", 0, 4), huruf_kecil("ABC"))
cetak(sin(0), bulatkan(cos(radian(60)), 6), derajat(atan2(1, 1)))
```

Jalankan `indk PUS-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
3 2 8 4.0 256
2 3 -3 3 3.14
43 3.0 9 0xff 0b101
a+b+c Indo abc
0.0 0.5 45.0
```


#### PUS-02 — Berkas: tulis, baca, ada, hapus (folder kerja harus bisa ditulisi)

Berkas `PUS-02.idk`:

```indonesiaku
# Berkas: tulis, baca, ada, hapus (folder kerja harus bisa ditulisi)
impor "pustaka/teks.idk"
nama = "uji_berkas_sementara.txt"
tulis_semua(nama, "baris satu\nbaris dua ☕\n")
cetak(ada_berkas(nama))
isi = baca_semua(nama)
cetak(panjang(isi), teks_pisah(isi, "\n")[1])
hapus_berkas(nama)
cetak(ada_berkas(nama))
```

Jalankan `indk PUS-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
benar
23 baris dua ☕
salah
```


#### PUS-03 — JSON, hash, base64, csv, pola (regex)

Berkas `PUS-03.idk`:

```indonesiaku
# JSON, hash, base64, csv, pola (regex)
impor "pustaka/json.idk"
impor base64
impor csv
impor pola
data = json_urai("{\"nama\": \"Ani\", \"nilai\": [90, 85]}")
cetak(data["nama"], data["nilai"][1])
cetak(json_teks({"a": [1, 2]}))
cetak(sha256("abc"))
cetak(md5(""))
cetak(base64.enkode("Halo"), base64.dekode_teks("SGFsbw=="))
cetak(csv.urai("a,b\n1,\"x,y\"\n"))
cetak(pola.cari_semua("[0-9]+", "a1 b22 c333"))
```

Jalankan `indk PUS-03.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
Ani 85
{"a":[1,2]}
ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
d41d8cd98f00b204e9800998ecf8427e
SGFsbw== Halo
[["a", "b"], ["1", "x,y"]]
["1", "22", "333"]
```


#### PUS-04 — Waktu, acak, koleksi, iterasi, fungsional, salin

Berkas `PUS-04.idk`:

```indonesiaku
# Waktu, acak, koleksi, iterasi, fungsional, salin
cetak(jenis(waktu()), waktu() > 1700000000)
acak_bulat_ok = acak_bulat(1, 6)
cetak(acak_bulat_ok >= 1 dan acak_bulat_ok <= 6)
impor iterasi
impor fungsional
impor salin
cetak(iterasi.kombinasi([1, 2, 3], 2))
cetak(fungsional.lipat(fungsi(a, b) { kembalikan a + b }, [1, 2, 3, 4]))
asli = [[1], [2]]
tiruan = salin.salin_dalam(asli)
tiruan[0].tambah(9)
cetak(asli, tiruan)
```

Jalankan `indk PUS-04.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
angka benar
benar
[[1, 2], [1, 3], [2, 3]]
10
[[1], [2]] [[1, 9], [2]]
```


#### PUS-05 — kura (SVG), proses anak, opsi (argparse)

Berkas `PUS-05.idk`:

```indonesiaku
# kura (SVG), proses anak, opsi (argparse)
impor kura
impor proses
impor opsi
untuk i dalam rentang(4) {
    kura.maju(50)
    kura.kiri(90)
}
cetak(kura.posisi(), kura.svg()[0:4])
hasil = proses.jalankan([jalur_indk(), "-v"])
cetak(hasil.kode_keluar, panjang(hasil.keluaran) > 0)
p = opsi.PenguraiArgumen("salam")
p.tambah_argumen("nama")
p.tambah_argumen("--ulang", jenis_nilai = ke_bulat, bawaan = 1)
a = p.urai(["Budi", "--ulang", "2"])
cetak(a.nama, a.ulang)
```

Jalankan `indk PUS-05.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
(0.0, 0.0) <svg
0 benar
Budi 2
```


#### PUS-06 — ada_berkas: berkas vs direktori (folder kerja harus bisa ditulisi)

Berkas `PUS-06.idk`:

```indonesiaku
# ada_berkas: berkas vs direktori (folder kerja harus bisa ditulisi)
impor jalur
tulis_semua("uji_ada.txt", "x")
buat_direktori("uji_ada_dir")
cetak(ada_berkas("uji_ada.txt"), ada_berkas("uji_ada_dir"), jalur.ada("uji_ada_dir"))
cetak(ada_berkas("uji_tidak_ada.txt"), ada_berkas(""))
hapus_berkas("uji_ada.txt")
hapus_direktori("uji_ada_dir")
cetak(ada_berkas("uji_ada.txt"))
```

Jalankan `indk PUS-06.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
benar salah benar
salah salah
salah
```


### DB — Basis data SQLite

#### DB-01 — SQLite tertanam (di memori), parameter ? wajib untuk nilai

Berkas `DB-01.idk`:

```indonesiaku
# SQLite tertanam (di memori), parameter ? wajib untuk nilai
db = db_buka(":memory:")
db_eksekusi(db, "CREATE TABLE siswa (id INTEGER PRIMARY KEY, nama TEXT, nilai INTEGER)", [])
db_eksekusi(db, "INSERT INTO siswa (nama, nilai) VALUES (?, ?)", ["Budi", 80])
db_eksekusi(db, "INSERT INTO siswa (nama, nilai) VALUES (?, ?)", ["Ani", 95])
cetak(db_id_terakhir(db))
cetak(db_ambil_semua(db, "SELECT nama, nilai FROM siswa WHERE nilai > ? ORDER BY nilai DESC", [70]))
db_tutup(db)
```

Jalankan `indk DB-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
2
[{"nama": "Ani", "nilai": 95}, {"nama": "Budi", "nilai": 80}]
```

### GALAT — Penanganan galat

#### GALAT-04 — Blok `coba` di dalam fungsi rekursif

Berkas `GALAT-04.idk`:

```indonesiaku
# Blok `coba` di dalam fungsi rekursif tidak boleh menjadi batas sendiri.
fungsi turun(n) {
    jika n <= 0 {
        kembalikan 0
    }
    coba {
        kembalikan turun(n - 1) + 1
    } kecuali Galat {
        kembalikan -1
    }
}

cetak(turun(63))
cetak(turun(65))
cetak(turun(500))

# Rekursi tak terbatas tetap berhenti sebagai GalatRekursi, bukan galat
# "terlalu banyak blok coba".
fungsi s(n) { coba { kembalikan s(n + 1) } kecuali GalatTipe sebagai e { kembalikan 0 } }
coba { s(0) } kecuali GalatRekursi sebagai e { cetak("rekursi") } kecuali e { cetak("lain:", e.pesan) }
```

Jalankan `indk GALAT-04.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
63
65
500
rekursi
```

Sebelum perbaikan, `turun(65)` mencetak `62` — bukan galat, melainkan jawaban
salah diam-diam, karena galat batas `coba` ditangkap oleh `kecuali` di level
luar.

#### DB-MIG-01 — Migrasi skema tercatat dan bisa dibatalkan

```indonesiaku
impor db
impor migrasi

variabel k = db.sambung({"jenis": "sqlite", "berkas": ":memory:"})

variabel m = daftar()

# Sengaja didaftarkan tidak urut: 002 lebih dulu.
m.tambah(migrasi.langkah("002", "tambah kolom nilai",
    fungsi(k) { k.eksekusi("ALTER TABLE siswa ADD COLUMN nilai REAL") },
    fungsi(k) { k.eksekusi("ALTER TABLE siswa DROP COLUMN nilai") }))

m.tambah(migrasi.langkah("001", "buat tabel siswa",
    fungsi(k) { k.eksekusi("CREATE TABLE siswa (id INTEGER PRIMARY KEY, nama TEXT)") },
    fungsi(k) { k.eksekusi("DROP TABLE siswa") }))

cetak("dijalankan:", migrasi.naikkan_semua(k, m))
cetak("dijalankan lagi:", migrasi.naikkan_semua(k, m))
cetak("dibatalkan:", migrasi.turunkan_satu(k, m))

untuk s dalam migrasi.status(k, m) {
    cetak("  " + s["versi"], s["nama"], s["terpasang"])
}

k.tutup()
```

Jalankan `indk DB-MIG-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
dijalankan: 2
dijalankan lagi: 0
dibatalkan: 002
  001 buat tabel siswa benar
  002 tambah kolom nilai salah
```

Yang diperiksa: migrasi berjalan urut menaik menurut versi meski didaftarkan
terbalik (kalau tidak, `ALTER` jalan sebelum tabelnya ada), rerun tidak
mengulang DDL, dan rollback mengambil versi TERBARU.

#### SSR-TPL-01 — Templat HTML: interpolasi, escaping, dan batas `{{ }}`

```indonesiaku
impor templat

variabel data = {"judul": "Daftar Siswa",
                 "siswa": ["Budi", "<script>alert(1)</script>"],
                 "catatan": templat.aman("<b>resmi</b>")}

cetak(templat.render_teks("<h1>{{ judul }}</h1>", data))

untuk s dalam data["siswa"] {
    cetak(templat.render_teks("<li>{{ x }}</li>", {"x": s}))
}

cetak(templat.render_teks("{{ catatan }}", data))
cetak(templat.render_teks("{% jika siswa %}ada{% selain %}kosong{% akhirjika %}", data))

# {{ }} bukan kode: pemanggilan fungsi harus ditolak, bukan dijalankan.
coba {
    templat.render_teks("{{ keluar() }}", data)
    cetak("GAGAL: seharusnya ditolak")
} kecuali Galat sebagai e {
    cetak("ditolak: " + e.pesan)
}
```

Jalankan `indk SSR-TPL-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
<h1>Daftar Siswa</h1>
<li>Budi</li>
<li>&lt;script&gt;alert(1)&lt;/script&gt;</li>
<b>resmi</b>
ada
ditolak: baris 1: '(' tidak diizinkan di dalam templat (hanya nama, .kunci dan [indeks]): 'keluar()'
```

Yang diperiksa: data pengguna selalu di-escape (baris kedua dan ketiga berasal
dari daftar yang sama, hanya isinya berbeda), `templat.aman()` adalah
satu-satunya jalan agar HTML lolos utuh, dan `{{ }}` menolak pemanggilan
fungsi alih-alih mengeksekusinya — kalau penolakan ini hilang, setiap berkas
`.html` menjadi titik eksekusi kode.

#### SSR-TPL-02 — Templat: pewarisan, blok bawaan, dan siklus sertakan

Buat direktori `tampilan/` berisi empat berkas:

`tampilan/dasar.html`:

```html
<!doctype html>
<title>{{ judul }}</title>
<body>{% blok isi %}isi bawaan{% akhirblok %}</body>
```

`tampilan/anak.html`:

```html
{% perluas "dasar.html" %}
{% blok isi %}<p>Halo {{ nama }}</p>{% akhirblok %}
```

`tampilan/anak_bawaan.html`:

```html
{% perluas "dasar.html" %}
```

`tampilan/siklus_a.html` dan `tampilan/siklus_b.html` yang saling menyertakan:

```html
{% sertakan "siklus_b.html" %}
```

```html
{% sertakan "siklus_a.html" %}
```

Lalu `SSR-TPL-02.idk`:

```indonesiaku
impor templat
variabel m = templat.mesin("tampilan")
cetak(m.render("anak.html", {"judul": "Daftar Siswa", "nama": "<b>Budi</b>"}))
cetak(m.render("anak_bawaan.html", {"judul": "Tanpa Timpa"}))
coba {
    m.render("siklus_a.html", kamus())
} kecuali Galat sebagai e { cetak("siklus -> " + e.pesan) }
```

Jalankan `indk SSR-TPL-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
<!doctype html>
<title>Daftar Siswa</title>
<body><p>Halo &lt;b&gt;Budi&lt;/b&gt;</p></body>

<!doctype html>
<title>Tanpa Timpa</title>
<body>isi bawaan</body>

siklus -> siklus templat: siklus_a.html -> siklus_b.html -> siklus_a.html
```

Yang diperiksa: anak mengisi lubang `{% blok %}` milik induk sementara kerangka
halaman tetap milik induk, blok yang tidak ditimpa memakai isi bawaan, escaping
tetap berlaku di dalam blok yang diwariskan, dan siklus sertakan mati dengan
menyebut rantainya alih-alih menggantung sampai kehabisan memori.

#### SSR-TPL-03 — Templat: filter, isi induk, sertakan berparameter, dan makro

Buat lima berkas di `tampilan/`:

`tampilan/dasar3.html`:

```html
<head>{% blok kepala %}<link href="dasar.css">{% akhirblok %}</head>
```

`tampilan/anak3.html`:

```html
{% perluas "dasar3.html" %}
{% blok kepala %}{% induk %}<script src="anak.js"></script>{% akhirblok %}
```

`tampilan/makro.html`:

```html
{% makro tombol(teks, jenis="utama") %}<button class="btn-{{ jenis }}">{{ teks }}</button>{% akhirmakro %}
```

`tampilan/kartu3.html`:

```html
<div>{{ judul | huruf_besar }} ({{ pemilik | bawaan:"-" }})</div>
```

`tampilan/halaman3.html`:

```html
{% impor "makro.html" %}{% panggil tombol(label) %}
{% panggil tombol(teks="Hapus", jenis="bahaya") %}
{% sertakan "kartu3.html" dengan judul=produk.nama %}
{% sertakan "kartu3.html" dengan judul=produk.nama hanya %}
```

Lalu `SSR-TPL-03.idk`:

```indonesiaku
impor templat
variabel m = templat.mesin("tampilan")
cetak(templat.render_teks(
    "{{ nama | judul }} [{{ tag | gabung:\" / \" }}] {{ bio | bawaan:\"-\" }}",
    {"nama": "budi santoso", "tag": ["<a>", "b"], "bio": ""}))
cetak(m.render("anak3.html"))
cetak(m.render("halaman3.html",
               {"label": "<Simpan>", "pemilik": "Ani", "produk": {"nama": "buku"}}))
coba {
    templat.render_teks("{{ x | aman }}", {"x": "<b>"})
} kecuali Galat sebagai e { cetak("ditolak: " + e.pesan) }
```

Jalankan `indk SSR-TPL-03.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
Budi Santoso [&lt;a&gt; / b] -
<head><link href="dasar.css"><script src="anak.js"></script></head>

<button class="btn-utama">&lt;Simpan&gt;</button>
<button class="btn-bahaya">Hapus</button>
<div>BUKU (Ani)</div>

<div>BUKU (-)</div>


ditolak: baris 1: filter 'aman' tidak ada: tandai HTML tepercaya dengan templat.aman() di kode .idk, bukan dari dalam templat
```

Yang diperiksa: hasil filter tetap di-escape (termasuk tiap elemen `gabung`),
`bawaan` mengisi nilai kosong, `{% induk %}` menambah isi blok induk alih-alih
menggantinya, makro dari berkas `impor` memakai parameter bawaannya dan
meng-escape argumennya, `sertakan … hanya` menyembunyikan data pemanggil
(`pemilik` menjadi `-`), dan tidak ada filter yang bisa mematikan escaping
dari dalam templat.

#### SSR-TPL-04 — Templat: tag tanpa penutup menyebut penutup yang kurang

Berkas `SSR-TPL-04.idk`:

```indonesiaku
# Tag templat tanpa penutup: pesan menyebut penutup yang kurang
impor templat
untuk t dalam ["{% jika a %}y", "{% jika a %}y{% selain %}z", "{% untuk x dalam a %}y"] {
    coba {
        templat.urai(t)
        cetak("GAGAL: seharusnya ditolak")
    } kecuali Galat sebagai e {
        cetak(e.pesan)
    }
}
```

Jalankan `indk SSR-TPL-04.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
tag 'akhirjika' tidak ditemukan sampai akhir berkas
tag 'akhirjika' tidak ditemukan sampai akhir berkas
tag 'akhiruntuk' tidak ditemukan sampai akhir berkas
```

Di v1.8.0 baris pertama menyebut `selain`. (sejak 1.9.0)

#### PUS-07 — `ambil()`: nilai bawaan pada kamus

`PUS-07.idk`:

```indonesiaku
variabel stok = {"apel": 12, "jeruk": 0, "mangga": kosong}

cetak(ambil(stok, "apel"))
cetak(ambil(stok, "pisang"))
cetak(ambil(stok, "pisang", 0))
cetak(ambil(stok, "jeruk", 99))
cetak(ambil(stok, "mangga", 99))
cetak(stok.ambil("apel", 0))
cetak(stok.ambil("pisang", "habis"))
cetak(punya(stok, "mangga"))
cetak(punya(stok, "pisang"))
cetak(panjang(stok))

coba {
    ambil(stok)
} kecuali GalatTipe sebagai e {
    cetak("GalatTipe: argumen kurang")
}

coba {
    ambil([1, 2], "a")
} kecuali GalatTipe sebagai e {
    cetak("GalatTipe: bukan kamus")
}
```

Jalankan `indk PUS-07.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
12
kosong
0
0
kosong
12
habis
benar
salah
3
GalatTipe: argumen kurang
GalatTipe: bukan kamus
```

Yang diperiksa: tanpa `bawaan` kunci yang tidak ada memberi `kosong` (sama
seperti `stok["pisang"]`), `bawaan` dipakai hanya ketika kuncinya benar-benar
tidak ada, nilai falsy `0` **tidak** diganti `bawaan`, kunci yang ada tetapi
bernilai `kosong` mengembalikan `kosong` bukan `bawaan`, bentuk metode
`stok.ambil(...)` setara dengan bentuk fungsi, `ambil()` tidak menambah kunci
baru (`panjang` tetap 3), dan salah pakai menaikkan `GalatTipe` yang dapat
ditangkap `coba/kecuali`.

#### PUS-08 — `konfigurasi`: `.env`/INI dengan BOM dan CRLF, prioritas, rahasia

`PUS-08.idk`:

```indonesiaku
impor konfigurasi
dari konfigurasi impor GalatKonfigurasi

variabel bom = chr(65279)
cetak(konfigurasi.urai_env(bom + "# komentar\r\nexport NAMA=\"Kafe ☕\"\r\nPORT=8080 # catatan\r\n"))
cetak(konfigurasi.urai_ini("[db]\r\nhost = localhost\r\nport: 5432\r\n"))

variabel konf = konfigurasi.muat(
    bawaan = {"PORT": "80"},
    awalan_lingkungan = "APP_",
    isi_lingkungan = {"APP_PORT": "9000", "APP_SANDI": "hunter2"},
    skema = {"PORT": "bulat", "SANDI": {"wajib": benar}, "DEBUG": {"tipe": "logika", "bawaan": salah}}
)
cetak(konf["PORT"], konf.sumber("PORT"), konf["DEBUG"])
cetak(konf)

coba {
    konfigurasi.urai_env("A=1\r\nB='terbuka\r\n", "app.env")
} kecuali GalatKonfigurasi sebagai e {
    cetak(e.pesan)
}
coba {
    konfigurasi.muat(skema = {"PORT": "bulat", "TOKEN": "bulat"}, awalan_lingkungan = "",
                     isi_lingkungan = {"PORT": "x", "TOKEN": "s3cr3t"})
} kecuali GalatKonfigurasi sebagai e {
    cetak(e.pesan)
    cetak("bocor:", "s3cr3t" dalam e.pesan)
}
```

Jalankan `indk PUS-08.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
{"NAMA": "Kafe ☕", "PORT": "8080"}
{"db": {"host": "localhost", "port": "5432"}}
9000 lingkungan APP_PORT salah
Konfigurasi({"DEBUG": salah, "PORT": 9000, "SANDI": "***"})
app.env:2: kutip ' tidak ditutup
konfigurasi tidak sah:
  - 'PORT' dari lingkungan PORT bukan bulat: "x"
  - 'TOKEN' dari lingkungan TOKEN bukan bulat
bocor: salah
```

Yang diperiksa: BOM UTF-8 dan `\r\n` dibuang sebelum mengurai, `export ` dan
komentar ` #` di belakang nilai dikenali, lingkungan (berawalan `APP_`)
menimpa `bawaan` dan diubah ke tipe skema, kunci rahasia tampil `***` saat
objek dicetak, galat format menyebut sumber dan nomor baris, semua
pelanggaran skema dilaporkan sekaligus, dan nilai kunci rahasia (`TOKEN`)
tidak pernah masuk pesan galat.

#### PUS-09 — `unicode`: huruf besar/kecil dan spasi Unicode

`PUS-09.idk`:

```indonesiaku
impor unicode

cetak(huruf_besar("straße"), unicode.huruf_besar("straße"))
cetak(unicode.huruf_kecil("ΟΔΥΣΣΕΥΣ ПРИВЕТ İ"), panjang(unicode.huruf_kecil("İ")))
cetak(unicode.lipat_huruf("Straße") == unicode.lipat_huruf("STRASSE"))
cetak(unicode.huruf_besar("日本語 😀 ǆ"))
cetak("[" + unicode.pangkas(chr(12288) + "halo" + chr(160)) + "]")
cetak(unicode.pisah_spasi("a" + chr(160) + "b  c"), unicode.adalah_spasi(chr(8203)))
cetak(panjang("e" + chr(769)))
```

Jalankan `indk PUS-09.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
STRAßE STRASSE
οδυσσευς привет i̇ 2
benar
日本語 😀 Ǆ
[halo]
["a", "b", "c"] salah
2
```

Yang diperiksa: builtin `huruf_besar` tetap ASCII saja sedangkan
`unicode.huruf_besar` mengikuti Python (`ß` → `SS`), sigma akhir Yunani,
Sirilik, `İ` menjadi 2 karakter, CJK/emoji tidak berubah, NBSP dan U+3000
dipangkas, *zero width space* (U+200B) bukan spasi, dan `panjang()` tetap
menghitung code point. Di konsol Windows, karakter non-ASCII harus tampil
utuh (bukan `?` atau mojibake).

### OBS — Observability (Fase 22)

#### OBS-01 — Log JSON: satu objek per baris, field baku tidak bisa ditimpa data

Berkas `OBS-01.idk`:

```indonesiaku
# Log JSON: satu objek per baris, field baku tidak bisa ditimpa data
impor "pustaka/json.idk"
impor "pustaka/teks.idk"
impor log
log.atur(format = "json", berkas = "uji_log.txt")
log.peringatan("stok menipis", {"request_id": "abc", "level": "palsu", "sisa": 3})
log.atur(format = "{level}:{nama}:{pesan}")
log.peringatan("teks", {"request_id": "abc"})
isi = baca_semua("uji_log.txt")
hapus_berkas("uji_log.txt")
baris = potong(isi, 0, teks_cari(isi, "\n"))
objek = json_urai(baris)
cetak(objek["level"], objek["modul"], objek["pesan"], objek["request_id"], objek["sisa"])
cetak(panjang(objek["waktu"]), objek["waktu"][10])
cetak(potong(isi, teks_cari(isi, "\n") + 1, panjang(isi)))
```

Jalankan `indk OBS-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
PERINGATAN akar stok menipis abc 3
19 T
PERINGATAN:akar:teks

```

Yang diperiksa: `log.atur(format = "json")` menulis satu objek JSON per baris yang bisa diurai kembali, kunci baku (`level`) tidak tertimpa `data`, `waktu` berbentuk ISO-8601 lokal 19 karakter, dan mode teks mengabaikan `data` sehingga format lama tidak berubah. Folder kerja harus bisa ditulisi.

#### OBS-02 — app.pantau(): /health, /ready (503 saat tidak siap), /metrics, X-Request-ID

Berkas `OBS-02.idk`:

```indonesiaku
# app.pantau(): /health, /ready (503 saat tidak siap), /metrics, X-Request-ID
impor web
siap = [benar]
app = web.Aplikasi()
app.pantau(periksa_siap = fungsi() { kembalikan siap[0] })
fungsi minta(path) {
    kembalikan app.tangani("GET " + path + " HTTP/1.1\r\nHost: x\r\n\r\n")
}
res = minta("/health")
cetak(potong(res, 9, 3), "X-Request-ID: " dalam res, "{\"status\":\"ok\"}" dalam res)
siap[0] = salah
cetak(potong(minta("/ready"), 9, 3))
cetak(potong(minta("/tidak-ada"), 9, 3))
m = app.metrik_teks()
cetak("indk_http_permintaan_total{metode=\"GET\",status=\"200\"} 1" dalam m)
cetak("indk_http_permintaan_total{metode=\"GET\",status=\"503\"} 1" dalam m)
cetak("indk_http_durasi_detik_count 3" dalam m)
```

Jalankan `indk OBS-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
200 benar benar
503
404
benar
benar
benar
```

Yang diperiksa: `/health` menjawab 200 `{"status":"ok"}` dengan header `X-Request-ID`, `/ready` menjadi 503 saat `periksa_siap()` salah, dan counter/histogram `/metrics` naik sesuai permintaan. Perilaku yang sama lewat soket sungguhan diuji `tests/web_pantau_server.sh` (bagian 5).

#### OBS-03 — Durasi di `/metrics` adalah waktu nyata

Berkas `OBS-03.idk`:

```indonesiaku
# Durasi di /metrics adalah waktu nyata, termasuk waktu menunggu
impor web
impor "pustaka/teks.idk"
app = web.Aplikasi()
app.pantau()
app.rute("GET", "/lambat", fungsi(req) {
    henti(0.3)
    kembalikan web.teks(200, "selesai")
})
cetak(teks_pisah(app.tangani("GET /lambat HTTP/1.1\r\nHost: x\r\n\r\n"), "\r\n")[0])
untuk baris dalam teks_pisah(app.metrik_teks(), "\n") {
    jika teks_mulai_dengan(baris, "indk_http_durasi_detik_sum ") {
        detik = ke_angka(teks_pisah(baris, " ")[1])
        cetak(detik > 0.25, detik < 5)
    }
    jika "le=\"0.25\"" dalam baris { cetak(baris) }
}
```

Jalankan `indk OBS-03.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
HTTP/1.1 200 OK
indk_http_durasi_detik_bucket{le="0.25"} 0
benar benar
```

Di versi lama durasinya waktu CPU: `/lambat` masuk bucket 0.25 dan baris terakhir `salah benar`. (sejak 1.9.0)

#### PUS-10 — Modul `kripto`: vektor uji resmi

Berkas `PUS-10.idk`:

```indonesiaku
# Modul kripto: vektor uji resmi (RFC 4231, RFC 5869, spesifikasi GCM, RFC 8439)
impor kripto
dari bita impor dari_heksa, ke_heksa
cetak(ke_heksa(kripto.hmac_sha256("Jefe", "what do ya want for nothing?")))
ikm = dari_heksa("0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b")
cetak(ke_heksa(kripto.hkdf_sha256(ikm, 42, dari_heksa("000102030405060708090a0b0c"), dari_heksa("f0f1f2f3f4f5f6f7f8f9"))))
nol = [0] * 32
cetak(ke_heksa(kripto.aead_enkripsi(kripto.AES_256_GCM, nol, [0] * 12, [0] * 16)))
k = dari_heksa("808182838485868788898a8b8c8d8e8f909192939495969798999a9b9c9d9e9f")
ct = kripto.aead_enkripsi(kripto.CHACHA20_POLY1305, k, dari_heksa("070000004041424344454647"), "Ladies and Gentlemen", dari_heksa("50515253c0c1c2c3c4c5c6c7"))
cetak(panjang(ct), ke_heksa(ct[:20]))
```

Jalankan `indk PUS-10.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843
3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208d5b887185865
cea7403d4d606b6e074ec5d3baf39d18d0d1c8a799996bf0265b98b5d48ab919
36 d31a8d34648e60db7b86afbc53ef7ec2a4aded51
```

Nilai heksa adalah vektor resmi HMAC-SHA-256 RFC 4231 TC2, HKDF-SHA-256 RFC 5869 TC1,
AES-256-GCM (spesifikasi GCM TC14) dan awal ChaCha20-Poly1305 RFC 8439 §2.8.2;
berbeda satu karakter pun berarti primitif kriptografi salah.

#### PUS-11 — Modul `kripto`: enkripsi, pemalsuan, kunci tersembunyi, hash sandi

Berkas `PUS-11.idk`:

```indonesiaku
# Modul kripto: enkripsi, pemalsuan ditolak, kunci tersembunyi, hash kata sandi
impor kripto
dari kripto impor GalatKripto
k = kripto.buat_kunci()
c = kripto.enkripsi(k, "halo ☕", "pengguna:42")
cetak(panjang(c), kripto.dekripsi_teks(k, c, "pengguna:42"))
c2 = daftar(c)
c2[20] = c2[20] ^ 1
coba {
    kripto.dekripsi(k, c2, "pengguna:42")
} kecuali GalatKripto sebagai e {
    cetak("ditolak:", e.pesan)
}
coba {
    kripto.dekripsi(k, c, "pengguna:43")
} kecuali GalatKripto sebagai e {
    cetak("aad salah ditolak")
}
cetak(k, panjang(kripto.acak_aman(16)), panjang(kripto.token_url()))
h = kripto.hash_kata_sandi("rahasia", iterasi=10000)
cetak(h[:22], kripto.verifikasi_kata_sandi("rahasia", h), kripto.verifikasi_kata_sandi("Rahasia", h))
```

Jalankan `indk PUS-11.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
37 halo ☕
ditolak: dekripsi gagal: data rusak, atau kunci/nonce/AAD salah
aad salah ditolak
<Kunci 256-bit tersembunyi> 16 43
$pbkdf2-sha256$i=10000 benar salah
```

Nilai acak tidak dicetak, hanya panjangnya. Kemasan 37 bita = 1 versi + 12
nonce + 8 bita pesan UTF-8 + 16 tag. Kunci tidak boleh tampil isinya.

#### GALAT-05 — Data terenkripsi yang dirusak tidak didekripsi diam-diam

Berkas `GALAT-05.idk`:

```indonesiaku
# Data terenkripsi yang dirusak tidak boleh diam-diam didekripsi
impor kripto
k = kripto.buat_kunci()
c = kripto.enkripsi(k, "rahasia")
c[panjang(c) - 1] = c[panjang(c) - 1] ^ 1
cetak("sebelum")
cetak(kripto.dekripsi(k, c))
cetak("tidak tercetak")
```

Jalankan `indk GALAT-05.idk`. **Kode keluar: `70`.**

stdout yang diharapkan:

```text
sebelum
```

stderr yang diharapkan:

```text
dekripsi gagal: data rusak, atau kunci/nonce/AAD salah
[baris 221, kolom 41] dalam aead_dekripsi()
            naikkan GalatKripto(_PESAN_GAGAL)
                                            ^
[baris 276, kolom 73] dalam dekripsi()
[baris 7, kolom 27] dalam skrip
```

Satu bit tag yang dibalik harus menghentikan program (gagal tertutup);
nomor baris pada jejak menunjuk `pustaka/kripto.idk`.

#### GALAT-06 — `coba` dan closure di dalam generator dan panggilan balik `peta`

Berkas `GALAT-06.idk`:

```indonesiaku
# coba dan closure di dalam generator serta panggilan balik
fungsi g_vm() {
    coba { x = 1 // 0 } kecuali e { cetak("generator:", e) }
    hasilkan 7
}
untuk x dalam g_vm() { cetak(x) }
fungsi aman(n) {
    coba { kembalikan 10 // n } kecuali e { kembalikan "galat" }
}
cetak(peta(aman, [2, 0, 5]))

fungsi g_tunda() {
    coba {
        hasilkan 1
        naikkan "dari badan"
    } kecuali e { cetak("badan menangkap:", e) }
    hasilkan 2
}
fungsi pakai() { untuk x dalam g_tunda() { naikkan "dari pemanggil" } }
coba { pakai() } kecuali e { cetak("pemanggil menangkap:", e) }
untuk x dalam g_tunda() { cetak(x) }

fungsi g_closure() {
    n = 0
    fungsi naik() { nonlokal n  n += 1  kembalikan n }
    hasilkan naik
    hasilkan n
}
it = iter(g_closure())
naik = lanjutkan(it)
naik()
naik()
cetak(lanjutkan(it))
```

Jalankan `indk GALAT-06.idk`. **Kode keluar: `0`.** Sampai 1.8.0 program ini
berhenti dengan kode 70 di pembagian pertama.

stdout yang diharapkan:

```text
generator: Pembagian dengan nol.
7
[5, "galat", 2]
pemanggil menangkap: dari pemanggil
1
badan menangkap: dari badan
2
2
```


#### GALAT-07 — `impor` dengan nama modul yang terlalu panjang

Berkas `GALAT-07.idk`:

```indonesiaku
# Konstanta ke-0 sudah berisi angka, bukan nama modul.
12345678
impor b.aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
dari aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa impor x
```

Jalankan `indk GALAT-07.idk`. **Kode keluar: `65`.** stdout kosong. stderr yang
diharapkan (persis):

```text
[baris 3, kolom 9] Kesalahan di 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa': Nama modul terlalu panjang.
    impor b.aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa…
            ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
```

Sampai 1.8.0 program ini membuat `indk` berhenti mendadak tanpa pesan.

### ARS — Kompresi dan arsip (Fase 23)

#### ARS-01 — `kompres`: gzip/zlib, NUL di tengah data, bom dekompresi dibatasi

Berkas `ARS-01.idk`:

```indonesiaku
# kompres: gzip/zlib roundtrip, NUL di tengah data, bom dekompresi dibatasi
impor kompres
impor bita
dari kompres impor GalatKompres
variabel teks = "Indonesiaku ☕ " * 50
variabel g = kompres.gzip(teks)
cetak(g[0:3], bita.ke_teks(kompres.buka_gzip(g)) == teks)
cetak(kompres.buka_zlib(kompres.zlib([0, 1, 0, 255, 0])))
cetak(kompres.crc32("hello"), kompres.adler32("hello"))
variabel bom = kompres.gzip([0] * 65535, 9)
coba {
    kompres.buka_gzip(bom, 1000)
} kecuali GalatKompres sebagai e {
    cetak(e.pesan)
}
coba {
    kompres.buka_gzip(g[0:20])
} kecuali GalatKompres sebagai e {
    cetak(e.pesan)
}
```

Jalankan `indk ARS-01.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
[31, 139, 8] benar
[0, 1, 0, 255, 0]
907060870 103547413
kompres: hasil melebihi batas 1000 bita
kompres: data terkompresi terpotong
```

Yang diperiksa: roundtrip gzip byte-exact untuk teks non-ASCII, NUL dan 255 lolos utuh lewat zlib, checksum sama dengan `zlib.crc32`/`zlib.adler32` Python, keluaran dekompresi dibatasi (`batas`) sehingga bom 64 KB → beberapa ratus bita berhenti dengan `GalatKompres`, dan data terpotong ditolak.

#### ARS-02 — `arsip`: buat, daftar, ekstrak TAR.GZ dan ZIP (folder kerja harus bisa ditulisi)

Berkas `ARS-02.idk`:

```indonesiaku
# arsip: buat, daftar_isi, ekstrak TAR.GZ dan ZIP (folder kerja harus bisa ditulisi)
impor arsip
impor bita
untuk j dalam ["uji_arsip.tar.gz", "uji_arsip.zip"] {
    arsip.buat(j, [["dok/catatan.txt", "halo ☕\n"], ["nol.bin", [0, 255, 0]]])
    cetak([e["nama"] + ":" + ke_teks(e["ukuran"]) untuk e dalam arsip.daftar_isi(j)])
    cetak(arsip.ekstrak(j, "uji_arsip_hasil"))
    cetak(repr(baca_semua("uji_arsip_hasil/dok/catatan.txt")), bita.baca_berkas("uji_arsip_hasil/nol.bin"))
    hapus_berkas("uji_arsip_hasil/dok/catatan.txt")
    hapus_direktori("uji_arsip_hasil/dok")
    hapus_berkas("uji_arsip_hasil/nol.bin")
    hapus_direktori("uji_arsip_hasil")
    hapus_berkas(j)
}
```

Jalankan `indk ARS-02.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
["dok/catatan.txt:9", "nol.bin:3"]
["dok/catatan.txt", "nol.bin"]
"halo ☕\n" [0, 255, 0]
["dok/catatan.txt:9", "nol.bin:3"]
["dok/catatan.txt", "nol.bin"]
"halo ☕\n" [0, 255, 0]
```

Yang diperiksa: arsip yang dibuat bisa didaftar dan diekstrak lagi byte-exact (teks UTF-8 dan bita biner) di kedua format; direktori perantara `dok/` dibuat otomatis.

#### ARS-03 — `arsip`: zip slip ditolak sebelum apa pun ditulis (folder kerja harus bisa ditulisi)

Berkas `ARS-03.idk`:

```indonesiaku
# arsip: zip slip ditolak sebelum apa pun ditulis (folder kerja harus bisa ditulisi)
# Heksa = tar.gz buatan tarfile Python berisi aman.txt dan ../../luar.txt.
impor arsip
impor bita
dari arsip impor GalatArsip
variabel j = "uji_slip.tar.gz"
bita.tulis_berkas(j, bita.dari_heksa("1f8b08000000000002ffedd43d0ac3300c86611da52770ec54aecfa3adf42781c4861ebf225bbb7472a0e47d107ca045d3277bda14eaab4a47d15d54b774dfe946499a472d25eab62f9a554e5176d0d66a8b9f94639aef82030b61f079345bfa7d81dffdcf9ffd4f319de9ff2e6e76b54a0d000000000000000000000000fed61baee2ca8500280000"))
cetak([e["nama"] untuk e dalam arsip.daftar_isi(j)])
coba {
    arsip.ekstrak(j, "uji_slip_hasil")
} kecuali GalatArsip sebagai e {
    cetak(e.pesan)
}
cetak(ada_berkas("uji_slip_hasil/aman.txt"), ada_berkas("../luar.txt"))
hapus_berkas(j)
```

Jalankan `indk ARS-03.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
["aman.txt", "../../luar.txt"]
arsip.ekstrak(): entri '../../luar.txt' ditolak: memuat komponen '..'
salah salah
```

Yang diperiksa: `daftar_isi()` memperlihatkan nama jahat apa adanya, `ekstrak()` menolaknya dengan `GalatArsip`, dan karena seluruh arsip diperiksa dulu, entri yang aman pun (`aman.txt`) tidak ditulis; tidak ada berkas di luar direktori kerja.

#### CLI-01 — Modul `cli`: sub-perintah, `--versi`, validasi, kode keluar 0/2/4

Berkas `CLI-01.idk`:

```indonesiaku
# Kerangka cli: sub-perintah, bantuan, validasi, kode keluar (galat ke stdout)
impor cli
fungsi ke_stdout(t) {
    cetak("galat> " + t)
}
app = cli.Perintah("alat", "Alat uji.", versi = "0.1", galat = ke_stdout)
sapa = app.sub("sapa", "menyapa seseorang")
sapa.argumen("nama")
sapa.argumen("--kali", pendek = "-k", bawaan = 1, jenis_nilai = "bulat",
             validasi = fungsi(n) { kembalikan n >= 1 })
sapa.tangani(fungsi(a) {
    untuk i dalam rentang(a.kali) {
        cetak(f"halo, {a.nama} ({a.perintah})")
    }
})
app.sub("gagal").tangani(fungsi(a) { naikkan cli.GalatCli("sengaja", 4) })
cetak(app.jalankan(["sapa", "Budi", "-k", "2"]))
cetak(app.jalankan(["--versi"]))
cetak(app.jalankan(["sapa", "Budi", "--kali=0"]))
cetak(app.jalankan(["gagal"]))
cetak(app.jalankan(["lompat"]))
```

Jalankan `indk CLI-01.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
halo, Budi (sapa)
halo, Budi (sapa)
0
alat 0.1
0
galat> pemakaian: alat sapa [-h] [-k KALI] nama
galat> alat sapa: galat: argumen --kali: nilai tidak sah: 0
2
galat> alat gagal: galat: sengaja
4
galat> pemakaian: alat [-h] [--versi] <perintah> ...
galat> alat: galat: perintah tidak dikenal: "lompat" (pilih dari sapa, gagal)
2
```

Pesan galat dialihkan ke stdout lewat `galat=` supaya bisa dibandingkan; tanpa itu keduanya ditulis ke stderr. `jalankan()` mengembalikan kode, tidak memanggil `keluar()`.

#### CLM-01 — Modul `cli`: nilai dari lingkungan dan berkas, opsi rahasia, nama berbahaya (sejak 1.9.0)

Berkas `CLM-01.idk`:

```indonesiaku
# Prioritas argumen > lingkungan > berkas > bawaan; rahasia disamarkan
impor cli
tulis_semua("cli15.toml", "[server]\nport = 8080\n")
app = cli.Perintah("alat", galat = fungsi(t) { cetak("galat> " + t) })
app.konfigurasi("cli15.toml")
app.argumen("--port", bawaan = 80, jenis_nilai = "bulat", lingkungan = "ALAT_PORT", kunci = "server.port")
app.argumen("--sandi", lingkungan = "ALAT_SANDI", rahasia = benar)
app.tangani(fungsi(a) { cetak(a) })
cetak(app.jalankan([], isi_lingkungan = {}))
cetak(app.jalankan([], isi_lingkungan = {"ALAT_PORT": "9000", "ALAT_SANDI": "RAHASIA"}))
cetak(app.jalankan(["--port", "1"], isi_lingkungan = {"ALAT_PORT": "x"}))
cetak(app.jalankan(["--sandii=RAHASIA"], isi_lingkungan = {}))
hapus_berkas("cli15.toml")
app.argumen("--x$(id)", aksi = "benar")
untuk buat dalam [app.skrip_lengkapi_bash, app.skrip_lengkapi_zsh, app.skrip_lengkapi_fish, app.skrip_lengkapi_powershell] {
    coba {
        buat()
        cetak("TIDAK DITOLAK")
    } kecuali e {
        cetak("ditolak")
    }
}
```

Jalankan `indk CLM-01.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
Hasil(port=8080, sandi=***, perintah="")
0
Hasil(port=9000, sandi=***, perintah="")
0
Hasil(port=1, sandi=***, perintah="")
0
galat> pemakaian: alat [-h] [--port PORT] [--sandi SANDI]
galat> alat: galat: argumen tidak dikenal: --sandii
2
ditolak
ditolak
ditolak
ditolak
```

Teks `RAHASIA` tidak boleh muncul di keluaran mana pun.

#### UJH-01 — Modul `uji_http`: uji aplikasi web tanpa port, JSON, kuki, asersi gagal

Berkas `UJH-01.idk`:

```indonesiaku
# Klien uji HTTP in-process: JSON, status, kuki, tanpa membuka port
impor web
impor uji_http
app = web.Aplikasi()
app.rute("POST", "/gema", fungsi(req) {
    kembalikan web.set_kuki(web.json(201, "{\"byte\":" + ke_teks(panjang_byte(req["badan"])) + "}"),
                            "terakhir", "gema")
})
k = uji_http.klien(app)
r = k.kirim("/gema", json = {"kopi": "☕"})
r.pastikan_status(201).pastikan_json({"byte": 14}).pastikan_kuki("terakhir", "gema")
cetak(r, r.json(), k.kuki)
k.ambil("/tidak-ada").pastikan_status(404)
coba {
    r.pastikan_status(200)
} kecuali GalatPenegasan sebagai e {
    cetak(e.pesan)
}
```

Jalankan `indk UJH-01.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
<ResponsUji 201 Created> {"byte": 14} {"terakhir": "gema"}
status diharapkan 200, didapat 201 [POST /gema -> 201; badan: "{\"byte\":14}"]
```

`Content-Length` dihitung dalam byte: `{"kopi":"☕"}` adalah 14 byte. Tidak ada port yang dibuka, jadi kasus ini tidak bergantung firewall.

#### UJH-02 — Modul `uji_http`: masuk ber-CSRF, unggah biner, snapshot, peniru (sejak 1.9.0)

Berkas `UJH-02.idk`:

```indonesiaku
# Formulir CSRF, multipart biner, snapshot eksplisit, peniru yang dipulihkan
impor web
impor uji_http
impor tanggal_waktu
impor surel
impor db
app = web.Aplikasi()
toko = web.TokoSesi(600)
app.rute("GET", "/masuk", fungsi(req) {
    variabel sid = toko.buat({})
    variabel isi = "<input name='_csrf' value='" + web.token_csrf(toko, sid) + "'>"
    kembalikan web.set_kuki(web.html(200, isi), "sesi", sid)
})
app.rute("POST", "/masuk", fungsi(req) {
    kembalikan web.teks(200 jika web.periksa_csrf(toko, req) selain 403, "halo")
})
app.rute("POST", "/unggah", fungsi(req) { kembalikan web.teks(200, req["berkas"]["f"]["isi"]) })
k = uji_http.klien(app)
cetak(k.masuk("/masuk", {"nama": "Ayu"}).status, k.masuk("/masuk", {"_csrf": "palsu"}).status)
biner = [137, 80, 0, 255, 13, 10, 13, 10]
cetak(k.kirim("/unggah", berkas = {"f": {"nama_berkas": "a.png", "isi": biner}}).bita() == biner)
r = k.ambil("/masuk")
coba {
    r.pastikan_snapshot("ujh02.txt", samar = {r.csrf(): "<csrf>"}, perbarui = salah)
} kecuali GalatPenegasan sebagai e {
    cetak(e.pesan[:29])
}
r.pastikan_snapshot("ujh02.txt", samar = {r.csrf(): "<csrf>"}, perbarui = benar)
cetak(baca_semua("ujh02.txt"))
hapus_berkas("ujh02.txt")
coba {
    dengan uji_http.tiru_waktu("2026-08-17T10:00:00+07:00") sebagai jam {
        dengan uji_http.tiru_surel() sebagai kotak {
            dengan uji_http.tiru_basis_data() {
                jam.maju(60)
                cetak(tanggal_waktu.sekarang_lokal().iso())
                surel.Klien("smtp.invalid").kirim(surel.Pesan("a@b.id", "c@d.id", "Halo", teks = "x"))
                cetak(kotak.terkirim[0]["penerima"])
                db.sambung({"jenis": "sqlite", "berkas": "ujh02.db"}).eksekusi("CREATE TABLE t (n)")
                naikkan "tes gagal"
            }
        }
    }
} kecuali e {
    cetak(e)
}
cetak(tanggal_waktu.sekarang().tahun >= 2026, ada_berkas("ujh02.db"))
```

Jalankan `indk UJH-02.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
200 403
benar
snapshot ujh02.txt belum ada;
GET /masuk
200 OK
Content-Type: text/html; charset=utf-8

<input name='_csrf' value='<csrf>'>

2026-08-17T10:01:00+07:00
["c@d.id"]
tes gagal
benar salah
```

Tidak ada koneksi yang dibuka. Baris terakhir membuktikan jam asli kembali walau blok `dengan` gagal, dan basis datanya tidak pernah menyentuh disk.

#### VAL-01 — Modul `validasi`: galat per field, URL berbahaya, teks multibahasa

Berkas `VAL-01.idk`:

```indonesiaku
# Modul validasi: galat per field, URL berbahaya ditolak, teks multibahasa
impor validasi
skema = {"nama": {"wajib": benar, "panjang_maks": 10}, "umur": {"tipe": "bulat", "min": 17},
         "surel": "email", "situs": {"tipe": "url", "skema_url": ["https"]}}
h = validasi.periksa({"nama": "", "umur": "15", "surel": "andré@exämple.de", "situs": "javascript:alert(1)"}, skema)
cetak(h.sah, h.galat)
h = validasi.periksa({"nama": " Ñoño ", "umur": "30", "admin": "1"}, skema)
cetak(h.sah, h.nilai)
cetak(validasi.adalah_url("https://токен.рф/путь"), validasi.adalah_url("https://user:pw@jahat.com"))
```

Jalankan `indk VAL-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
salah {"nama": ["wajib diisi"], "umur": ["minimal 17"], "situs": ["bukan URL yang sah (skema yang diizinkan: https)"]}
benar {"nama": "Ñoño", "umur": 30, "surel": kosong, "situs": kosong}
benar salah
```

Field kosong yang wajib, angka di bawah batas dan skema `javascript:` dilaporkan sekaligus per field; `admin` yang tidak ada di skema tidak pernah masuk `nilai`; domain Unicode diterima, userinfo di URL ditolak.

#### TGL-01 — Modul `tanggal_waktu`: ISO 8601, offset tetap, akhir bulan, tanggal tidak sah

Berkas `TGL-01.idk`:

```indonesiaku
# Modul tanggal_waktu: ISO 8601, offset tetap, akhir bulan, tanggal tidak sah
impor tanggal_waktu sebagai tw
dari tanggal_waktu impor GalatTanggal
w = tw.dari_iso("2024-02-29T23:30:00.5+07:00")
cetak(w.ke_utc(), w.unix(), w.format("%A, %d %B %Y %z"))
cetak(w.tambah(jam=1), w.tambah_tahun(1), tw.dari_unix(0, "-05:30"))
untuk s dalam ["2023-02-29", "2024-01-01T10:00+24:00", "2024-01-01T23:59:60Z"] {
    coba {
        tw.dari_iso(s)
    } kecuali GalatTanggal sebagai e {
        cetak(e.pesan)
    }
}
```

Jalankan `indk TGL-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
2024-02-29T16:30:00.500000Z 1709224200 Kamis, 29 Februari 2024 +0700
2024-03-01T00:30:00.500000+07:00 2025-02-28T23:30:00.500000+07:00 1969-12-31T18:30:00-05:30
tanggal 29 tidak ada pada bulan 2 tahun 2023
bukan tanggal ISO 8601 yang sah: "2024-01-01T10:00+24:00" (offset tidak sah)
detik kabisat (60) tidak didukung
```

29 Februari 2024 adalah hari Kamis; `tambah_tahun(1)` menjepit ke 28 Februari 2025; tanggal yang tidak ada, offset +24:00 dan detik kabisat ditolak dengan `GalatTanggal`. Hasil tidak bergantung pada zona waktu sistem.

#### XML-01 — Modul `xml`: namespace, CDATA, multibahasa, XXE dan kedalaman ditolak

Berkas `XML-01.idk`:

```indonesiaku
# Modul xml: namespace, CDATA, multibahasa, XXE dan kedalaman ditolak
impor xml
dari xml impor GalatXML
a = xml.urai("<k xmlns=\"urn:k\"><j id=\"1\">日本語 &amp; ünï</j><c><![CDATA[<b>]]></c></k>")
cetak(a.ns, a.cari("j").ambil("id"), a.cari("j").teks(), a.cari("c").teks())
cetak(xml.bentuk(xml.buat("p", {"q": "\"&<"}, "1 < 2")))
untuk s dalam ["<!DOCTYPE r [<!ENTITY x SYSTEM \"file:///etc/passwd\">]><r>&x;</r>", "<r>&x;</r>", "<a>" * 300 + "</a>" * 300] {
    coba {
        xml.urai(s)
    } kecuali GalatXML sebagai e {
        cetak(e.pesan)
    }
}
```

Jalankan `indk XML-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
urn:k 1 日本語 & ünï <b>
<p q="&quot;&amp;&lt;">1 &lt; 2</p>
baris 1, kolom 1: DTD (<!DOCTYPE>) tidak diizinkan: ditolak untuk mencegah XXE dan entity expansion
baris 1, kolom 4: entitas '&x;' tidak dikenal (DTD dan entitas kustom tidak didukung)
baris 1, kolom 769: kedalaman elemen melebihi batas 256
```

Dokumen dengan `<!DOCTYPE>` (XXE) dan entitas tak dikenal ditolak tanpa membaca berkas apa pun; 300 elemen bersarang melewati batas kedalaman 256.

### BRK — Berkas dan unduhan (Fase 17)

#### BRK-01 — Modul `berkas`: salin, pindah, jelajahi, hapus bertingkat

Berkas `BRK-01.idk`:

```indonesiaku
# Modul berkas: salin, ganti nama, pindah, jelajahi, hapus bertingkat
impor berkas
d = berkas.direktori_sementara(direktori=".")
tulis_semua(d + "/a.txt", "isi")
berkas.salin_berkas(d + "/a.txt", d + "/b.txt")
coba {
    berkas.salin_berkas(d + "/a.txt", d + "/b.txt")
} kecuali GalatOS sebagai e {
    cetak(ganti(e.pesan, d + "/", ""))
}
buat_direktori(d + "/sub")
berkas.pindahkan(d + "/b.txt", d + "/sub/c.txt")
berkas.salin_direktori(d + "/sub", d + "/sub2")
untuk entri dalam berkas.jelajahi_direktori(d) {
    cetak(ganti(entri[0], d, "."), entri[1], entri[2])
}
cetak(berkas.sha256(d + "/sub2/c.txt") == sha256("isi"), berkas.info(d + "/sub")["jenis"])
berkas.hapus_direktori_bertingkat(d)
cetak(ada_berkas(d + "/a.txt"))
```

Jalankan `indk BRK-01.idk` di folder yang bisa ditulisi. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
salin_berkas(): 'b.txt' sudah ada
. ["sub", "sub2"] ["a.txt"]
./sub [] ["c.txt"]
./sub2 [] ["c.txt"]
benar direktori
salah
```

stderr kosong. Tidak ada folder `indk-*` yang tertinggal.

#### BRK-02 — `jaringan.unduh`: argumen diperiksa sebelum jaringan dan disk

Berkas `BRK-02.idk`:

```indonesiaku
# jaringan.unduh: argumen diperiksa sebelum jaringan dan disk disentuh
impor jaringan
dari jaringan impor GalatUnduhan
tulis_semua("ada.txt", "lama")
untuk url dalam ["file:///etc/passwd", "http://contoh.invalid/x"] {
    coba {
        jaringan.unduh(url, "ada.txt")
    } kecuali GalatUnduhan sebagai e {
        cetak(e.pesan)
    }
}
cetak(baca_semua("ada.txt"))
hapus_berkas("ada.txt")
```

Jalankan `indk BRK-02.idk`. **Kode keluar: `0`.** Tidak butuh internet.

stdout yang diharapkan:

```text
unduh(): url harus diawali http:// atau https://: "file:///etc/passwd"
unduh(): 'ada.txt' sudah ada (pakai timpa=benar)
lama
```

stderr kosong. Unduhan sungguhan (biner 300 KB, checksum, batas, batal,
koneksi terputus, tanpa berkas parsial) diuji otomatis oleh
`tests/unduh_server.sh` terhadap server lokal.

#### BRK-03 — Menyalin berkas ke dirinya sendiri ditolak sebelum terpotong

Berkas `BRK-03.idk`:

```indonesiaku
# Menyalin berkas ke dirinya sendiri ditolak sebelum isinya terpotong
impor berkas
tulis_semua("diri.txt", "penting")
cetak("sebelum")
berkas.salin_berkas("diri.txt", "diri.txt", timpa=benar)
cetak("tidak tercetak")
```

Jalankan `indk BRK-03.idk`. **Kode keluar: `70`.**

stdout yang diharapkan:

```text
sebelum
```

stderr yang diharapkan:

```text
salin_berkas(): 'diri.txt' berkas yang sama
[baris 111, kolom 54] dalam salin_berkas()
    …rkas(asal, tujuan, timpa, "salin_berkas")
                                             ^
[baris 5, kolom 56] dalam skrip
```

Setelahnya `diri.txt` masih berisi `penting` (hapus manual). Nomor baris pada
jejak menunjuk `pustaka/berkas.idk`.

#### BRK-04 — `jaringan.unduh(lanjutkan=benar)`: argumen, dan gagal tersambung tidak meninggalkan berkas

Berkas `BRK-04.idk`:

```indonesiaku
# lanjutkan=benar: header Range tidak boleh diatur sendiri, dan gagal
# tersambung tidak meninggalkan berkas apa pun
impor jaringan
coba {
    jaringan.unduh("http://127.0.0.1:1/a", "brk04.bin", lanjutkan=benar, kepala={"Range": "bytes=5-"})
} kecuali GalatNilai sebagai e {
    cetak(e.pesan)
}
coba {
    jaringan.unduh("http://127.0.0.1:1/a", "brk04.bin", lanjutkan=benar)
} kecuali GalatOS sebagai e {
    cetak(e.pesan)
}
cetak([n untuk n dalam isi_direktori(".") jika "brk04" dalam n])
```

Jalankan `indk BRK-04.idk`. **Kode keluar: `0`.** Tidak butuh internet.

stdout yang diharapkan:

```text
unduh(): header Range diatur sendiri oleh lanjutkan=benar
soket_sambung(): tidak dapat tersambung ke 127.0.0.1:1
[]
```

stderr kosong. Melanjutkan sungguhan (206, ETag berubah, `Content-Range`
keliru, 416, putus dua kali, antarproses) diuji otomatis oleh
`tests/unduh_server.sh`.

#### SRL-01 — Modul `surel`: menyusun email dan amplop

Berkas `SRL-01.idk`:

```indonesiaku
# Email UTF-8 dengan tembusan buta dan lampiran, tanpa jaringan
impor surel
impor tanggal_waktu
p = surel.Pesan("Toko Çelik <toko@contoh.id>", ("Santoso, Budi", "budi@contoh.id"), "Nota ☕",
    teks="Total = 10.000", tembusan_buta="arsip@contoh.id", id_pesan="1@contoh.id",
    tanggal=tanggal_waktu.buat(2026, 12, 27, 10, 0, 0, offset="+07:00"))
p.lampirkan("nota.txt", "kopi")
cetak(ganti(p.mime(), "\r\n", "\n"))
cetak(p.penerima())
coba {
    surel.Klien("contoh.id", keamanan="tanpa", pengguna="u", sandi="RAHASIA")
} kecuali Galat sebagai e {
    cetak(e.pesan)
}
```

Jalankan `indk SRL-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
Date: Sun, 27 Dec 2026 10:00:00 +0700
From: =?UTF-8?B?VG9rbyDDh2VsaWs=?= <toko@contoh.id>
Message-ID: <1@contoh.id>
Subject: =?UTF-8?B?Tm90YSDimJU=?=
To: "Santoso, Budi" <budi@contoh.id>
MIME-Version: 1.0
Content-Type: multipart/mixed; boundary="=_indk_mixed"

--=_indk_mixed
Content-Type: text/plain; charset=utf-8
Content-Transfer-Encoding: quoted-printable

Total =3D 10.000
--=_indk_mixed
Content-Type: text/plain; charset=utf-8
Content-Transfer-Encoding: base64
Content-Disposition: attachment;
 filename="nota.txt"

a29waQ==
--=_indk_mixed--

["budi@contoh.id", "arsip@contoh.id"]
sandi tidak dikirim lewat koneksi tanpa enkripsi; pakai keamanan="starttls" atau "tls", atau izinkan_auth_polos=benar untuk server lokal
```

stderr kosong. Tidak butuh internet. Pengirimannya (TLS, STARTTLS, AUTH, server
yang putus atau diam) diuji otomatis oleh `tests/surel_server.sh`.

#### SRL-02 — Header injection lewat subjek email ditolak

Berkas `SRL-02.idk`:

```indonesiaku
# CRLF di subjek tidak boleh menjadi header Bcc baru
impor surel
cetak("sebelum")
surel.Pesan("toko@contoh.id", "budi@contoh.id", "Halo\r\nBcc: korban@contoh.id", teks="x")
cetak("tidak tercetak")
```

Jalankan `indk SRL-02.idk`. **Kode keluar: `70`.**

stdout yang diharapkan:

```text
sebelum
```

stderr yang diharapkan:

```text
subjek tidak boleh memuat CR, LF, atau karakter kontrol
[baris 59, kolom 94] dalam _satu_baris()
    …eh memuat CR, LF, atau karakter kontrol")
                                             ^
[baris 354, kolom 52] dalam init()
[baris 4, kolom 90] dalam skrip
```

Nomor baris pada jejak menunjuk `pustaka/surel_pesan.idk`.

### RDS — Redis (Fase 21)

#### RDS-01 — Modul `redis`: codec, batas balasan, konfigurasi (tanpa server)

Berkas `RDS-01.idk`:

```indonesiaku
# Modul redis tanpa server: codec RESP2, batas, dan konfigurasi
impor redis
impor bita
dari redis impor GalatRedis
fungsi sumber(data) {
    pos = [0]
    kembalikan fungsi() {
        variabel i = pos[0]
        pos[0] = i + 1
        kembalikan data[i:i + 1]
    }
}
cetak(repr(redis.enkode(["SET", "kota", "é\r\nFLUSHALL"])))
p = redis.Pembaca(sumber(bita.ke_bita("*3\r\n$3\r\né!\r\n:-7\r\n$-1\r\n-WRONGTYPE salah\r\n")))
cetak(p.baca())
g = p.baca()
cetak(g.kode, "|", g.pesan)
coba {
    redis.Pembaca(sumber(bita.ke_bita("$1000001\r\n")), 1000000).baca()
} kecuali GalatRedis sebagai e {
    cetak("ditolak:", e.pesan)
}
coba {
    redis.sambung({"password": "x"})
} kecuali GalatNilai sebagai e {
    cetak(e.pesan)
}
```

Jalankan `indk RDS-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
"*3\r\n$3\r\nSET\r\n$4\r\nkota\r\n$12\r\né\r\nFLUSHALL\r\n"
["é!", -7, kosong]
WRONGTYPE | WRONGTYPE salah
ditolak: balasan Redis melebihi batas 1000000 bita
redis.sambung(): konfigurasi tidak dikenal: password
```

Panjang `$12` dihitung dalam bita dan mencakup `\r\nFLUSHALL`, jadi isinya
tetap data. Perilaku terhadap server diuji `tests/redis_driver.sh` (bagian 5).

### JDW — Penjadwal (Fase 21)

#### JDW-01 — Modul `penjadwal`: cron pada akhir bulan, kabisat, tahun baru, ekspresi tidak sah

Berkas `JDW-01.idk`:

```indonesiaku
# Modul penjadwal: jadwal cron berikutnya pada akhir bulan, kabisat, tahun baru
impor penjadwal
dari penjadwal impor Cron, Setiap, GalatPenjadwal
w = "2026-12-31T23:59:30+07:00"
untuk e dalam ["* * * * *", "0 0 31 * *", "0 0 29 2 *", "*/20 9 * * 1-5", "0 0 13 * 5"] {
    cetak(e, "->", Cron(e, "+07:00").berikutnya(w))
}
cetak(Setiap(3600).berikutnya(w))
untuk e dalam ["0 24 * * *", "5/15 * * * *", "0 0 30 2 *"] {
    coba {
        Cron(e, "+07:00")
    } kecuali GalatPenjadwal sebagai g {
        cetak(g.pesan)
    }
}
```

Jalankan `indk JDW-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
* * * * * -> 2027-01-01T00:00:00+07:00
0 0 31 * * -> 2027-01-31T00:00:00+07:00
0 0 29 2 * -> 2028-02-29T00:00:00+07:00
*/20 9 * * 1-5 -> 2027-01-01T09:00:00+07:00
0 0 13 * 5 -> 2027-01-01T00:00:00+07:00
2027-01-01T00:00:00+07:00
cron "0 24 * * *" tidak sah: field jam: 24 di luar rentang 0-23
cron "5/15 * * * *" tidak sah: field menit: langkah hanya untuk '*' atau rentang; tulis "5-59/15"
cron "0 0 30 2 *" tidak sah: tanggal itu tidak pernah ada pada bulan yang dipilih
```

29 Februari berikutnya setelah 2026 ada di 2028. `0 0 13 * 5` cocok pada tanggal 13 atau hari Jumat; 1 Januari 2027 adalah Jumat. Hasil tidak bergantung pada jam atau zona waktu sistem.

#### JDW-02 — Modul `penjadwal`: gelung dengan jam palsu, percobaan ulang, berhenti

Berkas `JDW-02.idk`:

```indonesiaku
# Modul penjadwal: gelung dengan jam palsu, percobaan ulang, berhenti dari tugas
impor penjadwal
impor log
log.ambil_pencatat("penjadwal").atur_ambang(100)
kini = 0
fungsi jam_palsu() {
    kembalikan kini
}
fungsi tidur_palsu(n) {
    global kini
    kini += n
}
p = penjadwal.Penjadwal(jam = jam_palsu, tidur = tidur_palsu)
fungsi rapuh() {
    cetak(kini, "rapuh")
    naikkan "layanan mati"
}
p.tambah("rapuh", penjadwal.Setiap(3600), rapuh, ulang = 2, jeda_ulang = 10)
p.tambah("sehat", penjadwal.Setiap(20), fungsi() { cetak(kini, "sehat") })
p.tambah("henti", penjadwal.Sekali("1970-01-01T00:00:40Z"), p.berhenti)
p.jalankan()
untuk t dalam p.daftar_tugas() {
    cetak(t["nama"], t["sukses"], t["gagal"], t["galat_terakhir"])
}
```

Jalankan `indk JDW-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
0 rapuh
0 sehat
10 rapuh
20 sehat
30 rapuh
40 sehat
rapuh 0 1 layanan mati
sehat 3 0 kosong
henti 1 0 kosong
```

Selesai seketika: jam hanya maju lewat `tidur_palsu`. Galat `rapuh` (mulai, +10 detik, +20 detik) tidak menahan `sehat`.

### TML — TOML (Fase 24)

#### TML-01 — Modul `toml`: tipe nilai, larik tabel, bolak-balik, dokumen rusak

Berkas `TML-01.idk`:

```indonesiaku
# Modul toml: tipe nilai, larik tabel, bolak-balik, dokumen rusak ditolak
impor toml
dari toml impor GalatTOML
d = toml.urai(chr(65279) + "judul = 'Kafe ☕'\r\nbuka = 07:30:00\r\nlibur = 2026-08-17\r\n[[menu]]\r\nharga = 12_500\r\nopsi = { gula = true, ukuran = [1.5, 0xFF] }\r\n[[menu]]\r\nnama = \"\\u00e9\"\r\n")
cetak(d)
cetak(toml.bentuk(d))
cetak(toml.urai(toml.bentuk(d)) == d)
untuk s dalam ["sandi = rahasia", "[a]\n[a]", "a = 01", "a = 2026-02-30", "a = " + "[" * 5000] {
    coba {
        toml.urai(s, "app.toml")
    } kecuali GalatTOML sebagai e {
        cetak(e.pesan)
    }
}
```

Jalankan `indk TML-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
{"judul": "Kafe ☕", "buka": WaktuLokal("07:30:00"), "libur": TanggalLokal("2026-08-17"), "menu": [{"harga": 12500, "opsi": {"gula": benar, "ukuran": [1.5, 255]}}, {"nama": "é"}]}
judul = "Kafe ☕"
buka = 07:30:00
libur = 2026-08-17

[[menu]]
harga = 12500

[menu.opsi]
gula = true
ukuran = [1.5, 255]

[[menu]]
nama = "é"

benar
app.toml:1:9: nilai tidak dikenal (teks harus berkutip)
app.toml:2:1: tabel [a] didefinisikan dua kali
app.toml:1:5: angka tidak sah
app.toml:1:5: tanggal atau jam tidak sah
app.toml:1:105: kedalaman melebihi batas 100
```

BOM dan CRLF di masukan tidak mengubah hasil, dan pesan galat tidak pernah mengutip nilai (`rahasia`).

### ATR — Antrean tugas (Fase 21)

#### ATR-01 — Modul `antrean`: jeda berlipat, tugas mati, diulangi, kunci idempotensi

Berkas `ATR-01.idk`:

```indonesiaku
# Modul antrean: jeda berlipat, tugas mati, diulangi, kunci idempotensi
impor antrean
impor log
log.ambil_pencatat("antrean").atur_ambang(100)
kini = 0
fungsi jam_palsu() {
    kembalikan kini
}
fungsi tidur_palsu(n) {
    global kini
    kini += n
}
q = antrean.Antrean(":memory:", jam = jam_palsu)
p = antrean.Pekerja(q, tidur = tidur_palsu)
rusak = benar
p.tangani("surel", fungsi(t) {
    cetak(kini, "percobaan", t.percobaan, t.muatan)
    jika rusak { naikkan "layanan mati" }
}, ulang = 3, jeda_ulang = 10, jeda_maks = 25)
id = q.masukkan("surel", {"pesanan": 17}, kunci = "surel-17")
cetak("id sama:", q.masukkan("surel", {"pesanan": 17}, kunci = "surel-17") == id)
p.jalankan(henti_bila = fungsi() { kembalikan panjang(q.tugas_mati()) == 1 })
cetak(q.lihat(id)["status"], q.lihat(id)["galat"])
rusak = salah
cetak("diulangi:", q.ulangi(id))
p.kerjakan_satu()
cetak(q.statistik())
```

Jalankan `indk ATR-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
id sama: benar
0 percobaan 1 {"pesanan": 17}
10 percobaan 2 {"pesanan": 17}
30 percobaan 3 {"pesanan": 17}
55 percobaan 4 {"pesanan": 17}
mati layanan mati
diulangi: benar
55 percobaan 1 {"pesanan": 17}
{"surel": {"menunggu": 0, "berjalan": 0, "selesai": 1, "mati": 0, "telat": 0}}
```

Selesai seketika: jam hanya maju lewat `tidur_palsu`. Jeda 10, 20, lalu 25 (dibatasi `jeda_maks`).

#### ATR-02 — Modul `antrean`: tugas dari proses yang mati di tengah kerja diambil lagi

Berkas `ATR-02.idk`:

```indonesiaku
# Modul antrean: tugas dari proses yang mati di tengah kerja diambil lagi
impor antrean
impor proses
jalur = "atr02.db"
jika panjang(argumen) > 0 {
    p = antrean.Pekerja(antrean.Antrean(jalur), sewa = 2)
    p.tangani("a", fungsi(t) { keluar(9) })     # mati sebelum melapor
    p.jalankan()
}
jika ada_berkas(jalur) { hapus_berkas(jalur) }
q = antrean.Antrean(jalur)
q.masukkan("a", "penting")
cetak("pekerja 1 keluar dengan kode", proses.jalankan([jalur_indk(), "ATR-02.idk", "anak"]).kode_keluar)
cetak("status", q.lihat(1)["status"])
p = antrean.Pekerja(q)
p.tangani("a", fungsi(t) {
    cetak("pekerja 2: percobaan", t.percobaan, t.muatan)
    p.berhenti()
})
p.jalankan()
cetak("status", q.lihat(1)["status"])
q.tutup()
hapus_berkas(jalur)
```

Jalankan `indk ATR-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
pekerja 1 keluar dengan kode 9
status berjalan
pekerja 2: percobaan 2 penting
status selesai
```

Perlu sekitar 2–4 detik: pekerja kedua menunggu sewa pekerja pertama habis. Berkas harus bernama persis `ATR-02.idk` dan dijalankan dari direktorinya; `atr02.db` dihapus di akhir.

### ASN — Tugas kooperatif (Fase 20)

#### ASN-01 — Modul `asinkron`: kelompok, galat pertama, batas waktu, pembatalan (sejak 1.10.0)

Berkas `ASN-01.idk`:

```indonesiaku
# Modul asinkron: kelompok, galat pertama, batas waktu, pembatalan
impor asinkron
dari asinkron impor GalatBatasWaktu, GalatDibatalkan

fungsi kerja(nama, giliran) {
    kembalikan fungsi() {
        coba {
            untuk i dalam rentang(giliran) { henti(0) }
            cetak("selesai", nama)
            kembalikan nama + "!"
        } akhirnya { cetak("bersih", nama) }
    }
}

cetak(asinkron.jalankan(fungsi() {
    kembalikan asinkron.kelompok(fungsi(k) {
        a = k.mulai(kerja("çay", 2))
        b = k.mulai(kerja("☕", 0))
        kembalikan [a.tunggu(), b.tunggu()]
    })
}))

asinkron.jalankan(fungsi() {
    coba {
        asinkron.kelompok(fungsi(k) {
            k.mulai(kerja("lambat", 1000000))
            k.mulai(fungsi() { henti(0); naikkan GalatNilai("gagal") })
        })
    } kecuali GalatNilai sebagai e { cetak("tertangkap:", e.pesan) }
    coba {
        asinkron.batas_waktu(0.05, fungsi() { henti(30) })
    } kecuali GalatBatasWaktu sebagai e { cetak(e.pesan) }
    coba {
        coba { naikkan GalatDibatalkan("x") } kecuali Galat { cetak("SALAH") }
    } kecuali GalatDibatalkan { cetak("bukan turunan Galat") }
})
```

Jalankan `indk ASN-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
selesai ☕
bersih ☕
selesai çay
bersih çay
["çay!", "☕!"]
bersih lambat
tertangkap: gagal
batas_waktu() melewati batas 0.05 detik
bukan turunan Galat
```

#### ASN-02 — Klien lambat tidak menahan klien lain (soket di satu proses) (sejak 1.10.0)

Berkas `ASN-02.idk`:

```indonesiaku
# Klien lambat menyambung lebih dulu tetapi tidak menahan klien cepat
impor asinkron

server = kosong
port = 18700
selagi server == kosong {
    coba { server = soket_dengar(port) } kecuali GalatOS { port += 1 }
}

fungsi layani(s) {
    kembalikan fungsi() {
        soket_tulis(s, "halo " + soket_baca(s))
        soket_tutup(s)
    }
}
fungsi klien(nama, jeda) {
    kembalikan fungsi() {
        s = soket_sambung("127.0.0.1", port)
        henti(jeda)
        soket_tulis(s, nama)
        balasan = soket_baca(s)
        soket_tutup(s)
        cetak(balasan)
    }
}
asinkron.jalankan(fungsi() {
    asinkron.kelompok(fungsi(k) {
        k.mulai(klien("lambat", 1))
        k.mulai(klien("cepat", 0.2))
        untuk i dalam rentang(2) { k.mulai(layani(soket_terima(server))) }
    })
})
soket_tutup(server)
```

Jalankan `indk ASN-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
halo cepat
halo lambat
```

Perlu sekitar 1 detik. Port 127.0.0.1 mulai 18700 dipakai; bila terpakai, port berikutnya dicoba.

#### ASN-03 — Server web serentak: klien diam, dan penutupan yang rapi (sejak 1.10.0)

Berkas `ASN-03.idk`:

```indonesiaku
# app.jalankan(serentak=): klien diam tidak menahan, dan penutupan yang rapi
impor "pustaka/teks.idk"
impor web
impor asinkron

app = web.Aplikasi()
app.rute("GET", "/hai/:nama", fungsi(req) {
    henti(0.05)
    kembalikan web.teks(200, "hai " + req["params"]["nama"])
})
app.rute("GET", "/matikan", fungsi(req) {
    app.berhenti()
    kembalikan web.teks(200, "sampai jumpa ☕")
})

fungsi sambung() {
    untuk i dalam rentang(300) {
        coba { kembalikan soket_sambung("127.0.0.1", 18720) } kecuali GalatOS { henti(0.01) }
    }
}
fungsi minta(jalur) {
    s = sambung()
    soket_tulis(s, f"GET {jalur} HTTP/1.1\r\nHost: x\r\n\r\n")
    balasan = ""
    potongan = soket_baca(s)
    selagi potongan != "" {
        balasan += potongan
        potongan = soket_baca(s)
    }
    soket_tutup(s)
    kembalikan teks_pisah(balasan, "\r\n\r\n")[1]
}

asinkron.jalankan(fungsi() {
    asinkron.kelompok(fungsi(k) {
        server = k.mulai(fungsi() {
            kembalikan app.jalankan(18720, catat = salah, serentak = 10)
        })
        diam = sambung()
        t = [k.mulai(fungsi() { kembalikan minta("/hai/dunia") }) untuk i dalam rentang(3)]
        cetak([x.tunggu() untuk x dalam t])
        cetak(minta("/matikan"))
        cetak("klien diam diputus:", soket_baca(diam) == "")
        soket_tutup(diam)
        cetak("dilayani:", server.tunggu())
    })
})
```

Jalankan `indk ASN-03.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
["hai dunia", "hai dunia", "hai dunia"]
sampai jumpa ☕
klien diam diputus: benar
dilayani: 5
```

Perlu sekitar 5 detik: klien yang diam diputus 5 detik sesudah `berhenti()`. Memakai port 127.0.0.1:18720.

#### ASN-04 — Satu koneksi database hanya untuk satu tugas (sejak 1.10.0)

Berkas `ASN-04.idk`:

```indonesiaku
# Satu koneksi database hanya boleh dipakai satu tugas pada satu waktu.
# Servernya tiruan: "PONG" baru dikirim setelah 0,3 detik.
impor asinkron
impor redis

asinkron.jalankan(fungsi() {
    asinkron.kelompok(fungsi(k) {
        dengar = soket_dengar(18721)
        k.mulai(fungsi() {
            s = soket_terima(dengar)
            coba {
                selagi soket_baca(s) != "" {
                    henti(0.3)
                    soket_tulis(s, "+PONG\r\n")
                }
            } kecuali GalatOS { lewati }
        })
        r = redis.sambung({"port": 18721})
        a = k.mulai(fungsi() { kembalikan r.ping() })
        henti(0.1)
        coba { r.ping() } kecuali e { cetak(e.pesan) }
        cetak("tugas pertama:", a.tunggu())
        cetak("bergantian:", r.ping())
        coba {
            asinkron.batas_waktu(0.1, fungsi() { r.ping() })
        } kecuali e { cetak("batas waktu, koneksi hidup:", r.hidup()) }
    })
})
```

Jalankan `indk ASN-04.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
koneksi Redis sedang dipakai tugas lain; buka satu koneksi untuk tiap tugas
tugas pertama: benar
bergantian: benar
batas waktu, koneksi hidup: salah
```

Memakai port 127.0.0.1:18721.

#### ASN-05 — Transaksi SQLite hanya untuk tugas yang membukanya (sejak 1.10.0)

Berkas `ASN-05.idk`:

```indonesiaku
# Transaksi SQLite milik tugas yang membukanya; tugas lain ditolak.
impor asinkron

d = db_buka(":memory:")
db_eksekusi(d, "CREATE TABLE t (isi TEXT)")
fungsi tulis(teks) { db_eksekusi(d, "INSERT INTO t VALUES (?)", [teks]) }

asinkron.jalankan(fungsi() {
    asinkron.kelompok(fungsi(k) {
        k.mulai(fungsi() {
            db_mulai(d)
            tulis("pemilik")
            henti(0.2)
            db_batal(d)
        })
        henti(0.05)
        coba { tulis("tamu") } kecuali GalatNilai sebagai e { cetak(e.pesan) }
        coba { db_batal(d) } kecuali GalatNilai { cetak("tamu tidak bisa membatalkannya") }
    })
    tulis("sesudahnya")
    cetak(db_ambil_semua(d, "SELECT isi FROM t"))
    asinkron.kelompok(fungsi(k) { k.mulai(fungsi() { db_mulai(d); tulis("hilang") }) })
    coba { tulis("tamu") } kecuali GalatNilai sebagai e { cetak(e.pesan) }
    cetak(db_ambil_semua(d, "SELECT isi FROM t"))
})
```

Jalankan `indk ASN-05.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
db: handle sedang dipakai transaksi tugas lain; buka satu handle untuk tiap tugas
tamu tidak bisa membatalkannya
[{"isi": "sesudahnya"}]
db: transaksi dibatalkan karena tugasnya selesai tanpa menutupnya
[{"isi": "sesudahnya"}]
```

#### ASN-06 — Satu `surel.Klien` hanya untuk satu tugas (sejak 1.10.0)

Berkas `ASN-06.idk`:

```indonesiaku
# Satu surel.Klien hanya untuk satu tugas pada satu waktu. Servernya tiruan.
impor asinkron
impor surel

fungsi layani(dengar) {
    s = soket_terima(dengar)
    coba {
        soket_tulis(s, "220 tiruan\r\n")
        selagi benar {
            b = soket_baca(s)
            jika b == "" { hentikan }
            henti(0.05)
            soket_tulis(s, "354 lanjut\r\n" jika b == "DATA\r\n" selain "250 ok\r\n")
        }
    } kecuali GalatOS { lewati } akhirnya { soket_tutup(s) }
}
fungsi kirim(klien, ke) {
    coba {
        kembalikan klien.kirim(surel.Pesan("toko@contoh.id", ke, "Halo", teks="Isi"))["diterima"]
    } kecuali surel_gagal { kembalikan surel_gagal.pesan }
}
asinkron.jalankan(fungsi() {
    asinkron.kelompok(fungsi(k) {
        dengar = soket_dengar(18722)
        k.mulai(fungsi() { layani(dengar); layani(dengar) })
        klien = surel.Klien("127.0.0.1", port = 18722, keamanan = "tanpa")
        a = k.mulai(fungsi() { kembalikan kirim(klien, "ana@contoh.id") })
        henti(0.02)
        cetak(kirim(klien, "budi@contoh.id"))
        cetak(a.tunggu())
        cetak(kirim(klien, "budi@contoh.id"))
    })
})
```

Jalankan `indk ASN-06.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
Klien surel sedang dipakai tugas lain; buat satu Klien untuk tiap tugas
["ana@contoh.id"]
["budi@contoh.id"]
```

Memakai port 127.0.0.1:18722.

#### ASN-07 — Satu `mqtt.Klien` hanya untuk satu tugas (sejak 1.10.0)

Berkas `ASN-07.idk`:

```indonesiaku
# Satu mqtt.Klien hanya untuk satu tugas pada satu waktu. Brokernya tiruan.
impor asinkron
impor mqtt

fungsi broker(dengar) {
    s = soket_terima(dengar)
    coba {
        soket_baca_bita(s)
        soket_tulis(s, [32, 2, 0, 0])
        henti(0.1)
        soket_tulis(s, [48, 7, 0, 1, 116] + [104, 97, 108, 111])     # topik "t", isi "halo"
        selagi benar {
            b = soket_baca_bita(s)
            jika b == [] { hentikan }
            jika b[0] == 192 { soket_tulis(s, [208, 0]) }
        }
    } kecuali GalatOS { lewati } akhirnya { soket_tutup(s) }
}
asinkron.jalankan(fungsi() {
    asinkron.kelompok(fungsi(k) {
        dengar = soket_dengar(18723)
        k.mulai(fungsi() { broker(dengar) })
        klien = mqtt.sambung({"port": 18723, "batas_waktu": 2})
        a = k.mulai(fungsi() { kembalikan klien.terima(2).teks() })
        henti(0.02)
        coba { klien.ping() } kecuali Galat sebagai e { cetak(e.pesan) }
        cetak(a.tunggu(), klien.hidup())
        cetak(klien.ping())
        klien.tutup()
    })
})
```

Jalankan `indk ASN-07.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
klien MQTT sedang dipakai tugas lain; buat satu klien untuk tiap tugas
halo benar
benar
```

Memakai port 127.0.0.1:18723.

#### ASN-08 — Satu `ftp.Klien` hanya untuk satu tugas (sejak 1.10.0)

Berkas `ASN-08.idk`:

```indonesiaku
# Satu ftp.Klien hanya untuk satu tugas pada satu waktu. Servernya tiruan.
impor asinkron
impor ftp

fungsi server(dengar) {
    s = soket_terima(dengar)
    coba {
        soket_tulis(s, "220 tiruan\r\n")
        selagi benar {
            b = soket_baca(s)
            jika b == "" { hentikan }
            henti(0.05)
            kode = {"USER": "230 masuk", "SIZE": "213 42", "OPTS": "200 ok", "TYPE": "200 ok", "QUIT": "221 dadah"}
            soket_tulis(s, kode[b[:4]] + "\r\n")
        }
    } kecuali GalatOS { lewati } akhirnya { soket_tutup(s) }
}
asinkron.jalankan(fungsi() {
    asinkron.kelompok(fungsi(k) {
        dengar = soket_dengar(18724)
        k.mulai(fungsi() { server(dengar) })
        klien = ftp.Klien("127.0.0.1", port = 18724, keamanan = "polos")
        klien.sambung()
        a = k.mulai(fungsi() { kembalikan klien.ukuran("laporan.csv") })
        henti(0.02)
        coba { klien.ukuran("lain.csv") } kecuali Galat sebagai e { cetak(e.pesan) }
        cetak(a.tunggu(), klien.ukuran("laporan.csv"))
        klien.tutup()
    })
})
```

Jalankan `indk ASN-08.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
klien FTP sedang dipakai tugas lain; buat satu Klien untuk tiap tugas
42 42
```

stderr yang diharapkan:

```text
PERINGATAN: FTP polos ke 127.0.0.1: sandi dan isi berkas bisa dibaca siapa pun di jaringan
```

Memakai port 127.0.0.1:18724.

#### ASN-09 — Menunggu kunci SQLite tidak menahan tugas lain (sejak 1.10.0)

Berkas `ASN-09.idk`:

```indonesiaku
# db_batas_tunggu() di dalam tugas tidak menahan tugas lain.
impor asinkron

J = "asn09_uji.db"
asinkron.jalankan(fungsi() {
    a = db_buka(J)
    b = db_buka(J)
    db_batas_tunggu(b, 10000)
    db_eksekusi(a, "CREATE TABLE t (isi TEXT)")
    asinkron.kelompok(fungsi(k) {
        k.mulai(fungsi() {
            db_eksekusi(a, "BEGIN IMMEDIATE")
            db_eksekusi(a, "INSERT INTO t VALUES ('a')")
            henti(0.3)
            coba { db_tutup(b); cetak("b tidak sedang bertransaksi: boleh ditutup") } akhirnya { db_komit(a) }
        })
        henti(0.05)
        c = db_buka(J)
        db_batas_tunggu(c, 10000)
        db_eksekusi(c, "INSERT INTO t VALUES ('c')")      # menunggu komit di atas
        coba { db_eksekusi(b, "SELECT 1") } kecuali GalatNilai sebagai e { cetak(e.pesan) }
        db_tutup(c)
    })
    cetak(db_ambil_semua(a, "SELECT isi FROM t"))
    db_mulai(a)
    asinkron.kelompok(fungsi(k) {
        k.mulai(fungsi() { coba { db_tutup(a) } kecuali GalatNilai sebagai e { cetak(e.pesan) } })
    })
    db_komit(a)
    db_tutup(a)
})
hapus_berkas(J)
```

Jalankan `indk ASN-09.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
b tidak sedang bertransaksi: boleh ditutup
db: handle sudah ditutup
[{"isi": "a"}, {"isi": "c"}]
db: handle sedang dipakai transaksi tugas lain; buka satu handle untuk tiap tugas
```


### WEB — Aplikasi web (validasi aplikasi nyata)

#### WEB-01 — Badan request biner dan non-ASCII, badan rusak dijawab 400

Berkas `WEB-01.idk`:

```indonesiaku
# Badan request biner dan non-ASCII sampai utuh; badan rusak dijawab 400
impor web
impor bita
app = web.Aplikasi()
app.rute("POST", "/unggah", fungsi(req) {
    b = req["berkas"]["foto"]
    cetak(req["form"]["ket"], b["nama_berkas"], bita.ke_heksa(bita.ke_bita(b["isi"])))
    kembalikan web.tambah_header(web.teks(201, "ok"), "X-Uji", "ya")
})
app.rute("POST", "/form", fungsi(req) {
    kembalikan web.teks(200, req["form"]["nama"])
})
fungsi kirim(jalan, tipe, badan, panjang_badan = kosong) {
    n = panjang_byte(badan) jika panjang_badan adalah kosong selain panjang_badan
    cetak(repr(app.tangani("POST " + jalan + " HTTP/1.1\r\nContent-Type: " + tipe
        + "\r\nContent-Length: " + ke_teks(n) + "\r\n\r\n" + badan)))
}
bita.tulis_berkas("awal.png", [137, 80, 78, 71, 13, 10, 26, 10, 255, 0])
png = baca_semua("awal.png")
hapus_berkas("awal.png")
mp = "multipart/form-data; boundary=B"
awal = "--B\r\nContent-Disposition: form-data; name=\"ket\"\r\n\r\nKopi ☕\r\n--B\r\nContent-Disposition: form-data; name=\"foto\"; filename=\"a;b.png\"\r\n\r\n" + png
kirim("/unggah", mp, awal + "\r\n--B--\r\n")
kirim("/unggah", mp, awal)
kirim("/form", "application/x-www-form-urlencoded", "nama=Jos%C3%A9+%E2%98%95")
kirim("/form", "application/x-www-form-urlencoded", "nama=Jo", 99)
```

Jalankan `indk WEB-01.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
Kopi ☕ a;b.png 89504e470d0a1a0aff00
"HTTP/1.1 201 Created\r\nContent-Type: text/plain; charset=utf-8\r\nContent-Length: 2\r\nConnection: close\r\nX-Uji: ya\r\n\r\nok"
"HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain; charset=utf-8\r\nContent-Length: 19\r\nConnection: close\r\n\r\nmultipart tidak sah"
"HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\nContent-Length: 9\r\nConnection: close\r\n\r\nJosé ☕"
"HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain; charset=utf-8\r\nContent-Length: 26\r\nConnection: close\r\n\r\nBadan permintaan terpotong"
```

Byte pertama PNG (`89`) sering hilang di versi lama, dan `é` pernah menjadi `Ã©`.

#### FTP-01 — Modul `ftp`: bawaan aman dan validasi (tanpa server)

Berkas `FTP-01.idk`:

```indonesiaku
# Bawaan FTPS dan aturan yang diperiksa sebelum koneksi dibuka
impor ftp
k = ftp.Klien("ftp.contoh.id", pengguna="toko", sandi="RAHASIA")
cetak(k.keamanan, k.port)
fungsi gagal(f) {
    coba { f() } kecuali Galat sebagai e { cetak(e.pesan) }
}
gagal(fungsi() { ftp.Klien("ftp.contoh.id", keamanan="ssl") })
gagal(fungsi() { ftp.Klien("ftp.contoh.id", pengguna="toko") })
gagal(fungsi() { k.daftar("/") })
cetak(adalah_instansi(ftp.GalatFtp("x"), GalatOS))
```

Jalankan `indk FTP-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
tls 21
Klien(): keamanan harus "tls" atau "polos"
Klien(): pengguna dan sandi harus diisi keduanya (variabel lingkungan belum disetel?)
klien FTP belum tersambung atau koneksinya sudah ditutup; panggil sambung()
benar
```

stderr kosong. Tidak butuh internet. Transfer, TLS, dan server yang rusak
diuji otomatis oleh `tests/ftp_server.sh`.

#### FTP-02 — Penyuntikan perintah FTP lewat jalur ditolak

Berkas `FTP-02.idk`:

```indonesiaku
# CRLF di jalur tidak boleh menjadi perintah DELE kedua
impor ftp
cetak("sebelum")
ftp.Klien("ftp.contoh.id").hapus("/a\r\nDELE /b")
cetak("tidak tercetak")
```

Jalankan `indk FTP-02.idk`. **Kode keluar: `70`.**

stdout yang diharapkan:

```text
sebelum
```

stderr yang diharapkan:

```text
hapus(): jalur di server tidak boleh kosong atau memuat karakter kontrol: "/a\r\nDELE /b"
[baris 84, kolom 116] dalam _jalur_jauh()
    … memuat karakter kontrol: {repr(nilai)}")
                                             ^
[baris 951, kolom 50] dalam hapus()
[baris 4, kolom 49] dalam skrip
```

Nomor baris pada jejak menunjuk `pustaka/ftp.idk`.

### YML — YAML (Fase 24)

#### YML-01 — Modul `yaml`: teks blok, tipe YAML 1.2, bolak-balik, bentuk berbahaya

Berkas `YML-01.idk`:

```indonesiaku
# Modul yaml: teks blok, tipe YAML 1.2, bolak-balik, bentuk berbahaya ditolak
impor yaml
dari yaml impor GalatYAML
d = yaml.urai(chr(65279) + "nama: Kafe ☕  # komentar\r\nbuka: 07:30\r\npajak: no\r\nmenu:\r\n- nama: \"\\u00e9\"\r\n  harga: 12500\r\n- {gula: true, ukuran: [1.5, 0xFF]}\r\ncatatan: |\r\n  satu\r\n    dua\r\n")
cetak(d)
cetak(yaml.ke_yaml(d))
cetak(yaml.urai(yaml.ke_yaml(d)) == d)
untuk s dalam ["a: &x [1]\nb: *x", "a: !!python/none x", "a: 1\na: 2", "sandi: \"rahasia", "a:\n\tb: 1", "telp: 0812", "- " * 5000] {
    coba {
        yaml.urai(s, "app.yaml")
    } kecuali GalatYAML sebagai e {
        cetak(e.pesan)
    }
}
```

Jalankan `indk YML-01.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
{"nama": "Kafe ☕", "buka": "07:30", "pajak": "no", "menu": [{"nama": "é", "harga": 12500}, {"gula": benar, "ukuran": [1.5, 255]}], "catatan": "satu\n  dua\n"}
nama: Kafe ☕
buka: "07:30"
pajak: "no"
menu:
  - nama: é
    harga: 12500
  - gula: true
    ukuran:
      - 1.5
      - 255
catatan: |
  satu
    dua

benar
app.yaml:1:4: anchor dan alias tidak didukung (beri kutip bila ini teks)
app.yaml:1:4: tag tidak didukung (beri kutip bila ini teks)
app.yaml:2:1: kunci 'a' ganda
app.yaml:1:8: teks tanpa kutip penutup
app.yaml:2:1: tab tidak boleh dipakai untuk indentasi
app.yaml:1:7: bilangan bulat berawalan nol ambigu (beri kutip bila ini teks)
app.yaml:1:201: kedalaman melebihi batas 100
```

BOM dan CRLF di masukan tidak mengubah hasil, `no` tetap teks, dan pesan galat tidak pernah mengutip nilai (`rahasia`).

#### YML-02 — `konfigurasi`: sumber `.yaml` (folder kerja harus bisa ditulisi)

Berkas `YML-02.idk`:

```indonesiaku
# konfigurasi.muat() dari .yaml: nilai bertipe, lingkungan menang, sandi disamarkan
impor konfigurasi
dari konfigurasi impor GalatKonfigurasi
tulis_semua("_yml02.yaml", "server:\r\n  port: 8080\r\n  tls: false\r\ndb:\r\n  sandi: s3cret\r\n")
k = konfigurasi.muat(berkas = "_yml02.yaml", awalan_lingkungan = "APP_", isi_lingkungan = {"APP_SERVER_PORT": "9000"}, skema = {"server.port": "bulat"})
cetak(k)
tulis_semua("_yml02.yaml", "server:\n  port: 1\n port: 2\n")
coba {
    konfigurasi.muat(berkas = "_yml02.yaml")
} kecuali GalatKonfigurasi sebagai e {
    cetak(e.pesan)
}
hapus_berkas("_yml02.yaml")
```

Jalankan `indk YML-02.idk`. **Kode keluar: `0`.**

stdout yang diharapkan:

```text
Konfigurasi({"server.port": 9000, "server.tls": salah, "db.sandi": "***"})
_yml02.yaml:3: indentasi tidak cocok dengan kunci sebelumnya
```

Sandi tampil `***`, dan berkas `_yml02.yaml` terhapus sesudahnya.

### ALR — Baca/tulis biner bertahap (Fase 23)

#### ALR-01 — Modul `aliran`: salin per potongan sambil di-hash, posisi, UTF-8 terpotong (folder kerja harus bisa ditulisi)

Berkas `ALR-01.idk`:

```indonesiaku
# Modul aliran: salin per potongan sambil di-hash, posisi, UTF-8 terpotong
impor aliran
impor kripto
variabel h = kripto.Sha256()
dengan aliran.buka("alr01_é.bin", "t") sebagai f {
    f.tulis(daftar(rentang(256)))
    f.tulis("é☕")
}
dengan aliran.buka("alr01_é.bin") sebagai masuk {
    dengan aliran.buka("alr01_salin.bin", "t") sebagai keluaran {
        untuk p dalam masuk.potongan(100) {
            h.perbarui(p)
            cetak(keluaran.tulis(p), keluaran.posisi())
        }
    }
}
cetak(h.heksa())
dengan aliran.buka("alr01_salin.bin") sebagai f {
    cetak(f.pindah(-5, "akhir"), f.baca_teks(1), f.baca_teks(1), f.baca())
    cetak(f.pindah(254), f.baca(3))
    f.pindah(200)
    coba {
        f.baca_teks()
    } kecuali GalatNilai sebagai e {
        cetak(e.pesan)
    }
}
hapus_berkas("alr01_é.bin")
hapus_berkas("alr01_salin.bin")
```

Jalankan `indk ALR-01.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
100 100
100 200
61 261
64cc74e3337a53df31bcd4baf5d6261a70242a68dfb70f29fa7b85a0a24fefef
256 é ☕ []
254 [254, 255, 195]
aliran.baca_teks(): isi bukan UTF-8 yang sah
```

Yang diperiksa: nama berkas non-ASCII, semua bita `0..255` termasuk NUL disalin utuh (hash sama dengan `hashlib.sha256` Python), posisi dari akhir dan awal, `baca_teks(1)` melengkapi karakter yang terpotong, dan bita bukan UTF-8 ditolak sebagai galat, bukan dibaca keliru.

#### ALR-02 — Modul `aliran`: batas panjang baris, aliran tertutup; bilangan big/little endian (folder kerja harus bisa ditulisi)

Berkas `ALR-02.idk`:

```indonesiaku
# Modul aliran: baris, batas panjang, aliran tertutup; bilangan biner
impor aliran
impor bita
dengan aliran.buka("alr02.txt", "t") sebagai f {
    f.tulis("satu\r\n\ndua ☕\n" + "x" * 50)
}
variabel f = aliran.buka("alr02.txt")
coba {
    untuk b dalam f.baris(20) {
        cetak(repr(b))
    }
} kecuali GalatNilai sebagai e {
    cetak(e.pesan)
}
f.tutup()
f.tutup()
coba {
    f.baca()
} kecuali GalatNilai sebagai e {
    cetak(e.pesan)
}
coba {
    aliran.buka("tidak_ada.bin")
} kecuali GalatOS sebagai e {
    cetak(e.pesan)
}
hapus_berkas("alr02.txt")
cetak(bita.paket_bulat(1000, 4), bita.paket_bulat(1000, 4, "kecil"))
cetak(bita.urai_bulat([255, 24]), bita.urai_bulat([255, 24], bertanda = benar))
```

Jalankan `indk ALR-02.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
"satu"
""
"dua ☕"
aliran.baca_baris(): baris melebihi batas 20 bita
aliran.baca(): aliran sudah ditutup
aliran.buka(): 'tidak_ada.bin' tidak ada
[0, 0, 3, 232] [232, 3, 0, 0]
65304 -232
```

Yang diperiksa: `\r\n` dan baris kosong, baris yang melebihi batas ditolak, `tutup()` aman diulang, membaca aliran tertutup adalah galat, alasan `tidak ada` sama di semua OS, dan urutan bita bilangan.

#### WEB-02 — Pemeriksaan parameter `app.jalankan()`

Berkas `WEB-02.idk`:

```indonesiaku
# Parameter app.jalankan() diperiksa sebelum port dibuka
impor web
app = web.Aplikasi()
untuk mulai dalam [
    fungsi() { app.jalankan("delapan") },
    fungsi() { app.jalankan(8080, batas_waktu = -1) },
    fungsi() { app.jalankan(8080, tenggat = -1) },
] {
    coba { mulai() } kecuali web_galat { cetak(web_galat) }
}
```

Jalankan `indk WEB-02.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
port harus angka
batas_waktu tidak boleh negatif
tenggat tidak boleh negatif
```

`tenggat` membatasi lama membaca satu permintaan utuh. Perilakunya di jaringan
diuji OTO-20.

#### WEB-03 — Sesi dan catatan percobaan masuk terbatas

Berkas `WEB-03.idk`:

```indonesiaku
# Banjir pengunjung tidak menumbuhkan memori dan tidak mengeluarkan pengguna
impor web
toko = web.TokoSesi(3600, 20)
masuk = toko.buat({"pengguna": "ani"})
untuk i dalam rentang(200) { toko.buat({}) }
cetak("sesi:", panjang(toko.data) <= 20, toko.ambil(masuk))
batas = web.PembatasPercobaan(3, 300, 20)
untuk i dalam rentang(3) { batas.gagal("ani") }
untuk i dalam rentang(200) { batas.gagal("nama" + ke_teks(i)) }
cetak("catatan:", panjang(batas.catatan) <= 20, batas.terkunci("ani"), batas.terkunci("nama1"))
```

Jalankan `indk WEB-03.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
sesi: benar {"pengguna": "ani"}
catatan: benar benar salah
```

Sesi yang berisi dan kuncian yang berlaku harus bertahan.

#### WEB-04 — Token CSRF diganti saat sesi diputar

Berkas `WEB-04.idk`:

```indonesiaku
# putar() mengganti ID dan token CSRF, isi sesi yang lain tetap pindah
impor web
toko = web.TokoSesi()
sid = toko.buat({"pengguna": "ani"})
token = web.token_csrf(toko, sid)
baru = toko.putar(sid)
cetak(baru != sid, web.token_csrf(toko, baru) != token)
cetak(toko.ambil(baru)["pengguna"], toko.ambil(sid))
```

Jalankan `indk WEB-04.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
benar benar
ani kosong
```

Di versi lama nilai kedua baris pertama `salah`.

### MQT — Klien MQTT (Fase 25)

#### MQT-01 — Modul `mqtt`: paket per bita, batas ukuran, aturan sandi (tanpa broker)

Berkas `MQT-01.idk`:

```indonesiaku
# Modul mqtt tanpa broker: paket per bita, batas ukuran, dan aturan sandi
impor mqtt
dari mqtt impor GalatMqtt
paket = mqtt._enkode_terbit("rumah/☕", [0, 128, 255], 1, salah, 7, salah)
cetak(paket)
p = mqtt.Pengurai(100)
untuk b dalam paket {
    p.isi([b])
    hasil = p.ambil()
    jika hasil != kosong {
        pesan = mqtt._urai_terbit(hasil[1], hasil[2])
        cetak(pesan.topik, pesan.isi, pesan.qos)
    }
}
p.isi([48, 255, 255, 255, 127])
coba {
    p.ambil()
} kecuali GalatMqtt sebagai e {
    cetak("ditolak:", e.pesan)
}
untuk konf dalam [{"password": "x"},
                  {"host": "192.0.2.1", "tls": salah, "pengguna": "u", "sandi": "RAHASIA"},
                  {"wasiat": {"topik": "w", "qos": 2}}] {
    coba {
        mqtt.sambung(konf)
    } kecuali GalatNilai sebagai e {
        cetak(e.pesan)
    }
}
```

Jalankan `indk MQT-01.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
[50, 16, 0, 9, 114, 117, 109, 97, 104, 47, 226, 152, 149, 0, 7, 0, 128, 255]
rumah/☕ [0, 128, 255] 1
ditolak: paket MQTT melebihi batas 100 bita
mqtt.sambung(): konfigurasi tidak dikenal: password
mqtt.sambung(): sandi tidak dikirim tanpa TLS ke host bukan lokal; nyalakan tls, atau setel sandi_tanpa_tls: benar bila disengaja
mqtt: QoS 2 tidak didukung; pakai 0 atau 1
```

Yang diperiksa: topik non-ASCII dan isi berisi NUL serta bita di atas 0x7F utuh, paket raksasa ditolak dari kepalanya, salah ketik konfigurasi ditolak, sandi tidak dikirim tanpa TLS ke host bukan lokal (tidak ada koneksi yang dibuka), dan QoS 2 ditolak. Perilaku terhadap broker diuji `tests/mqtt_broker.sh` (OTO-33).

### LOK — Lokalisasi (Fase 24)

#### LOK-01 — Modul `lokalisasi`: angka, uang, dan tanggal `id-ID`/`en-US`

Berkas `LOK-01.idk`:

```indonesiaku
# Modul lokalisasi: hasil tidak bergantung pada locale OS
impor lokalisasi
impor tanggal_waktu
w = tanggal_waktu.dari_iso("2024-03-05T00:07:09+07:00")
untuk l dalam ["id-ID", "en-US"] {
    cetak(lokalisasi.format_angka(-1234567.891, l), lokalisasi.format_persen("0.125", l, desimal = 1))
    cetak(repr(lokalisasi.format_uang(15000, "IDR", l)), lokalisasi.format_uang("-1234.5", "USD", l), lokalisasi.format_uang(1500, "JPY", l))
    cetak(lokalisasi.format_tanggal_jam(w, l, "lengkap"))
    cetak(lokalisasi.format_tanggal(w, l, "pendek"), lokalisasi.format_jam(w, l, "sedang"))
}
cetak(lokalisasi.format_uang("2.345", "USD", "en-US"), lokalisasi.format_uang("2.345", "USD", "en-US", pembulatan = "genap"))
untuk f dalam [fungsi() { lokalisasi.format_angka(1, "en-GB") }, fungsi() { lokalisasi.format_uang(19.99, "USD", "en-US") }] {
    coba {
        f()
    } kecuali e {
        cetak(e.pesan)
    }
}
```

Jalankan `indk LOK-01.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
-1.234.567,891 12,5%
"Rp 15.000" -US$1.234,50 JP¥1.500
Selasa, 05 Maret 2024 pukul 00.07
05/03/24 00.07.09
-1,234,567.891 12.5%
"IDR 15,000" -$1,234.50 ¥1,500
Tuesday, March 5, 2024 at 12:07 AM
3/5/24 12:07:09 AM
$2.35 $2.34
locale tidak dikenal: "en-GB"; yang tersedia: en-US, id-ID
jumlah uang harus bulat (satuan terkecil) atau teks desimal seperti "19.99", bukan desimal
```

Yang diperiksa: hasil sama walau bahasa sistem operasi bukan Indonesia atau Inggris, dua aturan pembulatan, dan uang bertipe desimal ditolak. `Rp`/`IDR` dan angkanya dipisah spasi tak-putus U+00A0, bukan spasi biasa.

#### LOK-02 — Katalog pesan: cadangan, jamak 0/1/banyak, parameter

Berkas `LOK-02.idk`:

```indonesiaku
# Katalog pesan: cadangan bahasa, bentuk jamak, parameter adalah data
impor lokalisasi
k = lokalisasi.Katalog({
    "id": {"salam": "Halo, {nama}!", "barang": "{n} barang", "menu": "Menu ☕"},
    "en": {"salam": "Hello, {nama}!", "barang": {"satu": "{n} item", "lain": "{n} items"}}
}, "id")
untuk l dalam ["id-ID", "en-US", "fr-FR"] {
    cetak(k.pesan("salam", l, {"nama": "{nama} <b>"}), k.pesan("menu", l))
    cetak(k.jamak("barang", 0, l), "|", k.jamak("barang", 1, l), "|", k.jamak("barang", 1200, l))
}
untuk f dalam [fungsi() { k.pesan("salam", "en") }, fungsi() { k.pesan("tak_ada", "en") }] {
    coba {
        f()
    } kecuali e {
        cetak(e.pesan)
    }
}
cetak(k.periksa())
```

Jalankan `indk LOK-02.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
Halo, {nama} <b>! Menu ☕
0 barang | 1 barang | 1.200 barang
Hello, {nama} <b>! Menu ☕
0 items | 1 item | 1,200 items
Halo, {nama} <b>! Menu ☕
0 barang | 1 barang | 1.200 barang
en.salam: parameter "nama" tidak diberikan
pesan "tak_ada" tidak ada untuk "en" maupun bahasa bawaan "id"
["en.menu: belum diterjemahkan"]
```

Yang diperiksa: `fr-FR` jatuh ke bahasa bawaan dengan tata bahasanya, isi parameter tidak diurai ulang, dan parameter atau kunci yang hilang adalah galat.

### ZON — Zona waktu (Fase 19)

#### ZON-01 — Modul `zona_waktu`: DST, jam ambigu dan terlewat, sebelum 1970 dan sesudah 2037

Berkas `ZON-01.idk`:

```indonesiaku
# Zona waktu IANA: DST, jam ambigu dan terlewat, nama berbahaya
impor tanggal_waktu
impor zona_waktu
fungsi z(nama) { kembalikan zona_waktu.zona(nama, "bawaan") }
variabel w = tanggal_waktu.dari_iso("2026-07-01T12:00:00Z")
untuk nama dalam ["Asia/Jakarta", "Asia/Makassar", "Asia/Jayapura", "America/New_York", "Europe/London", "Australia/Lord_Howe"] {
    cetak(nama, z(nama).ubah(w), z(nama).singkatan(w))
}
variabel ny = z("America/New_York")
cetak(ny.buat(2026, 11, 1, 1, 30), ny.buat(2026, 11, 1, 1, 30, lipatan = 1))
cetak(ny.buat(2026, 3, 8, 2, 30), ny.status(tanggal_waktu.buat(2026, 3, 8, 2, 30)))
cetak(z("Asia/Jakarta").buat(1900, 1, 1), ny.buat(2050, 7, 1), ny.buat(1960, 7, 1))
untuk nama dalam ["../etc/passwd", "asia/jakarta", "Mars/Olympus"] {
    coba {
        zona_waktu.zona(nama)
    } kecuali e {
        cetak(e.pesan)
    }
}
```

Jalankan `indk ZON-01.idk`. **Kode keluar: `0`.** stderr kosong.

stdout yang diharapkan:

```text
Asia/Jakarta 2026-07-01T19:00:00+07:00 WIB
Asia/Makassar 2026-07-01T20:00:00+08:00 WITA
Asia/Jayapura 2026-07-01T21:00:00+09:00 WIT
America/New_York 2026-07-01T08:00:00-04:00 EDT
Europe/London 2026-07-01T13:00:00+01:00 BST
Australia/Lord_Howe 2026-07-01T22:30:00+10:30 +1030
2026-11-01T01:30:00-04:00 2026-11-01T01:30:00-05:00
2026-03-08T03:30:00-04:00 tidak_ada
1900-01-01T00:00:00+07:07:12 2050-07-01T00:00:00-04:00 1960-07-01T00:00:00-04:00
nama zona waktu tidak sah: "../etc/passwd"
zona waktu tidak dikenal: "asia/jakarta" (maksudnya "Asia/Jakarta"?)
zona waktu tidak dikenal: "Mars/Olympus"
```

Yang diperiksa: data bawaan ikut terpasang di paket dan sama di semua OS, DST di kedua belahan bumi (Lord Howe bergeser 30 menit), kedua arti jam ambigu, jam yang tidak ada digeser maju, dan nama zona tidak bisa menjadi jalur berkas.

<!-- BERSAMA:AKHIR -->

## 5. Suite otomatis dari tag rilis

Suite golden repo dijalankan terhadap **biner terpasang**, bukan hasil
build: ambil berkas uji dari tag rilis, salin `indk.exe` terpasang ke
akarnya, lalu jalankan runner Windows.

```powershell
git clone https://github.com/teguh02/Indonesiaku-Lang.git
cd Indonesiaku-Lang
git archive v1.4.0 examples tests pustaka website/panduan -o $env:TEMP\uji.tar
mkdir $env:TEMP\uji-v140; tar -xf $env:TEMP\uji.tar -C $env:TEMP\uji-v140
Copy-Item 'C:\Program Files\Indonesiaku\indk.exe' $env:TEMP\uji-v140\
powershell -ExecutionPolicy Bypass -File $env:TEMP\uji-v140\tests\test_all.ps1
powershell -ExecutionPolicy Bypass -File $env:TEMP\uji-v140\tests\test_todo_cli.ps1
powershell -ExecutionPolicy Bypass -File $env:TEMP\uji-v140\tests\test_todo_server.ps1
```

Skrip `.sh` dijalankan dari Git Bash di folder yang sama, setelah
`cp indk.exe indk`: `test_lint.sh`, `test_uji.sh`, `test_format.sh`,
`test_panduan.sh`, `test_klien_http.sh`, `web_router_server.sh`,
`web_badan_server.sh`, `http_pengalihan_server.sh`, `web_kuki_sesi.sh`, `web_csrf.sh`, `web_auth.sh`, `web_cors.sh`, `keamanan_app.sh`.

| ID | Suite | Hasil yang diharapkan |
|---|---|---|
| OTO-01 | `test_all.ps1` (golden + `tests/galat` + lokasi impor) | `TOTAL: N/N PASSED` |
| OTO-02 | `test_todo_cli.ps1` | `== ALL TODO CLI TESTS PASSED ==` |
| OTO-03 | `test_todo_server.ps1` (Winsock, server REST) | `== ALL TODO SERVER TESTS PASSED ==` |
| OTO-04 | `test_lint.sh`, `test_uji.sh`, `test_format.sh` | `LINTER: 5/5`, `UJI: 2/2`, `FORMAT: 7/7 lulus` |
| OTO-05 | `test_panduan.sh` (semua contoh kode di panduan) | `N/N dijalankan bersih` |
| OTO-06 | `test_klien_http.sh` (klien `http_ambil` melawan server Indonesiaku) | `ok   http_ambil GET/POST/404 (termasuk badan UTF-8)` |
| OTO-07 | `web_router_server.sh` | `ok   pustaka/web.idk melayani HTTP sungguhan` |
| OTO-08 | `web_badan_server.sh` | Semua baris `ok` |
| OTO-09 | `http_pengalihan_server.sh` | Tanpa `GAGAL` |
| OTO-10 | `web_kuki_sesi.sh` | Semua baris `ok`, termasuk `nilai berbahaya ter-encode` dan `Content-Length byte` |
| OTO-11 | `web_csrf.sh` | Semua baris `ok`, terutama `serangan CSRF ditolak` (403) dan `token sesi lain ditolak` |
| OTO-12 | `web_auth.sh` | Semua baris `ok`, termasuk `budi ditolak /admin` (403), `tanpa sesi -> 401` dan `terkunci -> 429` |
| OTO-13 | `web_cors.sh` | `SEMUA LULUS` — CORS hanya untuk asal terdaftar, preflight 204, X-Forwarded-For hanya dari proxy tepercaya |
| OTO-14 | `keamanan_app.sh` | Semua baris `ok` — `ID sesi diputar saat login`, `muatan XSS ter-escape`, `lama jawaban sama untuk nama asing`, `budi hapus catatan admin -> 403`, `sandi benar saat terkunci -> 429` |
| OTO-15 | `test_paket.sh` (atau `tests\test_paket.ps1` di PowerShell) | `PAKET: semua lulus` — git lokal dengan tag, kunci menahan tag yang bergeser, pasang ulang byte-identik, pasang tanpa jaringan dari cache, checksum rusak ditolak, transitif, konflik, dan penolakan url/nama |
| OTO-16 | `administrasi_mahasiswa.sh` | `administrasi_mahasiswa.sh: SEMUA LULUS` — aplikasi SSR lengkap: masuk, peran, CRUD, cari, unggah, serta uji negatif keamanannya |
| OTO-17 | `web_statis_server.sh` | `Semua tes statis web lulus.` — berkas statis, traversal, dan tautan keluar akar |
| OTO-18 | `api_perpustakaan.sh` | `api_perpustakaan.sh: SEMUA LULUS` — REST API lengkap: token, peran, CRUD, halaman, konflik, dua server atas satu basis data, serta uji negatif keamanannya. Baris `beban` hanya laporan |
| OTO-19 | `test_buat.sh` (atau `tests\test_buat.ps1` di PowerShell) | `BUAT: semua lulus` lalu `BUAT: server lulus` — hasil `indk buat` untuk tiga jenis dijalankan, diuji, diperiksa, dan dipasang ke proyek lain; nama berbahaya, penimpaan, dan pembajakan modul ditolak |
| OTO-20 | `web_jalankan_server.sh` | `gelung server: 16 lulus, 0 gagal` — batas waktu, tenggat baca, galat per koneksi, dan berhenti anggun |
| OTO-30 | `zona_waktu.sh` (butuh `python3` 3.9 ke atas) | `zona_waktu: ... kasus sama dengan Python, 598 zona, ...` lalu `ok   zona_waktu sama dengan zoneinfo Python` |
| OTO-36 | `python3 tests/rantai_pasok.py` (Windows: `python`) | kode keluar 0, baris terakhir `OK` — kode vendor, pin action, atau paket rilis yang dirusak semuanya ditolak; tidak butuh `indk` |
| OTO-37 | Unduh semua berkas rilis ke satu folder, lalu jalankan pemeriksaan checksum untuk OS ini dari `02_INSTALASI.md` §Memeriksa keaslian unduhan; ulangi sesudah menambah satu byte ke salah satu paket | semua `OK` (Windows: `True`) dan kode keluar 0; sesudah diubah `FAILED` (Windows: `False`) |
| OTO-38 | Rilis mulai 1.9.0: `gh attestation verify <paket> --repo teguh02/Indonesiaku-Lang --signer-workflow teguh02/Indonesiaku-Lang/.github/workflows/release.yml` untuk setiap paket di `SHA256SUMS.txt`; ulangi dengan paket yang ditambah satu byte | kode keluar 0 untuk paket asli, bukan 0 untuk yang diubah. Jalankan satu per satu; pemeriksaan paralel bisa gagal menyiapkan verifikator |
| OTO-33 | `mqtt_broker.sh` (butuh `python3` dan `openssl`) | `ok   mqtt terhadap broker tiruan lokal` — terbit/langgan QoS 0 dan 1, paket rusak, broker diam, sambung ulang, pesan ganda, TLS, `--sandbox` |
| OTO-40 | `lokalisasi_cldr.sh` | `LOKALISASI: 6146 kasus sama dengan CLDR 47.0, ICU ...` — format `id-ID`/`en-US` melawan `Intl` di Node. Tanpa Node: `LEWAT` |
| OTO-41 | `indk uji examples/uji_web_dwibahasa.idk` | `7/7 uji lulus` — aplikasi web dua bahasa lewat `uji_http`, termasuk escaping nama |
| OTO-43 | `lengkapi_shell.sh` (sejak 1.9.0) | `lengkapi_shell.sh: SEMUA LULUS` — skrip autocomplete `cli` dijalankan di Bash, zsh, fish, dan PowerShell yang terpasang. Shell yang tidak ada ditulis `LEWAT`: catat sebagai belum terbukti, bukan lulus |
| OTO-44 | `indk uji examples/administrasi_mahasiswa/uji_aplikasi.idk` (sejak 1.9.0) | `4/4 uji lulus` — masuk ber-CSRF, unggah dan unduh PNG identik, snapshot halaman, dan peran, tanpa port dan tanpa berkas basis data |
| OTO-45 | `indk uji tests/uji/uji_http_pulih.idk` (sejak 1.9.0) | `3/4 uji lulus`, kode keluar 1 — satu tes **sengaja** gagal di dalam peniru; tiga berikutnya membuktikan jam, SMTP, dan basis data asli sudah kembali |
| OTO-47 | `otomasi_server.sh` | `otomasi_server.sh: SEMUA LULUS` — aplikasi cadangan: pulih sama persis, retensi, wadah/catatan/kunci rusak, `kill -9`, dua proses, disk penuh atau tidak bisa ditulis, FTPS dan HTTPS lokal yang putus. Di luar Linux satu baris `LEWAT disk penuh sungguhan` memang diharapkan |
| OTO-50 | `abi.sh`, `embedding.sh` | `FAILED=0` pada keduanya. Butuh kode sumber dan kompiler C (dan C++), karena menguji `libindk.a`, bukan biner rilis: simbol dan tata letak publik, host lama API 1.0, host C++, penolakan panggilan bersarang, dan setiap blok C di `09_EMBEDDING.md` |
| OTO-51 | `asinkron_acak.sh` (sejak 1.10.0) | `asinkron_acak.sh: SEMUA LULUS (60 benih)` — modul `asinkron` dengan urutan giliran dikocok |
| OTO-52 | `web_serentak_server.sh` (sejak 1.10.0) | `web_serentak_server: N lulus, 0 gagal` — `app.jalankan(serentak=)`: 1000 koneksi, penutupan, dan (Linux) kebocoran. `N` berbeda per OS |

## 6. Uji khusus Windows

| ID | Kasus | Cara | Hasil yang diharapkan |
|---|---|---|---|
| WIN-01 | Installer memasang berkas dan `PATH` | Jalankan installer, buka terminal baru, `Get-Command indk` | `C:\Program Files\Indonesiaku\indk.exe`, `pustaka\` di sebelahnya |
| WIN-02 | Biner portabel `indk-windows.zip` | Ekstrak ke folder mana saja, jalankan `.\indk.exe -v` dan CLI-14 | Versi tercetak; impor pustaka bekerja |
| WIN-03 | Checksum unduhan | `Get-FileHash` dibandingkan dengan `SHA256SUMS.txt` | Sama persis |
| WIN-04 | `cmd.exe` dan PowerShell | `indk -v` di keduanya; `echo %ERRORLEVEL%` / `$LASTEXITCODE` setelah CLI-03 | Versi tercetak; kode keluar 74 terbaca |
| WIN-05 | Sumber berakhiran baris CRLF | Simpan SIN-03 dengan CRLF (Notepad), dan teks tiga-kutip yang memuat baris baru | Keluaran sama dengan versi LF; tidak ada `\r` yang bocor ke teks |
| WIN-06 | Jalur dengan spasi | `indk "folder spasi\a b.idk"` | Skrip berjalan |
| WIN-07 | Jalur non-ASCII yang ada di code page ANSI | `indk José\s.idk` | Skrip berjalan |
| WIN-08 | Jalur non-ASCII di luar code page ANSI | `indk 日本\s.idk`, `indk "naïve ☕\s.idk"` | Skrip berjalan |
| WIN-09 | Nama berkas non-ASCII yang ditulis program | `tulis_semua("keluaran_☕.txt", "x")`, lalu lihat di Explorer | Berkas bernama `keluaran_☕.txt` |
| WIN-10 | Sumber UTF-8 dengan BOM (Notepad lama, "UTF-8 with BOM" di VS Code) | Berkas berisi BOM + `cetak("bom")` | `bom` tercetak, seperti Python |
| WIN-11 | Keluaran non-ASCII di konsol | Jalankan SIN-03 langsung di jendela PowerShell/cmd (bukan pipa) | Baris terakhir `2 ☕ GARUDA` terbaca benar |
| WIN-12 | Masukan non-ASCII dari PowerShell 5.1 | `'Andrés' \| indk skrip.idk` dengan `input()` | `panjang(x)` = 6 dan teks utuh |
| WIN-13 | Soket Winsock di localhost | OTO-03, OTO-06 | Lulus |
| WIN-14 | Proses anak | PUS-05 (`proses.jalankan([jalur_indk(), "-v"])`) | `0 benar` |
| WIN-15 | Uninstall | Jalankan `unins000.exe` | Folder dan entri `PATH` hilang; terminal baru tidak mengenali `indk` |
| WIN-16 | SmartScreen / Defender | Unduh dan jalankan installer dari peramban | Peringatan (jika ada) dicatat; tidak ada deteksi malware |
| WIN-17 | Berkas yang dikunci proses lain (T-W9) | Di PowerShell: `$fs = [IO.File]::Open("kunci.txt", 'Open', 'ReadWrite', 'None')`, lalu `indk` menjalankan `cetak(ada_berkas("kunci.txt"))`; tutup dengan `$fs.Close()` | `benar` (sama dengan `jalur.ada`) |
| WIN-18 | Jalur lebih dari 260 karakter (T-W10) | Jalankan `tests\test_jalur_panjang.ps1` dari folder hasil ekstrak, atau buat folder bersarang > 260 karakter lalu `indk` menjalankan `buat_direktori`, `tulis_semua`, `baca_semua`, `isi_direktori`, `hapus_berkas` di dalamnya | Semua berhasil. Catat nilai `LongPathsEnabled` mesin uji (`HKLM\SYSTEM\CurrentControlSet\Control\FileSystem`) di hasil |
| WIN-19 | Kode dipipakan dari PowerShell 5.1 ke REPL dengan BOM (T-W12) | Di Windows PowerShell 5.1: `$OutputEncoding = [Text.Encoding]::UTF8`, lalu `'x = 21', 'cetak(x * 2)' \| indk` | `42` tercetak, tanpa `Karakter tidak dikenal` |
| WIN-20 | Ikon pemasang dan pintasan | Lihat ikon berkas `Indonesiaku-Setup-<versi>.exe` di Explorer, ikon pojok kanan atas jendela wizard, ikon pintasan Start Menu, dan ikon entri "Indonesiaku" di Apps & features | Semuanya memakai logo `idk` persegi (latar gelap, teks `idk`, garis merah-putih). Bukan ikon kardus bawaan Inno Setup |
| WIN-21 | Argumen ke berkas `.bat`/`.cmd` (T-W6) | Jalankan `tests\test_proses_batch.ps1` dari folder hasil ekstrak, dengan `indk.exe` rilis di akarnya | `PROSES BATCH: semua lulus`; tidak ada berkas penanda `terbobol.txt` |
| WIN-22 | Modul `berkas`: junction dan jalur non-ASCII (Fase 17) | Jalankan `tests\test_berkas_windows.ps1` dari folder hasil ekstrak, dengan `indk.exe` rilis di akarnya | `berkas Windows: lulus`; isi target junction tidak terhapus |
| WIN-26 | `jaringan.unduh` ke tujuan ber-backslash | Git Bash: `bash tests/unduh_server.sh` dengan `indk` rilis di akar repo. Skenario "jalur OS" memakai tujuan seperti `C:\Users\…\w.bin` | `ok   jaringan.unduh() terhadap server lokal` |
| WIN-23 | Modul `surel` terhadap server SMTP lokal (Fase 21) | Git Bash: `bash tests/surel_server.sh` dengan `indk` rilis di akar repo (butuh `python3` dan `openssl`) | `ok   surel terhadap server SMTP lokal` |
| WIN-24 | Klien TLS 1.3 dan 1.2 di paket rilis (T-W14) | Di Git Bash, dari folder hasil ekstrak dengan `indk.exe` rilis di akarnya: `bash tests/tls_lokal.sh` | `tls_lokal: 4 lulus, 0 gagal` |
| WIN-25 | Modul `ftp` terhadap server FTP/FTPS lokal (Fase 17) | Git Bash: `bash tests/ftp_server.sh` dengan `indk` rilis di akar repo (butuh `python3` dan `openssl`) | `ok   ftp terhadap server FTP/FTPS lokal` |
| WIN-27 | Modul `aliran`: berkas 200 MB dengan memori kecil (Fase 23) | Git Bash: `MB=200 bash tests/aliran_besar.sh` dengan `indk` rilis di akar repo (butuh 400 MB ruang disk); amati memori puncak `indk.exe` di Task Manager | `ok   aliran: berkas besar dengan memori kecil`; memori puncak di bawah 50 MB |

## 7. Hasil uji terakhir — `1.6.2`, 2026-11-11

Diuji di Windows asli dari baris perintah, terhadap paket rilis hasil unduhan
(`releases/tag/v1.6.2`), bukan hasil build. Skrip uji dan rencana uji diambil
dari tag `v1.6.2` (commit `99932dc`). Hasil di bawah tidak disalin dari CI.
Fokus putaran ini: memastikan perbaikan T-W13, T-W6, T-W7, dan T-W11 benar-benar
sampai di paket yang diunduh pengguna.

| | |
|---|---|
| `Indonesiaku-Setup-1.6.2.exe` | SHA-256 `8aa9f866d8d74a13d89bd4327fea3037b939319c4549fb43aeeb4f56298b559e` — cocok dengan `SHA256SUMS.txt` |
| `indk-windows.zip` | SHA-256 `2dc75303e5dd4e74d20b678e97f3015952203f14cc22db9ab2c461dab347db16` — cocok dengan `SHA256SUMS.txt` |
| SHA-256 `indk.exe` | `5d7c0f25a0985b2cd55ce379e21ab6c4cf46b9e473f9f5f7baaf7bf128cda375` — sama untuk hasil installer, isi zip, dan setelah pasang ulang (WIN-15) |
| Mesin | Windows 11 Home 10.0.26300, AMD64; Windows PowerShell 5.1.26100; Git Bash 2.51 (curl 8.15); Python 3.14; `LongPathsEnabled = 1`; Defender *real-time protection* aktif |
| Prosedur | Setiap pemanggilan `indk` dibungkus batas waktu; exit 124 dihitung gagal (tidak terjadi). `\r` disaring sebelum membandingkan; stdout, stderr, dan kode keluar dibandingkan terpisah. PowerShell 7 tidak terpasang, sehingga semua uji PowerShell memakai 5.1 |

### Ringkasan per bagian

| Bagian | Hasil |
|---|---|
| Jalur pemasangan | ✅ Installer: di tab terminal baru `Get-Command indk` → `C:\Program Files\Indonesiaku\indk.exe`, `indk -v` → `1.6.2`. Zip portabel: `.\indk.exe -v` → `1.6.2`. Keduanya berhasil `impor json` dan `impor web` dari folder tanpa `pustaka\` |
| 3. CLI (CLI-01–CLI-14) | ✅ 14/14; CLI-13 menjawab `Versi terbaru   : v1.6.2` / `Versi Anda sudah yang terbaru.` |
| 4. Katalog bahasa (31 kasus) | ✅ 31/31, termasuk SSR-TPL-01/02. Diekstrak otomatis dari bagian 4, dibandingkan per byte |
| 5. Suite otomatis (OTO-01–OTO-14) | ✅ 14/14 |
| 6. Khusus Windows (WIN-01–WIN-21) | ✅ 19 · ⚠️ 2 (WIN-12, WIN-16) |
| Perbaikan rilis ini | ✅ T-W13, T-W6, T-W7, T-W11 terbukti tidak kambuh di paket rilis |
| Temuan baru | Tidak ada |

### Rincian

| ID | Status | Catatan |
|---|---|---|
| CLI-01 … CLI-14 | ✅ | Semua keluaran dan kode keluar sesuai tabel bagian 3 (CLI-03 kode 74, CLI-07 kode 70, CLI-08 kode 3, CLI-09 kode 64, CLI-10/CLI-11/CLI-12 kode 1 lalu 0) |
| SIN-01 … SSR-TPL-02 (31 kasus) | ✅ | stdout, stderr, dan kode keluar sama dengan katalog; GAL-02 kode 70, GAL-03 kode 65 |
| OTO-01 | ✅ | `TOTAL: 291/291 PASSED`, termasuk `PROSES BATCH: semua lulus` dan `SEMUA UJI ASET PEMASANG LULUS` |
| OTO-02, OTO-03 | ✅ | `== ALL TODO CLI TESTS PASSED ==`, `== ALL TODO SERVER TESTS PASSED ==` |
| OTO-04 | ✅ | `LINTER: 6/6`, `UJI: 2/2`, `FORMAT: 8/8` (bytecode identik 208/208) |
| OTO-05 | ✅ | `panduan: 207/207 dijalankan bersih, 40 ditandai takjalan` |
| OTO-06 … OTO-09 | ✅ | `http_ambil GET/POST/404`; `web_router_server` 10 `ok`; `web_badan_server` 8 `ok`; `http_ambil() mengikuti pengalihan` |
| OTO-10 … OTO-14 | ✅ | `web_kuki_sesi` 11 `ok`, `web_csrf` 10 `ok`, `web_auth` 13 `ok`, `web_cors` 13 `ok`, `keamanan_app` 25 `ok` — semuanya "semua lulus" |
| WIN-01 … WIN-03 | ✅ | Lihat ringkasan; kedua hash cocok sebelum memasang |
| WIN-04 | ✅ | `cmd.exe`: `%ERRORLEVEL%` 0 lalu 74. PowerShell: `$LASTEXITCODE` 74 |
| WIN-05 … WIN-10 | ✅ | CRLF identik dengan LF; jalur spasi, `José`, `日本`, `naïve ☕`, `C:\uji\テスト\halo.idk` berjalan; nama berkas `keluaran_☕.txt` benar; berkas ber-BOM berjalan |
| WIN-11 | ✅ | Jendela PowerShell sungguhan, code page 437 dan 65001: `2 ☕ GARUDA` |
| WIN-12 | ⚠️ | T-W4, perilaku PowerShell 5.1: `us-ascii` → `6 [65, 110, 100, 114, 63, 115]`; dengan UTF-8 tanpa BOM → `6 [65, 110, 100, 114, 233, 115]` |
| WIN-13, WIN-14 | ✅ | OTO-03, OTO-06; PUS-05 `0 benar` |
| WIN-15 | ✅ | **T-W13 tidak kambuh.** Setelah `unins000.exe /SILENT` (kode 0): folder, Start Menu, dan entri Apps & features hilang; entri `Path` HKLM `C:\Program Files\Indonesiaku` **ikut hilang**; shell baru: `indk tidak dikenali`; `Path` HKLM sama persis dengan nilai sebelum uninstall dikurangi entri itu; enam entri lawas `(x86)\Indonesiaku\bin` tidak disentuh. Pasang ulang kode 0, `1.6.2`, SHA-256 sama |
| WIN-16 | ⚠️ | Defender (`MpCmdRun -Scan -ScanType 3`, signature 1.463.233.0): installer, zip, dan `indk.exe` → `found no threats`. SmartScreen ⬜ belum diuji (aset diunduh dengan `gh`, bukan peramban) |
| WIN-17 | ✅ | `ada_berkas` dan `jalur.ada` pada berkas terkunci → `benar benar` |
| WIN-18 | ✅ | Jalur relatif 7 × 60 karakter, absolut > 400 karakter: `benar benar isi panjang ["berkas.txt"]`, lalu `salah` setelah dihapus |
| WIN-19 | ✅ | `> > 42`, kode 0 |
| WIN-20 | ✅ | Ikon installer, pintasan REPL, pintasan uninstall, dan `DisplayIcon` Apps & features: logo `idk`. Ikon pojok jendela wizard ⬜ tidak teramati (`/SILENT`) |
| WIN-21 | ✅ | **T-W6 tidak kambuh.** `tests\test_proses_batch.ps1` dengan `indk.exe` rilis: 11/11 `ok`, `tidak ada perintah yang lolos ke cmd.exe` |

### Status temuan di `1.6.2`

| Kode | Status | Bukti |
|---|---|---|
| T-W13 | ✅ tidak kambuh | WIN-15 |
| T-W6 | ✅ tidak kambuh | WIN-21; argumen ber-`"` ke `.bat` kini `GalatNilai` |
| T-W7 | ✅ tidak kambuh | `soket_dengar` kedua → `kedua gagal: soket_dengar() gagal bind ke port 18977`; golden `soket_port_eksklusif` cocok |
| T-W11 | ✅ tidak kambuh | `jam()` selama `henti(0.5)` → `0.0`; golden `jam_waktu_cpu` cocok |
| T-W8 | ✅ tidak kambuh | 32 dan 40 `fungsi` bersarang → `ok`; 2500 kurung → galat bersih kode 65 |
| T-W1, T-W2, T-W3, T-W5, T-W9, T-W10, T-W12 | ✅ tidak kambuh | WIN-08 … WIN-11, WIN-17 … WIN-19 |
| T-W4 | ⚠️ masih ada | Perilaku PowerShell 5.1 (WIN-12) |

### Hasil sebelumnya — `1.6.1`, 2026-11-11

Diuji di Windows asli dari baris perintah, terhadap paket rilis hasil
unduhan, bukan hasil build. Hasil di bawah tidak disalin dari CI atau
`LINUX.md`. Skrip uji dan rencana uji diambil dari tag `v1.6.1` (commit
`5ada5e5`). Sebagian pengujian dikerjakan oleh tiga agen AI yang berjalan di
mesin yang sama:
- satu agen menyelesaikan dan memeriksa bagian 5;
- satu agen mengulang bagian 3, 4, dan 6 secara independen tanpa melihat
  hasil pertama;
- satu agen menjalankan WIN-15.

Hasil silang itu sama dengan hasil pertama.

| | |
|---|---|
| Aset | Diunduh dari `releases/tag/v1.6.1` dengan `gh release download` |
| `Indonesiaku-Setup-1.6.1.exe` | SHA-256 `252b923cc11086690b704efa2a593db34c9f24df98bdbf01d2827eb43dcddada` — cocok dengan `SHA256SUMS.txt` |
| `indk-windows.zip` | SHA-256 `5160d76aef78afedbd83231c55c562f15ef56afaa0ca8b419be79de12298aded` — cocok dengan `SHA256SUMS.txt` |
| SHA-256 `indk.exe` | `9dbeb8d301facaf43ff203f9d287d5ca8d29eebf34a4dc517ad029aa3f38cb52` — sama persis untuk hasil installer, isi zip, dan setelah pasang ulang (WIN-15) |
| Mesin | Windows 11 Home 10.0.26300, AMD64; Windows PowerShell 5.1.26100; Git Bash 2.51 (curl 8.15); Python 3.14 untuk menjalankan kasus dengan `CreateProcessW`; `LongPathsEnabled = 1` |
| Prosedur | Setiap pemanggilan `indk` dibungkus batas waktu (`timeout 30` atau `subprocess` 60 s). Exit 124 dan *timeout* dihitung gagal; tidak ada yang terjadi. `\r` disaring sebelum membandingkan. stdout, stderr, dan kode keluar dibandingkan terpisah. PowerShell 7 tidak terpasang, sehingga semua uji PowerShell memakai 5.1 |

#### Jalur pemasangan

| Jalur | Hasil |
|---|---|
| (a) Installer | ✅ `/SILENT`, kode keluar 0. Di **tab terminal baru** `Get-Command indk` menunjuk `C:\Program Files\Indonesiaku\indk.exe`, dan `indk -v` mencetak `1.6.1`. Hasilnya sama di shell dengan `PATH` yang dibaca ulang dari registri. `pustaka\` (27 modul) ada di sebelah `indk.exe`. Dari folder kerja tanpa `pustaka\`, `impor json` dan `impor web` → `{"a":[1,"dua"]} [1, 2]` / `objek ok`, kode 0 |
| (b) Zip portabel | ✅ Diekstrak ke folder polos (`indk-windows\`: `indk.exe`, `pustaka\`, `examples\`, `README.md`, `CHANGELOG.md`, `LICENSE`, `SPESIFIKASI.md`). `.\indk.exe -v` → `1.6.1`, kode 0. Impor `json` dan `web` dari folder lain memberi keluaran yang sama |

#### Ringkasan per bagian

| Bagian | Hasil |
|---|---|
| 3. CLI (CLI-01–CLI-14) | ✅ 14/14 (juga 14/14 pada uji silang) |
| 4. Katalog bahasa (31 kasus) | ✅ 31/31 — diekstrak otomatis dari bagian 4, dibandingkan per byte. Uji silang mengulang 14 kasus, semuanya cocok |
| 5. Suite otomatis (OTO-01–OTO-14) | ✅ 14/14, termasuk OTO-08 dan OTO-09 yang ⚠️ di 1.6.0-rc.1 |
| 6. Khusus Windows (WIN-01–WIN-20) | ✅ 17 · ❌ 1 (WIN-15) · ⚠️ 2 (WIN-12, WIN-16) |
| Temuan baru | **T-W13** — uninstaller meninggalkan entri `PATH` |

#### Rincian

| ID | Status | Catatan |
|---|---|---|
| CLI-01 | ✅ | `1.6.1`, kode 0 |
| CLI-02 | ✅ | `Indonesiaku 1.6.1` lalu `Penggunaan: indk [--sandbox] [path] [argumen...]`; opsi `--dis`, `--periksa-pembaruan`; perintah `periksa`, `uji`, `rapikan` (juga `profil`, `awakutu`), kode 0 |
| CLI-03 | ✅ | stderr `Tidak dapat membuka file "tidak_ada.idk".`, kode 74 |
| CLI-04 | ✅ | `3 ["satu", "dua tiga", "3"]` |
| CLI-05 | ✅ | `Nama? Umur? Halo Budi, tahun depan 17` (stdin lewat pipa Git Bash) |
| CLI-06 | ✅ | `> > 42` lalu `> `, kode 0 saat stdin habis |
| CLI-07 | ✅ | stderr diawali `lingkungan() tidak diizinkan dalam mode --sandbox`, kode 70 |
| CLI-08 | ✅ | Tanpa keluaran, kode 3 |
| CLI-09 | ✅ | `== <skrip utama> ==` dan `0000    2 OP_CONSTANT         1 'Budi'`, kode 0; `indk --dis` → `Penggunaan: indk --dis <skrip.idk>`, kode 64 |
| CLI-10 | ✅ | `lint.idk:3  variabel lokal 'sementara' tidak pernah dipakai`, `1 temuan` (keduanya di stderr), kode 1 |
| CLI-11 | ✅ | `  GAGAL  uji_gagal: 2 + 2 bukan 5`, `  LULUS  uji_tambah`, `1/2 uji lulus`, kode 1 |
| CLI-12 | ✅ | `rp.idk belum rapi` (kode 1) → `--tulis` (kode 0) → `fungsi f(a, b) {` / `    kembalikan a + b` / `}` → `--periksa` kode 0 |
| CLI-13 | ✅ | `Versi terpasang : 1.6.1`, `Versi terbaru   : v1.6.1`, `Versi Anda sudah yang terbaru.`, kode 0 |
| CLI-14 | ✅ | `aaa [1]` dari folder tanpa `pustaka\` |
| SIN-01 … SSR-TPL-02 (31 kasus) | ✅ | Semua stdout, stderr, dan kode keluar sama dengan katalog. GAL-02 kode 70 dan GAL-03 kode 65 sesuai. Berkas pendukung `paket_saya/hitung.idk` dan lima templat `tampilan/*.html` dibuat dari dokumen. SSR-TPL-01 dan SSR-TPL-02 (escaping, penolakan `{{ keluar() }}`, pewarisan blok, blok bawaan, siklus sertakan) cocok per byte |
| OTO-01 | ✅ | `TOTAL: 288/288 PASSED`, `SEMUA UJI ASET PEMASANG LULUS`, nol merah pada percobaan pertama (*flake* `(exit=)` kosong tidak muncul) |
| OTO-02 | ✅ | `== ALL TODO CLI TESTS PASSED ==` |
| OTO-03 | ✅ | `== ALL TODO SERVER TESTS PASSED ==` |
| OTO-04 | ✅ | `LINTER: 6/6 lulus`, `UJI: 2/2 lulus`, `FORMAT: 8/8 lulus` (bytecode identik 206/206). Linter kini punya 6 kasus, bukan 5 seperti di tabel bagian 5 |
| OTO-05 | ✅ | `panduan: 207/207 dijalankan bersih, 40 ditandai takjalan` |
| OTO-06 | ✅ | `ok   http_ambil GET/POST/404 (termasuk badan UTF-8)` |
| OTO-07 | ✅ | 10 `ok` + `ok   pustaka/web.idk melayani HTTP sungguhan` |
| OTO-08 | ✅ | 8 `ok`, termasuk `ok   badan UTF-8 tidak menggantung`; `ok   parsing badan bekerja terhadap curl sungguhan` |
| OTO-09 | ✅ | `ok   http_ambil() mengikuti pengalihan` |
| OTO-10 | ✅ | 11 `ok`, `web_kuki_sesi: semua lulus` |
| OTO-11 | ✅ | 10 `ok`, termasuk `ok   serangan CSRF ditolak`; `web_csrf: semua lulus` |
| OTO-12 | ✅ | 13 `ok`, termasuk `ok   budi ditolak /admin` dan `ok   terkunci -> 429`; `web_auth: semua lulus` |
| OTO-13 | ✅ | 13 `ok`, `web_cors.sh: SEMUA LULUS` |
| OTO-14 | ✅ | 25 `ok`, termasuk `ok   ID sesi diputar saat login` dan `ok   muatan XSS ter-escape`; `keamanan_app.sh: SEMUA LULUS` |
| WIN-01 | ✅ | Lihat "Jalur pemasangan" (a) |
| WIN-02 | ✅ | Lihat "Jalur pemasangan" (b) |
| WIN-03 | ✅ | Kedua hash cocok dengan `SHA256SUMS.txt` sebelum memasang |
| WIN-04 | ✅ | `cmd.exe`: `1.6.1`, `%ERRORLEVEL%` 0 lalu 74 setelah CLI-03. PowerShell: `$LASTEXITCODE` 74 |
| WIN-05 | ✅ | SIN-03 versi CRLF identik byte dengan versi LF. Tiga-kutip CRLF `"""a<CRLF>b"""` → `3 [97, 10, 98]` |
| WIN-06 | ✅ | `indk "folder spasi\a b.idk"` berjalan |
| WIN-07 | ✅ | `indk José\s.idk` berjalan |
| WIN-08 | ✅ | `日本\s.idk`, `naïve ☕\s.idk`, `C:\uji\テスト\halo.idk` (absolut dan relatif) berjalan, kode 0. Impor modul di folder `日本\` berhasil. Argumen `"é" "日本" "😀"` utuh: `[233]`, `[26085, 26412]`, `[128512]` |
| WIN-09 | ✅ | `keluaran_☕.txt` dan `dir_テスト` tercipta dengan nama benar di disk (diperiksa lewat daftar direktori, Explorer tidak dibuka) |
| WIN-10 | ✅ | Berkas ber-BOM dan tanpa BOM sama-sama mencetak `bom`; modul ber-BOM yang diimpor → `5` |
| WIN-11 | ✅ | Jendela PowerShell sungguhan: di code page 437 dan sesudah `chcp 65001`, baris terakhir `2 ☕ GARUDA`. Code page tidak diubah oleh `indk` |
| WIN-12 | ⚠️ | T-W4, perilaku PowerShell 5.1, sama seperti 1.6.0-rc.1. `$OutputEncoding` bawaan `us-ascii` → `6 [65, 110, 100, 114, 63, 115]` (`é` menjadi `?`). Dengan `[System.Text.UTF8Encoding]::new($false)` → `6 [65, 110, 100, 114, 233, 115]`, utuh |
| WIN-13 | ✅ | OTO-03, OTO-06 lulus |
| WIN-14 | ✅ | PUS-05: `0 benar` |
| WIN-15 | ❌ | **T-W13.** `unins000.exe /SILENT` kode 0, dan folder program, folder Start Menu, serta entri Apps & features (`{B7F1C4E2-…}_is1`) hilang. Di shell baru `Get-Command indk` gagal, karena foldernya sudah tidak ada. Tetapi entri `PATH` mesin `C:\Program Files\Indonesiaku` **tetap ada** setelah uninstall. Pasang ulang kode 0, `indk -v` → `1.6.1`, SHA-256 sama |
| WIN-16 | ⚠️ | Defender: `MpCmdRun -Scan -ScanType 3` pada installer, zip, dan `indk.exe` terpasang → `found no threats` (signature 1.463.233.0). **SmartScreen ⬜ belum diuji**: aset diunduh dengan `gh`, bukan peramban, dan dialog SmartScreen butuh klik manusia |
| WIN-17 | ✅ | Saat `kunci.txt` dikunci `[IO.File]::Open(..., 'None')`: `ada_berkas` dan `jalur.ada` → `benar benar` (T-W9 tidak kambuh) |
| WIN-18 | ✅ | `tests\test_jalur_panjang.ps1`: `JALUR PANJANG: semua berjalan`. Uji manual dengan biner terpasang: jalur relatif 7 × 60 karakter, absolut lebih dari 400 karakter → `buat_direktori`, `tulis_semua`, `ada_berkas`, `baca_semua`, `isi_direktori`, `hapus_berkas` berhasil (T-W10 tidak kambuh). `LongPathsEnabled = 1` |
| WIN-19 | ✅ | PowerShell 5.1.26100, `$OutputEncoding = [Text.Encoding]::UTF8`: `> > 42`, kode 0, tanpa `Karakter tidak dikenal` (T-W12 tidak kambuh) |
| WIN-20 | ✅ | Ikon `Indonesiaku-Setup-1.6.1.exe`, pintasan Start Menu `Indonesiaku (REPL)` (`indonesiaku.ico`), pintasan uninstall, dan `DisplayIcon` entri Apps & features semuanya logo `idk` persegi (latar gelap, teks `idk`, garis merah-putih), diperiksa dengan mengekstrak ikonnya. Ikon pojok jendela wizard ⬜ tidak teramati karena pemasangan memakai `/SILENT` |

#### Status temuan lama di `1.6.1`

| Kode | Status | Bukti |
|---|---|---|
| T-W1, T-W5 | ✅ tidak kambuh | WIN-08, WIN-09 |
| T-W2 | ✅ tidak kambuh | WIN-10 |
| T-W3 | ✅ tidak kambuh | WIN-11 |
| T-W4 | ⚠️ masih ada | Perilaku PowerShell 5.1, WIN-12 |
| T-W9 | ✅ tidak kambuh | WIN-17 |
| T-W10 | ✅ tidak kambuh | WIN-18 |
| T-W12 | ✅ tidak kambuh | WIN-19 |
| T-W6 | ❌ masih kambuh | Temuan keamanan; diuji ulang dengan biner 1.6.1 terpasang. Rincian tidak dicantumkan di sini. Perbaikan di #119 |
| T-W7 | ❌ masih kambuh | Temuan keamanan; diuji ulang dengan biner 1.6.1 terpasang. Rincian tidak dicantumkan di sini. Perbaikan di #121 |
| T-W8 | ✅ tidak kambuh | 31, 32, dan 40 `fungsi` bersarang → `ok`, kode 0; 2500 kurung bersarang → galat bersih `Sarang terlalu dalam (maksimum 200)`, kode 65, tanpa crash |
| T-W11 | ❌ masih kambuh | `j = jam()` / `henti(0.5)` / `cetak("jam", jam() - j)` → `jam 0.514`; seharusnya mendekati 0 karena `jam()` adalah waktu CPU. Perbaikan di #120 |

#### Temuan baru di `1.6.1`

| Kode | Tingkat | Temuan |
|---|---|---|
| T-W13 | Rendah | **Uninstaller meninggalkan entri `PATH` sistem `C:\Program Files\Indonesiaku`.** Folder, pintasan, dan entri Apps & features terhapus, tetapi nilai `Path` di `HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Environment` masih memuat folder yang sudah tidak ada. Penyebab di `packaging/windows/indonesiaku.iss` (tag `v1.6.1`): bagian `[Registry]` menambahkan `{olddata};{app}` (`Tasks: tambahpath`, `Check: BelumAdaDiPath`), tetapi tidak ada kode uninstall (`CurUninstallStepChanged`/`usUninstall`) yang membuangnya kembali. Flag `uninsdeletevalue` tidak cocok karena akan menghapus seluruh nilai `Path`. Dampaknya kecil: `indk` tidak ditemukan setelah uninstall, dan pemasangan ulang tidak menggandakan entri karena `BelumAdaDiPath`, tetapi `PATH` tetap kotor. Program pemicu: `unins000.exe /SILENT /SUPPRESSMSGBOXES /NORESTART`, lalu `[Environment]::GetEnvironmentVariable('Path','Machine')`. Keluaran sebenarnya: entri `C:\Program Files\Indonesiaku` masih ada. Diharapkan: entri itu hilang. Kode keluar uninstaller: 0 |

Catatan lingkungan (bukan temuan rilis ini): `PATH` mesin juga berisi enam
entri `C:\Program Files (x86)\Indonesiaku\bin`, dan `PATH` pengguna berisi
`C:\Program Files (x86)\Indonesiaku` dan `C:\Program Files\Indonesiaku`.
Semuanya peninggalan installer lawas, sudah ada sebelum pengujian ini, dan
tidak ditulis oleh installer 1.6.1 (yang hanya menulis ke HKLM).

#### Hasil sebelumnya — `1.6.0-rc.1`, 2026-11-08

Diuji di Windows asli dari baris perintah. Hasil di bawah tidak disalin dari
CI. Skrip uji dan rencana uji diambil dari tag `v1.6.0-rc.1` (commit
`fb0ffc2`), sama dengan biner yang diuji.

| | |
|---|---|
| Aset | Diunduh dari URL tag eksplisit `releases/tag/v1.6.0-rc.1` (prarilis; `latest` masih `v1.5.0`) |
| `Indonesiaku-Setup-1.6.0-rc.1.exe` | SHA-256 `8c9e216889212d23bf2f1932f7dc8894fa6b0d1266e829cc5a81c7009ec26860` — cocok dengan `SHA256SUMS.txt` |
| `indk-windows.zip` | SHA-256 `c8747b098a04d1753b4c4cf981e47b9cf10a86f4ba7b248e783b4220c55ac645` — cocok dengan `SHA256SUMS.txt` |
| SHA-256 `indk.exe` | `ffd1903545730c37fe394651500ad519c2f75f28643e31617b99ef117a299c80` — sama persis untuk hasil installer dan isi zip |
| Mesin | Windows 11 Home 10.0.26300, AMD64; Windows PowerShell 5.1.26100; Git Bash 2.51 (curl 8.15); Python 3.14 untuk menjalankan kasus dengan `CreateProcessW` |
| Penyimpangan prosedur | PowerShell 7 tidak terpasang di mesin ini. Perintah dijalankan dengan Windows PowerShell 5.1. Masukan non-ASCII dikirim lewat pipa Git Bash atau `subprocess`, bukan pipa PowerShell 5.1, supaya T-W4 (perilaku PowerShell 5.1) tidak tercampur. WIN-12 tetap diuji dengan PowerShell 5.1 secara sengaja |

##### Jalur pemasangan

| Jalur | Hasil |
|---|---|
| (a) Installer | ✅ Terpasang di `C:\Program Files\Indonesiaku` (`/SILENT`, kode keluar 0). Di shell dengan `PATH` yang dibaca ulang dari registri, `Get-Command indk` menunjuk `C:\Program Files\Indonesiaku\indk.exe` dan `indk -v` mencetak `1.6.0-rc.1`. `pustaka\` (27 modul, termasuk `json.idk` dan `web.idk`) terpasang di sebelah `indk.exe`. Dari folder kerja tanpa `pustaka\`, `impor json` dan `impor web` berhasil: `{"a":[1,"dua"]} [1, 2]` / `objek ok`, kode 0 |
| (b) Zip portabel | ✅ Diekstrak ke folder polos (`indk-windows\` berisi `indk.exe`, `pustaka\`, `examples\`). `.\indk.exe -v` → `1.6.0-rc.1`. Impor `json` dan `web` dari folder kerja lain berhasil dengan keluaran yang sama, tanpa `INDK_PATH` |

Catatan lingkungan (bukan temuan rilis ini): `PATH` mesin berisi enam entri
lama `C:\Program Files (x86)\Indonesiaku\bin` peninggalan installer lawas.
Installer 1.6.0-rc.1 tidak menambahkannya, karena pemeriksaan
`BelumAdaDiPath` mencegah duplikat.

##### Ringkasan per bagian

| Bagian | Hasil |
|---|---|
| 3. CLI (CLI-01–CLI-14) | ✅ 14/14 |
| 4. Katalog bahasa (SIN, CAB, ULG, FNG, KOL, KLS, GAL, MOD, PUS, DB, GALAT, DB-MIG, SSR-TPL) | ✅ 30/30 — stdout, stderr, dan kode keluar dibandingkan per byte (setelah CRLF → LF) |
| 5. Suite otomatis | ✅ OTO-01–OTO-07, OTO-10–OTO-14; ⚠️ OTO-08, OTO-09 (masalah skrip uji di Windows, sama seperti 1.4.0) |
| 6. Khusus Windows | ✅ 13 · ⚠️ 1 · ⬜ 2 |
| Temuan lama T-W1, T-W2, T-W3 | ✅ ketiganya tidak kambuh |
| Temuan baru | Tidak ada |

##### Rincian

| ID | Status | Catatan |
|---|---|---|
| CLI-01 | ✅ | `1.6.0-rc.1`, kode 0 |
| CLI-02 | ✅ | Sesuai; bantuan kini juga mendaftar `profil` dan `awakutu` |
| CLI-03 | ✅ | `Tidak dapat membuka file "tidak_ada.idk".`, kode 74 |
| CLI-04 | ✅ | `3 ["satu", "dua tiga", "3"]` |
| CLI-05 | ✅ | `Nama? Umur? Halo Budi, tahun depan 17` (stdin lewat pipa Git Bash) |
| CLI-06 | ✅ | `> > 42` lalu `> `, kode 0 |
| CLI-07 | ✅ | `lingkungan() tidak diizinkan dalam mode --sandbox`, kode 70 |
| CLI-08 | ✅ | Tanpa keluaran, kode 3 |
| CLI-09 | ✅ | `== <skrip utama> ==` + `OP_...`, kode 0; tanpa skrip: `Penggunaan: indk --dis <skrip.idk>`, kode 64 |
| CLI-10 | ✅ | `lint.idk:3  variabel lokal 'sementara' tidak pernah dipakai`, `1 temuan`, kode 1 |
| CLI-11 | ✅ | `GAGAL  uji_gagal: 2 + 2 bukan 5`, `LULUS  uji_tambah`, `1/2 uji lulus`, kode 1 |
| CLI-12 | ✅ | `rp.idk belum rapi` (kode 1) → `--tulis` (kode 0) → isi sesuai → `--periksa` kode 0 |
| CLI-13 | ✅ | `Versi terpasang : 1.6.0-rc.1`, `Versi terbaru   : v1.5.0`, `Versi Anda lebih baru daripada rilis terakhir (versi pengembangan).`, kode 0 — wajar untuk prarilis, karena `latest` masih v1.5.0 |
| CLI-14 | ✅ | `aaa [1]` dari folder tanpa `pustaka\` |
| SIN-01 … SSR-TPL-02 (30 kasus) | ✅ | Diekstrak otomatis dari bagian 4 tag `v1.6.0-rc.1` ke folder kosong, termasuk berkas pendukung `paket_saya/hitung.idk` dan lima templat `tampilan/*.html`, lalu dijalankan dengan `indk.exe` terpasang. GAL-02 kode 70 dan GAL-03 kode 65 sesuai |
| OTO-01 | ✅ | `test_all.ps1` dari akar repo: **`TOTAL: 282/282 PASSED`**, nol merah. Termasuk lokasi impor (4 tata letak) dan "Jalur Unicode (skrip, modul, argumen, INDK_PATH)" |
| OTO-02 | ✅ | `== ALL TODO CLI TESTS PASSED ==` |
| OTO-03 | ✅ | `== ALL TODO SERVER TESTS PASSED ==` |
| OTO-04 | ✅ | `LINTER: 5/5`, `UJI: 2/2`, `FORMAT: 8/8` (bytecode identik 204/204) |
| OTO-05 | ✅ | `panduan: 206/206 dijalankan bersih, 40 ditandai takjalan` |
| OTO-06 | ✅ | `ok   http_ambil GET/POST/404 (termasuk badan UTF-8)` |
| OTO-07 | ✅ | 10/10 `ok`, `ok   pustaka/web.idk melayani HTTP sungguhan` |
| OTO-08 | ⚠️ | 7/8 `ok`; `GAGAL badan UTF-8 tidak menggantung: ... dapat 'judul=kopi ? dan emoji ????????'`. Curl Windows mengubah argumen `--data-binary '...'` ke code page ANSI sebelum dikirim. Badan yang sama lewat `--data-binary @badan.json` diterima utuh (`judul=kopi ☕ dan emoji 👨‍👩‍👧`). Masalah skrip uji, bukan indk |
| OTO-09 | ⚠️ | `GAGAL: keluaran tidak sesuai harapan`, tetapi kedelapan baris identik setelah 8 byte CR dibuang. `indk.exe` menulis `\r\n` dan skrip membandingkan teks mentah. Masalah skrip uji, bukan indk |
| OTO-10 | ✅ | `web_kuki_sesi: semua lulus` (11 `ok`) |
| OTO-11 | ✅ | `web_csrf: semua lulus` (10 `ok`) |
| OTO-12 | ✅ | `web_auth: semua lulus` (13 `ok`) |
| OTO-13 | ✅ | `web_cors.sh: SEMUA LULUS` (13 `ok`) |
| OTO-14 | ✅ | `keamanan_app.sh: SEMUA LULUS` (24 `ok`) |
| WIN-01 | ✅ | Lihat "Jalur pemasangan" (a) |
| WIN-02 | ✅ | Lihat "Jalur pemasangan" (b) |
| WIN-03 | ✅ | Kedua hash cocok dengan `SHA256SUMS.txt` |
| WIN-04 | ✅ | `cmd.exe`: `1.6.0-rc.1`, `%ERRORLEVEL%` 0 lalu 74 setelah CLI-03. PowerShell: `$LASTEXITCODE` 74 |
| WIN-05 | ✅ | Keluaran SIN-03 versi CRLF identik byte dengan versi LF. Teks tiga-kutip CRLF `"""a<CRLF>b"""` → `3 [97, 10, 98]`, tidak ada `\r` bocor |
| WIN-06 | ✅ | `indk "folder spasi\a b.idk"` berjalan |
| WIN-07 | ✅ | `indk José\s.idk` berjalan |
| WIN-08 | ✅ | **T-W1 tidak kambuh.** `日本\s.idk`, `naïve ☕\s.idk`, `C:\uji\テスト\halo.idk` (absolut) dan `テスト\halo.idk` (relatif dari `C:\uji`) semua berjalan, kode 0. `impor modulku` dari folder `日本\` berhasil. Argumen `"é" "日本" "😀"` utuh: `[233]`, `[26085, 26412]`, `[128512]` (T-W5 juga tidak kambuh) |
| WIN-09 | ✅ | Berkas `keluaran_☕.txt` dan folder `dir_テスト` tercipta dengan nama benar di disk; `isi_direktori` mengembalikan nama UTF-8 yang benar |
| WIN-10 | ✅ | **T-W2 tidak kambuh.** Berkas ber-BOM dan tanpa BOM sama-sama mencetak `bom`, kode 0. Modul ber-BOM yang diimpor juga berjalan (`5`) |
| WIN-11 | ✅ | **T-W3 tidak kambuh.** Di jendela PowerShell sungguhan (bukan pipa), sebelum `chcp 65001` (code page 437): `2 ☕ GARUDA` terbaca benar dan code page tetap 437 setelah `indk` keluar. Sesudah `chcp 65001`: juga `2 ☕ GARUDA`, code page tetap 65001 |
| WIN-12 | ⚠️ | T-W4 (perilaku PowerShell 5.1, bukan indk). `$OutputEncoding` bawaan `us-ascii`: `Andrés` sampai sebagai `Andr?s` (`[..., 63, ...]`). Dengan `[System.Text.UTF8Encoding]::new($false)`: utuh, `panjang` 6. Dengan UTF-8 ber-BOM, `input()` menerima U+FEFF di depan (`panjang` 7); Python 3.14 berperilaku persis sama, jadi bukan bug indk |
| WIN-13 | ✅ | OTO-03 dan OTO-06 lulus |
| WIN-14 | ✅ | PUS-05: `0 benar` |
| WIN-15 | ⬜ | Belum diuji. Uninstall tidak dijalankan agar paket yang diuji tetap terpasang |
| WIN-16 | ⬜ | Belum diuji. Aset diunduh dengan `gh release download`, bukan peramban, jadi SmartScreen tidak teramati |
| WIN-20 | ⬜ | Belum ada saat rilis ini; ikon pemasang masih bawaan Inno Setup |

##### Status temuan lama di `1.6.0-rc.1`

| Kode | Status | Bukti |
|---|---|---|
| T-W1 | ✅ tidak kambuh | WIN-08, WIN-09, dan tes "Jalur Unicode" di OTO-01 |
| T-W2 | ✅ tidak kambuh | WIN-10 |
| T-W3 | ✅ tidak kambuh | WIN-11, dua kondisi code page |
| T-W4 | ⚠️ masih ada | Perilaku PowerShell 5.1; jalan pintas `$OutputEncoding` berfungsi |
| T-W5 | ✅ tidak kambuh | WIN-08 (argumen non-ANSI) |

Temuan lain dari uji ekstensif 1.4.0 (T-W6–T-W11, T-U*) tidak diuji ulang
dalam putaran ini; statusnya tetap seperti tercatat di bawah dan di
`lampiran/`.

##### Temuan baru sesudah `1.6.0-rc.1`

Ditemukan saat mencoba paket installer `1.6.0-rc.1` di Windows 11 (PowerShell
5.1), 2026-11-08, oleh Rafa Okta Habibilah dibantu Claude Code (AI).

| Kode | Tingkat | Temuan | Status |
|---|---|---|---|
| T-W12 | Rendah | Kode yang dipipakan dari PowerShell 5.1 ke REPL (`'x = 21', 'cetak(x * 2)' \| indk`) gagal di baris 1 dengan `Karakter tidak dikenal`. PowerShell menyisipkan BOM di depan pipa bila encoding pipanya UTF-8 ber-BOM; setelah `$OutputEncoding = [Text.Encoding]::UTF8` bahkan **dua** (`EF BB BF EF BB BF`, dibuktikan dengan `od -t x1`). Berkas ber-BOM sudah diterima sejak T-W2, tetapi REPL tidak | ✅ **Diperbaiki (1.6.0).** REPL membuang BOM berturut-turut di awal sesi, seperti `readFile()` dan seperti `python` yang membaca kode dari pipa. Penyimpangan sadar dari Python: Python hanya membuang satu dan gagal pada BOM kedua, sehingga kasus PowerShell di atas tetap rusak di sana. `input()` sengaja tidak diubah: Python juga mempertahankan U+FEFF (lihat WIN-12 di atas). Diverifikasi di PowerShell 5.1.26100 sungguhan. Dijaga `tests/test_stdin_bom.sh` (sabotase: kode lama 4 merah, buang-di-tiap-baris 1 merah, buang-satu-BOM 1 merah), kasus WIN-19 |

##### Hasil sebelumnya — `1.4.0`, 2026-11-03

###### Ringkasan per bagian

| Bagian | Hasil |
|---|---|
| 3. CLI (CLI-01–CLI-14) | ✅ 14/14 |
| 4. Katalog bahasa (SIN, CAB, ULG, FNG, KOL, KLS, GAL, MOD, PUS, DB) | ✅ 26/26 |
| 5. Suite otomatis | ✅ OTO-01–OTO-07; ⚠️ OTO-08, OTO-09 (masalah skrip uji, bukan indk) |
| 6. Khusus Windows | ✅ 7 · ❌ 4 · ⚠️ 1 · ⬜ 4 |

###### Rincian

| ID | Status | Catatan |
|---|---|---|
| CLI-01 … CLI-14 | ✅ | CLI-05 dan CLI-06 diuji lewat pipa Git Bash; CLI-13 menjawab `Versi Anda sudah yang terbaru.` |
| SIN-01 … DB-01 (26 kasus) | ✅ | Semua stdout, stderr, dan kode keluar sama dengan katalog |
| OTO-01 | ✅ | `TOTAL: 233/233 PASSED` (134 golden, 99 galat, lokasi impor) memakai `indk.exe` terpasang |
| OTO-02, OTO-03 | ✅ | |
| OTO-04 | ✅ | `LINTER: 5/5`, `UJI: 2/2`, `FORMAT: 7/7` (bytecode identik 162/162) |
| OTO-05 | ✅ | `198/198 dijalankan bersih`, 20 ditandai takjalan |
| OTO-06, OTO-07 | ✅ | |
| OTO-08 | ⚠️ | Satu kasus gagal: curl di Windows mengubah argumen `--data-binary '...☕ 👨‍👩‍👧'` ke code page ANSI sehingga yang terkirim sudah `?`. Badan yang sama dikirim dari berkas (`--data-binary @badan.json`) diterima utuh oleh server. Masalah skrip uji. |
| OTO-09 | ⚠️ | Keluaran sama persis kecuali akhir baris: `indk.exe` menulis `\r\n` dan skrip membandingkan teks mentah. Masalah skrip uji. |
| WIN-01 | ✅ | `indk` ditemukan di `PATH`; `pustaka\` dan `examples\` terpasang |
| WIN-02, WIN-03 | ⬜ | Belum diuji (perlu mengunduh aset rilis) |
| WIN-04 | ✅ | |
| WIN-05, WIN-06, WIN-07 | ✅ | |
| WIN-08 | ❌ | T-W1. `Tidak dapat membuka file "??/s.idk".`, kode 74, dari Git Bash maupun PowerShell |
| WIN-09 | ❌ | T-W1. Berkas tercipta sebagai `keluaran_â˜•.txt` |
| WIN-10 | ❌ | T-W2. `[baris 1] Kesalahan: Karakter tidak dikenal.`, kode 65 |
| WIN-11 | ❌ | T-W3. Di konsol code page 437 tercetak `2 Γÿò GARUDA`. Setelah `chcp 65001` benar |
| WIN-12 | ⚠️ | T-W4. Tanpa pengaturan, PowerShell 5.1 mengirim `Andr?s`. Dengan `$OutputEncoding = [System.Text.UTF8Encoding]::new($false)` teks utuh (`panjang 6`) |
| WIN-13, WIN-14 | ✅ | |
| WIN-15, WIN-16 | ⬜ | Belum diuji |
| WIN-20 | ⬜ | Belum ada saat rilis ini; ikon pemasang masih bawaan Inno Setup |

###### Temuan

| Kode | Tingkat | Temuan | Penyebab dugaan | Jalan pintas sementara |
|---|---|---|---|---|
| T-W1 | Tinggi | ✅ **Diperbaiki (1.5.0).** Skrip di jalur dengan karakter di luar code page ANSI (huruf Jepang, emoji, dsb.) tidak bisa dibuka, dan nama berkas non-ASCII yang ditulis program menjadi mojibake. Pengguna dengan nama folder pengguna non-Latin tidak bisa menjalankan skrip dari folder pribadinya. | `main()` menerima `argv` ANSI dan berkas dibuka dengan `fopen` (byte UTF-8 ditafsirkan sebagai ANSI). Tidak ada `wmain`/`_wfopen`/`GetCommandLineW`. | `sistemSiapkanProses()` memakai `GetCommandLineW()` + `CommandLineToArgvW()`, dan semua pembukaan berkas lewat `_wfopen` (`src/sistem.c`). Dijaga `tests/test_jalur_unicode.{sh,ps1}`. Diverifikasi ulang di 1.6.0-rc.1: WIN-08, WIN-09 ✅ tidak kambuh |
| T-W2 | Sedang | ✅ **Diperbaiki (1.5.0).** Berkas sumber UTF-8 dengan BOM ditolak. Python menerimanya. | Pemindai tidak melewati BOM `EF BB BF` di awal berkas. | `stripUtf8Bom()` melewati `EF BB BF` di awal skrip dan modul (`src/main.c:145`, `src/vm.c:1593`). Dijaga golden `examples/bom_utf8.idk`. Diverifikasi ulang di 1.6.0-rc.1: WIN-10 ✅ tidak kambuh |
| T-W3 | Sedang | ✅ **Diperbaiki (1.5.0).** Teks non-ASCII yang dicetak ke konsol Windows berbahasa Inggris (code page 437/850) menjadi mojibake; keluaran yang ditangkap PowerShell ke variabel atau berkas juga rusak. | Program menulis byte UTF-8 tanpa `SetConsoleOutputCP(CP_UTF8)`. | Konsol diubah ke code page UTF-8 saat `indk` mulai dan dipulihkan saat keluar (`src/sistem.c:206-241`). Diverifikasi ulang di 1.6.0-rc.1: WIN-11 ✅ tidak kambuh pada dua kondisi code page |
| T-W4 | Rendah | Teks non-ASCII yang dipipakan dari PowerShell 5.1 menjadi `?`. | Perilaku PowerShell 5.1 (`$OutputEncoding` bawaan ASCII), bukan indk; dicatat agar tidak dilaporkan ulang. | `$OutputEncoding = [System.Text.UTF8Encoding]::new($false)` atau PowerShell 7 |

Temuan yang belum bertanda ✅ masih terbuka. Perbaikannya mengikuti alur fitur
biasa (rencana di `docs/RENCANA_FITUR/`, uji regresi, lalu rilis patch) dan
tidak termasuk dokumen rencana uji ini. T-W4 bukan cacat `indk` melainkan
perilaku PowerShell 5.1, sehingga tidak akan ditandai selesai.

###### Uji ekstensif multi-agen

Di samping bagian 3–6, rilis 1.4.0 diuji secara luas oleh delapan agen
penguji paralel, satu per area. Setiap agen menulis dan menjalankan ratusan
program `.idk` terhadap `indk.exe` terpasang, lalu membandingkannya dengan
panduan v1.4.0 dan Python 3.14. Setiap temuan diulang oleh agen verifikator
yang berusaha membantahnya: **140 terkonfirmasi**, 4 ditolak sebagai salah
uji. Rincian lengkap (alasan, reproduksi minimal, keluaran) ada di
[`lampiran/WINDOWS-1.4.0-uji-ekstensif.md`](lampiran/WINDOWS-1.4.0-uji-ekstensif.md).

| Area | Pemeriksaan lulus | Temuan terkonfirmasi |
|---|---|---|
| Sintaks, angka, teks, operator | 252/292 | 23 |
| Percabangan, perulangan, fungsi | 239/262 | 14 |
| Koleksi | 319/357 | 12 |
| Kelas dan OOP | 236/262 | 22 |
| Galat, pesan, kode keluar | 243/270 | 18 |
| Modul pustaka standar (dibanding `re`, `argparse`, `csv`, `hashlib`, `statistics`, `json`, …) | 1770/1855 | 23 |
| Integrasi Windows: berkas, jalur, proses, soket | 284/312 | 13 |
| CLI, REPL, perkakas, SQLite | 241/269 | 15 |
| **Total** | **3584/3879 (92,4%)** | **140** (dengan duplikat antar-area) |

Pemeriksaan yang "gagal" belum tentu bug: sebagian adalah pemeriksaan yang
dibatalkan penguji sendiri setelah membaca ulang dokumentasi. Yang dihitung
sebagai bug hanya temuan terkonfirmasi.

**Temuan khas Windows** (tambahan T-W1–T-W4):

| Kode | Tingkat | Temuan |
|---|---|---|
| T-W5 | Sedang | ✅ **Diperbaiki (1.5.0) bersama T-W1.** Isi `argumen` dengan karakter di luar code page ANSI menjadi `?` (`"日本"` → `[63, 63]`); akar masalahnya sama dengan T-W1 (`main` ANSI, bukan `wmain`). `sistemSiapkanProses()` kini mengambil argv dari `GetCommandLineW()` + `CommandLineToArgvW()`. Diverifikasi ulang di 1.6.0-rc.1: `"日本"` → `[26085, 26412]`. Dijaga `tests/test_jalur_unicode.ps1` (argumen berisi `☕`, di luar code page ANSI mana pun) |
| T-W6 | Tinggi | Temuan keamanan pada menjalankan proses anak. Rincian dilaporkan lewat jalur privat, tidak dicantumkan di sini sampai diperbaiki |
| T-W7 | Tinggi | Temuan keamanan pada soket server. Rincian dilaporkan lewat jalur privat, tidak dicantumkan di sini sampai diperbaiki |
| T-W8 | Tinggi | ✅ **Diperbaiki (1.4.1).** Kompilator crash (`0xC00000FD` stack overflow, tanpa pesan) pada 32 `fungsi` bersarang atau ±2500 kurung bersarang. Pengukuran ulang per bentuk: `fungsi` jatuh pada **16 level**, sedangkan kurung dan `jika` aman sampai 1000 — sebabnya frame `function()` sebesar 42.640 byte di stack, bukan rekursi parser umum. Struct `Compiler` dan larik parameter dipindah ke heap (frame turun ke 224 byte) dan ditambah penjaga `NESTING_MAX = 200` yang memberi galat kompilasi rapi |
| T-W9 | Sedang | ✅ **Diperbaiki (1.6.0).** `ada_berkas()` memberi `salah` untuk berkas yang ada tetapi sedang dikunci proses lain (memakai `fopen`, bukan `stat`); `jalur.ada()` benar. Kini memakai metadata (`GetFileAttributesExW` / `stat`) yang sama dengan `jalur.ada()`; direktori dijawab `salah` di semua OS (dulu `benar` di Linux/macOS). Dijaga `tests/test_ada_berkas_terkunci.ps1` (sabotase: 2/4 merah) + `examples/ada_berkas.idk`, kasus WIN-17 dan PUS-06 |
| T-W10 | Sedang | ✅ **Diperbaiki (1.6.0).** Jalur lebih dari 260 karakter tidak didukung: `ada_berkas` salah, `baca_semua` dan `isi_direktori` gagal, walau `LongPathsEnabled=1` (biner tanpa manifest `longPathAware`). Kini `keLebarJalur()` di `src/sistem.c` memberi awalan `\\?\` pada jalur yang bentuk absolutnya ≥ 248 karakter. Dijaga `tests/test_jalur_panjang.ps1` (sabotase per titik panggil: 6/6 merah), kasus WIN-18 |
| T-W11 | Rendah | `jam()` mengukur waktu dinding di Windows, padahal dokumentasi menyebut waktu CPU (`clock()` di UCRT) |
| T-W14 | Tinggi | **Diperbaiki di kode, menunggu uji paket rilis.** Handshake TLS 1.3 gagal dengan `SSL - Internal error` pada paket 1.6.2 yang terpasang (GCC 15.2 + mbedTLS 3.6.2); TLS 1.2 berhasil. Ditemukan CI saat menguji klien Redis dan SMTP. mbedTLS dinaikkan ke 3.6.8; regresi `tests/tls_lokal.sh` (WIN-24) |

**Temuan tingkat tinggi yang tidak khas Windows** (bug bahasa, kemungkinan
sama di macOS dan Linux). **Semuanya sudah diperbaiki.** Kolom Regresi menyebut
berkas yang menjaga tiap temuan; semuanya ikut `tests/test_all.sh` (307/307),
jadi temuan ini tidak bisa kembali tanpa membuat suite merah.

| Kode | Temuan | Status | Regresi |
|---|---|---|---|
| T-U1 | `indk periksa` buta terhadap lokal implisit (`sisa = 5` tanpa kata `variabel`, K3); karena `variabel` opsional, itu mayoritas kode nyata | ✅ selesai | `tests/lint/lokal_implisit.idk` |
| T-U2 | `x = a jika c selain b` tanpa `variabel` dikompilasi sebagai `(x = a) jika c selain b`: bila kondisinya salah, `x` tidak di-assign sama sekali | ✅ selesai | `examples/kondisional_assignment.idk` |
| T-U3 | Di dalam fungsi, panggilan dengan argumen bernama membuat argumen posisi yang berupa global/upvalue menjadi `kosong`: `g(D, b = 2)` → `[kosong, 2]` (di tingkat skrip benar `[7, 2]`) | ✅ selesai | `examples/argumen_bernama_lingkup.idk` |
| T-U4 | Variabel `untuk` berlingkup blok: variabel lama bernama sama tidak berubah setelah loop (`99`), dan nama itu tidak terdefinisi setelah loop — berbeda dengan Python | ✅ selesai | `examples/untuk_lingkup.idk` |
| T-U5 | `pastikan(kondisi, "pesan")` dengan kurung selalu lolos karena membentuk tupel yang selalu benar | ✅ selesai | `examples/pastikan.idk` + `tests/galat/pastikan_tupel.idk` |
| T-U6 | Subkelas buatan pengguna dari galat bawaan kehilangan leluhur di atas induk langsungnya, sehingga `kecuali Galat` tidak menangkapnya | ✅ selesai | `examples/galat_turunan_bawaan.idk` |
| T-U7 | Galat yang dinaikkan `_logika_` atau `_sama_` tertunda: cabang `jika` tetap dijalankan dan kamus tetap diubah sebelum galatnya muncul | ✅ selesai | `examples/oop/galat_ajaib_langsung.idk` |
| T-U8 | `impor "berkas.idk"` menulis global ke tabel builtin bersama dan mencemari modul bernamespace, termasuk pustaka standar (mis. `impor "pustaka/base64.idk"` lalu `impor json` merusak `json.json_teks`) | ✅ selesai | `examples/impor_berkas_namespace.idk` |
| T-U9 | Komprehensi diam-diam mengabaikan token setelah filter pertama (`jika` kedua, `untuk` kedua, token sampah) | ✅ selesai | `tests/galat/komprehensi_jika_kedua.idk` |
| T-U10 | `input()` dan REPL memotong baris pada 1023 byte; sisanya muncul pada pembacaan berikutnya | ✅ selesai | `tests/test_baris_panjang.sh` |
| T-U11 | `indk rapikan --tulis` memotong berkas pada byte NUL (kehilangan data) dan menulis ulang berkas bergalat sintaks dengan kode keluar 0 | ✅ selesai | `tests/galat/sumber_nul.idk` + `tests/test_format.sh` |
| T-U12 | `lantai`/`atap`/`bulat` dari `nan` diam-diam memberi `-9223372036854775808`; `bulatkan(nan/inf)` memberi desimal | ✅ selesai | `examples/nan_ke_bulat.idk` |
| T-U13 | `==` pada struktur bersarang lebih dari ±64 tingkat diam-diam `salah` (Python membandingkan atau melempar `RecursionError`) | ✅ selesai | `examples/kedalaman_sama_hash.idk` |
| T-U14 | Meng-hash tupel bersarang sangat dalam (kunci kamus, anggota himpunan) membuat interpreter crash | ✅ selesai | `tests/galat/hash_tupel_dalam.idk` |
| T-U15 | `json_urai` tidak mendekode `\uXXXX`, `\b`, `\f` dan menerima JSON tidak sah; `json_teks` bisa menghasilkan JSON tidak sah (karakter kontrol mentah, `takhingga`/`nan`) | ✅ selesai | `examples/json_ketat.idk` |
| T-U16 | `bita.ke_teks` menerima UTF-8 *overlong* (`C0 80` menjadi NUL) | ✅ selesai | `examples/bita_utf8_ketat.idk` |

Temuan tingkat sedang yang paling berdampak (lengkapnya di lampiran):
- Jenis galat tidak sesuai dokumentasi: nama tak terdefinisi bukan
  `GalatNama`; indeks teks/rentang bukan `GalatIndeks`; jumlah argumen salah
  bukan `GalatTipe`; galat berkas bukan `GalatOS`. Kunci kamus yang hilang
  diam-diam memberi `kosong`, bukan `GalatKunci`.
- `d[0] += 1` dan `diri.x += 1` ditolak kompilator.
- Membaca lokal sebelum di-assign memberi `kosong`, bukan galat.
- Hanya 64 blok `coba` aktif: rekursi dengan `coba` per frame gagal di
  kedalaman 64.
- Jejak galat tidak menyebut berkas modul, dan galat yang melewati
  `akhirnya` menunjuk `}` penutup.
- `jika x = 0 {` diterima dan meng-assign; `cetak "x"` diam-diam tidak
  melakukan apa-apa.
- Mengubah daftar/kamus saat `untuk` memberi hasil berbeda dari Python.
- Kinerja kuadratik: menghapus kunci kamus (100k penghapusan > 13 s),
  `daftar +=` (membuat daftar baru, alias tidak ikut berubah), pustaka yang
  membangun teks per karakter.
- Pustaka:
  - SQLite mengikat desimal bulat sebagai INTEGER dan menolak bulat di atas
    2⁵³;
  - `csv` salah menangani CR;
  - `web` tidak mengirim 413 ke klien;
  - `waktu()` hanya beresolusi 1 detik;
  - `opsi` keluar dengan kode 70 pada nilai bulat yang meluap.

## 8. Riwayat pengujian

| Tanggal | Versi | Paket | Penguji | Hasil |
|---|---|---|---|---|
| 2026-12-30 | 1.10.0 | `Indonesiaku-Setup-1.10.0.exe` + `indk-windows.zip` (tag `v1.10.0`) | Claude Code (AI), atas permintaan maintainer, di runner GitHub Actions `windows-latest` (Windows Server) | 🟨 sebagian: Checksum cocok, attestation sah (OTO-38; paket yang diubah ditolak). Katalog bagian 4 **91/91**, golden + galat **417/417** (bagian pertama OTO-01) dan skrip integrasi dengan biner paket: `asinkron_acak`, `web_serentak_server`, `test_impor_lokasi`, `test_jalur_unicode`, `tls_lokal`, `surel_server`, `ftp_server`, `unduh_server`, `mqtt_broker`, `antrean_pekerja`; semuanya sekali dengan zip dan sekali dengan hasil pasang installer. Pasang dan copot installer diam-diam (WIN-01, WIN-15): folder dan entri `Path` hilang. HTTPS ke server publik dengan `INDK_CA_BUNDLE` (biner zip). SmartScreen, tampilan wizard, CLI, dan sisa OTO/WIN ⬜ belum diuji dengan paket rilis |
| 2026-12-29 | 1.9.0 | `Indonesiaku-Setup-1.9.0.exe` + `indk-windows.zip` (tag `v1.9.0`) | Claude Code (AI), atas permintaan maintainer, di Windows 11 | 🟨 sebagian, hanya `indk-windows.zip`: Checksum cocok, attestation sah (OTO-38; paket yang diubah ditolak). Golden + galat **408/408** (bagian pertama OTO-01), HTTPS ke server publik dengan `INDK_CA_BUNDLE`. Installer ⬜ belum dipasang; katalog bagian 4, CLI, dan sisa OTO/WIN ⬜ belum diuji dengan paket rilis |
| — | 1.8.0 | `Indonesiaku-Setup-1.8.0.exe` + `indk-windows.zip` (tag `v1.8.0`) | — | ⬜ belum diuji. Prioritas: CLI-15/16 dan OTO-15 (`indk paket`), modul baru Fase 17–25 |
| — | 1.7.0 | `Indonesiaku-Setup-1.7.0.exe` + `indk-windows.zip` (tag `v1.7.0`) | — | ⬜ belum diuji. Prioritas: SSR-TPL-03 (templat lanjutan) |
| 2026-11-11 | 1.6.2 | `Indonesiaku-Setup-1.6.2.exe` + `indk-windows.zip` (tag `v1.6.2`) | Claude Code (AI), di Windows 11 asli atas permintaan maintainer | ✅ CLI 14/14, katalog 31/31, `test_all.ps1` 291/291, OTO 14/14, WIN 19 ✅ · 2 ⚠️ (WIN-12 T-W4; WIN-16 Defender bersih, SmartScreen ⬜); T-W13, T-W6, T-W7, T-W11 tidak kambuh; tanpa temuan baru |
| 2026-11-11 | 1.6.1 | `Indonesiaku-Setup-1.6.1.exe` + `indk-windows.zip` (tag `v1.6.1`) | Claude Code (AI, dibantu 3 agen), di Windows 11 asli atas permintaan maintainer | ⚠️ CLI 14/14, katalog 31/31, `test_all.ps1` 288/288, OTO 14/14; WIN 17 ✅ · 1 ❌ (WIN-15: T-W13 uninstaller meninggalkan entri `PATH`) · 2 ⚠️ (WIN-12 T-W4; WIN-16 Defender bersih, SmartScreen ⬜) |
| 2026-11-03 | 1.4.0 | Installer `Indonesiaku-Setup-1.4.0.exe` | Claude Code (AI), atas permintaan maintainer | ⚠️ bagian 3–6 lulus; temuan T-W1–T-W4, T-U1 |
| 2026-11-03 | 1.4.0 | Installer `Indonesiaku-Setup-1.4.0.exe` | Claude Code (AI, 8 agen penguji + 8 verifikator) | ⚠️ uji ekstensif 3584/3879; 140 temuan terkonfirmasi, termasuk T-W5–T-W11 dan T-U2–T-U16 |
| 2026-11-08 | 1.6.0-rc.1 | Installer `Indonesiaku-Setup-1.6.0-rc.1.exe` dan `indk-windows.zip` (tag `v1.6.0-rc.1`) | Claude Code (AI), di Windows 11 asli atas permintaan maintainer | ✅ CLI 14/14, katalog 30/30, `test_all.ps1` 282/282, OTO 12/14 (OTO-08/09 masalah skrip uji); T-W1, T-W2, T-W3, T-W5 tidak kambuh; tanpa temuan baru; WIN-15/16 ⬜ |
