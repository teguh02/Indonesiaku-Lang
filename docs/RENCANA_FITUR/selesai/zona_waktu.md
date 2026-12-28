<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: Zona waktu bernama (IANA) dan DST (Fase 19 langkah 4)

- **Status:** selesai
- **Target versi:** rilis minor berikutnya
- **Pemilik:** maintainer Indonesiaku

## 1. Masalah

`pustaka/tanggal_waktu.idk` hanya mengenal UTC dan offset tetap. Itu tepat
untuk WIB/WITA/WIT hari ini, tetapi "jam 09.00 di New York pada 1 Juli" atau
"stempel UTC ini jam berapa di London" harus dihitung sendiri, dan jawabannya
salah dua kali setahun. `urai_offset("Asia/Jakarta")` melempar `GalatTanggal`.

## 2. API

Modul baru `zona_waktu`; tidak ada kata kunci atau builtin baru.

```indonesiaku
impor tanggal_waktu
impor zona_waktu

ny = zona_waktu.zona("America/New_York")
cetak(ny.ubah(tanggal_waktu.dari_iso("2026-07-01T00:00:00Z")))   # 2026-06-30T20:00:00-04:00
w = ny.buat(2026, 7, 1, 9)                                       # 2026-07-01T09:00:00-04:00
cetak(ny.singkatan(w), ny.offset_detik(w))                       # EDT -14400
cetak(ny.status(tanggal_waktu.buat(2026, 3, 8, 2, 30)))          # tidak_ada
```

`zona(nama, sumber)`, `daftar_zona()`, `versi_data()`, `GalatZona`; metode
`Zona`: `ubah`, `sekarang`, `buat`, `lokal`, `status`, `singkatan`,
`offset_detik`; bidang `nama` dan `sumber`.

## 3. Semantik

- **Hasil adalah `TanggalWaktu` biasa** dengan offset pada saat itu, dan tidak
  mengingat zonanya. Python menyimpan `tzinfo` di objeknya, sehingga
  `+ timedelta(days=1)` berarti jam dinding, bukan 24 jam. Di sini `tambah()`
  selalu waktu berjalan; aritmetika jam dinding ditulis eksplisit lewat waktu
  naif lalu `zona.lokal()`.
- **Ambigu dan tidak ada** mengikuti `fold` Python lewat `lipatan`:

  | Jam dinding | `lipatan=0` (bawaan) | `lipatan=1` |
  |---|---|---|
  | tunggal | satu-satunya | sama |
  | ambigu (jam mundur) | kejadian pertama | kejadian kedua |
  | tidak ada (jam maju) | offset sebelum geser: maju selebar celah | offset sesudah geser: mundur selebar celah |

  Titik waktunya sama dengan Python; bedanya, untuk jam yang tidak ada Python
  menyimpan jam dinding mustahil itu, sedangkan `buat()` mengembalikan jam yang
  sungguh ada. `status(w)` memberi `"tunggal"`, `"ambigu"`, atau
  `"tidak_ada"` bagi aplikasi yang harus menolak.
- **Offset berdetik.** Waktu setempat lama tidak genap semenit (Jakarta
  +07:07:12 sampai 1923; Liberia -00:44:30 sampai 1972). `TanggalWaktu` mendapat
  bidang `offset_detik` yang persis; `offset` tetap menit (dibulatkan ke bawah).
  `iso()` menulis `+07:07:12` dan `dari_iso()` menerimanya, seperti Python.
  `urai_offset()` publik tetap menolaknya karena hasilnya menit. TOML dan
  header `Date` email tidak punya bentuk itu, jadi keduanya menulis UTC.
- **Setelah transisi terakhir** berlaku aturan POSIX di kaki TZif, jadi tahun
  2038 sampai 9999 dihitung menurut aturan hari ini. Sebelum transisi pertama
  berlaku tipe ke-0 (waktu setempat).
- Tidak ada `dst()`: penanda DST berbeda antarkemasan tzdata untuk Dublin dan
  Maroko (`rearguard`), padahal offset dan singkatannya sama.

## 4. Sumber data

1. `/usr/share/zoneinfo` (TZif) di Linux dan macOS: diperbarui bersama sistem.
   Kebijakannya sama dengan `zoneinfo` Python. Dilewati di Windows: jalur itu
   di sana menunjuk folder di akar drive yang bisa dibuat pengguna lain.
2. `pustaka/zona_data.idk`: seluruh nama tzdb sebagai teks ringkas (225 KB),
   dimuat hanya bila sumber pertama tidak punya. Berbentuk modul supaya
   ditemukan lewat jalur impor pustaka yang sama di semua paket.

Data bawaan: **tzdb 2026e**, domain publik, diolah dari paket Ubuntu `tzdata`
2026e-0ubuntu0.24.04.1. Riwayat sebelum 1970 bisa berbeda dari kemasan lain
(paket `tzdata` PyPI, macOS). Terdaftar di `REUSE.toml`; asal dan hash-nya di
`pustaka/ZONA_DATA_PROVENANCE.md`, diperiksa CI dan masuk SBOM.

**Memperbarui** (tzdb terbit beberapa kali setahun): di Debian/Ubuntu dengan
paket `tzdata` terbaru jalankan `python3 tools/perbarui_zona.py`, baca
diff-nya, lalu `bash tests/zona_waktu.sh`. `--periksa` membandingkan tanpa
menulis. Skrip menulis ulang catatan asal dan hash itu juga, dan tidak
mengunduh apa pun.

**Keamanan:** nama hanya boleh huruf ASCII, angka, `_ + - /`, tanpa bagian
kosong, paling panjang 64. Titik tidak pernah lolos sehingga `../` mustahil.
Berkas harus berawalan `TZif`. Di sistem berkas yang tidak peka huruf (macOS),
nama yang hanya beda huruf besar/kecil tetap ditolak, sama seperti di Linux.

## 5. Berkas tersentuh

`pustaka/zona_waktu.idk`, `pustaka/zona_data.idk`, `tools/perbarui_zona.py`
(baru); `pustaka/tanggal_waktu.idk` (offset berdetik); `pustaka/toml.idk` dan
`pustaka/surel_pesan.idk` (menulis offset berdetik sebagai UTC);
`pustaka/penjadwal.idk` (mempertahankan offset berdetik); `REUSE.toml`.
Tidak ada perubahan C.

## 6. Pengujian

- Golden `pustaka_zona_waktu`: WIB/WITA/WIT, New York, London, Lord Howe,
  sebelum 1970, sesudah 2037, `lipatan`, `status`, nama berbahaya. Memakai
  `sumber="bawaan"` agar tidak bergantung pada tzdata mesin.
- Galat: `zona_tidak_dikenal`.
- `tests/zona_waktu.sh`: pembandingan acak dengan `zoneinfo` Python untuk
  semua nama, kedua sumber, dua arah, berpusat di sekitar pergeseran; lalu
  golden diulang dengan `--sandbox`. Bila tzdata mesin sama dengan asal data
  bawaan, data bawaan dibandingkan langsung dengan berkas sistemnya.

## 7. Risiko dan alternatif

- Data bawaan menjadi usang bila tidak diperbarui: hanya memengaruhi zona yang
  aturannya berubah setelah 2026e, dan hanya di Windows atau image tanpa
  tzdata. `versi_data()` menampilkannya.
- API zona Windows (registry) tidak dipakai: namanya bukan IANA, riwayatnya
  pendek, dan butuh kode C.
- Mengompilasi `tzdata.zi` saat berjalan lebih kecil (114 KB), tetapi berarti
  menulis ulang `zic` dalam `.idk`.
- `penjadwal` (cron) masih memakai offset tetap; zona di sana pekerjaan sendiri.
