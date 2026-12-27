// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Hak cipta tercatat di DJKI, No. Pencatatan 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Boleh dipakai, diubah, dan dikontribusikan menurut LICENSE; pertahankan pemberitahuan ini.

#ifndef indonesiaku_format_h
#define indonesiaku_format_h

// indk rapikan. Returns a malloc'd string the caller must free, or NULL on a
// scan error. Works from the token stream only -- no parser, no AST.
char* formatSource(const char* source);

#endif
