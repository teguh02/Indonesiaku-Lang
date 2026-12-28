#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Skrip autocomplete pustaka/cli.idk dijalankan di shell ASLINYA: Bash, zsh,
# fish, dan PowerShell. Shell yang tidak terpasang dilaporkan LEWAT, bukan
# lulus. Pembuatnya examples/cli_lengkapi.idk.
#
# zsh diuji dengan compadd/compdef tiruan (pelengkap sungguhan butuh terminal
# interaktif); Bash, fish, dan PowerShell memakai mesin pelengkapnya sendiri.
set -u
AKAR="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$AKAR/indk"; [ -x "$BIN" ] || BIN="$AKAR/indk.exe"
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
cd "$TMP" || exit 1
GAGAL=0

skrip() { "$BIN" "$AKAR/examples/cli_lengkapi.idk" "$1" | tr -d '\r' > "$2" && [ -s "$2" ]; }

# periksa SHELL HARAP BARIS -> saran untuk BARIS (kursor di ujungnya), satu
# per kata, dibandingkan tanpa melihat urutan.
periksa() {
    local dapat harap
    dapat="$("saran_$1" "$3" 2>&1 | tr -d '\r' | tr ' ' '\n' | sed '/^$/d' | LC_ALL=C sort | tr '\n' ' ')"
    harap="$(printf '%s\n' $2 | LC_ALL=C sort | tr '\n' ' ')"
    if [ "$dapat" = "$harap" ]; then echo "  ok   $1: '$3'"
    else echo "  GAGAL $1: '$3': harap '$harap', dapat '$dapat'"; GAGAL=1; fi
}

saran_bash() {
    bash --norc -c '. ./s.bash; complete -p toko-uji >/dev/null || exit 1
        read -r -a COMP_WORDS <<< "$1"; case "$1" in *" ") COMP_WORDS+=("");; esac
        COMP_CWORD=$((${#COMP_WORDS[@]} - 1)); _toko_uji_lengkapi; echo "${COMPREPLY[*]}"' _ "$1"
}
saran_zsh() {
    zsh -f -c 'compdef() { [[ "$1 $2" = "_toko_uji_lengkapi toko-uji" ]] || echo SALAH-DAFTAR; }
        compadd() { shift; local k; for k in "$@"; do [[ "$k" = "${words[CURRENT]}"* ]] && print -r -- "$k"; done; true; }
        . ./s.zsh; words=(${=1}); [[ "$1" = *" " ]] && words+=("")
        CURRENT=$#words; _toko_uji_lengkapi' _ "$1"
}
saran_fish() { fish --no-config -c 'source ./s.fish; complete -C $argv[1]' "$1"; }
saran_powershell() {
    "$PS" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File ./uji.ps1 "$1"
}
cat > uji.ps1 <<'P'
param($baris)
. ./s.ps1
(TabExpansion2 -inputScript $baris -cursorColumn $baris.Length).CompletionMatches | ForEach-Object { $_.CompletionText }
P

uji_semua() {
    periksa "$1" "-h --bantuan --versi -r --rinci barang Barang" "toko-uji "
    periksa "$1" "barang" "toko-uji ba"
    periksa "$1" "Barang" "toko-uji Ba"
    periksa "$1" "-h --bantuan tambah tampil" "toko-uji barang "
    periksa "$1" "tambah tampil" "toko-uji barang ta"
    periksa "$1" "-h --bantuan --harga" "toko-uji barang tambah "
    periksa "$1" "-h --bantuan --harga" "toko-uji -r barang tambah kopi "
    periksa "$1" "-h --bantuan --semua" "toko-uji Barang "
}

echo "lengkapi_shell.sh: autocomplete di shell aslinya"
skrip bash s.bash || { echo "  GAGAL membuat skrip bash"; exit 1; }
uji_semua bash
periksa bash "--bantuan --harga" "toko-uji barang tambah --"

for s in zsh fish; do
    if command -v "$s" >/dev/null 2>&1; then
        skrip "$s" "s.$s" || { echo "  GAGAL membuat skrip $s"; exit 1; }
        uji_semua "$s"
        periksa "$s" "--bantuan --harga" "toko-uji barang tambah --"
    else
        echo "  LEWAT $s: tidak terpasang, skripnya BELUM terbukti di sini"
    fi
done

ADA_PS=0
skrip powershell s.ps1 || { echo "  GAGAL membuat skrip powershell"; exit 1; }
for PS in pwsh powershell; do
    command -v "$PS" >/dev/null 2>&1 || continue
    ADA_PS=1
    echo "  ($PS)"
    uji_semua powershell
    # Windows PowerShell 5.1 tidak memanggil pelengkap sesudah "-" diketik.
    [ "$PS" = pwsh ] && periksa powershell "--bantuan --harga" "toko-uji barang tambah --"
done
[ "$ADA_PS" = 1 ] || echo "  LEWAT powershell: tidak terpasang, skripnya BELUM terbukti di sini"

[ "$GAGAL" = 0 ] && { echo "lengkapi_shell.sh: SEMUA LULUS"; exit 0; }
echo "lengkapi_shell.sh: ADA YANG GAGAL"
exit 1
