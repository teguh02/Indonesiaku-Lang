// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

#ifndef indonesiaku_aliran_h
#define indonesiaku_aliran_h

// Incremental binary file I/O for Fase 23 (public API: pustaka/aliran.idk).
//
// The handle is the ordinary ObjFile of buka_berkas(), so closing on GC and
// formatting already work. Each call moves at most ALIRAN_BACA_MAKS bytes
// between the file and a daftar bita: a file of any size is processed with
// memory bounded by the chunk the program asks for.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "value.h"

// Strict RFC 3629 (no overlong forms, no surrogates, at most U+10FFFF).
// Shared with src/arsip.c, which validates entry names.
bool aliranUtf8Sah(const uint8_t* s, size_t n);

Value nativeFnAliranBuka(int argCount, Value* args);       // _aliran_buka(jalur, mode)
Value nativeFnAliranBaca(int argCount, Value* args);       // _aliran_baca(berkas, n)
Value nativeFnAliranBacaTeks(int argCount, Value* args);   // _aliran_baca_teks(berkas, n)
Value nativeFnAliranBacaBaris(int argCount, Value* args);  // _aliran_baca_baris(berkas, batas, mentah)
Value nativeFnAliranTulis(int argCount, Value* args);      // _aliran_tulis(berkas, data)
Value nativeFnAliranPosisi(int argCount, Value* args);     // _aliran_posisi(berkas)
Value nativeFnAliranPindah(int argCount, Value* args);     // _aliran_pindah(berkas, geser, asal)
Value nativeFnAliranSiram(int argCount, Value* args);      // _aliran_siram(berkas)
Value nativeFnAliranTutup(int argCount, Value* args);      // _aliran_tutup(berkas)

#endif
