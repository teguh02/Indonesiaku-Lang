// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// tata_letak.c — kontrak ABI API embedding, diperiksa oleh kompiler.
//
// Berkas ini tidak dijalankan. Ia gagal DIKOMPILASI bila tanda tangan fungsi,
// nilai enum, atau tata letak Value berubah. Bila ia merah, jangan sesuaikan
// angkanya begitu saja: baca docs/KEBIJAKAN_ABI.md, karena perubahan itu
// memutus program yang sudah dikompilasi terhadap libindk.a lama.

#include <stddef.h>
#include <stdint.h>

#include "indk.h"

#define PASTI(syarat, pesan) _Static_assert(syarat, pesan)
#define TIPE(ungkapan, tipe) \
    PASTI(_Generic((ungkapan), tipe: 1, default: 0), "tanda tangan berubah: " #ungkapan)

typedef Value (*FungsiHost)(int, Value*);

// API 1.0
TIPE(&indk_mulai, void (*)(void));
TIPE(&indk_selesai, void (*)(void));
TIPE(&indk_versi, const char* (*)(void));
TIPE(&indk_jalankan, IndkHasil (*)(const char*));
TIPE(&indk_jalankan_berkas, IndkHasil (*)(const char*));
TIPE(&indk_daftar_fungsi, void (*)(const char*, FungsiHost));
TIPE(&indk_ambil_global_teks, bool (*)(const char*, char*, size_t));
TIPE((IndkFungsiC)0, FungsiHost);
// API 1.1
TIPE(&indk_api_versi, int (*)(void));

PASTI(INDK_OK == 0, "INDK_OK berubah");
PASTI(INDK_GALAT_KOMPILASI == 1, "INDK_GALAT_KOMPILASI berubah");
PASTI(INDK_GALAT_RUNTIME == 2, "INDK_GALAT_RUNTIME berubah");
PASTI(sizeof(IndkHasil) == 4, "ukuran IndkHasil berubah");

// Nilai tag ikut tertanam di program host lewat IS_*/..._VAL.
PASTI(VAL_BOOL == 0, "VAL_BOOL berubah");
PASTI(VAL_KOSONG == 1, "VAL_KOSONG berubah");
PASTI(VAL_NUMBER == 3, "VAL_NUMBER berubah");
PASTI(VAL_INT == 4, "VAL_INT berubah");
PASTI(VAL_OBJ == 5, "VAL_OBJ berubah");

PASTI(sizeof(ValueType) == 4, "ukuran ValueType berubah (-fshort-enums?)");
PASTI(offsetof(Value, type) == 0, "letak Value.type berubah");
// Dijamin hanya untuk platform 64-bit, satu-satunya yang dirilis.
#if UINTPTR_MAX == UINT64_MAX
PASTI(sizeof(Value) == 16, "ukuran Value berubah");
PASTI(offsetof(Value, as) == 8, "letak Value.as berubah");
#endif
TIPE(((Value*)0)->as.boolean, bool);
TIPE(((Value*)0)->as.number, double);
TIPE(((Value*)0)->as.integer, int64_t);

PASTI(INDK_API_VERSI == INDK_API_MAYOR * 1000 + INDK_API_MINOR,
      "rumus INDK_API_VERSI berubah");
