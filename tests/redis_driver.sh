#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
#
# Klien Redis (pustaka/redis.idk):
#   1. server RESP palsu lokal: balasan terbelah, galat, putus, bulk raksasa,
#      batas waktu, balasan basi, sandi di pesan galat;
#   2. TLS terhadap server palsu dengan CA buatan sendiri;
#   3. Redis sungguhan di Docker.
# Bagian yang alatnya tidak tersedia dilewati dengan pesan LEWAT.
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$AKAR" || exit 1
INDK=./indk
[ -x "$INDK" ] || INDK=./indk.exe
TMP="$(mktemp -d)"
WADAH="idkredis_uji_$$"
PID_SERVER=()
GAGAL=0

bersihkan() {
    for p in ${PID_SERVER[@]+"${PID_SERVER[@]}"}; do kill "$p" 2>/dev/null; done
    [ -f "$TMP/docker" ] && docker rm -f "$WADAH" >/dev/null 2>&1
    rm -rf "$TMP"
}
trap bersihkan EXIT

banding() { # nama, berkas harapan, berkas hasil
    if diff "$2" "$3" > "$3.beda" 2>&1; then
        echo "  OK    $1"
    else
        echo "  GAGAL $1 (< harapan, > hasil)"
        sed 's/^/        /' "$3.beda"
        GAGAL=$((GAGAL+1))
    fi
}

mulai_palsu() { # log, argumen server... -> PORT
    local log="$1"
    shift
    "$PY" tests/bantu/redis_server_palsu.py "$@" > "$log" 2>&1 &
    PID_SERVER+=("$!")
    PORT=""
    for _ in $(seq 1 100); do
        PORT="$(sed -n 's/^siap \([0-9]*\).*/\1/p' "$log")"
        [ -n "$PORT" ] && return 0
        sleep 0.1
    done
    echo "  GAGAL server palsu tidak mulai: $(cat "$log")"
    GAGAL=$((GAGAL+1))
    return 1
}

PY=""
for p in python3 python; do
    if "$p" -c 'import ssl' >/dev/null 2>&1; then PY="$p"; break; fi
done

echo "Klien Redis:"

# --- 3 dulu: Redis sungguhan (di latar, bersamaan dengan bagian 1 dan 2) ---
redis_nyata() {
    if ! command -v docker >/dev/null 2>&1 || ! docker info >/dev/null 2>&1; then
        echo "  LEWAT Redis sungguhan: docker tidak tersedia"
        return
    fi
    touch "$TMP/docker"
    if ! docker run -d --rm --name "$WADAH" -p 127.0.0.1::6379 redis:7-alpine \
            redis-server --requirepass sandi-nyata --save "" >/dev/null 2>&1; then
        echo "  LEWAT Redis sungguhan: image redis:7-alpine tidak bisa dijalankan"
        return
    fi
    local port siap=0
    port="$(docker port "$WADAH" 6379/tcp | head -1 | sed 's/.*://')"
    echo 'impor redis
redis.sambung({"port": ke_bulat(ambil_lingkungan("REDIS_PORT")), "sandi": "sandi-nyata"}).ping()' > "$TMP/probe.idk"
    for _ in $(seq 1 60); do
        if REDIS_PORT="$port" "$INDK" "$TMP/probe.idk" >/dev/null 2>&1; then siap=1; break; fi
        sleep 0.5
    done
    if [ "$siap" -eq 0 ]; then
        echo "  GAGAL Redis sungguhan tidak bisa dihubungi"
        return
    fi
    cat > "$TMP/harap_nyata" <<'HARAP'
ping: benar
teks: benar Siti 世界 😀 kosong
biner: [0, 255, 13, 10] 4
baru: benar salah 1
banyak: ["1", kosong, "2.5"]
ttl: benar -1 -2
kedaluwarsa: benar salah benar -1
ada: benar salah
angka: 1 11 7
hapus: 1 1 0
hash: 2 Budi kosong {"nama": "Budi", "umur": "20"} {}
hash2: benar 25 1
daftar: 3 ["a", "b", "c"] ["a", "b"]
cabut: a c 1 kosong
galat: ERR benar
tipe: WRONGTYPE
pipa: 1000 0 499
transaksi: ["OK", "QUEUED", "QUEUED", [8, "8"]]
besar: benar
  dihitung
tembolok: {"id": 7} {"id": 7} benar
invalidasi: benar kosong
habis: salah
auth: WRONGPASS: perintah AUTH ditolak server Redis
HARAP
    REDIS_PORT="$port" REDIS_SANDI=sandi-nyata "$INDK" tests/bantu/klien_redis_nyata.idk 2>&1 \
        | tr -d '\r' > "$TMP/hasil_nyata"
    banding "Redis 7 sungguhan" "$TMP/harap_nyata" "$TMP/hasil_nyata"
}
redis_nyata > "$TMP/nyata.log" 2>&1 &
PID_NYATA=$!

# --- 1. server palsu --------------------------------------------------------
if [ -z "$PY" ]; then
    echo "  LEWAT server palsu dan TLS: python3 tidak ada"
elif mulai_palsu "$TMP/palsu.log"; then
    cat > "$TMP/harap" <<'HARAP'
terbelah: ["é世", -7, "a\r\nb"]
besar: 200000 xx
injeksi: benar 2
biner: [0, 13, 10, 255, 128]
dekode: isi balasan bukan UTF-8 yang sah; minta dengan bita=benar
tidak ada: kosong
galat server: WRONGTYPE | WRONGTYPE tipe tidak cocok | benar
pipa: OK WRONGTYPE 1
gema: ERR gema nilai ***
ditutup: koneksi Redis tidak tersedia (sudah ditutup); panggil sambung_ulang()
PUTUS: koneksi - koneksi Redis ditutup server
  sesudahnya: salah koneksi Redis tidak tersedia (terputus); panggil sambung_ulang()
  pulih: benar 1
RAKSASA: protokol - balasan Redis melebihi batas 16777216 bita
  sesudahnya: salah koneksi Redis tidak tersedia (terputus); panggil sambung_ulang()
  pulih: benar 1
RUSAK: protokol - balasan Redis rusak: tipe tidak dikenal
  sesudahnya: salah koneksi Redis tidak tersedia (terputus); panggil sambung_ulang()
  pulih: benar 1
LAMBAT: koneksi - koneksi Redis terputus: soket_baca_bita() melewati batas waktu menunggu data
  sesudahnya: salah koneksi Redis tidak tersedia (terputus); panggil sambung_ulang()
  pulih: benar 1
LEBIH: OK
  basi ditolak: server Redis mengirim balasan yang tidak diminta salah
auth: ERR: perintah AUTH ditolak server Redis
select: ERR DB index is out of range
toleran: salah [1, 2] benar [1, 2]
HARAP
    REDIS_PORT="$PORT" "$INDK" tests/bantu/klien_redis_palsu.idk 2>&1 | tr -d '\r' > "$TMP/hasil"
    banding "server palsu" "$TMP/harap" "$TMP/hasil"
    if grep -q "SANDI-SALAH-XYZ\|rahasia-uji" "$TMP/hasil"; then
        echo "  GAGAL sandi bocor ke pesan galat"; GAGAL=$((GAGAL+1))
    else
        echo "  OK    sandi tidak bocor"
    fi
fi

# --- 2. TLS -----------------------------------------------------------------
# Tes yang membuktikan adalah PENOLAKAN: CA tak dikenal dan nama host salah.
if [ -n "$PY" ] && command -v openssl >/dev/null 2>&1; then
    # MSYS_NO_PATHCONV: Git Bash mengubah "/CN=..." menjadi jalur Windows.
    (cd "$TMP" && MSYS_NO_PATHCONV=1 openssl req -x509 -newkey rsa:2048 -nodes -days 2 \
        -keyout kunci.pem -out sert.pem -subj "/CN=localhost" \
        -addext "subjectAltName=DNS:localhost" >/dev/null 2>&1)
    cat > "$TMP/tls.idk" <<'IDK'
impor redis
coba {
    r = redis.sambung({"host": ambil_lingkungan("REDIS_HOST"), "sandi": "rahasia-uji", "tls": benar,
                       "port": ke_bulat(ambil_lingkungan("REDIS_PORT"))})
    cetak("TERSAMBUNG", r.simpan("a", "é"), r.ambil("a"), panjang(r.perintah("BESAR", [100000])))
} kecuali redis_galat { cetak("DITOLAK", redis_galat.pesan) }
IDK
    if [ ! -s "$TMP/sert.pem" ]; then
        echo "  LEWAT TLS: openssl di sini tidak bisa membuat sertifikat uji"
    elif mulai_palsu "$TMP/tls.log" "$TMP/sert.pem" "$TMP/kunci.pem"; then
        # Dijalankan bersamaan: di Windows "localhost" mencoba ::1 dulu dan
        # menunggu ~2 detik sebelum pindah ke 127.0.0.1.
        tls() { # nama, pola, host, CA -> mencetak satu baris OK/GAGAL
            local h
            h="$(REDIS_HOST="$3" REDIS_PORT="$PORT" INDK_CA_BUNDLE="$4" "$INDK" "$TMP/tls.idk" 2>&1)"
            case "$h" in
                $2) echo "  OK    $1" ;;
                *) echo "  GAGAL $1: $h" ;;
            esac
        }
        # CA lain yang sah tetapi bukan penerbit sertifikat server.
        (cd "$TMP" && MSYS_NO_PATHCONV=1 openssl req -x509 -newkey rsa:2048 -nodes -days 2 \
            -keyout k2.pem -out lain.pem -subj "/CN=lain" >/dev/null 2>&1)
        PID_TLS=()
        tls "TLS dengan CA tepercaya" "TERSAMBUNG benar é 100000*" localhost "$TMP/sert.pem" > "$TMP/tls1" &
        PID_TLS+=("$!")
        tls "TLS: CA tak dikenal ditolak" "DITOLAK*tidak tepercaya*" localhost "$TMP/lain.pem" > "$TMP/tls2" &
        PID_TLS+=("$!")
        tls "TLS: nama host salah ditolak" "DITOLAK*tidak diterbitkan untuk*" 127.0.0.1 "$TMP/sert.pem" > "$TMP/tls3" &
        PID_TLS+=("$!")
        # Server tanpa TLS: gagal, bukan turun ke teks polos.
        if mulai_palsu "$TMP/polos.log"; then
            tls "TLS ke server polos ditolak" "DITOLAK*" localhost "$TMP/sert.pem" > "$TMP/tls4" &
            PID_TLS+=("$!")
        fi
        wait "${PID_TLS[@]}"
        cat "$TMP"/tls[1-4]
        GAGAL=$((GAGAL + 4 - $(cat "$TMP"/tls[1-4] | grep -c "  OK")))
    fi
elif [ -n "$PY" ]; then
    echo "  LEWAT TLS: openssl tidak ada"
fi

wait "$PID_NYATA"
cat "$TMP/nyata.log"
grep -q "GAGAL" "$TMP/nyata.log" && GAGAL=$((GAGAL+1))

if [ "$GAGAL" -gt 0 ]; then
    echo "GAGAL: $GAGAL pemeriksaan"
    exit 1
fi
echo "LULUS"
