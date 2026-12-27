// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// Incremental binary file I/O -- see aliran.h.
//
// Error policy: wrong argument types -> GalatTipe; bad values, a closed
// stream, a line over its limit, invalid UTF-8 -> GalatNilai; anything the
// operating system refuses -> GalatOS.

#if !defined(_WIN32)
#define _DEFAULT_SOURCE          // fseeko, ftello: hidden by -std=c11
#define _FILE_OFFSET_BITS 64     // positions past 2 GiB on 32-bit systems
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aliran.h"
#include "kompres.h"
#include "object.h"
#include "sistem.h"
#include "vm.h"

// One call returns one 16-byte Value per byte, so a single read is capped;
// larger data is read in several calls.
#define ALIRAN_BACA_MAKS (16LL * 1024 * 1024)
#define UTF8_LEBAR_MAKS 4

#ifdef _WIN32
    #define pindahBerkas(f, geser, asal) _fseeki64((f), (geser), (asal))
    #define posisiBerkas(f) _ftelli64(f)
#else
    #define pindahBerkas(f, geser, asal) fseeko((f), (off_t)(geser), (asal))
    #define posisiBerkas(f) ((int64_t)ftello(f))
#endif

// Width of the UTF-8 sequence that starts with `c`, or 0 when `c` cannot
// start one.
static int lebarUtf8(uint8_t c) {
    if (c < 0x80) return 1;
    if (c >= 0xc2 && c < 0xe0) return 2;
    if (c >= 0xe0 && c < 0xf0) return 3;
    if (c >= 0xf0 && c < 0xf5) return 4;
    return 0;
}

bool aliranUtf8Sah(const uint8_t* s, size_t n) {
    size_t i = 0;
    while (i < n) {
        int lebar = lebarUtf8(s[i]);
        if (lebar == 0 || (size_t)lebar > n - i) return false;
        for (int j = 1; j < lebar; j++) {
            if ((s[i + j] & 0xc0) != 0x80) return false;
        }
        if (s[i] == 0xe0 && s[i + 1] < 0xa0) return false;    // overlong
        if (s[i] == 0xed && s[i + 1] >= 0xa0) return false;   // surrogate
        if (s[i] == 0xf0 && s[i + 1] < 0x90) return false;    // overlong
        if (s[i] == 0xf4 && s[i + 1] >= 0x90) return false;   // > U+10FFFF
        i += (size_t)lebar;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Arguments
// ---------------------------------------------------------------------------

// The open FILE* of args[0]; NULL after raising.
static FILE* ambilAliran(int argCount, int harap, Value* args, const char* nama) {
    if (argCount != harap || !IS_FILE(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "%s(): argumen tidak sah", nama);
        return NULL;
    }
    ObjFile* berkas = AS_FILE(args[0]);
    if (!berkas->isOpen || berkas->handle == NULL) {
        nativeRaiseKelas(vm.galatNilai, "%s(): aliran sudah ditutup", nama);
        return NULL;
    }
    return (FILE*)berkas->handle;
}

static bool ambilUkuran(Value v, const char* nama, const char* peran, int64_t* n) {
    if (!IS_INT(v)) {
        nativeRaiseKelas(vm.galatTipe, "%s(): %s harus bulat", nama, peran);
        return false;
    }
    if (AS_INT(v) < 1 || AS_INT(v) > ALIRAN_BACA_MAKS) {
        nativeRaiseKelas(vm.galatNilai, "%s(): %s harus 1..%lld bita, bukan %lld", nama, peran,
                         ALIRAN_BACA_MAKS, (long long)AS_INT(v));
        return false;
    }
    *n = AS_INT(v);
    return true;
}

static Value gagalOS(Value berkas, const char* nama, const char* apa) {
    nativeRaiseKelas(vm.galatOS, "%s(): '%s' %s", nama, AS_FILE(berkas)->path->chars, apa);
    return KOSONG_VAL;
}

static Value gagalMemori(const char* nama) {
    nativeRaiseKelas(vm.galatNilai, "%s(): memori tidak cukup", nama);
    return KOSONG_VAL;
}

// ---------------------------------------------------------------------------
// Natives
// ---------------------------------------------------------------------------

Value nativeFnAliranBuka(int argCount, Value* args) {
    if (argCount != 2 || !IS_STRING(args[0]) || !IS_STRING(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "aliran.buka(): jalur dan mode harus teks");
        return KOSONG_VAL;
    }
    ObjString* jalur = AS_STRING(args[0]);
    const char* mode = AS_CSTRING(args[1]);
    const char* cmode = strcmp(mode, "b") == 0 ? "rb"
                      : strcmp(mode, "t") == 0 ? "wb"
                      : strcmp(mode, "s") == 0 ? "ab" : NULL;
    if (cmode == NULL) {
        nativeRaiseKelas(vm.galatNilai,
                         "aliran.buka(): mode tidak dikenal '%s' (pakai \"b\", \"t\", atau \"s\")", mode);
        return KOSONG_VAL;
    }
    // A NUL would silently open the path in front of it.
    if (strlen(jalur->chars) != (size_t)jalur->length) {
        nativeRaiseKelas(vm.galatNilai, "aliran.buka(): jalur memuat karakter NUL");
        return KOSONG_VAL;
    }
    FILE* f = sistemBukaBerkasAtauGalat("aliran.buka", jalur->chars, cmode);
    if (f == NULL) return KOSONG_VAL;
    // The initial position of an append stream differs between C libraries.
    // Harmless failure: a pipe has no position.
    if (mode[0] == 's') (void)pindahBerkas(f, 0, SEEK_END);
    return OBJ_VAL(newFile(f, jalur));
}

// _aliran_baca(berkas, n) -> daftar of up to n bytes; shorter only at the end
// of the file, empty when nothing is left.
Value nativeFnAliranBaca(int argCount, Value* args) {
    const char* nama = "aliran.baca";
    FILE* f = ambilAliran(argCount, 2, args, nama);
    int64_t n;
    if (f == NULL || !ambilUkuran(args[1], nama, "n", &n)) return KOSONG_VAL;
    uint8_t* sangga = malloc((size_t)n);
    if (sangga == NULL) return gagalMemori(nama);
    clearerr(f);   // a file that grew since the last read continues
    size_t dapat = fread(sangga, 1, (size_t)n, f);
    if (ferror(f)) {
        free(sangga);
        return gagalOS(args[0], nama, "gagal dibaca");
    }
    Value hasil = kompresDaftarBita(sangga, dapat);
    free(sangga);
    return hasil;
}

// Undo a read whose bytes were refused, so they can still be read raw (or
// again, once a growing file holds the rest of a character). A pipe cannot
// move back; the error that follows says enough there.
static void batalBaca(FILE* f, size_t n) {
    (void)pindahBerkas(f, -(int64_t)n, SEEK_CUR);
}

// How many bytes are missing from the UTF-8 sequence cut off at the end of
// s[0..n), or 0. Garbage is left for the validity check.
static int kurangUtf8(const uint8_t* s, size_t n) {
    for (size_t mundur = 1; mundur < UTF8_LEBAR_MAKS && mundur <= n; mundur++) {
        uint8_t c = s[n - mundur];
        if ((c & 0xc0) == 0x80) continue;
        int lebar = lebarUtf8(c);
        return lebar > (int)mundur ? lebar - (int)mundur : 0;
    }
    return 0;
}

// _aliran_baca_teks(berkas, n) -> teks of n bytes, plus up to 3 more when the
// last character would otherwise be cut in half. "" at the end of the file.
Value nativeFnAliranBacaTeks(int argCount, Value* args) {
    const char* nama = "aliran.baca_teks";
    FILE* f = ambilAliran(argCount, 2, args, nama);
    int64_t n;
    if (f == NULL || !ambilUkuran(args[1], nama, "n", &n)) return KOSONG_VAL;
    uint8_t* sangga = malloc((size_t)n + UTF8_LEBAR_MAKS);
    if (sangga == NULL) return gagalMemori(nama);
    clearerr(f);
    size_t dapat = fread(sangga, 1, (size_t)n, f);
    int kurang = kurangUtf8(sangga, dapat);
    if (kurang > 0) dapat += fread(sangga + dapat, 1, (size_t)kurang, f);
    if (ferror(f)) {
        free(sangga);
        return gagalOS(args[0], nama, "gagal dibaca");
    }
    if (!aliranUtf8Sah(sangga, dapat)) {
        free(sangga);
        batalBaca(f, dapat);
        nativeRaiseKelas(vm.galatNilai, "%s(): isi bukan UTF-8 yang sah", nama);
        return KOSONG_VAL;
    }
    Value hasil = OBJ_VAL(copyString((const char*)sangga, (int)dapat));
    free(sangga);
    return hasil;
}

// Read one line, "\n" included, into a malloc'd buffer (*baris, *n). At most
// `batas` bytes before the "\n". False after raising.
static bool bacaSatuBaris(Value berkas, FILE* f, const char* nama, int64_t batas,
                          uint8_t** baris, size_t* n) {
    size_t kapasitas = 256;
    uint8_t* sangga = malloc(kapasitas);
    size_t isi = 0;
    int c = EOF;
    clearerr(f);
    while (sangga != NULL && (c = getc(f)) != EOF) {
        if (c != '\n' && isi == (size_t)batas) {
            free(sangga);
            nativeRaiseKelas(vm.galatNilai, "%s(): baris melebihi batas %lld bita", nama,
                             (long long)batas);
            return false;
        }
        if (isi == kapasitas) {
            uint8_t* baru = realloc(sangga, kapasitas * 2);
            if (baru == NULL) free(sangga);
            sangga = baru;
            kapasitas *= 2;
            if (sangga == NULL) break;
        }
        sangga[isi++] = (uint8_t)c;
        if (c == '\n') break;
    }
    if (sangga == NULL) {
        gagalMemori(nama);
        return false;
    }
    if (ferror(f)) {
        free(sangga);
        gagalOS(berkas, nama, "gagal dibaca");
        return false;
    }
    *baris = sangga;
    *n = isi;
    return true;
}

// _aliran_baca_baris(berkas, batas, mentah) -> kosong at the end of the file.
// mentah: the exact bytes, "\n" included. Otherwise teks without "\n"/"\r\n".
Value nativeFnAliranBacaBaris(int argCount, Value* args) {
    const char* nama = "aliran.baca_baris";
    FILE* f = ambilAliran(argCount, 3, args, nama);
    int64_t batas;
    if (f == NULL || !ambilUkuran(args[1], nama, "batas", &batas)) return KOSONG_VAL;
    if (!IS_BOOL(args[2])) {
        nativeRaiseKelas(vm.galatTipe, "%s(): mentah harus logika", nama);
        return KOSONG_VAL;
    }
    uint8_t* baris;
    size_t n;
    if (!bacaSatuBaris(args[0], f, nama, batas, &baris, &n)) return KOSONG_VAL;
    Value hasil = KOSONG_VAL;
    size_t terbaca = n;
    if (n > 0 && AS_BOOL(args[2])) {
        hasil = kompresDaftarBita(baris, n);
    } else if (n > 0) {
        if (baris[n - 1] == '\n') {
            n--;
            if (n > 0 && baris[n - 1] == '\r') n--;
        }
        if (aliranUtf8Sah(baris, n)) {
            hasil = OBJ_VAL(copyString((const char*)baris, (int)n));
        } else {
            batalBaca(f, terbaca);
            nativeRaiseKelas(vm.galatNilai,
                             "%s(): baris bukan UTF-8 yang sah (pakai mentah=benar)", nama);
        }
    }
    free(baris);
    return hasil;
}

// _aliran_tulis(berkas, data) -> bytes written.
Value nativeFnAliranTulis(int argCount, Value* args) {
    const char* nama = "aliran.tulis";
    FILE* f = ambilAliran(argCount, 2, args, nama);
    if (f == NULL) return KOSONG_VAL;
    const uint8_t* data;
    size_t n;
    bool milik;
    if (!kompresAmbilBita(args[1], "aliran.tulis()", &data, &n, &milik)) return KOSONG_VAL;
    bool ok = n == 0 || fwrite(data, 1, n, f) == n;
    if (milik) free((void*)data);
    if (!ok) return gagalOS(args[0], nama, "gagal ditulis");
    return INT_VAL((int64_t)n);
}

Value nativeFnAliranPosisi(int argCount, Value* args) {
    const char* nama = "aliran.posisi";
    FILE* f = ambilAliran(argCount, 1, args, nama);
    if (f == NULL) return KOSONG_VAL;
    int64_t posisi = posisiBerkas(f);
    if (posisi < 0) return gagalOS(args[0], nama, "tidak punya posisi");
    return INT_VAL(posisi);
}

// _aliran_pindah(berkas, geser, asal) -> the new position, from the start.
Value nativeFnAliranPindah(int argCount, Value* args) {
    const char* nama = "aliran.pindah";
    FILE* f = ambilAliran(argCount, 3, args, nama);
    if (f == NULL) return KOSONG_VAL;
    if (!IS_INT(args[1]) || !IS_STRING(args[2])) {
        nativeRaiseKelas(vm.galatTipe, "%s(): geser harus bulat dan asal harus teks", nama);
        return KOSONG_VAL;
    }
    const char* asal = AS_CSTRING(args[2]);
    int cAsal = strcmp(asal, "awal") == 0 ? SEEK_SET
              : strcmp(asal, "kini") == 0 ? SEEK_CUR
              : strcmp(asal, "akhir") == 0 ? SEEK_END : -1;
    if (cAsal < 0) {
        nativeRaiseKelas(vm.galatNilai,
                         "%s(): asal harus \"awal\", \"kini\", atau \"akhir\", bukan '%s'", nama, asal);
        return KOSONG_VAL;
    }
    int64_t semula = posisiBerkas(f);
    if (semula < 0) return gagalOS(args[0], nama, "tidak punya posisi");
    // The base position decides whether the target is before the start, and C
    // libraries disagree about reporting that, so compute it here.
    int64_t dasar = 0;
    if (cAsal == SEEK_CUR) dasar = semula;
    if (cAsal == SEEK_END) {
        if (pindahBerkas(f, 0, SEEK_END) != 0) return gagalOS(args[0], nama, "gagal dipindah posisinya");
        dasar = posisiBerkas(f);
    }
    int64_t geser = AS_INT(args[1]);
    bool sebelumAwal = geser < 0 && geser < -dasar;
    bool terlaluJauh = geser > INT64_MAX - dasar;
    if (sebelumAwal || terlaluJauh) {
        (void)pindahBerkas(f, semula, SEEK_SET);
        nativeRaiseKelas(vm.galatNilai, "%s(): posisi tujuan %s", nama,
                         sebelumAwal ? "sebelum awal berkas" : "terlalu besar");
        return KOSONG_VAL;
    }
    if (pindahBerkas(f, dasar + geser, SEEK_SET) != 0) {
        return gagalOS(args[0], nama, "gagal dipindah posisinya");
    }
    return INT_VAL(dasar + geser);
}

Value nativeFnAliranSiram(int argCount, Value* args) {
    const char* nama = "aliran.siram";
    FILE* f = ambilAliran(argCount, 1, args, nama);
    if (f == NULL) return KOSONG_VAL;
    if (fflush(f) != 0) return gagalOS(args[0], nama, "gagal ditulis");
    return KOSONG_VAL;
}

// Safe to repeat. Unlike the tutup() builtin it reports a failure: the last
// buffered bytes are only written here, so a full disk may surface now.
Value nativeFnAliranTutup(int argCount, Value* args) {
    const char* nama = "aliran.tutup";
    if (argCount != 1 || !IS_FILE(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "%s(): argumen tidak sah", nama);
        return KOSONG_VAL;
    }
    ObjFile* berkas = AS_FILE(args[0]);
    if (!berkas->isOpen || berkas->handle == NULL) return KOSONG_VAL;
    FILE* f = (FILE*)berkas->handle;
    berkas->handle = NULL;
    berkas->isOpen = false;
    if (fclose(f) != 0) return gagalOS(args[0], nama, "gagal ditulis");
    return KOSONG_VAL;
}
