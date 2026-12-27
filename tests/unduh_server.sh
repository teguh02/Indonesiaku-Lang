#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# jaringan.unduh() terhadap server HTTP lokal (127.0.0.1, tanpa internet):
# badan biner 300 KB + checksum, pengalihan, Content-Length hilang/berbohong,
# 404, maks_ukuran, batal lewat kemajuan, dan tidak ada berkas parsial yang
# tertinggal; lalu lanjutkan=benar (Range/If-Range) terhadap server yang putus
# di tengah, berubah, atau menjawab Range dengan keliru. Server dan klien dua proses: klien memblokir saat menunggu.
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
INDK="$AKAR/indk"
[ -x "$INDK" ] || INDK="$AKAR/indk.exe"
PORT="${IDK_PORT_UJI:-18781}"

cd "$AKAR" || exit 1

IDK_PORT="$PORT" IDK_SISA=120 "$INDK" tests/bantu/server_unduh.idk &
SERVER_PID=$!
trap 'kill "$SERVER_PID" 2>/dev/null' EXIT

for _ in $(seq 1 50); do
    if (exec 3<>/dev/tcp/127.0.0.1/"$PORT") 2>/dev/null; then
        exec 3<&- 2>/dev/null
        break
    fi
    sleep 0.1
done
# Probe di atas memakan satu kuota permintaan server; kuota dilebihkan.

KELUARAN="$(IDK_PORT="$PORT" "$INDK" tests/bantu/klien_unduh.idk 2>&1 | tr -d '\r'; exit "${PIPESTATUS[0]}")"
HASIL=$?

LANJUT="$(IDK_PORT="$PORT" "$INDK" tests/bantu/klien_unduh_lanjut.idk 2>&1 | tr -d '\r')"

# Parsial bertahan antarproses; yang bisa disentuh pengguna lain tidak
# dipercaya (bit izin hanya ada di POSIX).
KERJA="tests/.unduh_$$"
mkdir -p "$KERJA"
klien_r() { IDK_PORT="$PORT" "$INDK" tests/bantu/klien_unduh_lanjut.idk "$1" "$KERJA/$1" 2>&1 | tr -d '\r'; }
PROSES="$(klien_r p1; klien_r p1)"
IZIN="gagal
300008 dari 0"
TAUTAN="$IZIN"
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) ;;
    *) IZIN="$(klien_r p2; chmod 644 "$KERJA/.p2.unduh-parsial"; klien_r p2)"
       # Tautan di tempat parsial: dibuang, targetnya tidak tersentuh.
       TAUTAN="$(klien_r p3; mv "$KERJA/.p3.unduh-parsial" "$KERJA/asli"
                 ln -s asli "$KERJA/.p3.unduh-parsial"; klien_r p3)"
       [ "$(wc -c < "$KERJA/asli" | tr -d ' ')" = 100000 ] || TAUTAN="target tautan berubah" ;;
esac
SISA="$(ls -A "$KERJA" | grep -c parsial)"
rm -rf "$KERJA"

kill "$SERVER_PID" 2>/dev/null
wait "$SERVER_PID" 2>/dev/null
trap - EXIT

HARAPAN="biner       : 300008 benar benar application/octet-stream
pengalihan  : benar 300008 benar
tanpa panjang: isi tanpa panjang
sudah ada   : GalatUnduhan
timpa       : 17
404         : GalatUnduhan
sha salah   : GalatUnduhan
maks awal   : GalatUnduhan
maks aliran : GalatUnduhan
terpotong   : GalatUnduhan
putar       : GalatUnduhan
batal       : GalatUnduhan
batas waktu : Galat: soket_baca() melewati batas waktu menunggu data
jalur OS    : benar benar [\"w.bin\"]
jalur OS    : benar benar [\"w.bin\"]
isi akhir   : [\"alih.bin\", \"arsip ☕.bin\", \"kecil.txt\"]"

if [ "$HASIL" -ne 0 ]; then
    echo "GAGAL: klien keluar dengan kode $HASIL"
    echo "$KELUARAN"
    exit 1
fi

GAGAL=0
if [ "$KELUARAN" != "$HARAPAN" ]; then
    echo "GAGAL: keluaran tidak sesuai harapan"
    diff <(echo "$HARAPAN") <(echo "$KELUARAN")
    GAGAL=1
fi
if [ "$LANJUT" != "$(tr -d '\r' < tests/data/unduh_lanjut.txt)" ]; then
    echo "GAGAL: lanjutkan=benar tidak sesuai harapan"
    diff <(tr -d '\r' < tests/data/unduh_lanjut.txt) <(echo "$LANJUT")
    GAGAL=1
fi
if [ "$PROSES" != "gagal
300008 dari 100000" ] || [ "$IZIN" != "gagal
300008 dari 0" ] || [ "$TAUTAN" != "gagal
300008 dari 0" ] || [ "$SISA" != 0 ]; then
    echo "GAGAL: parsial antarproses: [$PROSES] izin: [$IZIN] tautan: [$TAUTAN] sisa: $SISA"
    GAGAL=1
fi

[ "$GAGAL" -eq 0 ] && echo "ok   jaringan.unduh() terhadap server lokal"
exit "$GAGAL"
