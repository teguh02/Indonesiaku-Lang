#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Kebijakan ABI API embedding (docs/KEBIJAKAN_ABI.md): gagal bila simbol,
# tanda tangan, atau tata letak publik libindk.a berubah tanpa disengaja, dan
# membuktikan header serta pustakanya dipakai dari beberapa kompiler C dan C++.
#
#   bash tests/abi.sh                       kompiler yang ditemukan di mesin ini
#   ABI_CC="gcc clang" ABI_CXX="clang++" bash tests/abi.sh
#                                           kompiler wajib: yang tidak ada = GAGAL
#   ABI_FLAGS="-fsanitize=address" ...      flag tambahan untuk host
set -u
cd "$(dirname "$0")/.." || exit 1

TMP="$(mktemp -d)"
command -v cygpath >/dev/null 2>&1 && TMP="$(cygpath -m "$TMP")"
trap 'rm -rf "$TMP"' EXIT

GAGAL=0
ok()    { echo "  ok   $1"; }
gagal() { echo "  GAGAL $1"; GAGAL=$((GAGAL+1)); }

INC="-Isrc -Isrc/vendor/mbedtls/include"
TAUT="-lm"
case "$(uname -s 2>/dev/null)" in
    MINGW*|MSYS*|CYGWIN*) TAUT="-lm -lws2_32 -lbcrypt" ;;
esac
FLAGS="${ABI_FLAGS:-}"

# pilih KANDIDAT...: yang ada di PATH, tanpa alias dari kompiler yang sama. Di
# Windows, clang bawaan runner menarget MSVC dan tidak bisa menaut libindk.a.
pilih() {
    local k v terlihat="|"
    for k in "$@"; do
        command -v "$k" >/dev/null 2>&1 || continue
        case "$("$k" -dumpmachine 2>/dev/null)" in *msvc*) continue ;; esac
        v="$("$k" --version 2>/dev/null | head -1 | sed 's/^[^ ]* //')"
        case "$terlihat" in *"|$v|"*) continue ;; esac
        terlihat="$terlihat$v|"
        echo "$k"
    done
}
if [ -n "${ABI_CC:-}" ]; then DAFTAR_CC="$ABI_CC"; else DAFTAR_CC="$(pilih "${CC:-cc}" gcc clang)"; fi
if [ -n "${ABI_CXX:-}" ]; then DAFTAR_CXX="$ABI_CXX"; else DAFTAR_CXX="$(pilih "${CXX:-c++}" g++ clang++)"; fi
for k in ${ABI_CC:-} ${ABI_CXX:-}; do
    command -v "$k" >/dev/null 2>&1 || gagal "kompiler wajib tidak ada: $k"
done
if [ -z "$DAFTAR_CC" ]; then echo "  LEWAT abi: tidak ada kompiler C"; exit 0; fi
CC1="$(echo $DAFTAR_CC | cut -d' ' -f1)"

if ! "${MAKE:-make}" -s libindk.a >"$TMP/make.log" 2>&1; then
    gagal "libindk.a gagal dibangun"; tail -20 "$TMP/make.log"
    echo "FAILED=$GAGAL"; exit 1
fi

# --- 1. simbol publik sama persis dengan daftar ------------------------------
# nm memberi awalan "_" di macOS; huruf besar selain U = didefinisikan & global.
simbol() { "${NM:-nm}" -g "$1" 2>/dev/null | tr -d '\r' | awk '$2 ~ /^[A-TV-Z]$/ {sub(/^_/, "", $3); print $3}' | LC_ALL=C sort -u; }
tr -d '\r' < tests/abi/simbol.txt | grep -v '^#' | awk '{print $1}' | LC_ALL=C sort -u > "$TMP/harap"
simbol libindk.a | grep '^indk_' > "$TMP/arsip"
simbol src/indk_api.o | grep -vE '^(\.|__|indk_)' > "$TMP/bocor"
if diff "$TMP/harap" "$TMP/arsip" > "$TMP/beda"; then
    ok "simbol publik sama dengan tests/abi/simbol.txt ($(wc -l < "$TMP/harap" | tr -d ' '))"
else
    gagal "simbol publik berubah (< daftar, > libindk.a); baca docs/KEBIJAKAN_ABI.md"
    sed 's/^/      /' "$TMP/beda"
fi
if [ -s "$TMP/bocor" ]; then
    gagal "indk_api.c mengekspor simbol tanpa awalan indk_: $(tr '\n' ' ' < "$TMP/bocor")"
else
    ok "indk_api.c hanya mengekspor simbol berawalan indk_"
fi

# Simbol tidak boleh lebih baru daripada versi yang diumumkan header.
VERSI="$(printf '#include "indk.h"\nVERSI_API INDK_API_MAYOR INDK_API_MINOR\n' |
    "$CC1" $INC -E -x c - 2>/dev/null | tr -d '\r' | awk '$1 == "VERSI_API" {print $2 * 1000 + $3}')"
BARU="$(tr -d '\r' < tests/abi/simbol.txt | grep -v '^#' | awk '{split($2, v, "."); n = v[1] * 1000 + v[2]; if (n > m) m = n} END {print m}')"
if [ -n "$VERSI" ] && [ "$BARU" -le "$VERSI" ]; then
    ok "INDK_API_VERSI ($VERSI) mencakup simbol terbaru ($BARU)"
else
    gagal "simbol terbaru $BARU melampaui INDK_API_VERSI '$VERSI': naikkan INDK_API_MINOR"
fi

# --- 2. tanda tangan dan tata letak, per kompiler dan standar ----------------
for cc in $DAFTAR_CC; do
    for std in c11 gnu11 c17 c2x; do
        if "$cc" -std=$std -Wall -Wextra $FLAGS $INC -c tests/abi/tata_letak.c -o "$TMP/t.o" 2>"$TMP/log"; then
            ok "tata letak dan tanda tangan: $cc -std=$std"
        else
            gagal "tata letak dan tanda tangan: $cc -std=$std"; head -20 "$TMP/log" | sed 's/^/      /'
        fi
    done
done

# Pagar yang tidak pernah merah adalah pagar mati: rusak salinan header dengan
# sengaja dan pastikan setiap kerusakan tertangkap.
sabotase() { # sabotase KETERANGAN BERKAS SED
    rm -rf "$TMP/h"; mkdir "$TMP/h"
    cp src/indk.h src/value.h src/common.h "$TMP/h/"
    if ! "$CC1" -std=c11 -I"$TMP/h" -c tests/abi/tata_letak.c -o "$TMP/t.o" 2>/dev/null; then
        gagal "salinan header yang utuh tidak terkompilasi, sabotase tidak berarti"; return
    fi
    sed "$3" "src/$2" > "$TMP/h/$2"
    if cmp -s "src/$2" "$TMP/h/$2"; then gagal "sabotase tidak mengubah apa pun: $1"
    elif "$CC1" -std=c11 -I"$TMP/h" -c tests/abi/tata_letak.c -o "$TMP/t.o" 2>/dev/null; then
        gagal "perubahan lolos tanpa terdeteksi: $1"
    else ok "terdeteksi: $1"; fi
}
sabotase "tag nilai bergeser" value.h 's/VAL_NUMBER,/VAL_SISIPAN, VAL_NUMBER,/'
sabotase "medan baru di Value" value.h 's/ValueType type;/int64_t sisipan; ValueType type;/'
sabotase "tanda tangan berubah" indk.h 's/^void indk_selesai(void)/int indk_selesai(void)/'
sabotase "fungsi hilang dari header" indk.h 's/^const char\* indk_versi(void);//'

# --- 3. host lama dan host C++ benar-benar berjalan ---------------------------
jalankan() { # jalankan KOMPILER STD SUMBER HARAPAN
    local nama="$1 -std=$2 $(basename "$3")" hasil
    # shellcheck disable=SC2086
    if ! "$1" -std=$2 -Wall -Wextra $FLAGS $INC "$3" libindk.a $TAUT ${5:-} -o "$TMP/host.exe" 2>"$TMP/log"; then
        gagal "$nama: gagal dikompilasi"; head -20 "$TMP/log" | sed 's/^/      /'; return
    fi
    hasil="$("$TMP/host.exe" 2>"$TMP/err" | tr -d '\r'; exit "${PIPESTATUS[0]}")"
    local kode=$?
    if [ $kode -eq 0 ] && [ "$hasil" = "$4" ]; then ok "$nama: $4"
    else gagal "$nama: kode $kode, keluaran: $hasil"; tail -20 "$TMP/err" | sed 's/^/      /'; fi
}
for cc in $DAFTAR_CC; do jalankan "$cc" c11 tests/abi/host_beku_1_0.c "BEKU OK"; done
if [ -z "$DAFTAR_CXX" ]; then echo "  LEWAT host C++: tidak ada kompiler C++"; fi
for cxx in $DAFTAR_CXX; do
    for std in c++11 c++17 c++20; do jalankan "$cxx" $std tests/abi/host.cpp "CPP OK" -pthread; done
done

echo "FAILED=$GAGAL"
[ "$GAGAL" -eq 0 ]
