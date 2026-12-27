// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Hak cipta tercatat di DJKI, No. Pencatatan 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Boleh dipakai, diubah, dan dikontribusikan menurut LICENSE; pertahankan pemberitahuan ini.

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

#endif
