#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Generator proyek `indk buat` (Fase 14, DX-01). Logika ujinya ada di
# tests/buat_cli.idk; pembungkus ini menyiapkan direktori kerja kosong dan
# menguji hal yang butuh shell: server aplikasi hasil generator lewat HTTP.
set -u
cd "$(dirname "$0")/.." || exit 1

BIN="$PWD/indk"
[ -x "$BIN" ] || BIN="$PWD/indk.exe"
if [ ! -x "$BIN" ]; then
    echo "indk belum dibangun. Jalankan 'make' dulu." >&2
    exit 1
fi

T=$(mktemp -d 2>/dev/null || mktemp -d -t indk-buat)
PID=""
bersihkan() {
    [ -n "$PID" ] && kill "$PID" 2>/dev/null
    wait 2>/dev/null
    rm -rf "$T"
}
trap bersihkan EXIT

mkdir "$T/cli" "$T/server"
"$BIN" tests/buat_cli.idk "$T/cli" || exit 1

# Tautan simbolik yang menggantung bernama sama: tidak boleh ditulisi lewat
# tautan itu. Git Bash di Windows menyalin alih-alih menautkan, jadi dilewati.
if ln -s "$T/luar" "$T/server/tautan" 2>/dev/null && [ -L "$T/server/tautan" ]; then
    if "$BIN" buat pustaka tautan --di "$T/server" >/dev/null 2>"$T/galat" || [ -e "$T/luar" ]; then
        echo "GAGAL tautan simbolik diikuti"; exit 1
    fi
    grep -q "sudah ada" "$T/galat" || { echo "GAGAL pesan tautan: $(cat "$T/galat")"; exit 1; }
    echo "ok   tautan simbolik tidak diikuti"
fi

if ! command -v curl >/dev/null 2>&1; then
    echo "BUAT: uji server dilewati (curl tidak terpasang)"
    exit 0
fi

"$BIN" buat aplikasi toko --di "$T/server" >/dev/null || exit 1
cd "$T/server/toko" || exit 1
PORT=$((20000 + RANDOM % 12000))     # di bawah 32768: rentang port sementara Linux
printf 'APP_PORT=1\nAPP_BASIS_DATA=uji.db\n' > .env      # port dari lingkungan yang menang
APP_PORT=$PORT "$BIN" utama.idk > server.log 2>&1 &
PID=$!
U="http://127.0.0.1:$PORT"

for _ in $(seq 1 50); do
    curl -fsS -m 2 "$U/ready" >/dev/null 2>&1 && break
    sleep 0.1
done

gagal=0
cocok() {   # nama, harapan, didapat
    if [ "$2" = "$3" ]; then echo "ok   $1"; else gagal=1; echo "GAGAL $1: harap '$2', dapat '$3'"; fi
}
cocok "server: POST" '{"id":1,"isi":"kopi"}' \
    "$(curl -sS -m 5 -X POST -H 'Content-Type: application/json' -d '{"isi":"kopi"}' "$U/catatan" | tr -d ' ')"
cocok "server: GET" '[{"id":1,"isi":"kopi"}]' "$(curl -sS -m 5 "$U/catatan" | tr -d ' ')"
cocok "server: 404" 404 "$(curl -sS -m 5 -o /dev/null -w '%{http_code}' "$U/catatan/9")"
cocok "server: APP_BASIS_DATA dari .env dipakai" ada "$([ -f uji.db ] && echo ada)"
kill "$PID" 2>/dev/null; wait "$PID" 2>/dev/null; PID=""
cd / || exit 1
if [ "$gagal" -ne 0 ]; then cat "$T/server/toko/server.log"; exit 1; fi
echo "BUAT: server lulus"
