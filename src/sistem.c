// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// Operating-system natives -- see sistem.h.
//
// Errors use GalatOS with a reason that reads the same on every platform
// ("tidak ada", "bukan direktori", ...), not strerror()/FormatMessage text,
// so error tests and user code do not depend on the OS language.

#if !defined(_WIN32)
#define _DEFAULT_SOURCE   // fork, mkstemp, readlink, realpath: hidden by -std=c11
#define _FILE_OFFSET_BITS 64   // open files past 2 GiB on 32-bit systems (src/aliran.c)
#endif

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <windows.h>
    #include <shellapi.h>   // CommandLineToArgvW
#else
    #include <signal.h>
    #include <dirent.h>
    #include <fcntl.h>
    #include <sys/stat.h>
    #include <sys/types.h>
    #include <sys/wait.h>
    #include <unistd.h>
    #ifdef __APPLE__
        #include <mach-o/dyld.h>
    #endif
    extern char** environ;
#endif

#include "common.h"
#include "memory.h"
#include "sistem.h"
#include "vm.h"
#include "mbedtls/sha256.h"

#ifndef _WIN32
static bool sigpipeDiabaikan = false;

// Menulis ke soket yang sudah ditutup lawan menaikkan SIGPIPE, dan tindakan
// bawaannya MEMATIKAN proses: kecuali tidak sempat menangkap apa pun. Bila
// diabaikan, send()/write() gagal dengan EPIPE dan menjadi GalatOS biasa.
// MSG_NOSIGNAL tidak cukup: tidak ada di macOS, dan TLS menulis lewat mbedTLS.
// Dipanggil saat soket pertama dibuat, jadi `indk x | head` tanpa soket tetap.
void sistemAbaikanSigpipe(void) {
    struct sigaction lama;
    if (sigaction(SIGPIPE, NULL, &lama) == 0 && lama.sa_handler == SIG_DFL) {
        signal(SIGPIPE, SIG_IGN);
        sigpipeDiabaikan = true;
    }
}
#endif

#define KELUARAN_MAKS (64u * 1024u * 1024u)   // per stream captured from a child

static bool sandbox = false;
static const char* programArgv0 = NULL;

void sistemAturArgv0(const char* argv0) { programArgv0 = argv0; }
void sistemAturSandbox(bool aktif) { sandbox = aktif; }
bool sistemSandbox(void) { return sandbox; }

// jam() didokumentasikan sebagai waktu CPU. clock() memberikannya di POSIX,
// tetapi di CRT Windows (MSVCRT/UCRT) clock() adalah waktu dinding sejak
// proses mulai, jadi jam() ikut berjalan selama henti() (T-W11). Windows
// memakai GetProcessTimes: user + kernel, dalam satuan 100 ns.
double sistemWaktuCpu(void) {
#ifdef _WIN32
    FILETIME dibuat, keluar, kernel, pengguna;
    if (!GetProcessTimes(GetCurrentProcess(), &dibuat, &keluar, &kernel, &pengguna)) {
        return (double)clock() / CLOCKS_PER_SEC;
    }
    ULARGE_INTEGER k, u;
    k.LowPart = kernel.dwLowDateTime;
    k.HighPart = kernel.dwHighDateTime;
    u.LowPart = pengguna.dwLowDateTime;
    u.HighPart = pengguna.dwHighDateTime;
    return (double)(k.QuadPart + u.QuadPart) / 1e7;
#else
    return (double)clock() / CLOCKS_PER_SEC;
#endif
}

double sistemJamMonoton(void) {
#ifdef _WIN32
    // Neither call can fail on Windows XP and later (Microsoft documentation).
    LARGE_INTEGER frekuensi, hitungan;
    QueryPerformanceFrequency(&frekuensi);
    QueryPerformanceCounter(&hitungan);
    return (double)hitungan.QuadPart / (double)frekuensi.QuadPart;
#else
    struct timespec kini;
    clock_gettime(CLOCK_MONOTONIC, &kini);
    return (double)kini.tv_sec + (double)kini.tv_nsec / 1e9;
#endif
}

// _jam_monoton() -> detik. Selisih dua panggilan = waktu nyata yang berlalu;
// jam() mengukur waktu CPU dan berhenti selama menunggu.
Value nativeFnJamMonoton(int argCount, Value* args) {
    (void)argCount;
    (void)args;
    return NUMBER_VAL(sistemJamMonoton());
}

// Refuse `nama` under --sandbox. Returns true (and leaves a GalatIzin
// pending) when refused.
static bool ditolakSandbox(const char* nama) {
    if (!sandbox) return false;
    nativeRaiseKelas(vm.galatIzin, "%s() tidak diizinkan dalam mode --sandbox", nama);
    return true;
}

// ---------------------------------------------------------------------------
// Portable error reasons
// ---------------------------------------------------------------------------

typedef enum {
    ALASAN_TIDAK_ADA,
    ALASAN_BUKAN_DIREKTORI,
    ALASAN_AKSES_DITOLAK,
    ALASAN_SUDAH_ADA,
    ALASAN_TIDAK_KOSONG,
    ALASAN_ADALAH_DIREKTORI,
    ALASAN_BERKAS_SAMA,
    ALASAN_TAUTAN,
    ALASAN_BEDA_PERANGKAT,
    ALASAN_LAIN
} Alasan;

static const char* teksAlasan(Alasan a) {
    switch (a) {
        case ALASAN_TIDAK_ADA: return "tidak ada";
        case ALASAN_BUKAN_DIREKTORI: return "bukan direktori";
        case ALASAN_AKSES_DITOLAK: return "akses ditolak";
        case ALASAN_SUDAH_ADA: return "sudah ada";
        case ALASAN_TIDAK_KOSONG: return "direktori tidak kosong";
        case ALASAN_ADALAH_DIREKTORI: return "adalah direktori";
        case ALASAN_BERKAS_SAMA: return "berkas yang sama";
        case ALASAN_TAUTAN: return "tautan simbolik";
        case ALASAN_BEDA_PERANGKAT: return "beda perangkat";
        default: return "galat sistem";
    }
}

static Alasan alasanTerakhir(void) {
#ifdef _WIN32
    switch (GetLastError()) {
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
        case ERROR_INVALID_NAME:
            return ALASAN_TIDAK_ADA;
        case ERROR_DIRECTORY: return ALASAN_BUKAN_DIREKTORI;
        case ERROR_ACCESS_DENIED: return ALASAN_AKSES_DITOLAK;
        case ERROR_ALREADY_EXISTS:
        case ERROR_FILE_EXISTS:
            return ALASAN_SUDAH_ADA;
        case ERROR_DIR_NOT_EMPTY: return ALASAN_TIDAK_KOSONG;
        case ERROR_NOT_SAME_DEVICE: return ALASAN_BEDA_PERANGKAT;
        case ERROR_SHARING_VIOLATION:
        case ERROR_LOCK_VIOLATION:
            return ALASAN_AKSES_DITOLAK;
        default: return ALASAN_LAIN;
    }
#else
    switch (errno) {
        case ENOENT: return ALASAN_TIDAK_ADA;
        case ENOTDIR: return ALASAN_BUKAN_DIREKTORI;
        case EACCES:
        case EPERM:
            return ALASAN_AKSES_DITOLAK;
        case EEXIST: return ALASAN_SUDAH_ADA;
        case ENOTEMPTY: return ALASAN_TIDAK_KOSONG;
        case EISDIR: return ALASAN_ADALAH_DIREKTORI;
        case EXDEV: return ALASAN_BEDA_PERANGKAT;
        default: return ALASAN_LAIN;
    }
#endif
}

static void galatOS(const char* fungsi, const char* jalur, Alasan a) {
    nativeRaiseKelas(vm.galatOS, "%s(): '%s' %s", fungsi, jalur, teksAlasan(a));
}

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

static bool teksArg(int argCount, Value* args, int index, const char* fungsi, const char** out) {
    if (index >= argCount || !IS_STRING(args[index])) {
        nativeRaiseKelas(vm.galatTipe, "%s() memerlukan teks", fungsi);
        return false;
    }
    ObjString* s = AS_STRING(args[index]);
    if ((size_t)s->length != strlen(s->chars)) {
        nativeRaiseKelas(vm.galatNilai, "%s(): teks tidak boleh memuat karakter NUL", fungsi);
        return false;
    }
    *out = s->chars;
    return true;
}

// A teks value from C bytes (copied).
static Value teks(const char* chars, size_t length) {
    if (length > (size_t)INT_MAX) length = (size_t)INT_MAX;
    return OBJ_VAL(copyString(chars, (int)length));
}

#ifdef _WIN32
// UTF-8 <-> UTF-16 for the W APIs (so non-ASCII paths and arguments work).
static wchar_t* keLebar(const char* utf8) {
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
    if (n <= 0) return NULL;
    wchar_t* w = malloc(sizeof(wchar_t) * (size_t)n);
    if (w != NULL) MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, n);
    return w;
}

// Long paths (T-W10). Without the \\?\ prefix the Win32 file API stops at
// MAX_PATH (260 characters; CreateDirectoryW already at 248) unless the
// executable's manifest declares longPathAware AND LongPathsEnabled=1. indk
// has no such manifest, so the registry setting alone changed nothing.
//
// keLebarJalur() is keLebar() for filesystem paths: when the ABSOLUTE form
// reaches that limit it returns \\?\C:\... (or \\?\UNC\server\share\...),
// which the API accepts up to ~32767 characters. The absolute form is what
// counts -- a short relative path under a long current directory overflows
// too. \\?\ switches off Win32 normalisation, so GetFullPathNameW does it
// first: relative -> absolute, '/' -> '\', '.' and '..' resolved.
//
// Shorter paths are passed exactly as before, so device names (NUL, CON),
// trailing dots and every other legacy rule keep their old behaviour.
// Not for environment variable names or command lines: use keLebar().
#define BATAS_JALUR_PENDEK 248

static wchar_t* keLebarJalur(const char* utf8) {
    wchar_t* w = keLebar(utf8);
    if (w == NULL) return NULL;
    // Already a \\?\ or \\.\ path: the caller knows what it is doing.
    if (wcsncmp(w, L"\\\\?\\", 4) == 0 || wcsncmp(w, L"\\\\.\\", 4) == 0) return w;
    DWORD perlu = GetFullPathNameW(w, 0, NULL, NULL);   // includes the NUL
    if (perlu == 0 || perlu - 1 < BATAS_JALUR_PENDEK) return w;
    wchar_t* penuh = malloc(sizeof(wchar_t) * perlu);
    if (penuh == NULL) return w;
    DWORD n = GetFullPathNameW(w, perlu, penuh, NULL);  // excludes the NUL
    if (n == 0 || n >= perlu) { free(penuh); return w; }
    bool unc = penuh[0] == L'\\' && penuh[1] == L'\\';
    const wchar_t* awalan = unc ? L"\\\\?\\UNC\\" : L"\\\\?\\";
    const wchar_t* sisa = unc ? penuh + 2 : penuh;
    size_t pa = wcslen(awalan), ps = wcslen(sisa);
    wchar_t* hasil = malloc(sizeof(wchar_t) * (pa + ps + 1));
    if (hasil == NULL) { free(penuh); return w; }
    memcpy(hasil, awalan, sizeof(wchar_t) * pa);
    memcpy(hasil + pa, sisa, sizeof(wchar_t) * (ps + 1));
    free(penuh);
    free(w);
    return hasil;
}

static char* keUtf8(const wchar_t* w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    if (n <= 0) return NULL;
    char* s = malloc((size_t)n);
    if (s != NULL) WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
    return s;
}
#endif

// ---------------------------------------------------------------------------
// UTF-8 at the OS boundary (see sistem.h)
// ---------------------------------------------------------------------------

#ifdef _WIN32
static UINT cpKeluaranAsal = 0;
static UINT cpMasukanAsal = 0;

static void pulihkanKonsol(void) {
    if (cpKeluaranAsal != 0) SetConsoleOutputCP(cpKeluaranAsal);
    if (cpMasukanAsal != 0) SetConsoleCP(cpMasukanAsal);
}

static const char** argvUtf8(int* argc) {
    int n = 0;
    wchar_t** lebar = CommandLineToArgvW(GetCommandLineW(), &n);
    if (lebar == NULL) return NULL;
    const char** hasil = n > 0 ? malloc(sizeof(char*) * ((size_t)n + 1)) : NULL;
    for (int i = 0; hasil != NULL && i < n; i++) {
        hasil[i] = keUtf8(lebar[i]);
        if (hasil[i] == NULL) {
            while (i > 0) free((void*)hasil[--i]);
            free(hasil);
            hasil = NULL;
        }
    }
    LocalFree(lebar);
    if (hasil == NULL) return NULL;
    hasil[n] = NULL;
    *argc = n;
    return hasil;   // lives as long as the process: `argumen` refers to it
}
#endif

void sistemSiapkanProses(int* argc, const char*** argv) {
#ifdef _WIN32
    const char** utf8 = argvUtf8(argc);
    if (utf8 != NULL) *argv = utf8;

    // GetConsole*CP() returns 0 when no console is attached (a GUI parent,
    // or a service); redirected output then stays raw UTF-8 bytes, as before.
    UINT keluar = GetConsoleOutputCP();
    UINT masuk = GetConsoleCP();
    if (keluar != 0 && keluar != CP_UTF8 && SetConsoleOutputCP(CP_UTF8)) cpKeluaranAsal = keluar;
    if (masuk != 0 && masuk != CP_UTF8 && SetConsoleCP(CP_UTF8)) cpMasukanAsal = masuk;
    if (cpKeluaranAsal != 0 || cpMasukanAsal != 0) atexit(pulihkanKonsol);
#else
    (void)argc;
    (void)argv;
#endif
}

FILE* sistemBukaBerkas(const char* jalur, const char* mode) {
#ifdef _WIN32
    wchar_t m[8];
    size_t i = 0;
    for (; mode[i] != '\0' && i + 1 < sizeof(m) / sizeof(m[0]); i++) m[i] = (wchar_t)mode[i];
    m[i] = L'\0';
    wchar_t* w = keLebarJalur(jalur);
    if (w == NULL) return NULL;
    FILE* f = _wfopen(w, m);
    free(w);
    return f;
#else
    return fopen(jalur, mode);
#endif
}

int sistemHapusBerkas(const char* jalur) {
#ifdef _WIN32
    wchar_t* w = keLebarJalur(jalur);
    if (w == NULL) return -1;
    int hasil = _wremove(w);
    free(w);
    return hasil;
#else
    return remove(jalur);
#endif
}

char* sistemAmbilLingkungan(const char* nama) {
#ifdef _WIN32
    wchar_t* w = keLebar(nama);
    if (w == NULL) return NULL;
    DWORD n = GetEnvironmentVariableW(w, NULL, 0);
    wchar_t* isi = n > 0 ? malloc(sizeof(wchar_t) * n) : NULL;
    char* hasil = NULL;
    if (isi != NULL && GetEnvironmentVariableW(w, isi, n) < n) hasil = keUtf8(isi);
    free(isi);
    free(w);
    return hasil;
#else
    const char* isi = getenv(nama);
    if (isi == NULL) return NULL;
    size_t n = strlen(isi) + 1;
    char* hasil = malloc(n);
    if (hasil != NULL) memcpy(hasil, isi, n);
    return hasil;
#endif
}

// What is at `jalur`: 0 nothing, 1 file, 2 directory, 3 something else,
// -1 error (reason in *alasan). Size and mtime (seconds since the epoch) for
// existing paths.
static int jenisJalur(const char* jalur, uint64_t* ukuran, double* waktu, Alasan* alasan) {
#ifdef _WIN32
    wchar_t* w = keLebarJalur(jalur);
    if (w == NULL) { *alasan = ALASAN_LAIN; return -1; }
    WIN32_FILE_ATTRIBUTE_DATA data;
    BOOL ok = GetFileAttributesExW(w, GetFileExInfoStandard, &data);
    free(w);
    if (!ok) {
        Alasan a = alasanTerakhir();
        if (a == ALASAN_TIDAK_ADA || a == ALASAN_BUKAN_DIREKTORI) return 0;
        *alasan = a;
        return -1;
    }
    *ukuran = ((uint64_t)data.nFileSizeHigh << 32) | data.nFileSizeLow;
    uint64_t ft = ((uint64_t)data.ftLastWriteTime.dwHighDateTime << 32) |
                  data.ftLastWriteTime.dwLowDateTime;
    *waktu = ((double)ft - 116444736000000000.0) / 1e7;   // 1601 -> 1970, 100 ns ticks
    return (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 2 : 1;
#else
    struct stat st;
    if (stat(jalur, &st) != 0) {
        Alasan a = alasanTerakhir();
        if (a == ALASAN_TIDAK_ADA || a == ALASAN_BUKAN_DIREKTORI) return 0;
        *alasan = a;
        return -1;
    }
    *ukuran = (uint64_t)st.st_size;
    *waktu = (double)st.st_mtime;
    if (S_ISDIR(st.st_mode)) return 2;
    if (S_ISREG(st.st_mode)) return 1;
    return 3;
#endif
}

FILE* sistemBukaBerkasAtauGalat(const char* fungsi, const char* jalur, const char* mode) {
    uint64_t ukuran = 0;
    double waktu = 0;
    Alasan alasan = ALASAN_LAIN;
    if (jenisJalur(jalur, &ukuran, &waktu, &alasan) == 2) {
        galatOS(fungsi, jalur, ALASAN_ADALAH_DIREKTORI);
        return NULL;
    }
    FILE* f = sistemBukaBerkas(jalur, mode);
    if (f == NULL) galatOS(fungsi, jalur, alasanTerakhir());
    return f;
}

// ada_berkas() used to answer "can fopen(jalur, "rb") succeed?", which is a
// different question: a file locked by another process (Windows sharing
// violation) or without read permission (chmod 000) exists but cannot be
// opened. It also made directories OS-dependent -- fopen() on a directory
// succeeds on glibc/macOS but fails on Windows. Metadata answers the real
// question the same way on every OS. An error (e.g. no permission on the
// parent directory) stays salah, as before: ada_berkas() never raises.
bool sistemAdaBerkas(const char* jalur) {
    uint64_t ukuran = 0;
    double waktu = 0;
    Alasan alasan = ALASAN_LAIN;
    int jenis = jenisJalur(jalur, &ukuran, &waktu, &alasan);
    return jenis == 1 || jenis == 3;
}

// ---------------------------------------------------------------------------
// Process, stderr, environment
// ---------------------------------------------------------------------------

// keluar(kode = 0): end the program now. A teks is printed to stderr and the
// exit code is 1, like sys.exit("pesan"). Unlike Python's SystemExit this
// does not run `akhirnya` blocks.
Value nativeFnKeluar(int argCount, Value* args) {
    if (argCount > 1) {
        nativeRaiseKelas(vm.galatTipe, "keluar() menerima paling banyak 1 argumen");
        return KOSONG_VAL;
    }
    int kode = 0;
    if (argCount == 1 && !IS_KOSONG(args[0])) {
        if (IS_BOOL(args[0])) {
            kode = AS_BOOL(args[0]) ? 1 : 0;
        } else if (IS_INT(args[0])) {
            int64_t k = AS_INT(args[0]);
            kode = (k < INT_MIN || k > INT_MAX) ? 1 : (int)k;
        } else if (IS_STRING(args[0])) {
            fflush(stdout);
            fprintf(stderr, "%s\n", AS_CSTRING(args[0]));
            kode = 1;
        } else {
            nativeRaiseKelas(vm.galatTipe, "keluar() memerlukan bulat, teks, atau kosong");
            return KOSONG_VAL;
        }
    }
    fflush(stdout);
    fflush(stderr);
    exit(kode);
}

// tulis_galat(teks): write to stderr as-is (no newline added).
Value nativeFnTulisGalat(int argCount, Value* args) {
    if (argCount != 1 || !IS_STRING(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "tulis_galat() memerlukan 1 teks");
        return KOSONG_VAL;
    }
    fflush(stdout);   // keep stdout and stderr in the order they were written
    fwrite(AS_CSTRING(args[0]), 1, (size_t)AS_STRING(args[0])->length, stderr);
    fflush(stderr);
    return KOSONG_VAL;
}

// lingkungan() -> kamus of every environment variable.
Value nativeFnLingkungan(int argCount, Value* args) {
    (void)args;
    if (argCount != 0) {
        nativeRaiseKelas(vm.galatTipe, "lingkungan() tidak menerima argumen");
        return KOSONG_VAL;
    }
    if (ditolakSandbox("lingkungan")) return KOSONG_VAL;
    ObjDict* hasil = newDict();
    push(OBJ_VAL(hasil));                                 // GC: root while filling
#ifdef _WIN32
    wchar_t* blok = GetEnvironmentStringsW();
    for (wchar_t* p = blok; p != NULL && *p != L'\0'; p += wcslen(p) + 1) {
        if (*p == L'=') continue;   // hidden per-drive entries such as "=C:=C:\"
        char* entri = keUtf8(p);
        if (entri == NULL) continue;
        char* sama = strchr(entri, '=');
        if (sama != NULL) {
            Value kunci = teks(entri, (size_t)(sama - entri));
            push(kunci);
            Value nilai = teks(sama + 1, strlen(sama + 1));
            push(nilai);
            dictSet(hasil, kunci, nilai);
            pop();
            pop();
        }
        free(entri);
    }
    if (blok != NULL) FreeEnvironmentStringsW(blok);
#else
    for (char** e = environ; e != NULL && *e != NULL; e++) {
        char* sama = strchr(*e, '=');
        if (sama == NULL) continue;
        Value kunci = teks(*e, (size_t)(sama - *e));
        push(kunci);
        Value nilai = teks(sama + 1, strlen(sama + 1));
        push(nilai);
        dictSet(hasil, kunci, nilai);
        pop();
        pop();
    }
#endif
    pop();
    return OBJ_VAL(hasil);
}

// ambil_lingkungan(nama, bawaan = kosong)
Value nativeFnAmbilLingkungan(int argCount, Value* args) {
    const char* nama;
    if (argCount < 1 || argCount > 2) {
        nativeRaiseKelas(vm.galatTipe, "ambil_lingkungan() memerlukan 1 atau 2 argumen");
        return KOSONG_VAL;
    }
    if (!teksArg(argCount, args, 0, "ambil_lingkungan", &nama)) return KOSONG_VAL;
    if (ditolakSandbox("ambil_lingkungan")) return KOSONG_VAL;
    Value bawaan = argCount == 2 ? args[1] : KOSONG_VAL;
    char* isi = sistemAmbilLingkungan(nama);
    if (isi == NULL) return bawaan;
    Value hasil = teks(isi, strlen(isi));
    free(isi);
    return hasil;
}

// ---------------------------------------------------------------------------
// Directories
// ---------------------------------------------------------------------------

Value nativeFnDirektoriKini(int argCount, Value* args) {
    (void)args;
    if (argCount != 0) {
        nativeRaiseKelas(vm.galatTipe, "direktori_kini() tidak menerima argumen");
        return KOSONG_VAL;
    }
#ifdef _WIN32
    DWORD n = GetCurrentDirectoryW(0, NULL);
    wchar_t* w = malloc(sizeof(wchar_t) * (n > 0 ? n : 1));
    if (w == NULL || GetCurrentDirectoryW(n, w) == 0) {
        free(w);
        nativeRaiseKelas(vm.galatOS, "direktori_kini(): %s", teksAlasan(ALASAN_LAIN));
        return KOSONG_VAL;
    }
    char* utf8 = keUtf8(w);
    free(w);
    if (utf8 == NULL) return KOSONG_VAL;
    Value hasil = teks(utf8, strlen(utf8));
    free(utf8);
    return hasil;
#else
    size_t ukuran = 256;
    for (;;) {
        char* buf = malloc(ukuran);
        if (buf == NULL) return KOSONG_VAL;
        if (getcwd(buf, ukuran) != NULL) {
            Value hasil = teks(buf, strlen(buf));
            free(buf);
            return hasil;
        }
        free(buf);
        if (errno != ERANGE || ukuran > (1u << 20)) {
            nativeRaiseKelas(vm.galatOS, "direktori_kini(): %s", teksAlasan(alasanTerakhir()));
            return KOSONG_VAL;
        }
        ukuran *= 2;
    }
#endif
}

static int bandingNama(const void* a, const void* b) {
    return strcmp(*(char* const*)a, *(char* const*)b);
}

// isi_direktori(jalur = ".") -> sorted list of entry names (no "." / "..").
Value nativeFnIsiDirektori(int argCount, Value* args) {
    const char* jalur = ".";
    if (argCount > 1) {
        nativeRaiseKelas(vm.galatTipe, "isi_direktori() menerima paling banyak 1 argumen");
        return KOSONG_VAL;
    }
    if (argCount == 1 && !teksArg(argCount, args, 0, "isi_direktori", &jalur)) return KOSONG_VAL;
    if (ditolakSandbox("isi_direktori")) return KOSONG_VAL;

    uint64_t ukuran;
    double waktu;
    Alasan alasan = ALASAN_LAIN;
    int jenis = jenisJalur(jalur, &ukuran, &waktu, &alasan);
    if (jenis != 2) {
        galatOS("isi_direktori", jalur,
                jenis == 0 ? ALASAN_TIDAK_ADA : jenis < 0 ? alasan : ALASAN_BUKAN_DIREKTORI);
        return KOSONG_VAL;
    }

    char** nama = NULL;
    size_t jumlah = 0, kapasitas = 0;
    bool gagal = false;
#ifdef _WIN32
    size_t panjangJalur = strlen(jalur);
    char* pola = malloc(panjangJalur + 3);
    if (pola == NULL) return KOSONG_VAL;
    memcpy(pola, jalur, panjangJalur);
    size_t k = panjangJalur;
    if (k > 0 && pola[k - 1] != '/' && pola[k - 1] != '\\') pola[k++] = '\\';
    pola[k++] = '*';
    pola[k] = '\0';
    wchar_t* w = keLebarJalur(pola);
    free(pola);
    WIN32_FIND_DATAW data;
    HANDLE h = w != NULL ? FindFirstFileW(w, &data) : INVALID_HANDLE_VALUE;
    free(w);
    if (h == INVALID_HANDLE_VALUE) {
        galatOS("isi_direktori", jalur, alasanTerakhir());
        return KOSONG_VAL;
    }
    do {
        if (wcscmp(data.cFileName, L".") == 0 || wcscmp(data.cFileName, L"..") == 0) continue;
        char* entri = keUtf8(data.cFileName);
        if (entri == NULL) continue;
        if (jumlah == kapasitas) {
            kapasitas = kapasitas < 16 ? 16 : kapasitas * 2;
            char** baru = realloc(nama, sizeof(char*) * kapasitas);
            if (baru == NULL) { free(entri); gagal = true; break; }
            nama = baru;
        }
        nama[jumlah++] = entri;
    } while (FindNextFileW(h, &data));
    FindClose(h);
#else
    DIR* dir = opendir(jalur);
    if (dir == NULL) {
        galatOS("isi_direktori", jalur, alasanTerakhir());
        return KOSONG_VAL;
    }
    struct dirent* e;
    while ((e = readdir(dir)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char* entri = malloc(strlen(e->d_name) + 1);
        if (entri == NULL) { gagal = true; break; }
        strcpy(entri, e->d_name);
        if (jumlah == kapasitas) {
            kapasitas = kapasitas < 16 ? 16 : kapasitas * 2;
            char** baru = realloc(nama, sizeof(char*) * kapasitas);
            if (baru == NULL) { free(entri); gagal = true; break; }
            nama = baru;
        }
        nama[jumlah++] = entri;
    }
    closedir(dir);
#endif
    if (!gagal && jumlah > 1) qsort(nama, jumlah, sizeof(char*), bandingNama);

    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));                                 // GC: root while filling
    for (size_t i = 0; i < jumlah; i++) {
        if (!gagal) {
            Value v = teks(nama[i], strlen(nama[i]));
            push(v);
            writeValueArray(&hasil->items, v);
            pop();
        }
        free(nama[i]);
    }
    free(nama);
    pop();
    if (gagal) {
        nativeRaiseKelas(vm.galatOS, "isi_direktori(): memori habis");
        return KOSONG_VAL;
    }
    return OBJ_VAL(hasil);
}

Value nativeFnBuatDirektori(int argCount, Value* args) {
    const char* jalur;
    if (argCount != 1 || !teksArg(argCount, args, 0, "buat_direktori", &jalur)) {
        if (argCount != 1) nativeRaiseKelas(vm.galatTipe, "buat_direktori() memerlukan 1 teks");
        return KOSONG_VAL;
    }
#ifdef _WIN32
    wchar_t* w = keLebarJalur(jalur);
    BOOL ok = w != NULL && CreateDirectoryW(w, NULL);
    free(w);
    if (!ok) galatOS("buat_direktori", jalur, alasanTerakhir());
#else
    if (mkdir(jalur, 0777) != 0) galatOS("buat_direktori", jalur, alasanTerakhir());
#endif
    return KOSONG_VAL;
}

Value nativeFnHapusDirektori(int argCount, Value* args) {
    const char* jalur;
    if (argCount != 1 || !teksArg(argCount, args, 0, "hapus_direktori", &jalur)) {
        if (argCount != 1) nativeRaiseKelas(vm.galatTipe, "hapus_direktori() memerlukan 1 teks");
        return KOSONG_VAL;
    }
    // Decide "not a directory" ourselves: Windows reports a file here as
    // ERROR_DIRECTORY on some versions and ERROR_ACCESS_DENIED on others.
    uint64_t ukuran;
    double waktu;
    Alasan alasan = ALASAN_LAIN;
    int jenis = jenisJalur(jalur, &ukuran, &waktu, &alasan);
    if (jenis != 2) {
        galatOS("hapus_direktori", jalur,
                jenis == 0 ? ALASAN_TIDAK_ADA : jenis < 0 ? alasan : ALASAN_BUKAN_DIREKTORI);
        return KOSONG_VAL;
    }
#ifdef _WIN32
    wchar_t* w = keLebarJalur(jalur);
    BOOL ok = w != NULL && RemoveDirectoryW(w);
    free(w);
    if (!ok) galatOS("hapus_direktori", jalur, alasanTerakhir());
#else
    if (rmdir(jalur) != 0) {
        // Linux says ENOTEMPTY, some BSDs EEXIST for the same thing.
        Alasan a = alasanTerakhir();
        galatOS("hapus_direktori", jalur, a == ALASAN_SUDAH_ADA ? ALASAN_TIDAK_KOSONG : a);
    }
#endif
    return KOSONG_VAL;
}

#ifdef _WIN32
// Padanan realpath(): membuka jalurnya lalu menanyakan nama akhirnya, karena
// _wfullpath() hanya merapikan teks dan TIDAK mengikuti symlink/junction.
// Hasil malloc, atau NULL bila jalurnya tidak ada.
static char* jalurAkhirWindows(const char* jalur) {
    wchar_t* w = keLebarJalur(jalur);
    if (w == NULL) return NULL;
    HANDLE h = CreateFileW(w, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    free(w);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    // Sebagian volume (RAM disk) tidak punya nama DOS; nama NT-nya tetap bisa
    // dibandingkan karena akar dan berkas berada di volume yang sama.
    DWORD mode = VOLUME_NAME_DOS;
    DWORD n = GetFinalPathNameByHandleW(h, NULL, 0, mode);
    if (n == 0) {
        mode = VOLUME_NAME_NT;
        n = GetFinalPathNameByHandleW(h, NULL, 0, mode);
    }
    wchar_t* penuh = n > 0 ? malloc(((size_t)n + 1) * sizeof(wchar_t)) : NULL;
    DWORD terisi = penuh != NULL ? GetFinalPathNameByHandleW(h, penuh, n + 1, mode) : 0;
    CloseHandle(h);
    char* nyata = NULL;
    if (terisi > 0 && terisi <= n) {
        wchar_t* mulai = penuh;
        if (wcsncmp(penuh, L"\\\\?\\UNC\\", 8) == 0) {
            mulai = penuh + 6;  // "\\?\UNC\server" -> "\\server"
            mulai[0] = L'\\';
        } else if (wcsncmp(penuh, L"\\\\?\\", 4) == 0) {
            mulai = penuh + 4;
        }
        nyata = keUtf8(mulai);
    }
    free(penuh);
    return nyata;
}
#endif

// _jalur_nyata(jalur) -> jalur absolut setelah symlink diikuti, atau kosong
// bila jalur tidak ada. Dipakai penyaji berkas statis untuk membuktikan bahwa
// berkas hasil gabungan benar-benar berada di bawah akar: memeriksa teks
// jalurnya saja tidak cukup, karena sebuah symlink di dalam akar dapat
// menunjuk ke mana pun di luar.
Value nativeFnJalurNyata(int argCount, Value* args) {
    const char* jalur;
    if (argCount != 1 || !teksArg(argCount, args, 0, "_jalur_nyata", &jalur)) {
        if (argCount != 1) nativeRaiseKelas(vm.galatTipe, "_jalur_nyata() memerlukan 1 teks");
        return KOSONG_VAL;
    }
#ifdef _WIN32
    char* nyata = jalurAkhirWindows(jalur);
    if (nyata == NULL) return KOSONG_VAL;
    Value hasil = teks(nyata, strlen(nyata));
    free(nyata);
    return hasil;
#else
    char nyata[PATH_MAX];
    if (realpath(jalur, nyata) == NULL) return KOSONG_VAL;
    return teks(nyata, strlen(nyata));
#endif
}

// _adalah_tautan(jalur) -> benar bila `jalur` sendiri adalah tautan simbolik
// (POSIX lstat) atau reparse point/junction (Windows), TANPA mengikutinya.
// _info_jalur() mengikuti tautan, jadi pemanggil yang menyalin atau menghapus
// pohon direktori (pustaka/paket.idk) memakai ini lebih dulu: mengikuti
// tautan berarti menyalin berkas dari luar pohon, menghapus isi target, atau
// berputar tanpa akhir pada tautan melingkar. Tidak ada -> salah.
Value nativeFnAdalahTautan(int argCount, Value* args) {
    const char* jalur;
    if (argCount != 1 || !teksArg(argCount, args, 0, "_adalah_tautan", &jalur)) {
        if (argCount != 1) nativeRaiseKelas(vm.galatTipe, "_adalah_tautan() memerlukan 1 teks");
        return KOSONG_VAL;
    }
#ifdef _WIN32
    wchar_t* w = keLebarJalur(jalur);
    if (w == NULL) return BOOL_VAL(false);
    DWORD attr = GetFileAttributesW(w);
    free(w);
    if (attr == INVALID_FILE_ATTRIBUTES) return BOOL_VAL(false);
    return BOOL_VAL((attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0);
#else
    struct stat st;
    if (lstat(jalur, &st) != 0) return BOOL_VAL(false);
    return BOOL_VAL(S_ISLNK(st.st_mode));
#endif
}

// _info_jalur(jalur) -> ("berkas" | "direktori" | "lain", ukuran, waktu_ubah)
// or kosong when nothing is there.
Value nativeFnInfoJalur(int argCount, Value* args) {
    const char* jalur;
    if (argCount != 1 || !teksArg(argCount, args, 0, "_info_jalur", &jalur)) {
        if (argCount != 1) nativeRaiseKelas(vm.galatTipe, "_info_jalur() memerlukan 1 teks");
        return KOSONG_VAL;
    }
    uint64_t ukuran = 0;
    double waktu = 0;
    Alasan alasan = ALASAN_LAIN;
    int jenis = jenisJalur(jalur, &ukuran, &waktu, &alasan);
    if (jenis < 0) {
        galatOS("_info_jalur", jalur, alasan);
        return KOSONG_VAL;
    }
    if (jenis == 0) return KOSONG_VAL;
    const char* nama = jenis == 1 ? "berkas" : jenis == 2 ? "direktori" : "lain";
    ObjTuple* hasil = newTuple();
    push(OBJ_VAL(hasil));
    Value v = teks(nama, strlen(nama));
    push(v);
    writeValueArray(&hasil->items, v);
    pop();
    writeValueArray(&hasil->items, INT_VAL(ukuran > (uint64_t)INT64_MAX ? INT64_MAX : (int64_t)ukuran));
    writeValueArray(&hasil->items, NUMBER_VAL(waktu));
    pop();
    return OBJ_VAL(hasil);
}

// ---------------------------------------------------------------------------
// File operations for pustaka/berkas.idk and pustaka/jaringan.idk (Fase 17)
//
// All of these are internal ('_' prefix). Each takes the PUBLIC function
// name as its last argument so errors read `salin_berkas(): 'x' sudah ada`
// instead of naming the native. Everything that creates, moves or deletes is
// refused under --sandbox; tree operations are refused already because they
// need isi_direktori().
// ---------------------------------------------------------------------------

// Public name for messages: the last argument when it is a teks, else `bawaan`.
static const char* namaPublik(int argCount, Value* args, int index, const char* bawaan) {
    if (index < argCount && IS_STRING(args[index])) return AS_STRING(args[index])->chars;
    return bawaan;
}

// What is at `jalur` WITHOUT following a link there: 0 nothing, 1 file,
// 2 directory, 3 something else, 4 the path itself is a symbolic link
// (POSIX) or reparse point (Windows symlink/junction), -1 error. `mode` is
// the POSIX permission bits (-1 on Windows); `bacaSaja` the read-only flag.
static int jenisTanpaIkut(const char* jalur, uint64_t* ukuran, double* waktu,
                          int* mode, bool* bacaSaja, Alasan* alasan) {
#ifdef _WIN32
    wchar_t* w = keLebarJalur(jalur);
    if (w == NULL) { *alasan = ALASAN_LAIN; return -1; }
    // GetFileAttributesExW reports the reparse point itself, not its target.
    WIN32_FILE_ATTRIBUTE_DATA data;
    BOOL ok = GetFileAttributesExW(w, GetFileExInfoStandard, &data);
    free(w);
    if (!ok) {
        Alasan a = alasanTerakhir();
        if (a == ALASAN_TIDAK_ADA || a == ALASAN_BUKAN_DIREKTORI) return 0;
        *alasan = a;
        return -1;
    }
    *ukuran = ((uint64_t)data.nFileSizeHigh << 32) | data.nFileSizeLow;
    uint64_t ft = ((uint64_t)data.ftLastWriteTime.dwHighDateTime << 32) |
                  data.ftLastWriteTime.dwLowDateTime;
    *waktu = ((double)ft - 116444736000000000.0) / 1e7;
    *mode = -1;
    *bacaSaja = (data.dwFileAttributes & FILE_ATTRIBUTE_READONLY) != 0;
    if (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) return 4;
    return (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 2 : 1;
#else
    struct stat st;
    if (lstat(jalur, &st) != 0) {
        Alasan a = alasanTerakhir();
        if (a == ALASAN_TIDAK_ADA || a == ALASAN_BUKAN_DIREKTORI) return 0;
        *alasan = a;
        return -1;
    }
    *ukuran = (uint64_t)st.st_size;
    *waktu = (double)st.st_mtime;
    *mode = (int)(st.st_mode & 07777);
    *bacaSaja = (st.st_mode & 0222) == 0;
    if (S_ISLNK(st.st_mode)) return 4;
    if (S_ISDIR(st.st_mode)) return 2;
    if (S_ISREG(st.st_mode)) return 1;
    return 3;
#endif
}

// jenisTanpaIkut() without the details nobody asked for.
static int jenisSaja(const char* jalur, Alasan* alasan) {
    uint64_t ukuran;
    double waktu;
    int mode;
    bool bacaSaja;
    return jenisTanpaIkut(jalur, &ukuran, &waktu, &mode, &bacaSaja, alasan);
}

static bool argumenDua(int argCount, Value* args, int perlu, const char* nama,
                       const char** a, const char** b) {
    if (argCount != perlu) {
        nativeRaiseKelas(vm.galatTipe, "%s() memerlukan %d argumen", nama, perlu);
        return false;
    }
    if (!teksArg(argCount, args, 0, nama, a)) return false;
    if (b != NULL && !teksArg(argCount, args, 1, nama, b)) return false;
    return true;
}

// _info_lengkap(jalur) -> (jenis, ukuran, waktu_ubah, mode, baca_saja) without
// following a link at `jalur`; jenis is "berkas", "direktori", "tautan" or
// "lain", mode is kosong on Windows. kosong when nothing is there.
Value nativeFnInfoLengkap(int argCount, Value* args) {
    const char* jalur;
    if (!argumenDua(argCount, args, 1, "_info_lengkap", &jalur, NULL)) return KOSONG_VAL;
    uint64_t ukuran = 0;
    double waktu = 0;
    int mode = -1;
    bool bacaSaja = false;
    Alasan alasan = ALASAN_LAIN;
    int jenis = jenisTanpaIkut(jalur, &ukuran, &waktu, &mode, &bacaSaja, &alasan);
    if (jenis < 0) {
        galatOS("info", jalur, alasan);
        return KOSONG_VAL;
    }
    if (jenis == 0) return KOSONG_VAL;
    const char* nama = jenis == 1 ? "berkas" : jenis == 2 ? "direktori" : jenis == 4 ? "tautan" : "lain";
    ObjTuple* hasil = newTuple();
    push(OBJ_VAL(hasil));
    Value v = teks(nama, strlen(nama));
    push(v);
    writeValueArray(&hasil->items, v);
    pop();
    writeValueArray(&hasil->items, INT_VAL(ukuran > (uint64_t)INT64_MAX ? INT64_MAX : (int64_t)ukuran));
    writeValueArray(&hasil->items, NUMBER_VAL(waktu));
    writeValueArray(&hasil->items, mode < 0 ? KOSONG_VAL : INT_VAL(mode));
    writeValueArray(&hasil->items, BOOL_VAL(bacaSaja));
    pop();
    return OBJ_VAL(hasil);
}

// _ganti_nama(asal, tujuan, timpa, nama) -> benar, or salah when the two
// paths are on different filesystems (the caller may then copy + delete).
// A directory at `tujuan` is always refused: POSIX would replace an empty
// one and Windows never does, and a rename that silently means "move into"
// guesses the result path.
Value nativeFnGantiNama(int argCount, Value* args) {
    const char* nama = namaPublik(argCount, args, 3, "ganti_nama");
    const char *asal, *tujuan;
    if (!argumenDua(argCount, args, 4, nama, &asal, &tujuan)) return KOSONG_VAL;
    if (ditolakSandbox(nama)) return KOSONG_VAL;
    bool timpa = !isFalsey(args[2]);
    Alasan alasan = ALASAN_LAIN;
    int ja = jenisSaja(asal, &alasan);
    if (ja <= 0) {
        galatOS(nama, asal, ja == 0 ? ALASAN_TIDAK_ADA : alasan);
        return KOSONG_VAL;
    }
    int jt = jenisSaja(tujuan, &alasan);
    if (jt < 0) {
        galatOS(nama, tujuan, alasan);
        return KOSONG_VAL;
    }
    if (jt == 2) {
        galatOS(nama, tujuan, ALASAN_ADALAH_DIREKTORI);
        return KOSONG_VAL;
    }
    if (jt > 0 && !timpa) {
        galatOS(nama, tujuan, ALASAN_SUDAH_ADA);
        return KOSONG_VAL;
    }
#ifdef _WIN32
    wchar_t* wa = keLebarJalur(asal);
    wchar_t* wt = keLebarJalur(tujuan);
    BOOL ok = wa != NULL && wt != NULL &&
              MoveFileExW(wa, wt, timpa ? MOVEFILE_REPLACE_EXISTING : 0);
    Alasan a = ok ? ALASAN_LAIN : alasanTerakhir();
    free(wa);
    free(wt);
#else
    bool ok = rename(asal, tujuan) == 0;
    Alasan a = ok ? ALASAN_LAIN : alasanTerakhir();
#endif
    if (ok) return BOOL_VAL(true);
    if (a == ALASAN_BEDA_PERANGKAT) return BOOL_VAL(false);
    galatOS(nama, a == ALASAN_SUDAH_ADA ? tujuan : asal, a);
    return KOSONG_VAL;
}

#ifdef _WIN32
// Same file on disk (volume serial + file index), not the same path text.
static bool berkasSamaWin(const wchar_t* a, const wchar_t* b) {
    HANDLE ha = CreateFileW(a, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                            NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (ha == INVALID_HANDLE_VALUE) return false;
    HANDLE hb = CreateFileW(b, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                            NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (hb == INVALID_HANDLE_VALUE) { CloseHandle(ha); return false; }
    BY_HANDLE_FILE_INFORMATION ia, ib;
    bool sama = GetFileInformationByHandle(ha, &ia) && GetFileInformationByHandle(hb, &ib) &&
                ia.dwVolumeSerialNumber == ib.dwVolumeSerialNumber &&
                ia.nFileIndexHigh == ib.nFileIndexHigh && ia.nFileIndexLow == ib.nFileIndexLow;
    CloseHandle(ha);
    CloseHandle(hb);
    return sama;
}
#endif

// _salin_berkas(asal, tujuan, timpa, nama) -> jumlah byte yang disalin.
// Follows a link at `asal` (like cp), never at `tujuan`: writing through a
// link there could land anywhere. Copying a file onto itself is refused
// BEFORE the destination is truncated. Streams in 64 KB blocks; on failure
// the half-written destination is removed. Permission bits (POSIX) and
// attributes (Windows, via CopyFileW) are copied.
Value nativeFnSalinBerkas(int argCount, Value* args) {
    const char* nama = namaPublik(argCount, args, 3, "salin_berkas");
    const char *asal, *tujuan;
    if (!argumenDua(argCount, args, 4, nama, &asal, &tujuan)) return KOSONG_VAL;
    if (ditolakSandbox(nama)) return KOSONG_VAL;
    bool timpa = !isFalsey(args[2]);

    uint64_t ukuran = 0;
    double waktu = 0;
    Alasan alasan = ALASAN_LAIN;
    int ja = jenisJalur(asal, &ukuran, &waktu, &alasan);   // follows a link at asal
    if (ja <= 0) {
        galatOS(nama, asal, ja == 0 ? ALASAN_TIDAK_ADA : alasan);
        return KOSONG_VAL;
    }
    if (ja == 2) {
        galatOS(nama, asal, ALASAN_ADALAH_DIREKTORI);
        return KOSONG_VAL;
    }
    int jt = jenisSaja(tujuan, &alasan);
    if (jt < 0) {
        galatOS(nama, tujuan, alasan);
        return KOSONG_VAL;
    }
    if (jt == 4) {
        galatOS(nama, tujuan, ALASAN_TAUTAN);
        return KOSONG_VAL;
    }
    if (jt == 2) {
        galatOS(nama, tujuan, ALASAN_ADALAH_DIREKTORI);
        return KOSONG_VAL;
    }

#ifdef _WIN32
    wchar_t* wa = keLebarJalur(asal);
    wchar_t* wt = keLebarJalur(tujuan);
    if (wa == NULL || wt == NULL) {
        free(wa);
        free(wt);
        galatOS(nama, asal, ALASAN_LAIN);
        return KOSONG_VAL;
    }
    if (jt > 0 && berkasSamaWin(wa, wt)) {
        free(wa);
        free(wt);
        galatOS(nama, tujuan, ALASAN_BERKAS_SAMA);
        return KOSONG_VAL;
    }
    if (jt > 0 && !timpa) {
        free(wa);
        free(wt);
        galatOS(nama, tujuan, ALASAN_SUDAH_ADA);
        return KOSONG_VAL;
    }
    BOOL ok = CopyFileW(wa, wt, timpa ? FALSE : TRUE);
    Alasan a = ok ? ALASAN_LAIN : alasanTerakhir();
    free(wa);
    free(wt);
    if (!ok) {
        galatOS(nama, tujuan, a);
        return KOSONG_VAL;
    }
    return INT_VAL(ukuran > (uint64_t)INT64_MAX ? INT64_MAX : (int64_t)ukuran);
#else
    int masuk = open(asal, O_RDONLY);
    if (masuk < 0) {
        galatOS(nama, asal, alasanTerakhir());
        return KOSONG_VAL;
    }
    struct stat sa;
    if (fstat(masuk, &sa) != 0) {
        Alasan a = alasanTerakhir();
        close(masuk);
        galatOS(nama, asal, a);
        return KOSONG_VAL;
    }
    if (jt > 0) {
        struct stat st;
        if (stat(tujuan, &st) == 0 && st.st_dev == sa.st_dev && st.st_ino == sa.st_ino) {
            close(masuk);
            galatOS(nama, tujuan, ALASAN_BERKAS_SAMA);
            return KOSONG_VAL;
        }
        if (!timpa) {
            close(masuk);
            galatOS(nama, tujuan, ALASAN_SUDAH_ADA);
            return KOSONG_VAL;
        }
    }
    int bendera = O_WRONLY | O_CREAT | (timpa ? O_TRUNC : O_EXCL);
#ifdef O_NOFOLLOW
    bendera |= O_NOFOLLOW;
#endif
    int keluar = open(tujuan, bendera, 0600);
    if (keluar < 0) {
        Alasan a = alasanTerakhir();
        close(masuk);
        galatOS(nama, tujuan, a);
        return KOSONG_VAL;
    }
    static char buf[65536];
    int64_t total = 0;
    bool gagal = false;
    Alasan a = ALASAN_LAIN;
    for (;;) {
        ssize_t n = read(masuk, buf, sizeof(buf));
        if (n < 0) {
            if (errno == EINTR) continue;
            a = alasanTerakhir();
            gagal = true;
            break;
        }
        if (n == 0) break;
        ssize_t tulis = 0;
        while (tulis < n) {
            ssize_t m = write(keluar, buf + tulis, (size_t)(n - tulis));
            if (m < 0) {
                if (errno == EINTR) continue;
                a = alasanTerakhir();
                gagal = true;
                break;
            }
            tulis += m;
        }
        if (gagal) break;
        total += n;
    }
    if (!gagal && fchmod(keluar, sa.st_mode & 0777) != 0) {
        a = alasanTerakhir();
        gagal = true;
    }
    if (close(keluar) != 0 && !gagal) {
        a = alasanTerakhir();
        gagal = true;
    }
    close(masuk);
    if (gagal) {
        unlink(tujuan);
        galatOS(nama, tujuan, a);
        return KOSONG_VAL;
    }
    return INT_VAL(total);
#endif
}

// _buat_eksklusif(jalur, direktori, nama) -> benar when this call created
// it, salah when something already exists there (the caller picks another
// random name). Files get 0600 and directories 0700 on POSIX, as mkstemp/
// mkdtemp do, so other users cannot read a temporary file.
Value nativeFnBuatEksklusif(int argCount, Value* args) {
    const char* nama = namaPublik(argCount, args, 2, "berkas_sementara");
    const char* jalur;
    if (!argumenDua(argCount, args, 3, nama, &jalur, NULL)) return KOSONG_VAL;
    if (ditolakSandbox(nama)) return KOSONG_VAL;
    bool direktori = !isFalsey(args[1]);
#ifdef _WIN32
    wchar_t* w = keLebarJalur(jalur);
    BOOL ok = FALSE;
    if (w != NULL) {
        if (direktori) {
            ok = CreateDirectoryW(w, NULL);
        } else {
            HANDLE h = CreateFileW(w, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
            ok = h != INVALID_HANDLE_VALUE;
            if (ok) CloseHandle(h);
        }
    }
    Alasan a = ok ? ALASAN_LAIN : alasanTerakhir();
    free(w);
#else
    bool ok;
    if (direktori) {
        ok = mkdir(jalur, 0700) == 0;
    } else {
        int fd = open(jalur, O_WRONLY | O_CREAT | O_EXCL, 0600);
        ok = fd >= 0;
        if (ok) close(fd);
    }
    Alasan a = ok ? ALASAN_LAIN : alasanTerakhir();
#endif
    if (ok) return BOOL_VAL(true);
    if (a == ALASAN_SUDAH_ADA) return BOOL_VAL(false);
    galatOS(nama, jalur, a);
    return KOSONG_VAL;
}

// _hapus_tautan(jalur, nama): remove the link itself, never its target. On
// Windows a directory symlink/junction is removed with RemoveDirectoryW,
// which deletes the reparse point and leaves the target's contents alone.
Value nativeFnHapusTautan(int argCount, Value* args) {
    const char* nama = namaPublik(argCount, args, 1, "hapus_direktori_bertingkat");
    const char* jalur;
    if (!argumenDua(argCount, args, 2, nama, &jalur, NULL)) return KOSONG_VAL;
    if (ditolakSandbox(nama)) return KOSONG_VAL;
    Alasan alasan = ALASAN_LAIN;
    int jenis = jenisSaja(jalur, &alasan);
    if (jenis != 4) {
        galatOS(nama, jalur, jenis == 0 ? ALASAN_TIDAK_ADA : jenis < 0 ? alasan : ALASAN_LAIN);
        return KOSONG_VAL;
    }
#ifdef _WIN32
    wchar_t* w = keLebarJalur(jalur);
    BOOL ok = FALSE;
    if (w != NULL) {
        DWORD attr = GetFileAttributesW(w);
        ok = (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY))
                 ? RemoveDirectoryW(w)
                 : DeleteFileW(w);
    }
    Alasan a = ok ? ALASAN_LAIN : alasanTerakhir();
    free(w);
#else
    bool ok = unlink(jalur) == 0;
    Alasan a = ok ? ALASAN_LAIN : alasanTerakhir();
#endif
    if (!ok) galatOS(nama, jalur, a);
    return KOSONG_VAL;
}

// _sha256_berkas(jalur, nama) -> SHA-256 heksa of the file contents, read in
// 64 KB blocks so a multi-gigabyte download is never held in memory.
Value nativeFnSha256Berkas(int argCount, Value* args) {
    const char* nama = namaPublik(argCount, args, 1, "sha256");
    const char* jalur;
    if (!argumenDua(argCount, args, 2, nama, &jalur, NULL)) return KOSONG_VAL;
    uint64_t ukuran = 0;
    double waktu = 0;
    Alasan alasan = ALASAN_LAIN;
    int jenis = jenisJalur(jalur, &ukuran, &waktu, &alasan);
    if (jenis <= 0 || jenis == 2) {
        galatOS(nama, jalur, jenis == 0 ? ALASAN_TIDAK_ADA : jenis == 2 ? ALASAN_ADALAH_DIREKTORI : alasan);
        return KOSONG_VAL;
    }
    FILE* f = sistemBukaBerkas(jalur, "rb");
    if (f == NULL) {
        galatOS(nama, jalur, ALASAN_AKSES_DITOLAK);
        return KOSONG_VAL;
    }
    mbedtls_sha256_context ctx;
    mbedtls_sha256_init(&ctx);
    mbedtls_sha256_starts(&ctx, 0);
    static unsigned char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        mbedtls_sha256_update(&ctx, buf, n);
    }
    bool gagal = ferror(f) != 0;
    fclose(f);
    unsigned char digest[32];
    mbedtls_sha256_finish(&ctx, digest);
    mbedtls_sha256_free(&ctx);
    if (gagal) {
        galatOS(nama, jalur, ALASAN_LAIN);
        return KOSONG_VAL;
    }
    static const char heksa[] = "0123456789abcdef";
    char hasil[65];
    for (int i = 0; i < 32; i++) {
        hasil[i * 2] = heksa[digest[i] >> 4];
        hasil[i * 2 + 1] = heksa[digest[i] & 15];
    }
    hasil[64] = '\0';
    return teks(hasil, 64);
}

// Copy `src` into `out` when it fits. The interpreter path is only useful
// whole: a truncated path would point somewhere else.
static bool salinJalur(char* out, size_t ukuran, const char* src, size_t panjang) {
    if (panjang == 0 || panjang >= ukuran) return false;
    memcpy(out, src, panjang);
    out[panjang] = '\0';
    return true;
}

bool sistemJalurInterpreter(char* out, size_t ukuran) {
#ifdef _WIN32
    DWORD kapasitas = MAX_PATH;
    for (;;) {
        wchar_t* w = malloc(sizeof(wchar_t) * kapasitas);
        if (w == NULL) return false;
        DWORD n = GetModuleFileNameW(NULL, w, kapasitas);
        if (n > 0 && n < kapasitas) {
            char* utf8 = keUtf8(w);
            free(w);
            if (utf8 == NULL) return false;
            bool ok = salinJalur(out, ukuran, utf8, strlen(utf8));
            free(utf8);
            return ok;
        }
        free(w);
        if (n == 0 || kapasitas > 32768) break;
        kapasitas *= 2;
    }
#elif defined(__APPLE__)
    char buf[4096];
    uint32_t panjangBuf = sizeof(buf);
    if (_NSGetExecutablePath(buf, &panjangBuf) == 0) {
        char nyata[PATH_MAX];
        const char* p = realpath(buf, nyata) != NULL ? nyata : buf;
        return salinJalur(out, ukuran, p, strlen(p));
    }
#else
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n > 0) return salinJalur(out, ukuran, buf, (size_t)n);
#endif
    if (programArgv0 != NULL) {
#ifndef _WIN32
        char nyata[PATH_MAX];
        if (realpath(programArgv0, nyata) != NULL) return salinJalur(out, ukuran, nyata, strlen(nyata));
#endif
        return salinJalur(out, ukuran, programArgv0, strlen(programArgv0));
    }
    return false;
}

// jalur_indk() -> absolute path of the running interpreter (sys.executable).
Value nativeFnJalurIndk(int argCount, Value* args) {
    (void)args;
    if (argCount != 0) {
        nativeRaiseKelas(vm.galatTipe, "jalur_indk() tidak menerima argumen");
        return KOSONG_VAL;
    }
    char buf[4096];
    if (!sistemJalurInterpreter(buf, sizeof(buf))) {
        nativeRaiseKelas(vm.galatOS, "jalur_indk(): lokasi interpreter tidak diketahui");
        return KOSONG_VAL;
    }
    return teks(buf, strlen(buf));
}

// ---------------------------------------------------------------------------
// Running programs
// ---------------------------------------------------------------------------

typedef struct {
    char* data;
    size_t length;
} Bita;

static bool bitaTambah(Bita* b, const char* data, size_t n) {
    if (b->length + n > KELUARAN_MAKS) return false;
    char* baru = realloc(b->data, b->length + n + 1);
    if (baru == NULL) return false;
    memcpy(baru + b->length, data, n);
    b->data = baru;
    b->length += n;
    b->data[b->length] = '\0';
    return true;
}

// Build the (kode, keluaran, galat) tuple. Output is normalised like Python's
// text=True: "\r\n" and "\r" become "\n", so results match across platforms.
static Value hasilProses(int64_t kode, Bita* keluaran, Bita* galat) {
    ObjTuple* hasil = newTuple();
    push(OBJ_VAL(hasil));                                 // GC: root while filling
    writeValueArray(&hasil->items, INT_VAL(kode));
    Bita* aliran[2] = {keluaran, galat};
    for (int i = 0; i < 2; i++) {
        size_t n = aliran[i]->data != NULL ? normalizeNewlines(aliran[i]->data, aliran[i]->length) : 0;
        Value v = teks(aliran[i]->data != NULL ? aliran[i]->data : "", n);
        push(v);
        writeValueArray(&hasil->items, v);
        pop();
    }
    pop();
    return OBJ_VAL(hasil);
}

#ifdef _WIN32
// Append `arg` to `cmd` quoted the way the MSVCRT/CommandLineToArgvW parser
// splits it back: quotes only when needed (or always, with `paksa`),
// backslashes doubled only when they precede a quote.
static bool kutipArgumen(Bita* cmd, const char* arg, bool paksa) {
    if (cmd->length > 0 && !bitaTambah(cmd, " ", 1)) return false;
    if (!paksa && arg[0] != '\0' && strpbrk(arg, " \t\n\v\"") == NULL) return bitaTambah(cmd, arg, strlen(arg));
    if (!bitaTambah(cmd, "\"", 1)) return false;
    for (const char* p = arg;; p++) {
        size_t garis = 0;
        while (*p == '\\') { garis++; p++; }
        if (*p == '\0') {
            for (size_t i = 0; i < garis * 2; i++) if (!bitaTambah(cmd, "\\", 1)) return false;
            break;
        }
        if (*p == '"') {
            for (size_t i = 0; i < garis * 2 + 1; i++) if (!bitaTambah(cmd, "\\", 1)) return false;
        } else {
            for (size_t i = 0; i < garis; i++) if (!bitaTambah(cmd, "\\", 1)) return false;
        }
        if (!bitaTambah(cmd, p, 1)) return false;
    }
    return bitaTambah(cmd, "\"", 1);
}

// CreateProcessW menjalankan .bat/.cmd lewat cmd.exe, yang mengurai baris
// perintah dengan aturannya sendiri, bukan aturan CommandLineToArgvW di atas:
// & | < > ^ ( ) di luar kutip memisahkan perintah, dan %VAR% / !VAR!
// diperluas bahkan di dalam kutip. "Tanpa shell" tidak berlaku untuk berkas
// batch, jadi argumennya selalu dikutip, dan karakter yang tidak bisa
// dikutip dengan aman untuk cmd.exe ditolak (T-W6; sama arahnya dengan
// perbaikan CVE-2024-24576 di Rust). Windows membuang titik dan spasi di
// akhir nama berkas, jadi "x.bat." dan "x.bat " juga batch.
static bool adalahBerkasBatch(const char* program) {
    size_t n = strlen(program);
    while (n > 0 && (program[n - 1] == ' ' || program[n - 1] == '.')) n--;
    if (n < 4) return false;
    const char* ekstensi = program + n - 4;
    return _strnicmp(ekstensi, ".bat", 4) == 0 || _strnicmp(ekstensi, ".cmd", 4) == 0;
}

static HANDLE berkasSementara(void) {
    wchar_t dir[MAX_PATH + 1], nama[MAX_PATH + 1];
    if (GetTempPathW(MAX_PATH + 1, dir) == 0) return INVALID_HANDLE_VALUE;
    if (GetTempFileNameW(dir, L"ikp", 0, nama) == 0) return INVALID_HANDLE_VALUE;
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};    // inheritable by the child
    return CreateFileW(nama, GENERIC_READ | GENERIC_WRITE,
                       FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, &sa,
                       CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
}

static bool bacaHandle(HANDLE h, Bita* out) {
    SetFilePointer(h, 0, NULL, FILE_BEGIN);
    char buf[65536];
    DWORD n;
    while (ReadFile(h, buf, sizeof(buf), &n, NULL) && n > 0) {
        if (!bitaTambah(out, buf, n)) return false;
    }
    return true;
}
#else
static int berkasSementara(void) {
    const char* dir = getenv("TMPDIR");
    if (dir == NULL || dir[0] == '\0') dir = "/tmp";
    char jalur[4096];
    snprintf(jalur, sizeof(jalur), "%s/indk-proses-XXXXXX", dir);
    int fd = mkstemp(jalur);
    if (fd >= 0) unlink(jalur);   // anonymous from now on, gone when closed
    return fd;
}

static bool bacaFd(int fd, Bita* out) {
    if (lseek(fd, 0, SEEK_SET) < 0) return false;
    char buf[65536];
    for (;;) {
        ssize_t n = read(fd, buf, sizeof(buf));
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return n == 0;
        if (!bitaTambah(out, buf, (size_t)n)) return false;
    }
}

static bool tulisFd(int fd, const char* data, size_t n) {
    while (n > 0) {
        ssize_t w = write(fd, data, n);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) return false;
        data += w;
        n -= (size_t)w;
    }
    return true;
}
#endif

// _jalankan_proses(perintah, masukan) -> (kode_keluar, keluaran, galat).
// `perintah` is a list/tuple of teks, run WITHOUT a shell. The child's stdin,
// stdout and stderr are temporary files rather than pipes, so a child that
// writes a lot to both streams can never deadlock against us.
Value nativeFnJalankanProses(int argCount, Value* args) {
    if (argCount != 2 || sequenceItems(args[0]) == NULL || !IS_STRING(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "_jalankan_proses(perintah, masukan) memerlukan daftar teks dan teks");
        return KOSONG_VAL;
    }
    if (ditolakSandbox("proses.jalankan")) return KOSONG_VAL;
    ValueArray* items = sequenceItems(args[0]);
    if (items->count == 0) {
        nativeRaiseKelas(vm.galatNilai, "perintah tidak boleh kosong");
        return KOSONG_VAL;
    }
    for (int i = 0; i < items->count; i++) {
        if (!IS_STRING(items->values[i])) {
            nativeRaiseKelas(vm.galatTipe, "setiap bagian perintah harus teks");
            return KOSONG_VAL;
        }
        ObjString* s = AS_STRING(items->values[i]);
        if ((size_t)s->length != strlen(s->chars)) {
            nativeRaiseKelas(vm.galatNilai, "perintah tidak boleh memuat karakter NUL");
            return KOSONG_VAL;
        }
    }
    const char* program = AS_CSTRING(items->values[0]);
    ObjString* masukan = AS_STRING(args[1]);
    Bita keluaran = {NULL, 0}, galat = {NULL, 0};
    int64_t kode = -1;
    bool terlaluBesar = false;

#ifdef _WIN32
    bool batch = adalahBerkasBatch(program);
    if (batch) {
        for (int i = 0; i < items->count; i++) {
            if (strpbrk(AS_CSTRING(items->values[i]), "\"%!\r\n") != NULL) {
                nativeRaiseKelas(vm.galatNilai,
                                 "perintah untuk berkas .bat/.cmd tidak boleh memuat \", %%, !, atau baris baru "
                                 "(cmd.exe dapat menafsirkannya sebagai perintah)");
                return KOSONG_VAL;
            }
        }
    }
    Bita cmd = {NULL, 0};
    for (int i = 0; i < items->count; i++) {
        if (!kutipArgumen(&cmd, AS_CSTRING(items->values[i]), batch)) {
            free(cmd.data);
            nativeRaiseKelas(vm.galatOS, "perintah terlalu panjang");
            return KOSONG_VAL;
        }
    }
    wchar_t* cmdW = keLebar(cmd.data != NULL ? cmd.data : "");
    free(cmd.data);
    HANDLE hIn = berkasSementara(), hOut = berkasSementara(), hErr = berkasSementara();
    if (cmdW == NULL || hIn == INVALID_HANDLE_VALUE || hOut == INVALID_HANDLE_VALUE ||
        hErr == INVALID_HANDLE_VALUE) {
        free(cmdW);
        if (hIn != INVALID_HANDLE_VALUE) CloseHandle(hIn);
        if (hOut != INVALID_HANDLE_VALUE) CloseHandle(hOut);
        if (hErr != INVALID_HANDLE_VALUE) CloseHandle(hErr);
        nativeRaiseKelas(vm.galatOS, "tidak dapat membuat berkas sementara untuk proses");
        return KOSONG_VAL;
    }
    DWORD tertulis;
    if (masukan->length > 0) WriteFile(hIn, masukan->chars, (DWORD)masukan->length, &tertulis, NULL);
    SetFilePointer(hIn, 0, NULL, FILE_BEGIN);

    STARTUPINFOW si;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = hIn;
    si.hStdOutput = hOut;
    si.hStdError = hErr;
    PROCESS_INFORMATION pi;
    fflush(stdout);
    fflush(stderr);
    BOOL dimulai = CreateProcessW(NULL, cmdW, NULL, NULL, TRUE, CREATE_NO_WINDOW,
                                  NULL, NULL, &si, &pi);
    Alasan alasan = dimulai ? ALASAN_LAIN : alasanTerakhir();
    free(cmdW);
    if (dimulai) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD k = 0;
        GetExitCodeProcess(pi.hProcess, &k);
        kode = (int64_t)k;
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        terlaluBesar = !bacaHandle(hOut, &keluaran) || !bacaHandle(hErr, &galat);
    }
    CloseHandle(hIn);
    CloseHandle(hOut);
    CloseHandle(hErr);
    if (!dimulai) {
        nativeRaiseKelas(vm.galatOS, "program '%s' %s", program,
                         alasan == ALASAN_TIDAK_ADA ? "tidak ditemukan" : "tidak dapat dijalankan");
        return KOSONG_VAL;
    }
#else
    char** argv = malloc(sizeof(char*) * ((size_t)items->count + 1));
    int fdIn = berkasSementara(), fdOut = berkasSementara(), fdErr = berkasSementara();
    int lapor[2] = {-1, -1};
    if (argv == NULL || fdIn < 0 || fdOut < 0 || fdErr < 0 || pipe(lapor) != 0) {
        free(argv);
        if (fdIn >= 0) close(fdIn);
        if (fdOut >= 0) close(fdOut);
        if (fdErr >= 0) close(fdErr);
        nativeRaiseKelas(vm.galatOS, "tidak dapat menyiapkan proses");
        return KOSONG_VAL;
    }
    for (int i = 0; i < items->count; i++) argv[i] = AS_STRING(items->values[i])->chars;
    argv[items->count] = NULL;
    // The child reports a failed exec through this pipe; CLOEXEC closes it
    // on a successful exec, so the parent then reads 0 bytes.
    fcntl(lapor[1], F_SETFD, FD_CLOEXEC);
    tulisFd(fdIn, masukan->chars, (size_t)masukan->length);
    lseek(fdIn, 0, SEEK_SET);

    fflush(stdout);   // or the child inherits our unflushed buffer and prints it twice
    fflush(stderr);
    pid_t pid = fork();
    if (pid == 0) {
        // SIG_IGN diwariskan lewat exec; kembalikan hanya bila kita yang mengubah.
        if (sigpipeDiabaikan) signal(SIGPIPE, SIG_DFL);
        close(lapor[0]);
        dup2(fdIn, 0);
        dup2(fdOut, 1);
        dup2(fdErr, 2);
        execvp(argv[0], argv);
        int e = errno;
        tulisFd(lapor[1], (const char*)&e, sizeof(e));
        _exit(127);
    }
    close(lapor[1]);
    free(argv);
    int errnoAnak = 0;
    ssize_t n = 0;
    if (pid > 0) {
        do {
            n = read(lapor[0], &errnoAnak, sizeof(errnoAnak));
        } while (n < 0 && errno == EINTR);
        int status = 0;
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
        if (WIFEXITED(status)) kode = WEXITSTATUS(status);
        else if (WIFSIGNALED(status)) kode = -(int64_t)WTERMSIG(status);   // like Python
    }
    close(lapor[0]);
    if (pid > 0 && n != (ssize_t)sizeof(errnoAnak)) {
        terlaluBesar = !bacaFd(fdOut, &keluaran) || !bacaFd(fdErr, &galat);
    }
    close(fdIn);
    close(fdOut);
    close(fdErr);
    if (pid < 0 || n == (ssize_t)sizeof(errnoAnak)) {
        free(keluaran.data);
        free(galat.data);
        errno = errnoAnak;
        nativeRaiseKelas(vm.galatOS, "program '%s' %s", program,
                         pid > 0 && errnoAnak == ENOENT ? "tidak ditemukan" : "tidak dapat dijalankan");
        return KOSONG_VAL;
    }
#endif
    if (terlaluBesar) {
        free(keluaran.data);
        free(galat.data);
        nativeRaiseKelas(vm.galatOS, "keluaran proses melebihi %u MB", KELUARAN_MAKS / (1024u * 1024u));
        return KOSONG_VAL;
    }
    Value hasil = hasilProses(kode, &keluaran, &galat);
    free(keluaran.data);
    free(galat.data);
    return hasil;
}

// ---------------------------------------------------------------------------
// Helpers for safe archive extraction (src/arsip.c, Fase 23)
// ---------------------------------------------------------------------------

// Like jenisJalur(), but a symbolic link (or, on Windows, any reparse point:
// symlink, junction, mount point) is reported as SISTEM_JALUR_TAUTAN instead
// of being followed. Extraction walks every component below the destination
// with this, so an entry can never be written through a link that already
// exists there.
int sistemJenisTanpaTautan(const char* jalur) {
#ifdef _WIN32
    wchar_t* w = keLebarJalur(jalur);
    if (w == NULL) return SISTEM_JALUR_GALAT;
    DWORD atribut = GetFileAttributesW(w);
    Alasan a = atribut == INVALID_FILE_ATTRIBUTES ? alasanTerakhir() : ALASAN_LAIN;   // before free()
    free(w);
    if (atribut == INVALID_FILE_ATTRIBUTES) {
        return a == ALASAN_TIDAK_ADA || a == ALASAN_BUKAN_DIREKTORI ? SISTEM_JALUR_TIDAK_ADA
                                                                     : SISTEM_JALUR_GALAT;
    }
    if (atribut & FILE_ATTRIBUTE_REPARSE_POINT) return SISTEM_JALUR_TAUTAN;
    return (atribut & FILE_ATTRIBUTE_DIRECTORY) ? SISTEM_JALUR_DIREKTORI : SISTEM_JALUR_BERKAS;
#else
    struct stat st;
    if (lstat(jalur, &st) != 0) {
        Alasan a = alasanTerakhir();
        return a == ALASAN_TIDAK_ADA || a == ALASAN_BUKAN_DIREKTORI ? SISTEM_JALUR_TIDAK_ADA
                                                                     : SISTEM_JALUR_GALAT;
    }
    if (S_ISLNK(st.st_mode)) return SISTEM_JALUR_TAUTAN;
    if (S_ISDIR(st.st_mode)) return SISTEM_JALUR_DIREKTORI;
    if (S_ISREG(st.st_mode)) return SISTEM_JALUR_BERKAS;
    return SISTEM_JALUR_LAIN;
#endif
}

bool sistemBuatSatuDirektori(const char* jalur) {
#ifdef _WIN32
    wchar_t* w = keLebarJalur(jalur);
    BOOL ok = w != NULL && CreateDirectoryW(w, NULL);
    free(w);
    return ok != 0;
#else
    return mkdir(jalur, 0777) == 0;
#endif
}

// Open `jalur` for writing (create or truncate), refusing to follow a link
// at the final component. POSIX gets that atomically from O_NOFOLLOW;
// Windows has no equivalent for _wfopen, so the caller must have checked the
// component with sistemJenisTanpaTautan() first (a race remains there, and
// is documented in the plan).
FILE* sistemBukaTulisTanpaTautan(const char* jalur) {
#ifdef _WIN32
    if (sistemJenisTanpaTautan(jalur) == SISTEM_JALUR_TAUTAN) return NULL;
    return sistemBukaBerkas(jalur, "wb");
#else
    int fd = open(jalur, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0666);
    if (fd < 0) return NULL;
    FILE* f = fdopen(fd, "wb");
    if (f == NULL) close(fd);
    return f;
#endif
}
