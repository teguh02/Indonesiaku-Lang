#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Berkas besar lewat modul `aliran` (Fase 23): dibuat, disalin dan di-hash
# sepotong demi sepotong dengan memori yang tidak mengikuti ukuran berkas.
#
# Di Linux batas memorinya ditegakkan `ulimit -v`: berkasnya lebih besar dari
# seluruh ruang alamat yang diizinkan, jadi memuatnya utuh pasti gagal. Di
# macOS dan Git Bash `ulimit -v` tidak berlaku; di sana hanya isinya diperiksa.
#
#   MB=200 bash tests/aliran_besar.sh     # ukuran lain (bawaan 64)
set -u
cd "$(dirname "$0")/.."

INDK="./indk"
[ -x "$INDK" ] || INDK="./indk.exe"
if [ ! -x "$INDK" ]; then
    echo "GAGAL: indk belum dibangun"
    exit 1
fi
MB="${MB:-64}"
BATAS_KB=49152
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
DIR="$TMP"
command -v cygpath >/dev/null 2>&1 && DIR="$(cygpath -m "$TMP")"
GAGAL=0

periksa() { # nama harap dapat
    if [ "$2" = "$3" ]; then
        echo "  ok   $1"
    else
        echo "  GAGAL $1"
        echo "    harap: $2"
        echo "    dapat: $3"
        GAGAL=1
    fi
}

cat > "$TMP/besar.idk" <<'IDK'
impor aliran
impor berkas
impor kripto
asal = argumen[0] + "/besar.bin"
tujuan = argumen[0] + "/salinan.bin"
potongan_ke = ke_bulat(argumen[1]) * 16
blok = [(i * 7 + 13) & 255 untuk i dalam rentang(65536)]
dengan aliran.buka(asal, "t") sebagai f {
    untuk i dalam rentang(potongan_ke) {
        blok[i % 65536] = i & 255
        f.tulis(blok)
    }
}
h = kripto.Sha256()
dengan aliran.buka(asal) sebagai masuk {
    dengan aliran.buka(tujuan, "t") sebagai keluaran {
        untuk p dalam masuk.potongan() {
            h.perbarui(p)
            keluaran.tulis(p)
        }
    }
}
cetak(berkas.info(tujuan)["ukuran"] == potongan_ke * 65536)
cetak(h.heksa() == berkas.sha256(asal), h.heksa() == berkas.sha256(tujuan))
IDK

harap="$(printf 'benar\nbenar benar')"
if [ "$(uname -s)" = "Linux" ]; then
    dapat="$( (ulimit -v "$BATAS_KB"; "$INDK" "$TMP/besar.idk" "$DIR" "$MB") 2>&1)"
    periksa "$MB MB dibuat, disalin, di-hash dengan ruang alamat $((BATAS_KB / 1024)) MB" "$harap" "$dapat"
    # Pembanding: batas itu memang mustahil dilewati dengan memuat utuh.
    printf 'baca_semua(argumen[0])\n' > "$TMP/utuh.idk"
    (ulimit -v "$BATAS_KB"; "$INDK" "$TMP/utuh.idk" "$DIR/besar.bin") >/dev/null 2>&1
    periksa "memuat utuh di bawah batas yang sama gagal" "ya" "$([ $? -ne 0 ] && echo ya || echo tidak)"
else
    dapat="$("$INDK" "$TMP/besar.idk" "$DIR" "$MB" 2>&1 | tr -d '\r')"
    periksa "$MB MB dibuat, disalin, di-hash (memori tidak dibatasi di OS ini)" "$harap" "$dapat"
fi
rm -f "$TMP/besar.bin" "$TMP/salinan.bin"

# Disk penuh: tulis() hanya mengisi penampung, jadi kegagalannya baru muncul
# di siram() atau tutup(). Diam saja di sini berarti kehilangan data.
if [ -c /dev/full ] && [ "$(uname -s)" = "Linux" ]; then
    cat > "$TMP/penuh.idk" <<'IDK'
impor aliran
f = aliran.buka("/dev/full", "t")
cetak(f.tulis("isi"))
coba { f.siram() } kecuali GalatOS sebagai e { cetak(e.pesan) }
f = aliran.buka("/dev/full", "t")
f.tulis("isi")
coba { f.tutup() } kecuali GalatOS sebagai e { cetak(e.pesan) }
f.tutup()
coba {
    dengan aliran.buka("/dev/full", "t") sebagai g { g.tulis("isi") }
} kecuali GalatOS sebagai e { cetak("dengan:", e.pesan) }
IDK
    harap="3
aliran.siram(): '/dev/full' gagal ditulis
aliran.tutup(): '/dev/full' gagal ditulis
dengan: aliran.tutup(): '/dev/full' gagal ditulis"
    periksa "disk penuh dilaporkan siram(), tutup(), dan dengan" "$harap" "$("$INDK" "$TMP/penuh.idk" 2>&1)"
fi

# Aturan --sandbox sama dengan buka_berkas(): berkas biasa boleh.
printf 'impor aliran\ndengan aliran.buka(argumen[0], "t") sebagai f { cetak(f.tulis([0, 255])) }\n' > "$TMP/kotak.idk"
periksa "--sandbox sama dengan buka_berkas()" "2" "$("$INDK" --sandbox "$TMP/kotak.idk" "$DIR/kotak.bin" 2>&1 | tr -d '\r')"

if [ "$GAGAL" -eq 0 ]; then
    echo "ok   aliran: berkas besar dengan memori kecil"
else
    echo "GAGAL: aliran"
fi
exit "$GAGAL"
