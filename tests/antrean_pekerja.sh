#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Modul antrean dengan proses sungguhan (Fase 21): tiga pekerja berebut tugas
# tanpa pengerjaan ganda, berhenti rapi lewat berkas penanda, dan tugas dari
# pekerja yang dibunuh diambil lagi. Jam palsu di golden tidak bisa
# membuktikan klaim antarproses.
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
INDK="$AKAR/indk"
SKRIP="$AKAR/tests/bantu/antrean_pekerja.idk"
JUMLAH=150
PEKERJA="1 2 3"
GAGAL=0
PID=""

T="$(mktemp -d)"
trap 'kill -9 $PID 2>/dev/null; cd /; rm -rf "$T"' EXIT
cd "$T" || exit 1

lulus() { echo "  ok    $1"; }
gagal() { echo "  GAGAL $1"; GAGAL=1; }
periksa() { if [ "$2" = "$3" ]; then lulus "$1"; else gagal "$1: harap '$3', dapat '$2'"; fi; }
# tunggu <berkas>: sampai 30 detik.
tunggu() {
    for _ in $(seq 1 300); do
        [ -f "$1" ] && return 0
        sleep 0.1
    done
    gagal "berkas $1 tidak muncul dalam 30 detik"
    return 1
}

echo "Antrean tugas dengan proses sungguhan"

# --- 1. Tiga pekerja. Berkas basis datanya belum ada, jadi pembuatan tabel
# juga diperebutkan. Semua dilepas bersamaan setelah siap.
for n in $PEKERJA; do
    "$INDK" "$SKRIP" rebut "$n" > "keluar.$n" 2>&1 &
    PID="$PID $!"
done
for n in $PEKERJA; do tunggu "siap.$n" || { cat keluar.*; exit 1; }; done
"$INDK" "$SKRIP" isi "$JUMLAH" || gagal "memasukkan tugas"
touch mulai
for _ in $(seq 1 600); do
    [ "$(cat hasil.* 2>/dev/null | wc -l)" -ge "$JUMLAH" ] && break
    sleep 0.1
done
touch berhenti
for p in $PID; do wait "$p" || gagal "pekerja keluar dengan kode $?"; done
PID=""
periksa "setiap tugas dikerjakan" "$(cat hasil.* | tr -d '\r' | sort -u | wc -l | tr -d ' ')" "$JUMLAH"
periksa "tidak ada yang dikerjakan dua kali" "$(cat hasil.* | tr -d '\r' | sort | uniq -d | wc -l | tr -d ' ')" "0"
for n in $PEKERJA; do
    if [ -s "hasil.$n" ]; then lulus "pekerja $n ikut mendapat tugas"; else gagal "pekerja $n tidak mendapat tugas"; fi
    periksa "pekerja $n berhenti rapi" "$(tr -d '\r' < "keluar.$n")" "berhenti rapi"
done

# --- 2. Pekerja dibunuh di tengah tugas; sewanya (3 detik) habis dan pekerja
# lain mengambilnya sebagai percobaan ke-2.
"$INDK" "$SKRIP" macet || gagal "memasukkan tugas macet"
"$INDK" "$SKRIP" bunuh x > keluar.x 2>&1 &
PID=$!
if tunggu diambil; then
    kill -9 "$PID"
    wait "$PID" 2>/dev/null
    PID=""
    HARAP='percobaan 2 {"x": 1}
{"menunggu": 0, "berjalan": 0, "selesai": 1, "mati": 0, "telat": 0}'
    "$INDK" "$SKRIP" ambil y > keluar.y 2>&1 &
    PID=$!
    for _ in $(seq 1 300); do kill -0 "$PID" 2>/dev/null || break; sleep 0.1; done
    periksa "tugas pekerja yang dibunuh diambil lagi" "$(tr -d '\r' < keluar.y)" "$HARAP"
fi

# --- 3. Kunci tulis yang hanya bebas 1 ms dari setiap 81 ms, seperti pekerja
# sibuk di disk lambat. Dengan penunggu bawaan SQLite (cek tiap 100 ms)
# masukkan() menyerah setelah 5 detik: "database is locked".
"$INDK" "$SKRIP" kuasai > keluar.k 2>&1 &
PID=$!
if tunggu dikuasai; then
    periksa "tugas masuk di sela kunci yang sibuk" "$("$INDK" "$SKRIP" sela 2>&1 | tr -d '\r')" "8 tugas masuk"
fi
touch lepas
wait "$PID" || { gagal "pemegang kunci keluar dengan kode $?"; cat keluar.k; }
PID=""

if [ "$GAGAL" -eq 0 ]; then
    echo "ANTREAN PEKERJA: semua lulus"
    exit 0
fi
echo "ANTREAN PEKERJA: GAGAL" >&2
exit 1
