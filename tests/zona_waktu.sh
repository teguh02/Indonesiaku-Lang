#!/bin/bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Modul `zona_waktu`: ribuan saat dan jam dinding acak untuk setiap nama zona
# dibandingkan dengan zoneinfo Python, untuk data bawaan dan berkas TZif
# sistem; lalu nama berbahaya dan data bawaan di mode --sandbox.
#     bash tests/zona_waktu.sh [benih]
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$AKAR" || exit 1
INDK=./indk
[ -x "$INDK" ] || INDK=./indk.exe

# `python3` di Windows bisa berupa pintasan Microsoft Store yang tidak jalan.
PY=""
for p in python3 python; do
    if "$p" -c "import zoneinfo" >/dev/null 2>&1; then PY="$p"; break; fi
done
if [ -z "$PY" ]; then
    if [ -n "${CI:-}" ]; then echo "GAGAL: zona_waktu butuh python3 >= 3.9"; exit 1; fi
    echo "zona_waktu: DILEWATI (butuh python3 >= 3.9)"
    exit 0
fi

"$PY" tests/bantu/uji_zona.py "$INDK" "$@" || exit 1

if ! diff <("$INDK" --sandbox examples/pustaka_zona_waktu.idk 2>&1 | tr -d '\r') \
          <(tr -d '\r' <tests/expected/pustaka_zona_waktu.out); then
    echo "GAGAL: zona_waktu di mode --sandbox berbeda"
    exit 1
fi
echo "ok   zona_waktu sama dengan zoneinfo Python"
