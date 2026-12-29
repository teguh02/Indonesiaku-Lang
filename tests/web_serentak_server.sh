#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# app.jalankan(serentak = N) sebagai proses server sungguhan.
#
# Golden examples/asinkron/web_serentak.idk menguji urutan dan isinya. Di sini
# yang butuh proses terpisah: 1000 koneksi, kebocoran fd/memori setelah ribuan
# koneksi (sebagian putus di tengah), kehabisan fd, dan penutupan saat ada
# klien yang diam tanpa batas waktu.
#
#   JUMLAH_BEBAN=10000 bash tests/web_serentak_server.sh    # uji kebocoran penuh
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$AKAR" || exit 1
INDK="./indk"
[ -x "$INDK" ] || INDK="./indk.exe"
if [ ! -x "$INDK" ]; then
    echo "GAGAL: biner indk tidak ditemukan"
    exit 1
fi
PORT="${PORT_UJI:-8856}"
BEBAN="${JUMLAH_BEBAN:-1500}"
KLIEN=1000

# macOS tidak punya timeout(1).
BATAS=""
command -v timeout >/dev/null 2>&1 && BATAS="timeout 180"

# Bawaan macOS 256 fd, Linux 1024: tidak cukup untuk 1000 klien.
# Di Windows ulimit tidak berlaku untuk soket.
OS="$(uname -s)"
case "$OS" in
    MINGW*|MSYS*|CYGWIN*) OS=Windows ;;
    *) ulimit -n 4096 2>/dev/null || KLIEN=200 ;;
esac

SRV=""
LOG="$(mktemp)"
trap '[ -n "$SRV" ] && kill "$SRV" 2>/dev/null; rm -f "$LOG"' EXIT

lulus=0
gagal=0
periksa() { # nama, harap, dapat
    if [ "$2" = "$3" ]; then
        echo "  ok   $1"; lulus=$((lulus + 1))
    else
        echo "  GAGAL $1: diharapkan [$2], didapat [$3]"; gagal=$((gagal + 1))
    fi
}

klien() { $BATAS "$INDK" tests/bantu/beban_serentak.idk "$PORT" "$@" 2>&1 | tr -d '\r'; }

nyalakan() { # batas_waktu serentak [batas fd]
    ( [ -n "${3:-}" ] && ulimit -n "$3"
      IDK_PORT="$PORT" IDK_BATAS="$1" IDK_SERENTAK="$2" \
        exec "$INDK" tests/bantu/server_serentak.idk ) >"$LOG" 2>&1 &
    SRV=$!
    local i
    for i in $(seq 1 100); do
        kill -0 "$SRV" 2>/dev/null || break      # misalnya port sudah terpakai
        (exec 3<>"/dev/tcp/127.0.0.1/$PORT") 2>/dev/null && return 0
        sleep 0.1
    done
    echo "GAGAL: server tidak menyala"
    head -5 "$LOG"
    exit 1
}

# Hasilnya di KELUAR, bukan lewat $(...): server bukan anak subshell itu, jadi
# wait di sana hanya kadang-kadang mendapat kode keluarnya.
tunggu_keluar() { # detik
    local i
    KELUAR="masih hidup"
    for i in $(seq 1 $(($1 * 10))); do
        kill -0 "$SRV" 2>/dev/null || { wait "$SRV"; KELUAR="kode $?"; return; }
        sleep 0.1
    done
}

echo "Menguji app.jalankan(serentak=)"
nyalakan 0 1200
periksa "$KLIEN klien diam tidak menahan permintaan" "dilayani di antara $KLIEN klien diam" "$(klien diam "$KLIEN")"
periksa "$KLIEN permintaan sekaligus" "" "$(klien minta "$KLIEN" "$KLIEN")"

if [ "$OS" = Linux ]; then
    fd() { ls "/proc/$SRV/fd" | wc -l; }
    rss() { awk '/^VmRSS/{print $2}' "/proc/$SRV/status"; }
    periksa "pemanasan beban campuran" "" "$(klien campur "$BEBAN" 100)"
    sleep 0.5
    fd0=$(fd); rss0=$(rss)
    periksa "beban campuran $BEBAN koneksi" "" "$(klien campur "$BEBAN" 100)"
    sleep 0.5
    fd1=$(fd); rss1=$(rss)
    echo "       fd $fd0 -> $fd1, RSS $rss0 -> $rss1 KB"
    periksa "fd tidak bertambah" "ya" "$([ "$fd1" -le "$((fd0 + 2))" ] && echo ya || echo "$fd0 -> $fd1")"
    # Ambang 8 MB: GC menahan sebagian heap, sedangkan satu respons /besar
    # yang bocor saja 1 MB dan ada ratusan di antaranya.
    periksa "memori tidak bertambah" "ya" "$([ "$rss1" -le "$((rss0 + 8192))" ] && echo ya || echo "$rss0 -> $rss1 KB")"
else
    echo "  LEWAT kebocoran fd dan memori (butuh /proc Linux)"
fi

# batas_waktu 0: tanpa batas penutupan, klien diam menahan server selamanya.
mulai=$(date +%s)
periksa "penutupan memutus klien yang diam" "klien diam diputus: benar" "$(klien tutup)"
tunggu_keluar 20
periksa "server keluar sendiri" "kode 0" "$KELUAR"
lama=$(($(date +%s) - mulai))
periksa "setelah tenggang sekitar 5 detik" "ya" "$([ "$lama" -ge 3 ] && [ "$lama" -le 15 ] && echo ya || echo "$lama detik")"

# Kehabisan fd menunda koneksi baru, bukan mematikan server.
if [ "$OS" != Windows ]; then
    nyalakan 10 1000 40
    periksa "kehabisan fd: semua tetap dilayani" "" "$(klien minta 200 100)"
    periksa "kehabisan fd: server tetap hidup" "dilayani di antara 0 klien diam" "$(klien diam 0)"
    klien tutup >/dev/null
    tunggu_keluar 20
    periksa "kehabisan fd: server keluar rapi" "kode 0" "$KELUAR"
    # Tanpa ini tesnya bisa lulus walau fd tidak pernah benar-benar habis.
    periksa "kehabisan fd: memang terjadi" "ya" "$(grep -q 'koneksi baru ditunda' "$LOG" && echo ya || echo tidak)"
fi
SRV=""

HARAP='dua port: server pertama selesai, yang kedua tetap melayani
kuota: klien lambat tetap dijawab
kolam penuh: berhenti() memutus klien diam
tenggat: klien yang menetes diputus'
periksa "keadaan per pemanggilan jalankan()" "$HARAP" \
    "$($BATAS "$INDK" tests/bantu/web_serentak_tutup.idk 2>&1 | tr -d '\r')"

echo "web_serentak_server: $lulus lulus, $gagal gagal"
[ "$gagal" -eq 0 ]
