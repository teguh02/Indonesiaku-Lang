// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

#ifndef indonesiaku_periksa_h
#define indonesiaku_periksa_h

// indk periksa --produksi <berkas|direktori>...
// Cari fungsi, kelas, impor, global, parameter, dan lokal yang tidak
// terjangkau dari titik masuk, lintas berkas. Hanya membaca sumber; program
// tidak dijalankan. Aturan tiap kategori ada di
// docs/RENCANA_FITUR/selesai/pemeriksaan_simbol_tidak_dipakai.md.
// Kode keluar: 0 bersih, 1 ada temuan, 64 pemakaian, 65 sintaks, 66 jalur.
int periksaProduksi(int jumlah, const char* const* sasaran);

#endif
