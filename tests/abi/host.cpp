// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// host.cpp — host C++ di atas API embedding: header terbaca sebagai C++, makro
// nilai berjalan, versi API cocok, dan pemanggilan bergiliran dari utas lain
// (satu utas pada satu waktu) sah. Dikompilasi dan dijalankan tests/abi.sh.

#include <cstdio>
#include <string>
#include <thread>

#include "indk.h"

#if INDK_API_VERSI < 1001
#error "INDK_API_VERSI harus bisa diperiksa praprosesor"
#endif

static Value kali_dua(int jumlah, Value* argumen) {
    if (jumlah != 1 || !IS_NUMBER(argumen[0])) return KOSONG_VAL;
    if (IS_INT(argumen[0])) return INT_VAL(AS_INT(argumen[0]) * 2);
    return NUMBER_VAL(AS_NUMBER(argumen[0]) * 2);
}
static Value balik(int jumlah, Value* argumen) {
    if (jumlah != 1 || !IS_BOOL(argumen[0])) return KOSONG_VAL;
    return BOOL_VAL(!AS_BOOL(argumen[0]));
}

static std::string ambil(const char* nama) {
    char teks[64];
    return indk_ambil_global_teks(nama, teks, sizeof teks) ? teks : "<tidak ada>";
}

int main() {
    if (!indk_api_cocok() || indk_api_versi() != INDK_API_VERSI) return 2;
    indk_mulai();
    indk_daftar_fungsi("kali_dua", kali_dua);
    indk_daftar_fungsi("balik", balik);
    IndkHasil hasil = INDK_GALAT_RUNTIME;
    std::thread utas([&hasil] {
        hasil = indk_jalankan("a = kali_dua(21)\nb = kali_dua(1.25)\nc = balik(salah)\nd = balik(1)");
    });
    utas.join();
    std::string semua = ambil("a") + " " + ambil("b") + " " + ambil("c") + " " + ambil("d");
    indk_selesai();
    bool lulus = hasil == INDK_OK && semua == "42 2.5 benar kosong";
    std::printf("%s\n", lulus ? "CPP OK" : ("CPP GAGAL: " + semua).c_str());
    return lulus ? 0 : 1;
}
