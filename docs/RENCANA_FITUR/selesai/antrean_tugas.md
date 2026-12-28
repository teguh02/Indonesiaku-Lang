<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: Antrean tugas latar belakang (Fase 21 langkah 5, V1)

- **Status:** selesai (V1; sisa di §7)
- **Target versi:** rilis minor berikutnya setelah 1.8.0
- **Pemilik:** maintainer Indonesiaku

## 1. Masalah

Server web Indonesiaku satu utas: penangan yang mengirim email atau mengolah
impor data membuat semua pengunjung lain menunggu, dan bila proses mati di
tengahnya pekerjaan itu hilang tanpa jejak. `penjadwal` tidak menolong: ia
tidak menyimpan apa pun ke disk dan hanya boleh satu proses.

Hasil audit komponen yang sudah ada:

| Komponen | Yang bisa dipakai | Batas |
|---|---|---|
| builtin `db_*` (SQLite 3.50.4) | satu pernyataan `UPDATE ... RETURNING` atomik antarproses; parameter `?` | `db_mulai` adalah `BEGIN` *deferred*: baca lalu tulis di dalamnya bisa gagal "locked", jadi klaim tidak memakainya |
| `db_batas_tunggu` | menunggu kunci proses lain | bawaan 0: langsung gagal |
| `pustaka/penjadwal.idk` | gaya jam/tidur yang bisa diganti, istilah `ulang`/`jeda_ulang`/`jeda_maks`, pemeriksa angka, waktu, dan teks galat | keadaannya di memori |
| `pustaka/json.idk` | muatan sebagai data murni | pengurai kuadratik pada teks non-ASCII, jadi ukuran muatan dibatasi |
| `pustaka/log.idk` | pencatatan | boleh gagal; tidak boleh mematikan pekerja |
| `waktu()` | detik epoch | presisi 1 detik; jam sistem bisa melompat |

## 2. Sintaks usulan (API)

Satu modul Indonesiaku murni, tanpa kata kunci atau builtin baru.

```indonesiaku
impor antrean

# di server web
q = antrean.Antrean("antrean.db")
id = q.masukkan("kirim_surel", {"pesanan": 17}, kunci = "surel-17")
q.masukkan("ingatkan", {"pesanan": 17}, tunda = 86400)

# di pekerja.idk, proses tersendiri; boleh dijalankan beberapa kali
p = antrean.Pekerja(antrean.Antrean("antrean.db"), sewa = 300)
p.tangani("kirim_surel", fungsi(t) { kirim(t.muatan["pesanan"]) }, ulang = 5)
p.jalankan(henti_bila = fungsi() { kembalikan ada_berkas("berhenti") })
```

## 3. Semantik

**Jaminan: at least once.** Tugas yang berhasil dimasukkan akan dikerjakan
sampai selesai atau berakhir di penampungan `mati`. Tugas yang sama **bisa
berjalan lebih dari sekali**: pekerja mati setelah pekerjaannya jadi tetapi
sebelum dilaporkan, atau sewanya habis selagi ia masih bekerja. *Exactly once*
tidak dijanjikan dan tidak mungkin dijanjikan untuk efek di luar basis data
antrean. Penangan harus idempoten; `t.id` tetap sama di setiap percobaan
sehingga bisa dipakai sebagai kunci idempotensi ke layanan luar.

**Keadaan.** `menunggu` → `berjalan` → `selesai`, kembali ke `menunggu` bila
gagal, atau `mati` bila jatah ulang habis.

Satu kolom `siap_pada` menentukan kapan tugas boleh diambil: waktu tunda atau
jeda ulang untuk `menunggu`, **akhir sewa** untuk `berjalan`, dan NULL untuk
yang sudah berakhir. Tugas milik pekerja mati karena itu diambil lagi oleh
kueri klaim yang sama; tidak ada proses pembersih yang bisa lupa dijalankan.

**Klaim** adalah satu pernyataan `UPDATE ... WHERE id = (SELECT ... LIMIT 1)
RETURNING ...`. SQLite memegang kunci tulis sejak awal pernyataan, jadi dua
proses tidak mungkin memilih baris yang sama. Setiap klaim mendapat token
acak; laporan selesai/gagal dan perpanjangan sewa hanya berlaku bila tokennya
masih cocok, sehingga pekerja yang sewanya sudah diambil alih tidak bisa
menimpa keadaan pemegang baru.

**Percobaan** dihitung saat klaim, bukan saat gagal. Tugas yang selalu
mematikan prosesnya (memori habis) karena itu juga kehabisan jatah dan masuk
`mati`, bukan berputar selamanya. Vonis itu memulihkan token pemegang
sebelumnya (`klaim_lama`): bila ia ternyata hanya lambat, laporannya tetap
berlaku, jadi pekerjaan yang jadi tidak tertinggal sebagai `mati`.

**Ulang.** Kebijakan melekat pada penangan (`tangani(..., ulang=3,
jeda_ulang=30, jeda_maks=3600)`), bukan pada baris, supaya perbaikan kode
berlaku untuk tugas yang sudah antre; percobaan yang sudah dijadwalkan tetap
dijalankan walau `ulang` diturunkan. Jeda `min(jeda_ulang * 2^(n-1),
jeda_maks)` dihitung dari saat gagal, sama dengan `penjadwal`.

**Pekerja hanya mengambil nama yang ia tangani.** Nama lain dibiarkan
menunggu, jadi pekerja versi lama tidak merusak tugas jenis baru, dan beban
bisa dibagi per jenis dengan menjalankan pekerja yang berbeda. Akibatnya nama
yang tidak ditangani siapa pun menunggu selamanya; `statistik()` memperlihatkannya
lewat `telat`.

**Kunci idempotensi** unik per nama. Memasukkan pasangan (nama, kunci) yang
sudah ada mengembalikan `id` lama tanpa mengubah apa pun, termasuk bila sudah
`selesai` atau `mati`. Kunci dilupakan saat barisnya dihapus `bersihkan()`.

**Muatan** adalah data JSON, paling besar 16 KB dan 100 tingkat sarang. Tidak ada kode yang pernah
dibangun atau dijalankan dari muatan; nama hanya dicocokkan ke kamus penangan
yang didaftarkan program. Muatan yang tidak bisa diurai langsung `mati`:
mengulangnya tidak akan mengubah hasil.

**Berhenti rapi.** `p.berhenti()` dari penangan, atau `henti_bila` yang
diperiksa sebelum setiap klaim: tugas yang sedang berjalan diselesaikan.
SIGTERM belum bisa ditangkap runtime; pekerja yang dibunuh aman, tugasnya
diambil lagi setelah sewa habis.

**Transaksi pemanggil.** `masukkan(..., koneksi = d)` menyisipkan lewat pegangan
`db_buka()` milik pemanggil ke berkas yang sama, sehingga tugas dan data
bisnisnya tersimpan bersama atau batal bersama.

**Galat.** `GalatAntrean` untuk salah pakai. Galat SQLite (berkas terkunci lebih
dari 60 detik bagi pekerja dan 5 detik bagi `masukkan()`, disk penuh) diteruskan apa adanya dan menghentikan pekerja; ia
tidak bisa bekerja tanpa basis datanya, dan pengawas proses yang memulainya lagi.

## 4. Rencana implementasi

| Bagian | Perubahan |
|---|---|
| `pustaka/antrean.idk` | baru; memakai `db_*`, `json`, `log`, `penjadwal` |
| C / compiler / VM | tidak ada |

## 5. Pengujian

- Golden dengan jam palsu: klaim, jeda berlipat dan batasnya, jatah habis,
  mengulang tugas mati, tunda, kunci, muatan rusak, sewa diambil alih, laporan
  basi ditolak, transaksi pemanggil, teks SQL di nama/muatan/kunci.
- `tests/galat/antrean_*`: salah pakai.
- `tests/antrean_pekerja.sh` (Linux, macOS, Windows lewat Git Bash): proses
  sungguhan berebut tugas, satu pekerja dibunuh di tengah tugas, berhenti lewat
  berkas penanda.
- `-DDEBUG_STRESS_GC` + ASan/UBSan untuk golden.

## 6. Dampak dokumentasi & tooling

- [x] `website/panduan/07_PUSTAKA_STANDAR.md` §2.42, `08_DEPLOYMENT.md` §8.12
- [x] `CHANGELOG.md`, `docs/ROADMAP.md`
- [x] `docs/TESTING/{WINDOWS,MACOS,LINUX}.md`
- [x] Editor: tidak perlu, tidak ada builtin/kata kunci baru
- [x] Berkas ini ke `selesai/`

## 7. Risiko, keputusan & sisa pekerjaan

- **Redis ditunda.** Klien Redis belum di-merge. Tidak dibuat antarmuka backend
  untuk satu implementasi; lapisan itu dirancang bila backend kedua ada.
- **Satu mesin.** Kunci berkas SQLite tidak andal di sistem berkas jaringan.
  Penulisan juga serial: cocok untuk puluhan tugas per detik, bukan ribuan.
- **Detak otomatis tidak ada.** VM satu utas tidak bisa memperpanjang sewa
  selagi penangan berjalan; penangan panjang memanggil `t.perpanjang()`.
- **Tugas macet** tidak bisa dihentikan pekerjanya sendiri. Pekerja lain
  mengambilnya setelah sewa habis.
- **Lompatan jam sistem** ke depan membuat sewa habis lebih awal (tugas bisa
  ganda); ke belakang membuat tugas menunggu lebih lama.
- **Prioritas, berhenti oleh SIGTERM, dan metrik Prometheus** belum ada.
