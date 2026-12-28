<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Perbaikan: `validasi` dan desimal di luar int64

- **Status:** selesai
- **Target versi:** 1.9.0
- **Pemilik:** temuan validasi REST API (milestone lintas fase di ROADMAP)

## 1. Masalah

```indonesiaku
impor validasi
validasi.periksa({"n": 1e30}, {"n": {"tipe": "bulat"}})
# ke_bulat() melebihi jangkauan bilangan bulat
```

`periksa()` berjanji mengumpulkan galat, bukan menaikkannya karena isi masukan.
`1e999` (takhingga) sudah ditolak dengan benar; nilai berhingga di atas int64 tidak.

## 2. Perbaikan

`adalah_bulat()` menangkap kegagalan `ke_bulat()` untuk angka, seperti yang sudah
dilakukannya untuk teks. Hasil untuk nilai lain tidak berubah.

## 3. Pengujian

Golden `pustaka_validasi`: `1e30` dan `-1e30` menghasilkan pesan "harus bilangan
bulat" yang sama dengan `1e999`.
