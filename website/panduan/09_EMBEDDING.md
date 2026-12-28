<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# 9. Embedding: Menjalankan Indonesiaku dari Program C

Indonesiaku bisa dipakai sebagai bahasa skrip **di dalam** program C Anda
sendiri — untuk berkas konfigurasi yang bisa berlogika, aturan yang boleh
diubah pengguna tanpa kompilasi ulang, atau sistem plugin sederhana.

Setiap blok C di halaman ini dikompilasi, dijalankan, dan dicocokkan dengan
keluaran yang tertulis di bawahnya oleh `tests/embedding.sh` setiap kali CI
berjalan. Potongan tanpa `main()` berjalan di antara `indk_mulai()` dan
`indk_selesai()`.

## 9.1 Membangun pustaka

```bash
make libindk.a
```

Hasilnya `libindk.a`, berisi seluruh objek `indk` **kecuali** `src/main.o` —
`main()` adalah milik program Anda.

Kompilasi program Anda terhadapnya:

```bash
cc program.c libindk.a -Isrc -Isrc/vendor/mbedtls/include -lm -o program
```

Di **Windows (MinGW)** tambahkan pustaka soket dan kripto sistem, sama seperti
`LDFLAGS` di `Makefile` — tanpa keduanya penautan gagal dengan
`undefined reference to __imp_WSAStartup`:

```bash
cc program.c libindk.a -Isrc -Isrc/vendor/mbedtls/include -lm -lws2_32 -lbcrypt -o program
```

## 9.2 Contoh terkecil

```c
#include <stdio.h>
#include "indk.h"

int main(void) {
    indk_mulai();
    indk_jalankan("cetak(\"halo dari Indonesiaku\")");
    indk_selesai();
    return 0;
}
```

```text
halo dari Indonesiaku
```

`indk_mulai()` wajib dipanggil sebelum fungsi lain, dan `indk_selesai()`
membebaskan seluruh memori runtime.

## 9.3 Memanggil fungsi C dari Indonesiaku

```c
#include "indk.h"

static Value tambah_dua(int jumlah, Value* argumen) {
    if (jumlah != 1 || !IS_NUMBER(argumen[0])) return KOSONG_VAL;
    if (IS_INT(argumen[0])) return INT_VAL(AS_INT(argumen[0]) + 2);
    return NUMBER_VAL(AS_NUMBER(argumen[0]) + 2);
}

int main(void) {
    indk_mulai();
    indk_daftar_fungsi("tambah_dua", tambah_dua);
    indk_jalankan("cetak(tambah_dua(40), tambah_dua(0.5), tambah_dua(\"x\"))");
    indk_selesai();
    return 0;
}
```

```text
42 2.5 kosong
```

> **Bulat vs pecahan.** Indonesiaku membedakan bilangan bulat (`INT_VAL`) dari
> pecahan (`NUMBER_VAL`). `NUMBER_VAL(42)` dicetak sebagai `42.0`, sedangkan
> `INT_VAL(42)` dicetak `42`. Periksa `IS_INT()` dan kembalikan tipe yang sama
> dengan masukan, supaya fungsi C Anda tidak terlihat berbeda dari operasi
> bawaan yang setara.

Aturan untuk fungsi C yang didaftarkan:

- **Periksa jumlah dan tipe argumen.** VM tidak memeriksanya untuk Anda;
  `AS_BOOL` atau `AS_NUMBER` pada tipe yang salah menghasilkan nilai sampah.
- **`argumen` hanya berlaku selama fungsi berjalan.** Jangan menyimpan
  penunjuknya, dan jangan menyimpan `Value` yang `IS_OBJ` (teks, daftar, kamus):
  GC boleh membebaskan objeknya begitu fungsi Anda kembali. Mengembalikan salah
  satu argumen apa adanya aman.
- **Yang bisa dibuat dari C baru** bulat, desimal, logika, dan `kosong`. Teks
  dan koleksi bisa diterima dan dikembalikan, tetapi isinya belum bisa dibaca
  atau dibuat lewat API publik.
- **Jangan menjalankan kode atau mendaftarkan fungsi dari dalamnya.**
  `indk_jalankan` dan `indk_jalankan_berkas` ditolak dengan
  `INDK_GALAT_RUNTIME`, `indk_daftar_fungsi` tidak mendaftar, dan
  `indk_mulai`/`indk_selesai` tidak boleh dipanggil. Membaca global tetap boleh.
- **Jangan melewati batas fungsi dengan `longjmp` atau exception C++.** Tangkap
  exception di dalam fungsi, lalu laporkan lewat nilai kembali.
- Fungsi yang memblokir akan menghentikan seluruh program Indonesiaku selama
  itu, karena semuanya berjalan di satu utas.

## 9.4 Membaca hasil kembali ke C

```c
char buf[128];
indk_jalankan("pesan = \"selesai\"");
if (indk_ambil_global_teks("pesan", buf, sizeof buf)) {
    printf("%s\n", buf);
}
```

```text
selesai
```

Fungsi ini membaca variabel global skrip, mengembalikan `false` bila namanya
tidak ada, dan selalu memotong dengan aman agar muat di `maks`. Pemotongan
dihitung dalam bita, jadi teks non-ASCII yang terpotong bisa berakhir di tengah
satu karakter.

Pembacaan **tidak pernah menjalankan `_teks_` milik pengguna**: sebuah metode
ajaib bisa menaikkan galat atau memanggil balik ke C di tengah pembacaan.

## 9.5 Galat tidak mematikan program Anda

```c
IndkHasil a = indk_jalankan("fungsi {{{");
IndkHasil b = indk_jalankan("naikkan GalatNilai");
IndkHasil c = indk_jalankan("cetak(\"masih hidup\")");
printf("%d %d %d\n", a == INDK_GALAT_KOMPILASI, b == INDK_GALAT_RUNTIME, c == INDK_OK);
```

```text
masih hidup
1 1 1
```

| Nilai | Arti |
|---|---|
| `INDK_OK` | berhasil |
| `INDK_GALAT_KOMPILASI` | sumber tidak bisa dikompilasi, atau berkas tak terbaca |
| `INDK_GALAT_RUNTIME` | galat saat berjalan (mis. `naikkan` yang tak tertangkap) |

Pesan galat tetap dicetak ke stderr seperti biasa. Bandingkan dengan `INDK_OK`
dan perlakukan nilai lain sebagai gagal: versi API berikutnya boleh menambah
kode galat.

**Yang tetap menghentikan proses Anda:** skrip yang memanggil `keluar()`, dan
kehabisan memori. Jangan menjalankan skrip tidak tepercaya di dalam proses yang
tidak boleh mati; jalankan `indk --sandbox` sebagai proses terpisah.

## 9.6 Menjalankan berkas

```c
if (indk_jalankan_berkas("aturan.idk") != INDK_OK) {
    fprintf(stderr, "aturan gagal dimuat\n");
}
```

Dengan `aturan.idk` berisi `cetak("aturan dimuat")`:

```text
aturan dimuat
```

Berkas dibaca seperti oleh `indk berkas.idk`: UTF-8, dengan atau tanpa BOM, dan
akhir baris Windows maupun Unix. Tulis jalurnya dalam UTF-8, juga di Windows.

## 9.7 Batas yang perlu Anda tahu

Dua batas ini adalah **keputusan desain** (K22), bukan cacat sementara:

1. **Satu runtime per proses.** VM disimpan sebagai variabel global tunggal,
   jadi tidak ada handle seperti `lua_State*`. Anda boleh memanggil
   `indk_mulai()` → `indk_selesai()` berkali-kali secara berurutan, tetapi
   tidak boleh punya dua runtime hidup bersamaan.
2. **Tidak aman untuk banyak utas.** VM ini satu utas dan tanpa kunci. Jangan
   memanggil fungsi mana pun dari dua utas sekaligus. Memanggil bergiliran dari
   utas berbeda boleh, asal Anda yang mengunci. `indk_versi()`,
   `indk_api_versi()`, dan `indk_api_cocok()` boleh dipanggil dari mana saja.

Menghilangkan keduanya menuntut mengalirkan pointer VM ke hampir seluruh
`vm.c`, `compiler.c`, dan `native.c` — perombakan besar yang belum dibenarkan
oleh kebutuhan nyata.

## 9.8 Versi API dan jaminan ABI

Versi API terpisah dari versi bahasa. Periksa saat kompilasi dengan makro, dan
saat berjalan dengan `indk_api_cocok()` bila program dan `libindk.a` tidak
selalu dibangun bersama:

```c
#include <stdio.h>
#include "indk.h"

#ifndef INDK_API_VERSI
#error "butuh indk.h dengan API 1.1 atau lebih baru"
#endif

int main(void) {
    if (!indk_api_cocok()) {
        fprintf(stderr, "libindk.a (API %d) tidak cocok dengan indk.h (API %d)\n",
                indk_api_versi(), INDK_API_VERSI);
        return 1;
    }
    printf("API %d.%d\n", INDK_API_MAYOR, INDK_API_MINOR);
    return 0;
}
```

```text
API 1.1
```

Selama `INDK_API_MAYOR` sama, program yang sudah dikompilasi tetap berjalan
setelah ditaut ulang dengan `libindk.a` yang lebih baru, tanpa kompilasi ulang.
`INDK_API_MINOR` naik bila ada tambahan. API `1.0` adalah header `v1.5.0`
sampai `v1.8.0`, yang belum punya makro ini.

Yang dijamin hanya nama di `src/indk.h` serta `Value`, `IS_*`, `AS_*`, dan
`*_VAL` yang dipakai di halaman ini. Simbol lain di `libindk.a` dan isi header
`src/` lainnya boleh berubah kapan saja. Dua akibat praktis:

- `libindk.a` membawa SQLite, mbedTLS, dan nama internal umum seperti `push`
  dan `compile`. Program yang mendefinisikan nama yang sama gagal ditaut.
- Kompilasi host dengan `-fshort-enums` atau `-fpack-struct` mengubah tata
  letak `Value` dan tidak didukung.

Aturan lengkapnya: [`docs/KEBIJAKAN_ABI.md`](https://github.com/teguh02/Indonesiaku-Lang/blob/main/docs/KEBIJAKAN_ABI.md).

**Kompiler host.** `tests/abi.sh` mengompilasi, menaut, dan menjalankan program
host C (C11 sampai C23) dan C++ (C++11, 17, 20). CI menjalankannya dengan GCC 12
dan 14, Clang 16 dan 18, Apple Clang, musl, dan MinGW-w64. MSVC tidak didukung.

## 9.9 Daftar lengkap API

Semuanya ada di `src/indk.h`:

| Fungsi | Guna |
|---|---|
| `indk_mulai()` | menyiapkan runtime |
| `indk_selesai()` | merobohkan runtime |
| `indk_versi()` | versi bahasa, mis. `"1.8.0"`; penunjuknya jangan dibebaskan |
| `indk_api_versi()` | versi API pustaka yang tertaut: mayor × 1000 + minor (API 1.1) |
| `indk_api_cocok()` | benar bila pustaka memenuhi header yang dipakai (API 1.1) |
| `indk_jalankan(sumber)` | menjalankan kode dari teks |
| `indk_jalankan_berkas(jalur)` | menjalankan berkas `.idk` |
| `indk_daftar_fungsi(nama, fungsi)` | mendaftarkan fungsi C sebagai builtin |
| `indk_ambil_global_teks(nama, keluar, maks)` | membaca global skrip sebagai teks |

Contoh lengkap yang bisa langsung dijalankan: `examples/embed/halo.c`.
