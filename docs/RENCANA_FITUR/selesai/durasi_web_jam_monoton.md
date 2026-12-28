<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Perbaikan: durasi permintaan web memakai jam monoton

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** pemeliharaan modul `web`

## 1. Masalah

`app.pantau()` dan log akses mengukur durasi dengan `jam()`, yaitu waktu CPU.
Penangan yang menunggu database atau layanan lain hampir tidak memakai CPU, jadi
permintaan 300 ms tercatat mendekati 0. `waktu()` bukan pengganti: satuannya
detik bulat dan ikut melompat saat jam sistem diubah.

## 2. Perubahan

- `sistemJamMonoton()` di `src/sistem.c`: `QueryPerformanceCounter` di Windows,
  `clock_gettime(CLOCK_MONOTONIC)` di POSIX.
- Native internal `_jam_monoton()`, dipakai `tangani()`, `jalankan()`, dan
  `_catat()` di `pustaka/web.idk`. Tidak ada builtin publik baru, dan `jam()`
  tidak berubah.

## 3. Pengujian

- `tests/web_pantau_server.sh`: rute yang menunggu 0,3 detik harus tercatat di
  jumlah histogram, di bucket yang benar, dan di `durasi_ms` pada log. Ketiganya
  gagal dengan `web.idk` lama.
- `OBS-03` di ketiga berkas `docs/TESTING/`.

## 4. Risiko

Durasi yang dilaporkan naik ke nilai sebenarnya, sehingga ambang peringatan yang
disetel dari angka lama mungkin perlu disesuaikan. Bentuk metrik tidak berubah.
