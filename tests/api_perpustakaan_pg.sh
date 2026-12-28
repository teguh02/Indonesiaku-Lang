#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# tests/api_perpustakaan.sh terhadap PostgreSQL: SQL yang sama, basis data lain.
#
# Melewati diri sendiri bila Docker tidak ada.
set -u
cd "$(dirname "$0")/.." || exit 1

export INDK="${INDK:-$PWD/indk}"
WADAH="idkpg_perpustakaan_$$"
export PERPUSTAKAAN_JENIS=postgres PERPUSTAKAAN_PG_SANDI=rahasia_perpustakaan
export IDK_PORT_PERPUSTAKAAN="${IDK_PORT_PERPUSTAKAAN:-18878}"

if ! docker info >/dev/null 2>&1; then
    echo "  LEWAT api_perpustakaan pg: docker tidak tersedia"; exit 0
fi
trap 'docker rm -f "$WADAH" >/dev/null 2>&1' EXIT
# Port dipilih Docker, supaya dua sesi uji tidak berebut.
if ! docker run -d --rm --name "$WADAH" -e POSTGRES_PASSWORD="$PERPUSTAKAAN_PG_SANDI" \
        -e POSTGRES_DB=perpustakaan -p 127.0.0.1::5432 postgres:16-alpine >/dev/null 2>&1; then
    echo "  LEWAT api_perpustakaan pg: image postgres tidak bisa dijalankan"; exit 0
fi
PERPUSTAKAAN_PG_PORT="$(docker port "$WADAH" 5432/tcp | head -1 | sed 's/.*://')"
export PERPUSTAKAAN_PG_PORT

# Perintah aplikasi sendiri yang dipakai menunggu: pg_isready di dalam wadah
# sudah lolos selagi server masih mulai ulang sesudah initdb.
SIAP=0
for _ in $(seq 1 60); do
    if "$INDK" examples/api_perpustakaan/utama.idk pengguna ayu admin >/dev/null 2>&1; then SIAP=1; break; fi
    sleep 0.5
done
if [ "$SIAP" -eq 0 ]; then
    echo "  GAGAL api_perpustakaan pg: PostgreSQL tidak bisa dihubungi dari host"
    "$INDK" examples/api_perpustakaan/utama.idk pengguna ayu admin; exit 1
fi
bash tests/api_perpustakaan.sh
