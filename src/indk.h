// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// indk.h — API embedding C untuk Indonesiaku.
//
// Satu-satunya header yang perlu di-#include oleh program C yang ingin
// menjalankan Indonesiaku di dalam prosesnya sendiri.
//
// BATAS YANG DISADARI (lihat K22 di docs/ANALISIS/03_KEPUTUSAN_DESAIN.md):
//
//   1. SATU RUNTIME PER PROSES. VM disimpan sebagai variabel global tunggal
//      (`VM vm` di src/vm.c), jadi tidak ada handle seperti `lua_State*`.
//      Memanggil indk_mulai() dua kali tanpa indk_selesai() di antaranya
//      adalah kesalahan pemakaian.
//   2. TIDAK AMAN UNTUK BANYAK UTAS. VM ini satu utas dan tidak punya kunci.
//      Jangan panggil fungsi mana pun di sini dari dua utas sekaligus.
//
// Keduanya adalah batas desain yang dipilih sadar, bukan cacat sementara:
// menghilangkannya menuntut mengalirkan pointer VM ke hampir seluruh
// vm.c/compiler.c/native.c.
//
// Yang dijamin stabil, kepemilikan memori, dan aturan utas: docs/KEBIJAKAN_ABI.md.

#ifndef INDK_H
#define INDK_H

#include <stdbool.h>
#include <stddef.h>

#include "value.h"

// Versi API, terpisah dari versi bahasa (INDK_VERSION). MAYOR naik bila program
// lama bisa rusak, MINOR naik bila ada tambahan. Header 1.0 (v1.5.0 sampai v1.8.0)
// belum punya makro ini, jadi `#ifndef INDK_API_VERSI` berarti 1.0.
#define INDK_API_MAYOR 1
#define INDK_API_MINOR 1
#define INDK_API_VERSI (INDK_API_MAYOR * 1000 + INDK_API_MINOR)

#ifdef __cplusplus
extern "C" {
#endif

// Hasil eksekusi. Sengaja dipisahkan dari InterpretResult internal supaya
// permukaan publik tidak ikut berubah bila enum internal ditata ulang.
typedef enum {
    INDK_OK = 0,
    INDK_GALAT_KOMPILASI = 1,
    INDK_GALAT_RUNTIME = 2
} IndkHasil;

// Tanda tangan fungsi C yang bisa didaftarkan sebagai builtin.
// Sama persis dengan NativeFn internal; alias supaya pemakai tidak perlu
// menyertakan object.h secara langsung.
// `argumen` dan Value ber-IS_OBJ di dalamnya hanya berlaku selama pemanggilan:
// jangan disimpan. Mengembalikan salah satunya aman.
typedef Value (*IndkFungsiC)(int jumlah, Value* argumen);

// Menyiapkan runtime. Wajib dipanggil sebelum fungsi lain mana pun.
void indk_mulai(void);

// Merobohkan runtime dan membebaskan seluruh memorinya.
void indk_selesai(void);

// Versi pustaka (INDK_VERSION), mis. "1.10.0".
const char* indk_versi(void);

// INDK_API_VERSI milik libindk.a yang tertaut. Boleh dipanggil kapan saja.
int indk_api_versi(void);

// Benar bila libindk.a yang tertaut memenuhi header yang dipakai mengompilasi
// program ini: mayor sama, minor tidak lebih lama.
static inline bool indk_api_cocok(void) {
    return indk_api_versi() / 1000 == INDK_API_MAYOR &&
           indk_api_versi() >= INDK_API_VERSI;
}

// Menjalankan kode sumber Indonesiaku. Dari dalam fungsi C yang sedang
// dipanggil skrip, fungsi ini, indk_jalankan_berkas(), dan
// indk_daftar_fungsi() ditolak (INDK_GALAT_RUNTIME / tidak mendaftar).
IndkHasil indk_jalankan(const char* sumber);

// Menjalankan berkas .idk; `jalur` dalam UTF-8. Mengembalikan
// INDK_GALAT_KOMPILASI bila berkas tidak terbaca atau memuat bita NUL.
IndkHasil indk_jalankan_berkas(const char* jalur);

// Mendaftarkan fungsi C sebagai builtin global bernama `nama`.
// Harus dipanggil setelah indk_mulai() dan sebelum kode yang memakainya.
void indk_daftar_fungsi(const char* nama, IndkFungsiC fungsi);

// Menyalin representasi teks sebuah variabel global skrip ke `keluar`.
// Mengembalikan false bila nama tidak ada; isi `keluar` lalu tidak disentuh.
// Hasil selalu ber-NUL dan dipotong bila melebihi `maks`.
bool indk_ambil_global_teks(const char* nama, char* keluar, size_t maks);

#ifdef __cplusplus
}
#endif

#endif
