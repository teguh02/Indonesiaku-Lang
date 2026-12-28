#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# API embedding C (Fase 8): membuktikan libindk.a benar-benar bisa dipakai
# program C lain.
#
# Tes ini mengompilasi DAN menjalankan contoh nyata, bukan sekadar memeriksa
# berkas header ada. Pelajaran berulang di repo ini: dokumen yang menjanjikan
# sesuatu yang tidak pernah dieksekusi akan basi diam-diam.
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$AKAR" || exit 1

TMP="$(mktemp -d)"
# Git Bash: jalur POSIX tidak dikenal oleh program Windows. Konversi sejak
# awal, bukan setelah CI merah (pelajaran dari templat_cache.sh & sandbox.sh).
if command -v cygpath >/dev/null 2>&1; then
    TMP="$(cygpath -m "$TMP")"
fi
GAGAL=0
bersihkan() { rm -rf "$TMP"; }
trap bersihkan EXIT

ok()    { echo "  ok   $1"; }
gagal() { echo "  GAGAL $1"; GAGAL=$((GAGAL+1)); }

CC="${CC:-cc}"
if ! command -v "$CC" >/dev/null 2>&1; then
    echo "  LEWAT embedding: tidak ada kompiler C ($CC)"
    exit 0
fi

# EMBED_FLAGS: flag host tambahan, mis. sanitizer yang sama dengan libindk.a.
INC="-Isrc -Isrc/vendor/mbedtls/include ${EMBED_FLAGS:-}"

# Windows menaut soket dan kripto dari pustaka sistem terpisah; tanpa ini
# penautan gagal dengan undefined reference ke __imp_WSAStartup dkk.
# Nilai ini sengaja sama dengan LDFLAGS di Makefile.
TAUT="-lm"
case "$(uname -s 2>/dev/null)" in
    MINGW*|MSYS*|CYGWIN*) TAUT="-lm -lws2_32 -lbcrypt" ;;
esac

# --- 1. libindk.a terbentuk -------------------------------------------------
if "${MAKE:-make}" -s libindk.a >/dev/null 2>&1 && [ -f libindk.a ]; then
    ok "libindk.a terbentuk"
else
    gagal "libindk.a gagal dibangun"
    echo "FAILED=$GAGAL"; exit 1
fi

# libindk.a tidak boleh memuat main(): kalau ikut, program pemakai bentrok
# saat menaut.
if "${NM:-nm}" libindk.a 2>/dev/null | grep -qE '^[0-9a-f]+ T _?main$'; then
    gagal "libindk.a memuat main() -- akan bentrok dengan main() pemakai"
else
    ok "libindk.a tidak memuat main()"
fi

# Simbol API harus benar-benar ADA di arsip. Asersi "tidak memuat main" di
# atas adalah asersi NEGATIF: arsip rusak atau tanpa indeks simbol juga
# lulus. Itu terjadi sungguhan di macOS -- dua asersi pertama hijau sementara
# penautan gagal dengan "Undefined symbols: _indk_jalankan".
if "${NM:-nm}" libindk.a 2>/dev/null | grep -qE '^[0-9a-f]+ T _?indk_jalankan$'; then
    ok "libindk.a mengekspor simbol API"
else
    gagal "libindk.a tidak mengekspor indk_jalankan"
    # Arsip terbentuk tapi kosong adalah kegagalan DIAM: ia lulus kedua
    # asersi di atas dan baru meledak saat penautan. Sudah terjadi sungguhan
    # di macOS (arsip 96 bita, 0 objek), jadi anggotanya ikut dicetak.
    ls -l libindk.a 2>&1 | sed 's/^/      /'
    echo "      anggota: $("${AR:-ar}" t libindk.a 2>/dev/null | wc -l)"
    echo "      indk_api.o di arsip: $("${AR:-ar}" t libindk.a 2>/dev/null | grep -c indk_api)"
fi

# --- 2. contoh resmi terkompilasi dan jalan --------------------------------
if "$CC" examples/embed/halo.c libindk.a $INC $TAUT -o "$TMP/halo" 2>"$TMP/cc.log"; then
    ok "examples/embed/halo.c terkompilasi"
else
    gagal "examples/embed/halo.c gagal kompilasi"
    sed 's/^/      /' "$TMP/cc.log"
fi

if [ -x "$TMP/halo" ]; then
    KELUARAN="$("$TMP/halo" 2>"$TMP/halo.err" | tr -d '\r'; exit "${PIPESTATUS[0]}")" ||
        { gagal "halo berhenti dengan galat"; tail -20 "$TMP/halo.err"; }
    # 42 bulat, bukan 42.0: fungsi C wajib bisa mengembalikan VAL_INT.
    if echo "$KELUARAN" | grep -qx '42'; then
        ok "fungsi C terpanggil dari Indonesiaku, bilangan bulat terjaga"
    else
        gagal "keluaran tak sesuai: $KELUARAN"
    fi
    if echo "$KELUARAN" | grep -q 'global pesan: halo dari Indonesiaku'; then
        ok "indk_ambil_global_teks membaca global skrip"
    else
        gagal "global tidak terbaca"
    fi
fi

# --- 3. program uji sendiri: nilai balik dan isolasi galat -----------------
cat > "$TMP/uji.c" <<'EOF'
#include <stdio.h>
#include <string.h>
#include "indk.h"

static Value selalu_tujuh(int jumlah, Value* argumen) {
    (void)jumlah; (void)argumen;
    return INT_VAL(7);
}

/* Dari dalam fungsi C: menjalankan kode dan mendaftarkan fungsi ditolak tanpa
   merusak VM; membaca global tetap boleh. */
static Value bersarang(int jumlah, Value* argumen) {
    (void)jumlah; (void)argumen;
    char b[16] = "";
    int a = (int)indk_jalankan("cetak(\"bersarang\")");
    int f = (int)indk_jalankan_berkas("examples/hello.idk");
    indk_daftar_fungsi("gelap", selalu_tujuh);
    bool ada = indk_ambil_global_teks("x", b, sizeof b);
    printf("H%d%d%d%s\n", a, f, ada ? 1 : 0, b);
    return INT_VAL(5);
}

int main(void) {
    indk_mulai();

    /* sumber sah -> OK */
    printf("A%d\n", (int)indk_jalankan("variabel x = 1"));

    /* sintaks salah -> GALAT_KOMPILASI, proses TIDAK mati */
    printf("B%d\n", (int)indk_jalankan("fungsi {{{"));

    /* galat runtime -> GALAT_RUNTIME, proses TIDAK mati */
    printf("C%d\n", (int)indk_jalankan("naikkan GalatNilai(\"x\")"));

    /* fungsi C terdaftar benar-benar dipanggil */
    indk_daftar_fungsi("selalu_tujuh", selalu_tujuh);
    indk_jalankan("hasil = selalu_tujuh()");
    char buf[64];
    if (indk_ambil_global_teks("hasil", buf, sizeof buf)) printf("D%s\n", buf);
    else printf("Dtidak-ada\n");

    /* global yang tidak ada -> false */
    printf("E%d\n", indk_ambil_global_teks("tidak_ada_ini", buf, sizeof buf) ? 1 : 0);

    /* pemotongan aman: buffer kecil tidak boleh meluap */
    indk_jalankan("panjangsekali = \"abcdefghijklmnopqrstuvwxyz\"");
    char kecil[5];
    indk_ambil_global_teks("panjangsekali", kecil, sizeof kecil);
    printf("F%s|%d\n", kecil, (int)strlen(kecil));

    /* closure yang disimpan sebelum galat tak tertangkap tetap memegang
       variabelnya, juga yang dibagi dua closure */
    printf("N%d\n", (int)indk_jalankan(
        "fungsi buat() {\n variabel t = \"rahasia\" * 50\n variabel n = 0\n"
        " global baca, naik\n baca = fungsi() { kembalikan [t, n] }\n"
        " naik = fungsi() { nonlokal n\n n = n + 1 }\n naikkan GalatNilai\n}\nbuat()"));
    indk_jalankan("sampah = [\"x\" * 300, \"y\" * 300, [1, 2], {\"a\": 1}]\nnaik()\nnaik()\n"
                  "utuh = baca() == [\"rahasia\" * 50, 2]");
    if (indk_ambil_global_teks("utuh", buf, sizeof buf)) printf("O%s\n", buf);

    indk_daftar_fungsi("bersarang", bersarang);
    printf("I%d\n", (int)indk_jalankan("fungsi f(n) {\n y = bersarang()\n kembalikan n + y\n}\nz = f(10)"));
    if (indk_ambil_global_teks("z", buf, sizeof buf)) printf("J%s\n", buf);
    printf("K%d\n", (int)indk_jalankan("gelap()"));
    indk_daftar_fungsi("terang", selalu_tujuh);
    printf("L%d\n", (int)indk_jalankan("terang()"));

    indk_selesai();

    printf("M%d\n", indk_ambil_global_teks("x", buf, sizeof buf) ? 1 : 0);

    /* siklus kedua di proses yang sama harus bersih */
    indk_mulai();
    printf("G%d\n", (int)indk_jalankan("cetak(\"siklus2\")"));
    indk_selesai();
    return 0;
}
EOF

if "$CC" "$TMP/uji.c" libindk.a $INC $TAUT -o "$TMP/uji" 2>"$TMP/cc2.log"; then
    ok "program uji terkompilasi"
    # Kode keluar ikut diperiksa: kebocoran atau crash di indk_selesai() baru
    # muncul sesudah semua baris hasil tercetak.
    HASIL="$("$TMP/uji" 2>"$TMP/uji.err" | tr -d '\r'; exit "${PIPESTATUS[0]}")" ||
        { gagal "program uji berhenti dengan galat"; tail -20 "$TMP/uji.err"; }
    periksa() {
        if echo "$HASIL" | grep -qx "$1"; then ok "$2"
        else gagal "$2 (dapat: $(echo "$HASIL" | tr '\n' ' '))"; fi
    }
    periksa "A0" "sumber sah -> INDK_OK"
    periksa "B1" "sintaks salah -> INDK_GALAT_KOMPILASI (proses hidup)"
    periksa "C2" "galat runtime -> INDK_GALAT_RUNTIME (proses hidup)"
    periksa "D7" "fungsi C terdaftar dipanggil dari skrip"
    periksa "E0" "global tak dikenal -> false"
    periksa "Fabcd|4" "pemotongan buffer aman"
    periksa "N2" "galat tak tertangkap dengan closure di global"
    periksa "Obenar" "closure dari sebelum galat tetap memegang variabelnya"
    periksa "H2211" "dari dalam fungsi C: jalankan ditolak, global terbaca"
    periksa "I0" "skrip luar selesai normal setelah penolakan"
    periksa "J15" "stack skrip luar utuh setelah penolakan"
    periksa "K2" "pendaftaran dari dalam fungsi C ditolak"
    periksa "L0" "pendaftaran di luar skrip kembali diterima"
    periksa "M0" "global setelah indk_selesai -> false"
    periksa "G0" "mulai/selesai dua siklus tetap jalan"
else
    gagal "program uji gagal kompilasi"
    sed 's/^/      /' "$TMP/cc2.log"
fi

# --- 3b. indk_jalankan_berkas membaca berkas seperti `indk berkas.idk` -------
# Jalurnya ditulis di kode C, bukan lewat argumen: main() di Windows menerima
# argumen dalam code page ANSI.
mkdir -p "$TMP/berkas/日本 é"
printf '\357\273\277n = 1\r\ncetak("bom")\r\n' > "$TMP/berkas/bom.idk"
printf 'cetak(panjang("""a\r\nb\rc"""))\r\n' > "$TMP/berkas/crlf.idk"
printf 'cetak("unicode")\n' > "$TMP/berkas/日本 é/skrip ü.idk"
printf 'cetak("awal")\n\000cetak("ekor")\n' > "$TMP/berkas/nul.idk"
: > "$TMP/berkas/kosong.idk"
{ seq -f "# %08g pengisi" 3000; echo 'cetak("besar")'; } > "$TMP/berkas/besar.idk"
cat > "$TMP/berkas.c" <<'EOF'
#include <stdio.h>
#include "indk.h"
static void coba(const char* nama, const char* jalur) {
    int hasil = (int)indk_jalankan_berkas(jalur);
    printf("%s=%d\n", nama, hasil);
}
int main(void) {
    indk_mulai();
    coba("BOM", "bom.idk");
    coba("CRLF", "crlf.idk");
    coba("UNICODE", "\xe6\x97\xa5\xe6\x9c\xac \xc3\xa9/skrip \xc3\xbc.idk");
    coba("NUL", "nul.idk");
    coba("KOSONG", "kosong.idk");
    coba("BESAR", "besar.idk");
    coba("TIADA", "tidak_ada.idk");
    coba("DIREKTORI", ".");
#ifdef _WIN32
    /* host lama: jalur dari argv[] memakai code page ANSI */
    FILE* f = fopen("ansi\xe9.idk", "wb");
    if (f != NULL) {
        fputs("x = 1\n", f);
        fclose(f);
        if (indk_jalankan_berkas("ansi\xe9.idk") != INDK_OK) printf("ANSI gagal\n");
    }
#endif
    indk_selesai();
    return 0;
}
EOF
if "$CC" "$TMP/berkas.c" libindk.a $INC $TAUT -o "$TMP/uji_berkas" 2>"$TMP/cc4.log"; then
    HASIL="$(cd "$TMP/berkas" && ../uji_berkas 2>../berkas.err | tr -d '\r'; exit "${PIPESTATUS[0]}")" ||
        { gagal "uji berkas berhenti dengan galat"; tail -20 "$TMP/berkas.err"; }
    HARAP="$(printf '%s\n' bom BOM=0 5 CRLF=0 unicode UNICODE=0 NUL=1 KOSONG=0 besar BESAR=0 TIADA=1 DIREKTORI=1)"
    if [ "$HASIL" = "$HARAP" ]; then ok "indk_jalankan_berkas: BOM, CRLF, jalur Unicode, NUL, tak terbaca"
    else gagal "indk_jalankan_berkas (dapat: $(echo "$HASIL" | tr '\n' ' '))"; fi
    if grep -q 'nul.idk.*bita NUL' "$TMP/berkas.err"; then ok "bita NUL di berkas dilaporkan"
    else gagal "bita NUL tidak dilaporkan: $(cat "$TMP/berkas.err")"; fi
else
    gagal "uji berkas gagal kompilasi"; sed 's/^/      /' "$TMP/cc4.log"
fi

# --- 4. setiap blok C di panduan dikompilasi, dijalankan, dan dicocokkan ----
# Blok ```c tanpa main() dibungkus indk_mulai()/indk_selesai(); blok ```text
# sesudahnya adalah stdout yang dijanjikan panduan.
mkdir -p "$TMP/panduan"
tr -d '\r' < website/panduan/09_EMBEDDING.md | awk -v d="$TMP/panduan" '
    /^```c$/    { n++; f = sprintf("%s/%02d.c", d, n); printf "" > f; next }
    /^```text$/ { f = sprintf("%s/%02d.out", d, n); printf "" > f; next }
    /^```/      { if (f != "") close(f); f = ""; next }
    f != ""     { print > f }'
echo 'cetak("aturan dimuat")' > "$TMP/panduan/aturan.idk"
JUMLAH=0
for c in "$TMP"/panduan/*.c; do
    [ -f "$c" ] || continue
    JUMLAH=$((JUMLAH+1)); nama="blok panduan $(basename "$c" .c)"
    if ! grep -q 'int main' "$c"; then
        { printf '#include <stdio.h>\n#include "indk.h"\nint main(void) {\nindk_mulai();\n'
          cat "$c"; printf 'indk_selesai();\nreturn 0;\n}\n'; } > "$c.tmp" && mv "$c.tmp" "$c"
    fi
    if [ ! -f "${c%.c}.out" ]; then gagal "$nama tidak punya blok text berisi keluarannya"; continue; fi
    if ! "$CC" "$c" libindk.a $INC $TAUT -o "$TMP/panduan/p.exe" 2>"$TMP/cc3.log"; then
        gagal "$nama gagal kompilasi"; sed 's/^/      /' "$TMP/cc3.log"; continue
    fi
    HASIL="$(cd "$TMP/panduan" && ./p.exe 2>/dev/null | tr -d '\r'; exit "${PIPESTATUS[0]}")"; KODE=$?
    if [ "$KODE" -eq 0 ] && [ "$HASIL" = "$(cat "${c%.c}.out")" ]; then ok "$nama berjalan sesuai panduan"
    else gagal "$nama: kode $KODE, keluaran: $HASIL"; fi
done
[ "$JUMLAH" -gt 0 ] || gagal "tidak ada blok C yang ditemukan di 09_EMBEDDING.md"

echo "FAILED=$GAGAL"
[ "$GAGAL" -eq 0 ]
