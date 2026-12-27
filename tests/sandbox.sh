#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Mode --sandbox: batas yang dijanjikan benar-benar ditegakkan.
#
# Playground web menjalankan SETIAP program pengguna dengan mode ini, jadi
# yang diuji di sini adalah batas keamanan, bukan kenyamanan. Sebelum tes ini
# ada, `soket_dengar()` lolos sepenuhnya: program sandbox bisa memasang
# listener dan memakai port host, padahal `soket_sambung()` sudah ditolak
# sejak awal.
#
# Yang TIDAK dijanjikan mode ini juga diuji (baca/tulis berkas tetap boleh),
# supaya batasnya tercatat dan tidak dikira lebih kuat dari kenyataan.

set -u

SKRIP_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$SKRIP_DIR/.." && pwd)"
cd "$REPO" || exit 1

INDK="./indk"
[ -x "$INDK" ] || INDK="./indk.exe"
if [ ! -x "$INDK" ]; then
    echo "indk tidak ditemukan; jalankan make dulu" >&2
    exit 1
fi

GREEN='\033[0;32m'; RED='\033[0;31m'; NC='\033[0m'
LULUS=0; GAGAL=0

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

# Path yang DITANAM sebagai string di dalam sumber .idk harus bergaya Windows
# di Git Bash: indk.exe adalah biner Windows asli, dan Git Bash hanya
# menerjemahkan path yang menjadi ARGUMEN perintah, bukan yang ada di dalam
# berkas. Tanpa ini `/tmp/tmp.XXXX/...` tidak bisa dibuka.
TMP_IDK="$TMP"
if command -v cygpath >/dev/null 2>&1; then
    TMP_IDK="$(cygpath -m "$TMP")"
fi

periksa() {
    local nama="$1" harap="$2" dapat="$3"
    if [ "$harap" = "$dapat" ]; then
        echo -e "  ${GREEN}OK${NC}   $nama"
        LULUS=$((LULUS+1))
    else
        echo -e "  ${RED}GAGAL${NC} $nama"
        echo "        harap : $harap"
        echo "        dapat : $dapat"
        GAGAL=$((GAGAL+1))
    fi
}

# jalankan <mode> <kode> -> stdout, satu baris
jalankan() {
    local mode="$1" kode="$2"
    printf '%s\n' "$kode" > "$TMP/uji.idk"
    if [ "$mode" = "sandbox" ]; then
        "$INDK" --sandbox "$TMP/uji.idk" 2>&1 | tr -d '\r'
    else
        "$INDK" "$TMP/uji.idk" 2>&1 | tr -d '\r'
    fi
}

# Pembungkus: cetak "ditolak" bila GalatIzin, "JALAN" bila berhasil. Yang
# diperiksa adalah KELAS galatnya, bukan sekadar "ada galat" -- argumen salah
# atau jaringan mati juga memunculkan galat, dan itu bukan bukti sandbox.
# Catatan bahasa: satu blok `coba` tidak boleh punya `kecuali <Tipe>` DAN
# `kecuali e` sekaligus ("'kecuali' tanpa tipe harus menjadi yang terakhir"
# hanya berlaku untuk satu penangan). Jadi ditangkap bertipe, lalu nama
# kelasnya dicetak -- itu sekaligus membuktikan kelas galatnya, bukan cuma
# bahwa ada galat.
bungkus() {
    cat <<EOF
coba {
    $1
    cetak("JALAN")
} kecuali GalatIzin {
    cetak("ditolak")
}
EOF
}

echo "Menguji mode --sandbox"
echo "================================================="

# --- Yang WAJIB ditolak ------------------------------------------------------

for pasangan in \
    "lingkungan:lingkungan()" \
    "ambil_lingkungan:ambil_lingkungan(\"HOME\")" \
    "isi_direktori:isi_direktori(\".\")" \
    "soket_sambung:soket_sambung(\"example.com\", 80)" \
    "soket_dengar:soket_dengar(18087)"
do
    nama="${pasangan%%:*}"
    ekspr="${pasangan#*:}"
    kode="$(bungkus "$ekspr")"

    # Di mode normal harus JALAN -- kalau tidak, "ditolak" di bawah bisa saja
    # berasal dari sebab lain dan tesnya tidak membuktikan apa pun.
    periksa "$nama jalan tanpa sandbox" "JALAN" "$(jalankan normal "$kode")"
    periksa "$nama ditolak dalam sandbox" "ditolak" "$(jalankan sandbox "$kode")"
done

# proses.jalankan ada di modul, jadi butuh impor.
kode_proses="$(cat <<'EOF'
impor proses
coba {
    proses.jalankan(["echo", "x"])
    cetak("JALAN")
} kecuali GalatIzin {
    cetak("ditolak")
}
EOF
)"
periksa "proses.jalankan jalan tanpa sandbox" "JALAN" "$(jalankan normal "$kode_proses")"
periksa "proses.jalankan ditolak dalam sandbox" "ditolak" "$(jalankan sandbox "$kode_proses")"

# Modul berkas (Fase 17): yang membuat, memindah, atau menghapus ditolak.
# Setiap kasus memakai berkasnya sendiri supaya jalan normal tidak bergantung
# pada urutan.
printf 'x' > "$TMP/asal.txt"
for pasangan in \
    "salin_berkas:berkas.salin_berkas(\"$TMP_IDK/asal.txt\", \"$TMP_IDK/salin.txt\")" \
    "ganti_nama:berkas.ganti_nama(\"$TMP_IDK/salin.txt\", \"$TMP_IDK/nama.txt\")" \
    "berkas_sementara:berkas.berkas_sementara(direktori=\"$TMP_IDK\")" \
    "direktori_sementara:berkas.direktori_sementara(direktori=\"$TMP_IDK\")"
do
    nama="${pasangan%%:*}"
    ekspr="${pasangan#*:}"
    kode="$(printf 'impor berkas\n%s' "$(bungkus "$ekspr")")"
    periksa "berkas.$nama jalan tanpa sandbox" "JALAN" "$(jalankan normal "$kode")"
    periksa "berkas.$nama ditolak dalam sandbox" "ditolak" "$(jalankan sandbox "$kode")"
done
kode_unduh="$(printf 'impor jaringan\n%s' "$(bungkus "jaringan.unduh(\"http://127.0.0.1:9/x\", \"$TMP_IDK/u.bin\")")")"
periksa "jaringan.unduh ditolak dalam sandbox" "ditolak" "$(jalankan sandbox "$kode_unduh")"

# --- Galat yang benar --------------------------------------------------------

# GalatIzin adalah turunan GalatOS, jadi penangan GalatOS yang sudah ada di
# kode pengguna ikut menangkapnya.
kode_warisan="$(cat <<'EOF'
coba {
    isi_direktori(".")
    cetak("JALAN")
} kecuali GalatOS {
    cetak("tertangkap GalatOS")
}
EOF
)"
periksa "GalatIzin tertangkap sebagai GalatOS" "tertangkap GalatOS" \
    "$(jalankan sandbox "$kode_warisan")"

# --- Batas yang DISADARI: sandbox bukan jail filesystem ----------------------
#
# Berkas tetap bisa dibaca dan ditulis. Ini bukan kelalaian tes: batas
# filesystem playground ditegakkan container, bukan flag ini. Diuji supaya
# perubahan diam-diam pada janji itu terlihat.

kode_tulis="$(bungkus "tulis_semua(\"$TMP_IDK/bocor.txt\", \"x\")")"
periksa "tulis berkas TETAP boleh (dijaga container, bukan flag)" "JALAN" \
    "$(jalankan sandbox "$kode_tulis")"

kode_baca="$(bungkus "baca_semua(\"$TMP_IDK/bocor.txt\")")"
periksa "baca berkas TETAP boleh (dijaga container, bukan flag)" "JALAN" \
    "$(jalankan sandbox "$kode_baca")"

# --- Flag hanya dikenali sebelum path skrip ---------------------------------
#
# Supaya skrip tetap bisa menerima argumennya sendiri yang kebetulan bernama
# "--sandbox" tanpa diam-diam mematikan/mengaktifkan mode.
# `argumen` adalah variabel global (bukan fungsi): daftar argumen skrip.
printf 'cetak(argumen[0])\n' > "$TMP/arg.idk"
periksa "argumen --sandbox milik skrip tidak dirampas" "--sandbox" \
    "$("$INDK" "$TMP/arg.idk" --sandbox 2>&1 | tr -d '\r')"

echo "================================================="
echo -e "sandbox: ${GREEN}$LULUS lulus${NC}, ${RED}$GAGAL gagal${NC}"
[ "$GAGAL" -eq 0 ] || exit 1
