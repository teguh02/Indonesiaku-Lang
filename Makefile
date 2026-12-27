# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Makefile untuk Bahasa Pemrograman Indonesiaku

CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -Isrc -Isrc/vendor/mbedtls/include \
         -DMBEDTLS_USER_CONFIG_FILE='"mbedtls_user_config.h"'
LDFLAGS = -lm
RANLIB ?= ranlib
NM ?= nm

# Tambahan flag dari pemanggil, mis. EXTRA_CFLAGS=-march=x86-64 saat rilis.
# Pakai ini, JANGAN 'make CFLAGS=...': variabel di baris perintah menimpa
# seluruh CFLAGS di atas sehingga -O2/-Isrc ikut hilang.
CFLAGS += $(EXTRA_CFLAGS)

# Windows executable extension
ifeq ($(OS),Windows_NT)
    EXE = .exe
    RM = del /Q
    RMDIR = rmdir /S /Q
    # On Windows, del requires backslash paths; / is parsed as a switch.
    CLEAN = del /Q src\*.o src\vendor\mbedtls\library\*.o src\vendor\miniz\*.o $(TARGET) 2>NUL & exit 0
    # Winsock for TCP sockets (soket_* natives).
    # bcrypt: mbedTLS mengambil entropi lewat BCryptGenRandom di Windows
    # (library/entropy_poll.c). Tanpa ini link gagal dengan
    # "undefined reference to `BCryptGenRandom'" -- dan hanya di Windows,
    # jadi build Linux/macOS yang hijau tidak membuktikan apa pun.
    LDFLAGS += -lws2_32 -lbcrypt
else
    EXE =
    RM = rm -f
    RMDIR = rm -rf
    CLEAN = rm -f $(OBJECTS) $(TARGET)
endif

TARGET = indk$(EXE)

# mbedTLS yang di-vendor (src/vendor/mbedtls). Dikumpulkan dengan wildcard
# karena jumlahnya 108 berkas dan daftar manual pasti basi saat versi dinaikkan
# lewat tools/vendor_mbedtls.sh.
MBEDTLS_SOURCES = $(wildcard src/vendor/mbedtls/library/*.c)
MBEDTLS_OBJECTS = $(MBEDTLS_SOURCES:.c=.o)

SOURCES = src/main.c \
          src/indk_api.c \
          src/chunk.c \
          src/compiler.c \
          src/debug.c \
          src/format.c \
          src/memory.c \
          src/native.c \
          src/db.c \
          src/periksa.c \
          src/pola.c \
          src/kripto.c \
          src/kompres.c \
          src/arsip.c \
          src/tugas.c \
          src/arsip_buat.c \
          src/aliran.c \
          src/sistem.c \
          src/sqlite3.c \
          src/tls.c \
          src/object.c \
          src/scanner.c \
          src/table.c \
          src/value.c \
          src/vm.c

# miniz (src/vendor/miniz, lihat PROVENANCE.md): zlib/gzip/ZIP untuk Fase 23.
# Dikompilasi lewat src/miniz_bungkus.c yang memasang makro fitur untuk
# fseeko/ftello (GCC 14 menolak deklarasi implisit di bawah -std=c11).
MINIZ_OBJECTS = src/miniz_bungkus.o

OBJECTS = $(SOURCES:.c=.o) $(MBEDTLS_OBJECTS) $(MINIZ_OBJECTS)

# All headers. Because this project uses a single-pass, tightly-coupled design
# where almost every .c includes many headers, treat every header as a
# dependency of every object. This is coarse but prevents stale builds after a
# header change (the previous rule had no header deps, causing silent
# miscompiles when only .h files changed).
HEADERS = $(wildcard src/*.h)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo Build berhasil! Jalankan dengan: ./$(TARGET) atau ./$(TARGET) file.idk

# Pustaka statis untuk API embedding C (src/indk.h). Objek yang sama dengan
# biner, dikurangi src/main.o -- main() milik program pemakai, bukan milik
# pustaka; menyertakannya membuat penautan bentrok dengan main() mereka.
LIB_OBJECTS = $(filter-out src/main.o,$(OBJECTS))

libindk.a: $(LIB_OBJECTS)
	@rm -f $@
	@# Objek ditambahkan BERTAHAP lewat xargs, bukan satu baris 'ar rcs'.
	@# Dua alasan nyata, keduanya hanya muncul di macOS:
	@#  1. ada basename ganda (src/debug.o dan mbedtls/library/debug.o);
	@#     BSD ar memakai nama anggota, bukan jalur, sehingga perilakunya
	@#     berbeda dari GNU ar;
	@#  2. 'ar rcs' satu baris di runner macOS menghasilkan arsip 96 bita
	@#     berisi NOL objek tanpa pesan galat apa pun.
	@# stderr ar sengaja TIDAK dibungkam supaya kegagalan terlihat.
	printf '%s\n' $(LIB_OBJECTS) | xargs $(AR) rc $@
	-@$(RANLIB) $@ 2>/dev/null || true
	@# Penjaga: arsip yang terbentuk tapi kosong adalah kegagalan DIAM --
	@# penautan baru meledak jauh kemudian di program pemakai. Lebih baik
	@# build yang merah di sini.
	@"$(NM)" $@ 2>/dev/null | grep -q indk_jalankan || { \
		echo "GALAT: libindk.a terbentuk tanpa simbol API." >&2; \
		echo "  anggota: $$("$(AR)" t $@ 2>/dev/null | wc -l)" >&2; \
		exit 1; }
	@echo "libindk.a siap. Kompilasi: cc prog.c libindk.a -Isrc -lm"

SQLITE_FLAGS = -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_DQS=0 -DSQLITE_THREADSAFE=0 -DSQLITE_DEFAULT_MEMSTATUS=0

# Preserve upstream bytes and suppress only vendor warnings. Keep sanitizer flags.
src/sqlite3.o: src/sqlite3.c src/sqlite3.h
	$(CC) $(filter-out -Wall -Wextra,$(CFLAGS)) $(SQLITE_FLAGS) -c $< -o $@

# Sama seperti sqlite3: byte upstream dipertahankan, hanya warning vendor yang
# diredam. Aturan ini TIDAK boleh ikut $(HEADERS) -- header kita tidak relevan
# bagi mbedTLS dan akan memaksa 108 berkas dikompilasi ulang setiap edit.
src/vendor/mbedtls/library/%.o: src/vendor/mbedtls/library/%.c
	$(CC) $(filter-out -Wall -Wextra,$(CFLAGS)) -c $< -o $@

# miniz: byte upstream dipertahankan, hanya warning vendor yang diredam.
src/miniz_bungkus.o: src/miniz_bungkus.c src/vendor/miniz/miniz.c src/vendor/miniz/miniz.h
	$(CC) $(filter-out -Wall -Wextra,$(CFLAGS)) -c $< -o $@

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	$(CLEAN)

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	./$(TARGET) examples/hello.idk

.PHONY: all clean run test
