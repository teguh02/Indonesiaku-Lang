// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

#ifndef indonesiaku_tugas_h
#define indonesiaku_tugas_h

// Cooperative tasks (Fase 20, K23). A task is one execution context with its
// own stack; pustaka/asinkron.idk builds the public API on the _tugas_*
// natives below. Everything runs on one OS thread: tasks only switch at a
// suspension point, i.e. inside a native that would otherwise block.
//
// How a native suspends: it records what it waits for (tugasTidur,
// tugasTungguSoket, ...) and returns immediately. callValue() then leaves the
// callee and arguments on the task's stack, run() returns INTERPRET_TUNDA, and
// when the wait is over the SAME native is called again with the same
// arguments. Partial progress therefore lives in ObjTugas, never in C locals.

#include "vm.h"

// Fixed, because frames, open upvalues and 'coba' handlers point into the
// arrays. About 145 KB per task, untouched pages cost nothing.
#define TUGAS_FRAMES_MAX 256
#define TUGAS_STACK_MAX  8192

typedef enum { TUGAS_SIAP, TUGAS_MENUNGGU, TUGAS_SELESAI } StatusTugas;

// Cancel scope: batas_waktu(), kelompok() and lindungi() each open one.
typedef struct {
    int64_t id;
    bool batal;
    bool lindung;       // hides cancellation of the scopes outside it
    double tenggat;     // INFINITY = none
} LingkupTugas;

struct ObjTugas {
    Obj obj;
    KonteksVm konteks;         // stale while this task is the running one
    ObjTugas* berikut;         // list of unfinished tasks (a GC root)
    StatusTugas status;
    Value hasil;               // result, or the uncaught error when gagal
    bool gagal;
    int argTertunda;           // argument count of the call to repeat
    int64_t giliran;           // FIFO order among ready tasks
    int beruntun;              // suspension points passed without waiting

    // What the task waits for while TUGAS_MENUNGGU.
    long long fd;              // -1 = no socket
    short minat;
    double tenggat;            // INFINITY = none
    bool parkir;               // _tugas_parkir(): until _tugas_bangunkan()
    bool bolehBuntu;           // may be chosen to report a deadlock

    // Outcome of the wait, plus the progress of the native being repeated.
    // Cleared by tugasSelesaiOperasi() once that native really returns.
    bool bangun;               // timer expired or unparked
    bool habis;                // socket timeout expired
    double tenggatSoket;       // when it expires, 0 = not waiting yet
    int64_t antreSoket;        // when this operation started waiting, in turns
    bool buntu;
    char* buf;                 // malloc'd: bytes being sent or headers read
    size_t bufLen;
    size_t terkirim;
    long long fdSambung;       // connect() in progress, -1 = none
    void* alamat;              // struct addrinfo list
    void* alamatKini;          // the one being tried

    LingkupTugas* lingkup;     // [0] belongs to the task itself (batalkan)
    int lingkupCount;
    int lingkupCapacity;
};

#define IS_TUGAS(value) (IS_OBJ(value) && OBJ_TYPE(value) == OBJ_TUGAS)
#define AS_TUGAS(value) ((ObjTugas*)AS_OBJ(value))

typedef enum {
    TITIK_LANJUT,   // do the operation now
    TITIK_BERHENTI  // return KOSONG_VAL: suspended, or an error is pending
} TitikTunda;

// Every native that can suspend calls this once its arguments are valid.
// Raises GalatDibatalkan when the task is cancelled, and makes a task whose
// sockets are always ready give up its turn now and then.
TitikTunda tugasTitikTunda(void);
// True when the running code can suspend: inside a task, with no C frame of a
// callback (peta, _teks_, generator) and no half-loaded module below it.
// Otherwise natives block exactly as they do outside asinkron.
bool tugasBisaTunda(void);
void tugasTidur(double detik);
// The socket was not ready. Returns true when suspended, false when `batas`
// seconds (0 = none) have already passed.
bool tugasTungguSoket(long long fd, short minat, double batas);
// The database is locked: try again after `jeda` seconds. True when the native
// must return (suspended, or cancelled with the error pending), false when
// `batas` seconds have passed since the first try.
bool tugasTungguKunci(double batas, double jeda);
// Bytes moved: the socket timeout starts over, as SO_RCVTIMEO does per recv().
void tugasAdaKemajuan(void);
void tugasSelesaiOperasi(ObjTugas* tugas);
// Wake whoever waits for a socket that is being closed: its number may be
// reused for an unrelated connection before the next poll.
void tugasSoketDitutup(long long fd);

void tugasTandaiAkar(void);
void markKonteks(const KonteksVm* konteks);   // memory.c
void tugasBebaskan(ObjTugas* tugas);

Value nativeTugasJalankan(int argCount, Value* args);       // _tugas_jalankan(kerja)
Value nativeTugasMulai(int argCount, Value* args);          // _tugas_mulai(kerja)
Value nativeTugasKini(int argCount, Value* args);           // _tugas_kini()
Value nativeTugasPeriksa(int argCount, Value* args);        // _tugas_periksa()
Value nativeTugasParkir(int argCount, Value* args);         // _tugas_parkir(boleh_buntu)
Value nativeTugasBangunkan(int argCount, Value* args);      // _tugas_bangunkan(tugas)
Value nativeTugasSelesai(int argCount, Value* args);        // _tugas_selesai(tugas)
Value nativeTugasBatalkan(int argCount, Value* args);       // _tugas_batalkan(tugas, lingkup=0)
Value nativeTugasLingkupMasuk(int argCount, Value* args);   // _tugas_lingkup_masuk(detik, lindung)
Value nativeTugasLingkupKeluar(int argCount, Value* args);  // _tugas_lingkup_keluar(id)

#endif
