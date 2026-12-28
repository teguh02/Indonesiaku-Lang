// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

#ifndef indonesiaku_sistem_h
#define indonesiaku_sistem_h

// Operating-system natives for Fase 6 gelombang C2: exit, stderr,
// environment, directories, and running other programs. Everything that
// lets a program look at or act on the machine beyond the files it was
// already allowed to open is refused under `indk --sandbox` (the web
// playground runs every program that way).

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "object.h"

// Called first thing in main(). On Windows it replaces argv with a UTF-8
// copy of the real (UTF-16) command line -- the ANSI argv turns characters
// outside the code page into '?' -- and switches an attached console to
// UTF-8 (restored at exit). Elsewhere it does nothing.
void sistemSiapkanProses(int* argc, const char*** argv);

// Every filesystem path inside the interpreter is UTF-8. These take such a
// path and use the wide-character API on Windows, where fopen()/remove()
// would read the bytes as the ANSI code page. Use them instead of the C
// library calls for any path that came from a user.
FILE* sistemBukaBerkas(const char* jalur, const char* mode);
// The same, but refuses a directory (fopen() of one succeeds on glibc) and
// raises GalatOS "fungsi(): 'jalur' <alasan>" instead of only returning NULL.
FILE* sistemBukaBerkasAtauGalat(const char* fungsi, const char* jalur, const char* mode);
int sistemHapusBerkas(const char* jalur);
// ada_berkas(): true when something that is not a directory exists at
// `jalur`. Asks the filesystem for metadata (stat / GetFileAttributesExW)
// instead of opening the file, so a file locked by another process or
// without read permission still counts as existing (T-W9).
bool sistemAdaBerkas(const char* jalur);
// Environment variable as UTF-8 in a malloc'd buffer (free it), or NULL.
char* sistemAmbilLingkungan(const char* nama);

// Called from main(): argv[0] for jalur_indk(), and the --sandbox flag.
void sistemAturArgv0(const char* argv0);
void sistemAturSandbox(bool aktif);
bool sistemSandbox(void);

#ifndef _WIN32
// Menjadikan tulis ke soket tertutup sebuah galat, bukan sinyal mematikan.
void sistemAbaikanSigpipe(void);
#endif

// CPU time used by this process, in seconds (user + kernel). Backs jam().
double sistemWaktuCpu(void);

// Monotonic wall clock in seconds from an arbitrary start: for measuring
// elapsed time, waiting included. Never jumps when the system clock is set.
double sistemJamMonoton(void);
Value nativeFnJamMonoton(int argCount, Value* args);  // _jam_monoton()

// Absolute path of the running interpreter (UTF-8) into `out`. False when it
// cannot be determined or does not fit. Shared by jalur_indk() and the
// module search, which looks for pustaka/ next to the interpreter.
bool sistemJalurInterpreter(char* out, size_t ukuran);

// Archive extraction helpers (src/arsip.c). sistemJenisTanpaTautan() is
// lstat(): a link or Windows reparse point is reported, never followed.
#define SISTEM_JALUR_GALAT     (-1)
#define SISTEM_JALUR_TIDAK_ADA 0
#define SISTEM_JALUR_BERKAS    1
#define SISTEM_JALUR_DIREKTORI 2
#define SISTEM_JALUR_TAUTAN    3
#define SISTEM_JALUR_LAIN      4
int sistemJenisTanpaTautan(const char* jalur);
bool sistemBuatSatuDirektori(const char* jalur);
FILE* sistemBukaTulisTanpaTautan(const char* jalur);

Value nativeFnKeluar(int argCount, Value* args);           // keluar(kode=0)
Value nativeFnTulisGalat(int argCount, Value* args);       // tulis_galat(teks)
Value nativeFnLingkungan(int argCount, Value* args);       // lingkungan()
Value nativeFnAmbilLingkungan(int argCount, Value* args);  // ambil_lingkungan(nama, bawaan)
Value nativeFnDirektoriKini(int argCount, Value* args);    // direktori_kini()
Value nativeFnIsiDirektori(int argCount, Value* args);     // isi_direktori(jalur=".")
Value nativeFnBuatDirektori(int argCount, Value* args);    // buat_direktori(jalur)
Value nativeFnHapusDirektori(int argCount, Value* args);   // hapus_direktori(jalur)
Value nativeFnJalurIndk(int argCount, Value* args);        // jalur_indk()
Value nativeFnInfoJalur(int argCount, Value* args);        // _info_jalur(jalur)
Value nativeFnJalurNyata(int argCount, Value* args);       // _jalur_nyata(jalur)
Value nativeFnAdalahTautan(int argCount, Value* args);     // _adalah_tautan(jalur)
Value nativeFnJalankanProses(int argCount, Value* args);   // _jalankan_proses(perintah, masukan)

// Fase 17 V1, wrapped by pustaka/berkas.idk and pustaka/jaringan.idk. The
// last argument is the public function name used in error messages.
Value nativeFnInfoLengkap(int argCount, Value* args);      // _info_lengkap(jalur)
Value nativeFnGantiNama(int argCount, Value* args);        // _ganti_nama(asal, tujuan, timpa, nama)
Value nativeFnSalinBerkas(int argCount, Value* args);      // _salin_berkas(asal, tujuan, timpa, nama)
Value nativeFnBuatEksklusif(int argCount, Value* args);    // _buat_eksklusif(jalur, direktori, nama)
Value nativeFnHapusTautan(int argCount, Value* args);      // _hapus_tautan(jalur, nama)
Value nativeFnSha256Berkas(int argCount, Value* args);     // _sha256_berkas(jalur, nama)

#endif
