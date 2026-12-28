// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// host_beku_1_0.c — program host yang "dikompilasi terhadap API 1.0".
//
// JANGAN DISUNTING, dan jangan meng-#include src/indk.h. Deklarasi di bawah
// adalah salinan beku header API 1.0 (v1.5.0 sampai v1.8.0), jadi objek dari
// berkas ini setara dengan program lama yang hanya ditaut ulang terhadap
// libindk.a baru. Selama INDK_API_MAYOR masih 1, ia wajib tetap berjalan.
// Nama tipe Value sama dengan header aslinya: UBSan clang mencocokkan tipe
// fungsi C menurut nama typedef, bukan hanya tata letaknya.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef enum { V_BOOL, V_KOSONG, V_TAKTERISI, V_DESIMAL, V_BULAT, V_OBJ } Tag;
typedef struct {
    Tag tag;
    union { bool logika; double desimal; int64_t bulat; void* objek; } isi;
} Value;
typedef enum { OK = 0, GALAT_KOMPILASI = 1, GALAT_RUNTIME = 2 } Hasil;

extern void indk_mulai(void);
extern void indk_selesai(void);
extern const char* indk_versi(void);
extern Hasil indk_jalankan(const char* sumber);
extern Hasil indk_jalankan_berkas(const char* jalur);
extern void indk_daftar_fungsi(const char* nama, Value (*fungsi)(int, Value*));
extern bool indk_ambil_global_teks(const char* nama, char* keluar, size_t maks);

// Memeriksa tag dan isi yang DITERIMA dari VM, lalu mengembalikan tiap tipe.
static Value periksa_argumen(int jumlah, Value* a) {
    bool cocok = jumlah == 5 &&
        a[0].tag == V_BOOL && a[0].isi.logika &&
        a[1].tag == V_KOSONG &&
        a[2].tag == V_DESIMAL && a[2].isi.desimal == 2.5 &&
        a[3].tag == V_BULAT && a[3].isi.bulat == INT64_MAX &&
        a[4].tag == V_OBJ && a[4].isi.objek != NULL;
    return (Value){V_BOOL, {.logika = cocok}};
}
static Value beri_kosong(int n, Value* a) { (void)n; (void)a; return (Value){V_KOSONG, {.desimal = 0}}; }
static Value beri_desimal(int n, Value* a) { (void)n; (void)a; return (Value){V_DESIMAL, {.desimal = 0.5}}; }
static Value beri_bulat(int n, Value* a) { (void)n; (void)a; return (Value){V_BULAT, {.bulat = -7}}; }
static Value kembalikan_argumen(int n, Value* a) { (void)n; return a[0]; }

static int gagal = 0;
static void harap(const char* nama, const char* nilai) {
    char teks[64] = "<tidak ada>";
    indk_ambil_global_teks(nama, teks, sizeof teks);
    if (strcmp(teks, nilai) != 0) {
        printf("GAGAL %s: dapat %s, harap %s\n", nama, teks, nilai);
        gagal = 1;
    }
}

int main(void) {
    indk_mulai();
    if (indk_versi() == NULL || indk_versi()[0] == '\0') gagal = 1;
    indk_daftar_fungsi("periksa_argumen", periksa_argumen);
    indk_daftar_fungsi("beri_kosong", beri_kosong);
    indk_daftar_fungsi("beri_desimal", beri_desimal);
    indk_daftar_fungsi("beri_bulat", beri_bulat);
    indk_daftar_fungsi("kembalikan_argumen", kembalikan_argumen);
    if (indk_jalankan("a = periksa_argumen(benar, kosong, 2.5, 9223372036854775807, \"x\")\n"
                      "b = beri_kosong()\nc = beri_desimal()\nd = beri_bulat()\n"
                      "e = kembalikan_argumen([1, {\"k\": \"v\"}])\n") != OK) gagal = 1;
    harap("a", "benar");
    harap("b", "kosong");
    harap("c", "0.5");
    harap("d", "-7");
    harap("e", "[1, {\"k\": \"v\"}]");
    if (indk_jalankan("fungsi {{{") != GALAT_KOMPILASI) gagal = 1;
    if (indk_jalankan("x = [1][9]") != GALAT_RUNTIME) gagal = 1;
    if (indk_jalankan_berkas("berkas_yang_tidak_ada.idk") != GALAT_KOMPILASI) gagal = 1;
    indk_selesai();
    puts(gagal ? "BEKU GAGAL" : "BEKU OK");
    return gagal;
}
