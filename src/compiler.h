// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Hak cipta tercatat di DJKI, No. Pencatatan 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Boleh dipakai, diubah, dan dikontribusikan menurut LICENSE; pertahankan pemberitahuan ini.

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

#endif
