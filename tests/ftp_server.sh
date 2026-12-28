#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Modul `ftp` terhadap server FTP/FTPS palsu di 127.0.0.1 (tanpa internet):
# TLS 1.2/1.3 dengan sesi yang wajib diteruskan ke kanal data, PASV ke host
# lain, sertifikat salah, transfer yang putus/terpotong/diam, balasan rusak,
# penyuntikan CR/LF, dan sandi yang tidak pernah bocor.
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
    if [ -n "${CI:-}" ]; then echo "GAGAL: ftp_server butuh python3 dan openssl"; exit 1; fi
    echo "ftp_server: DILEWATI (butuh python3 dan openssl)"
    exit 0
fi

KERJA="tests/.ftp_$$"
mkdir -p "$KERJA"
SERVER_PID=""
bersihkan() {
    [ -n "$SERVER_PID" ] && kill "$SERVER_PID" 2>/dev/null
    rm -rf "$KERJA"
}
trap bersihkan EXIT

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
buat_sertifikat() { # sertifikat, kunci
    openssl req -x509 -newkey rsa:2048 -nodes -days 2 -config "$KERJA/ssl.cnf" \
        -keyout "$KERJA/$2" -out "$KERJA/$1" >"$KERJA/openssl.log" 2>&1 \
        || { cat "$KERJA/openssl.log"; exit 1; }
}
buat_sertifikat sertifikat.pem kunci.pem
buat_sertifikat lain.pem kunci_lain.pem

"$PY" tests/bantu/server_ftp.py "$KERJA" &
SERVER_PID=$!
for _ in $(seq 1 100); do
    [ -f "$KERJA/port.json" ] && break
    sleep 0.1
done

INDK_CA_BUNDLE="$KERJA/sertifikat.pem" "$INDK" tests/bantu/klien_ftp.idk "$KERJA" >"$KERJA/keluar" 2>"$KERJA/galat"
HASIL=$?
CA_LAIN="$(INDK_CA_BUNDLE="$KERJA/lain.pem" "$INDK" tests/bantu/klien_ftp.idk "$KERJA" ca-lain 2>&1 | tr -d '\r')"

GAGAL=0
if [ "$HASIL" -ne 0 ]; then
    echo "GAGAL: klien keluar dengan kode $HASIL"; GAGAL=1
fi
if ! diff <(tr -d '\r' <tests/data/ftp_server.txt) <(tr -d '\r' <"$KERJA/keluar"); then
    echo "GAGAL: keluaran tidak sesuai harapan"; GAGAL=1
fi

# Satu peringatan per koneksi polos, dan tidak ada isi stderr lain.
if [ "$(grep -c '^PERINGATAN: FTP polos ke ' "$KERJA/galat")" -ne 4 ] || [ "$(wc -l <"$KERJA/galat")" -ne 4 ]; then
    echo "GAGAL: peringatan FTP polos"; cat "$KERJA/galat"; GAGAL=1
fi

case "$CA_LAIN" in
    "CA lain -> sambungan"*"tidak tepercaya"*) ;;
    *) echo "GAGAL: sertifikat dari CA lain harus ditolak: $CA_LAIN"; GAGAL=1 ;;
esac

if cat "$KERJA/keluar" "$KERJA/galat" | grep -qF 'S4ndi-R4hasia!' || printf '%s' "$CA_LAIN" | grep -qF 'S4ndi-R4hasia!'; then
    echo "GAGAL: sandi bocor ke keluaran"; GAGAL=1
fi

# Dari sisi server: sandi hanya lewat TLS (kecuali skenario polos), dan tidak
# pernah dikirim ke server yang menolak atau menyusupi AUTH TLS.
for l in "$KERJA"/*.log; do
    case "$(basename "$l")" in polos.log|nlst.log|dos.log|anonim.log|openssl.log) continue ;; esac
    if grep -E '^POLOS (USER|PASS)' "$l"; then
        echo "GAGAL: login tanpa enkripsi di $(basename "$l")"; GAGAL=1
    fi
done
if grep -h 'DELE /b\|DELE /c' "$KERJA"/*.log; then
    echo "GAGAL: perintah FTP tersuntik"; GAGAL=1
fi
if grep -l 'diteruskan=False' "$KERJA"/*.log || ! grep -q 'diteruskan=True' "$KERJA/tls12.log" || ! grep -q 'diteruskan=True' "$KERJA/tls13.log"; then
    echo "GAGAL: sesi TLS tidak diteruskan ke kanal data"; GAGAL=1
fi

# Satu klien dipakai dua tugas asinkron; servernya di dalam proses itu sendiri.
"$INDK" tests/bantu/ftp_satu_tugas.idk "$KERJA" >"$KERJA/tugas" 2>&1
if ! diff <(tr -d '\r' <tests/data/ftp_satu_tugas.txt) <(tr -d '\r' <"$KERJA/tugas" | grep -v '^PERINGATAN: FTP polos ke '); then
    echo "GAGAL: satu klien FTP untuk satu tugas"; GAGAL=1
fi

cat > "$KERJA/sandbox.idk" <<'IDK'
impor ftp
coba {
    ftp.Klien("127.0.0.1").sambung()
} kecuali GalatIzin sebagai e {
    cetak("ditolak")
}
IDK
SANDBOX="$("$INDK" --sandbox "$KERJA/sandbox.idk" 2>&1 | tr -d '\r')"
if [ "$SANDBOX" != "ditolak" ]; then
    echo "GAGAL: --sandbox harus menolak: $SANDBOX"; GAGAL=1
fi

[ "$GAGAL" -eq 0 ] && echo "ok   ftp terhadap server FTP/FTPS lokal"
exit "$GAGAL"
