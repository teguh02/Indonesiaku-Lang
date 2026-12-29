#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Urutan giliran acak untuk modul asinkron (Fase 20).
#
# Golden hanya menguji satu urutan: FIFO. Kode yang diam-diam bergantung pada
# urutan itu lolos di sana. INDK_TUGAS_ACAK=<benih> mengocok tugas yang siap,
# dan setiap benih memberi urutan yang sama bila diulang, jadi benih yang
# gagal di bawah bisa dijalankan lagi satu per satu:
#
#   INDK_TUGAS_ACAK=<benih> ./indk tests/asinkron_acak.idk
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$AKAR" || exit 1
INDK="./indk"
[ -x "$INDK" ] || INDK="./indk.exe"
if [ ! -x "$INDK" ]; then
    echo "GAGAL: biner indk tidak ditemukan"
    exit 1
fi

BENIH="${JUMLAH_BENIH:-60}"
HARAP='["<0>", "<1>", "<2>", "<3>", "<4>", "<5>", "<6>", "<7>"] [benar, 0, 20] jatuh 5 habis
benar benar'

# macOS tidak punya timeout(1).
BATAS=""
command -v timeout >/dev/null 2>&1 && BATAS="timeout 60"

gagal=0
for benih in $(seq 1 "$BENIH"); do
    hasil="$(INDK_TUGAS_ACAK="$benih" $BATAS "$INDK" tests/asinkron_acak.idk 2>&1 | tr -d '\r')"
    if [ "$hasil" != "$HARAP" ]; then
        gagal=$((gagal + 1))
        echo "GAGAL: benih $benih"
        echo "$hasil" | head -8
    fi
done
if [ "$gagal" -ne 0 ]; then
    echo "asinkron_acak.sh: $gagal dari $BENIH benih gagal"
    exit 1
fi
echo "asinkron_acak.sh: SEMUA LULUS ($BENIH benih)"
