#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Modul `mqtt` terhadap broker MQTT tiruan di 127.0.0.1 (tanpa internet):
# terbit/langgan QoS 0 dan 1, paket rusak dan terpotong, broker yang diam,
# putus lalu sambung ulang, pesan ganda, TLS, --sandbox, dan sandi yang tidak
# pernah bocor. Broker tiruannya juga memeriksa setiap paket dari klien.
set -u

AKAR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$AKAR" || exit 1
INDK=./indk
[ -x "$INDK" ] || INDK=./indk.exe

# `python3` di Windows bisa berupa pintasan Microsoft Store yang tidak jalan.
PY=""
for p in python3 python; do
    if "$p" -c "import ssl" >/dev/null 2>&1; then PY="$p"; break; fi
done
if [ -z "$PY" ] || ! command -v openssl >/dev/null 2>&1; then
    # Di CI alat ini selalu dipasang; melewati di sana menyembunyikan regresi.
    if [ -n "${CI:-}" ]; then echo "GAGAL: mqtt_broker butuh python3 dan openssl"; exit 1; fi
    echo "mqtt_broker: DILEWATI (butuh python3 dan openssl)"
    exit 0
fi

KERJA="tests/.mqtt_$$"
mkdir -p "$KERJA"
PID_BROKER=()
GAGAL=0
bersihkan() {
    for p in ${PID_BROKER[@]+"${PID_BROKER[@]}"}; do kill "$p" 2>/dev/null; done
    rm -rf "$KERJA"
}
trap bersihkan EXIT
gagal() { echo "GAGAL: $*"; GAGAL=1; }

mulai() { # log, argumen broker... -> PORT
    local log="$KERJA/$1"
    shift
    "$PY" tests/bantu/broker_mqtt.py "$@" >"$log" 2>&1 &
    PID_BROKER+=("$!")
    PORT=""
    for _ in $(seq 1 100); do
        PORT="$(sed -n 's/^siap \([0-9]*\).*/\1/p' "$log")"
        [ -n "$PORT" ] && return 0
        sleep 0.1
    done
    gagal "broker tiruan tidak mulai: $(cat "$log")"
    exit 1
}

# Lewat berkas konfigurasi: `-subj /CN=...` diubah Git Bash menjadi jalur, dan
# `-addext` tidak ada di LibreSSL lama (macOS).
cat > "$KERJA/ssl.cnf" <<'KONFIG'
[req]
distinguished_name = dn
x509_extensions = ext
prompt = no
[dn]
CN = localhost
[ext]
subjectAltName = DNS:localhost
KONFIG
for nama in broker lain; do
    openssl req -x509 -newkey rsa:2048 -nodes -days 2 -config "$KERJA/ssl.cnf" \
        -keyout "$KERJA/$nama.key" -out "$KERJA/$nama.pem" >"$KERJA/openssl" 2>&1 \
        || { cat "$KERJA/openssl"; exit 1; }
done

# --- setiap bagian punya brokernya sendiri dan berjalan bersamaan ----------
BAGIAN="dasar penolakan rusak diam jaga pulih"
PID_KLIEN=()
for b in $BAGIAN; do
    mulai "$b.log"
    MQTT_PORT="$PORT" "$INDK" tests/bantu/klien_mqtt.idk "$b" >"$KERJA/$b.keluar" 2>&1 &
    PID_KLIEN+=("$!")
done

# --- TLS: yang membuktikan adalah PENOLAKAN --------------------------------
cat > "$KERJA/tls.idk" <<'IDK'
impor mqtt
coba {
    k = mqtt.sambung({"host": argumen[0], "port": ke_bulat(argumen[1]), "tls": benar,
                      "pengguna": "sensor", "sandi": "rahasia-uji", "batas_waktu": 10})
    k.langgan("t", qos=1)
    k.terbit("t", [7] * 50000, qos=1)
    cetak("TERSAMBUNG", panjang(k.terima(5).isi), k.terima(0.2), k.ping())
    k.tutup()
} kecuali mqtt_galat { cetak("DITOLAK", mqtt_galat.pesan) }
IDK
tls() { # nama, pola, host, port, CA
    local h
    h="$(INDK_CA_BUNDLE="$KERJA/$5" "$INDK" "$KERJA/tls.idk" "$3" "$4" 2>&1 | tr -d '\r')"
    # shellcheck disable=SC2254
    case "$h" in $2) ;; *) echo "GAGAL: TLS $1: $h" ;; esac
}
mulai tls.log "$KERJA/broker.pem" "$KERJA/broker.key"
PORT_TLS="$PORT"
mulai polos.log
tls "CA tepercaya" "TERSAMBUNG 50000 kosong benar" localhost "$PORT_TLS" broker.pem >"$KERJA/tls1" &
PID_KLIEN+=("$!")
tls "CA lain" "DITOLAK*tidak tepercaya*" localhost "$PORT_TLS" lain.pem >"$KERJA/tls2" &
PID_KLIEN+=("$!")
tls "nama host salah" "DITOLAK*tidak diterbitkan untuk*" 127.0.0.1 "$PORT_TLS" broker.pem >"$KERJA/tls3" &
PID_KLIEN+=("$!")
tls "broker polos" "DITOLAK*handshake TLS*" localhost "$PORT" broker.pem >"$KERJA/tls4" &
PID_KLIEN+=("$!")

cat > "$KERJA/sandbox.idk" <<'IDK'
impor mqtt
coba { mqtt.sambung() } kecuali GalatIzin sebagai e { cetak("ditolak") }
IDK
SANDBOX="$("$INDK" --sandbox "$KERJA/sandbox.idk" 2>&1 | tr -d '\r')"
[ "$SANDBOX" = "ditolak" ] || gagal "--sandbox harus menolak: $SANDBOX"

for p in "${PID_KLIEN[@]}"; do wait "$p" || gagal "klien keluar dengan kode bukan 0"; done

for b in $BAGIAN; do echo "== $b"; tr -d '\r' <"$KERJA/$b.keluar"; done >"$KERJA/semua"
if ! diff <(tr -d '\r' <tests/data/mqtt_broker.txt) "$KERJA/semua"; then
    gagal "keluaran tidak sesuai harapan (< harapan, > hasil)"
fi
if grep -h . "$KERJA"/tls[1-4]; then GAGAL=1; fi
# polos.log dikecualikan: ia memang menerima handshake TLS.
if grep "PELANGGARAN\|Traceback" "$KERJA"/{dasar,penolakan,rusak,diam,jaga,pulih,tls}.log; then gagal "klien melanggar MQTT 3.1.1"; fi
if grep "rahasia-uji\|SANDI-SALAH-XYZ" "$KERJA/semua"; then gagal "sandi bocor ke keluaran"; fi

# --- yang hanya terlihat dari sisi broker ----------------------------------
ada() { grep -qF -- "$2" "$KERJA/$1.log" || gagal "log $1 tidak memuat: $2"; }
ada pulih "PUBLISH putus_puback s/ganda 1 qos 1 ganda 1 simpan 0"
ada pulih "PUBLISH putus_dulu s/dulu 1 qos 1 ganda 1 simpan 0"
if grep -q "PUBLISH putus_bersih .* ganda 1" "$KERJA/pulih.log"; then
    gagal "DUP dikirim ke sesi yang baru"
fi
[ "$(grep -c "^SUBSCRIBE bersih b 1" "$KERJA/pulih.log")" -eq 2 ] || gagal "langganan tidak dipasang ulang"
[ "$(grep -c "^SUBSCRIBE bersih lepas" "$KERJA/pulih.log")" -eq 1 ] || gagal "langganan yang dilepas dipasang ulang"
[ "$(grep -c "^SUBSCRIBE menetap" "$KERJA/pulih.log")" -eq 1 ] || gagal "sesi menetap dilanggan ulang"
ada pulih "  wasiat s/wasiat [0, 255] 1 0"
ada penolakan "ID acak"
ada jaga "SELESAI jaga pamit ping"
ada dasar "SELESAI penerima pamit"

[ "$GAGAL" -eq 0 ] && echo "ok   mqtt terhadap broker tiruan lokal"
exit "$GAGAL"
