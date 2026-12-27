// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

#ifndef indonesiaku_compiler_h
#define indonesiaku_compiler_h

#include "object.h"
#include "vm.h"

ObjFunction* compile(const char* source);
ObjFunction* compileInModule(const char* source, ObjModule* module);
void markCompilerRoots();

// Linter (indk periksa). Off by default so normal runs are unaffected.
void compilerSetLint(bool enabled);
int  compilerLintCount(void);
void compilerLintPrint(const char* path);
// Name (valid until the next lint run) and line of finding 0..count-1.
const char* compilerLintAt(int index, int* line);

#endif
