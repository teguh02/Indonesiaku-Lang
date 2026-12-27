<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->
# Rencana Fitur: Penjadwal tugas (Fase 21 langkah 6, V1)

- **Status:** selesai (V1; sisa di §7)
- **Target versi:** rilis minor berikutnya setelah 1.8.0
- **Pemilik:** maintainer Indonesiaku

## 1. Masalah

Aplikasi web butuh pekerjaan berkala (hapus sesi kedaluwarsa, laporan harian,
cadangan). Hari ini satu-satunya cara adalah gelung `selagi benar { ...
henti(60) }` buatan sendiri, yang bergeser sedikit demi sedikit, mati pada
galat pertama, dan tidak bisa diuji tanpa benar-benar menunggu.

Hasil audit komponen yang sudah ada:

| Komponen | Yang bisa dipakai | Batas |
|---|---|---|
| `waktu()` | detik epoch UTC | presisi 1 detik (dipotong), bisa mundur bila jam sistem dikoreksi |
| `henti(detik)` | tidur | di POSIX memakai `usleep` dengan `unsigned int`: di atas ±4294 detik meluap, jadi tidur harus dipotong-potong |
| `pustaka/tanggal_waktu.idk` | kalender, offset tetap, `dari_iso` | tanpa zona IANA/DST |
| `pustaka/log.idk` | pencatatan ke stderr/berkas, JSON | menulis ke berkas bisa gagal; tidak boleh mematikan penjadwal |
| `pustaka/db.idk` / SQLite | klaim lewat kunci unik | lihat §7: tidak cukup untuk kunci lintas proses yang benar |
| jam palsu (Fase 25) | belum ada | penjadwal menerima fungsi jam dan tidur dari luar |

### Yang bisa dan tidak bisa dijanjikan VM satu utas

**Bisa:** tugas berjalan berurutan dalam satu proses; dua tugas tidak pernah
berjalan bersamaan; sebuah tugas tidak pernah menindih dirinya sendiri; galat
satu tugas tidak menghentikan tugas lain; tugas tidak pernah mulai sebelum
waktunya.

**Tidak bisa:**
- Mulai tepat waktu bila tugas lain sedang berjalan. Tugas 10 menit menunda
  semua tugas lain 10 menit; itulah gunanya kebijakan misfire.
- Menghentikan tugas yang macet. Tidak ada batas waktu per tugas; pakai batas
  waktu soket/proses di dalam tugas itu.
- Berjalan di dalam proses yang sama dengan `app.jalankan()`; keduanya
  memblokir. Penjadwal adalah proses tersendiri.
- Berhenti anggun oleh SIGTERM/Ctrl+C (runtime belum menangkap sinyal).
- Mengingat apa pun setelah proses mati. Jadwal yang lewat selagi proses mati
  tidak dikejar, dan percobaan ulang yang tertunda hilang.
- *Exactly once*. Proses yang mati di tengah tugas tidak tahu sampai di mana.
  Tugas harus idempoten.

## 2. Sintaks usulan (API)

Satu modul Indonesiaku murni, tanpa kata kunci atau builtin baru.

```indonesiaku
impor penjadwal

p = penjadwal.Penjadwal()
p.tambah("laporan", penjadwal.Cron("0 6 * * 1-5", "+07:00"), buat_laporan,
         misfire = "sekali", ulang = 3, jeda_ulang = 30, jeda_maks = 600)
p.tambah("bersih", penjadwal.Setiap(900), hapus_sesi, misfire = "lewati")
p.tambah("migrasi", penjadwal.Sekali("2027-01-01T00:00:00+07:00"), migrasi)
p.jalankan()                          # gelung; berhenti lewat p.berhenti()
gagal = p.jalankan_jatuh_tempo()      # dari cron sistem, sekali per menit
```

- Perhitungan murni: `jadwal.berikutnya(w)` menerima dan mengembalikan
  `TanggalWaktu`, tidak membaca jam.
- Jam dan tidur dapat diganti: `Penjadwal(jam = f, tidur = g)`.
- `p.daftar_tugas()` memberi keadaan setiap tugas.

## 3. Semantik

**Jadwal.** `berikutnya(w)` selalu *setelah* `w` (bukan sama dengan), presisi
detik; `kosong` bila tidak ada lagi.

- `Sekali(kapan)`: `TanggalWaktu` ber-offset atau teks ISO 8601 ber-offset.
  Waktu naif ditolak.
- `Setiap(detik, mulai=)`: kisi tetap `mulai + n * detik`. Tanpa `mulai`, kisi
  berpangkal epoch UTC, jadi `Setiap(3600)` jatuh di jam bulat dan proses yang
  dimulai ulang memakai kisi yang sama. Kisi tidak bergeser karena lama tugas.
- `Cron(ekspresi, offset)`: `offset` **wajib**. Bawaan UTC diam-diam adalah
  jebakan tujuh jam bagi pengguna Indonesia.

**Ekspresi cron.** Lima field `menit jam tanggal bulan hari` dengan `*`,
angka, `a-b`, daftar koma, `*/n`, `a-b/n`. Hari 0 dan 7 = Minggu. Mengikuti
Vixie cron: bila `tanggal` dan `hari` keduanya dibatasi, cukup salah satu yang
cocok; field yang diawali `*` (termasuk `*/2`) tidak dihitung membatasi.
Ditolak dengan pesan yang menyebut nama field: jumlah field salah, bukan
angka, di luar rentang, rentang terbalik, langkah 0 atau lebih besar daripada
nilai maksimum field, `5/15` (ambigu antar-implementasi), nama hari/bulan,
`@daily`, dan tanggal yang tidak pernah ada (`0 0 30 2 *`).

**Pemilihan tugas.** Selalu tugas dengan waktu jatuh tempo paling awal; seri
diputus oleh urutan pendaftaran. Jam dibaca lagi sebelum tiap tugas.

**Misfire.** Tugas terlambat bila mulai lebih dari `toleransi` detik (bawaan
60) setelah waktunya.
- `"sekali"` (bawaan): jalankan satu kali, berapa pun jadwal yang terlewat.
- `"lewati"`: buang jadwal yang terlalu lama; jalankan hanya jadwal terakhir
  yang masih dalam toleransi, bila ada.

Tidak ada kebijakan "kejar semua". Setelah tugas selesai, jadwal berikutnya
dihitung dari saat tugas itu **mulai**.

**Percobaan ulang.** Galat apa pun dari tugas → coba lagi hingga `ulang` kali
dengan jeda `min(jeda_ulang * 2^(n-1), jeda_maks)`. Menunggu percobaan ulang
tidak menahan tugas lain. Jadwal yang lewat selama rangkaian percobaan
digabung ke rangkaian itu.

**Berhenti.** `p.berhenti()` dari dalam tugas: tugas itu selesai, tidak ada
tugas lain yang dimulai, `jalankan()` kembali. `jalankan()` juga kembali bila
tidak ada lagi jadwal.

**`jalankan_jatuh_tempo()`.** Tanpa ingatan antarproses, jadi "jatuh tempo"
berarti: punya jadwal di jendela 60 detik `(awal menit ini - 60, awal menit
ini]`. Setiap saat masuk tepat satu jendela, tugas tidak pernah lebih awal,
dan jendela tidak bergantung pada detik ke berapa cron memulai proses.
Percobaan ulang ditunggu di dalam proses itu, dan
`misfire` tidak berlaku: proses berikutnya tidak akan mengambil jadwal yang
dibuang. Mengembalikan daftar nama tugas
yang gagal atau tidak sempat selesai karena `berhenti()`, untuk kode keluar.

**Galat.** `GalatPenjadwal` untuk semua kesalahan pemakaian, dilempar saat
pendaftaran, bukan saat jatuh tempo.

## 4. Rencana implementasi

| Bagian | Perubahan |
|---|---|
| `pustaka/penjadwal.idk` | baru; memakai `tanggal_waktu` dan `log` |
| C / compiler / VM | tidak ada |

## 5. Pengujian

- Golden `examples/pustaka_penjadwal.idk` (perhitungan jadwal) dan
  `examples/pustaka_penjadwal_gelung.idk` (gelung dengan jam palsu): akhir
  bulan, 29 Februari, 2100 bukan kabisat, pergantian tahun, langkah tumpang
  tindih, misfire, percobaan ulang, berhenti, cron sistem.
- `tests/galat/penjadwal_cron_*`: ekspresi tidak sah.
- Pembanding independen saat pengembangan: skrip Python yang memindai menit
  demi menit dengan `datetime`: 6.000 ekspresi, waktu awal dan offset acak,
  tanpa selisih.
- `-DDEBUG_STRESS_GC` untuk kedua golden.

## 6. Dampak dokumentasi & tooling

- [x] `website/panduan/07_PUSTAKA_STANDAR.md`, `08_DEPLOYMENT.md`
- [x] `CHANGELOG.md`, `docs/ROADMAP.md`
- [x] `docs/TESTING/{WINDOWS,MACOS,LINUX}.md`
- [x] Editor: tidak perlu, tidak ada builtin/kata kunci baru
- [x] Berkas ini ke `selesai/`

## 7. Risiko, keputusan & sisa pekerjaan

- **Zona IANA dan DST ditunda.** Butuh basis data tzdb yang terawat (lihat
  `selesai/validasi_tanggal_xml.md` §7). Penjadwalan di zona ber-DST juga
  perlu keputusan untuk jam yang hilang atau berulang. WIB/WITA/WIT tidak
  ber-DST, jadi offset tetap sudah tepat.
- **Kunci lintas proses ditunda.** Klaim `(tugas, jadwal)` lewat kunci unik
  SQLite memang kecil, tetapi tidak benar di sini: karena jadwal yang terlewat
  digabung, dua proses dapat mengklaim jadwal *berbeda* untuk pekerjaan yang
  sama dan keduanya berjalan. Kunci sewa butuh detak selama tugas berjalan,
  yang tidak mungkin di VM satu utas. **Hanya satu proses penjadwal yang boleh
  berjalan**; untuk cron sistem pakai `flock -n`.
- **Keadaan persisten ditunda** bersama antrean pekerjaan (langkah 5).
- **Jam sistem mundur:** jadwal berikutnya tidak dihitung ulang, jadi tugas
  menunggu sampai jam menyusul. Tidak ada jadwal yang berjalan dua kali.
