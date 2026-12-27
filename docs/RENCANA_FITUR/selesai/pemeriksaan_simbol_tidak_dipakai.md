<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: pemeriksaan simbol tidak dipakai (`indk periksa --produksi`)

- **Status:** selesai (V1)
- **Target versi:** minor v1.x berikutnya (fitur baru yang kompatibel)
- **Asal:** `docs/ROADMAP.md` "Prinsip desain wajib untuk seluruh fase"
  langkah 1-6; `AGENTS.md` "Prinsip desain lintas-bahasa" butir 4-7.

## 1. Audit `indk periksa` yang ada

`indk periksa <skrip>` mengompilasi SATU berkas dengan `lintEnabled` dan
melaporkan slot lokal yang tidak pernah dibaca (`src/compiler.c`).

| Hal | Perilaku hari ini |
|---|---|
| Dilaporkan | `variabel x = ...` dan `x = ...` implisit (K3) di dalam fungsi atau blok; variabel `untuk` di dalam fungsi; juga fungsi bersarang |
| Tidak dilaporkan | parameter, `kecuali ... sebagai`, `dengan ... sebagai`, kelas bersarang, fungsi/kelas tingkat atas, impor, global |
| Pengabaian | awalan `_` |
| Keluaran | stderr: `berkas:baris  variabel lokal 'x' tidak pernah dipakai`, lalu `N temuan` |
| Kode keluar | 0 bersih, 1 ada temuan, 65 galat sintaks |
| Pemakai lain | LSP di `editors/vscode-indonesiaku/server.js` mengurai keluaran itu |

`AGENTS.md` menyebut "lokal/impor", tetapi impor sebenarnya **belum pernah**
diperiksa. Perilaku di atas dipertahankan byte per byte, termasuk satu salah lapor yang
ditemukan saat audit: `[{...} untuk e dalam x]` di dalam fungsi melaporkan `e`,
karena `prescanFunctionBody` menganggap `untuk` setelah `}` sebagai pernyataan
(contoh nyata: `pustaka/arsip.idk`). Mode produksi menyaringnya.

## 2. Perintah

```text
indk periksa --produksi <berkas.idk|direktori> [lagi ...]
```

- **Berkas** = titik masuk program. Semua yang terjangkau lewat impor ikut
  diperiksa. Aplikasi dengan beberapa proses menyebut semuanya sekaligus
  (`server.idk pekerja.idk`), supaya kode yang hanya dipakai satu proses tidak
  dianggap mati.
- **Direktori** = semua `.idk` di dalamnya, rekursif. Direktori berawalan `.`
  (termasuk `.indk_paket`) dan tautan simbolik dilewati.

Program tidak pernah dijalankan. Tanpa `--produksi` tidak ada yang berubah.

## 3. Kategori dan pengecualian

Simbol "hidup" bila terjangkau dari akar: kode tingkat atas setiap berkas yang
dimuat, fungsi `uji_*`, fungsi berdekorator, API publik pustaka, dan simbol
yang ditandai abai. Badan fungsi/kelas hanya menyumbang pemakaian setelah
simbolnya sendiri hidup, jadi rantai kode mati dan rekursi terlihat.

| Kategori | Dilaporkan bila | Diam bila |
|---|---|---|
| Variabel lokal | sama dengan `indk periksa` | sama; atau berada di dalam fungsi/kelas yang sudah dilaporkan |
| Fungsi | tidak terjangkau | API publik pustaka, `uji_*`, berdekorator, lolos lewat modul yang dipakai sebagai nilai |
| Kelas | tidak terjangkau | API publik pustaka, lolos lewat modul yang dipakai sebagai nilai |
| Kelas lokal (bersarang) | namanya tidak disebut lagi di fungsi yang memuatnya | awalan `_` |
| Impor | nama ikatannya tidak dipakai kode yang hidup | awalan `_`; di dalam `coba` (uji ketersediaan); modul proyek yang punya efek samping saat dimuat; ekspor ulang di berkas pustaka; modul tidak ditemukan |
| Variabel global | hanya ditulis, tidak pernah dibaca kode yang hidup | awalan `_`; nama publik pustaka; hasil bongkar `a, b = ...`; variabel `untuk`/`dengan`/`kecuali` |
| Parameter | tidak disebut di badan fungsi bernama yang selalu dipanggil langsung | awalan `_`; metode (override); fungsi anonim; fungsi yang pernah dipakai sebagai nilai (callback, rute), berdekorator, publik di pustaka, didefinisikan lebih dari sekali, menimpa builtin, atau badannya kosong/`lewati`/`naikkan` |

**Metode tidak pernah dilaporkan**: `objek.f()` tidak dapat dipetakan statis ke
kelas tertentu, dan metode ajaib dipanggil VM.

### Program atau pustaka

Nama publik sebuah pustaka boleh dipakai konsumen yang tidak terlihat, jadi
hanya fungsi/kelas `_privat`-nya yang diperiksa. Sebuah berkas adalah
**aplikasi** bila ia program, atau diimpor (langsung maupun tidak) oleh program
yang bukan uji/contoh. Selain itu ia pustaka.

- Program: kode tingkat atasnya memanggil sesuatu (selain di dalam assignment
  atau `untuk`, cara lazim pustaka mengisi tabel), dan ia disebut di baris
  perintah atau (mode direktori) tidak diimpor berkas lain. Blok
  `jika __nama__ == "__utama__"` hanya menjadikannya program bila berkas itu
  disebut di baris perintah.
- Uji/contoh: memuat fungsi `uji_*`, namanya berawalan `uji_`/`test_`, atau
  berada di direktori `uji`, `tests`, `test`, `contoh`, `examples`. Pemakaiannya
  dihitung, tetapi modul yang hanya dijangkau dari sana tetap pustaka.
- Selalu pustaka: berkas bertanda `# periksa: pustaka`; pustaka standar;
  berkas masuk paket (`<nama>.idk` di sebelah `indonesiaku.toml` yang
  `nama`-nya sama) dalam mode direktori.
- Berkas di luar proyek (pustaka standar, `.indk_paket/`, `INDK_PATH`) dibaca
  untuk mencari pemakaian, tidak pernah dilaporkan.

### Resolusi

- `impor m`, `impor a.b sebagai c`, `dari m impor x sebagai y`, dan
  `impor "berkas.idk"` (isinya menempati ruang nama pengimpor) memakai pencari
  modul VM yang sama, bukan tiruannya.
- `m.x` menandai `x` di modul itu. Modul yang dipakai sebagai nilai
  (`ambil_atribut(m, nama)`, `f(m)`, `n = m`) membuat **seluruh** isinya
  dianggap dipakai. Itu satu-satunya jalan refleksi ke simbol global: bahasa
  tidak punya `eval`, `globals()`, atau impor lewat teks. Karena itu isi
  literal teks tidak perlu ditebak.
- Parameter dan lokal implisit (K3) membayangi global. Lokal `variabel` di
  dalam blok tidak dimodelkan; akibatnya hanya temuan yang terlewat.
- Modul yang tidak ditemukan menghasilkan `catatan:`, bukan temuan.
  Bila yang hilang itu `impor "berkas.idk"`, semua nama di ruang nama itu
  dianggap terpakai, karena berkas tersebut berbagi ruang nama.
- "Efek samping saat dimuat" = pernyataan tingkat atas selain definisi, impor,
  dan `x = nilai` tanpa panggilan; termasuk `m.d[0] = 1` serta panggilan atau
  dekorator di badan kelas. Kelas seperti itu juga tidak dilaporkan.

## 4. Pengabaian eksplisit

```indonesiaku
# periksa: abai -- dipanggil aplikasi C lewat indk.h
fungsi dari_host() { kembalikan 1 }

impor pendaftaran  # periksa: abai
```

Komentar di baris deklarasi, atau berdiri sendiri tepat sebelum deklarasi.
Teks setelahnya bebas (alasan). Simbol yang diabaikan menjadi akar, jadi yang
dipakainya tidak ikut dilaporkan. `# periksa: pustaka` di baris mana pun
menandai seluruh berkas sebagai pustaka. Keduanya tidak berpengaruh pada
`indk periksa` biasa.

## 5. Keluaran

```text
toko.idk:12  peringatan: fungsi 'lama' tidak pernah dipakai; hapus, atau tandai '# periksa: abai'
1 temuan
```

Stderr, urut berkas lalu baris, pemisah jalur `/` di semua OS. Dua alasan:
"tidak pernah dipakai" dan "hanya dipakai kode yang juga tidak terpakai". Kode
keluar sama dengan linter lama: 0, 1, 65 (sintaks), 64 (pemakaian), 66 (jalur
tidak ada). Ini bukan galat kompilasi: `indk program.idk` tidak terpengaruh.

## 6. Implementasi

| Bagian | Perubahan |
|---|---|
| `src/periksa.c`, `.h` | baru: token -> simbol, pemakaian, graf, laporan |
| `src/vm.c`, `.h` | membuka pencari modul dan pembaca sumber yang sudah ada |
| `src/compiler.c`, `.h` | akses baca ke temuan lokal per indeks |
| `src/main.c` | cabang `--produksi` di perintah `periksa` + satu baris bantuan |

Setiap berkas proyek dikompilasi dulu, jadi penjelajah token hanya melihat
sumber yang sah dan temuan lokal datang dari linter lama.

## 7. Pengujian

- `tests/lint/produksi/<kasus>/`: `utama.idk` (atau `argumen`) + `harapan.lint`,
  dijalankan `tests/test_lint.sh` di ketiga OS. Positif dan negatif untuk tiap
  baris tabel di atas, lintas berkas, siklus impor, dan pengabaian.
- Regresi `indk periksa` biasa: keluaran dan kode keluar biner lama dan baru
  dibandingkan pada seluruh `.idk` di repo.
- `examples/` dan `pustaka/`: setiap peringatan diperiksa dengan tangan.
- Build ASan/UBSan dengan `DEBUG_STRESS_GC`; uji LSP.

## 8. Alternatif yang ditolak

- **Mengubah `indk periksa`**: dilarang roadmap langkah 6.
- **Kait di `compiler.c`**: resolusi lokalnya tepat, tetapi menambah belasan
  titik di kompilator sekali-lintas yang juga dipakai saat menjalankan program.
- **Melaporkan metode**: tanpa tipe statis hampir semuanya tebakan.
- **Opsi ketat / galat default**: menunggu keputusan v2.0.

## 9. Hasil

- Keluaran dan kode keluar `indk periksa` biasa identik antara biner lama dan
  baru pada 438 berkas `.idk` di repo.
- `pustaka/`: 5 temuan, semuanya kode mati sungguhan (impor `bita` dan `db`,
  fungsi `_t_baris_pada`, parameter `versi` dan `letak`). `examples/`: 36
  temuan, semuanya benar tidak dipakai; kebanyakan nilai yang sengaja dibuang
  untuk memancing galat dan `impor m` ganda di samping `dari m impor ...`.
  Tidak ada yang diperbaiki di sini: itu di luar lingkup perubahan ini.
- Waktu: `pustaka/` 0,25 detik, `examples/` 0,4 detik; proyek sintetis 300
  modul, 30.000 fungsi, 150.000 baris 0,5 detik (Windows, satu mesin).
- Belum ada: opsi ketat, metode, diagnostik produksi di LSP.
