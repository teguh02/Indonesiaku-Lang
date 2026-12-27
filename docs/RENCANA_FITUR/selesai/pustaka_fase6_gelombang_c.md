<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: Fase 6 — Pustaka standar, gelombang C (sistem, teks, jaringan)

- **Status:** selesai — C1 `jalur`, C2 (`src/sistem.c`, `--sandbox`, `opsi`, `log`, `proses`), C3 `pola`, dan C4 klien HTTP
- **Target versi:** 1.x (lanjutan Fase 6)
- **Pemilik:** kontributor Fase 6
- **Butir ROADMAP:** Fase 6 — `jalur`, `opsi`, `log`, `proses`, `pola`, klien HTTP.
- **Ref:** `ANALISIS/07_KATALOG_PUSTAKA_STANDAR.md` §6, §9, §14, §15

## 1. Masalah

Program Indonesiaku belum bisa melakukan hal-hal yang dilakukan hampir setiap
skrip Python sungguhan:

```indonesiaku-takjalan
impor jalur      # Modul 'jalur' tidak ditemukan.
cetak(jalur.gabung("data", "a.csv"))
```

- Tidak ada cara memecah/menggabung jalur berkas selain memotong teks manual.
- Argumen baris perintah hanya tersedia sebagai daftar mentah `argumen`.
- Tidak ada pencatatan (logging) terstruktur; satu-satunya keluaran adalah
  `cetak` ke stdout, padahal pesan diagnostik seharusnya ke stderr.
- Tidak bisa menjalankan program lain, membaca variabel lingkungan, atau
  melihat isi direktori.
- Tidak ada ekspresi reguler, jadi validasi dan ekstraksi teks ditulis dengan
  loop karakter.
- Soket hanya bisa *mendengar*; program tidak bisa mengambil halaman HTTP.

## 2. Keputusan desain (perlu persetujuan pemilik)

**D1 — Urutan pengerjaan mengikuti kebutuhan native.** Gelombang ini dibagi
supaya bagian tanpa C bisa jalan lebih dulu:

| Tahap | Modul | Native baru? |
|---|---|---|
| C1 | `jalur` (bagian teks) | Tidak — murni Indonesiaku |
| C2 | `opsi`, `log`, `proses`, sisa `jalur`/`os` | Ya — `src/sistem.c` baru |
| C3 | `pola` | Ya — `src/pola.c` baru (mesin regex) |
| C4 | klien HTTP (`http.ambil`) | Ya — `soket_sambung` |

**D2 — Native baru di BERKAS baru**, bukan di `native.c`: `src/sistem.c`
(stderr, lingkungan, direktori, proses) dan `src/pola.c` (regex). `native.c`
sudah 2.700+ baris, dan berkas terpisah menjaga satu modul C = satu berkas.
Akibatnya `Makefile` `SOURCES`, keempat daftar berkas eksplisit di
`.github/workflows/test.yml`, dan `AGENTS.md` ("All N src/*.c") wajib ikut
diperbarui.

**D3 — `jalur` memakai aturan POSIX (`/`) di semua platform, persis
`posixpath`.** Hasil identik di Windows, Linux, dan macOS sehingga golden test
sama di ketiga CI, dan Windows menerima `/` di hampir semua API. Hanya `/`
yang memisahkan; jalur bergaya Windows diubah dulu dengan
`jalur.dari_windows()`. Mencampur `\` sebagai pemisah di sebagian fungsi
ditolak: perilakunya tidak lagi bisa dibandingkan satu-satu dengan Python.
`jalur.pemisah` bernilai `"/"`.

**D4 — Mode `--sandbox` dan playground.** `proses`, `lingkungan`, isi
direktori, dan klien HTTP memberi kode akses ke sistem. Playground web
menjalankan kode dari siapa saja, jadi:

- `indk --sandbox berkas.idk` mematikan semua native itu; memanggilnya
  menghasilkan `GalatIzin` yang bisa ditangkap.
- `docker/playground/server.py` selalu menjalankan `indk --sandbox`.
- Ini lapisan tambahan, bukan pengganti: kontainer runner tetap read-only,
  tanpa jaringan keluar, `cap_drop ALL`.

**D5 — `log` menulis ke stderr secara bawaan**, seperti `logging` Python.
Butuh native `tulis_galat(teks)` (C2). Format bawaan `LEVEL:nama:pesan`
(sama dengan `logging.basicConfig()`), level `DEBUG/INFO/PERINGATAN/GALAT/
KRITIS`, ambang bawaan `PERINGATAN`.

**D6 — `pola` mendukung subset `re` yang bisa dijalankan tanpa backtracking
eksponensial** (gaya Pike VM, Russ Cox `re1`): literal, `.`, kelas `[...]`/
`[^...]`, `\d \w \s \D \W \S \b \B`, `^ $`, `* + ? {m,n}` dan versi malasnya,
grup `(...)`/`(?:...)`/`(?P<nama>...)`, alternasi `|`, bendera
`ABAIKAN_KAPITAL`, `MULTIBARIS`, `TITIK_SEMUA`. **Tidak** ada backreference
(`\1`) dan lookaround (`(?=...)`): keduanya memaksa backtracking dan membuka
celah ReDoS. Pola yang memakainya ditolak dengan `GalatPola` yang jelas.
Pencocokan per karakter (code point UTF-8), konsisten dengan K13.

**D6a — Catatan implementasi `pola` (ditemukan saat pengujian):**

- Kelas `\d \w \s`, `\b`, dan `ABAIKAN_KAPITAL` hanya ASCII, persis
  `re.ASCII`. Unicode penuh butuh tabel kategori; ditunda.
- Kuantifier posesif (`a?+`, Python 3.11+) ditolak seperti backreference:
  semantik atomiknya butuh backtracking.
- Pengulangan yang badannya bisa cocok kosong (`(a|)*`, `(\S?)+`) meniru
  sre: iterasi kosong diterima sekali lalu keluar dari loop (slot posisi
  tersembunyi + instruksi `I_PROGRESS`), dan bintang atas badan seperti itu
  dikompilasi sebagai DUA salinan bergantian supaya iterasi berurutan tidak
  berbagi pc (dedupe Pike VM akan membunuh iterasi kosong terakhir). Tanpa
  ini, isi grup -- dan kadang panjang cocokan -- berbeda dari Python.
- `\B` pada teks kosong cocok, mengikuti Python 3.14 (3.12 tidak).
- `kecuali pola.GalatPola` belum bisa ditulis: klausa `kecuali` hanya
  menerima nama polos. Pengguna menulis `dari pola impor GalatPola`.
  Mendukung nama bertitik adalah perubahan compiler terpisah.
- `jenis()` memberi `"angka"` untuk bulat dan desimal, jadi modul memeriksa
  bulat dengan `ke_bulat(x) adalah x`.

**Bukti uji `pola`:** 240.000 kasus fuzz acak mesin (search/match/fullmatch/
finditer termasuk semua rentang grup) identik dengan `re` Python 3.14;
9.000 keluaran API modul (`cari_semua`, `ganti`, `ganti_n` dengan fungsi,
`pisah`, `cari`+`grup_semua`+`kamus_grup`) identik; ASan + UBSan +
`DEBUG_STRESS_GC` bersih; `(a*)*b` atas 30.000 karakter selesai ±0,05 dtk.

**D7 — Klien HTTP hanya `http://`.** HTTPS butuh TLS (mbedTLS) dan tetap P3,
seperti di katalog. `http.ambil("https://...")` → `GalatJaringan` yang
menyebut alasannya.

## 3. Sintaks usulan

```indonesiaku-takjalan
impor jalur
cetak(jalur.gabung("data", "2026", "a.csv"))   # data/2026/a.csv
cetak(jalur.pisah_ekstensi("laporan.tar.gz"))   # ("laporan.tar", ".gz")

dari opsi impor PenguraiArgumen
p = PenguraiArgumen("hitung")
p.tambah_argumen("berkas")
p.tambah_argumen("--jumlah", bawaan=1, jenis_nilai="bulat")
hasil = p.urai(["data.txt", "--jumlah", "3"])
cetak(hasil.berkas, hasil.jumlah)               # data.txt 3

impor log
log.peringatan("disk hampir penuh")             # stderr: PERINGATAN:root:disk hampir penuh

impor pola
m = pola.cari("(\\d+)-(\\d+)", "tel 021-555")
cetak(m.grup(1), m.grup(2))                     # 021 555

impor proses
h = proses.jalankan(["git", "--version"])
cetak(h.kode_keluar, h.keluaran)
```

## 4. Semantik per modul

### `jalur` (C1 teks, C2 sistem berkas)

| Fungsi | Python | Catatan |
|---|---|---|
| `gabung(a, b, ...)` | `os.path.join` | bagian yang diawali `/` membuang bagian sebelumnya |
| `pisah(j)` | `os.path.split` | → tupel `(kepala, ekor)` |
| `pisah_ekstensi(j)` | `os.path.splitext` | titik di awal nama bukan ekstensi (`.bashrc`) |
| `nama_dasar(j)` / `nama_direktori(j)` | `basename` / `dirname` | |
| `normalisasi(j)` | `os.path.normpath` | buang `.`, selesaikan `..`, rapatkan `//` |
| `adalah_absolut(j)` | `isabs` | `/...` atau `C:/...`, `C:\...` |
| `ada(j)` | `exists` | memakai `ada_berkas` yang sudah ada |
| `adalah_berkas`, `adalah_direktori`, `ukuran`, `isi_direktori`, `direktori_kini`, `absolut` | | C2 (native) |

Tidak ada builtin bernama sama yang tertutupi.

### `opsi` (C2)

Dipindah dari C1: argparse **keluar** dari program setelah `-h` (kode 0) dan
pada galat pemakaian (kode 2, pesan ke stderr). Bahasa ini belum punya
`keluar()` (`henti()` adalah *sleep*) maupun penulis stderr, jadi `opsi`
menunggu `keluar` dan `tulis_galat` di `src/sistem.c` agar API-nya benar sejak
awal, bukan berubah kemudian.


`PenguraiArgumen(nama_program, deskripsi="")`; `tambah_argumen(nama,
bawaan=kosong, jenis_nilai="teks", bantuan="", wajib=salah, aksi="simpan")`.
Argumen posisi (`"berkas"`) dan opsi (`"--jumlah"`, singkatan `"-j"` lewat
parameter `pendek`). `aksi="benar"` untuk bendera tanpa nilai. `jenis_nilai`
`"teks"`/`"bulat"`/`"desimal"`. `urai(daftar=argumen)` mengembalikan objek
`Hasil` dengan atribut per argumen (nama tanpa `--`, `-` diganti `_`).
`-h`/`--bantuan` mencetak bantuan yang dibangkitkan otomatis. Galat
pemakaian (argumen tak dikenal, nilai hilang, bukan angka) → `GalatOpsi`
yang bisa ditangkap (Python keluar dengan kode 2; di sini diserahkan ke
program, dan `urai_atau_keluar()` meniru perilaku Python).

### `log` (C2)

`debug/info/peringatan/galat/kritis(pesan)`, `atur(ambang=, format=,
berkas=)` (`basicConfig`), `ambil_pencatat(nama)` → `Pencatat` dengan
metode yang sama. Format memakai kunci `{level}`, `{nama}`, `{pesan}`,
`{waktu}`. Ke berkas bila `berkas=` diberikan, selain itu stderr.

### `proses` (C2)

`jalankan(perintah, masukan="", periksa=salah)` → `Hasil` dengan
`kode_keluar`, `keluaran`, `galat`. `perintah` WAJIB daftar (`["ls", "-l"]`),
bukan teks — tidak ada shell, jadi tidak ada injeksi lewat `;`/`|`.
`keluaran(perintah)` = `check_output`. Dimatikan di `--sandbox` (D4).

### `pola` (C3)

Sesuai katalog: `kompilasi`, `cari`, `cocok`, `cocok_penuh`, `cari_semua`,
`iter_cari`, `ganti`, `ganti_n`, `pisah`, `lolos`; objek `Cocokan`
(`grup`, `grup_semua`, `rentang`, `awal`, `akhir`). Indeks dalam karakter,
bukan byte. Fungsi pengganti di `ganti` boleh berupa fungsi.

### Klien HTTP (C4)

`http.ambil(url, metode="GET", kepala=kamus(), badan="")` →
`Respons(status, kepala, badan)`. Native baru `soket_sambung(host, port)`
di samping soket yang ada; resolusi nama lewat `getaddrinfo`. Dimatikan di
`--sandbox`.

**Sebagaimana dibangun:** karena `pustaka/http.idk` adalah modul gaya lama
(dipakai lewat `impor "pustaka/http.idk"`), namanya `http_ambil`, bukan
`http.ambil`; dengan `impor http` keduanya sama saja. `Respons` juga membawa
`url` dan `alasan`, plus `ok()` dan `periksa()` (`raise_for_status`). Bawaan
`kepala` adalah `kosong` (K15 sebenarnya aman untuk `kamus()`, tetapi
`kosong` lebih jelas). Permintaan dikirim sebagai **HTTP/1.0** supaya server
tidak memakai `chunked` dan badan cukup dibaca sampai EOF. `soket_sambung`
tinggal di `native.c` bersama soket lain dan memeriksa `sistemSandbox()`.
Uji: `examples/pustaka_http_klien.idk` (luring), `tests/test_klien_http.sh`
(melawan `todo_server.idk`, job CI `todo-http`), dan anak `--sandbox` di
`examples/proses_contoh/terkurung.idk`. Ditemukan sekalian: `http_response`
menghitung `Content-Length` dalam karakter -- diperbaiki ke byte UTF-8.

### Rincian tahap C2 (disetujui pemilik untuk dikerjakan)

Native baru di `src/sistem.c`. Yang **publik** (builtin global, seperti
`ada_berkas`/`hapus_berkas` yang sudah ada):

| Builtin | Python | `--sandbox` |
|---|---|---|
| `keluar(kode=0)` | `sys.exit` | boleh |
| `tulis_galat(teks)` | `sys.stderr.write` | boleh |
| `lingkungan()` / `ambil_lingkungan(nama, bawaan=kosong)` | `os.environ` / `os.getenv` | **ditolak** |
| `direktori_kini()` | `os.getcwd` | boleh |
| `isi_direktori(jalur=".")` | `os.listdir` (diurutkan) | **ditolak** |
| `buat_direktori(j)` / `hapus_direktori(j)` | `os.mkdir` / `os.rmdir` | boleh (sama seperti menulis berkas) |
| `jalur_indk()` | `sys.executable` | boleh |
| `atur_atribut` / `ambil_atribut` / `punya_atribut` | `setattr` / `getattr` / `hasattr` (di `native.c`) | boleh |

Internal (dibungkus modul): `_info_jalur(j)` → `(jenis, ukuran, waktu_ubah)`
atau `kosong`; `_jalankan_proses(perintah, masukan)` → `(kode, keluaran,
galat)`, **ditolak** di `--sandbox`.

Keputusan tambahan:

- **`keluar` mengakhiri proses saat itu juga** (stdout/stderr di-flush). Di
  Python `sys.exit` melempar `SystemExit` sehingga blok `finally` masih jalan;
  di sini `akhirnya`/`dengan` tidak dijalankan. Meniru `SystemExit` berarti
  galat yang tidak bisa ditangkap `kecuali` biasa tetapi menjalankan
  `akhirnya` -- mekanisme baru di VM, ditunda. `keluar("pesan")` mencetak
  pesan ke stderr dan keluar dengan kode 1, seperti Python.
- **`isi_direktori` diurutkan**, tidak seperti `os.listdir`, supaya hasilnya
  sama di semua sistem dan bisa diuji golden.
- **Galat OS memakai `GalatOS`** (sudah terdaftar, belum dipakai) dan
  penolakan sandbox memakai kelas baru **`GalatIzin < GalatOS`**, mengikuti
  `PermissionError < OSError`.
- **`_jalankan_proses` tanpa shell, lewat berkas sementara**, bukan pipa:
  stdin/stdout/stderr anak diarahkan ke berkas sementara sehingga tidak ada
  deadlock saat anak menulis banyak ke dua aliran sekaligus. POSIX:
  `fork`/`execvp` (+ pipa `CLOEXEC` untuk melaporkan "program tidak
  ditemukan"); Windows: `CreateProcessW` dengan argumen dikutip menurut aturan
  MSVCRT. Keluaran dinormalkan `\r\n`/`\r` → `\n` seperti `text=True` Python,
  sehingga hasilnya sama di Windows dan golden tidak memuat `\r`. Belum ada
  `batas_waktu` (timeout).
- **`proses` diuji dengan menjalankan `indk` sendiri** (`jalur_indk()`):
  satu-satunya program yang pasti ada di ketiga CI. Mode `--sandbox` diuji
  dengan cara yang sama (anak dijalankan dengan `--sandbox`), karena runner
  `tests/galat/` tidak bisa memberi bendera.

Modul: `opsi` (`PenguraiArgumen`; galat pemakaian → pesan ke stderr dan
`keluar(2)`, `-h` → bantuan ke stdout dan `keluar(0)`, atau `GalatOpsi`
bila `keluar_saat_galat=salah` seperti `exit_on_error=False`), `log`
(level `DEBUG`/`INFO`/`PERINGATAN`/`GALAT`/`KRITIS`, ambang bawaan
`PERINGATAN`, format bawaan `{level}:{nama}:{pesan}`, pencatat akar bernama
`akar`), `proses` (`jalankan`, `keluaran`, `GalatProses`), dan `jalur`
mendapat `ada`, `adalah_berkas`, `adalah_direktori`, `ukuran`, `absolut`.

## 5. Rencana implementasi

| Bagian | Perubahan |
|---|---|
| `pustaka/jalur.idk`, `opsi.idk`, `log.idk`, `proses.idk`, `pola.idk` | modul bernamespace, tanpa awalan |
| `pustaka/http.idk` | tambah `ambil` dan kelas `Respons` |
| `src/sistem.c` + `sistem.h` (baru) | `keluar(kode)`, `tulis_galat`, `ambil_lingkungan`, `direktori_kini`, `isi_direktori`, `adalah_direktori`, `ukuran_berkas`, `jalankan_proses`, `soket_sambung`; cek sandbox |
| `src/pola.c` + `pola.h` (baru) | compiler regex → program Pike VM, eksekusi, objek hasil |
| `src/main.c` | bendera `--sandbox` |
| `src/vm.c` | `defineNative` untuk native baru; `GalatIzin`, `GalatPola`, `GalatJaringan` |
| `Makefile`, `.github/workflows/test.yml` (4 daftar berkas) | sumber baru |
| `docker/playground/server.py` | jalankan dengan `--sandbox` |

GC: native yang membangun daftar (`isi_direktori`, hasil `pola`) me-root
daftar hasil di stack sebelum mengisi, pola `OP_BUILD_LIST`.

## 6. Pengujian

- Golden per modul: `examples/pustaka_jalur.idk`, `pustaka_opsi.idk`,
  `pustaka_log.idk` (log ke berkas lalu dibaca balik, karena golden menuntut
  stderr kosong), `pustaka_proses.idk` (menjalankan `indk` sendiri, satu-
  satunya program yang pasti ada di ketiga CI), `pustaka_pola.idk`.
- `jalur` dan `pola` dibandingkan dengan `posixpath` / `re` Python lewat
  program kembaran.
- `tests/galat/`: argumen opsi tak dikenal (tanpa coba), `pola` dengan
  backreference, `proses` di bawah `--sandbox`.
- Klien HTTP: integrasi terhadap `examples/todo_server.idk` (server lokal
  yang sudah dijalankan CI `todo-http`), bukan internet.
- `-DDEBUG_STRESS_GC` + ASan/UBSan untuk semua native baru; fuzz untuk
  compiler regex (input pola acak tidak boleh crash/menggantung).

## 7. Dampak dokumentasi & tooling

- [ ] `website/panduan/07_PUSTAKA_STANDAR.md` — bagian per modul (blok kode
      dijalankan `tests/test_panduan.sh`)
- [ ] `editors/vscode-indonesiaku/` — builtin baru (daftar dibangkitkan dari
      `defineNative`)
- [ ] `README.md`, `CHANGELOG.md`, `docs/ROADMAP.md` (tabel Fase 6),
      `docs/ANALISIS/07_KATALOG_PUSTAKA_STANDAR.md` (kolom "Ada")
- [ ] `AGENTS.md` — berkas C baru, `--sandbox`, jebakan modul
- [ ] Berkas rencana ini → `selesai/`

## 8. Risiko & alternatif

- **Keamanan** adalah risiko terbesar (D4). Alternatif ditolak: tidak
  menyediakan `proses` sama sekali — skrip otomasi adalah salah satu alasan
  orang belajar bahasa ini.
- **Regex dalam Indonesiaku murni** ditolak: lambat, dan katalog sudah
  menetapkan C.
- **Embed PCRE2** ditolak untuk sekarang: ±100 rb baris, mendukung fitur yang
  justru sengaja ditolak (D6), dan menambah lisensi baru.
