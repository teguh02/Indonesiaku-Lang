#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Modul `surel` terhadap server SMTP palsu di 127.0.0.1 (tanpa internet):
# TLS implisit, STARTTLS, AUTH, penolakan penurunan ke polos, sertifikat
# salah, server yang putus/diam/menetes, dan sandi yang tidak pernah bocor.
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
    if [ -n "${CI:-}" ]; then echo "GAGAL: surel_server butuh python3 dan openssl"; exit 1; fi
    echo "surel_server: DILEWATI (butuh python3 dan openssl)"
    exit 0
fi

KERJA="tests/.surel_$$"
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

"$PY" tests/bantu/server_surel.py layani "$KERJA" &
SERVER_PID=$!
for _ in $(seq 1 100); do
    [ -f "$KERJA/port.json" ] && break
    sleep 0.1
done

KELUARAN="$(INDK_CA_BUNDLE="$KERJA/sertifikat.pem" "$INDK" tests/bantu/klien_surel.idk "$KERJA" 2>&1 | tr -d '\r'; exit "${PIPESTATUS[0]}")"
HASIL=$?
CA_LAIN="$(INDK_CA_BUNDLE="$KERJA/lain.pem" "$INDK" tests/bantu/klien_surel.idk "$KERJA" ca-lain 2>&1 | tr -d '\r')"

GAGAL=0
if [ "$HASIL" -ne 0 ]; then
    echo "GAGAL: klien keluar dengan kode $HASIL"; GAGAL=1
fi

# Sebab galat soket (sesudah nama host) berbeda per OS, jadi dipotong.
NORMAL="$(printf '%s\n' "$KELUARAN" | sed -E \
    -e 's/^(putus saat DATA -> sambungan) .*/\1/' \
    -e 's/^(diam -> sambungan) .*/\1/' \
    -e 's/^(putus sekali -> sambungan) .*/\1/' \
    -e 's/^(nama sertifikat -> sambungan) .*diterbitkan untuk.*/\1 nama/')"
HARAPAN='login: ["budi@contoh.id"] {"tolak@contoh.id": (550, "5.1.1 tidak dikenal")}
tls: ["budi@contoh.id"]
starttls: ["budi@contoh.id", "b2@contoh.id", "buta@contoh.id"]
nama sertifikat -> sambungan nama
tanpa STARTTLS -> keamanan H tidak menawarkan STARTTLS; pengiriman dibatalkan, tidak dilanjutkan tanpa enkripsi
sisipan STARTTLS -> keamanan H mengirim data polos sesudah STARTTLS; koneksi dibatalkan
auth gagal -> autentikasi autentikasi ke H gagal (kode 535); periksa pengguna dan sandi
gema sandi -> smtp H menolak pengirim: 451 coba lagi *** *** ***
  sementara: benar 451
SIZE server -> pesan ukuran pesan N bita melebihi batas H: 100
lawan menutup: galat
putus saat DATA -> sambungan
putus sesudah DATA -> sambungan koneksi ditutup oleh H; pesan mungkin sudah terkirim
  mungkin terkirim: benar
diam -> sambungan
menetes -> sambungan H melewati batas waktu menjawab
bukan SMTP -> sambungan balasan H bukan SMTP
berbelit -> sambungan balasan H terlalu panjang
putus sekali -> sambungan
pulih: ["budi@contoh.id"]
4xx lalu 5xx -> smtp H menolak semua penerima: 450 4.2.0 coba lagi
  sementara: benar 2
semua ditolak -> smtp H menolak semua penerima: 550 5.1.1 tidak dikenal
  ditolak: {"tolak@contoh.id": (550, "5.1.1 tidak dikenal")}
sesudahnya: ["budi@contoh.id"]'
NORMAL="$(printf '%s\n' "$NORMAL" | sed -E 's/ukuran pesan [0-9]+ bita/ukuran pesan N bita/')"
if [ "$NORMAL" != "$HARAPAN" ]; then
    echo "GAGAL: keluaran tidak sesuai harapan"
    diff <(echo "$HARAPAN") <(echo "$NORMAL")
    GAGAL=1
fi

case "$CA_LAIN" in
    "CA lain -> sambungan"*"tidak tepercaya"*) ;;
    *) echo "GAGAL: sertifikat dari CA lain harus ditolak: $CA_LAIN"; GAGAL=1 ;;
esac

# Sandi, dalam bentuk apa pun, tidak boleh muncul di keluaran.
SANDI='S4ndi-R4hasia!'
for r in "$SANDI" "$(printf '%s' "$SANDI" | openssl base64)" \
         "$(printf '\0toko@contoh.id\0%s' "$SANDI" | openssl base64)"; do
    if printf '%s' "$KELUARAN$CA_LAIN" | grep -qF -- "$r"; then
        echo "GAGAL: sandi bocor ke keluaran"; GAGAL=1
    fi
done

PERIKSA="$("$PY" tests/bantu/server_surel.py periksa "$KERJA" 2>&1 | tr -d '\r')"
if [ "$PERIKSA" != "ok" ]; then
    echo "GAGAL: pemeriksaan pesan yang diterima server"; echo "$PERIKSA"; GAGAL=1
fi

cat > "$KERJA/sandbox.idk" <<'IDK'
impor surel
coba {
    surel.Klien("127.0.0.1", keamanan="tanpa").sambung()
} kecuali GalatIzin sebagai e {
    cetak("ditolak")
}
IDK
SANDBOX="$("$INDK" --sandbox "$KERJA/sandbox.idk" 2>&1 | tr -d '\r')"
if [ "$SANDBOX" != "ditolak" ]; then
    echo "GAGAL: --sandbox harus menolak: $SANDBOX"; GAGAL=1
fi

[ "$GAGAL" -eq 0 ] && echo "ok   surel terhadap server SMTP lokal"
exit "$GAGAL"
