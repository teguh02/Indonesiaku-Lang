<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: Klien Redis (Fase 21 langkah 3, V1)

- **Status:** selesai (V1; yang ditunda di §7)
- **Target versi:** 1.16.0-rc.1 (V1 boleh masuk rilis minor lebih awal)
- **Pemilik:** Teguh Rijanandi

## 1. Masalah

Aplikasi web Indonesiaku belum punya cache bersama, penghitung lintas proses,
atau data ber-TTL. Satu-satunya jalan adalah merakit perintah Redis sendiri di
atas soket, dan versi yang paling mudah ditulis adalah yang berbahaya:

```indonesiaku
# Salah: nama dari pengguna berisi "\r\nFLUSHALL\r\n" menjadi perintah kedua.
soket_tulis(s, "SET nama " + nama + "\r\n")
# Salah: satu soket_baca dianggap satu balasan.
balasan = soket_baca(s)
```

## 2. API

Modul namespace `redis`, Indonesiaku murni (tanpa hiredis, tanpa kode C),
mengikuti pola `pustaka/pg.idk` dan `pustaka/my.idk`:

```indonesiaku
impor redis
dari redis impor GalatRedis

r = redis.sambung({"host": "127.0.0.1", "port": 6379, "sandi": "...",
                   "basisdata": 0, "tls": salah, "batas_waktu": 5})
r.simpan("halo", "dunia", ttl=60)
cetak(r.ambil("halo"))
r.perintah("SETRANGE", ["halo", 0, "H"])          # perintah apa pun
r.pipa([["INCR", "a"], ["GET", "a"]])

tembolok = redis.Tembolok(r, "toko", ttl=300)
produk = tembolok.ingat("produk:7", fungsi() { kembalikan muat_dari_db(7) })
```

| Kelompok | Metode |
|---|---|
| koneksi | `sambung`, `tutup`, `sambung_ulang`, `hidup`, `ping`, `dengan ... sebagai` |
| teks | `ambil`, `ambil_bita`, `simpan`, `ambil_banyak`, `simpan_banyak` |
| kunci | `hapus`, `ada`, `kedaluwarsa`, `sisa_umur`, `abadikan` |
| penghitung | `naik`, `turun` |
| hash | `hash_simpan`, `hash_ambil`, `hash_semua`, `hash_hapus`, `hash_ada`, `hash_naik` |
| daftar | `dorong_kiri`, `dorong_kanan`, `cabut_kiri`, `cabut_kanan`, `irisan_daftar`, `panjang_daftar` |
| umum | `perintah`, `pipa` |
| cache | `Tembolok(klien, ruang, ttl, toleran)`: `ingat`, `ambil`, `simpan`, `hapus` |
| codec | `enkode`, `Pembaca` (untuk tes dan pemakaian lanjut) |

## 3. Semantik

- **Injeksi mustahil.** Perintah hanya dikirim sebagai larik RESP berisi
  argumen berawalan panjang byte. Tidak ada jalur perintah inline.
- **Nilai argumen**: teks (UTF-8), angka, atau daftar bita. `kosong`, logika,
  kamus dan lainnya -> `GalatTipe`; mengubahnya diam-diam menjadi teks
  `"kosong"` adalah kerusakan data.
- **Balasan** dibaca sebagai bita, karena UTF-8 bisa terbelah di antara dua
  pembacaan soket. Bawaannya didekode menjadi teks; `bita=benar`
  mengembalikan daftar bita. Tipe hasil tidak pernah bergantung pada isi data:
  isi yang bukan UTF-8 di jalur teks -> `GalatDekodeRedis`, dan koneksi tetap
  utuh karena balasannya sudah habis dibaca.
- **Batas**: `maks_balasan` (bawaan 16 MiB) membatasi jumlah bita satu balasan
  dan diperiksa pada kepala bulk, sebelum isinya dibaca; larik paling banyak
  1.048.576 elemen per balasan; sarang paling dalam 32; satu baris protokol
  paling panjang 64 KiB.
- **Koneksi rusak tidak dipakai lagi.** Putus, batas waktu, atau protokol
  rusak menutup soket saat itu juga; panggilan berikutnya menaikkan
  `GalatKoneksiRedis` sampai `sambung_ulang()` dipanggil. Tidak ada kirim ulang
  otomatis: klien tidak tahu apakah `INCR` yang gagal sudah dijalankan. Bita
  sisa di penyangga sebelum perintah baru juga dianggap protokol rusak.
- **Galat server** (`-ERR ...`) -> `GalatServerRedis` dengan `.kode`; koneksi
  tetap dipakai. Di dalam `pipa()` dan `EXEC` galat menjadi *nilai* di
  posisinya, supaya hasil perintah lain tidak hilang.
- **Sandi tidak bocor.** Sebagian server menggemakan argumen di pesan galat
  (`unknown command 'AUTH', with args beginning with: ...`). Karena itu untuk
  `AUTH`, `ACL`, `CONFIG` dan `MIGRATE` hanya kode galat yang diteruskan, dan
  kemunculan sandi di pesan lain disamarkan.
- **Perintah yang mengubah aliran balasan** (`SUBSCRIBE`, `MONITOR`, `HELLO`,
  `CLIENT REPLY`, ...) ditolak: satu perintah tidak lagi berarti satu balasan.
  `RESET` juga ditolak karena diam-diam melepas AUTH dan `SELECT`.
- **`Tembolok`** menyimpan JSON dengan kunci `ruang:kunci`; `kosong` yang
  di-cache berbeda dari tidak ada. TTL wajib. `toleran=benar` membuat Redis
  yang mati tidak mematikan aplikasi: nilai dihitung langsung, dan sambung
  ulang dicoba paling sering tiap 5 detik.
- `--sandbox`: `soket_sambung` sudah menolak (`GalatIzin`).

Hierarki: `GalatRedis < GalatOS`, lalu `GalatKoneksiRedis`,
`GalatProtokolRedis < GalatKoneksiRedis`, `GalatServerRedis`,
`GalatDekodeRedis`.

## 4. Rencana implementasi

| Bagian | Perubahan |
|---|---|
| `pustaka/redis.idk` | modul baru; tidak ada perubahan `src/` |
| `tests/bantu/redis_server_palsu.py` | server RESP palsu: balasan terbelah, galat, putus, bulk raksasa, TLS |
| `tests/redis_driver.sh` | uji server palsu + Redis sungguhan di Docker (melewati diri bila tidak ada) |

## 5. Pengujian

- Golden `examples/pustaka_redis.idk`: codec tanpa jaringan, termasuk setiap
  balasan dipecah per bita, daftar perintah terlarang, dan `Tembolok`.
- `tests/galat/redis_*`: tipe argumen salah, bulk raksasa, konfigurasi salah.
- `tests/redis_driver.sh`: server palsu dan `redis:7-alpine`.

## 6. Dampak dokumentasi & tooling

- [x] `website/panduan/07_PUSTAKA_STANDAR.md`
- [x] `CHANGELOG.md`, `docs/ROADMAP.md`, `docs/ANALISIS/02_PETA_FITUR_PYTHON.md`
- [x] `docs/TESTING/{WINDOWS,MACOS,LINUX}.md`
- [x] Tidak ada kata kunci/builtin baru, jadi ekstensi VS Code tidak berubah.

## 7. Ditunda dan alasannya

- **Batas waktu membuka koneksi TCP.** `soket_sambung` belum punya batas waktu
  connect (celah yang sama tercatat di Fase 17). `batas_waktu` berlaku untuk
  setiap baca/tulis sesudah TCP tersambung, termasuk TLS dan AUTH. Perbaikannya
  di C dan berguna untuk semua klien, jadi bukan bagian modul ini.
- **Session store.** `token_csrf()` di `pustaka/web.idk` mengubah kamus hasil
  `toko.ambil(sid)` di tempat dan mengandalkan perubahan itu tersimpan. Toko
  Redis mengembalikan salinan, sehingga token CSRF hilang setiap permintaan.
  Butuh metode simpan di kontrak toko, yaitu perubahan `web.idk`.
- **Pooling.** Server web melayani satu permintaan pada satu waktu; satu
  koneksi sudah cukup sampai ada pekerja paralel (Fase 20).
- Pub/Sub, RESP3, Cluster, Sentinel, URL `redis://`.

## 8. Risiko

Bita direpresentasikan sebagai daftar bulat (~16 byte per bita), jadi balasan
16 MiB memakai ratusan MB. Itu alasan batas bawaannya bukan 512 MB milik Redis.

Ditemukan saat menguji, di luar modul ini: di Linux `soket_tulis()` ke koneksi
yang sudah di-reset lawan mematikan proses lewat `SIGPIPE` (kode keluar 141),
bukan menaikkan galat. Ini cacat lama di `src/native.c` yang juga mengenai
server web; diperbaiki terpisah.
