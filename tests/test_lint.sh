#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Linter tests: tests/lint/<nama>.idk + <nama>.lint (stderr yang diharapkan).
# Exit code: 1 bila ada temuan, 0 bila bersih -- ikut diperiksa.
cd "$(dirname "$0")/.." || exit 1
BIN=./indk
[ -x "$BIN" ] || BIN=./indk.exe   # Windows (Git Bash): make menghasilkan indk.exe
pass=0; fail=0
for src in tests/lint/*.idk; do
    [ -e "$src" ] || continue
    expected="${src%.idk}.lint"
    [ -e "$expected" ] || continue
    actual=$("$BIN" periksa "$src" 2>&1 >/dev/null)
    rc=$?
    want=$(cat "$expected")
    wantrc=0
    grep -q "tidak pernah dipakai" "$expected" && wantrc=1
    if [ "$actual" = "$want" ] && [ "$rc" = "$wantrc" ]; then
        pass=$((pass+1))
    else
        fail=$((fail+1))
        echo "GAGAL: $src"
        echo "  diharapkan (rc=$wantrc): $want"
        echo "  didapat    (rc=$rc): $actual"
    fi
done

# Mode produksi: tests/lint/produksi/<kasus>/ dijalankan DARI direktorinya
# supaya jalur di laporan pendek dan sama di semua OS. `argumen` (bawaan
# "--produksi utama.idk") dan `kode` (bawaan 1 bila ada temuan) opsional.
AKAR=$(pwd)
for kasus in tests/lint/produksi/*/; do
    argumen="--produksi utama.idk"
    [ -e "$kasus/argumen" ] && argumen=$(tr -d '\r' < "$kasus/argumen")
    want=$(tr -d '\r' < "$kasus/harapan.lint")
    wantrc=0
    grep -q "peringatan:" "$kasus/harapan.lint" && wantrc=1
    [ -e "$kasus/kode" ] && wantrc=$(tr -d '\r' < "$kasus/kode")
    # $argumen sengaja tidak dikutip: isinya beberapa argumen.
    actual=$(cd "$kasus" && "$AKAR/$BIN" periksa $argumen 2>&1 >/dev/null; echo "rc=$?")
    actual=$(printf '%s' "$actual" | tr -d '\r')
    if [ "$actual" = "$want
rc=$wantrc" ]; then
        pass=$((pass+1))
    else
        fail=$((fail+1))
        echo "GAGAL: $kasus"
        diff <(printf '%s\nrc=%s\n' "$want" "$wantrc") <(printf '%s\n' "$actual")
    fi
done
echo "LINTER: $pass/$((pass+fail)) lulus"
[ "$fail" -eq 0 ]
