#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Menguji http_ambil() mengikuti pengalihan terhadap server HTTP sungguhan.
# Server dan klien dijalankan sebagai dua proses terpisah: klien memblokir
# saat menunggu balasan, jadi keduanya tidak bisa berada di satu proses.
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
INDK="$AKAR/indk"
[ -x "$INDK" ] || INDK="$AKAR/indk.exe"
PORT="${IDK_PORT_UJI:-18779}"
PORT_LAIN="${IDK_PORT_UJI_LAIN:-18778}"     # asal kedua, untuk header rahasia

# Jumlah permintaan yang akan diterima server, supaya ia berhenti sendiri:
#   /mulai->/tengah->/akhir      3
#   /lihat->/akhir               2
#   /tetap->/akhir               2
#   /mulai dengan maks 0         1
#   /mulai->/tengah (batas 1)    2
#   /putar->/putar2 (loop)       2
#   /tanpa                       1
#   header rahasia, dua klien    18 (server kedua: 6)
# Dilebihkan: server berhenti saat kuota habis, dan kuota yang kurang
# membuat permintaan terakhir ditolak -- kelebihan kuota tidak berbahaya
# karena skrip ini mematikan server lewat trap.
SISA=60

cd "$AKAR" || exit 1

IDK_PORT="$PORT" IDK_PORT_LAIN="$PORT_LAIN" IDK_SISA="$SISA" "$INDK" tests/bantu/server_pengalihan.idk &
SERVER_PID=$!
IDK_PORT="$PORT_LAIN" IDK_PORT_LAIN="$PORT" IDK_SISA="$SISA" "$INDK" tests/bantu/server_pengalihan.idk &
LAIN_PID=$!
# Pastikan server dimatikan walau tes gagal di tengah jalan.
trap 'kill "$SERVER_PID" "$LAIN_PID" 2>/dev/null' EXIT

# Tunggu port benar-benar menerima koneksi, jangan tidur buta.
for p in "$PORT" "$PORT_LAIN"; do
    for _ in $(seq 1 50); do
        if (exec 3<>/dev/tcp/127.0.0.1/"$p") 2>/dev/null; then break; fi
        sleep 0.1
    done
done

# indk.exe menulis CRLF, dan $(...) hanya memangkas newline TERAKHIR -- setiap
# baris lain tetap berakhir '\r', sehingga seluruh perbandingan gagal di
# Windows walau nilainya benar. Saring sebelum membandingkan.
#
# PIPESTATUS, bukan $?: dengan pipa ke tr, $? adalah kode keluar tr (selalu 0)
# sehingga klien yang jatuh akan lolos tanpa terdeteksi.
KELUARAN="$(IDK_PORT="$PORT" "$INDK" tests/bantu/klien_pengalihan.idk 2>&1 | tr -d '\r'; exit "${PIPESTATUS[0]}")"
HASIL=$?

# Kuota sengaja dilebihkan, jadi server masih menunggu permintaan berikutnya.
# Matikan langsung; jangan "wait", itu akan menggantung.
kill "$SERVER_PID" "$LAIN_PID" 2>/dev/null
wait "$SERVER_PID" "$LAIN_PID" 2>/dev/null
trap - EXIT

HARAPAN="status      : 200
badan       : metode=GET
url akhir   : http://127.0.0.1:$PORT/akhir
303         : metode=GET
307         : metode=POST
tanpa ikut  : 301
batas       : ditolak
loop        : ditolak
tanpa Lokasi: 301
asal sama   : authorization,cookie,proxy-authorization,x-uji
beda port   : x-uji
beda host   : x-uji
balik lagi  : x-uji
huruf host  : authorization,cookie,proxy-authorization,x-uji
kamus utuh  : 4"

if [ "$HASIL" -ne 0 ]; then
    echo "GAGAL: klien keluar dengan kode $HASIL"
    echo "$KELUARAN"
    exit 1
fi

if [ "$KELUARAN" = "$HARAPAN" ]; then
    echo "ok   http_ambil() mengikuti pengalihan"
    exit 0
fi

echo "GAGAL: keluaran tidak sesuai harapan"
diff <(echo "$HARAPAN") <(echo "$KELUARAN")
exit 1
