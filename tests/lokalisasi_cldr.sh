#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Format id-ID dan en-US di pustaka/lokalisasi.idk harus sama dengan CLDR.
# Pembandingnya Intl di Node, tanpa unduhan; logikanya di lokalisasi_cldr.js.
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$AKAR" || exit 1

if ! command -v node >/dev/null 2>&1; then
    echo "LEWAT: node tidak tersedia"
    exit 0
fi

exec node tests/lokalisasi_cldr.js
