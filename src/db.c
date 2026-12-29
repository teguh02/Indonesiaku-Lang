// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

#include <limits.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "native.h"
#include "vm.h"
#include "tugas.h"
#include "sqlite3.h"

#define DB_EXACT_INT 9007199254740992LL

static Value dbError(sqlite3* db) {
    nativeRaiseKelas(vm.galatNilai, "SQLite: %s", sqlite3_errmsg(db));
    return KOSONG_VAL;
}

// A transaction belongs to the asinkron task that opened it. That task may wait
// in the middle of it; another task writing through the same handle would
// silently join it and lose its work on ROLLBACK, and closing the handle would
// roll it back. SQLite itself knows whether one is open, so a plain "BEGIN" or
// "SAVEPOINT" counts too. Outside tasks nobody can interleave: no owner.
static bool dbTransaksiTugasLain(ObjDb* db) {
    // Used outside tasks: whoever does that has taken the transaction over.
    if (vm.tugas == NULL || sqlite3_get_autocommit(db->db)) db->pemilik = NULL;
    if (db->pemilik == NULL || db->pemilik == vm.tugas ||
        db->pemilik->status == TUGAS_SELESAI) {
        return false;
    }
    nativeRaiseKelas(vm.galatNilai,
                     "db: handle sedang dipakai transaksi tugas lain; "
                     "buka satu handle untuk tiap tugas");
    return true;
}

static bool dbMilikTugasIni(ObjDb* db) {
    if (dbTransaksiTugasLain(db)) return false;
    if (db->pemilik == NULL || db->pemilik == vm.tugas) return true;
    // Nobody is left to end it. Undo it as closing the handle would, but say so.
    if (sqlite3_exec(db->db, "ROLLBACK", NULL, NULL, NULL) != SQLITE_OK) {
        dbError(db->db);
        return false;
    }
    db->pemilik = NULL;
    nativeRaiseKelas(vm.galatNilai,
                     "db: transaksi dibatalkan karena tugasnya selesai tanpa menutupnya");
    return false;
}

// After any statement: remember who opened the transaction that is now open.
static void dbCatatPemilik(ObjDb* db, bool sudahTerbuka) {
    if (sqlite3_get_autocommit(db->db)) db->pemilik = NULL;
    else if (!sudahTerbuka) db->pemilik = vm.tugas;
}

static ObjDb* dbHandle(int count, Value* args, int min, int max) {
    if (count < min || count > max || !IS_DB(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "db: jumlah argumen atau handle tidak valid");
        return NULL;
    }
    ObjDb* db = AS_DB(args[0]);
    if (db->db == NULL) {
        nativeRaiseKelas(vm.galatNilai, "db: handle sudah ditutup");
        return NULL;
    }
    // A repeat after waiting for a lock: a task cancelled meanwhile must not
    // write, even if the lock is free now.
    if (vm.tugas != NULL && vm.tugas->tenggatSoket != 0) {
        nativeTugasPeriksa(0, NULL);
        if (vm.nativeErrorPending) return NULL;
    }
    if (!dbMilikTugasIni(db)) return NULL;
    db->terkunci = false;
    return db;
}

static bool dbText(Value value) {
    if (!IS_STRING(value)) {
        nativeRaiseKelas(vm.galatTipe, "db: SQL/jalur harus teks");
        return false;
    }
    ObjString* s = AS_STRING(value);
    if (memchr(s->chars, '\0', (size_t)s->length) != NULL) {
        nativeRaiseKelas(vm.galatNilai, "db: SQL/jalur tidak boleh mengandung NUL");
        return false;
    }
    return true;
}

Value nativeFnDbBuka(int count, Value* args) {
    if (count != 1) {
        nativeRaiseKelas(vm.galatTipe, "db_buka() memerlukan 1 argumen");
        return KOSONG_VAL;
    }
    if (!dbText(args[0])) return KOSONG_VAL;
    ObjDb* db = newDb();
    push(OBJ_VAL(db));
    int rc = sqlite3_open_v2(AS_CSTRING(args[0]), &db->db,
                           SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    if (rc != SQLITE_OK) {
        dbError(db->db);
        sqlite3_close_v2(db->db);
        db->db = NULL;
        pop();
        return KOSONG_VAL;
    }
    pop();
    return OBJ_VAL(db);
}

Value nativeFnDbTutup(int count, Value* args) {
    if (count != 1 || !IS_DB(args[0])) {
        nativeRaiseKelas(vm.galatTipe, "db_tutup() memerlukan handle db");
        return KOSONG_VAL;
    }
    ObjDb* db = AS_DB(args[0]);
    if (db->db != NULL) {
        if (dbTransaksiTugasLain(db)) return KOSONG_VAL;
        int rc = sqlite3_close_v2(db->db);
        if (rc != SQLITE_OK) return dbError(db->db);
        db->db = NULL;
    }
    return KOSONG_VAL;
}

// SQLite has no queue of lock waiters: each one polls. Its own busy_timeout
// handler polls every 100 ms, but a busy writer such as an antrean worker frees
// the lock for only a few ms between two commits, so on a slow disk the other
// process lost every poll for 5 seconds and died with "database is locked".
// The interval is random, 1..DB_POLL_MAX_MS: a fixed one can fall in step with a
// writer that locks at a steady rhythm and miss the gap every single time.
#define DB_POLL_MAX_MS 5
#define DB_POLL_COUNTED_MAX_MS 100

static sqlite3_int64 dbClockMs(void) {
    sqlite3_vfs* vfs = sqlite3_vfs_find(NULL);
    sqlite3_int64 now = 0;
    vfs->xCurrentTimeInt64(vfs, &now);
    return now;
}

static int dbNap(void) {
    unsigned char random;
    sqlite3_randomness(1, &random);
    return 1 + random % DB_POLL_MAX_MS;
}

static int dbBusyHandler(void* data, int tries) {
    ObjDb* db = (ObjDb*)data;
    // Sleeping here would stop every task, among them the one that holds the
    // lock. Give up instead and let dbWaitLock() suspend this task only.
    if (db->waitLimit > 0 && tugasBisaTunda()) {
        db->terkunci = true;
        return 0;
    }
    if (tries == 0) db->waited = 0;
    int left = db->waitLimit - db->waited;
    if (left <= 0) return 0;
    int nap = dbNap();
    if (nap > left) nap = left;
    // Measured, because Windows rounds a short sleep up to about 15 ms. The clock
    // is wall time, so clamp each step: setting it must not end or extend a wait.
    sqlite3_int64 start = dbClockMs();
    sqlite3_sleep(nap);
    sqlite3_int64 slept = dbClockMs() - start;
    if (slept < nap) slept = nap;
    if (slept > DB_POLL_COUNTED_MAX_MS) slept = DB_POLL_COUNTED_MAX_MS;
    db->waited = slept < left ? db->waited + (int)slept : db->waitLimit;
    return 1;
}

// Called last by a native that ran SQL. If the lock is what stopped it, drop the
// error and suspend: the native then runs again with the same arguments, until
// db_batas_tunggu() has passed. Repeating is safe because a statement that ends
// in SQLITE_BUSY has changed nothing: SQLite asks for the lock before the first
// change, or at commit, and then rolls an autocommit statement back (a COMMIT
// leaves its transaction open). A lock that waiting cannot free, such as two
// readers that both want to write, never reaches the busy handler and still
// fails at once.
static void dbWaitLock(ObjDb* db) {
    if (!vm.nativeErrorPending || !db->terkunci) return;
    if ((sqlite3_errcode(db->db) & 0xff) != SQLITE_BUSY) return;
    vm.nativeErrorPending = false;
    if (!tugasTungguKunci(db->waitLimit / 1000.0, dbNap() / 1000.0)) {
        vm.nativeErrorPending = true;        // still the "database is locked"
    } else if (!vm.nativeErrorPending) {
        vm.nativeErrorValue = KOSONG_VAL;
    }
}

// SQLite's default busy timeout is 0: a lock held by another connection for
// even a millisecond fails the write immediately. Let callers opt into
// waiting. Deliberately a separate builtin, not an extra db_buka() argument,
// so the existing argument-count error message stays unchanged.
Value nativeFnDbBatasTunggu(int count, Value* args) {
    ObjDb* db = dbHandle(count, args, 2, 2);
    if (db == NULL) return KOSONG_VAL;
    if (!IS_INT(args[1])) {
        nativeRaiseKelas(vm.galatTipe, "db_batas_tunggu(): milidetik harus bulat");
        return KOSONG_VAL;
    }
    int64_t ms = AS_INT(args[1]);
    // Stored as a C int; narrowing silently would install a different timeout
    // than the caller asked for.
    if (ms < 0 || ms > INT_MAX) {
        nativeRaiseKelas(vm.galatNilai,
                         "db_batas_tunggu(): milidetik harus antara 0 dan %d", INT_MAX);
        return KOSONG_VAL;
    }
    db->waitLimit = (int)ms;
    if (sqlite3_busy_handler(db->db, dbBusyHandler, db) != SQLITE_OK) return dbError(db->db);
    return KOSONG_VAL;
}

// Do not prepare the tail: some PRAGMAs take effect at prepare time.
static bool dbTailEmpty(const char* tail) {
    while (*tail) {
        if (*tail == ' ' || (*tail >= '\t' && *tail <= '\r')) {
            tail++;
        } else if (tail[0] == '-' && tail[1] == '-') {
            tail += 2;
            while (*tail && *tail != '\n') tail++;
        } else if (tail[0] == '/' && tail[1] == '*') {
            tail += 2;
            while (*tail && !(tail[0] == '*' && tail[1] == '/')) tail++;
            if (*tail) tail += 2;
        } else {
            return false;
        }
    }
    return true;
}

static sqlite3_stmt* dbPrepare(sqlite3* db, Value sql, Value params) {
    if (!dbText(sql)) return NULL;
    // params: daftar or tupel (Python's sqlite3 takes a tuple too), or kosong.
    ValueArray* items = sequenceItems(params);
    if (items == NULL && !IS_KOSONG(params)) {
        nativeRaiseKelas(vm.galatTipe, "db: params harus daftar atau tupel");
        return NULL;
    }
    int count = items != NULL ? items->count : 0;
    Value* values = items != NULL ? items->values : NULL;
    // Validate every value before preparing or stepping any SQL.
    for (int i = 0; i < count; i++) {
        Value v = values[i];
        if (IS_NUMBER(v)) {
            double n = AS_NUMBER(v);
            if (!isfinite(n) || (floor(n) == n && fabs(n) > DB_EXACT_INT)) {
                nativeRaiseKelas(vm.galatNilai, "db: angka parameter di luar rentang tepat");
                return NULL;
            }
        } else if (IS_LIST(v)) {
            // BLOB: daftar bulat 0..255, mengikuti konvensi pustaka/bita.idk.
            ObjList* blob = AS_LIST(v);
            for (int j = 0; j < blob->items.count; j++) {
                Value b = blob->items.values[j];
                if (!IS_INT(b) || AS_INT(b) < 0 || AS_INT(b) > 255) {
                    // Sebut posisinya: mencari satu byte salah dalam daftar
                    // panjang tanpa indeks adalah tebak-tebakan.
                    nativeRaiseKelas(vm.galatNilai,
                                     "db: elemen bita ke-%d harus bulat 0..255", j);
                    return NULL;
                }
            }
        } else if (!IS_STRING(v) && !IS_BOOL(v) && !IS_KOSONG(v)) {
            nativeRaiseKelas(vm.galatTipe, "db: tipe parameter tidak didukung");
            return NULL;
        }
    }
    // Preflight BEFORE prepare: PRAGMA foreign_keys and similar statements
    // can mutate connection state during prepare, not just during step.
    // sqlite3_complete understands quoted semicolons and trigger bodies.
    char* text = sqlite3_mprintf("%s", AS_CSTRING(sql));
    if (text == NULL) {
        nativeRaiseKelas(vm.galatNilai, "SQLite: memori habis");
        return NULL;
    }
    bool single = true;
    // ponytail: prefix checks are quadratic for huge trigger bodies; use a
    // tokenizer only if large generated SQL becomes a supported workload.
    for (int i = 0; i < AS_STRING(sql)->length; i++) {
        if (text[i] != ';') continue;
        char saved = text[i + 1];
        text[i + 1] = '\0';
        int complete = sqlite3_complete(text);
        text[i + 1] = saved;
        if (complete) {
            single = dbTailEmpty(text + i + 1);
            break;
        }
    }
    sqlite3_free(text);
    if (!single) {
        nativeRaiseKelas(vm.galatNilai, "db: tepat satu pernyataan SQL diperlukan");
        return NULL;
    }
    sqlite3_stmt* stmt = NULL;
    const char* tail = NULL;
    if (sqlite3_prepare_v2(db, AS_CSTRING(sql), AS_STRING(sql)->length,
                           &stmt, &tail) != SQLITE_OK) {
        dbError(db);
        sqlite3_finalize(stmt);
        return NULL;
    }
    if (stmt == NULL || !dbTailEmpty(tail)) {
        nativeRaiseKelas(vm.galatNilai, "db: tepat satu pernyataan SQL diperlukan");
        goto fail;
    }
    if (sqlite3_bind_parameter_count(stmt) != count) {
        nativeRaiseKelas(vm.galatNilai, "db: jumlah parameter tidak cocok");
        goto fail;
    }
    for (int i = 1; i <= count; i++) {
        if (sqlite3_bind_parameter_name(stmt, i) != NULL) {
            nativeRaiseKelas(vm.galatNilai, "db: hanya parameter anonymous ? didukung");
            goto fail;
        }
    }
    for (int i = 0; i < count; i++) {
        Value v = values[i];
        int rc;
        if (IS_KOSONG(v)) rc = sqlite3_bind_null(stmt, i + 1);
        else if (IS_BOOL(v)) rc = sqlite3_bind_int(stmt, i + 1, AS_BOOL(v) ? 1 : 0);
        else if (IS_INT(v)) {
            rc = sqlite3_bind_int64(stmt, i + 1, (sqlite3_int64)AS_INT(v));
        } else if (IS_NUMBER(v)) {
            double n = AS_NUMBER(v);
            rc = floor(n) == n ? sqlite3_bind_int64(stmt, i + 1, (sqlite3_int64)n)
                              : sqlite3_bind_double(stmt, i + 1, n);
        } else if (IS_LIST(v)) {
            ObjList* blob = AS_LIST(v);
            // SQLITE_TRANSIENT: SQLite menyalin sendiri, karena buffer di
            // bawah ini hidup hanya sampai akhir iterasi dan daftar sumbernya
            // bisa dikumpulkan GC setelah bind.
            if (blob->items.count == 0) {
                rc = sqlite3_bind_zeroblob(stmt, i + 1, 0);
            } else {
                // ponytail: satu Value per byte boros untuk BLOB besar;
                // ganti dengan tipe byte asli saat Fase 23 menyediakannya.
                unsigned char* buf = (unsigned char*)malloc((size_t)blob->items.count);
                if (buf == NULL) {
                    nativeRaiseKelas(vm.galatNilai, "db: memori habis untuk bita");
                    goto fail;
                }
                for (int j = 0; j < blob->items.count; j++) {
                    buf[j] = (unsigned char)AS_INT(blob->items.values[j]);
                }
                rc = sqlite3_bind_blob(stmt, i + 1, buf, blob->items.count, SQLITE_TRANSIENT);
                free(buf);
            }
        } else {
            ObjString* s = AS_STRING(v);
            rc = sqlite3_bind_text(stmt, i + 1, s->chars, s->length, SQLITE_TRANSIENT);
        }
        if (rc != SQLITE_OK) {
            dbError(db);
            goto fail;
        }
    }
    return stmt;
fail:
    sqlite3_finalize(stmt);
    return NULL;
}

// K2: SQLite INTEGER is a bulat now, so the old ±2^53 restriction is gone —
// sqlite3_int64 and our int64 are the same width.
static Value dbInteger(sqlite3_int64 n) {
    return INT_VAL((int64_t)n);
}

static Value dbColumn(sqlite3_stmt* stmt, int i) {
    switch (sqlite3_column_type(stmt, i)) {
        case SQLITE_NULL: return KOSONG_VAL;
        case SQLITE_INTEGER: return dbInteger(sqlite3_column_int64(stmt, i));
        case SQLITE_FLOAT: return NUMBER_VAL(sqlite3_column_double(stmt, i));
        case SQLITE_TEXT: {
            const char* text = (const char*)sqlite3_column_text(stmt, i);
            int length = sqlite3_column_bytes(stmt, i);
            if (text == NULL) return dbError(sqlite3_db_handle(stmt));
            return OBJ_VAL(copyString(text, length));
        }
        case SQLITE_BLOB: {
            const unsigned char* data = (const unsigned char*)sqlite3_column_blob(stmt, i);
            int length = sqlite3_column_bytes(stmt, i);
            // BLOB nol byte: sqlite3_column_blob() boleh mengembalikan NULL,
            // dan itu BUKAN galat -- bedakan dari NULL kolom (ditangani di atas).
            ObjList* list = newList();
            // K19: daftar ini belum terjangkau akar mana pun, sedangkan
            // writeValueArray() di bawah mengalokasikan dan bisa memicu GC.
            push(OBJ_VAL(list));
            for (int j = 0; j < length; j++) {
                writeValueArray(&list->items, INT_VAL((int64_t)data[j]));
            }
            pop();
            return OBJ_VAL(list);
        }
        default:
            nativeRaiseKelas(vm.galatTipe, "db: tipe kolom tidak dikenal");
            return KOSONG_VAL;
    }
}

// mode: 0 executes/discards rows, 1 returns one row, 2 materializes all rows.
static Value dbQuery(int count, Value* args, int mode) {
    ObjDb* db = dbHandle(count, args, 2, 3);
    if (db == NULL) return KOSONG_VAL;
    if (count == 3 && !IS_LIST(args[2])) {
        nativeRaiseKelas(vm.galatTipe, "db: params harus daftar");
        return KOSONG_VAL;
    }
    sqlite3_stmt* stmt = dbPrepare(db->db, args[1], count == 3 ? args[2] : KOSONG_VAL);
    if (stmt == NULL) {
        dbWaitLock(db);
        return KOSONG_VAL;
    }
    bool terbuka = !sqlite3_get_autocommit(db->db);
    Value result = mode == 2 ? OBJ_VAL(newList()) : KOSONG_VAL;
    push(result);
    int rc;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (mode == 0) continue;
        ObjDict* row = newDict();
        push(OBJ_VAL(row));
        for (int i = 0; i < sqlite3_column_count(stmt); i++) {
            const char* name = sqlite3_column_name(stmt, i);
            if (name == NULL) {
                dbError(db->db);
                pop();
                goto done;
            }
            ObjString* key = copyString(name, (int)strlen(name));
            push(OBJ_VAL(key));
            Value value = dbColumn(stmt, i);
            push(value);
            if (vm.nativeErrorPending) {
                pop(); pop(); pop();
                goto done;
            }
            dictSet(row, OBJ_VAL(key), value);
            pop(); pop();
        }
        if (mode == 1) {
            result = OBJ_VAL(row);
            pop();
            pop();
            push(result);
            break;
        }
        writeValueArray(&AS_LIST(result)->items, OBJ_VAL(row));
        pop();
    }
    if (rc != SQLITE_DONE && rc != SQLITE_ROW) dbError(db->db);
done:
    rc = sqlite3_finalize(stmt);
    if (rc != SQLITE_OK && !vm.nativeErrorPending) dbError(db->db);
    dbCatatPemilik(db, terbuka);
    pop();
    if (!vm.nativeErrorPending) return result;
    dbWaitLock(db);
    return KOSONG_VAL;
}

Value nativeFnDbEksekusi(int n, Value* a) { return dbQuery(n, a, 0); }
Value nativeFnDbAmbilSatu(int n, Value* a) { return dbQuery(n, a, 1); }
Value nativeFnDbAmbilSemua(int n, Value* a) { return dbQuery(n, a, 2); }

Value nativeFnDbBarisTerpengaruh(int n, Value* a) {
    ObjDb* db = dbHandle(n, a, 1, 1);
    return db == NULL ? KOSONG_VAL : dbInteger(sqlite3_changes64(db->db));
}
Value nativeFnDbIdTerakhir(int n, Value* a) {
    ObjDb* db = dbHandle(n, a, 1, 1);
    return db == NULL ? KOSONG_VAL : dbInteger(sqlite3_last_insert_rowid(db->db));
}

static Value dbTransaction(int n, Value* a, const char* sql) {
    ObjDb* db = dbHandle(n, a, 1, 1);
    if (db == NULL) return KOSONG_VAL;
    bool terbuka = !sqlite3_get_autocommit(db->db);
    sqlite3_stmt* stmt = NULL;
    int rc = sqlite3_prepare_v2(db->db, sql, -1, &stmt, NULL);
    if (rc == SQLITE_OK) rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) dbError(db->db);
    int finish = sqlite3_finalize(stmt);
    if (finish != SQLITE_OK && !vm.nativeErrorPending) dbError(db->db);
    dbCatatPemilik(db, terbuka);
    dbWaitLock(db);
    return KOSONG_VAL;
}
Value nativeFnDbMulai(int n, Value* a) { return dbTransaction(n, a, "BEGIN"); }
Value nativeFnDbKomit(int n, Value* a) { return dbTransaction(n, a, "COMMIT"); }
Value nativeFnDbBatal(int n, Value* a) { return dbTransaction(n, a, "ROLLBACK"); }
