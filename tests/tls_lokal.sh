#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Klien TLS terhadap server lokal (openssl s_server), tanpa internet.
#
# Kenapa ada di samping https_klien.sh: berkas itu butuh internet dan bundel CA
# sistem, jadi tidak pernah jalan di Windows. Akibatnya TLS 1.3 rusak di paket
# Windows tanpa ketahuan (T-W14): mbedTLS 3.6.2 yang dibangun GCC 15 gagal
# dengan "SSL - Internal error", karena `union x = {0}` di GCC 15 tidak lagi
# mengosongkan seluruh union.
#
# Versi protokol DIPAKSA di server dan dicocokkan dengan jawabannya, supaya
# penurunan diam-diam ke TLS 1.2 tidak terhitung lulus.
set -u

akar="$(cd "$(dirname "$0")/.." && pwd)"
indk="$akar/indk"
[ -x "$indk" ] || indk="$akar/indk.exe"

if ! command -v openssl >/dev/null 2>&1; then
    echo "tls_lokal: DILEWATI (openssl tidak ada)"
    exit 0
fi

tmp="$(mktemp -d)"
pid=""
bersih() {
    [ -n "$pid" ] && kill "$pid" 2>/dev/null
    wait 2>/dev/null
    rm -rf "$tmp"
}
trap bersih EXIT

# indk.exe adalah program Windows asli: beri jalur Windows, bukan /tmp/...
jalur="$tmp"
command -v cygpath >/dev/null 2>&1 && jalur="$(cygpath -m "$tmp")"

cat > "$tmp/ssl.cnf" <<'EOF'
[req]
distinguished_name = dn
x509_extensions = v3
prompt = no
[dn]
CN = localhost
[v3]
subjectAltName = DNS:localhost
basicConstraints = critical,CA:TRUE
EOF
for nama in sah lain; do
    if ! (cd "$tmp" && openssl req -x509 -newkey rsa:2048 -nodes -days 2 \
            -config ssl.cnf -keyout "$nama.kunci" -out "$nama.pem") >/dev/null 2>&1; then
        echo "tls_lokal: GAGAL membuat sertifikat uji"
        exit 1
    fi
done

cat > "$tmp/klien.idk" <<'EOF'
impor "pustaka/http.idk"
coba {
    variabel r = http_ambil("https://localhost:" + argumen[0] + "/", "GET", kosong, "", 0)
    variabel versi = "versi tidak dikenal"
    untuk v dalam ["TLSv1.2", "TLSv1.3"] {
        jika ("Protocol  : " + v) dalam r.badan { versi = v }
    }
    cetak("DITERIMA", r.status, versi)
} kecuali GalatOS sebagai e {
    cetak("DITOLAK", e.pesan)
}
EOF

# Di dalam tugas asinkron, TLS memblokir (belum menunda) tetapi hasilnya harus
# sama, dan tugas lain harus tetap jalan sesudahnya.
cat > "$tmp/tugas.idk" <<'EOF'
impor asinkron
impor "pustaka/http.idk"
fungsi ambil() {
    variabel r = http_ambil("https://localhost:" + argumen[0] + "/", "GET", kosong, "", 5)
    kembalikan [r.status, panjang(r.badan) > 0]
}
coba {
    cetak("TUGAS", asinkron.jalankan(fungsi() {
        kembalikan asinkron.kelompok(fungsi(k) {
            variabel detak = k.mulai(fungsi() {
                untuk i dalam rentang(3) { henti(0.01) }
                kembalikan "detak"
            })
            variabel hasil = [k.mulai(ambil).tunggu(), ambil(), detak.tunggu()]
            kembalikan hasil
        })
    }))
} kecuali GalatOS sebagai e {
    cetak("DITOLAK", e.pesan)
}
EOF

mulai_server() { # opsi versi; mengisi $port dan $pid
    local coba i
    for coba in 1 2 3 4 5; do
        port=$((20000 + RANDOM % 20000))
        : > "$tmp/server.log"
        (cd "$tmp" && exec openssl s_server -accept "$port" -cert sah.pem -key sah.kunci \
            -www "$1") > "$tmp/server.log" 2>&1 &
        pid=$!
        for i in $(seq 1 50); do
            grep -q ACCEPT "$tmp/server.log" && return 0
            kill -0 "$pid" 2>/dev/null || break   # port terpakai: coba port lain
            sleep 0.1
        done
        kill "$pid" 2>/dev/null
        wait "$pid" 2>/dev/null
        pid=""
    done
    return 1
}

lulus=0
gagal=0
periksa() { # nama, awalan yang diharapkan, bundel CA, skrip
    local keluaran
    keluaran="$(cd "$akar" && INDK_CA_BUNDLE="$jalur/$3" "$indk" "$jalur/${4:-klien.idk}" "$port" 2>&1)"
    case "$keluaran" in
        $2*) echo "  ok   $1"; lulus=$((lulus + 1)) ;;
        *)   echo "  GAGAL $1"
             echo "        harap    : $2"
             echo "        keluaran : $keluaran"
             gagal=$((gagal + 1)) ;;
    esac
}

echo "Menguji klien TLS terhadap server lokal"
for versi in 1.3 1.2; do
    if ! mulai_server "-tls${versi/./_}"; then
        echo "  GAGAL server TLS $versi tidak mau jalan:"
        sed 's/^/        /' "$tmp/server.log"
        gagal=$((gagal + 1))
        continue
    fi
    periksa "TLS $versi: CA tepercaya diterima" "DITERIMA 200 TLSv$versi" sah.pem
    periksa "TLS $versi: CA tak dikenal ditolak" "DITOLAK *tidak tepercaya" lain.pem
    periksa "TLS $versi: di dalam tugas" "TUGAS \[\[200, benar\], \[200, benar\], \"detak\"\]" sah.pem tugas.idk
    periksa "TLS $versi: di dalam tugas, CA tak dikenal ditolak" "DITOLAK *tidak tepercaya" lain.pem tugas.idk
    kill "$pid" 2>/dev/null
    wait "$pid" 2>/dev/null
    pid=""
done

echo "tls_lokal: $lulus lulus, $gagal gagal"
[ "$gagal" -eq 0 ]
