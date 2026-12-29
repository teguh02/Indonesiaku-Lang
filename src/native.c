// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// usleep() is POSIX, not C11: glibc hides it under -std=c11 unless a
// feature-test macro is set before the first system header (GCC 14 treats
// the implicit declaration as an error).
#if !defined(_WIN32)
#define _DEFAULT_SOURCE
#endif

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <time.h>
#include <errno.h>

#ifdef _WIN32
    #include <winsock2.h>   // sebelum windows.h, atau MinGW memperingatkan
    #include <ws2tcpip.h>
    #include <windows.h>
    typedef SOCKET indk_socket_t;
    #define INDK_INVALID_SOCKET INVALID_SOCKET
    #define INDK_CLOSESOCKET(s) closesocket(s)
#else
    #include <unistd.h>
    #include <fcntl.h>
    #include <poll.h>
    #include <sys/socket.h>
    // struct timeval dan suseconds_t (dipakai soket_batas_waktu) berasal dari
    // sini. glibc menariknya diam-diam lewat header lain, musl TIDAK: tanpa
    // baris ini build di Alpine gagal dengan "'suseconds_t' undeclared".
    #include <sys/time.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    typedef int indk_socket_t;
    #define INDK_INVALID_SOCKET (-1)
    #define INDK_CLOSESOCKET(s) close(s)
#endif

#include "native.h"
#include "tls.h"
#include "mbedtls/md.h"
#include "mbedtls/pkcs5.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#include "sistem.h"
#include "tugas.h"
#include "vm.h"
#include "object.h"
#include "memory.h"
#include "common.h"

// ============================================================================
// FUNGSI MATEMATIKA - IMPLEMENTASI
// ============================================================================

// Keduanya menerima bentuk varargs LAMA (min(3, 1, 2)) dan satu argumen
// urutan (min([3, 1, 2])), seperti Python. Lihat minMax() di bawah.
static Value minMax(int argCount, Value* args, bool wantMax, const char* nama);

Value nativeFnMin(int argCount, Value* args) {
    return minMax(argCount, args, false, "min");
}

Value nativeFnMax(int argCount, Value* args) {
    return minMax(argCount, args, true, "max");
}

Value nativeFnAbs(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "abs() memerlukan 1 argumen");
        return NUMBER_VAL(0);
    }
    if (!IS_NUMBER(args[0])) {
        nativeRaise("abs() hanya menerima angka");
        return NUMBER_VAL(0);
    }
    if (IS_INT(args[0])) {
        int64_t n = AS_INT(args[0]);
        if (n == INT64_MIN) {
            nativeRaiseKelas(vm.galatLuapan, "abs() melebihi jangkauan bilangan bulat");
            return NUMBER_VAL(0);
        }
        return INT_VAL(n < 0 ? -n : n);       // abs() of a bulat stays bulat
    }
    return NUMBER_VAL(fabs(AS_NUMBER(args[0])));
}

Value nativeFnAkar(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "akar() memerlukan 1 argumen");
        return NUMBER_VAL(0);
    }
    if (!IS_NUMBER(args[0])) {
        nativeRaise("akar() hanya menerima angka");
        return NUMBER_VAL(0);
    }
    double num = AS_NUMBER(args[0]);
    if (num < 0) {
        nativeRaise("akar() tidak dapat menerima angka negatif");
        return NUMBER_VAL(0);
    }
    return NUMBER_VAL(sqrt(num));
}

// Trigonometri (Fase 6): sin cos tan asin acos atan atan2, radian, derajat.
// Satuan sudut radian, seperti modul math Python. Hasil selalu desimal.
typedef double (*FungsiSatu)(double);
typedef enum { DOMAIN_SEMUA, DOMAIN_HINGGA, DOMAIN_SATU } DomainTrig;

#define INDK_PI 3.14159265358979323846

static double keRadian(double x) { return x * (INDK_PI / 180.0); }
static double keDerajat(double x) { return x * (180.0 / INDK_PI); }

// DOMAIN_HINGGA: sin/cos/tan menolak tak hingga; DOMAIN_SATU: asin/acos
// hanya [-1, 1]. Python melempar ValueError untuk keduanya.
static Value trigSatu(const char* nama, FungsiSatu f, DomainTrig domain,
                      int argCount, Value* args) {
    if (argCount != 1 || !IS_NUMBER(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "%s() memerlukan 1 angka", nama);
        return KOSONG_VAL;
    }
    double x = AS_NUMBER(args[0]);
    if (domain == DOMAIN_SATU && (x < -1.0 || x > 1.0)) {
        nativeRaiseKelas(vm.galatNilai, "%s(): argumen di luar domain [-1, 1]", nama);
        return KOSONG_VAL;
    }
    if (domain == DOMAIN_HINGGA && isinf(x)) {
        nativeRaiseKelas(vm.galatNilai, "%s(): argumen tak hingga", nama);
        return KOSONG_VAL;
    }
    return NUMBER_VAL(f(x));
}

Value nativeFnSin(int argCount, Value* args) { return trigSatu("sin", sin, DOMAIN_HINGGA, argCount, args); }
Value nativeFnCos(int argCount, Value* args) { return trigSatu("cos", cos, DOMAIN_HINGGA, argCount, args); }
Value nativeFnTan(int argCount, Value* args) { return trigSatu("tan", tan, DOMAIN_HINGGA, argCount, args); }
Value nativeFnAsin(int argCount, Value* args) { return trigSatu("asin", asin, DOMAIN_SATU, argCount, args); }
Value nativeFnAcos(int argCount, Value* args) { return trigSatu("acos", acos, DOMAIN_SATU, argCount, args); }
Value nativeFnAtan(int argCount, Value* args) { return trigSatu("atan", atan, DOMAIN_SEMUA, argCount, args); }
Value nativeFnRadian(int argCount, Value* args) { return trigSatu("radian", keRadian, DOMAIN_SEMUA, argCount, args); }
Value nativeFnDerajat(int argCount, Value* args) { return trigSatu("derajat", keDerajat, DOMAIN_SEMUA, argCount, args); }

Value nativeFnAtan2(int argCount, Value* args) {
    if (argCount != 2 || !IS_NUMBER(args[0]) || !IS_NUMBER(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "atan2(y, x) memerlukan 2 angka");
        return KOSONG_VAL;
    }
    return NUMBER_VAL(atan2(AS_NUMBER(args[0]), AS_NUMBER(args[1])));
}

Value nativeFnPangkat(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "pangkat() memerlukan 2 argumen");
        return NUMBER_VAL(0);
    }
    if (!IS_NUMBER(args[0]) || !IS_NUMBER(args[1])) {
        nativeRaise("pangkat() hanya menerima angka");
        return NUMBER_VAL(0);
    }
    // pangkat() mirrors the '**' operator: bulat ** bulat >= 0 stays bulat.
    if (IS_INT(args[0]) && IS_INT(args[1]) && AS_INT(args[1]) >= 0) {
        bool overflow;
        int64_t hasil = intPow(AS_INT(args[0]), AS_INT(args[1]), &overflow);
        if (overflow) {
            nativeRaiseKelas(vm.galatLuapan, "pangkat() melebihi jangkauan bilangan bulat");
            return NUMBER_VAL(0);
        }
        return INT_VAL(hasil);
    }
    return NUMBER_VAL(pow(AS_NUMBER(args[0]), AS_NUMBER(args[1])));
}

// double -> bulat for bulat()/lantai()/atap()/bulatkan(). NaN must be checked
// explicitly: every range comparison with NaN is false, so it used to reach
// the (int64_t) cast, which is undefined and gave INT64_MIN (T-U12). Python
// raises ValueError for NaN and OverflowError for infinity.
static bool doubleToBulat(const char* fn, double hasil, Value* out) {
    if (isnan(hasil)) {
        nativeRaiseKelas(vm.galatNilai, "%s() tidak dapat mengubah nan menjadi bilangan bulat", fn);
        return false;
    }
    if (hasil >= 9223372036854775808.0 || hasil < -9223372036854775808.0) {
        nativeRaiseKelas(vm.galatLuapan, "%s() melebihi jangkauan bilangan bulat", fn);
        return false;
    }
    *out = INT_VAL((int64_t)hasil);
    return true;
}

Value nativeFnBulat(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "bulat() memerlukan 1 argumen");
        return NUMBER_VAL(0);
    }
    if (!IS_NUMBER(args[0])) {
        nativeRaise("bulat() hanya menerima angka");
        return NUMBER_VAL(0);
    }
    // Python's round() returns an int.
    // A bulat is already whole; widening it to double would round
    // values beyond 2^53.
    if (IS_INT(args[0])) return args[0];
    Value hasil;
    if (!doubleToBulat("bulat", round(AS_NUMBER(args[0])), &hasil)) return NUMBER_VAL(0);
    return hasil;
}

Value nativeFnLantai(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "lantai() memerlukan 1 argumen");
        return NUMBER_VAL(0);
    }
    if (!IS_NUMBER(args[0])) {
        nativeRaise("lantai() hanya menerima angka");
        return NUMBER_VAL(0);
    }
    // math.floor() returns an int in Python.
    // A bulat is already whole; widening it to double would round
    // values beyond 2^53.
    if (IS_INT(args[0])) return args[0];
    Value hasil;
    if (!doubleToBulat("lantai", floor(AS_NUMBER(args[0])), &hasil)) return NUMBER_VAL(0);
    return hasil;
}

Value nativeFnAtap(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "atap() memerlukan 1 argumen");
        return NUMBER_VAL(0);
    }
    if (!IS_NUMBER(args[0])) {
        nativeRaise("atap() hanya menerima angka");
        return NUMBER_VAL(0);
    }
    // math.ceil() returns an int in Python.
    // A bulat is already whole; widening it to double would round
    // values beyond 2^53.
    if (IS_INT(args[0])) return args[0];
    Value hasil;
    if (!doubleToBulat("atap", ceil(AS_NUMBER(args[0])), &hasil)) return NUMBER_VAL(0);
    return hasil;
}

Value nativeFnAcak(int argCount, Value* args) {
    if (argCount != 0) {
        nativeRaise("acak() tidak memerlukan argumen");
        return NUMBER_VAL(0);
    }
    // Return random number between 0 and 1
    //
    // CATATAN KEAMANAN: rand() TIDAK kriptografis dan di-seed srand(time(NULL)),
    // jadi seluruh barisannya bisa direproduksi oleh siapa pun yang menebak
    // detik start proses. Untuk token, ID sesi, garam sandi, atau apa pun yang
    // harus tak tertebak, pakai acak_bita(). Pemisahan ini disengaja, meniru
    // random vs secrets di Python: acak() tetap cepat dan bisa direproduksi
    // untuk simulasi.
    return NUMBER_VAL((double)rand() / RAND_MAX);
}

// acak_bita(n) -> daftar n bulat 0..255 dari sumber acak kriptografis OS.
//
// Memakai mbedTLS yang sudah di-vendor untuk TLS, bukan getrandom()/
// BCryptGenRandom tulisan tangan per OS: satu jalur kode untuk Linux, macOS,
// Windows dan musl, tanpa berkas .c baru (yang akan memaksa menyunting
// Makefile plus empat daftar sumber mentah di .github/workflows/test.yml).
//
// ponytail: DRBG statis dipakai ulang lintas panggilan karena seeding ulang
// mahal; aman selama VM satu utas. Begitu ada thread, konteks ini butuh kunci.
static mbedtls_ctr_drbg_context acakDrbg;
static mbedtls_entropy_context acakEntropy;
static bool acakSiap = false;

Value nativeFnAcakBita(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "acak_bita() memerlukan 1 argumen (jumlah bita)");
        return KOSONG_VAL;
    }
    if (!IS_NUMBER(args[0])) {
        nativeRaise("acak_bita() hanya menerima angka");
        return KOSONG_VAL;
    }
    double mentah = AS_NUMBER(args[0]);
    if (mentah != (double)(long long)mentah) {
        nativeRaise("acak_bita() memerlukan bilangan bulat");
        return KOSONG_VAL;
    }
    long long n = (long long)mentah;
    if (n < 1 || n > 1048576) {
        nativeRaise("acak_bita(): jumlah bita harus antara 1 dan 1048576");
        return KOSONG_VAL;
    }

    if (!acakSiap) {
        mbedtls_entropy_init(&acakEntropy);
        mbedtls_ctr_drbg_init(&acakDrbg);
        const char* benih = "indonesiaku-acak-bita";
        if (mbedtls_ctr_drbg_seed(&acakDrbg, mbedtls_entropy_func, &acakEntropy,
                                  (const unsigned char*)benih, strlen(benih)) != 0) {
            mbedtls_ctr_drbg_free(&acakDrbg);
            mbedtls_entropy_free(&acakEntropy);
            // Jangan pernah jatuh ke rand() di sini: fallback senyap persis
            // kelemahan yang builtin ini ada untuk menutupnya.
            nativeRaiseKelas(vm.galatOS, "acak_bita() gagal menyiapkan sumber acak sistem");
            return KOSONG_VAL;
        }
        acakSiap = true;
    }

    unsigned char* buf = ALLOCATE(unsigned char, (int)n);
    // mbedTLS membatasi satu permintaan; ambil bertahap untuk n besar.
    long long sisa = n;
    unsigned char* p = buf;
    while (sisa > 0) {
        size_t potong = (size_t)(sisa > MBEDTLS_CTR_DRBG_MAX_REQUEST
                                 ? MBEDTLS_CTR_DRBG_MAX_REQUEST : sisa);
        if (mbedtls_ctr_drbg_random(&acakDrbg, p, potong) != 0) {
            FREE_ARRAY(unsigned char, buf, (int)n);
            nativeRaiseKelas(vm.galatOS, "acak_bita() gagal membaca sumber acak sistem");
            return KOSONG_VAL;
        }
        p += potong;
        sisa -= (long long)potong;
    }

    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));  // lindungi dari GC selagi daftar diisi
    for (long long i = 0; i < n; i++) {
        writeValueArray(&hasil->items, INT_VAL(buf[i]));
    }
    pop();
    FREE_ARRAY(unsigned char, buf, (int)n);
    return OBJ_VAL(hasil);
}

// ============================================================================
// ANGKA & TIPE (padanan round/divmod/bin/oct/hex/int/bool/isinstance/...)
// ============================================================================

// Baca satu elemen dari urutan yang bisa diiterasi (daftar, rentang, teks).
// Mengembalikan false bila tipenya bukan urutan.
static bool seqLength(Value seq, int* length) {
    if (sequenceItems(seq) != NULL) *length = sequenceItems(seq)->count;
    else if (IS_SET(seq)) *length = AS_SET(seq)->keys.count;
    else if (IS_RANGE(seq)) *length = (int)rangeLength(AS_RANGE(seq));
    else if (IS_STRING(seq)) *length = AS_STRING(seq)->charCount;
    else return false;
    return true;
}

// Alokasi: untuk teks ini membuat ObjString baru, jadi pemanggil wajib
// menjaga nilai lain yang dipegangnya tetap tereferensi dari stack VM.
static Value seqGet(Value seq, int i) {
    if (sequenceItems(seq) != NULL) return sequenceItems(seq)->values[i];
    if (IS_SET(seq)) return AS_SET(seq)->keys.values[i];
    if (IS_RANGE(seq)) return rangeElement(AS_RANGE(seq), i);
    ObjString* teks = AS_STRING(seq);
    int offset = utf8ByteOffset(teks, i);
    return OBJ_VAL(copyString(teks->chars + offset, utf8CharBytes(teks, offset)));
}

// Perbandingan '<' seperti operator bahasa: angka dengan angka, teks dengan
// teks (strcmp). Campuran tipe adalah GalatTipe.
static bool valueLess(Value a, Value b, const char* nama, bool* less) {
    if (IS_NUMBER(a) && IS_NUMBER(b)) {
        *less = AS_NUMBER(a) < AS_NUMBER(b);
        return true;
    }
    if (IS_STRING(a) && IS_STRING(b)) {
        *less = strcmp(AS_CSTRING(a), AS_CSTRING(b)) < 0;
        return true;
    }
    if (IS_INSTANCE(a) || IS_INSTANCE(b)) {
        // K19: let the class order itself with _kurang_dari_ (or the mirror
        // _lebih_dari_). 0 means the method raised and already holds the error.
        int found = instanceLessFor(a, b, less);
        if (found == 1) return true;
        if (found == 0) return false;
        nativeRaiseKelas(vm.galatTipe,
                         "%s() tidak dapat membandingkan objek tanpa metode "
                         "_kurang_dari_", nama);
        return false;
    }
    nativeRaiseKelas(vm.galatTipe, "%s() tidak dapat membandingkan tipe yang berbeda", nama);
    return false;
}

// Inti max()/min(): bentuk varargs ATAU satu argumen urutan (daftar, rentang,
// teks), seperti Python.
static Value minMax(int argCount, Value* args, bool wantMax, const char* nama) {
    Value seq;
    int count;
    bool fromSeq;

    // Pesan "minimal 2 argumen" dipertahankan apa adanya: golden
    // kesalahan_native menegaskan teks ini untuk min(5).
    if (argCount == 0) {
        nativeRaiseKelas(vm.galatTipe, "%s() memerlukan minimal 2 argumen", nama);
        return NUMBER_VAL(0);
    }
    if (argCount == 1) {
        if (!seqLength(args[0], &count)) {
            nativeRaiseKelas(vm.galatTipe, "%s() memerlukan minimal 2 argumen", nama);
            return NUMBER_VAL(0);
        }
        if (count == 0) {
            nativeRaiseKelas(vm.galatNilai, "%s() dari urutan kosong", nama);
            return NUMBER_VAL(0);
        }
        seq = args[0];
        fromSeq = true;
    } else {
        count = argCount;
        seq = KOSONG_VAL;
        fromSeq = false;
    }

    // Kandidat terbaik disimpan di stack VM: seqGet() dapat mengalokasi
    // (teks) dan memicu GC saat kandidat sebelumnya belum tereferensi.
    push(fromSeq ? seqGet(seq, 0) : args[0]);
    for (int i = 1; i < count; i++) {
        Value item = fromSeq ? seqGet(seq, i) : args[i];
        push(item);
        bool less;
        if (!valueLess(vm.konteks.stackTop[-1], vm.konteks.stackTop[-2], nama, &less)) {
            vm.konteks.stackTop -= 2;
            return NUMBER_VAL(0);
        }
        if (less != wantMax) {       // item lebih baik dari kandidat
            Value better = pop();
            pop();
            push(better);
        } else {
            pop();
        }
    }
    return pop();
}

// bulatkan(x[, digit]) - round() Python: pembulatan setengah ke genap.
// Dikerjakan lewat printf("%.*f") karena glibc membulatkan dari nilai biner
// yang SEBENARNYA dengan ties-to-even — persis algoritma _Py_dg_dtoa CPython.
// Karena itu bulatkan(2.675, 2) == 2.67, sama seperti Python (2.675 sejatinya
// 2.67499...): ini bukan bug, jangan "diperbaiki".
Value nativeFnBulatkan(int argCount, Value* args) {
    if (argCount < 1 || argCount > 2) {
        nativeRaiseKelas(vm.galatTipe, "bulatkan() memerlukan 1 atau 2 argumen");
        return NUMBER_VAL(0);
    }
    if (!IS_NUMBER(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "bulatkan() hanya menerima angka");
        return NUMBER_VAL(0);
    }
    double x = AS_NUMBER(args[0]);
    int digit = 0;
    if (argCount == 2) {
        if (!IS_NUMBER(args[1]) || AS_NUMBER(args[1]) != floor(AS_NUMBER(args[1]))) {
            nativeRaiseKelas(vm.galatTipe, "bulatkan() digit harus bilangan bulat");
            return NUMBER_VAL(0);
        }
        double d = AS_NUMBER(args[1]);
        if (d > 320) return NUMBER_VAL(x);      // sudah lebih presisi dari double
        if (d < -320) return NUMBER_VAL(x < 0 ? -0.0 : 0.0);
        digit = (int)d;
    }
    // Python's round(x) with no digit returns an int (banker's rounding),
    // so nan/takhingga raise instead of coming back as desimal.
    if (argCount == 1) {
        if (IS_INT(args[0])) return args[0];
        Value hasil;
        if (!doubleToBulat("bulatkan", nearbyint(x), &hasil)) return NUMBER_VAL(0);
        return hasil;
    }
    if (!isfinite(x)) return NUMBER_VAL(x);
    if (digit == 0) {
        // bulatkan(x, 0) has always returned a bulat; kept as is here.
        Value hasil;
        if (!doubleToBulat("bulatkan", nearbyint(x), &hasil)) return NUMBER_VAL(0);
        return hasil;
    }

    if (digit < 0) {
        // printf tidak punya presisi negatif: skala, bulatkan setengah-ke-genap
        // (mode pembulatan default FPU), lalu kembalikan skalanya.
        double scale = pow(10.0, -digit);
        return NUMBER_VAL(nearbyint(x / scale) * scale);
    }
    if (fabs(x) >= 1e17) return NUMBER_VAL(x);  // sudah bulat pada presisi itu

    char buf[512];
    snprintf(buf, sizeof(buf), "%.*f", digit, x);
    return NUMBER_VAL(strtod(buf, NULL));
}

// bagi_sisa(a, b) - divmod(): [a // b, a % b], konsisten dengan
// OP_FLOOR_DIVIDE dan OP_MODULO di vm.c (lantai + sisa bertanda pembagi).
Value nativeFnBagiSisa(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "bagi_sisa() memerlukan 2 argumen");
        return KOSONG_VAL;
    }
    if (!IS_NUMBER(args[0]) || !IS_NUMBER(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "bagi_sisa() hanya menerima angka");
        return KOSONG_VAL;
    }
    if (IS_INT(args[0]) && IS_INT(args[1])) {
        int64_t a = AS_INT(args[0]);
        int64_t b = AS_INT(args[1]);
        if (b == 0) {
            nativeRaiseKelas(vm.galatBagiNol, "Pembagian dengan nol.");
            return KOSONG_VAL;
        }
        int64_t hasilBagi, hasilSisa;
        if (!intFloorDiv(a, b, &hasilBagi) || !intModulo(a, b, &hasilSisa)) {
            nativeRaiseKelas(vm.galatLuapan, "bagi_sisa() melebihi jangkauan bilangan bulat");
            return KOSONG_VAL;
        }
        ObjList* hasil = newList();
        push(OBJ_VAL(hasil));
        writeValueArray(&hasil->items, INT_VAL(hasilBagi));
        writeValueArray(&hasil->items, INT_VAL(hasilSisa));
        pop();
        return OBJ_VAL(hasil);
    }

    double a = AS_NUMBER(args[0]);
    double b = AS_NUMBER(args[1]);
    if (b == 0) {
        nativeRaiseKelas(vm.galatBagiNol, "Pembagian dengan nol.");
        return KOSONG_VAL;
    }
    double sisa = fmod(a, b);
    if (sisa == 0) {
        sisa = 0;                                // hindari "-0"
    } else if ((sisa < 0) != (b < 0)) {
        sisa += b;
    }

    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));                        // jaga dari GC saat tumbuh
    writeValueArray(&hasil->items, NUMBER_VAL(floor(a / b)));
    writeValueArray(&hasil->items, NUMBER_VAL(sisa));
    pop();
    return OBJ_VAL(hasil);
}

// Inti biner()/oktal()/heksa(): teks berawalan, tanda minus di depan awalan
// seperti Python ('-0b1010').
static Value toBase(int argCount, Value* args, int base, const char* prefix,
                    const char* nama) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "%s() memerlukan 1 argumen", nama);
        return KOSONG_VAL;
    }
    if (!IS_NUMBER(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "%s() hanya menerima angka", nama);
        return KOSONG_VAL;
    }
    int64_t bulat;
    if (IS_INT(args[0])) {
        bulat = AS_INT(args[0]);
    } else {
        double x = AS_NUMBER(args[0]);
        if (!isfinite(x) || x != floor(x)) {
            nativeRaiseKelas(vm.galatTipe, "%s() memerlukan bilangan bulat", nama);
            return KOSONG_VAL;
        }
        if (x >= 9223372036854775808.0 || x < -9223372036854775808.0) {
            nativeRaiseKelas(vm.galatNilai, "%s() angka terlalu besar", nama);
            return KOSONG_VAL;
        }
        bulat = (int64_t)x;
    }

    bool negatif = bulat < 0;
    // Two's-complement magnitude, so INT64_MIN converts without UB.
    unsigned long long n = negatif ? (unsigned long long)(-(bulat + 1)) + 1
                                   : (unsigned long long)bulat;
    char digits[72];
    int len = 0;
    do {
        digits[len++] = "0123456789abcdef"[n % (unsigned)base];
        n /= (unsigned)base;
    } while (n > 0);

    char buf[80];
    int pos = 0;
    if (negatif) buf[pos++] = '-';
    buf[pos++] = prefix[0];
    buf[pos++] = prefix[1];
    while (len > 0) buf[pos++] = digits[--len];
    return OBJ_VAL(copyString(buf, pos));
}

Value nativeFnBiner(int argCount, Value* args)  { return toBase(argCount, args, 2,  "0b", "biner"); }
Value nativeFnOktal(int argCount, Value* args)  { return toBase(argCount, args, 8,  "0o", "oktal"); }
Value nativeFnHeksa(int argCount, Value* args)  { return toBase(argCount, args, 16, "0x", "heksa"); }

// ke_bulat(x) - int(): memotong KE ARAH NOL (bukan lantai), dan menerima teks.
Value nativeFnKeBulat(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "ke_bulat() memerlukan 1 argumen");
        return NUMBER_VAL(0);
    }
    if (IS_BOOL(args[0])) return INT_VAL(AS_BOOL(args[0]) ? 1 : 0);
    if (IS_INT(args[0])) return args[0];
    if (IS_NUMBER(args[0])) {
        double x = AS_NUMBER(args[0]);
        if (!isfinite(x)) {
            nativeRaiseKelas(vm.galatNilai, "ke_bulat() tidak dapat mengubah %s",
                             isnan(x) ? "nan" : "takhingga");
            return NUMBER_VAL(0);
        }
        // Truncates toward zero, like Python's int().
        if (trunc(x) > 9223372036854775807.0 || trunc(x) < -9223372036854775808.0) {
            nativeRaiseKelas(vm.galatLuapan, "ke_bulat() melebihi jangkauan bilangan bulat");
            return NUMBER_VAL(0);
        }
        return INT_VAL((int64_t)trunc(x));
    }
    if (!IS_STRING(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "ke_bulat() hanya menerima angka, teks, atau logika");
        return NUMBER_VAL(0);
    }

    // Seperti int("..."): spasi di tepi boleh, pecahan tidak.
    const char* s = AS_CSTRING(args[0]);
    const char* p = s;
    while (isspace((unsigned char)*p)) p++;
    const char* mulai = p;
    if (*p == '+' || *p == '-') p++;
    if (!isdigit((unsigned char)*p)) {
        nativeRaiseKelas(vm.galatNilai, "ke_bulat() gagal: '%s' bukan bilangan bulat", s);
        return NUMBER_VAL(0);
    }
    while (isdigit((unsigned char)*p)) p++;
    const char* selesai = p;
    while (isspace((unsigned char)*p)) p++;
    if (*p != '\0') {
        nativeRaiseKelas(vm.galatNilai, "ke_bulat() gagal: '%s' bukan bilangan bulat", s);
        return NUMBER_VAL(0);
    }
    (void)selesai;
    errno = 0;
    long long nilai = strtoll(mulai, NULL, 10);
    if (errno == ERANGE) {
        nativeRaiseKelas(vm.galatLuapan, "ke_bulat() melebihi jangkauan bilangan bulat");
        return NUMBER_VAL(0);
    }
    return INT_VAL(nilai);
}

// ke_logika(x) - bool(): memakai truthiness K1 yang sama dengan jika/tidak.
Value nativeFnKeLogika(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "ke_logika() memerlukan 1 argumen");
        return BOOL_VAL(false);
    }
    return BOOL_VAL(!isFalsey(args[0]));
}

// adalah_instansi(objek, kelas) - isinstance(). Memakai valueIsInstanceOf()
// di vm.c, helper yang sama yang dipakai OP_IS_INSTANCE untuk `kecuali`.
Value nativeFnAdalahInstansi(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "adalah_instansi() memerlukan 2 argumen");
        return BOOL_VAL(false);
    }
    if (!IS_CLASS(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "adalah_instansi() argumen kedua harus kelas");
        return BOOL_VAL(false);
    }
    return BOOL_VAL(valueIsInstanceOf(args[0], args[1]));
}

// bisa_dipanggil(x) - callable().
Value nativeFnBisaDipanggil(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "bisa_dipanggil() memerlukan 1 argumen");
        return BOOL_VAL(false);
    }
    Value v = args[0];
    return BOOL_VAL(IS_FUNCTION(v) || IS_CLOSURE(v) || IS_NATIVE(v) ||
                    IS_CLASS(v) || IS_BOUND_METHOD(v));
}

// repr(x) - repr(): teks dikutip, instansi memakai _repr_ (K19).
static bool valueText(Value v, bool repr, Value* out);

Value nativeFnRepr(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "repr() memerlukan 1 argumen");
        return KOSONG_VAL;
    }
    Value text;
    if (!valueText(args[0], true, &text)) return KOSONG_VAL;
    return text;
}

// id(x) - identitas objek, konsisten dengan operator `adalah`
// (valuesIdentical): objek memakai alamat heap-nya, primitif memakai hash
// 53-bit dari nilainya sehingga dua primitif yang identik selalu seid.
// ponytail: hash primitif bisa (sangat kecil kemungkinannya) bertabrakan
// dengan sebuah alamat; cukup sampai ada tipe id yang bukan double.
Value nativeFnId(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "id() memerlukan 1 argumen");
        return NUMBER_VAL(0);
    }
    Value v = args[0];
    if (IS_OBJ(v)) return INT_VAL((int64_t)(uintptr_t)AS_OBJ(v));

    uint64_t hash = 1469598103934665603ULL;      // FNV-1a
    unsigned char bytes[9];
    bytes[0] = (unsigned char)v.type;
    double d = 0;
    if (IS_BOOL(v)) d = AS_BOOL(v) ? 1 : 0;
    else if (IS_NUMBER(v)) d = AS_NUMBER(v) + 0.0;   // -0.0 dan 0.0 identik
    memcpy(bytes + 1, &d, sizeof(double));
    for (size_t i = 0; i < sizeof(bytes); i++) {
        hash ^= bytes[i];
        hash *= 1099511628211ULL;
    }
    return INT_VAL((int64_t)(hash & 0x1FFFFFFFFFFFFFULL));   // 53 bit: eksak di double
}

// ============================================================================
// FUNGSI STRING - IMPLEMENTASI
// ============================================================================

// panjang_byte(teks) -> jumlah BYTE, bukan karakter.
// panjang() mengembalikan charCount (jumlah titik kode). Content-Length HTTP
// dan soket_tulis() bekerja dalam byte, dan untuk badan biner keduanya tidak
// sama: menghitung ulang lebar UTF-8 per karakter di level .idk salah dua kali
// (byte non-UTF-8 hilang dari iterasi, byte >= 0x80 dihitung dua kali).
Value nativeFnPanjangByte(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "panjang_byte() memerlukan 1 argumen (teks)");
        return NUMBER_VAL(0);
    }
    if (!IS_STRING(args[0])) {
        nativeRaise("panjang_byte() hanya menerima teks");
        return NUMBER_VAL(0);
    }
    return INT_VAL(AS_STRING(args[0])->length);
}

Value nativeFnPanjang(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "panjang() memerlukan 1 argumen");
        return NUMBER_VAL(0);
    }
    if (IS_STRING(args[0])) {
        return INT_VAL(AS_STRING(args[0])->charCount);
    }
    if (IS_SET(args[0])) {
        return INT_VAL(AS_SET(args[0])->keys.count);
    }
    if (sequenceItems(args[0]) != NULL) {          // daftar or tupel
        return INT_VAL(sequenceItems(args[0])->count);
    }
    if (IS_DICT(args[0])) {
        return INT_VAL(dictLength(AS_DICT(args[0])));
    }
    if (IS_RANGE(args[0])) {
        return INT_VAL((int64_t)rangeLength(AS_RANGE(args[0])));
    }
    {
        // K19 tahap 2: a class with _panjang_ reports its own length.
        int64_t length;
        int found = instanceLengthFor(args[0], &length);
        if (found == 1) return INT_VAL(length);
        if (found == 0) return NUMBER_VAL(0);   // raised; error already pending
    }
    nativeRaiseKelas(vm.galatTipe,
                "panjang() hanya menerima string, list, kamus, rentang, "
                "atau objek dengan _panjang_()");
    return NUMBER_VAL(0);
}

// tupel is immutable: the daftar-mutating builtins refuse it with the same
// message as t[i] = x in the VM, instead of a confusing "harus list".
static bool rejectTuple(Value value) {
    if (!IS_TUPLE(value)) return false;
    nativeRaiseKelas(vm.galatTipe, "Tupel tidak dapat diubah.");
    return true;
}

// Every himpunan write path routes through here: tambah() and hapus() are the
// only two, so one guard covers them both.
static bool rejectFrozenSet(Value value) {
    if (!IS_SET(value) || !AS_SET(value)->frozen) return false;
    nativeRaiseKelas(vm.galatTipe, "Himpunan beku tidak dapat diubah.");
    return true;
}

Value nativeFnTambah(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "tambah() memerlukan 2 argumen (list, nilai)");
        return KOSONG_VAL;
    }
    if (rejectTuple(args[0])) return KOSONG_VAL;
    if (rejectFrozenSet(args[0])) return KOSONG_VAL;
    if (IS_SET(args[0])) {   // tambah(himpunan, x): already a member is fine
        if (!setAdd(AS_SET(args[0]), args[1])) {
            nativeRaiseKelas(vm.galatTipe, "Anggota himpunan harus nilai yang dapat di-hash.");
        }
        return args[0];
    }
    if (!IS_LIST(args[0])) {
        nativeRaise("tambah() argumen pertama harus list");
        return KOSONG_VAL;
    }
    ObjList* list = AS_LIST(args[0]);
    writeValueArray(&list->items, args[1]);
    return args[0];
}

Value nativeFnHapus(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "hapus() memerlukan 1 argumen (list)");
        return KOSONG_VAL;
    }
    if (rejectTuple(args[0])) return KOSONG_VAL;
    if (!IS_LIST(args[0])) {
        nativeRaise("hapus() hanya menerima list");
        return KOSONG_VAL;
    }
    ObjList* list = AS_LIST(args[0]);
    if (list->items.count == 0) {
        nativeRaise("hapus() pada list kosong");
        return KOSONG_VAL;
    }
    Value last = list->items.values[list->items.count - 1];
    list->items.count--;
    return last;
}

// ============================================================================
// FUNGSI KAMUS (DICTIONARY) - IMPLEMENTASI
// ============================================================================

Value nativeFnKamus(int argCount, Value* args) {
    (void)args;
    if (argCount != 0) {
        nativeRaise("kamus() tidak menerima argumen");
        return KOSONG_VAL;
    }
    return OBJ_VAL(newDict());
}

Value nativeFnPunya(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "punya() memerlukan 2 argumen (kamus, kunci)");
        return BOOL_VAL(false);
    }
    if (!IS_DICT(args[0])) {
        nativeRaise("punya() memerlukan (kamus, kunci)");
        return BOOL_VAL(false);
    }
    Value tmp;
    return BOOL_VAL(valueTableGet(&AS_DICT(args[0])->table, args[1], &tmp));
}

// ambil(kamus, kunci[, bawaan]) - nilai kunci, atau `bawaan` bila tidak ada.
// Tanpa `bawaan`, kunci yang tidak ada menghasilkan kosong -- sama seperti
// kamus[kunci], sehingga ambil() tidak mengubah perilaku yang sudah ada,
// hanya memberi cara menyatakan nilai bawaan secara eksplisit.
Value nativeFnAmbil(int argCount, Value* args) {
    if (argCount != 2 && argCount != 3) {
        nativeRaiseKelas(vm.galatTipe,
                         "ambil() memerlukan 2 atau 3 argumen (kamus, kunci[, bawaan])");
        return KOSONG_VAL;
    }
    if (!IS_DICT(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "ambil() memerlukan (kamus, kunci[, bawaan])");
        return KOSONG_VAL;
    }
    Value found;
    if (valueTableGet(&AS_DICT(args[0])->table, args[1], &found)) return found;
    return argCount == 3 ? args[2] : KOSONG_VAL;
}

Value nativeFnHapusKunci(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "hapus_kunci() memerlukan 2 argumen (kamus, kunci)");
        return BOOL_VAL(false);
    }
    if (!IS_DICT(args[0])) {
        nativeRaise("hapus_kunci() memerlukan (kamus, kunci)");
        return BOOL_VAL(false);
    }
    return BOOL_VAL(dictDelete(AS_DICT(args[0]), args[1]));
}

// enumerasi(urutan[, awal]) - pasangan [indeks, nilai] untuk iterable dasar
Value nativeFnEnumerasi(int argCount, Value* args) {
    if (argCount < 1 || argCount > 2) {
        nativeRaiseKelas(vm.galatTipe, "enumerasi() memerlukan 1 atau 2 argumen");
        return KOSONG_VAL;
    }
    if (argCount == 2 && !IS_NUMBER(args[1])) {
        nativeRaise("enumerasi() argumen awal harus angka");
        return KOSONG_VAL;
    }

    Value urutan = args[0];
    int count;
    if (sequenceItems(urutan) != NULL) count = sequenceItems(urutan)->count;
    else if (IS_SET(urutan)) count = AS_SET(urutan)->keys.count;
    else if (IS_STRING(urutan)) count = AS_STRING(urutan)->charCount;
    else if (IS_RANGE(urutan)) count = (int)rangeLength(AS_RANGE(urutan));
    else if (IS_DICT(urutan)) count = dictLength(AS_DICT(urutan));
    else {
        nativeRaise("enumerasi() hanya menerima daftar, tupel, himpunan, teks, rentang, atau kamus");
        return KOSONG_VAL;
    }

    if (argCount == 2 && AS_NUMBER(args[1]) != floor(AS_NUMBER(args[1]))) {
        nativeRaise("enumerasi() argumen awal harus bilangan bulat");
        return KOSONG_VAL;
    }
    int64_t awal = argCount == 2 ? (int64_t)AS_NUMBER(args[1]) : 0;
    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));
    for (int i = 0; i < count; i++) {
        ObjList* pasangan = newList();
        push(OBJ_VAL(pasangan));
        Value nilai;
        if (sequenceItems(urutan) != NULL) nilai = sequenceItems(urutan)->values[i];
        else if (IS_SET(urutan)) nilai = AS_SET(urutan)->keys.values[i];
        else if (IS_STRING(urutan)) {
            ObjString* teks = AS_STRING(urutan);
            int offset = utf8ByteOffset(teks, i);
            nilai = OBJ_VAL(copyString(teks->chars + offset, utf8CharBytes(teks, offset)));
        } else if (IS_RANGE(urutan)) {
            nilai = rangeElement(AS_RANGE(urutan), i);
        } else nilai = dictKeyAt(AS_DICT(urutan), i);

        push(nilai);
        writeValueArray(&pasangan->items, INT_VAL(awal + i));
        writeValueArray(&pasangan->items, nilai);
        pop();
        writeValueArray(&hasil->items, OBJ_VAL(pasangan));
        pop();
    }
    pop();
    return OBJ_VAL(hasil);
}

Value nativeFnKunci(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "kunci() memerlukan 1 argumen (kamus)");
        return KOSONG_VAL;
    }
    if (!IS_DICT(args[0])) {
        nativeRaise("kunci() hanya menerima kamus");
        return KOSONG_VAL;
    }
    ObjDict* dict = AS_DICT(args[0]);
    ObjList* keys = newList();
    // Protect the new list from GC while we populate it.
    push(OBJ_VAL(keys));
    for (int i = 0; i < dictLength(dict); i++) {
        writeValueArray(&keys->items, dictKeyAt(dict, i));
    }
    pop();
    return OBJ_VAL(keys);
}

Value nativeFnHurofBesar(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "huruf_besar() memerlukan 1 argumen");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[0])) {
        nativeRaise("huruf_besar() hanya menerima string");
        return KOSONG_VAL;
    }

    ObjString* original = AS_STRING(args[0]);
    char* result = ALLOCATE(char, original->length + 1);
    
    for (int i = 0; i < original->length; i++) {
        result[i] = toupper(original->chars[i]);
    }
    result[original->length] = '\0';

    ObjString* str = takeString(result, original->length);
    return OBJ_VAL(str);
}

Value nativeFnHurofKecil(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "huruf_kecil() memerlukan 1 argumen");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[0])) {
        nativeRaise("huruf_kecil() hanya menerima string");
        return KOSONG_VAL;
    }

    ObjString* original = AS_STRING(args[0]);
    char* result = ALLOCATE(char, original->length + 1);
    
    for (int i = 0; i < original->length; i++) {
        result[i] = tolower(original->chars[i]);
    }
    result[original->length] = '\0';

    ObjString* str = takeString(result, original->length);
    return OBJ_VAL(str);
}

Value nativeFnGanti(int argCount, Value* args) {
    if (argCount != 3) {
        nativeRaiseKelas(vm.galatTipe, "ganti() memerlukan 3 argumen");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[0]) || !IS_STRING(args[1]) || !IS_STRING(args[2])) {
        nativeRaise("ganti() hanya menerima string");
        return KOSONG_VAL;
    }

    ObjString* text = AS_STRING(args[0]);
    ObjString* cari = AS_STRING(args[1]);
    ObjString* ganti = AS_STRING(args[2]);

    if (cari->length == 0) {
        return OBJ_VAL(text);
    }

    // Hitung jumlah occurrence
    int count = 0;
    const char* p = text->chars;
    while ((p = strstr(p, cari->chars)) != NULL) {
        count++;
        p += cari->length;
    }

    if (count == 0) {
        return OBJ_VAL(text);
    }

    // Alokasi memory untuk hasil
    int newLength = text->length + count * (ganti->length - cari->length);
    char* result = ALLOCATE(char, newLength + 1);
    
    // Replace
    const char* src = text->chars;
    char* dst = result;
    while (*src) {
        if (strncmp(src, cari->chars, cari->length) == 0) {
            memcpy(dst, ganti->chars, ganti->length);
            dst += ganti->length;
            src += cari->length;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';

    ObjString* str = takeString(result, newLength);
    return OBJ_VAL(str);
}

// ============================================================================
// FUNGSI UTILITAS - IMPLEMENTASI
// ============================================================================

Value nativeFnJenis(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "jenis() memerlukan 1 argumen");
        return OBJ_VAL(copyString("kosong", 6));
    }

    if (IS_KOSONG(args[0])) {
        return OBJ_VAL(copyString("kosong", 6));
    } else if (IS_BOOL(args[0])) {
        return OBJ_VAL(copyString("logika", 6));
    } else if (IS_NUMBER(args[0])) {
        return OBJ_VAL(copyString("angka", 5));
    } else if (IS_STRING(args[0])) {
        return OBJ_VAL(copyString("teks", 4));
    } else if (IS_LIST(args[0])) {
        return OBJ_VAL(copyString("daftar", 6));
    } else if (IS_TUPLE(args[0])) {
        return OBJ_VAL(copyString("tupel", 5));
    } else if (IS_SET(args[0])) {
        return AS_SET(args[0])->frozen ? OBJ_VAL(copyString("himpunan_beku", 13))
                                       : OBJ_VAL(copyString("himpunan", 8));
    } else if (IS_DICT(args[0])) {
        return OBJ_VAL(copyString("kamus", 5));
    } else if (IS_INSTANCE(args[0])) {
        return OBJ_VAL(copyString("objek", 5));
    } else if (IS_CLASS(args[0])) {
        return OBJ_VAL(copyString("kelas", 5));
    } else if (IS_FILE(args[0])) {
        return OBJ_VAL(copyString("berkas", 6));
    } else if (IS_DB(args[0])) {
        return OBJ_VAL(copyString("db", 2));
    } else if (IS_SOCKET(args[0])) {
        return OBJ_VAL(copyString("soket", 5));
    } else if (IS_RANGE(args[0])) {
        return OBJ_VAL(copyString("rentang", 7));
    } else if (IS_ITERATOR(args[0])) {
        return OBJ_VAL(copyString("iterator", 8));
    } else if (IS_GENERATOR(args[0])) {
        return OBJ_VAL(copyString("generator", 9));
    } else if (IS_MODULE(args[0])) {
        return OBJ_VAL(copyString("modul", 5));
    } else if (IS_FUNCTION(args[0]) || IS_CLOSURE(args[0]) ||
               IS_NATIVE(args[0]) || IS_BOUND_METHOD(args[0])) {
        return OBJ_VAL(copyString("fungsi", 6));
    } else if (IS_OBJ(args[0])) {
        return OBJ_VAL(copyString("objek", 5));
    }
    return OBJ_VAL(copyString("tidak diketahui", 15));
}

char* readLineAlloc(FILE* in, size_t* length) {
    size_t capacity = 256;
    size_t count = 0;
    char* line = (char*)malloc(capacity);
    if (line == NULL) return NULL;
    int c;
    while ((c = fgetc(in)) != EOF) {
        if (count + 1 == capacity) {
            char* grown = (char*)realloc(line, capacity * 2);
            if (grown == NULL) {
                free(line);
                return NULL;
            }
            line = grown;
            capacity *= 2;
        }
        line[count++] = (char)c;
        if (c == '\n') break;
    }
    if (count == 0) {
        free(line);
        return NULL;
    }
    line[count] = '\0';
    *length = count;
    return line;
}

Value nativeFnInput(int argCount, Value* args) {
    if (argCount > 1) {
        nativeRaise("input() menerima maksimal 1 argumen");
        return KOSONG_VAL;
    }

    // Print prompt jika ada
    if (argCount == 1) {
        if (!IS_STRING(args[0])) {
            nativeRaise("prompt harus berupa string");
            return KOSONG_VAL;
        }
        ObjString* prompt = AS_STRING(args[0]);
        printf("%s", prompt->chars);
        fflush(stdout);
    }

    size_t len;
    char* buffer = readLineAlloc(stdin, &len);
    if (buffer == NULL) return KOSONG_VAL;

    // Remove newline
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
        len--;
    }

    Value result = OBJ_VAL(copyString(buffer, (int)len));
    free(buffer);
    return result;
}

Value nativeFnHenti(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "henti() memerlukan 1 argumen");
        return KOSONG_VAL;
    }
    if (!IS_NUMBER(args[0])) {
        nativeRaise("henti() hanya menerima angka (detik)");
        return KOSONG_VAL;
    }

    double seconds = AS_NUMBER(args[0]);
    if (seconds < 0) {
        nativeRaise("henti() tidak boleh negatif");
        return KOSONG_VAL;
    }
    if (tugasTitikTunda() == TITIK_BERHENTI) return KOSONG_VAL;
    if (tugasBisaTunda()) {
        tugasTidur(seconds);
        return KOSONG_VAL;
    }

#ifdef _WIN32
    Sleep((DWORD)(seconds * 1000));
#else
    usleep((unsigned int)(seconds * 1000000));
#endif

    return KOSONG_VAL;
}

// ============================================================================
// FUNGSI KONVERSI & FORMAT - IMPLEMENTASI
// ============================================================================

// Teks sebuah nilai lewat formatter tunggal (object.c), jadi cetak, ke_teks,
// repr, format, dan f-string selalu sepakat dan tidak pernah terpotong.
// Instansi memakai _teks_/_repr_ (K19). false: metode ajaib bergalat dan
// galatnya sudah tertunda.
static bool valueText(Value v, bool repr, Value* out) {
    TextBuf buf;
    initTextBuf(&buf);
    if (!formatValue(&buf, v, repr, true)) {
        freeTextBuf(&buf);
        return false;
    }
    *out = OBJ_VAL(copyString(buf.length > 0 ? buf.chars : "", buf.length));
    freeTextBuf(&buf);
    return true;
}

Value nativeFnKeAngka(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "ke_angka() memerlukan 1 argumen");
        return NUMBER_VAL(0);
    }
    if (IS_NUMBER(args[0])) return args[0];
    if (!IS_STRING(args[0])) {
        nativeRaise("ke_angka() hanya menerima string atau angka");
        return NUMBER_VAL(0);
    }
    ObjString* str = AS_STRING(args[0]);
    // A string of digits is a bulat, like Python's int(); anything else goes
    // through strtod and becomes a desimal.
    bool hanyaBulat = true;
    for (int i = 0; i < str->length; i++) {
        char c = str->chars[i];
        if (i == 0 && (c == '+' || c == '-')) continue;
        if (c < '0' || c > '9') { hanyaBulat = false; break; }
    }
    if (hanyaBulat && str->length > 0) {
        errno = 0;
        long long bulat = strtoll(str->chars, NULL, 10);
        if (errno == ERANGE) {
            nativeRaiseKelas(vm.galatLuapan, "ke_angka() melebihi jangkauan bilangan bulat");
            return NUMBER_VAL(0);
        }
        return INT_VAL(bulat);
    }

    char* end = NULL;
    double v = strtod(str->chars, &end);
    // Reject empty input or trailing non-numeric garbage.
    if (end == str->chars || *end != '\0') {
        nativeRaise("ke_angka() gagal: '%s' bukan angka valid", str->chars);
        return NUMBER_VAL(0);
    }
    return NUMBER_VAL(v);
}

// teks_gabung(daftar, perekat) - satukan elemen jadi satu string.
//
// Dulu ini fungsi Indonesiaku di pustaka/teks.idk yang merakit hasil dengan
// `hasil = hasil + bagian` di dalam gelung. Teks immutable, jadi setiap
// gabung menyalin seluruh string yang sudah terkumpul: O(n^2). Akibatnya
// nyata dan bukan teoretis -- parsing badan urlencoded 100 KB butuh 10,7
// detik, dan karena gelung server melayani satu permintaan pada satu waktu,
// satu POST 1 MB membekukan server. Dipindahkan ke C memakai TextBuf yang
// tumbuh amortized, sehingga semua pemakai teks_gabung ikut linear sekaligus.
Value nativeFnTeksGabung(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "teks_gabung() memerlukan 2 argumen (daftar, perekat)");
        return KOSONG_VAL;
    }
    if (!IS_LIST(args[0])) {
        nativeRaise("teks_gabung() argumen pertama harus list");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[1])) {
        nativeRaise("teks_gabung() perekat harus string");
        return KOSONG_VAL;
    }

    ObjList* list = AS_LIST(args[0]);
    ObjString* perekat = AS_STRING(args[1]);

    TextBuf buf;
    initTextBuf(&buf);
    for (int i = 0; i < list->items.count; i++) {
        if (i > 0 && perekat->length > 0) {
            textAppend(&buf, perekat->chars, perekat->length);
        }
        // Elemen non-string ikut lewat formatter yang sama dengan ke_teks(),
        // supaya teks_gabung([1, 2], "-") tetap "1-2" seperti versi .idk.
        if (!formatValue(&buf, list->items.values[i], false, true)) {
            freeTextBuf(&buf);
            return KOSONG_VAL;   // galat metode ajaib sudah tertunda
        }
    }
    Value hasil = OBJ_VAL(copyString(buf.length > 0 ? buf.chars : "", buf.length));
    freeTextBuf(&buf);
    return hasil;
}

// Posisi byte pertama `cari` di s[dari..], atau -1. Pencocokan per BYTE aman
// untuk UTF-8: pola yang diawali byte pemimpin tidak pernah cocok di tengah
// karakter lain.
static int cariByte(const ObjString* s, int dari, const ObjString* cari) {
    if (cari->length > s->length - dari) return -1;
    const char* p = s->chars + dari;
    const char* akhir = s->chars + s->length - cari->length;
    while (p <= akhir) {
        p = memchr(p, cari->chars[0], (size_t)(akhir - p) + 1);
        if (p == NULL) return -1;
        if (memcmp(p, cari->chars, (size_t)cari->length) == 0) return (int)(p - s->chars);
        p++;
    }
    return -1;
}

// _teks_cari(teks, cari) -> indeks KARAKTER kemunculan pertama, atau -1.
//
// Isi teks_cari() di pustaka/teks.idk. Versi .idk memanggil potong() per
// posisi, dan potong() O(n) pada teks non-ASCII, jadi pencariannya O(n^2):
// satu unggahan gambar 50 KB menahan server belasan detik.
Value nativeFnTeksCari(int argCount, Value* args) {
    if (argCount != 2 || !IS_STRING(args[0]) || !IS_STRING(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "teks_cari() memerlukan (teks, teks)");
        return KOSONG_VAL;
    }
    ObjString* s = AS_STRING(args[0]);
    ObjString* cari = AS_STRING(args[1]);
    if (cari->length == 0) return INT_VAL(0);
    int posisi = cariByte(s, 0, cari);
    if (posisi < 0 || s->charCount == s->length) return INT_VAL(posisi);
    int indeks = 0;
    for (int i = 0; i < posisi; i++) {
        if (((unsigned char)s->chars[i] & 0xC0) != 0x80) indeks++;
    }
    return INT_VAL(indeks);
}

// _teks_pisah(teks, pemisah, maks) -> daftar bagian; maks < 0 = tanpa batas,
// selain itu paling banyak `maks` pemisahan (seperti str.split di Python).
//
// Memotong per BYTE, linear. Itu juga syarat kebenaran untuk badan biner:
// potong() menghitung karakter, sehingga berkas yang diawali byte 0x80..0xBF
// (semua PNG: 0x89) kehilangan byte itu di batas pemotongan.
Value nativeFnTeksPisah(int argCount, Value* args) {
    if (argCount != 3 || !IS_STRING(args[0]) || !IS_STRING(args[1]) || !IS_INT(args[2])) {
        nativeRaiseKelas(vm.galatTipe, "teks_pisah() memerlukan (teks, teks, bulat)");
        return KOSONG_VAL;
    }
    ObjString* s = AS_STRING(args[0]);
    ObjString* pemisah = AS_STRING(args[1]);
    int64_t sisa = AS_INT(args[2]);
    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));
    int mulai = 0;
    while (pemisah->length > 0 && sisa != 0) {
        int posisi = cariByte(s, mulai, pemisah);
        if (posisi < 0) break;
        Value bagian = OBJ_VAL(copyString(s->chars + mulai, posisi - mulai));
        push(bagian);
        writeValueArray(&hasil->items, bagian);
        pop();
        mulai = posisi + pemisah->length;
        if (sisa > 0) sisa--;
    }
    Value ekor = OBJ_VAL(copyString(s->chars + mulai, s->length - mulai));
    push(ekor);
    writeValueArray(&hasil->items, ekor);
    pop();
    pop();
    return OBJ_VAL(hasil);
}

// _teks_pangkas(teks) -> tanpa spasi, tab, dan baris baru di kedua ujung.
// Per byte: teks[i] O(n) pada teks non-ASCII, sehingga satu header berisi
// 60 KB spasi dan satu huruf non-ASCII pernah menahan server 2 detik.
Value nativeFnTeksPangkas(int argCount, Value* args) {
    if (argCount != 1 || !IS_STRING(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "teks_pangkas() memerlukan (teks)");
        return KOSONG_VAL;
    }
    ObjString* s = AS_STRING(args[0]);
    int awal = 0;
    int akhir = s->length;
    while (awal < akhir && strchr(" \t\r\n", s->chars[awal]) != NULL && s->chars[awal] != '\0') awal++;
    while (akhir > awal && strchr(" \t\r\n", s->chars[akhir - 1]) != NULL && s->chars[akhir - 1] != '\0') akhir--;
    return OBJ_VAL(copyString(s->chars + awal, akhir - awal));
}

// _teks_bita(teks) -> daftar byte mentah teks. Isi bita.ke_bita(): ord() per
// karakter membaca byte non-UTF-8 (gambar unggahan) sebagai titik kode lain.
Value nativeFnTeksBita(int argCount, Value* args) {
    if (argCount != 1 || !IS_STRING(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "ke_bita() memerlukan (teks)");
        return KOSONG_VAL;
    }
    ObjString* s = AS_STRING(args[0]);
    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));
    for (int i = 0; i < s->length; i++) {
        writeValueArray(&hasil->items, INT_VAL((unsigned char)s->chars[i]));
    }
    pop();
    return OBJ_VAL(hasil);
}

static int nilaiHeksa(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Panjang urutan UTF-8 sah (RFC 3629) di awal s, atau 0. Bentuk overlong,
// surrogate, dan kode di atas U+10FFFF tidak sah.
static int urutanUtf8Sah(const unsigned char* s, int n) {
    if (s[0] < 0x80) return 1;
    int lebar = s[0] >= 0xC2 && s[0] < 0xE0 ? 2
              : s[0] >= 0xE0 && s[0] < 0xF0 ? 3
              : s[0] >= 0xF0 && s[0] < 0xF5 ? 4 : 0;
    if (lebar == 0 || lebar > n) return 0;
    for (int i = 1; i < lebar; i++) {
        if ((s[i] & 0xC0) != 0x80) return 0;
    }
    if (s[0] == 0xE0 && s[1] < 0xA0) return 0;
    if (s[0] == 0xED && s[1] >= 0xA0) return 0;
    if (s[0] == 0xF0 && s[1] < 0x90) return 0;
    if (s[0] == 0xF4 && s[1] >= 0x90) return 0;
    return lebar;
}

// _dekode_persen(teks) -> teks dengan '+' menjadi spasi dan %XX didekode
// sebagai BYTE lalu dibaca sebagai UTF-8, seperti urllib.parse.unquote_plus.
// %XX yang bukan heksa dibiarkan; byte yang bukan UTF-8 sah menjadi U+FFFD,
// jadi hasilnya selalu teks sah untuk templat maupun basis data.
Value nativeFnDekodePersen(int argCount, Value* args) {
    if (argCount != 1 || !IS_STRING(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "_dekode_persen() memerlukan (teks)");
        return KOSONG_VAL;
    }
    ObjString* s = AS_STRING(args[0]);
    unsigned char* bita = malloc((size_t)s->length + 1);
    if (bita == NULL) {
        nativeRaise("_dekode_persen(): kehabisan memori");
        return KOSONG_VAL;
    }
    int n = 0;
    for (int i = 0; i < s->length; i++) {
        char c = s->chars[i];
        if (c == '%' && i + 2 < s->length) {
            int tinggi = nilaiHeksa(s->chars[i + 1]);
            int rendah = nilaiHeksa(s->chars[i + 2]);
            if (tinggi >= 0 && rendah >= 0) {
                bita[n++] = (unsigned char)(tinggi * 16 + rendah);
                i += 2;
                continue;
            }
        }
        bita[n++] = c == '+' ? ' ' : (unsigned char)c;
    }
    TextBuf buf;
    initTextBuf(&buf);
    int mulai = 0;
    int i = 0;
    while (i < n) {
        int lebar = urutanUtf8Sah(bita + i, n - i);
        if (lebar > 0) {
            i += lebar;
            continue;
        }
        textAppend(&buf, (const char*)bita + mulai, i - mulai);
        textAppend(&buf, "\xEF\xBF\xBD", 3);
        mulai = ++i;
    }
    textAppend(&buf, (const char*)bita + mulai, n - mulai);
    free(bita);
    Value hasil = OBJ_VAL(copyString(buf.length > 0 ? buf.chars : "", buf.length));
    freeTextBuf(&buf);
    return hasil;
}

Value nativeFnKeTeks(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "ke_teks() memerlukan 1 argumen");
        return KOSONG_VAL;
    }
    Value text;
    if (!valueText(args[0], false, &text)) return KOSONG_VAL;
    return text;
}

// format(pola, ...) - ganti setiap '{}' di pola dengan argumen berikutnya.
Value nativeFnFormat(int argCount, Value* args) {
    if (argCount < 1) {
        nativeRaiseKelas(vm.galatTipe, "format() memerlukan minimal 1 argumen (pola)");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[0])) {
        nativeRaise("format() argumen pertama harus string pola");
        return KOSONG_VAL;
    }

    ObjString* pola = AS_STRING(args[0]);
    TextBuf buf;
    initTextBuf(&buf);
    int nextArg = 1;
    int literalStart = 0;

    for (int i = 0; i < pola->length; i++) {
        if (pola->chars[i] != '{' || i + 1 >= pola->length || pola->chars[i + 1] != '}') {
            continue;
        }
        textAppend(&buf, pola->chars + literalStart, i - literalStart);
        if (nextArg < argCount) {
            if (!formatValue(&buf, args[nextArg++], false, true)) {
                freeTextBuf(&buf);
                return KOSONG_VAL;
            }
        } else {
            // Not enough args: leave the placeholder literally.
            textAppend(&buf, "{}", 2);
        }
        i++;   // skip '}'
        literalStart = i + 1;
    }
    textAppend(&buf, pola->chars + literalStart, pola->length - literalStart);

    Value result = OBJ_VAL(copyString(buf.length > 0 ? buf.chars : "", buf.length));
    freeTextBuf(&buf);
    return result;
}

// acak_bulat(min, maks) - bilangan bulat acak dalam [min, maks].
Value nativeFnAcakBulat(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "acak_bulat() memerlukan 2 argumen (min, maks)");
        return NUMBER_VAL(0);
    }
    if (!IS_NUMBER(args[0]) || !IS_NUMBER(args[1])) {
        nativeRaise("acak_bulat() hanya menerima angka");
        return NUMBER_VAL(0);
    }
    long long lo = (long long)AS_NUMBER(args[0]);
    long long hi = (long long)AS_NUMBER(args[1]);
    if (lo > hi) {
        nativeRaise("acak_bulat(): min tidak boleh lebih besar dari maks");
        return NUMBER_VAL(0);
    }
    long long range = hi - lo + 1;
    return INT_VAL(lo + (rand() % range));
}

// ============================================================================
// FUNGSI BERKAS (FILE I/O) - IMPLEMENTASI
// Semua kegagalan memakai nativeRaise sehingga dapat ditangkap coba/kecuali.
// ============================================================================

// buka_berkas(path, mode) - Buka berkas, kembalikan handle.
// mode: "b" (baca), "t" (tulis), "s" (sambung/append).
Value nativeFnBukaBerkas(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "buka_berkas() memerlukan 2 argumen (path, mode)");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[0]) || !IS_STRING(args[1])) {
        nativeRaise("buka_berkas() memerlukan (string, string)");
        return KOSONG_VAL;
    }

    ObjString* path = AS_STRING(args[0]);
    const char* m = AS_STRING(args[1])->chars;
    const char* cmode;
    if (strcmp(m, "b") == 0)      cmode = "rb";
    else if (strcmp(m, "t") == 0) cmode = "wb";
    else if (strcmp(m, "s") == 0) cmode = "ab";
    else {
        nativeRaise("buka_berkas() mode tidak dikenal '%s' (pakai \"b\", \"t\", atau \"s\")", m);
        return KOSONG_VAL;
    }

    FILE* fp = sistemBukaBerkas(path->chars, cmode);
    if (fp == NULL) {
        nativeRaiseKelas(vm.galatOS, "buka_berkas() gagal membuka '%s'", path->chars);
        return KOSONG_VAL;
    }
    return OBJ_VAL(newFile(fp, path));
}

Value nativeFnTutup(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "tutup() memerlukan 1 argumen (berkas)");
        return KOSONG_VAL;
    }
    if (!IS_FILE(args[0])) {
        nativeRaise("tutup() hanya menerima berkas");
        return KOSONG_VAL;
    }
    ObjFile* file = AS_FILE(args[0]);
    if (file->isOpen && file->handle != NULL) {
        fclose((FILE*)file->handle);
        file->handle = NULL;
        file->isOpen = false;
    }
    return KOSONG_VAL;
}

Value nativeFnBaca(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "baca() memerlukan 1 argumen (berkas)");
        return KOSONG_VAL;
    }
    if (!IS_FILE(args[0])) {
        nativeRaise("baca() hanya menerima berkas");
        return KOSONG_VAL;
    }
    ObjFile* file = AS_FILE(args[0]);
    if (!file->isOpen || file->handle == NULL) {
        nativeRaise("baca() pada berkas yang sudah tertutup");
        return KOSONG_VAL;
    }

    FILE* fp = (FILE*)file->handle;
    long cur = ftell(fp);
    fseek(fp, 0L, SEEK_END);
    long end = ftell(fp);
    fseek(fp, cur, SEEK_SET);
    long remaining = end - cur;
    if (remaining < 0) remaining = 0;

    char* buffer = ALLOCATE(char, remaining + 1);
    size_t read = fread(buffer, 1, (size_t)remaining, fp);
    buffer[read] = '\0';
    ObjString* result = takeString(buffer, (int)read);
    return OBJ_VAL(result);
}

// _baca_potongan(berkas, n) -> paling banyak n bita dari posisi kini, "" di
// akhir berkas. baca() memuat semua sisa berkas; unggahan butuh memori tetap.
Value nativeFnBacaPotongan(int argCount, Value* args) {
    if (argCount != 2 || !IS_FILE(args[0]) || !IS_INT(args[1]) ||
        AS_INT(args[1]) < 1 || AS_INT(args[1]) > 1048576) {
        nativeRaiseKelas(vm.galatTipe, "_baca_potongan() memerlukan (berkas, 1..1048576)");
        return KOSONG_VAL;
    }
    ObjFile* file = AS_FILE(args[0]);
    if (!file->isOpen || file->handle == NULL) {
        nativeRaise("_baca_potongan() pada berkas yang sudah tertutup");
        return KOSONG_VAL;
    }
    int n = (int)AS_INT(args[1]);
    char* buffer = ALLOCATE(char, n + 1);
    size_t terbaca = fread(buffer, 1, (size_t)n, (FILE*)file->handle);
    // Galat baca bukan akhir berkas: menyamakannya memotong unggahan diam-diam.
    bool gagal = ferror((FILE*)file->handle) != 0;
    buffer[terbaca] = '\0';
    ObjString* hasil = gagal ? NULL : copyString(buffer, (int)terbaca);
    FREE_ARRAY(char, buffer, n + 1);
    if (gagal) {
        nativeRaiseKelas(vm.galatOS, "gagal membaca berkas");
        return KOSONG_VAL;
    }
    return OBJ_VAL(hasil);
}

Value nativeFnBacaBaris(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "baca_baris() memerlukan 1 argumen (berkas)");
        return KOSONG_VAL;
    }
    if (!IS_FILE(args[0])) {
        nativeRaise("baca_baris() hanya menerima berkas");
        return KOSONG_VAL;
    }
    ObjFile* file = AS_FILE(args[0]);
    if (!file->isOpen || file->handle == NULL) {
        nativeRaise("baca_baris() pada berkas yang sudah tertutup");
        return KOSONG_VAL;
    }

    FILE* fp = (FILE*)file->handle;
    int cap = 128, len = 0;
    char* buffer = ALLOCATE(char, cap);
    int c;
    bool any = false;
    while ((c = fgetc(fp)) != EOF) {
        any = true;
        if (c == '\n') break;
        if (len + 1 >= cap) {
            int oldCap = cap;
            cap *= 2;
            buffer = GROW_ARRAY(char, buffer, oldCap, cap);
        }
        buffer[len++] = (char)c;
    }
    if (!any && len == 0) {
        // EOF with nothing read -> kosong signals end of file.
        FREE_ARRAY(char, buffer, cap);
        return KOSONG_VAL;
    }
    // Strip a trailing '\r' (Windows line endings).
    if (len > 0 && buffer[len - 1] == '\r') len--;
    buffer[len] = '\0';
    ObjString* result = takeString(buffer, len);
    // takeString may free `buffer` if interned; the capacity we allocated is
    // len+1..cap, so shrink accounting is not tracked precisely here (small
    // transient). Acceptable for a line reader.
    return OBJ_VAL(result);
}

Value nativeFnTulis(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "tulis() memerlukan 2 argumen (berkas, teks)");
        return KOSONG_VAL;
    }
    if (!IS_FILE(args[0]) || !IS_STRING(args[1])) {
        nativeRaise("tulis() memerlukan (berkas, string)");
        return KOSONG_VAL;
    }
    ObjFile* file = AS_FILE(args[0]);
    if (!file->isOpen || file->handle == NULL) {
        nativeRaise("tulis() pada berkas yang sudah tertutup");
        return KOSONG_VAL;
    }
    ObjString* text = AS_STRING(args[1]);
    size_t written = fwrite(text->chars, 1, (size_t)text->length, (FILE*)file->handle);
    if (written != (size_t)text->length) {
        nativeRaiseKelas(vm.galatOS, "tulis() gagal menulis ke '%s'", file->path->chars);
        return KOSONG_VAL;
    }
    return INT_VAL((int64_t)written);
}

Value nativeFnBacaSemua(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "baca_semua() memerlukan 1 argumen (path)");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[0])) {
        nativeRaise("baca_semua() hanya menerima string path");
        return KOSONG_VAL;
    }
    ObjString* path = AS_STRING(args[0]);
    FILE* fp = sistemBukaBerkas(path->chars, "rb");
    if (fp == NULL) {
        nativeRaiseKelas(vm.galatOS, "baca_semua() gagal membuka '%s'", path->chars);
        return KOSONG_VAL;
    }
    fseek(fp, 0L, SEEK_END);
    long size = ftell(fp);
    if (size < 0) size = 0;
    rewind(fp);
    char* buffer = ALLOCATE(char, size + 1);
    size_t read = fread(buffer, 1, (size_t)size, fp);
    buffer[read] = '\0';
    fclose(fp);
    return OBJ_VAL(takeString(buffer, (int)read));
}

static Value writeWholeFile(const char* path, ObjString* text, const char* mode, const char* fname) {
    FILE* fp = sistemBukaBerkas(path, mode);
    if (fp == NULL) {
        nativeRaiseKelas(vm.galatOS, "%s() gagal membuka '%s'", fname, path);
        return KOSONG_VAL;
    }
    size_t written = fwrite(text->chars, 1, (size_t)text->length, fp);
    fclose(fp);
    if (written != (size_t)text->length) {
        nativeRaiseKelas(vm.galatOS, "%s() gagal menulis ke '%s'", fname, path);
        return KOSONG_VAL;
    }
    return INT_VAL((int64_t)written);
}

Value nativeFnTulisSemua(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "tulis_semua() memerlukan 2 argumen (path, teks)");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[0]) || !IS_STRING(args[1])) {
        nativeRaise("tulis_semua() memerlukan (string, string)");
        return KOSONG_VAL;
    }
    return writeWholeFile(AS_STRING(args[0])->chars, AS_STRING(args[1]), "wb", "tulis_semua");
}

Value nativeFnTambahBerkas(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "tambah_berkas() memerlukan 2 argumen (path, teks)");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[0]) || !IS_STRING(args[1])) {
        nativeRaise("tambah_berkas() memerlukan (string, string)");
        return KOSONG_VAL;
    }
    return writeWholeFile(AS_STRING(args[0])->chars, AS_STRING(args[1]), "ab", "tambah_berkas");
}

Value nativeFnAdaBerkas(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "ada_berkas() memerlukan 1 argumen (path)");
        return BOOL_VAL(false);
    }
    if (!IS_STRING(args[0])) {
        nativeRaise("ada_berkas() hanya menerima string path");
        return BOOL_VAL(false);
    }
    return BOOL_VAL(sistemAdaBerkas(AS_STRING(args[0])->chars));
}

Value nativeFnHapusBerkas(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "hapus_berkas() memerlukan 1 argumen (path)");
        return BOOL_VAL(false);
    }
    if (!IS_STRING(args[0])) {
        nativeRaise("hapus_berkas() hanya menerima string path");
        return BOOL_VAL(false);
    }
    if (sistemHapusBerkas(AS_STRING(args[0])->chars) != 0) {
        nativeRaiseKelas(vm.galatOS, "hapus_berkas() gagal menghapus '%s'", AS_STRING(args[0])->chars);
        return BOOL_VAL(false);
    }
    return BOOL_VAL(true);
}

// ============================================================================
// FUNGSI WAKTU & TANGGAL - IMPLEMENTASI
// ============================================================================

// waktu() - Detik sejak epoch (Unix time).
Value nativeFnWaktu(int argCount, Value* args) {
    (void)args;
    if (argCount != 0) {
        nativeRaise("waktu() tidak menerima argumen");
        return NUMBER_VAL(0);
    }
    return NUMBER_VAL((double)time(NULL));
}

// Helper: set a numeric entry on a dict (key is a C string).
static void dictSetNum(ObjDict* dict, const char* key, double num) {
    ObjString* k = copyString(key, (int)strlen(key));
    push(OBJ_VAL(k));  // keep reachable during dictionary growth
    dictSet(dict, OBJ_VAL(k), NUMBER_VAL(num));
    pop();
}

// tanggal() - Kamus berisi komponen tanggal/waktu lokal saat ini:
// {tahun, bulan, hari, jam, menit, detik, hari_minggu, hari_tahun}
Value nativeFnTanggal(int argCount, Value* args) {
    (void)args;
    if (argCount != 0) {
        nativeRaise("tanggal() tidak menerima argumen");
        return KOSONG_VAL;
    }
    time_t t = time(NULL);
    struct tm* lt = localtime(&t);
    if (lt == NULL) {
        nativeRaiseKelas(vm.galatOS, "tanggal() gagal membaca waktu sistem");
        return KOSONG_VAL;
    }

    ObjDict* dict = newDict();
    push(OBJ_VAL(dict));  // keep reachable while populating
    dictSetNum(dict, "tahun",       lt->tm_year + 1900);
    dictSetNum(dict, "bulan",       lt->tm_mon + 1);
    dictSetNum(dict, "hari",        lt->tm_mday);
    dictSetNum(dict, "jam",         lt->tm_hour);
    dictSetNum(dict, "menit",       lt->tm_min);
    dictSetNum(dict, "detik",       lt->tm_sec);
    dictSetNum(dict, "hari_minggu", lt->tm_wday);
    dictSetNum(dict, "hari_tahun",  lt->tm_yday + 1);
    pop();
    return OBJ_VAL(dict);
}

// format_tanggal(pola) - Format waktu lokal saat ini dengan pola strftime.
Value nativeFnFormatTanggal(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "format_tanggal() memerlukan 1 argumen (pola)");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[0])) {
        nativeRaise("format_tanggal() hanya menerima string pola");
        return KOSONG_VAL;
    }
    time_t t = time(NULL);
    struct tm* lt = localtime(&t);
    if (lt == NULL) {
        nativeRaiseKelas(vm.galatOS, "format_tanggal() gagal membaca waktu sistem");
        return KOSONG_VAL;
    }
    char buf[256];
    size_t n = strftime(buf, sizeof(buf), AS_STRING(args[0])->chars, lt);
    return OBJ_VAL(copyString(buf, (int)n));
}

// ============================================================================
// PRIMITIF TEKS - untuk membangun pustaka teks di bahasa .idk
// ============================================================================

// karakter(teks, i) - Karakter (string 1-byte) pada indeks i.
Value nativeFnKarakter(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "karakter() memerlukan 2 argumen (teks, indeks)");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[0]) || !IS_NUMBER(args[1])) {
        nativeRaise("karakter() memerlukan (string, angka)");
        return KOSONG_VAL;
    }
    ObjString* s = AS_STRING(args[0]);
    int i = (int)AS_NUMBER(args[1]);
    if (i < 0 || i >= s->charCount) {
        nativeRaiseKelas(vm.galatIndeks, "karakter() indeks di luar jangkauan (indeks %d, panjang %d)", i, s->charCount);
        return KOSONG_VAL;
    }
    int offset = utf8ByteOffset(s, i);
    return OBJ_VAL(copyString(s->chars + offset, utf8CharBytes(s, offset)));
}

// potong(teks, mulai, jumlah) - Substring mulai dari 'mulai' sepanjang 'jumlah'.
// Jika jumlah melewati akhir string, dipotong sampai akhir.
Value nativeFnPotong(int argCount, Value* args) {
    if (argCount != 3) {
        nativeRaiseKelas(vm.galatTipe, "potong() memerlukan 3 argumen (teks, mulai, jumlah)");
        return KOSONG_VAL;
    }
    if (!IS_STRING(args[0]) || !IS_NUMBER(args[1]) || !IS_NUMBER(args[2])) {
        nativeRaise("potong() memerlukan (string, angka, angka)");
        return KOSONG_VAL;
    }
    ObjString* s = AS_STRING(args[0]);
    int start = (int)AS_NUMBER(args[1]);
    int count = (int)AS_NUMBER(args[2]);
    if (start < 0 || start > s->charCount) {
        nativeRaiseKelas(vm.galatIndeks, "potong() 'mulai' di luar jangkauan (%d, panjang %d)", start, s->charCount);
        return KOSONG_VAL;
    }
    if (count < 0) count = 0;
    if (start + count > s->charCount) count = s->charCount - start;
    int from = utf8ByteOffset(s, start);
    int to = utf8ByteOffset(s, start + count);
    return OBJ_VAL(copyString(s->chars + from, to - from));
}

// ============================================================================
// PRIMITIF KARAKTER & LIST TAMBAHAN
// ============================================================================

// Decode the first UTF-8 character of `chars`. Malformed input falls back to
// the value of the lead byte.
static uint32_t decodeUtf8(const char* chars, int length) {
    const unsigned char* s = (const unsigned char*)chars;
    if (s[0] < 0x80 || length < 2) return s[0];
    if ((s[0] & 0xE0) == 0xC0) return ((s[0] & 0x1Fu) << 6) | (s[1] & 0x3Fu);
    if ((s[0] & 0xF0) == 0xE0 && length >= 3) {
        return ((s[0] & 0x0Fu) << 12) | ((s[1] & 0x3Fu) << 6) | (s[2] & 0x3Fu);
    }
    if ((s[0] & 0xF8) == 0xF0 && length >= 4) {
        return ((s[0] & 0x07u) << 18) | ((s[1] & 0x3Fu) << 12) |
               ((s[2] & 0x3Fu) << 6) | (s[3] & 0x3Fu);
    }
    return s[0];
}

// Encode a code point as UTF-8 into `out` (4 bytes max); returns the length.
static int encodeUtf8(uint32_t code, char* out) {
    if (code < 0x80) {
        out[0] = (char)code;
        return 1;
    }
    if (code < 0x800) {
        out[0] = (char)(0xC0 | (code >> 6));
        out[1] = (char)(0x80 | (code & 0x3F));
        return 2;
    }
    if (code < 0x10000) {
        out[0] = (char)(0xE0 | (code >> 12));
        out[1] = (char)(0x80 | ((code >> 6) & 0x3F));
        out[2] = (char)(0x80 | (code & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | (code >> 18));
    out[1] = (char)(0x80 | ((code >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((code >> 6) & 0x3F));
    out[3] = (char)(0x80 | (code & 0x3F));
    return 4;
}

// ord(karakter) - Kode Unicode (code point) dari string 1 karakter.
Value nativeFnOrd(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "ord() memerlukan 1 argumen (karakter)");
        return NUMBER_VAL(0);
    }
    if (!IS_STRING(args[0])) {
        nativeRaise("ord() hanya menerima string");
        return NUMBER_VAL(0);
    }
    ObjString* s = AS_STRING(args[0]);
    if (s->charCount != 1) {
        nativeRaise("ord() memerlukan string tepat 1 karakter (panjang %d)", s->charCount);
        return NUMBER_VAL(0);
    }
    return INT_VAL((int64_t)decodeUtf8(s->chars, s->length));
}

// chr(kode) - Karakter dari kode Unicode 0-0x10FFFF (dikodekan sebagai UTF-8).
Value nativeFnChr(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "chr() memerlukan 1 argumen (kode)");
        return KOSONG_VAL;
    }
    if (!IS_NUMBER(args[0])) {
        nativeRaise("chr() hanya menerima angka");
        return KOSONG_VAL;
    }
    int code = (int)AS_NUMBER(args[0]);
    if (code < 0 || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) {
        nativeRaise("chr() kode di luar jangkauan Unicode (%d)", code);
        return KOSONG_VAL;
    }
    char bytes[4];
    int length = encodeUtf8((uint32_t)code, bytes);
    return OBJ_VAL(copyString(bytes, length));
}

// Largest |value| for which rentang() arithmetic stays exact in a double.
#define RENTANG_MAKS 9007199254740992.0  // 2^53

// rentang(akhir) / rentang(awal, akhir) / rentang(awal, akhir, langkah) -
// Deret bilangan bulat yang malas (seperti range di Python 3).
Value nativeFnRentang(int argCount, Value* args) {
    if (argCount < 1 || argCount > 3) {
        nativeRaiseKelas(vm.galatTipe, "rentang() memerlukan 1 sampai 3 argumen, bukan %d", argCount);
        return KOSONG_VAL;
    }
    for (int i = 0; i < argCount; i++) {
        if (!IS_NUMBER(args[i]) || AS_NUMBER(args[i]) != floor(AS_NUMBER(args[i])) ||
            fabs(AS_NUMBER(args[i])) > RENTANG_MAKS) {
            nativeRaise("rentang() hanya menerima bilangan bulat");
            return KOSONG_VAL;
        }
    }
    double start = argCount == 1 ? 0 : AS_NUMBER(args[0]);
    double stop = argCount == 1 ? AS_NUMBER(args[0]) : AS_NUMBER(args[1]);
    double step = argCount == 3 ? AS_NUMBER(args[2]) : 1;
    if (step == 0) {
        nativeRaise("rentang() langkah tidak boleh nol");
        return KOSONG_VAL;
    }
    return OBJ_VAL(newRange(start, stop, step));
}

// hapus_pada(list, i) - Hapus & kembalikan elemen pada indeks i, geser sisanya.
Value nativeFnHapusPada(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "hapus_pada() memerlukan 2 argumen (list, indeks)");
        return KOSONG_VAL;
    }
    if (rejectTuple(args[0])) return KOSONG_VAL;
    if (!IS_LIST(args[0]) || !IS_NUMBER(args[1])) {
        nativeRaise("hapus_pada() memerlukan (list, angka)");
        return KOSONG_VAL;
    }
    ObjList* list = AS_LIST(args[0]);
    int i = (int)AS_NUMBER(args[1]);
    if (i < 0 || i >= list->items.count) {
        nativeRaiseKelas(vm.galatIndeks, "hapus_pada() indeks di luar jangkauan (indeks %d, panjang %d)", i, list->items.count);
        return KOSONG_VAL;
    }
    Value removed = list->items.values[i];
    for (int j = i; j < list->items.count - 1; j++) {
        list->items.values[j] = list->items.values[j + 1];
    }
    list->items.count--;
    return removed;
}

// sisip(list, i, nilai) - Sisipkan nilai pada indeks i (i == panjang -> append).
Value nativeFnSisip(int argCount, Value* args) {
    if (argCount != 3) {
        nativeRaiseKelas(vm.galatTipe, "sisip() memerlukan 3 argumen (list, indeks, nilai)");
        return KOSONG_VAL;
    }
    if (rejectTuple(args[0])) return KOSONG_VAL;
    if (!IS_LIST(args[0]) || !IS_NUMBER(args[1])) {
        nativeRaise("sisip() memerlukan (list, angka, nilai)");
        return KOSONG_VAL;
    }
    ObjList* list = AS_LIST(args[0]);
    int i = (int)AS_NUMBER(args[1]);
    if (i < 0 || i > list->items.count) {
        nativeRaiseKelas(vm.galatIndeks, "sisip() indeks di luar jangkauan (indeks %d, panjang %d)", i, list->items.count);
        return KOSONG_VAL;
    }
    // Grow by appending a placeholder (writeValueArray handles capacity + GC),
    // then shift elements right to open a slot at i.
    writeValueArray(&list->items, KOSONG_VAL);
    for (int j = list->items.count - 1; j > i; j--) {
        list->items.values[j] = list->items.values[j - 1];
    }
    list->items.values[i] = args[2];
    return args[0];
}

// ============================================================================
// SOKET (TCP) - IMPLEMENTASI
// Server HTTP sederhana. Listen di 127.0.0.1 (localhost) demi keamanan.
// Semua kegagalan memakai nativeRaise (dapat ditangkap coba/kecuali).
// ============================================================================

void indkCloseSocket(long long fd) {
    INDK_CLOSESOCKET((indk_socket_t)fd);
}

#ifdef _WIN32
static int indkWinsockReady = 0;
static void indkEnsureWinsock() {
    if (!indkWinsockReady) {
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
        indkWinsockReady = 1;
    }
}
#else
// Soket butuh SIGPIPE diabaikan; lihat sistemAbaikanSigpipe().
static void indkEnsureWinsock() { sistemAbaikanSigpipe(); }
#endif

// Fase 20: di dalam tugas (src/tugas.h) soket tidak boleh menahan gelung,
// jadi operasinya dicoba tanpa menunggu; di luar tugas tetap memblokir.
#define SOKET_GAGAL (-1)
#define SOKET_HABIS (-2)   // batas waktu terlampaui
#define SOKET_TUNDA (-3)   // tugas ditunda: native wajib segera kembali

static void aturTanpaTunggu(indk_socket_t s, bool aktif) {
#ifdef _WIN32
    u_long nilai = aktif ? 1 : 0;
    ioctlsocket(s, FIONBIO, &nilai);
#else
    int flag = fcntl(s, F_GETFL, 0);
    if (flag >= 0) fcntl(s, F_SETFL, aktif ? (flag | O_NONBLOCK) : (flag & ~O_NONBLOCK));
#endif
}

// Panggil tepat sesudah operasi gagal, sebelum pemanggilan sistem lain.
static bool soketBelumSiap(void) {
#ifdef _WIN32
    int galat = WSAGetLastError();
    return galat == WSAEWOULDBLOCK || galat == WSAEINPROGRESS;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS || errno == EINTR;
#endif
}

// recv()/send() yang tidak pernah menunggu. *belumSiap hanya berarti bila
// hasilnya negatif.
static int terimaTanpaTunggu(indk_socket_t s, char* buf, int n, bool* belumSiap) {
#ifdef _WIN32
    aturTanpaTunggu(s, true);
    int hasil = recv(s, buf, n, 0);
    *belumSiap = hasil < 0 && soketBelumSiap();
    aturTanpaTunggu(s, false);
#else
    int hasil = (int)recv(s, buf, (size_t)n, MSG_DONTWAIT);
    *belumSiap = hasil < 0 && soketBelumSiap();
#endif
    return hasil;
}

// Hanya Linux yang boleh mengandalkan MSG_DONTWAIT di sini: kernel macOS
// mengabaikannya di send() saat buffer kirim penuh, jadi seluruh gelung tugas
// ikut berhenti. O_NONBLOCK berlaku di semua OS.
static int kirimTanpaTunggu(indk_socket_t s, const char* buf, int n, bool* belumSiap) {
#ifdef __linux__
    int hasil = (int)send(s, buf, (size_t)n, MSG_DONTWAIT);
    *belumSiap = hasil < 0 && soketBelumSiap();
#else
    aturTanpaTunggu(s, true);
    int hasil = (int)send(s, buf, n, 0);
    *belumSiap = hasil < 0 && soketBelumSiap();   // sebelum fcntl() mengubah errno
    aturTanpaTunggu(s, false);
#endif
    return hasil;
}

static bool soketBatasWaktuTerlampaui(void);

// Satu recv(): jumlah byte (0 = ditutup rapi) atau salah satu SOKET_*.
// Ketiga builtin pembaca lewat sini. TLS masih memblokir di dalam tugas.
static int bacaSoket(ObjSocket* sock, char* buf, int n) {
    if (sock->tls != NULL) {
        int hasil = indkTlsBaca(sock->tls, buf, (size_t)n);
        if (hasil == -2) return SOKET_HABIS;
        return hasil < 0 ? SOKET_GAGAL : hasil;
    }
    if (!tugasBisaTunda()) {
        int hasil = (int)recv((indk_socket_t)sock->fd, buf, n, 0);
        if (hasil >= 0) return hasil;
        return soketBatasWaktuTerlampaui() ? SOKET_HABIS : SOKET_GAGAL;
    }
    bool belumSiap;
    int hasil = terimaTanpaTunggu((indk_socket_t)sock->fd, buf, n, &belumSiap);
    if (hasil >= 0) {
        tugasAdaKemajuan();
        return hasil;
    }
    if (!belumSiap) return SOKET_GAGAL;
    return tugasTungguSoket(sock->fd, POLLIN, sock->batas) ? SOKET_TUNDA : SOKET_HABIS;
}

// Nasib connect() yang sedang berjalan: 1 = berhasil, -1 = gagal, 0 = belum.
#ifdef _WIN32
// WSAPoll() sebelum Windows 10 versi 2004 tidak pernah melaporkan connect()
// yang gagal; select() melaporkannya lewat himpunan ketiga. Gelung tugas tetap
// memakai WSAPoll(), jadi tugasnya dibangunkan berkala untuk bertanya di sini.
#define SAMBUNG_PERIKSA_DETIK 1.0
static int nasibSambung(indk_socket_t s) {
    fd_set bisaTulis, gagal;
    FD_ZERO(&bisaTulis);
    FD_ZERO(&gagal);
    FD_SET(s, &bisaTulis);
    FD_SET(s, &gagal);
    struct timeval langsung = {0, 0};
    if (select(0, NULL, &bisaTulis, &gagal, &langsung) <= 0) return 0;
    return FD_ISSET(s, &gagal) ? -1 : 1;
}
#else
#define SAMBUNG_PERIKSA_DETIK 0      // tanpa batas: poll() melaporkan keduanya
static int nasibSambung(indk_socket_t s) {
    struct pollfd p;
    memset(&p, 0, sizeof(p));
    p.fd = s;
    p.events = POLLOUT;
    if (poll(&p, 1, 0) <= 0) return 0;   // negatif: belum tentu tersambung
    int galat = 0;
    socklen_t ukuran = sizeof(galat);
    bool baik = getsockopt(s, SOL_SOCKET, SO_ERROR, (char*)&galat, &ukuran) == 0 &&
                galat == 0 && (p.revents & (POLLERR | POLLNVAL)) == 0;
    return baik ? 1 : -1;
}
#endif

// connect() untuk soket_sambung() di dalam tugas. Daftar alamat dan soket yang
// sedang menyambung disimpan di tugas, karena native ini dipanggil lagi dari
// awal setiap kali tugasnya bangun. Benar = selesai (*hasil soket, atau
// INDK_INVALID_SOCKET bila semua alamat gagal); salah = ditunda.
static bool sambungTanpaTunggu(indk_socket_t* hasil) {
    ObjTugas* tugas = vm.tugas;
    *hasil = INDK_INVALID_SOCKET;
    while (tugas->alamatKini != NULL) {
        struct addrinfo* a = (struct addrinfo*)tugas->alamatKini;
        indk_socket_t s;
        bool tersambung = false;
        bool menunggu = false;
        if (tugas->fdSambung >= 0) {
            s = (indk_socket_t)tugas->fdSambung;
            int nasib = nasibSambung(s);
            tersambung = nasib > 0;
            menunggu = nasib == 0;
        } else {
            s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
            if (s == INDK_INVALID_SOCKET) {
                tugas->alamatKini = a->ai_next;
                continue;
            }
            aturTanpaTunggu(s, true);
            tersambung = connect(s, a->ai_addr, (int)a->ai_addrlen) == 0;
            menunggu = !tersambung && soketBelumSiap();
            tugas->fdSambung = (long long)s;
        }
        if (menunggu) {
            tugasAdaKemajuan();      // bangun berkala bukan batas waktu
            tugasTungguSoket((long long)s, POLLOUT, SAMBUNG_PERIKSA_DETIK);
            return false;
        }
        tugas->fdSambung = -1;
        if (tersambung) {
            aturTanpaTunggu(s, false);
            *hasil = s;
            return true;
        }
        INDK_CLOSESOCKET(s);
        tugas->alamatKini = a->ai_next;
    }
    return true;
}

// soket_dengar(port [, alamat [, antrean]]) -> soket server yang mendengarkan.
//
// Bawaannya 127.0.0.1: server baru TIDAK langsung terbuka ke jaringan hanya
// karena dijalankan. Itu default yang disengaja dan tidak diubah.
//
// Argumen kedua opsional "0.0.0.0" membuka ke semua antarmuka. Ini WAJIB di
// dalam container: proses di container lain menghubungi lewat IP jaringan
// Docker, dan soket yang terikat 127.0.0.1 hanya menerima dari dalam
// container itu sendiri -- gejalanya "Connection refused" dari reverse proxy
// padahal server jelas hidup.
//
// antrean = koneksi yang boleh menunggu soket_terima() (backlog listen()).
// Bawaannya 16; kernel memotong nilai yang melebihi batasnya sendiri.
Value nativeFnSoketDengar(int argCount, Value* args) {
    if (argCount < 1 || argCount > 3) {
        nativeRaiseKelas(vm.galatTipe, "soket_dengar() memerlukan 1-3 argumen (port [, alamat [, antrean]])");
        return KOSONG_VAL;
    }
    // Membuka port dengar adalah akses ke luar program, sama seperti
    // soket_sambung(): program sandbox bisa memasang layanan yang dihubungi
    // dari luar, dan di playground itu berarti satu program memakai port
    // host. soket_sambung() sudah ditolak sejak awal; ini lubang yang
    // tertinggal pada sisi server.
    if (sistemSandbox()) {
        nativeRaiseKelas(vm.galatIzin, "soket_dengar() tidak diizinkan dalam mode --sandbox");
        return KOSONG_VAL;
    }
    if (!IS_NUMBER(args[0])) {
        nativeRaise("soket_dengar() hanya menerima angka (port)");
        return KOSONG_VAL;
    }
    int port = (int)AS_NUMBER(args[0]);
    if (port < 1 || port > 65535) {
        nativeRaise("soket_dengar() port di luar jangkauan (1-65535)");
        return KOSONG_VAL;
    }

    // Hanya dua nilai yang diterima. Alamat bebas belum didukung, dan menerima
    // teks apa pun lalu diam-diam jatuh ke loopback akan menyembunyikan salah
    // ketik yang membuat server tampak hidup tapi tak bisa dihubungi.
    bool semua_antarmuka = false;
    if (argCount >= 2) {
        if (!IS_STRING(args[1])) {
            nativeRaise("soket_dengar() alamat harus teks (\"127.0.0.1\" atau \"0.0.0.0\")");
            return KOSONG_VAL;
        }
        const char* alamat = AS_CSTRING(args[1]);
        if (strcmp(alamat, "0.0.0.0") == 0) {
            semua_antarmuka = true;
        } else if (strcmp(alamat, "127.0.0.1") != 0) {
            nativeRaise("soket_dengar() alamat hanya boleh \"127.0.0.1\" atau \"0.0.0.0\"");
            return KOSONG_VAL;
        }
    }
    int antrean = 16;
    if (argCount == 3) {
        if (!IS_INT(args[2]) || AS_INT(args[2]) < 1 || AS_INT(args[2]) > 65535) {
            nativeRaiseKelas(vm.galatNilai, "soket_dengar() antrean harus bulat 1-65535");
            return KOSONG_VAL;
        }
        antrean = (int)AS_INT(args[2]);
    }

    indkEnsureWinsock();

    indk_socket_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INDK_INVALID_SOCKET) {
        nativeRaiseKelas(vm.galatOS, "soket_dengar() gagal membuat soket");
        return KOSONG_VAL;
    }

#ifndef _WIN32
    // POSIX: izinkan reuse alamat agar restart cepat tidak "address in use"
    // selama koneksi lama masih TIME_WAIT. Dua soket LISTEN pada port yang
    // sama tetap ditolak kernel.
    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));
#endif
    // Windows: JANGAN SO_REUSEADDR (T-W7). Di Winsock opsi itu mengizinkan
    // soket lain mengikat port yang sedang dipakai, sehingga server kedua
    // diam-diam ikut menerima koneksi. Perilaku bawaan Windows sudah
    // mengizinkan bind ulang selama koneksi lama TIME_WAIT, jadi restart
    // cepat tidak terganggu. asyncio Python juga tidak memakainya di Windows.

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)port);
    addr.sin_addr.s_addr = htonl(semua_antarmuka ? INADDR_ANY : INADDR_LOOPBACK);

    if (bind(s, (struct sockaddr*)&addr, sizeof(addr)) != 0) {
        INDK_CLOSESOCKET(s);
        nativeRaiseKelas(vm.galatOS, "soket_dengar() gagal bind ke port %d", port);
        return KOSONG_VAL;
    }
    if (listen(s, antrean) != 0) {
        INDK_CLOSESOCKET(s);
        nativeRaiseKelas(vm.galatOS, "soket_dengar() gagal listen di port %d", port);
        return KOSONG_VAL;
    }

    return OBJ_VAL(newSocket((long long)s));
}

// soket_sambung(host, port) -> soket TCP yang tersambung ke host:port
// (klien; padanan socket.create_connection). Nama host diresolusi dengan
// getaddrinfo, IPv4 maupun IPv6. Ditolak di `indk --sandbox`: membuka
// koneksi keluar adalah akses ke luar program.
Value nativeFnSoketSambung(int argCount, Value* args) {
    if (argCount != 2 || !IS_STRING(args[0]) || !IS_INT(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "soket_sambung(host, port) memerlukan teks dan bulat");
        return KOSONG_VAL;
    }
    if (sistemSandbox()) {
        nativeRaiseKelas(vm.galatIzin, "soket_sambung() tidak diizinkan dalam mode --sandbox");
        return KOSONG_VAL;
    }
    const char* host = AS_CSTRING(args[0]);
    int64_t port = AS_INT(args[1]);
    if (port < 1 || port > 65535) {
        nativeRaiseKelas(vm.galatNilai, "soket_sambung(): port di luar jangkauan (1-65535)");
        return KOSONG_VAL;
    }

    if (tugasTitikTunda() == TITIK_BERHENTI) return KOSONG_VAL;
    indkEnsureWinsock();

    // Tugas yang bangun di tengah connect() tidak meresolusi host lagi.
    bool diTugas = tugasBisaTunda();
    if (diTugas && vm.tugas->alamat != NULL) {
        indk_socket_t s;
        if (!sambungTanpaTunggu(&s)) return KOSONG_VAL;
        if (s != INDK_INVALID_SOCKET) return OBJ_VAL(newSocket((long long)s));
        nativeRaiseKelas(vm.galatOS, "soket_sambung(): tidak dapat tersambung ke %s:%d", host, (int)port);
        return KOSONG_VAL;
    }

    char portTeks[8];
    snprintf(portTeks, sizeof(portTeks), "%d", (int)port);
    struct addrinfo petunjuk;
    memset(&petunjuk, 0, sizeof(petunjuk));
    petunjuk.ai_family = AF_UNSPEC;
    petunjuk.ai_socktype = SOCK_STREAM;
    struct addrinfo* alamat = NULL;
    if (getaddrinfo(host, portTeks, &petunjuk, &alamat) != 0 || alamat == NULL) {
        nativeRaiseKelas(vm.galatOS, "soket_sambung(): host '%s' tidak ditemukan", host);
        return KOSONG_VAL;
    }
    indk_socket_t s = INDK_INVALID_SOCKET;
    if (diTugas) {
        vm.tugas->alamat = alamat;       // dibebaskan tugasSelesaiOperasi()
        vm.tugas->alamatKini = alamat;
        if (!sambungTanpaTunggu(&s)) return KOSONG_VAL;
    } else {
        for (struct addrinfo* a = alamat; a != NULL; a = a->ai_next) {
            s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
            if (s == INDK_INVALID_SOCKET) continue;
            if (connect(s, a->ai_addr, (int)a->ai_addrlen) == 0) break;
            INDK_CLOSESOCKET(s);
            s = INDK_INVALID_SOCKET;
        }
        freeaddrinfo(alamat);
    }
    if (s == INDK_INVALID_SOCKET) {
        nativeRaiseKelas(vm.galatOS, "soket_sambung(): tidak dapat tersambung ke %s:%d", host, (int)port);
        return KOSONG_VAL;
    }
    return OBJ_VAL(newSocket((long long)s));
}

// tls_mulai(soket, host) -> kosong. Meningkatkan soket yang SUDAH tersambung
// menjadi koneksi TLS terverifikasi. Sesudah ini soket_baca/soket_tulis/
// soket_tutup bekerja seperti biasa, tetapi terenkripsi -- itulah sebabnya
// tidak ada builtin tls_baca/tls_tulis terpisah.
//
// `host` dipakai untuk SNI sekaligus verifikasi nama, jadi harus nama host
// yang diminta pengguna, bukan alamat IP hasil resolusi.
//
// Verifikasi sertifikat SELALU aktif dan tidak bisa dimatikan. Untuk CA
// sendiri, setel INDK_CA_BUNDLE (lihat src/tls.c).
Value nativeFnTlsMulai(int argCount, Value* args) {
    if (argCount != 2 || !IS_SOCKET(args[0]) || !IS_STRING(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "tls_mulai(soket, host) memerlukan soket dan teks");
        return KOSONG_VAL;
    }
    ObjSocket* sock = AS_SOCKET(args[0]);
    if (!sock->isOpen) {
        nativeRaise("tls_mulai() pada soket yang sudah tertutup");
        return KOSONG_VAL;
    }
    if (sock->tls != NULL) {
        nativeRaise("tls_mulai() pada soket yang sudah memakai TLS");
        return KOSONG_VAL;
    }
    const char* host = AS_CSTRING(args[1]);
    if (host[0] == '\0') {
        nativeRaiseKelas(vm.galatNilai, "tls_mulai(): host tidak boleh kosong");
        return KOSONG_VAL;
    }

    char galat[256];
    galat[0] = '\0';
    IndkTls* tls = indkTlsMulai(sock->fd, host, galat, sizeof(galat));
    if (tls == NULL) {
        // Pesan dari tls.c sudah menyebutkan SEBAB kegagalan (kedaluwarsa,
        // nama tidak cocok, penerbit tak dikenal), bukan sekadar "gagal".
        // galatOS mengikuti soket_sambung(); GalatJaringan adalah kelas di
        // pustaka/http.idk, tidak tersedia dari C.
        nativeRaiseKelas(vm.galatOS, "%s", galat);
        return KOSONG_VAL;
    }
    sock->tls = tls;
    return KOSONG_VAL;
}

// _tls_mulai_sesi(soket, induk) -> kosong. TLS untuk protokol dengan dua
// koneksi ke satu server (FTPS). `induk` berupa teks: soket ini kanal kendali
// ke host itu, dan sesinya disimpan. `induk` berupa soket: soket ini kanal
// data yang meneruskan sesi kanal kendali tersebut. Banyak server FTPS
// (vsftpd dan ProFTPD secara bawaan) menolak kanal data tanpa sesi yang
// diteruskan, sebab itulah bukti kedua koneksi milik klien yang sama.
Value nativeFnTlsMulaiSesi(int argCount, Value* args) {
    if (argCount != 2 || !IS_SOCKET(args[0]) || !(IS_STRING(args[1]) || IS_SOCKET(args[1]))) {
        nativeRaiseKelas(vm.galatTipe, "_tls_mulai_sesi() memerlukan (soket, teks | soket)");
        return KOSONG_VAL;
    }
    ObjSocket* sock = AS_SOCKET(args[0]);
    if (!sock->isOpen || sock->tls != NULL) {
        nativeRaise("_tls_mulai_sesi() memerlukan soket terbuka yang belum memakai TLS");
        return KOSONG_VAL;
    }
    char galat[256];
    galat[0] = '\0';
    IndkTls* tls = IS_STRING(args[1])
        ? indkTlsMulaiInduk(sock->fd, AS_CSTRING(args[1]), galat, sizeof(galat))
        : indkTlsMulaiAnak(sock->fd, AS_SOCKET(args[1])->tls, galat, sizeof(galat));
    if (tls == NULL) {
        nativeRaiseKelas(vm.galatOS, "%s", galat);
        return KOSONG_VAL;
    }
    sock->tls = tls;
    return KOSONG_VAL;
}

// _soket_akhiri_tulis(soket) -> kosong. Memberi tahu lawan bahwa kiriman
// sudah selesai (close_notify + FIN) sambil tetap bisa membaca. Menutup soket
// yang masih punya data masuk belum terbaca (mis. tiket sesi TLS 1.3) membuat
// OS mengirim RST, dan ekor unggahan yang belum dibaca server ikut hilang.
Value nativeFnSoketAkhiriTulis(int argCount, Value* args) {
    if (argCount != 1 || !IS_SOCKET(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "_soket_akhiri_tulis() memerlukan soket");
        return KOSONG_VAL;
    }
    ObjSocket* sock = AS_SOCKET(args[0]);
    if (!sock->isOpen) {
        nativeRaise("_soket_akhiri_tulis() pada soket yang sudah tertutup");
        return KOSONG_VAL;
    }
    indkTlsAkhiriTulis(sock->tls);
#ifdef _WIN32
    shutdown((indk_socket_t)sock->fd, SD_SEND);
#else
    shutdown((indk_socket_t)sock->fd, SHUT_WR);
#endif
    return KOSONG_VAL;
}

// accept() di macOS yang gagal karena fd habis MENUTUP koneksinya; di sistem
// lain koneksi itu tetap mengantre. Jadi di sana accept() tidak dipanggil
// sebelum jelas ada tempat untuk fd barunya.
static bool adaTempatFd(indk_socket_t s) {
#ifdef __APPLE__
    int percobaan = dup(s);
    if (percobaan < 0) return false;
    close(percobaan);
#else
    (void)s;
#endif
    return true;
}

// soket_terima(server) -> soket klien (blocking sampai ada koneksi).
Value nativeFnSoketTerima(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "soket_terima() memerlukan 1 argumen (soket server)");
        return KOSONG_VAL;
    }
    if (!IS_SOCKET(args[0])) {
        nativeRaise("soket_terima() hanya menerima soket");
        return KOSONG_VAL;
    }
    ObjSocket* server = AS_SOCKET(args[0]);
    if (!server->isOpen) {
        nativeRaise("soket_terima() pada soket yang sudah tertutup");
        return KOSONG_VAL;
    }
    if (tugasTitikTunda() == TITIK_BERHENTI) return KOSONG_VAL;
    indk_socket_t c = INDK_INVALID_SOCKET;
    if (!tugasBisaTunda()) {
        c = accept((indk_socket_t)server->fd, NULL, NULL);
    } else if (adaTempatFd((indk_socket_t)server->fd)) {
        // Tanpa menunggu walau poll bilang siap: koneksinya bisa sudah batal
        // atau diambil tugas lain, dan accept() biasa akan menahan semuanya.
        aturTanpaTunggu((indk_socket_t)server->fd, true);
        c = accept((indk_socket_t)server->fd, NULL, NULL);
        bool belumSiap = c == INDK_INVALID_SOCKET && soketBelumSiap();
        aturTanpaTunggu((indk_socket_t)server->fd, false);
        if (belumSiap && tugasTungguSoket(server->fd, POLLIN, server->batas)) return KOSONG_VAL;
        // Windows dan BSD mewariskan mode soket server ke koneksi barunya.
        if (c != INDK_INVALID_SOCKET) aturTanpaTunggu(c, false);
    }
    if (c == INDK_INVALID_SOCKET) {
        nativeRaiseKelas(vm.galatOS, "soket_terima() gagal menerima koneksi");
        return KOSONG_VAL;
    }
    return OBJ_VAL(newSocket((long long)c));
}

// Benar jika galat soket terakhir adalah batas waktu terlampaui, bukan
// kegagalan sungguhan. Dipisah karena pesan untuk pengguna berbeda: klien
// lambat bukan soket rusak.
static bool soketBatasWaktuTerlampaui(void) {
#ifdef _WIN32
    return WSAGetLastError() == WSAETIMEDOUT;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK;
#endif
}

// soket_batas_waktu(soket, detik) -> kosong.
// Mengatur batas waktu baca DAN tulis untuk satu soket. detik = 0 berarti
// tanpa batas (perilaku bawaan, sama seperti sebelum builtin ini ada).
Value nativeFnSoketBatasWaktu(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "soket_batas_waktu() memerlukan 2 argumen (soket, detik)");
        return KOSONG_VAL;
    }
    if (!IS_SOCKET(args[0]) || !IS_NUMBER(args[1])) {
        nativeRaise("soket_batas_waktu() memerlukan (soket, angka)");
        return KOSONG_VAL;
    }
    double detik = AS_NUMBER(args[1]);
    if (detik < 0) {
        nativeRaise("soket_batas_waktu() tidak menerima detik negatif");
        return KOSONG_VAL;
    }
    ObjSocket* sock = AS_SOCKET(args[0]);
    if (!sock->isOpen) {
        nativeRaise("soket_batas_waktu() pada soket yang sudah tertutup");
        return KOSONG_VAL;
    }

    // Winsock memakai DWORD milidetik untuk opsi yang pada POSIX bertipe
    // struct timeval; bukan sekadar beda tipe, beda satuan.
#ifdef _WIN32
    DWORD nilai = (DWORD)(detik * 1000.0);
    const char* p = (const char*)&nilai;
    int n = (int)sizeof(nilai);
#else
    struct timeval nilai;
    nilai.tv_sec = (time_t)detik;
    nilai.tv_usec = (suseconds_t)((detik - (double)nilai.tv_sec) * 1000000.0);
    const char* p = (const char*)&nilai;
    socklen_t n = (socklen_t)sizeof(nilai);
#endif
    if (setsockopt((indk_socket_t)sock->fd, SOL_SOCKET, SO_RCVTIMEO, p, n) != 0 ||
        setsockopt((indk_socket_t)sock->fd, SOL_SOCKET, SO_SNDTIMEO, p, n) != 0) {
        nativeRaiseKelas(vm.galatOS, "soket_batas_waktu() gagal mengatur batas waktu soket");
        return KOSONG_VAL;
    }
    sock->batas = detik;   // dipakai gelung tugas; soketnya tidak menunggu di sana
    return KOSONG_VAL;
}

// soket_baca(klien) -> teks yang diterima (satu recv, maks ~64KB), atau
// string kosong jika koneksi ditutup pihak lain.
Value nativeFnSoketBaca(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "soket_baca() memerlukan 1 argumen (soket klien)");
        return KOSONG_VAL;
    }
    if (!IS_SOCKET(args[0])) {
        nativeRaise("soket_baca() hanya menerima soket");
        return KOSONG_VAL;
    }
    ObjSocket* client = AS_SOCKET(args[0]);
    if (!client->isOpen) {
        nativeRaise("soket_baca() pada soket yang sudah tertutup");
        return KOSONG_VAL;
    }

    if (tugasTitikTunda() == TITIK_BERHENTI) return KOSONG_VAL;
    int cap = 65536;
    char* buffer = ALLOCATE(char, cap);
    int received = bacaSoket(client, buffer, cap - 1);
    if (received < 0) {
        FREE_ARRAY(char, buffer, cap);
        if (received == SOKET_TUNDA) return KOSONG_VAL;
        // Batas waktu BUKAN koneksi tertutup: mengembalikan "" akan membuat
        // baca_permintaan() menganggap permintaan separuh sudah lengkap.
        if (received == SOKET_HABIS) {
            nativeRaise("soket_baca() melewati batas waktu menunggu data");
        } else {
            nativeRaiseKelas(vm.galatOS, "soket_baca() gagal membaca dari soket");
        }
        return KOSONG_VAL;
    }
    buffer[received] = '\0';
    // Disalin seukuran datanya: menyerahkan `buffer` membuat potongan 2 byte
    // menahan 64 KB, dan klien yang menetes menghabiskan memori server.
    ObjString* result = copyString(buffer, received);
    FREE_ARRAY(char, buffer, cap);
    return OBJ_VAL(result);
}

// soket_baca_bita(klien) -> daftar bulat 0..255, atau daftar kosong bila
// koneksi ditutup rapi.
//
// soket_baca() mengembalikan teks, dan itu cukup untuk HTTP yang memang
// berbasis teks. Protokol biner (wire protocol PostgreSQL/MySQL) tidak bisa
// lewat jalur itu: byte >127 akan dibaca sebagai awal urutan UTF-8, dan byte
// yang bukan UTF-8 sah tidak punya representasi teks sama sekali. Jadi
// sediakan jalur byte mentah, dengan konvensi daftar bulat 0..255 yang sudah
// dipakai db_* untuk BLOB dan pustaka/bita.idk -- bukan konvensi baru.
Value nativeFnSoketBacaBita(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "soket_baca_bita() memerlukan 1 argumen (soket klien)");
        return KOSONG_VAL;
    }
    if (!IS_SOCKET(args[0])) {
        nativeRaise("soket_baca_bita() hanya menerima soket");
        return KOSONG_VAL;
    }
    ObjSocket* client = AS_SOCKET(args[0]);
    if (!client->isOpen) {
        nativeRaise("soket_baca_bita() pada soket yang sudah tertutup");
        return KOSONG_VAL;
    }

    if (tugasTitikTunda() == TITIK_BERHENTI) return KOSONG_VAL;
    int cap = 65536;
    char* buffer = ALLOCATE(char, cap);
    int received = bacaSoket(client, buffer, cap);
    if (received < 0) {
        FREE_ARRAY(char, buffer, cap);
        if (received == SOKET_TUNDA) return KOSONG_VAL;
        // Sama seperti soket_baca(): batas waktu bukan koneksi tertutup.
        // Daftar kosong berarti "selesai", jadi jangan pakai untuk galat.
        if (received == SOKET_HABIS) {
            nativeRaise("soket_baca_bita() melewati batas waktu menunggu data");
        } else {
            nativeRaiseKelas(vm.galatOS, "soket_baca_bita() gagal membaca dari soket");
        }
        return KOSONG_VAL;
    }

    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));  // lindungi dari GC selagi daftar diisi
    for (int i = 0; i < received; i++) {
        writeValueArray(&hasil->items, INT_VAL((unsigned char)buffer[i]));
    }
    pop();
    FREE_ARRAY(char, buffer, cap);
    return OBJ_VAL(hasil);
}

// _soket_baca_kepala(soket, maks) -> (kepala, sisa): membaca sampai "\r\n\r\n"
// dan memisahkan kepala HTTP dari byte badan yang ikut terbaca, per BYTE.
// Memisahkan di Indonesiaku dengan teks_cari + irisan bekerja per karakter
// UTF-8, sehingga badan biner (arsip, gambar) yang terbaca dalam potongan
// yang sama dengan kepala bisa rusak di batasnya. Dipakai jaringan.unduh().
//
// kosong bila koneksi ditutup sebelum kepala lengkap; salah bila kepala
// melewati `maks` byte. Batas waktu soket menaikkan galat seperti soket_baca.
Value nativeFnSoketBacaKepala(int argCount, Value* args) {
    if (argCount != 2 || !IS_SOCKET(args[0]) || !IS_INT(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "_soket_baca_kepala() memerlukan (soket, bulat)");
        return KOSONG_VAL;
    }
    ObjSocket* sock = AS_SOCKET(args[0]);
    if (!sock->isOpen) {
        nativeRaise("_soket_baca_kepala() pada soket yang sudah tertutup");
        return KOSONG_VAL;
    }
    int64_t maks = AS_INT(args[1]);
    if (maks < 4 || maks > 1048576) {
        nativeRaiseKelas(vm.galatNilai, "_soket_baca_kepala(): maks harus 4..1048576");
        return KOSONG_VAL;
    }
    if (tugasTitikTunda() == TITIK_BERHENTI) return KOSONG_VAL;
    size_t cap = (size_t)maks + 65536;
    char* buf = NULL;
    size_t len = 0;
    if (vm.tugas != NULL && vm.tugas->buf != NULL) {   // lanjutan sesudah ditunda
        buf = vm.tugas->buf;
        len = vm.tugas->bufLen;
        vm.tugas->buf = NULL;
    } else {
        buf = (char*)malloc(cap);
    }
    if (buf == NULL) {
        nativeRaise("_soket_baca_kepala(): kehabisan memori");
        return KOSONG_VAL;
    }
    for (;;) {
        size_t ruang = cap - len;
        if (ruang > 65536) ruang = 65536;
        int received = bacaSoket(sock, buf + len, (int)ruang);
        if (received == SOKET_TUNDA) {
            vm.tugas->buf = buf;
            vm.tugas->bufLen = len;
            return KOSONG_VAL;
        }
        if (received < 0) {
            free(buf);
            if (received == SOKET_HABIS) {
                nativeRaise("soket_baca() melewati batas waktu menunggu data");
            } else {
                nativeRaiseKelas(vm.galatOS, "soket_baca() gagal membaca dari soket");
            }
            return KOSONG_VAL;
        }
        if (received == 0) {
            free(buf);
            return KOSONG_VAL;
        }
        size_t awal = len >= 3 ? len - 3 : 0;
        len += (size_t)received;
        for (size_t i = awal; i + 4 <= len; i++) {
            if (memcmp(buf + i, "\r\n\r\n", 4) != 0) continue;
            if (i > (size_t)maks) break;
            ObjTuple* hasil = newTuple();
            push(OBJ_VAL(hasil));
            Value kepala = OBJ_VAL(copyString(buf, (int)i));
            push(kepala);
            writeValueArray(&hasil->items, kepala);
            pop();
            Value sisa = OBJ_VAL(copyString(buf + i + 4, (int)(len - i - 4)));
            push(sisa);
            writeValueArray(&hasil->items, sisa);
            pop();
            pop();
            free(buf);
            return OBJ_VAL(hasil);
        }
        if (len >= (size_t)maks) {
            free(buf);
            return BOOL_VAL(false);
        }
    }
}

// soket_tulis(klien, teks | daftar bita) -> jumlah byte terkirim.
//
// Daftar bulat 0..255 dikirim sebagai byte mentah, konvensi yang sama dengan
// db_* untuk BLOB. Tanpa ini protokol biner mustahil: chr(255) di dalam teks
// ter-enkode UTF-8 menjadi DUA byte di kawat, bukan satu.
Value nativeFnSoketTulis(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "soket_tulis() memerlukan 2 argumen (soket, teks atau daftar bita)");
        return NUMBER_VAL(0);
    }
    if (!IS_SOCKET(args[0]) || (!IS_STRING(args[1]) && !IS_LIST(args[1]))) {
        nativeRaise("soket_tulis() memerlukan (soket, teks atau daftar bita)");
        return NUMBER_VAL(0);
    }
    ObjSocket* client = AS_SOCKET(args[0]);
    if (!client->isOpen) {
        nativeRaise("soket_tulis() pada soket yang sudah tertutup");
        return NUMBER_VAL(0);
    }

    if (tugasTitikTunda() == TITIK_BERHENTI) return KOSONG_VAL;

    const char* data;
    int length;
    char* ownedBuffer = NULL;
    if (vm.tugas != NULL && vm.tugas->buf != NULL) {   // lanjutan sesudah ditunda
        data = vm.tugas->buf;
        length = (int)vm.tugas->bufLen;
    } else if (IS_LIST(args[1])) {
        ObjList* bita = AS_LIST(args[1]);
        length = bita->items.count;
        if (length > 0) {
            ownedBuffer = ALLOCATE(char, length);
            for (int i = 0; i < length; i++) {
                Value b = bita->items.values[i];
                if (!IS_INT(b) || AS_INT(b) < 0 || AS_INT(b) > 255) {
                    FREE_ARRAY(char, ownedBuffer, length);
                    // Sebut indeksnya: mencari satu byte salah dalam daftar
                    // panjang tanpa posisi adalah tebak-tebakan.
                    nativeRaise("soket_tulis() elemen bita ke-%d harus bulat 0..255", i);
                    return NUMBER_VAL(0);
                }
                ownedBuffer[i] = (char)(unsigned char)AS_INT(b);
            }
        }
        data = ownedBuffer;
    } else {
        ObjString* text = AS_STRING(args[1]);
        data = text->chars;
        length = text->length;
    }

    if (client->tls != NULL) {
        int rc = indkTlsTulis(client->tls, data, (size_t)length);
        if (ownedBuffer != NULL) FREE_ARRAY(char, ownedBuffer, length);
        if (rc < 0) {
            nativeRaise(rc == -2 ? "soket_tulis() melewati batas waktu mengirim data"
                                 : "soket_tulis() gagal mengirim data");
            return NUMBER_VAL(0);
        }
        return NUMBER_VAL((double)rc);
    }
    int total = 0;
    if (tugasBisaTunda()) {
        ObjTugas* tugas = vm.tugas;
        while (tugas->terkirim < (size_t)length) {
            bool belumSiap;
            int sent = kirimTanpaTunggu((indk_socket_t)client->fd, data + tugas->terkirim,
                                        length - (int)tugas->terkirim, &belumSiap);
            if (sent > 0) {
                tugas->terkirim += (size_t)sent;
                tugasAdaKemajuan();
                continue;
            }
            bool habis = false;
            if (sent < 0 && belumSiap) {
                // Tugas lain bisa mengubah daftarnya selagi yang ini menunggu,
                // jadi yang dikirim adalah salinannya.
                if (ownedBuffer != NULL) {
                    tugas->buf = (char*)malloc((size_t)length);
                    if (tugas->buf != NULL) memcpy(tugas->buf, ownedBuffer, (size_t)length);
                    tugas->bufLen = (size_t)length;
                    FREE_ARRAY(char, ownedBuffer, length);
                    if (tugas->buf == NULL) {
                        nativeRaise("soket_tulis(): kehabisan memori");
                        return NUMBER_VAL(0);
                    }
                }
                if (tugasTungguSoket(client->fd, POLLOUT, client->batas)) return KOSONG_VAL;
                habis = true;
            } else if (ownedBuffer != NULL) {
                FREE_ARRAY(char, ownedBuffer, length);
            }
            if (habis) {
                nativeRaise("soket_tulis() melewati batas waktu mengirim data");
            } else {
                nativeRaiseKelas(vm.galatOS, "soket_tulis() gagal mengirim data");
            }
            return NUMBER_VAL((double)tugas->terkirim);
        }
        total = length;
    }
    while (total < length) {
        int sent = (int)send((indk_socket_t)client->fd,
                             data + total, length - total, 0);
        if (sent <= 0) {
            // Bebaskan SEKALI di satu tempat sebelum keluar: menyebar
            // FREE_ARRAY ke tiap cabang galat adalah cara klasik melewatkan satu.
            if (ownedBuffer != NULL) FREE_ARRAY(char, ownedBuffer, length);
            if (sent < 0 && soketBatasWaktuTerlampaui()) {
                nativeRaise("soket_tulis() melewati batas waktu mengirim data");
            } else {
                nativeRaiseKelas(vm.galatOS, "soket_tulis() gagal mengirim data");
            }
            return NUMBER_VAL(total);
        }
        total += sent;
    }
    if (ownedBuffer != NULL) FREE_ARRAY(char, ownedBuffer, length);
    return NUMBER_VAL((double)total);
}

// soket_alamat_peer(soket) -> alamat IP ujung lain sebagai teks.
//
// accept() di soket_terima() membuang alamat peer (dipanggil dengan NULL),
// jadi tanpa fungsi ini kode Indonesiaku tidak punya cara mengetahui siapa
// yang menghubunginya. Itu memblokir trusted-proxy: header X-Forwarded-For
// hanya boleh dipercaya bila koneksinya MEMANG datang dari proxy yang
// dikenal, dan tanpa alamat peer hal itu tidak dapat diperiksa.
Value nativeFnSoketAlamatPeer(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "soket_alamat_peer() memerlukan 1 argumen (soket)");
        return KOSONG_VAL;
    }
    if (!IS_SOCKET(args[0])) {
        nativeRaise("soket_alamat_peer() hanya menerima soket");
        return KOSONG_VAL;
    }
    ObjSocket* sock = AS_SOCKET(args[0]);
    if (!sock->isOpen) {
        nativeRaise("soket_alamat_peer() pada soket yang sudah tertutup");
        return KOSONG_VAL;
    }

    // storage, bukan sockaddr_in: IPv6 tidak muat di sockaddr_in dan akan
    // terpotong diam-diam.
    struct sockaddr_storage addr;
    socklen_t len = sizeof(addr);
    if (getpeername((indk_socket_t)sock->fd, (struct sockaddr*)&addr, &len) != 0) {
        nativeRaiseKelas(vm.galatOS, "soket_alamat_peer() gagal membaca alamat");
        return KOSONG_VAL;
    }

    char buf[INET6_ADDRSTRLEN];
    buf[0] = '\0';
    if (addr.ss_family == AF_INET) {
        struct sockaddr_in* v4 = (struct sockaddr_in*)&addr;
        if (inet_ntop(AF_INET, &v4->sin_addr, buf, sizeof(buf)) == NULL) {
            nativeRaiseKelas(vm.galatOS, "soket_alamat_peer() gagal mengurai alamat IPv4");
            return KOSONG_VAL;
        }
    } else if (addr.ss_family == AF_INET6) {
        struct sockaddr_in6* v6 = (struct sockaddr_in6*)&addr;
        if (inet_ntop(AF_INET6, &v6->sin6_addr, buf, sizeof(buf)) == NULL) {
            nativeRaiseKelas(vm.galatOS, "soket_alamat_peer() gagal mengurai alamat IPv6");
            return KOSONG_VAL;
        }
    } else {
        nativeRaise("soket_alamat_peer() keluarga alamat tidak dikenal");
        return KOSONG_VAL;
    }

    return OBJ_VAL(copyString(buf, (int)strlen(buf)));
}

// soket_tutup(soket) -> tutup soket (server atau klien).
Value nativeFnSoketTutup(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "soket_tutup() memerlukan 1 argumen (soket)");
        return KOSONG_VAL;
    }
    if (!IS_SOCKET(args[0])) {
        nativeRaise("soket_tutup() hanya menerima soket");
        return KOSONG_VAL;
    }
    ObjSocket* sock = AS_SOCKET(args[0]);
    // Sesi TLS dibereskan lebih dulu supaya close_notify terkirim selagi fd
    // masih hidup; sesudah itu baru soketnya ditutup.
    if (sock->tls != NULL) {
        indkTlsTutup(sock->tls);
        sock->tls = NULL;
    }
    if (sock->isOpen) {
        tugasSoketDitutup(sock->fd);
        INDK_CLOSESOCKET((indk_socket_t)sock->fd);
        sock->isOpen = false;
    }
    return KOSONG_VAL;
}

// ============================================================================
// AGREGASI & KOLEKSI
// ============================================================================
//
// Semua fungsi di bawah menerima tiga iterable dasar (daftar, rentang, teks)
// lewat iterCount()/iterAt(), meniru pola nativeFnEnumerasi.
//
// GC-SAFETY: iterAt() mengalokasi untuk elemen teks dan writeValueArray dapat
// menumbuhkan array; daftar hasil WAJIB berada di stack VM selama seluruh
// loop pengisian. peta()/saring() memanggil balik ke VM lewat callFromNative,
// yang bisa memicu GC kapan saja.

// Jumlah elemen iterable; -1 bila tipenya tidak iterable.
static int iterCount(Value v) {
    if (sequenceItems(v) != NULL) return sequenceItems(v)->count;
    if (IS_SET(v)) return AS_SET(v)->keys.count;
    if (IS_STRING(v)) return AS_STRING(v)->charCount;
    if (IS_RANGE(v)) return (int)rangeLength(AS_RANGE(v));
    return -1;
}

// Fase 5: a generator or custom iterator has no length and no index, so the
// index-based natives below cannot walk it. Drain it into a plain daftar once
// and let every existing consumer work unchanged.
//
// Returns true when *v was replaced by a materialized list (or left alone),
// false when draining raised -- the error is already pending.
//
// GC-SAFETY: callers MUST pass a rooted slot (&args[n] lives on the VM stack
// and is marked). Writing the new list anywhere else leaves it collectable the
// moment the caller allocates again. The list being filled is also kept on the
// VM stack, because resuming the generator runs arbitrary user code.
static bool materializeLazy(Value* v) {
    bool isGen = IS_GENERATOR(*v);
    bool isLazyInstance = IS_INSTANCE(*v) && instanceHasMagic(*v, MAGIC_BERIKUTNYA);
    if (!isGen && !isLazyInstance) return true;

    ObjList* out = newList();
    push(OBJ_VAL(out));                  // root while filling

    Value source = *v;
    for (;;) {
        Value item;
        if (isGen) {
            int step = resumeGenerator(AS_GENERATOR(source), &item);
            if (step < 0) { pop(); return false; }
            if (step == 0) break;
        } else {
            int found = instanceNextFor(source, &item);
            if (found < 0) {
                pop();
                nativeRaiseKelas(vm.galatTipe, "Objek kehilangan metode _berikutnya_().");
                return false;
            }
            if (found == 0) {
                // HentiIterasi means "done"; anything else propagates.
                if (vm.nativeErrorPending &&
                    valueIsInstanceOf(vm.nativeErrorValue, OBJ_VAL(vm.hentiIterasi))) {
                    vm.nativeErrorPending = false;
                    vm.nativeErrorValue = KOSONG_VAL;
                    break;
                }
                pop();
                return false;
            }
        }
        push(item);                      // root the element across the write
        writeValueArray(&out->items, item);
        pop();
    }
    pop();
    *v = OBJ_VAL(out);
    return true;
}

// Elemen ke-i. Untuk teks ini MENGALOKASI sebuah ObjString baru.
static Value iterAt(Value v, int i) {
    if (sequenceItems(v) != NULL) return sequenceItems(v)->values[i];
    if (IS_SET(v)) return AS_SET(v)->keys.values[i];
    if (IS_RANGE(v)) return rangeElement(AS_RANGE(v), i);
    ObjString* teks = AS_STRING(v);
    int offset = utf8ByteOffset(teks, i);
    return OBJ_VAL(copyString(teks->chars + offset, utf8CharBytes(teks, offset)));
}

// tupel() / tupel(urutan) - tupel baru dari daftar, tupel, teks, rentang, atau
// kamus (kuncinya), seperti tuple() di Python.
Value nativeFnTupel(int argCount, Value* args) {
    if (argCount > 1) {
        nativeRaiseKelas(vm.galatTipe, "tupel() memerlukan 0 atau 1 argumen, bukan %d", argCount);
        return KOSONG_VAL;
    }
    if (argCount == 0) return OBJ_VAL(newTuple());
    Value src = args[0];
    if (IS_TUPLE(src)) return src;   // immutable, so sharing it is safe (Python does too)

    // Fase 5: cairkan dulu (slot argumen tetap di-root oleh stack VM).
    if (!materializeLazy(&args[0])) return KOSONG_VAL;
    src = args[0];
    int count = IS_DICT(src) ? dictLength(AS_DICT(src)) : iterCount(src);
    if (count < 0) {
        nativeRaiseKelas(vm.galatTipe,
                         "tupel() hanya menerima daftar, tupel, teks, rentang, atau kamus");
        return KOSONG_VAL;
    }
    // GC: the tupel and each element stay rooted while the array grows --
    // iterAt allocates a fresh string per character for teks.
    ObjTuple* tuple = newTuple();
    push(OBJ_VAL(tuple));
    for (int i = 0; i < count; i++) {
        Value element = IS_DICT(src) ? dictKeyAt(AS_DICT(src), i) : iterAt(src, i);
        push(element);
        writeValueArray(&tuple->items, element);
        pop();
    }
    pop();
    return OBJ_VAL(tuple);
}

// himpunan() / himpunan(urutan) - koleksi anggota unik (K17: satu-satunya cara
// membuat himpunan; tidak ada literal {1, 2}). Seperti set() di Python.
Value nativeFnHimpunan(int argCount, Value* args) {
    if (argCount > 1) {
        nativeRaiseKelas(vm.galatTipe, "himpunan() memerlukan 0 atau 1 argumen, bukan %d", argCount);
        return KOSONG_VAL;
    }
    if (argCount == 0) return OBJ_VAL(newSet());

    // Fase 5: cairkan dulu (slot argumen tetap di-root oleh stack VM).
    if (!materializeLazy(&args[0])) return KOSONG_VAL;
    Value src = args[0];
    ObjSet* set = newSet();
    int count = IS_DICT(src) ? dictLength(AS_DICT(src)) : iterCount(src);
    if (count < 0) {
        nativeRaiseKelas(vm.galatTipe,
                         "himpunan() hanya menerima daftar, tupel, himpunan, teks, rentang, atau kamus");
        return KOSONG_VAL;
    }
    // GC: the himpunan and each member stay rooted while the table grows --
    // iterAt allocates a fresh string per character for teks.
    push(OBJ_VAL(set));
    for (int i = 0; i < count; i++) {
        Value member = IS_DICT(src) ? dictKeyAt(AS_DICT(src), i) : iterAt(src, i);
        push(member);
        bool added = setAdd(set, member);
        pop();
        if (!added) {
            pop();
            nativeRaiseKelas(vm.galatTipe, "Anggota himpunan harus nilai yang dapat di-hash.");
            return KOSONG_VAL;
        }
    }
    pop();
    return OBJ_VAL(set);
}

// s.hapus(x) - buang anggota x; GalatKunci bila x bukan anggota (Python's
// set.remove raises KeyError; 'buang' is a keyword, so the method is 'hapus').
Value nativeFnHimpunanHapus(int argCount, Value* args) {
    if (argCount != 2 || !IS_SET(args[0])) {
        nativeRaise("hapus() pada himpunan memerlukan 1 argumen (anggota)");
        return KOSONG_VAL;
    }
    if (rejectFrozenSet(args[0])) return KOSONG_VAL;
    if (!dictDelete(setAsDict(AS_SET(args[0])), args[1])) {
        nativeRaiseKelas(vm.galatKunci, "Nilai itu bukan anggota himpunan.");
    }
    return KOSONG_VAL;
}

// jumlah(d[, awal]) - seperti sum(); hanya angka.
Value nativeFnJumlah(int argCount, Value* args) {
    if (argCount < 1 || argCount > 2) {
        nativeRaiseKelas(vm.galatTipe, "jumlah() memerlukan 1 atau 2 argumen");
        return NUMBER_VAL(0);
    }
    // Fase 5: generator/iterator kustom dicairkan dulu jadi daftar.
    if (!materializeLazy(&args[0])) return KOSONG_VAL;
    int count = iterCount(args[0]);
    if (count < 0) {
        nativeRaiseKelas(vm.galatTipe, "jumlah() hanya menerima daftar, rentang, atau teks");
        return NUMBER_VAL(0);
    }
    if (argCount == 2 && !IS_NUMBER(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "jumlah() nilai awal harus angka");
        return NUMBER_VAL(0);
    }

    // sum() of bulat stays bulat (and raises GalatLuapan instead of silently
    // losing precision); one desimal turns the whole total into a desimal.
    int64_t totalBulat = 0;
    double total = 0;
    bool semuaBulat = true;
    if (argCount == 2) {
        if (IS_INT(args[1])) totalBulat = AS_INT(args[1]);
        else { semuaBulat = false; total = AS_NUMBER(args[1]); }
    }
    for (int i = 0; i < count; i++) {
        Value item = iterAt(args[0], i);
        if (!IS_NUMBER(item)) {
            nativeRaiseKelas(vm.galatTipe, "jumlah() hanya menerima angka");
            return NUMBER_VAL(0);
        }
        if (semuaBulat && IS_INT(item)) {
            int64_t baru;
            if (intAddOverflow(totalBulat, AS_INT(item), &baru)) {
                nativeRaiseKelas(vm.galatLuapan, "jumlah() melebihi jangkauan bilangan bulat");
                return NUMBER_VAL(0);
            }
            totalBulat = baru;
        } else {
            if (semuaBulat) { total = (double)totalBulat; semuaBulat = false; }
            total += AS_NUMBER(item);
        }
    }
    return semuaBulat ? INT_VAL(totalBulat) : NUMBER_VAL(total);
}

// semua(d) - seperti all(); daftar kosong -> benar.
Value nativeFnSemua(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "semua() memerlukan 1 argumen");
        return BOOL_VAL(false);
    }
    // Fase 5: generator/iterator kustom dicairkan dulu jadi daftar.
    if (!materializeLazy(&args[0])) return KOSONG_VAL;
    int count = iterCount(args[0]);
    if (count < 0) {
        nativeRaiseKelas(vm.galatTipe, "semua() hanya menerima daftar, rentang, atau teks");
        return BOOL_VAL(false);
    }
    for (int i = 0; i < count; i++) {
        if (isFalsey(iterAt(args[0], i))) return BOOL_VAL(false);
    }
    return BOOL_VAL(true);
}

// ada_yang(d) - seperti any(); daftar kosong -> salah.
Value nativeFnAdaYang(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "ada_yang() memerlukan 1 argumen");
        return BOOL_VAL(false);
    }
    // Fase 5: generator/iterator kustom dicairkan dulu jadi daftar.
    if (!materializeLazy(&args[0])) return KOSONG_VAL;
    int count = iterCount(args[0]);
    if (count < 0) {
        nativeRaiseKelas(vm.galatTipe, "ada_yang() hanya menerima daftar, rentang, atau teks");
        return BOOL_VAL(false);
    }
    for (int i = 0; i < count; i++) {
        if (!isFalsey(iterAt(args[0], i))) return BOOL_VAL(true);
    }
    return BOOL_VAL(false);
}

// qsort tidak punya parameter konteks di C11; arah urutan dititipkan di sini.
// Aman karena VM ini single-threaded dan tidak ada alokasi (apalagi callback)
// selama qsort berjalan.
static bool terurutMenurun = false;

static int bandingNilai(const void* a, const void* b) {
    const Value* x = (const Value*)a;
    const Value* y = (const Value*)b;
    int cmp;
    if (IS_NUMBER(*x)) {
        // numberCompare keeps int64 exact when both sides are bulat.
        numberCompare(*x, *y, &cmp);
    } else {
        cmp = strcmp(AS_CSTRING(*x), AS_CSTRING(*y));
        if (cmp < 0) cmp = -1; else if (cmp > 0) cmp = 1;
    }
    return terurutMenurun ? -cmp : cmp;
}

// Stable insertion sort driven by _kurang_dari_. Returns false when a
// comparison raised (its error is already pending). `hasil` stays on the VM
// stack so a GC triggered by the comparison cannot free it; values[] is re-read
// every step because that comparison may have grown the list.
static bool sortInstances(ObjList* hasil, int count, bool menurun) {
    for (int i = 1; i < count; i++) {
        // Hold the element being placed on the stack: it is briefly the only
        // reference to it while the slots below shift up.
        push(hasil->items.values[i]);
        int j = i - 1;
        while (j >= 0) {
            bool less;
            // Ascending: move values[j] up while the held element is smaller.
            // Descending: the same test with the operands swapped, so equal
            // elements never move -- that is what keeps the sort stable.
            Value a = menurun ? hasil->items.values[j] : vm.konteks.stackTop[-1];
            Value b = menurun ? vm.konteks.stackTop[-1] : hasil->items.values[j];
            int found = instanceLessFor(a, b, &less);
            if (found == 0) { pop(); return false; }           // raised
            if (found < 0) {
                pop();
                nativeRaiseKelas(vm.galatTipe,
                                 "terurut() tidak dapat membandingkan objek tanpa "
                                 "metode _kurang_dari_");
                return false;
            }
            if (!less) break;
            if (j + 1 < hasil->items.count) {
                hasil->items.values[j + 1] = hasil->items.values[j];
            }
            j--;
        }
        Value item = pop();
        if (j + 1 < hasil->items.count) hasil->items.values[j + 1] = item;
    }
    return true;
}

// terurut(d[, menurun]) - seperti sorted(); selalu daftar BARU.
Value nativeFnTerurut(int argCount, Value* args) {
    if (argCount < 1 || argCount > 2) {
        nativeRaiseKelas(vm.galatTipe, "terurut() memerlukan 1 atau 2 argumen");
        return KOSONG_VAL;
    }
    // Fase 5: generator/iterator kustom dicairkan dulu jadi daftar.
    if (!materializeLazy(&args[0])) return KOSONG_VAL;
    int count = iterCount(args[0]);
    if (count < 0) {
        nativeRaiseKelas(vm.galatTipe, "terurut() hanya menerima daftar, rentang, atau teks");
        return KOSONG_VAL;
    }

    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));   // GC: tetap reachable selama diisi
    bool pakaiAngka = false;
    bool pakaiObjek = false;
    for (int i = 0; i < count; i++) {
        Value item = iterAt(args[0], i);
        if (i == 0) {
            pakaiObjek = IS_INSTANCE(item);
            pakaiAngka = IS_NUMBER(item);
            if (!pakaiObjek && !pakaiAngka && !IS_STRING(item)) {
                pop();
                nativeRaiseKelas(vm.galatTipe,
                                 "terurut() hanya menerima angka, teks, atau objek "
                                 "dengan _kurang_dari_");
                return KOSONG_VAL;
            }
        } else if (IS_INSTANCE(item) != pakaiObjek) {
            pop();
            nativeRaiseKelas(vm.galatTipe,
                             "terurut() tidak dapat membandingkan objek dengan "
                             "angka atau teks");
            return KOSONG_VAL;
        } else if (!pakaiObjek && (IS_NUMBER(item) != pakaiAngka ||
                                   (!pakaiAngka && !IS_STRING(item)))) {
            pop();
            // Pesan lama dipertahankan: golden galat/terurut_campur menegaskannya.
            nativeRaiseKelas(vm.galatTipe,
                             "terurut() tidak dapat membandingkan angka dengan teks");
            return KOSONG_VAL;
        }
        push(item);                                   // GC: item teks baru
        writeValueArray(&hasil->items, item);
        pop();
    }
    bool menurun = argCount == 2 && !isFalsey(args[1]);
    if (pakaiObjek) {
        // _kurang_dari_ runs Indonesiaku code, so qsort is unusable here: it
        // cannot stop at the first raised error, and a comparison that appends
        // to the list would realloc the array under qsort's feet. Insertion
        // sort stops on error, re-reads values[] every step, and is stable.
        // ponytail: O(n^2) on purpose -- correct in the face of re-entrant user
        // code beats fast. For tens of thousands of objects, move to a merge
        // sort over a copy (still stable, still realloc-safe), not back to qsort.
        if (!sortInstances(hasil, count, menurun)) {
            pop();
            return KOSONG_VAL;     // the comparison raised; error already pending
        }
    } else {
        terurutMenurun = menurun;
        if (count > 1) {
            qsort(hasil->items.values, (size_t)count, sizeof(Value), bandingNilai);
        }
    }
    pop();
    return OBJ_VAL(hasil);
}

// terbalik(d) - seperti reversed(), tetapi mengembalikan daftar baru.
Value nativeFnTerbalik(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "terbalik() memerlukan 1 argumen");
        return KOSONG_VAL;
    }
    // Fase 5: generator/iterator kustom dicairkan dulu jadi daftar.
    if (!materializeLazy(&args[0])) return KOSONG_VAL;
    int count = iterCount(args[0]);
    if (count < 0) {
        nativeRaiseKelas(vm.galatTipe, "terbalik() hanya menerima daftar, rentang, atau teks");
        return KOSONG_VAL;
    }
    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));
    for (int i = count - 1; i >= 0; i--) {
        Value item = iterAt(args[0], i);
        push(item);
        writeValueArray(&hasil->items, item);
        pop();
    }
    pop();
    return OBJ_VAL(hasil);
}

// pasangkan(a, b, ...) - seperti zip(); panjang = iterable terpendek.
Value nativeFnPasangkan(int argCount, Value* args) {
    if (argCount < 2) {
        nativeRaiseKelas(vm.galatTipe, "pasangkan() memerlukan minimal 2 argumen");
        return KOSONG_VAL;
    }
    int shortest = -1;
    for (int a = 0; a < argCount; a++) {
        int count = iterCount(args[a]);
        if (count < 0) {
            nativeRaiseKelas(vm.galatTipe, "pasangkan() hanya menerima daftar, rentang, atau teks");
            return KOSONG_VAL;
        }
        if (shortest < 0 || count < shortest) shortest = count;
    }

    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));
    for (int i = 0; i < shortest; i++) {
        ObjList* pasangan = newList();
        push(OBJ_VAL(pasangan));
        for (int a = 0; a < argCount; a++) {
            Value item = iterAt(args[a], i);
            push(item);
            writeValueArray(&pasangan->items, item);
            pop();
        }
        writeValueArray(&hasil->items, OBJ_VAL(pasangan));
        pop();
    }
    pop();
    return OBJ_VAL(hasil);
}

// peta(f, d) - seperti map(), tetapi eager: hasilnya daftar.
Value nativeFnPeta(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "peta() memerlukan 2 argumen (fungsi, iterable)");
        return KOSONG_VAL;
    }
    // Fase 5: generator/iterator kustom dicairkan dulu jadi daftar.
    if (!materializeLazy(&args[1])) return KOSONG_VAL;
    int count = iterCount(args[1]);
    if (count < 0) {
        nativeRaiseKelas(vm.galatTipe, "peta() argumen kedua harus daftar, rentang, atau teks");
        return KOSONG_VAL;
    }
    Value fungsi = args[0];
    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));   // GC: harus di stack selama SELURUH loop callback
    for (int i = 0; i < count; i++) {
        push(fungsi);
        push(iterAt(args[1], i));
        Value nilai;
        if (!callFromNative(1, &nilai)) {
            pop();   // hasil
            return KOSONG_VAL;
        }
        push(nilai);
        writeValueArray(&hasil->items, nilai);
        pop();
    }
    pop();
    return OBJ_VAL(hasil);
}

// saring(f, d) - seperti filter(), tetapi eager: hasilnya daftar.
Value nativeFnSaring(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "saring() memerlukan 2 argumen (fungsi, iterable)");
        return KOSONG_VAL;
    }
    // Fase 5: generator/iterator kustom dicairkan dulu jadi daftar.
    if (!materializeLazy(&args[1])) return KOSONG_VAL;
    int count = iterCount(args[1]);
    if (count < 0) {
        nativeRaiseKelas(vm.galatTipe, "saring() argumen kedua harus daftar, rentang, atau teks");
        return KOSONG_VAL;
    }
    Value fungsi = args[0];
    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));
    for (int i = 0; i < count; i++) {
        Value item = iterAt(args[1], i);
        push(item);          // GC: item teks baru harus selamat dari callback
        push(fungsi);
        push(item);
        Value keputusan;
        if (!callFromNative(1, &keputusan)) {
            pop();   // item
            pop();   // hasil
            return KOSONG_VAL;
        }
        if (!isFalsey(keputusan)) {
            writeValueArray(&hasil->items, item);
        }
        pop();       // item
    }
    pop();
    return OBJ_VAL(hasil);
}

// cetak(...) — K12: a normal function, not a statement.
// Positional arguments are printed separated by `pisah` (default " ") and
// followed by `akhir` (default "\n"). Keyword names arrive via
// vm.nativeArgNames; callValue only populates it for this native.
Value nativeFnCetak(int argCount, Value* args) {
    const char* pisah = " ";
    int pisahLen = 1;
    const char* akhir = "\n";
    int akhirLen = 1;

    int namedCount = vm.nativeArgNames == NULL
                         ? 0 : vm.nativeArgNames->items.count;
    int positional = argCount - namedCount;

    for (int i = 0; i < namedCount; i++) {
        ObjString* name = AS_STRING(vm.nativeArgNames->items.values[i]);
        Value value = args[positional + i];
        bool isPisah = strcmp(name->chars, "pisah") == 0;
        bool isAkhir = strcmp(name->chars, "akhir") == 0;
        if (!isPisah && !isAkhir) {
            nativeRaise("cetak() tidak punya parameter bernama '%s'", name->chars);
            return KOSONG_VAL;
        }
        if (!IS_STRING(value)) {
            nativeRaise("cetak(): '%s' harus teks", name->chars);
            return KOSONG_VAL;
        }
        if (isPisah) {
            pisah = AS_CSTRING(value);
            pisahLen = AS_STRING(value)->length;
        } else {
            akhir = AS_CSTRING(value);
            akhirLen = AS_STRING(value)->length;
        }
    }

    // Format then write each argument in turn, like Python's print: when a
    // _teks_ raises, the arguments before it have already been printed.
    TextBuf buf;
    initTextBuf(&buf);
    for (int i = 0; i < positional; i++) {
        buf.length = 0;
        if (!formatValue(&buf, args[i], false, true)) {
            freeTextBuf(&buf);
            return KOSONG_VAL;
        }
        if (buf.length > 0) fwrite(buf.chars, 1, (size_t)buf.length, stdout);
        if (i < positional - 1) fwrite(pisah, 1, (size_t)pisahLen, stdout);
    }
    freeTextBuf(&buf);
    fwrite(akhir, 1, (size_t)akhirLen, stdout);
    return KOSONG_VAL;
}

// === Sisa Fase 2 ============================================================

// hash(x) - bulat hash, exposing the dict-key rule to the language.
Value nativeFnHash(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "hash() memerlukan 1 argumen, bukan %d", argCount);
        return KOSONG_VAL;
    }
    uint32_t h;
    if (!hashValue(args[0], &h)) {
        nativeRaiseKelas(vm.galatTipe, "Nilai itu tidak dapat di-hash.");
        return KOSONG_VAL;
    }
    return INT_VAL((int64_t)h);
}

// turunan_dari(kelas, induk) - issubclass; a class is its own subclass.
Value nativeFnTurunanDari(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaiseKelas(vm.galatTipe, "turunan_dari() memerlukan 2 argumen, bukan %d", argCount);
        return BOOL_VAL(false);
    }
    if (!IS_CLASS(args[0]) || !IS_CLASS(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "turunan_dari() hanya menerima kelas.");
        return BOOL_VAL(false);
    }
    for (AncestorIter it = ancestors(AS_CLASS(args[0])); ancestorNext(&it); ) {
        if (it.klass == AS_CLASS(args[1])) return BOOL_VAL(true);
    }
    return BOOL_VAL(false);
}

// ke_desimal(x) - float(). Needed since K2 made ke_angka("3") a bulat.
Value nativeFnKeDesimal(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "ke_desimal() memerlukan 1 argumen, bukan %d", argCount);
        return NUMBER_VAL(0);
    }
    Value v = args[0];
    if (IS_INT(v)) return NUMBER_VAL((double)AS_INT(v));
    if (IS_NUMBER(v)) return NUMBER_VAL(AS_NUMBER(v));
    if (IS_BOOL(v)) return NUMBER_VAL(AS_BOOL(v) ? 1.0 : 0.0);
    if (!IS_STRING(v)) {
        nativeRaiseKelas(vm.galatTipe, "ke_desimal() hanya menerima angka, logika, atau teks.");
        return NUMBER_VAL(0);
    }
    ObjString* teks = AS_STRING(v);
    char* end = NULL;
    errno = 0;
    double d = strtod(teks->chars, &end);
    // Skip trailing spaces so " 3.5 " works like Python's float().
    while (end != NULL && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) end++;
    if (end == teks->chars || *end != '\0') {
        nativeRaiseKelas(vm.galatNilai, "ke_desimal() gagal: '%s' bukan angka valid", teks->chars);
        return NUMBER_VAL(0);
    }
    if (errno == ERANGE) {
        nativeRaiseKelas(vm.galatLuapan, "ke_desimal() melebihi jangkauan desimal");
        return NUMBER_VAL(0);
    }
    return NUMBER_VAL(d);
}

// daftar() / daftar(urutan) - list(). Always a fresh copy, even from a daftar.
Value nativeFnDaftar(int argCount, Value* args) {
    if (argCount > 1) {
        nativeRaiseKelas(vm.galatTipe, "daftar() memerlukan 0 atau 1 argumen, bukan %d", argCount);
        return KOSONG_VAL;
    }
    if (argCount == 0) return OBJ_VAL(newList());

    // Fase 5: cairkan generator/iterator kustom SEBELUM mengalokasi hasil,
    // dan simpan hasilnya di slot argumen yang sudah di-root oleh stack VM.
    if (!materializeLazy(&args[0])) return KOSONG_VAL;
    Value src = args[0];
    ObjList* list = newList();
    int count = IS_DICT(src) ? dictLength(AS_DICT(src)) : iterCount(src);
    if (count < 0) {
        nativeRaiseKelas(vm.galatTipe,
                         "daftar() hanya menerima daftar, tupel, himpunan, teks, rentang, atau kamus");
        return KOSONG_VAL;
    }
    // GC: iterAt allocates a fresh string per character, so the new daftar and
    // each element must stay rooted while the array grows.
    push(OBJ_VAL(list));
    if (IS_STRING(src)) {
        // Linear walk over the bytes: iterAt() would call utf8ByteOffset()
        // per character, which is O(n) for non-ASCII text and made daftar()
        // of a 120K-character string take seconds. `src` stays rooted in
        // args[0]; re-read its chars after each allocation anyway.
        ObjString* teks = AS_STRING(src);
        int offset = 0;
        while (offset < teks->length) {
            int bytes = utf8CharBytes(teks, offset);
            Value element = OBJ_VAL(copyString(teks->chars + offset, bytes));
            push(element);
            writeValueArray(&list->items, element);
            pop();
            offset += bytes;
        }
        pop();
        return OBJ_VAL(list);
    }
    for (int i = 0; i < count; i++) {
        Value element = IS_DICT(src) ? dictKeyAt(AS_DICT(src), i) : iterAt(src, i);
        push(element);
        writeValueArray(&list->items, element);
        pop();
    }
    pop();
    return OBJ_VAL(list);
}

// himpunan_beku() / himpunan_beku(urutan) - a hashable himpunan.
Value nativeFnHimpunanBeku(int argCount, Value* args) {
    if (argCount > 1) {
        nativeRaiseKelas(vm.galatTipe, "himpunan_beku() memerlukan 0 atau 1 argumen, bukan %d", argCount);
        return KOSONG_VAL;
    }
    if (argCount == 0) {
        ObjSet* kosong = newSet();
        kosong->frozen = true;
        return OBJ_VAL(kosong);
    }

    // Fase 5: cairkan dulu (slot argumen tetap di-root oleh stack VM).
    if (!materializeLazy(&args[0])) return KOSONG_VAL;
    Value src = args[0];
    ObjSet* set = newSet();
    int count = IS_DICT(src) ? dictLength(AS_DICT(src)) : iterCount(src);
    if (count < 0) {
        nativeRaiseKelas(vm.galatTipe,
                         "himpunan_beku() hanya menerima daftar, tupel, himpunan, teks, rentang, atau kamus");
        return KOSONG_VAL;
    }
    push(OBJ_VAL(set));
    for (int i = 0; i < count; i++) {
        Value member = IS_DICT(src) ? dictKeyAt(AS_DICT(src), i) : iterAt(src, i);
        push(member);
        bool added = setAdd(set, member);
        pop();
        if (!added) {
            pop();
            nativeRaiseKelas(vm.galatTipe, "Anggota himpunan harus nilai yang dapat di-hash.");
            return KOSONG_VAL;
        }
    }
    pop();
    // Freeze only after filling: setAdd refuses a frozen himpunan.
    set->frozen = true;
    return OBJ_VAL(set);
}

// iter(urutan) - an explicit cursor, pairing with lanjutkan().
Value nativeFnIter(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "iter() memerlukan 1 argumen, bukan %d", argCount);
        return KOSONG_VAL;
    }
    Value src = args[0];
    if (IS_ITERATOR(src)) return src;   // iter(iter(x)) is iter(x), as in Python
    if (IS_GENERATOR(src)) return OBJ_VAL(newIterator(src));   // already lazy
    if (IS_INSTANCE(src)) {
        // K19/Fase 5: _iter_() runs ONCE here, exactly as OP_ITER_OBJEK does
        // before a loop. Whatever it returns is iterated: a custom iterator
        // with _berikutnya_(), or an ordinary collection.
        Value iterated = src;
        int found = instanceIterFor(src, &iterated);
        if (found == 0) return KOSONG_VAL;          // _iter_ raised
        if (found < 0) iterated = src;              // no _iter_: try _berikutnya_
        if (IS_ITERATOR(iterated)) return iterated;
        if (IS_INSTANCE(iterated)) {
            if (!instanceHasMagic(iterated, MAGIC_BERIKUTNYA)) {
                nativeRaiseKelas(vm.galatTipe,
                                 "iter() memerlukan objek dengan metode _berikutnya_().");
                return KOSONG_VAL;
            }
            return OBJ_VAL(newIterator(iterated));
        }
        src = iterated;
    }
    if (!IS_DICT(src) && iterCount(src) < 0) {
        nativeRaiseKelas(vm.galatTipe,
                         "iter() hanya menerima daftar, tupel, himpunan, teks, rentang, kamus, "
                         "atau objek dengan _iter_()/_berikutnya_()");
        return KOSONG_VAL;
    }
    return OBJ_VAL(newIterator(src));
}

// lanjutkan(it) / lanjutkan(it, bawaan) - next(). Named lanjutkan because
// `lanjut` is already the continue keyword.
Value nativeFnLanjutkan(int argCount, Value* args) {
    if (argCount < 1 || argCount > 2) {
        nativeRaiseKelas(vm.galatTipe, "lanjutkan() memerlukan 1 atau 2 argumen, bukan %d", argCount);
        return KOSONG_VAL;
    }
    if (!IS_ITERATOR(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "lanjutkan() memerlukan iterator dari iter().");
        return KOSONG_VAL;
    }
    ObjIterator* it = AS_ITERATOR(args[0]);
    Value src = it->source;
    if (IS_GENERATOR(src)) {
        Value value;
        int step = resumeGenerator(AS_GENERATOR(src), &value);
        if (step < 0) return KOSONG_VAL;          // raised; propagate
        if (step == 0) {                          // exhausted
            if (argCount == 2) return args[1];
            nativeRaiseKelas(vm.hentiIterasi, "Iterasi selesai.");
            return KOSONG_VAL;
        }
        it->index++;
        return value;
    }
    if (IS_INSTANCE(src)) {
        // Custom iterator: _berikutnya_() drives it, HentiIterasi ends it.
        // index is unused here -- the object owns its own position.
        Value value;
        int found = instanceNextFor(src, &value);
        if (found < 0) {
            nativeRaiseKelas(vm.galatTipe,
                             "Iterator objek kehilangan metode _berikutnya_().");
            return KOSONG_VAL;
        }
        if (found == 0) {
            // It raised. A HentiIterasi means "exhausted": with a default
            // argument that is not an error, so swallow it and return it.
            if (argCount == 2 && vm.nativeErrorPending &&
                valueIsInstanceOf(vm.nativeErrorValue, OBJ_VAL(vm.hentiIterasi))) {
                vm.nativeErrorPending = false;
                vm.nativeErrorValue = KOSONG_VAL;
                return args[1];
            }
            return KOSONG_VAL;      // any other error propagates unchanged
        }
        it->index++;                // keep a count for debugging/introspection
        return value;
    }
    // Re-read the length every call: mutating the source mid-iteration ends it
    // early instead of reading out of bounds.
    int count = IS_DICT(src) ? dictLength(AS_DICT(src)) : iterCount(src);
    if (count < 0 || it->index >= count) {
        if (argCount == 2) return args[1];
        nativeRaiseKelas(vm.hentiIterasi, "Iterator sudah habis.");
        return KOSONG_VAL;
    }
    int i = it->index++;
    return IS_DICT(src) ? dictKeyAt(AS_DICT(src), i) : iterAt(src, i);
}

// ============================================================================
// HASH KRIPTOGRAFIS (Fase 6): md5, sha1, sha256, sha512
//
// Ditulis di C (vendored, seperti SQLite) karena harus akurat bit-per-bit dan
// cepat; versi .idk terlalu lambat dan rawan. Semuanya mengembalikan TEKS HEKSA
// huruf kecil, menerima teks (byte UTF-8 apa adanya) ATAU daftar/tupel byte
// 0..255 (lihat `pustaka/bita.idk`). Tidak ada tipe objek baru: hasilnya teks,
// jadi tidak menyentuh GC, `value.c`, maupun tabel metode.
// ============================================================================

static uint32_t rotl32(uint32_t x, int n) {
    return (x << n) | (x >> (32 - n));
}

static uint32_t rotr32(uint32_t x, int n) {
    return (x >> n) | (x << (32 - n));
}

static uint64_t rotr64(uint64_t x, int n) {
    return (x >> n) | (x << (64 - n));
}

// --- MD5 (RFC 1321) --------------------------------------------------------

static void md5Transform(uint32_t st[4], const uint8_t blk[64]) {
    static const uint32_t K[64] = {
        0xd76aa478u, 0xe8c7b756u, 0x242070dbu, 0xc1bdceeeu,
        0xf57c0fafu, 0x4787c62au, 0xa8304613u, 0xfd469501u,
        0x698098d8u, 0x8b44f7afu, 0xffff5bb1u, 0x895cd7beu,
        0x6b901122u, 0xfd987193u, 0xa679438eu, 0x49b40821u,
        0xf61e2562u, 0xc040b340u, 0x265e5a51u, 0xe9b6c7aau,
        0xd62f105du, 0x02441453u, 0xd8a1e681u, 0xe7d3fbc8u,
        0x21e1cde6u, 0xc33707d6u, 0xf4d50d87u, 0x455a14edu,
        0xa9e3e905u, 0xfcefa3f8u, 0x676f02d9u, 0x8d2a4c8au,
        0xfffa3942u, 0x8771f681u, 0x6d9d6122u, 0xfde5380cu,
        0xa4beea44u, 0x4bdecfa9u, 0xf6bb4b60u, 0xbebfbc70u,
        0x289b7ec6u, 0xeaa127fau, 0xd4ef3085u, 0x04881d05u,
        0xd9d4d039u, 0xe6db99e5u, 0x1fa27cf8u, 0xc4ac5665u,
        0xf4292244u, 0x432aff97u, 0xab9423a7u, 0xfc93a039u,
        0x655b59c3u, 0x8f0ccc92u, 0xffeff47du, 0x85845dd1u,
        0x6fa87e4fu, 0xfe2ce6e0u, 0xa3014314u, 0x4e0811a1u,
        0xf7537e82u, 0xbd3af235u, 0x2ad7d2bbu, 0xeb86d391u
    };
    static const uint8_t S[64] = {
        7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
        5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
        4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
        6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
    };
    uint32_t M[16];
    for (int i = 0; i < 16; i++) {
        M[i] = (uint32_t)blk[i * 4] | ((uint32_t)blk[i * 4 + 1] << 8) |
               ((uint32_t)blk[i * 4 + 2] << 16) | ((uint32_t)blk[i * 4 + 3] << 24);
    }
    uint32_t a = st[0], b = st[1], c = st[2], d = st[3];
    for (int i = 0; i < 64; i++) {
        uint32_t f;
        int g;
        if (i < 16)       { f = (b & c) | (~b & d); g = i; }
        else if (i < 32)  { f = (d & b) | (~d & c); g = (5 * i + 1) % 16; }
        else if (i < 48)  { f = b ^ c ^ d;          g = (3 * i + 5) % 16; }
        else              { f = c ^ (b | ~d);       g = (7 * i) % 16; }
        uint32_t tmp = d;
        d = c;
        c = b;
        b = b + rotl32(a + f + K[i] + M[g], S[i]);
        a = tmp;
    }
    st[0] += a;
    st[1] += b;
    st[2] += c;
    st[3] += d;
}

static void md5Digest(const uint8_t* data, size_t len, uint8_t out[16]) {
    uint32_t st[4] = { 0x67452301u, 0xefcdab89u, 0x98badcfeu, 0x10325476u };
    size_t off = 0;
    uint8_t blk[64];
    while (len - off >= 64) {
        md5Transform(st, data + off);
        off += 64;
    }
    size_t rem = len - off;
    memset(blk, 0, 64);
    memcpy(blk, data + off, rem);
    blk[rem] = 0x80;
    if (rem >= 56) {
        md5Transform(st, blk);
        memset(blk, 0, 64);
    }
    uint64_t bits = (uint64_t)len * 8;
    for (int i = 0; i < 8; i++) blk[56 + i] = (uint8_t)(bits >> (8 * i));
    md5Transform(st, blk);
    for (int i = 0; i < 4; i++) {
        out[i * 4]     = (uint8_t)(st[i]);
        out[i * 4 + 1] = (uint8_t)(st[i] >> 8);
        out[i * 4 + 2] = (uint8_t)(st[i] >> 16);
        out[i * 4 + 3] = (uint8_t)(st[i] >> 24);
    }
}

// --- SHA-1 (FIPS 180-4) ----------------------------------------------------

static void sha1Transform(uint32_t st[5], const uint8_t blk[64]) {
    uint32_t w[80];
    for (int i = 0; i < 16; i++) {
        w[i] = ((uint32_t)blk[i * 4] << 24) | ((uint32_t)blk[i * 4 + 1] << 16) |
               ((uint32_t)blk[i * 4 + 2] << 8) | (uint32_t)blk[i * 4 + 3];
    }
    for (int i = 16; i < 80; i++) {
        w[i] = rotl32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }
    uint32_t a = st[0], b = st[1], c = st[2], d = st[3], e = st[4];
    for (int i = 0; i < 80; i++) {
        uint32_t f, k;
        if (i < 20)      { f = (b & c) | (~b & d);         k = 0x5a827999u; }
        else if (i < 40) { f = b ^ c ^ d;                   k = 0x6ed9eba1u; }
        else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8f1bbcdcu; }
        else             { f = b ^ c ^ d;                   k = 0xca62c1d6u; }
        uint32_t tmp = rotl32(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = rotl32(b, 30);
        b = a;
        a = tmp;
    }
    st[0] += a;
    st[1] += b;
    st[2] += c;
    st[3] += d;
    st[4] += e;
}

static void sha1Digest(const uint8_t* data, size_t len, uint8_t out[20]) {
    uint32_t st[5] = { 0x67452301u, 0xefcdab89u, 0x98badcfeu, 0x10325476u, 0xc3d2e1f0u };
    size_t off = 0;
    uint8_t blk[64];
    while (len - off >= 64) {
        sha1Transform(st, data + off);
        off += 64;
    }
    size_t rem = len - off;
    memset(blk, 0, 64);
    memcpy(blk, data + off, rem);
    blk[rem] = 0x80;
    if (rem >= 56) {
        sha1Transform(st, blk);
        memset(blk, 0, 64);
    }
    uint64_t bits = (uint64_t)len * 8;
    for (int i = 0; i < 8; i++) blk[63 - i] = (uint8_t)(bits >> (8 * i));
    sha1Transform(st, blk);
    for (int i = 0; i < 5; i++) {
        out[i * 4]     = (uint8_t)(st[i] >> 24);
        out[i * 4 + 1] = (uint8_t)(st[i] >> 16);
        out[i * 4 + 2] = (uint8_t)(st[i] >> 8);
        out[i * 4 + 3] = (uint8_t)(st[i]);
    }
}

// --- SHA-256 (FIPS 180-4) --------------------------------------------------

static void sha256Transform(uint32_t st[8], const uint8_t blk[64]) {
    static const uint32_t K[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
        0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
        0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
        0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
        0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
        0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
        0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
        0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
        0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
    };
    uint32_t w[64];
    for (int i = 0; i < 16; i++) {
        w[i] = ((uint32_t)blk[i * 4] << 24) | ((uint32_t)blk[i * 4 + 1] << 16) |
               ((uint32_t)blk[i * 4 + 2] << 8) | (uint32_t)blk[i * 4 + 3];
    }
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = st[0], b = st[1], c = st[2], d = st[3];
    uint32_t e = st[4], f = st[5], g = st[6], h = st[7];
    for (int i = 0; i < 64; i++) {
        uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = h + S1 + ch + K[i] + w[i];
        uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = S0 + maj;
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    st[0] += a;
    st[1] += b;
    st[2] += c;
    st[3] += d;
    st[4] += e;
    st[5] += f;
    st[6] += g;
    st[7] += h;
}

static void sha256Digest(const uint8_t* data, size_t len, uint8_t out[32]) {
    uint32_t st[8] = {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
        0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
    };
    size_t off = 0;
    uint8_t blk[64];
    while (len - off >= 64) {
        sha256Transform(st, data + off);
        off += 64;
    }
    size_t rem = len - off;
    memset(blk, 0, 64);
    memcpy(blk, data + off, rem);
    blk[rem] = 0x80;
    if (rem >= 56) {
        sha256Transform(st, blk);
        memset(blk, 0, 64);
    }
    uint64_t bits = (uint64_t)len * 8;
    for (int i = 0; i < 8; i++) blk[63 - i] = (uint8_t)(bits >> (8 * i));
    sha256Transform(st, blk);
    for (int i = 0; i < 8; i++) {
        out[i * 4]     = (uint8_t)(st[i] >> 24);
        out[i * 4 + 1] = (uint8_t)(st[i] >> 16);
        out[i * 4 + 2] = (uint8_t)(st[i] >> 8);
        out[i * 4 + 3] = (uint8_t)(st[i]);
    }
}

// --- SHA-512 (FIPS 180-4) --------------------------------------------------

static void sha512Transform(uint64_t st[8], const uint8_t blk[128]) {
    static const uint64_t K[80] = {
        0x428a2f98d728ae22ULL, 0x7137449123ef65cdULL, 0xb5c0fbcfec4d3b2fULL, 0xe9b5dba58189dbbcULL,
        0x3956c25bf348b538ULL, 0x59f111f1b605d019ULL, 0x923f82a4af194f9bULL, 0xab1c5ed5da6d8118ULL,
        0xd807aa98a3030242ULL, 0x12835b0145706fbeULL, 0x243185be4ee4b28cULL, 0x550c7dc3d5ffb4e2ULL,
        0x72be5d74f27b896fULL, 0x80deb1fe3b1696b1ULL, 0x9bdc06a725c71235ULL, 0xc19bf174cf692694ULL,
        0xe49b69c19ef14ad2ULL, 0xefbe4786384f25e3ULL, 0x0fc19dc68b8cd5b5ULL, 0x240ca1cc77ac9c65ULL,
        0x2de92c6f592b0275ULL, 0x4a7484aa6ea6e483ULL, 0x5cb0a9dcbd41fbd4ULL, 0x76f988da831153b5ULL,
        0x983e5152ee66dfabULL, 0xa831c66d2db43210ULL, 0xb00327c898fb213fULL, 0xbf597fc7beef0ee4ULL,
        0xc6e00bf33da88fc2ULL, 0xd5a79147930aa725ULL, 0x06ca6351e003826fULL, 0x142929670a0e6e70ULL,
        0x27b70a8546d22ffcULL, 0x2e1b21385c26c926ULL, 0x4d2c6dfc5ac42aedULL, 0x53380d139d95b3dfULL,
        0x650a73548baf63deULL, 0x766a0abb3c77b2a8ULL, 0x81c2c92e47edaee6ULL, 0x92722c851482353bULL,
        0xa2bfe8a14cf10364ULL, 0xa81a664bbc423001ULL, 0xc24b8b70d0f89791ULL, 0xc76c51a30654be30ULL,
        0xd192e819d6ef5218ULL, 0xd69906245565a910ULL, 0xf40e35855771202aULL, 0x106aa07032bbd1b8ULL,
        0x19a4c116b8d2d0c8ULL, 0x1e376c085141ab53ULL, 0x2748774cdf8eeb99ULL, 0x34b0bcb5e19b48a8ULL,
        0x391c0cb3c5c95a63ULL, 0x4ed8aa4ae3418acbULL, 0x5b9cca4f7763e373ULL, 0x682e6ff3d6b2b8a3ULL,
        0x748f82ee5defb2fcULL, 0x78a5636f43172f60ULL, 0x84c87814a1f0ab72ULL, 0x8cc702081a6439ecULL,
        0x90befffa23631e28ULL, 0xa4506cebde82bde9ULL, 0xbef9a3f7b2c67915ULL, 0xc67178f2e372532bULL,
        0xca273eceea26619cULL, 0xd186b8c721c0c207ULL, 0xeada7dd6cde0eb1eULL, 0xf57d4f7fee6ed178ULL,
        0x06f067aa72176fbaULL, 0x0a637dc5a2c898a6ULL, 0x113f9804bef90daeULL, 0x1b710b35131c471bULL,
        0x28db77f523047d84ULL, 0x32caab7b40c72493ULL, 0x3c9ebe0a15c9bebcULL, 0x431d67c49c100d4cULL,
        0x4cc5d4becb3e42b6ULL, 0x597f299cfc657e2aULL, 0x5fcb6fab3ad6faecULL, 0x6c44198c4a475817ULL
    };
    uint64_t w[80];
    for (int i = 0; i < 16; i++) {
        w[i] = 0;
        for (int j = 0; j < 8; j++) {
            w[i] = (w[i] << 8) | (uint64_t)blk[i * 8 + j];
        }
    }
    for (int i = 16; i < 80; i++) {
        uint64_t s0 = rotr64(w[i - 15], 1) ^ rotr64(w[i - 15], 8) ^ (w[i - 15] >> 7);
        uint64_t s1 = rotr64(w[i - 2], 19) ^ rotr64(w[i - 2], 61) ^ (w[i - 2] >> 6);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint64_t a = st[0], b = st[1], c = st[2], d = st[3];
    uint64_t e = st[4], f = st[5], g = st[6], h = st[7];
    for (int i = 0; i < 80; i++) {
        uint64_t S1 = rotr64(e, 14) ^ rotr64(e, 18) ^ rotr64(e, 41);
        uint64_t ch = (e & f) ^ (~e & g);
        uint64_t t1 = h + S1 + ch + K[i] + w[i];
        uint64_t S0 = rotr64(a, 28) ^ rotr64(a, 34) ^ rotr64(a, 39);
        uint64_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint64_t t2 = S0 + maj;
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    st[0] += a;
    st[1] += b;
    st[2] += c;
    st[3] += d;
    st[4] += e;
    st[5] += f;
    st[6] += g;
    st[7] += h;
}

static void sha512Digest(const uint8_t* data, size_t len, uint8_t out[64]) {
    uint64_t st[8] = {
        0x6a09e667f3bcc908ULL, 0xbb67ae8584caa73bULL, 0x3c6ef372fe94f82bULL, 0xa54ff53a5f1d36f1ULL,
        0x510e527fade682d1ULL, 0x9b05688c2b3e6c1fULL, 0x1f83d9abfb41bd6bULL, 0x5be0cd19137e2179ULL
    };
    size_t off = 0;
    uint8_t blk[128];
    while (len - off >= 128) {
        sha512Transform(st, data + off);
        off += 128;
    }
    size_t rem = len - off;
    memset(blk, 0, 128);
    memcpy(blk, data + off, rem);
    blk[rem] = 0x80;
    if (rem >= 112) {
        sha512Transform(st, blk);
        memset(blk, 0, 128);
    }
    // Panjang bit 128-bit big-endian; input sebesar ini selalu muat di 64-bit
    // rendah, jadi 8 byte terakhir cukup dan sisanya nol.
    uint64_t bits = (uint64_t)len * 8;
    for (int i = 0; i < 8; i++) blk[127 - i] = (uint8_t)(bits >> (8 * i));
    sha512Transform(st, blk);
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            out[i * 8 + j] = (uint8_t)(st[i] >> (56 - 8 * j));
        }
    }
}

// Kumpulkan byte masukan dari teks (UTF-8 apa adanya) atau daftar/tupel byte.
// Memakai malloc/free biasa: buffer ini sementara dan tidak boleh memicu GC
// di tengah pembacaan argumen.
bool hashInputBytes(Value v, const char* nama, uint8_t** out, size_t* outLen) {
    if (IS_STRING(v)) {
        ObjString* s = AS_STRING(v);
        size_t n = (size_t)s->length;
        uint8_t* buf = (uint8_t*)malloc(n == 0 ? 1 : n);
        if (buf == NULL) {
            nativeRaise("%s(): kehabisan memori", nama);
            return false;
        }
        memcpy(buf, s->chars, n);
        *out = buf;
        *outLen = n;
        return true;
    }
    if (IS_LIST(v) || IS_TUPLE(v)) {
        ValueArray* items = sequenceItems(v);
        size_t n = (size_t)items->count;
        uint8_t* buf = (uint8_t*)malloc(n == 0 ? 1 : n);
        if (buf == NULL) {
            nativeRaise("%s(): kehabisan memori", nama);
            return false;
        }
        for (size_t i = 0; i < n; i++) {
            Value e = items->values[i];
            if (IS_BOOL(e)) {
                buf[i] = AS_BOOL(e) ? 1 : 0;
            } else if (IS_NUMBER(e)) {
                double d = AS_NUMBER(e);
                if (d != floor(d) || d < 0 || d > 255) {
                    free(buf);
                    nativeRaiseKelas(vm.galatTipe, "%s(): byte harus bulat 0..255", nama);
                    return false;
                }
                buf[i] = (uint8_t)d;
            } else {
                free(buf);
                nativeRaiseKelas(vm.galatTipe, "%s(): elemen harus angka atau logika", nama);
                return false;
            }
        }
        *out = buf;
        *outLen = n;
        return true;
    }
    nativeRaiseKelas(vm.galatTipe, "%s() memerlukan teks atau daftar byte", nama);
    return false;
}

typedef void (*DigestFn)(const uint8_t*, size_t, uint8_t*);

static Value hashNative(int argCount, Value* args, const char* nama, DigestFn fn, size_t digestLen) {
    if (argCount != 1) {
        nativeRaise("%s() memerlukan 1 argumen", nama);
        return KOSONG_VAL;
    }
    uint8_t* buf = NULL;
    size_t n = 0;
    if (!hashInputBytes(args[0], nama, &buf, &n)) return KOSONG_VAL;
    uint8_t digest[64];
    fn(buf, n, digest);
    free(buf);
    static const char heksa[] = "0123456789abcdef";
    char hasil[129];
    for (size_t i = 0; i < digestLen; i++) {
        hasil[i * 2] = heksa[digest[i] >> 4];
        hasil[i * 2 + 1] = heksa[digest[i] & 15];
    }
    hasil[digestLen * 2] = '\0';
    return OBJ_VAL(copyString(hasil, (int)(digestLen * 2)));
}

Value nativeFnMd5(int argCount, Value* args) {
    return hashNative(argCount, args, "md5", md5Digest, 16);
}

Value nativeFnSha1(int argCount, Value* args) {
    return hashNative(argCount, args, "sha1", sha1Digest, 20);
}

Value nativeFnSha256(int argCount, Value* args) {
    return hashNative(argCount, args, "sha256", sha256Digest, 32);
}

Value nativeFnSha512(int argCount, Value* args) {
    return hashNative(argCount, args, "sha512", sha512Digest, 64);
}


// hmac_sha256(kunci, pesan) -> daftar 32 bita.
// pbkdf2_sha256(sandi, garam, iterasi, panjang) -> daftar bita.
//
// Keduanya memakai mbedTLS yang sudah di-vendor untuk TLS (#31) -- primitif
// kriptografi tidak ditulis ulang di sini. Dibutuhkan oleh autentikasi
// SCRAM-SHA-256 PostgreSQL, yang merupakan bawaan sejak PG 14.
//
// Mengembalikan daftar bita, BUKAN heksa seperti sha256(): SCRAM melakukan XOR
// dan perbandingan pada byte mentah, dan mengubah ke heksa lalu kembali hanya
// menambah jalan untuk salah.
static Value hmacPbkdfHasil(const uint8_t* buf, size_t n) {
    ObjList* hasil = newList();
    push(OBJ_VAL(hasil));  // lindungi dari GC selagi diisi
    for (size_t i = 0; i < n; i++) {
        writeValueArray(&hasil->items, INT_VAL(buf[i]));
    }
    pop();
    return OBJ_VAL(hasil);
}

Value nativeFnHmacSha256(int argCount, Value* args) {
    if (argCount != 2) {
        nativeRaise("hmac_sha256() memerlukan 2 argumen (kunci, pesan)");
        return KOSONG_VAL;
    }
    uint8_t* kunci = NULL; size_t kunciLen = 0;
    if (!hashInputBytes(args[0], "hmac_sha256", &kunci, &kunciLen)) return KOSONG_VAL;
    uint8_t* pesan = NULL; size_t pesanLen = 0;
    if (!hashInputBytes(args[1], "hmac_sha256", &pesan, &pesanLen)) {
        free(kunci);
        return KOSONG_VAL;
    }
    uint8_t digest[32];
    int rc = mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),
                             kunci, kunciLen, pesan, pesanLen, digest);
    free(kunci);
    free(pesan);
    if (rc != 0) {
        nativeRaise("hmac_sha256() gagal menghitung HMAC");
        return KOSONG_VAL;
    }
    return hmacPbkdfHasil(digest, sizeof(digest));
}

Value nativeFnPbkdf2Sha256(int argCount, Value* args) {
    if (argCount != 4) {
        nativeRaise("pbkdf2_sha256() memerlukan 4 argumen (sandi, garam, iterasi, panjang)");
        return KOSONG_VAL;
    }
    if (!IS_INT(args[2]) || !IS_INT(args[3])) {
        nativeRaise("pbkdf2_sha256() iterasi dan panjang harus bilangan bulat");
        return KOSONG_VAL;
    }
    int64_t iterasi = AS_INT(args[2]);
    int64_t panjang = AS_INT(args[3]);
    // Batas atas bukan sekadar kehati-hatian: iterasi berasal dari SERVER
    // dalam SCRAM, jadi server jahat bisa mengirim angka raksasa dan
    // membekukan klien. 10 juta sudah jauh di atas pemakaian nyata (PG: 4096).
    if (iterasi < 1 || iterasi > 10000000) {
        nativeRaise("pbkdf2_sha256() iterasi harus 1..10000000");
        return KOSONG_VAL;
    }
    if (panjang < 1 || panjang > 1024) {
        nativeRaise("pbkdf2_sha256() panjang harus 1..1024");
        return KOSONG_VAL;
    }
    uint8_t* sandi = NULL; size_t sandiLen = 0;
    if (!hashInputBytes(args[0], "pbkdf2_sha256", &sandi, &sandiLen)) return KOSONG_VAL;
    uint8_t* garam = NULL; size_t garamLen = 0;
    if (!hashInputBytes(args[1], "pbkdf2_sha256", &garam, &garamLen)) {
        free(sandi);
        return KOSONG_VAL;
    }
    uint8_t* keluar = (uint8_t*)malloc((size_t)panjang);
    if (keluar == NULL) {
        free(sandi); free(garam);
        nativeRaise("pbkdf2_sha256() memori habis");
        return KOSONG_VAL;
    }
    int rc = mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256,
                                           sandi, sandiLen, garam, garamLen,
                                           (unsigned int)iterasi,
                                           (uint32_t)panjang, keluar);
    free(sandi);
    free(garam);
    if (rc != 0) {
        free(keluar);
        nativeRaise("pbkdf2_sha256() gagal menurunkan kunci");
        return KOSONG_VAL;
    }
    Value hasil = hmacPbkdfHasil(keluar, (size_t)panjang);
    free(keluar);
    return hasil;
}


// ============================================================================
// ATRIBUT DINAMIS (Fase 6): setattr / getattr / hasattr
// ============================================================================

// Look `nama` up on an instance or class: instance fields, then class
// attributes up the superclass chain, then methods (bound to an instance).
// @properti getters are NOT run: these read the stored member itself.
static bool cariAtribut(Value objek, ObjString* nama, Value* hasil) {
    ObjClass* klass = NULL;
    if (IS_INSTANCE(objek)) {
        if (tableGet(&AS_INSTANCE(objek)->fields, nama, hasil)) return true;
        klass = AS_INSTANCE(objek)->klass;
    } else if (IS_CLASS(objek)) {
        klass = AS_CLASS(objek);
    } else {
        return false;
    }
    for (ObjClass* k = klass; k != NULL; k = k->superclass) {
        if (tableGet(&k->fields, nama, hasil)) return true;
    }
    Value metode;
    if (!tableGet(&klass->methods, nama, &metode)) return false;
    if (IS_INSTANCE(objek) && IS_CLOSURE(metode)) {
        *hasil = OBJ_VAL(newBoundMethod(objek, AS_CLOSURE(metode)));
    } else {
        *hasil = metode;
    }
    return true;
}

// atur_atribut(objek, nama, nilai) -> setattr: an instance field or, for a
// class, a class attribute.
Value nativeFnAturAtribut(int argCount, Value* args) {
    if (argCount != 3 || !IS_STRING(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "atur_atribut(objek, nama, nilai) memerlukan nama berupa teks");
        return KOSONG_VAL;
    }
    ObjString* nama = AS_STRING(args[1]);
    if (IS_INSTANCE(args[0])) {
        tableSet(&AS_INSTANCE(args[0])->fields, nama, args[2]);   // args are rooted
    } else if (IS_CLASS(args[0])) {
        tableSet(&AS_CLASS(args[0])->fields, nama, args[2]);
    } else {
        nativeRaiseKelas(vm.galatAtribut, "atur_atribut(): hanya objek dan kelas yang punya atribut");
    }
    return KOSONG_VAL;
}

// ambil_atribut(objek, nama[, bawaan]) -> getattr.
Value nativeFnAmbilAtribut(int argCount, Value* args) {
    if ((argCount != 2 && argCount != 3) || !IS_STRING(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "ambil_atribut(objek, nama[, bawaan]) memerlukan nama berupa teks");
        return KOSONG_VAL;
    }
    Value hasil;
    if (cariAtribut(args[0], AS_STRING(args[1]), &hasil)) return hasil;
    if (argCount == 3) return args[2];
    nativeRaiseKelas(vm.galatAtribut, "Objek tidak punya atribut '%s'.", AS_CSTRING(args[1]));
    return KOSONG_VAL;
}

// punya_atribut(objek, nama) -> hasattr.
Value nativeFnPunyaAtribut(int argCount, Value* args) {
    if (argCount != 2 || !IS_STRING(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "punya_atribut(objek, nama) memerlukan nama berupa teks");
        return BOOL_VAL(false);
    }
    Value hasil;
    return BOOL_VAL(cariAtribut(args[0], AS_STRING(args[1]), &hasil));
}
