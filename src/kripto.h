// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

#ifndef indonesiaku_kripto_h
#define indonesiaku_kripto_h

#include "value.h"

// Native internal untuk pustaka/kripto.idk (Fase 18 V1). Semua primitif
// berasal dari mbedTLS yang di-vendor; berkas ini hanya validasi argumen,
// konversi daftar bita <-> buffer C, dan penghapusan (zeroize) buffer rahasia.
// Nama ber-awalan '_' karena API publiknya ada di modul `kripto`.

Value nativeFnKriptoAeadSegel(int argCount, Value* args);   // _kripto_aead_segel
Value nativeFnKriptoAeadBuka(int argCount, Value* args);    // _kripto_aead_buka
Value nativeFnKriptoHkdfSha256(int argCount, Value* args);  // _kripto_hkdf_sha256
Value nativeFnKriptoSama(int argCount, Value* args);        // _kripto_sama

// SHA-256 incremental. Keadaan mbedTLS disimpan sebagai daftar bita buram, jadi
// tidak perlu tipe objek VM baru dan keadaan lama tetap sah sesudah dilanjutkan.
Value nativeFnKriptoSha256Lanjut(int argCount, Value* args);  // _kripto_sha256_lanjut(keadaan | kosong, data)
Value nativeFnKriptoSha256Akhir(int argCount, Value* args);   // _kripto_sha256_akhir(keadaan) -> 32 bita

#endif
