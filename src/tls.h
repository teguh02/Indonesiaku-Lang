// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// tls.h — pembungkus tipis mbedTLS untuk klien TLS.
//
// Sengaja TIDAK memperkenalkan tipe objek baru di VM. Sebagai gantinya
// ObjSocket mendapat satu pointer opsional (`tls`): bila terisi, soket itu
// terenkripsi. Akibatnya soket_baca/soket_tulis/soket_tutup yang sudah ada
// bekerja apa adanya, dan pustaka/http.idk hampir tidak berubah.
//
// Alternatifnya -- ObjTls sebagai tipe tersendiri -- menuntut tiga suntingan
// berisiko (newTls, freeObject, blackenObject; lihat AGENTS.md) plus duplikat
// baca/tulis/tutup, demi perilaku yang sama persis.
#ifndef indk_tls_h
#define indk_tls_h

#include <stdbool.h>
#include <stddef.h>

typedef struct IndkTls IndkTls;

// Melakukan handshake TLS pada soket yang SUDAH tersambung.
// `host` dipakai untuk SNI sekaligus verifikasi nama -- keduanya wajib.
// Mengembalikan NULL bila gagal dan mengisi `galat` (pesan berbahasa
// Indonesia yang menjelaskan sebabnya, mis. sertifikat kedaluwarsa).
IndkTls* indkTlsMulai(long long fd, const char* host, char* galat, size_t galatUkuran);

// Seperti indkTlsMulai, tetapi sesi yang terbentuk disimpan supaya koneksi lain
// ke server yang sama bisa meneruskannya. Dipakai kanal kendali FTPS.
IndkTls* indkTlsMulaiInduk(long long fd, const char* host, char* galat, size_t galatUkuran);

// Handshake yang meneruskan sesi `induk` (dari indkTlsMulaiInduk) ke host yang
// SAMA; host sengaja bukan parameter, sebab sesi yang diteruskan melewati
// pemeriksaan sertifikat dan hanya sah untuk nama yang dulu diverifikasi.
// Server yang menolak meneruskan mendapat handshake penuh dengan verifikasi.
IndkTls* indkTlsMulaiAnak(long long fd, const IndkTls* induk, char* galat, size_t galatUkuran);

// Mengirim close_notify tanpa membebaskan: tidak ada lagi yang akan ditulis,
// tetapi masih boleh membaca.
void indkTlsAkhiriTulis(IndkTls* tls);

// Mengembalikan jumlah bita yang dibaca, 0 bila koneksi ditutup rapi,
// -1 bila galat, -2 bila batas waktu terlampaui.
int indkTlsBaca(IndkTls* tls, char* buf, size_t ukuran);

// Mengembalikan jumlah bita tertulis, -1 bila galat, -2 bila batas waktu.
int indkTlsTulis(IndkTls* tls, const char* data, size_t panjang);

// Mengirim close_notify lalu membebaskan semuanya. Aman dipanggil dengan NULL.
void indkTlsTutup(IndkTls* tls);

#endif
