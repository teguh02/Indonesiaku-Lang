// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// clock_gettime() and nanosleep() are POSIX, hidden by glibc under -std=c11.
#if !defined(_WIN32)
#define _DEFAULT_SOURCE
#endif

#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
    typedef WSAPOLLFD PollFd;
#else
    #include <netdb.h>
    #include <poll.h>
    typedef struct pollfd PollFd;
#endif

#include "memory.h"
#include "native.h"
#include "sistem.h"
#include "tugas.h"

// Suspension points a task may pass without waiting before others get a turn.
#define BERUNTUN_MAKS 64
// Longest single poll(); a longer wait just loops.
#define POLL_MAKS_MS 60000

static ObjTugas* hidup = NULL;       // unfinished tasks, oldest first
static KonteksVm konteksLuar;        // whoever called _tugas_jalankan()
static bool gelungJalan = false;
static ObjTugas* akar = NULL;        // the task jalankan() waits for
// An error that escaped a child task. asinkron.idk catches everything, so this
// is a bug there; jalankan() raises it instead of letting it vanish.
static Value galatLolos;
static int64_t nomorGiliran = 0;
static int64_t nomorLingkup = 0;

static double jamMonoton(void) {
#ifdef _WIN32
    LARGE_INTEGER frekuensi, kini;
    QueryPerformanceFrequency(&frekuensi);
    QueryPerformanceCounter(&kini);
    return (double)kini.QuadPart / (double)frekuensi.QuadPart;
#else
    struct timespec kini;
    clock_gettime(CLOCK_MONOTONIC, &kini);
    return (double)kini.tv_sec + (double)kini.tv_nsec / 1e9;
#endif
}

// ---------------------------------------------------------------------------
// Cancellation
// ---------------------------------------------------------------------------

// Is any scope that applies to the task cancelled or past its deadline?
// Walks inwards-out and stops at a shield.
static bool dibatalkan(ObjTugas* tugas) {
    double kini = -1;
    for (int i = tugas->lingkupCount - 1; i >= 0; i--) {
        LingkupTugas* lingkup = &tugas->lingkup[i];
        if (!lingkup->batal && lingkup->tenggat != INFINITY) {
            if (kini < 0) kini = jamMonoton();
            if (kini >= lingkup->tenggat) lingkup->batal = true;
        }
        if (lingkup->batal) return true;
        if (lingkup->lindung) break;
    }
    return false;
}

static double tenggatLingkup(const ObjTugas* tugas) {
    double dekat = INFINITY;
    for (int i = tugas->lingkupCount - 1; i >= 0; i--) {
        if (tugas->lingkup[i].tenggat < dekat) dekat = tugas->lingkup[i].tenggat;
        if (tugas->lingkup[i].lindung) break;
    }
    return dekat;
}

static bool tambahLingkup(ObjTugas* tugas, double tenggat, bool lindung) {
    if (tugas->lingkupCount == tugas->lingkupCapacity) {
        int kapasitas = tugas->lingkupCapacity < 4 ? 4 : tugas->lingkupCapacity * 2;
        LingkupTugas* baru = realloc(tugas->lingkup, sizeof(LingkupTugas) * (size_t)kapasitas);
        if (baru == NULL) return false;
        tugas->lingkup = baru;
        tugas->lingkupCapacity = kapasitas;
    }
    LingkupTugas* lingkup = &tugas->lingkup[tugas->lingkupCount++];
    lingkup->id = ++nomorLingkup;
    lingkup->batal = false;
    lingkup->lindung = lindung;
    lingkup->tenggat = tenggat;
    return true;
}

// ---------------------------------------------------------------------------
// Suspension, called by natives
// ---------------------------------------------------------------------------

static void siapkan(ObjTugas* tugas) {
    tugas->status = TUGAS_SIAP;
    tugas->giliran = ++nomorGiliran;
}

static void tunda(ObjTugas* tugas, long long fd, short minat, double tenggat) {
    tugas->status = TUGAS_MENUNGGU;
    tugas->fd = fd;
    tugas->minat = minat;
    tugas->tenggat = tenggat;
    vm.tunda = true;
}

void tugasSelesaiOperasi(ObjTugas* tugas) {
    tugas->bangun = false;
    tugas->habis = false;
    tugas->tenggatSoket = 0;
    tugas->buntu = false;
    tugas->parkir = false;
    tugas->terkirim = 0;
    if (tugas->buf != NULL) {
        free(tugas->buf);
        tugas->buf = NULL;
    }
    if (tugas->fdSambung >= 0) {
        indkCloseSocket(tugas->fdSambung);
        tugas->fdSambung = -1;
    }
    if (tugas->alamat != NULL) {
        freeaddrinfo((struct addrinfo*)tugas->alamat);
        tugas->alamat = NULL;
        tugas->alamatKini = NULL;
    }
}

bool tugasBisaTunda(void) {
    if (vm.tugas == NULL || vm.konteks.nativeCallDepth != vm.tugas->konteks.nativeCallDepth) {
        return false;
    }
    // A module body that suspended would let another task import the module
    // half-initialised, so imports block.
    for (int i = 0; i < vm.konteks.frameCount; i++) {
        if (vm.konteks.frames[i].closure->function->name == NULL) return false;
    }
    return true;
}

TitikTunda tugasTitikTunda(void) {
    ObjTugas* tugas = vm.tugas;
    if (tugas == NULL) return TITIK_LANJUT;
    if (dibatalkan(tugas)) {
        nativeRaiseKelas(vm.galatDibatalkan, "tugas dibatalkan");
        return TITIK_BERHENTI;
    }
    if (++tugas->beruntun > BERUNTUN_MAKS && tugasBisaTunda()) {
        siapkan(tugas);
        vm.tunda = true;
        return TITIK_BERHENTI;
    }
    return TITIK_LANJUT;
}

void tugasTidur(double detik) {
    if (vm.tugas->bangun) return;
    if (!(detik > 0)) detik = 0;
    if (detik > 1e9) detik = 1e9;
    tunda(vm.tugas, -1, 0, jamMonoton() + detik);
}

bool tugasTungguSoket(long long fd, short minat, double batas) {
    ObjTugas* tugas = vm.tugas;
    if (tugas->habis) return false;
    // Once per operation: a wake that finds nothing (another task took the
    // connection) must not push the deadline further away.
    if (tugas->tenggatSoket == 0) {
        tugas->tenggatSoket = batas > 0 ? jamMonoton() + batas : INFINITY;
        tugas->antreSoket = ++nomorGiliran;
    }
    tunda(tugas, fd, minat, tugas->tenggatSoket);
    return true;
}

bool tugasTungguKunci(double batas, double jeda) {
    ObjTugas* tugas = vm.tugas;
    if (dibatalkan(tugas)) {
        nativeRaiseKelas(vm.galatDibatalkan, "tugas dibatalkan");
        return true;
    }
    double kini = jamMonoton();
    if (tugas->tenggatSoket == 0) tugas->tenggatSoket = kini + batas;
    double sisa = tugas->tenggatSoket - kini;
    if (sisa <= 0) return false;
    tugas->bangun = false;           // from the previous try
    tugasTidur(jeda < sisa ? jeda : sisa);
    return true;
}

void tugasAdaKemajuan(void) {
    vm.tugas->habis = false;
    vm.tugas->tenggatSoket = 0;
}

void tugasSoketDitutup(long long fd) {
    for (ObjTugas* t = hidup; t != NULL; t = t->berikut) {
        if (t->status == TUGAS_MENUNGGU && t->fd == fd) siapkan(t);
    }
}

// ---------------------------------------------------------------------------
// The loop
// ---------------------------------------------------------------------------

static void bebaskanKonteks(ObjTugas* tugas) {
    free(tugas->konteks.frames);
    free(tugas->konteks.stack);
    free(tugas->konteks.tryHandlers);
    free(tugas->lingkup);
    memset(&tugas->konteks, 0, sizeof(tugas->konteks));
    tugas->lingkup = NULL;
    tugas->lingkupCount = 0;
    tugas->lingkupCapacity = 0;
}

void tugasBebaskan(ObjTugas* tugas) {
    tugasSelesaiOperasi(tugas);
    bebaskanKonteks(tugas);
}

void tugasTandaiAkar(void) {
    for (ObjTugas* t = hidup; t != NULL; t = t->berikut) markObject((Obj*)t);
    if (vm.tugas != NULL) markKonteks(&konteksLuar);
    if (gelungJalan) markValue(galatLolos);
}

static void lepaskan(ObjTugas* tugas) {
    for (ObjTugas** t = &hidup; *t != NULL; t = &(*t)->berikut) {
        if (*t != tugas) continue;
        *t = tugas->berikut;
        tugas->berikut = NULL;
        return;
    }
}

// Run `tugas` until it suspends or ends. False on a VM failure nothing may
// catch (vm.hadError stays set and stops the caller too).
static bool jalankanGiliran(ObjTugas* tugas) {
    konteksLuar = vm.konteks;
    vm.konteks = tugas->konteks;
    vm.tugas = tugas;
    tugas->beruntun = 0;

    bool sehat = true;
    InterpretResult hasil = runPendingCall(tugas->argTertunda);
    if (hasil == INTERPRET_TUNDA) {
        tugas->konteks = vm.konteks;
        // Consumed here. Left set, a loop that then stops on an error makes
        // _tugas_jalankan() itself look suspended, and the error is lost.
        vm.tunda = false;
    } else {
        if (hasil == INTERPRET_OK) {
            tugas->hasil = pop();
        } else {
            abortKonteks();
            sehat = vm.nativeErrorPending;
            tugas->gagal = true;
            tugas->hasil = vm.nativeErrorValue;
            if (tugas != akar && IS_KOSONG(galatLolos)) galatLolos = tugas->hasil;
            vm.nativeErrorPending = false;
            vm.nativeErrorValue = KOSONG_VAL;
        }
        tugas->status = TUGAS_SELESAI;
        tugasSelesaiOperasi(tugas);
        lepaskan(tugas);
        bebaskanKonteks(tugas);
    }
    vm.konteks = konteksLuar;
    vm.tugas = NULL;
    if (!sehat) vm.hadError = true;
    return sehat;
}

// After a VM failure: drop every task without running it any further.
static void buangSemua(void) {
    while (hidup != NULL) {
        ObjTugas* tugas = hidup;
        konteksLuar = vm.konteks;
        vm.konteks = tugas->konteks;
        vm.tugas = tugas;
        abortKonteks();   // closes upvalues that outlive the stack
        vm.konteks = konteksLuar;
        vm.tugas = NULL;
        tugas->status = TUGAS_SELESAI;
        lepaskan(tugas);
        tugasBebaskan(tugas);
    }
}

// Scratch arrays of one loop iteration, grown to the number of tasks.
typedef struct {
    PollFd* fds;
    ObjTugas** penunggu;      // tasks waiting on a socket, grouped by fd
    ObjTugas** siap;
    int kapasitas;
} Kerja;

static bool sediakan(Kerja* kerja, int jumlah) {
    if (jumlah <= kerja->kapasitas) return true;
    int kapasitas = jumlah * 2;
    PollFd* fds = realloc(kerja->fds, sizeof(PollFd) * (size_t)kapasitas);
    if (fds != NULL) kerja->fds = fds;
    ObjTugas** penunggu = realloc(kerja->penunggu, sizeof(ObjTugas*) * (size_t)kapasitas);
    if (penunggu != NULL) kerja->penunggu = penunggu;
    ObjTugas** siap = realloc(kerja->siap, sizeof(ObjTugas*) * (size_t)kapasitas);
    if (siap != NULL) kerja->siap = siap;
    if (fds == NULL || penunggu == NULL || siap == NULL) return false;
    kerja->kapasitas = kapasitas;
    return true;
}

static double tenggatTugas(const ObjTugas* tugas) {
    double lingkup = tenggatLingkup(tugas);
    return lingkup < tugas->tenggat ? lingkup : tugas->tenggat;
}

static int menurutGiliran(const void* a, const void* b) {
    int64_t x = (*(ObjTugas* const*)a)->giliran, y = (*(ObjTugas* const*)b)->giliran;
    return (x > y) - (x < y);
}

static int menurutTenggat(const void* a, const void* b) {
    double x = tenggatTugas(*(ObjTugas* const*)a), y = tenggatTugas(*(ObjTugas* const*)b);
    if (x != y) return (x > y) - (x < y);
    return menurutGiliran(a, b);
}

static int menurutAntreSoket(const void* a, const void* b) {
    int64_t x = (*(ObjTugas* const*)a)->antreSoket, y = (*(ObjTugas* const*)b)->antreSoket;
    return (x > y) - (x < y);
}

static int menurutFd(const void* a, const void* b) {
    long long x = (*(ObjTugas* const*)a)->fd, y = (*(ObjTugas* const*)b)->fd;
    return (x > y) - (x < y);
}

// One entry per fd, whatever the number of tasks waiting on it: poll() on macOS
// reports an fd listed twice only in its last entry, which starves the others.
static int susunFd(Kerja* kerja, int nTunggu) {
    int nFd = 0;
    qsort(kerja->penunggu, (size_t)nTunggu, sizeof(ObjTugas*), menurutFd);
    for (int i = 0; i < nTunggu; i++) {
        ObjTugas* t = kerja->penunggu[i];
        if (i == 0 || t->fd != kerja->penunggu[i - 1]->fd) {
            PollFd* baru = &kerja->fds[nFd++];
            memset(baru, 0, sizeof(*baru));
#ifdef _WIN32
            baru->fd = (SOCKET)t->fd;
#else
            baru->fd = (int)t->fd;
#endif
        }
        kerja->fds[nFd - 1].events |= t->minat;
    }
    return nFd;
}

// Wait until `tenggat` (INFINITY = no limit) or until a socket is ready.
static int tungguSoket(PollFd* fds, int jumlah, double tenggat) {
    int ms = POLL_MAKS_MS;
    double sisa = tenggat - jamMonoton();
    // Rounded up: waking early would spin until the deadline really passes.
    if (sisa * 1000 < POLL_MAKS_MS) ms = sisa > 0 ? (int)ceil(sisa * 1000) : 0;
#ifdef _WIN32
    if (jumlah == 0) {         // WSAPoll rejects an empty array
        Sleep((DWORD)ms);
        return 0;
    }
    return WSAPoll(fds, (ULONG)jumlah, ms);
#else
    return poll(fds, (nfds_t)jumlah, ms);
#endif
}

// INDK_TUGAS_ACAK=<seed> shuffles the ready tasks, to flush out code that
// relies on an order asinkron does not promise. For tests only.
static uint64_t benihAcak = 0;

static void acak(ObjTugas** siap, int jumlah) {
    for (int i = jumlah - 1; i > 0; i--) {
        benihAcak = benihAcak * 6364136223846793005u + 1442695040888963407u;
        int j = (int)((benihAcak >> 33) % (uint64_t)(i + 1));
        ObjTugas* t = siap[i];
        siap[i] = siap[j];
        siap[j] = t;
    }
}

// Nobody is ready and nothing can ever wake anyone. Hand the error to one
// task that waits for another; the rest follow once it fails.
static void laporkanBuntu(void) {
    ObjTugas* pilihan = hidup;
    for (ObjTugas* t = hidup; t != NULL; t = t->berikut) {
        if (t->bolehBuntu) { pilihan = t; break; }
    }
    pilihan->buntu = true;
    siapkan(pilihan);
}

// One round: gather, poll, then give every ready task a turn. False on a
// failure the loop cannot continue from.
static bool putaran(Kerja* kerja) {
    int jumlah = 0;
    for (ObjTugas* t = hidup; t != NULL; t = t->berikut) jumlah++;
    if (!sediakan(kerja, jumlah)) {
        nativeRaise("asinkron: kehabisan memori");
        return false;
    }

    int nSiap = 0, nTunggu = 0;
    double dekat = INFINITY;
    for (ObjTugas* t = hidup; t != NULL; t = t->berikut) {
        if (t->status == TUGAS_SIAP) {
            kerja->siap[nSiap++] = t;
            continue;
        }
        if (t->fd >= 0) kerja->penunggu[nTunggu++] = t;
        double tenggat = tenggatTugas(t);
        if (tenggat < dekat) dekat = tenggat;
    }
    if (nSiap == 0 && nTunggu == 0 && dekat == INFINITY) {
        laporkanBuntu();
        return true;
    }
    qsort(kerja->siap, (size_t)nSiap, sizeof(ObjTugas*), menurutGiliran);

    if (nTunggu > 0 || nSiap == 0) {
        int awalSoket = nSiap;
        int hasil = tungguSoket(kerja->fds, susunFd(kerja, nTunggu), nSiap > 0 ? 0 : dekat);
        int iFd = -1;
        for (int i = 0; i < nTunggu; i++) {
            ObjTugas* t = kerja->penunggu[i];
            if (i == 0 || t->fd != kerja->penunggu[i - 1]->fd) iFd++;
            // A failed poll wakes everyone: each native retries its own
            // operation and reports what is wrong with its own socket.
            short cocok = (short)(t->minat | POLLERR | POLLHUP | POLLNVAL);
            if (hasil >= 0 && (kerja->fds[iFd].revents & cocok) == 0) continue;
            kerja->siap[nSiap++] = t;
        }
        // Longest-waiting first, so two tasks on one listener take turns.
        qsort(kerja->siap + awalSoket, (size_t)(nSiap - awalSoket), sizeof(ObjTugas*),
              menurutAntreSoket);
        for (int i = awalSoket; i < nSiap; i++) siapkan(kerja->siap[i]);
    }

    double kini = jamMonoton();
    int awalTimer = nSiap;
    for (ObjTugas* t = hidup; t != NULL; t = t->berikut) {
        if (t->status == TUGAS_MENUNGGU && kini >= tenggatTugas(t)) kerja->siap[nSiap++] = t;
    }
    qsort(kerja->siap + awalTimer, (size_t)(nSiap - awalTimer), sizeof(ObjTugas*), menurutTenggat);
    for (int i = awalTimer; i < nSiap; i++) {
        ObjTugas* t = kerja->siap[i];
        // Past a scope deadline only: just wake, the native finds it cancelled.
        if (kini >= t->tenggat) {
            if (t->fd >= 0) t->habis = true;
            else t->bangun = true;
        }
        siapkan(t);
    }

    if (benihAcak != 0) acak(kerja->siap, nSiap);
    for (int i = 0; i < nSiap; i++) {
        if (!jalankanGiliran(kerja->siap[i])) return false;
    }
    return true;
}

static ObjTugas* buatTugas(Value kerja) {
    if (!IS_CLOSURE(kerja) && !IS_BOUND_METHOD(kerja) && !IS_NATIVE(kerja) &&
        !IS_CLASS(kerja) && !IS_INSTANCE(kerja)) {
        nativeRaiseKelas(vm.galatTipe, "tugas memerlukan fungsi tanpa argumen");
        return NULL;
    }
    ObjTugas* tugas = newTugas();
    KonteksVm* k = &tugas->konteks;
    k->frames = malloc(sizeof(CallFrame) * TUGAS_FRAMES_MAX);
    k->stack = malloc(sizeof(Value) * TUGAS_STACK_MAX);
    k->tryHandlers = malloc(sizeof(TryHandler) * TUGAS_FRAMES_MAX);
    k->stackTop = k->stack;
    if (k->frames == NULL || k->stack == NULL || k->tryHandlers == NULL ||
        !tambahLingkup(tugas, INFINITY, false)) {
        tugasBebaskan(tugas);
        nativeRaise("asinkron: kehabisan memori untuk tugas baru");
        return NULL;
    }
    k->framesMax = TUGAS_FRAMES_MAX;
    k->tryMax = TUGAS_FRAMES_MAX;
    k->stackLimit = k->stack + TUGAS_STACK_MAX;
    // Above zero so errors are recorded instead of printed; counting on from
    // the caller keeps NATIVE_CALL_MAX a limit on the whole C stack.
    k->nativeCallDepth =
        (vm.tugas != NULL ? vm.tugas->konteks.nativeCallDepth : vm.konteks.nativeCallDepth + 1);
    *k->stackTop++ = kerja;      // the pending call: kerja()

    ObjTugas** ekor = &hidup;
    while (*ekor != NULL) ekor = &(*ekor)->berikut;
    *ekor = tugas;
    siapkan(tugas);
    return tugas;
}

// ---------------------------------------------------------------------------
// Natives behind pustaka/asinkron.idk
// ---------------------------------------------------------------------------

Value nativeTugasJalankan(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "_tugas_jalankan() memerlukan 1 argumen");
        return KOSONG_VAL;
    }
    if (gelungJalan) {
        nativeRaise("asinkron.jalankan() tidak boleh dipanggil dari dalam tugas");
        return KOSONG_VAL;
    }
    akar = buatTugas(args[0]);
    if (akar == NULL) return KOSONG_VAL;
    push(OBJ_VAL(akar));

    char* benih = sistemAmbilLingkungan("INDK_TUGAS_ACAK");
    benihAcak = benih != NULL ? strtoull(benih, NULL, 10) : 0;
    free(benih);

    Kerja kerja = {0};
    galatLolos = KOSONG_VAL;
    gelungJalan = true;
    bool sehat = true;
    while (sehat && hidup != NULL) sehat = putaran(&kerja);
    if (!sehat) buangSemua();
    gelungJalan = false;
    free(kerja.fds);
    free(kerja.penunggu);
    free(kerja.siap);

    pop();
    if (!sehat) return KOSONG_VAL;
    if (akar->gagal || !IS_KOSONG(galatLolos)) {
        vm.nativeErrorValue = IS_KOSONG(galatLolos) ? akar->hasil : galatLolos;
        vm.nativeErrorPending = true;
        return KOSONG_VAL;
    }
    return akar->hasil;
}

// The running task, or NULL with an error pending.
static ObjTugas* tugasKini(const char* nama) {
    if (vm.tugas == NULL) {
        nativeRaise("%s hanya berlaku di dalam asinkron.jalankan()", nama);
        return NULL;
    }
    return vm.tugas;
}

static void galatTakBisaTunda(void) {
    nativeRaise("tidak bisa menunggu tugas lain di dalam panggilan balik bawaan "
                "(peta, saring, metode ajaib), generator, atau badan modul");
}

Value nativeTugasMulai(int argCount, Value* args) {
    if (argCount != 1) {
        nativeRaiseKelas(vm.galatTipe, "_tugas_mulai() memerlukan 1 argumen");
        return KOSONG_VAL;
    }
    if (tugasKini("mulai()") == NULL) return KOSONG_VAL;
    ObjTugas* tugas = buatTugas(args[0]);
    return tugas == NULL ? KOSONG_VAL : OBJ_VAL(tugas);
}

Value nativeTugasKini(int argCount, Value* args) {
    (void)argCount; (void)args;
    return vm.tugas == NULL ? KOSONG_VAL : OBJ_VAL(vm.tugas);
}

// Raise when cancelled, without giving up the turn.
Value nativeTugasPeriksa(int argCount, Value* args) {
    (void)argCount; (void)args;
    if (vm.tugas != NULL && dibatalkan(vm.tugas)) {
        nativeRaiseKelas(vm.galatDibatalkan, "tugas dibatalkan");
    }
    return KOSONG_VAL;
}

Value nativeTugasParkir(int argCount, Value* args) {
    ObjTugas* tugas = tugasKini("tunggu()");
    if (tugas == NULL) return KOSONG_VAL;
    if (dibatalkan(tugas)) {
        nativeRaiseKelas(vm.galatDibatalkan, "tugas dibatalkan");
        return KOSONG_VAL;
    }
    if (tugas->buntu) {
        nativeRaise("jalan buntu: semua tugas saling menunggu");
        return KOSONG_VAL;
    }
    if (tugas->bangun) return KOSONG_VAL;
    if (!tugasBisaTunda()) {
        galatTakBisaTunda();
        return KOSONG_VAL;
    }
    tunda(tugas, -1, 0, INFINITY);
    tugas->parkir = true;
    tugas->bolehBuntu = argCount > 0 && !isFalsey(args[0]);
    return KOSONG_VAL;
}

// _tugas_selesai(tugas): did it end (also by failing or being cancelled)?
Value nativeTugasSelesai(int argCount, Value* args) {
    if (argCount != 1 || !IS_TUGAS(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "_tugas_selesai() memerlukan tugas");
        return KOSONG_VAL;
    }
    return BOOL_VAL(AS_TUGAS(args[0])->status == TUGAS_SELESAI);
}

Value nativeTugasBangunkan(int argCount, Value* args) {
    if (argCount != 1 || !IS_TUGAS(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "_tugas_bangunkan() memerlukan tugas");
        return KOSONG_VAL;
    }
    ObjTugas* tugas = AS_TUGAS(args[0]);
    // Not parked: it will look at the condition again before it parks.
    if (tugas->status != TUGAS_MENUNGGU || !tugas->parkir) return KOSONG_VAL;
    tugas->bangun = true;
    siapkan(tugas);
    return KOSONG_VAL;
}

Value nativeTugasBatalkan(int argCount, Value* args) {
    if (argCount < 1 || argCount > 2 || !IS_TUGAS(args[0]) ||
        (argCount == 2 && !IS_INT(args[1]))) {
        nativeRaiseKelas(vm.galatTipe, "_tugas_batalkan() memerlukan (tugas [, lingkup])");
        return KOSONG_VAL;
    }
    ObjTugas* tugas = AS_TUGAS(args[0]);
    if (tugas->status == TUGAS_SELESAI) return KOSONG_VAL;
    for (int i = 0; i < tugas->lingkupCount; i++) {
        if (argCount == 2 ? tugas->lingkup[i].id != AS_INT(args[1]) : i > 0) continue;
        tugas->lingkup[i].batal = true;
    }
    if (tugas->status == TUGAS_MENUNGGU && dibatalkan(tugas)) siapkan(tugas);
    return KOSONG_VAL;
}

Value nativeTugasLingkupMasuk(int argCount, Value* args) {
    if (argCount != 3 || !IS_STRING(args[0]) || !(IS_KOSONG(args[1]) || IS_NUMBER(args[1]))) {
        nativeRaiseKelas(vm.galatTipe, "_tugas_lingkup_masuk() memerlukan (nama, detik, lindung)");
        return KOSONG_VAL;
    }
    ObjTugas* tugas = tugasKini(AS_CSTRING(args[0]));
    if (tugas == NULL) return KOSONG_VAL;
    // Without a deadline it is a kelompok(), which must be able to wait for its
    // children; refuse now rather than after they have started.
    if (IS_KOSONG(args[1]) && !tugasBisaTunda()) {
        galatTakBisaTunda();
        return KOSONG_VAL;
    }
    double tenggat = INFINITY;
    if (IS_NUMBER(args[1])) tenggat = jamMonoton() + AS_NUMBER(args[1]);
    if (!tambahLingkup(tugas, tenggat, !isFalsey(args[2]))) {
        nativeRaise("asinkron: kehabisan memori");
        return KOSONG_VAL;
    }
    return INT_VAL(tugas->lingkup[tugas->lingkupCount - 1].id);
}

// Leave the scope (and any scope opened inside it that was not left). True
// when this scope was cancelled.
Value nativeTugasLingkupKeluar(int argCount, Value* args) {
    if (argCount != 1 || !IS_INT(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "_tugas_lingkup_keluar() memerlukan bulat");
        return KOSONG_VAL;
    }
    ObjTugas* tugas = vm.tugas;
    for (int i = tugas == NULL ? 0 : tugas->lingkupCount - 1; i > 0; i--) {
        if (tugas->lingkup[i].id != AS_INT(args[0])) continue;
        tugas->lingkupCount = i;
        return BOOL_VAL(tugas->lingkup[i].batal);
    }
    return BOOL_VAL(false);
}
