// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

#ifndef indonesiaku_vm_h
#define indonesiaku_vm_h

#include "object.h"
#include "table.h"
#include "value.h"

// Maximum call depth, matching Python's default recursion limit. The value
// stack is sized for the worst case (256 slots per frame) and lives in the
// global `vm`, so it costs static memory, not C stack.
#define FRAMES_MAX 1000
// Jumlah breakpoint maksimum untuk `indk awakutu`. Larik tetap: daftar
// breakpoint selalu kecil dan dimasukkan manusia lewat perintah.
#define DEBUG_BREAK_MAX 64
// Nesting limit for natives calling back into Indonesiaku (callFromNative):
// each level costs a C run() frame plus the native's own C frame, so the C
// stack would overflow long before FRAMES_MAX. _teks_ calling cetak(diri) is
// the classic way to get here.
#define NATIVE_CALL_MAX 200
#define STACK_MAX (FRAMES_MAX * UINT8_COUNT)
// Batas blok 'coba' aktif sekaligus. Disamakan dengan FRAMES_MAX supaya
// try-handler tidak pernah jadi batas yang lebih ketat daripada kedalaman
// rekursi itu sendiri: nilainya dulu 64, jadi `coba` di dalam fungsi
// rekursif berhenti di kedalaman 64 padahal rekursi biasa sanggup 1000.
// Biaya memorinya 24 B x 1000 = 23 KB, sepele dibanding VM yang sudah 4 MB.
#define TRY_MAX FRAMES_MAX

typedef struct {
    ObjClosure* closure;
    uint8_t* ip;
    Value* slots;
} CallFrame;

// Records an active 'coba' (try) block so a raised error can unwind to its
// 'kecuali' (catch) handler.
typedef struct {
    uint8_t* handlerIp;   // where the catch handler begins
    int frameCount;       // frame depth when the try block was entered
    Value* stackTop;      // stack top when the try block was entered
} TryHandler;

// One execution context: everything run() needs to know where it is, and
// nothing that is shared (globals, heap, pending error). Switching contexts
// means copying this struct, so it holds pointers to its arrays, never the
// arrays. The arrays must not move: frames, open upvalues and 'coba' handlers
// point into them.
typedef struct {
    CallFrame* frames;
    int framesMax;
    int frameCount;
    Value* stack;
    Value* stackLimit;     // one past the last slot
    Value* stackTop;
    TryHandler* tryHandlers;
    int tryMax;
    int tryCount;
    int nativeCallDepth;   // >0 while a native is running an Indonesiaku callback
    // Frame depth at which run() must stop and return instead of continuing.
    // 0 at top level; raised by callFromNative() so a callback invoked from C
    // returns to its C caller instead of running the rest of the program.
    int exitFrame;
    // The generator whose frame is currently executing, or NULL. OP_YIELD
    // suspends into it; saved/restored around every resume so a generator
    // iterating another generator cannot suspend the wrong one.
    ObjGenerator* currentGenerator;
    ObjUpvalue* openUpvalues;
} KonteksVm;

typedef struct ObjTugas ObjTugas;   // tugas.h

typedef struct {
    KonteksVm konteks;     // the active context, by value: no extra indirection
    ObjTugas* tugas;       // the running task, NULL outside asinkron
    bool tunda;            // the native just called wants its task suspended
    Table globals;
    Table strings;
    Table loadedModules;   // resolved path -> ObjModule
    ObjModule* mainModule; // the entry script's module ("__utama__")
    ObjString* scriptDir;  // directory of the entry script, for import search
    ObjString* initString;
    ObjString* magicNames[MAGIC_COUNT];   // K19, interned; see MAGIC_NAMES in vm.c
    ObjClass* galat;
    ObjClass* galatAritmetika;
    ObjClass* galatBagiNol;
    ObjClass* galatLuapan;
    ObjClass* galatTipe;
    ObjClass* galatNilai;
    ObjClass* galatIndeks;
    ObjClass* galatKunci;
    ObjClass* galatNama;
    ObjClass* galatPenegasan;
    ObjClass* galatAtribut;
    ObjClass* galatRekursi;
    ObjClass* hentiIterasi;
    ObjClass* galatOS;     // Python OSError
    ObjClass* galatDibatalkan;   // a cancelled task; deliberately not a Galat
    ObjClass* galatIzin;   // PermissionError: refused under --sandbox

    // Keyword argument names for the native call currently running, or NULL.
    // Only natives that opt in (see keywordNatives in vm.c) ever see these;
    // every other native still rejects keywords exactly as before.
    ObjList* nativeArgNames;
    Obj* objects;
    bool hadError;

    // Set by a native function that wants to raise a *catchable* error
    // (via nativeRaise). callValue converts it into a throwValue unwind.
    bool nativeErrorPending;
    Value nativeErrorValue;

    // Set by runtimeError() when a 'coba' handler is active: the error is
    // caught instead of aborting. interpret() unwinds to the handler and
    // resumes run() with the message as the caught value.
    bool runtimeErrorPending;
    ObjClass* runtimeErrorClass;
    char runtimeErrorMessage[512];

    // Garbage collector bookkeeping
    size_t bytesAllocated;
    size_t nextGC;
    int grayCount;
    int grayCapacity;
    Obj** grayStack;

    // `indk profil`: histogram opcode + hitung panggilan fungsi. Dimatikan
    // (profiling = false) di jalur normal, jadi run() hanya membayar satu
    // tes boolean per instruksi. Counter, bukan sampling waktu: hasilnya
    // deterministik dan tahan terhadap unwinding galat/generator.
    bool profiling;
    uint64_t opCounts[OP__COUNT];
    uint64_t callCount;

    // `indk awakutu`: debugger CLI. Dimatikan di jalur normal, jadi run()
    // hanya membayar satu tes boolean per instruksi -- sama seperti profil.
    bool debugging;
    bool debugStep;              // berhenti di instruksi berikutnya (langkah)
    int debugStepFrame;          // kedalaman frame saat 'langkah' diminta
    int debugBreakLines[DEBUG_BREAK_MAX];
    int debugBreakCount;
} VM;

typedef enum {
    INTERPRET_OK,
    INTERPRET_COMPILE_ERROR,
    INTERPRET_RUNTIME_ERROR,
    INTERPRET_TUNDA      // the running task was suspended; only tugas.c sees it
} InterpretResult;

extern VM vm;

void initVM();
void freeVM();
void defineArgs(int argc, const char* argv[], int start);
// Directory of the entry script, used as the first import search path.
void setScriptPath(const char* path);
// `indk profil`: hidupkan penghitung sebelum interpret(), lalu cetak laporan.
void mulaiProfil(void);
// `indk awakutu`: jalankan skrip di bawah kendali debugger CLI.
void mulaiAwakutu(void);
void cetakProfil(double detik);
InterpretResult interpret(const char* source);
// Path of `rel` (e.g. "paket.idk") in the standard library installed next
// to the interpreter, skipping the working directory and .indk_paket. Used
// by CLI subcommands written in Indonesiaku so a project cannot replace them.
bool vmCariPustakaInterpreter(const char* rel, char* out, size_t outSize);
// Import resolution without running anything (`indk periksa --produksi`):
// `impor nama` seen from importerDir, `impor "path"`, and the source text as
// the loader reads it (free it; NULL when unreadable).
bool vmCariModul(const char* name, const char* importerDir, char* out, size_t outSize);
bool vmCariBerkasImpor(const char* path, char* out, size_t outSize);
char* vmBacaSumber(const char* path);

// Mendaftarkan builtin dari C. Dipakai initVM() sendiri dan API embedding
// (src/indk_api.c); lihat src/indk.h.
void defineNative(const char* name, NativeFn function);

// indk uji: run top-level uji_* functions. Returns failures, or -1 if none found.
int runUnitTests(void);
void push(Value value);
Value pop();
void runtimeError(const char* format, ...);
void fatalError(const char* format, ...);
void nativeRaise(const char* format, ...);
void nativeRaiseKelas(ObjClass* klass, const char* format, ...);
// Call an Indonesiaku callable from inside a native function. `callee` and
// `argCount` arguments must already be on the VM stack (callee first); on
// success they are replaced by the single result value, which is also
// returned. Returns false after flagging the error (nativeRaise-style) when
// the call fails or raises.
bool callFromNative(int argCount, Value* result);
// Advance a generator one step: 1 = yielded (*result set), 0 = exhausted,
// -1 = raised (pending native error).
int resumeGenerator(ObjGenerator* gen, Value* result);
// For tugas.c, on the context that is installed in vm.konteks. runPendingCall
// (re)makes the call whose callee and arguments are on top of the stack and
// runs to the end of the context: INTERPRET_OK leaves the result on the stack,
// INTERPRET_TUNDA means a native suspended the task. abortKonteks clears the
// context after a failure, leaving the error pending as a native error.
InterpretResult runPendingCall(int argCount);
void abortKonteks(void);
ObjTugas* newTugas(void);
bool valueIsInstanceOf(Value value, Value klass);
bool isFalsey(Value value);
// _panjang_ of an instance, run now: 1 with *out set, 0 when it raised or
// returned an invalid length (error pending), -1 when undefined.
int instanceLengthFor(Value value, int64_t* out);
// a < b for instances, run now: 1 with *less set, 0 when _kurang_dari_ raised
// (error pending), -1 when neither operand defines an ordering.
int instanceLessFor(Value a, Value b, bool* less);
// _iter_()/_berikutnya_() run now: 1 with *result set, 0 when the method
// raised (error pending), -1 when the class does not define it.
int instanceIterFor(Value value, Value* result);
int instanceNextFor(Value value, Value* result);
bool instanceHasMagic(Value value, MagicKind kind);

// Ancestor walk (MRO when set, superclass chain otherwise). Shared with
// native.c so turunan_dari() sees multiple inheritance too.
typedef struct {
    ObjClass* klass;
    ObjClass* next;
    ObjClass* owner;
    int index;
} AncestorIter;

AncestorIter ancestors(ObjClass* klass);
bool ancestorNext(AncestorIter* it);

#endif
