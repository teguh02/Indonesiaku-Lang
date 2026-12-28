#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# REPL tetap berjalan sesudah galat tak tertangkap, jadi closure yang disimpan
# sebelum galat itu harus tetap memegang variabel lokalnya. Dulu tumpukan
# dikosongkan tanpa menutup upvalue, dan closure membaca slot yang sudah dipakai
# ulang. Golden tidak bisa mengujinya: skrip berhenti pada galat pertama.
set -u
cd "$(dirname "$0")/.."
BIN=./indk
[ -x "$BIN" ] || BIN=./indk.exe
[ -x "$BIN" ] || { echo "indk belum dibangun. Jalankan 'make' dulu." >&2; exit 1; }

GAGAL=0
periksa() { # NAMA HARAPAN; kode dari stdin
    local hasil
    hasil="$("$BIN" 2>/dev/null | tr -d '\r' | sed -E 's/^(> |\.\.\. )*//' | grep -v '^$')"
    if [ "$hasil" = "$2" ]; then echo "  ok   $1"
    else echo "  GAGAL $1 (dapat: '$hasil', harap: '$2')"; GAGAL=$((GAGAL+1)); fi
}

periksa "closure bertahan melewati naikkan" "[42, 2]" <<'EOF'
fungsi buat() {
    variabel rahasia = 42
    variabel n = 0
    global baca, naik
    baca = fungsi() { kembalikan [rahasia, n] }
    naik = fungsi() {
        nonlokal n
        n = n + 1
    }
    naikkan GalatNilai
}
buat()
sampah = [1, 2, 3, 4]
naik()
naik()
cetak(baca())
EOF

periksa "closure bertahan melewati galat VM di panggilan bertingkat" "luar dalam" <<'EOF'
fungsi luar() {
    variabel a = "luar"
    fungsi dalam_() {
        variabel b = "dalam"
        global simpan
        simpan = fungsi() { kembalikan a + " " + b }
        kembalikan [1][9]
    }
    dalam_()
}
luar()
x = ["a", "b", "c"]
cetak(simpan())
EOF

# Tugas asinkron punya tumpukan sendiri. Galat dari tugas gagal menembus sampai
# atas, sementara closure bisa berasal dari pemanggil jalankan(), dari tugas yang
# gagal, atau dari tugas lain yang sedang menunggu lalu dibatalkan.
periksa "closure pemanggil jalankan() bertahan saat tugasnya gagal" "[luar, 2]" <<'EOF'
impor asinkron
fungsi buat() {
    variabel a = "luar"
    variabel n = 0
    global baca, naik
    baca = fungsi() { kembalikan "[" + a + ", " + ke_teks(n) + "]" }
    naik = fungsi() {
        nonlokal n
        n = n + 1
    }
    asinkron.jalankan(fungsi() { naikkan GalatNilai })
}
buat()
sampah = ["a", "b", "c", "d"]
naik()
naik()
cetak(baca())
EOF

periksa "closure tugas gagal dan tugas yang dibatalkan bertahan" "gagal menunggu 1" <<'EOF'
impor asinkron
simpan = {}
fungsi isi(k) {
    k.mulai(fungsi() {
        variabel b = "menunggu"
        variabel n = 0
        simpan["lain"] = fungsi() {
            nonlokal n
            n = n + 1
            kembalikan b + " " + ke_teks(n)
        }
        henti(30)
    })
    k.mulai(fungsi() {
        variabel c = "gagal"
        simpan["gagal"] = fungsi() { kembalikan c }
        henti(0.01)
        kembalikan [1][9]
    })
}
asinkron.jalankan(fungsi() { asinkron.kelompok(isi) })
sampah = ["a" * 300, "b" * 300, [1, 2], {"a": 1}]
cetak(simpan["gagal"](), simpan["lain"]())
EOF

echo "FAILED=$GAGAL"
[ "$GAGAL" -eq 0 ]
