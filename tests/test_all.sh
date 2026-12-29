#!/bin/bash
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# =================================================
#  INDONESIAKU - GOLDEN OUTPUT TEST SUITE (Linux/macOS)
#  Builds the project, runs every example, and asserts
#  stdout matches tests/expected/<name>.out.
#  Exits non-zero on any failure so CI can gate on it.
# =================================================

set -u

RED='\033[0;31m'; GREEN='\033[0;32m'; BLUE='\033[0;34m'; NC='\033[0m'

# Resolve repo root (parent of this script's dir)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(dirname "$SCRIPT_DIR")"
cd "$REPO"

echo -e "${BLUE}Building Indonesiaku...${NC}"
if [ ! -f Makefile ]; then
    echo -e "${RED}Error: Makefile not found!${NC}"; exit 1
fi
make clean
# EXTRA_CFLAGS diteruskan supaya rebuild di sini memakai flag yang SAMA
# dengan build rilis. Tanpa ini 'make' polos menimpa binari ber-march
# yang baru dibangun, dan artefak rilis v1.3.0 kembali menuntut AVX2
# meski workflow-nya sudah benar.
make EXTRA_CFLAGS="${EXTRA_CFLAGS:-}"
if [ ! -f ./indk ]; then
    echo -e "${RED}Error: Binary 'indk' not found after build!${NC}"; exit 1
fi
echo -e "${GREEN}Build successful!${NC}"
echo ""

EXPECTED_DIR="$REPO/tests/expected"
if [ ! -d "$EXPECTED_DIR" ]; then
    echo -e "${RED}Error: tests/expected not found!${NC}"; exit 1
fi

TOTAL=0; PASSED=0; FAILED=0
FAILURES=""

echo -e "${BLUE}=================================================${NC}"
echo -e "${BLUE}  INDONESIAKU - GOLDEN OUTPUT TESTS${NC}"
echo -e "${BLUE}=================================================${NC}"

for exp in "$EXPECTED_DIR"/*.out; do
    name="$(basename "$exp" .out)"
    TOTAL=$((TOTAL+1))

    # Find the matching source under examples/ (any subdir)
    src="$(find examples -type f -name "$name.idk" | head -n1)"
    if [ -z "$src" ]; then
        echo -e "  ${RED}x${NC} $name  (no matching .idk source)"
        FAILED=$((FAILED+1)); FAILURES="$FAILURES $name"; continue
    fi

    errfile="$(mktemp)"
    actual="$(./indk "$src" 2>"$errfile")"; code=$?
    stderr="$(cat "$errfile")"; rm -f "$errfile"
    expected="$(cat "$exp")"

    if [ "$code" -eq 0 ] && [ "$actual" = "$expected" ] && [ -z "$stderr" ]; then
        echo -e "  ${GREEN}+${NC} $name"
        PASSED=$((PASSED+1))
    else
        if [ "$code" -ne 0 ]; then reason="exit=$code"
        elif [ -n "$stderr" ]; then reason="stderr: $stderr"
        else reason="output mismatch"; fi
        echo -e "  ${RED}x${NC} $name  ($reason)"
        FAILED=$((FAILED+1)); FAILURES="$FAILURES $name"
    fi
done

# Error tests: tests/galat/<name>.idk must exit non-zero and print exactly
# tests/galat/<name>.err to stderr (compile errors, uncatchable runtime errors).
if [ -d tests/galat ]; then
    echo -e "${BLUE}  -- tes galat (tests/galat) --${NC}"
    for exp in tests/galat/*.err; do
        [ -e "$exp" ] || continue
        name="$(basename "$exp" .err)"
        TOTAL=$((TOTAL+1))
        src="tests/galat/$name.idk"
        if [ ! -f "$src" ]; then
            echo -e "  ${RED}x${NC} galat/$name  (no matching .idk source)"
            FAILED=$((FAILED+1)); FAILURES="$FAILURES galat/$name"; continue
        fi

        # Timeout wajib: sebuah regresi parser bisa membuat kompilasi
        # MENGGANTUNG, bukan gagal. Tanpa batas ini suite berhenti diam-diam
        # sampai CI membunuhnya dan tidak ada yang tahu tes mana penyebabnya
        # (lihat tests/galat/sarang_fungsi_anonim_hang.idk). timeout(1) tidak ada di
        # macOS bawaan, jadi dipakai hanya bila tersedia.
        if command -v timeout >/dev/null 2>&1; then
            stderr="$(timeout 30 ./indk "$src" 2>&1 >/dev/null)"; code=$?
        else
            stderr="$(./indk "$src" 2>&1 >/dev/null)"; code=$?
        fi
        expected="$(cat "$exp")"

        if [ "$code" -eq 124 ]; then
            # timeout(1) memakai 124. Galatnya sudah tercetak SEBELUM parser
            # menggantung, jadi stderr cocok dan exit != 0: tanpa cek ini tes
            # yang menggantung malah dihitung LULUS.
            echo -e "  ${RED}x${NC} galat/$name  (menggantung >30 detik)"
            FAILED=$((FAILED+1)); FAILURES="$FAILURES galat/$name"; continue
        fi

        if [ "$code" -ne 0 ] && [ "$stderr" = "$expected" ]; then
            echo -e "  ${GREEN}+${NC} galat/$name"
            PASSED=$((PASSED+1))
        else
            if [ "$code" -eq 0 ]; then reason="exit=0, expected an error"
            else reason="stderr mismatch: $stderr"; fi
            echo -e "  ${RED}x${NC} galat/$name  ($reason)"
            FAILED=$((FAILED+1)); FAILURES="$FAILURES galat/$name"
        fi
    done
fi

# Contoh di website/panduan/ adalah dokumentasi yang hidup: kalau tidak diuji,
# ia membusuk diam-diam. Syarat Rilis 1.0 di docs/ROADMAP.md.
if [ -f tests/test_panduan.sh ]; then
    echo ""
    if bash tests/test_panduan.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES panduan"
    fi
    TOTAL=$((TOTAL+1))
fi

# readFile() pernah overflow pada pipe: regresi permanen.
if [ -f tests/test_baca_sumber.sh ]; then
    echo ""
    if bash tests/test_baca_sumber.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES baca-sumber"
    fi
    TOTAL=$((TOTAL+1))
fi

# input()/REPL pernah memotong baris pada 1023 bita (T-U10).
if [ -f tests/test_baris_panjang.sh ]; then
    echo ""
    if bash tests/test_baris_panjang.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES baris-panjang"
    fi
    TOTAL=$((TOTAL+1))
fi

# BOM UTF-8 di awal stdin (pipa PowerShell) dibuang sekali (T-W12).
if [ -f tests/test_stdin_bom.sh ]; then
    echo ""
    if bash tests/test_stdin_bom.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES stdin-bom"
    fi
    TOTAL=$((TOTAL+1))
fi

# Closure yang disimpan sebelum galat tak tertangkap, dilanjutkan di REPL.
if [ -f tests/repl_galat.sh ]; then
    echo ""
    if bash tests/repl_galat.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES repl-galat"
    fi
    TOTAL=$((TOTAL+1))
fi

# Jalur skrip/argumen/nama berkas non-ASCII (T-W1): regresi permanen.
if [ -f tests/test_jalur_unicode.sh ]; then
    echo ""
    if bash tests/test_jalur_unicode.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES jalur-unicode"
    fi
    TOTAL=$((TOTAL+1))
fi

# Ekstraksi arsip tidak menulis melalui tautan yang sudah ada (Fase 23).
if [ -f tests/test_arsip_tautan.sh ]; then
    echo ""
    if bash tests/test_arsip_tautan.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES arsip-tautan"
    fi
    TOTAL=$((TOTAL+1))
fi

# Zona waktu IANA dan DST dibandingkan dengan zoneinfo Python (Fase 19).
if [ -f tests/zona_waktu.sh ]; then
    echo ""
    if bash tests/zona_waktu.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES zona-waktu"
    fi
    TOTAL=$((TOTAL+1))
fi

# Berkas besar dibaca/ditulis bertahap dengan memori kecil (Fase 23).
if [ -f tests/aliran_besar.sh ]; then
    echo ""
    if bash tests/aliran_besar.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES aliran-besar"
    fi
    TOTAL=$((TOTAL+1))
fi

# Performa parsing badan: urlencoded harus LINEAR, bukan kuadratik.
# Yang diperiksa bentuk pertumbuhan (2x ukuran -> ~2x waktu), bukan ambang
# detik, supaya runner lambat tidak membuatnya merah palsu.
if [ -f tests/web_badan_performa.sh ]; then
    echo ""
    if bash tests/web_badan_performa.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-badan-performa"
    fi
    TOTAL=$((TOTAL+1))
fi

# Kebocoran resource: fd tidak boleh tumbuh di jalur galat, putus, badan besar.
if [ -f tests/kebocoran_resource.sh ]; then
    echo ""
    if bash tests/kebocoran_resource.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES kebocoran-resource"
    fi
    TOTAL=$((TOTAL+1))
fi

# Driver MySQL/MariaDB (Fase 10 WDB-02).
if [ -f tests/my_driver.sh ]; then
    if bash tests/my_driver.sh > /tmp/idk_my.log 2>&1; then
        echo -e "  ${GREEN}+${NC} my_driver"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} my_driver"
        sed 's/^/      /' /tmp/idk_my.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES my_driver"
    fi
    TOTAL=$((TOTAL+1))
fi

# Driver PostgreSQL (Fase 10): terhadap server sungguhan di container.
# Melewati diri sendiri bila Docker tidak ada.
if [ -f tests/pg_driver.sh ]; then
    if bash tests/pg_driver.sh > /tmp/idk_pg.log 2>&1; then
        echo -e "  ${GREEN}+${NC} pg_driver"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} pg_driver"
        sed 's/^/      /' /tmp/idk_pg.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES pg_driver"
    fi
    TOTAL=$((TOTAL+1))
fi

# Klien Redis (Fase 21): server RESP palsu, TLS, dan Redis sungguhan di Docker.
# Bagian yang alatnya tidak ada dilewati dengan pesan LEWAT.
if [ -f tests/redis_driver.sh ]; then
    if bash tests/redis_driver.sh > /tmp/idk_redis.log 2>&1; then
        echo -e "  ${GREEN}+${NC} redis_driver"
        grep "LEWAT" /tmp/idk_redis.log
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} redis_driver"
        sed 's/^/      /' /tmp/idk_redis.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES redis_driver"
    fi
    TOTAL=$((TOTAL+1))
fi

# API bersama db.idk: satu skrip .idk dijalankan terhadap ketiga backend dan
# harus menghasilkan keluaran identik (WDB-04).
if [ -f tests/db_bersama.sh ]; then
    if bash tests/db_bersama.sh > /tmp/idk_dbbersama.log 2>&1; then
        echo -e "  ${GREEN}+${NC} db_bersama"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} db_bersama"
        sed 's/^/      /' /tmp/idk_dbbersama.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES db_bersama"
    fi
    TOTAL=$((TOTAL+1))
fi

# Sabotase migrasi skema (WDB-05): tiap jaminan dilucuti dan wajib membuat
# golden/tes galat merah. Hanya butuh SQLite, jadi selalu bisa dijalankan.
#
# Linux/macOS saja, dan itu disengaja: ini meta-test yang memeriksa apakah tes
# LAIN menangkap kerusakan. Tes perilakunya sendiri — golden
# tests/expected/migrasi_skema.out plus tests/galat/migrasi_*.err — ditemukan
# otomatis oleh harness di ketiga OS termasuk tests/test_all.ps1.
if [ -f tests/migrasi_sabotase.sh ]; then
    if bash tests/migrasi_sabotase.sh > /tmp/idk_migrasi_sab.log 2>&1; then
        echo -e "  ${GREEN}+${NC} migrasi_sabotase"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} migrasi_sabotase"
        sed 's/^/      /' /tmp/idk_migrasi_sab.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES migrasi_sabotase"
    fi
    TOTAL=$((TOTAL+1))
fi

# Sabotase mesin templat (SSR-01..04, SSR-06): tiap jaminan keamanan dilucuti
# dan wajib membuat golden merah. Murni .idk, tanpa dependensi eksternal.
#
# Linux/macOS saja, alasan sama seperti migrasi di atas: ini meta-test. Tes
# perilakunya — examples/templat_dasar.idk + tests/expected/templat_dasar.out —
# ditemukan otomatis oleh harness golden di ketiga OS, termasuk
# tests/test_all.ps1.
if [ -f tests/templat_sabotase.sh ]; then
    if bash tests/templat_sabotase.sh > /tmp/idk_templat_sab.log 2>&1; then
        echo -e "  ${GREEN}+${NC} templat_sabotase"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} templat_sabotase"
        sed 's/^/      /' /tmp/idk_templat_sab.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES templat_sabotase"
    fi
    TOTAL=$((TOTAL+1))
fi

# Cache parsing templat (SSR-08): hasil wajib identik dengan jalur tanpa cache,
# dan berkas yang disunting wajib langsung terlihat. Tanpa uji ini, cache yang
# membeku baru ketahuan saat seseorang menyunting templat di produksi.
# Portabel (bash + indk saja), tapi lihat catatan di .github/workflows/test.yml
# soal resolusi mtime di Windows.
if [ -f tests/templat_cache.sh ]; then
    if bash tests/templat_cache.sh > /tmp/idk_templat_cache.log 2>&1; then
        echo -e "  ${GREEN}+${NC} templat_cache"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} templat_cache"
        sed 's/^/      /' /tmp/idk_templat_cache.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES templat_cache"
    fi
    TOTAL=$((TOTAL+1))
fi

# Mode --sandbox (Fase 8): batas keamanan yang dipakai playground web.
# Portabel (bash + indk), tidak butuh jaringan keluar.
if [ -f tests/sandbox.sh ]; then
    if bash tests/sandbox.sh > /tmp/idk_sandbox.log 2>&1; then
        echo -e "  ${GREEN}+${NC} sandbox"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} sandbox"
        sed 's/^/      /' /tmp/idk_sandbox.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES sandbox"
    fi
    TOTAL=$((TOTAL+1))
fi

# API embedding C (Fase 8): libindk.a benar-benar dikompilasi dan dijalankan
# dari program C. Butuh kompiler C, yang selalu ada di mesin yang baru saja
# membangun indk; tes melewati diri sendiri bila $CC tidak ditemukan.
if [ -f tests/embedding.sh ]; then
    if bash tests/embedding.sh > /tmp/idk_embed.log 2>&1; then
        echo -e "  ${GREEN}+${NC} embedding"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} embedding"
        sed 's/^/      /' /tmp/idk_embed.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES embedding"
    fi
    TOTAL=$((TOTAL+1))
fi

# Kebijakan ABI (Fase 15): simbol dan tata letak publik libindk.a tidak berubah
# tanpa disengaja, host lama dan host C++ tetap berjalan.
if [ -f tests/abi.sh ]; then
    if bash tests/abi.sh > /tmp/idk_abi.log 2>&1; then
        echo -e "  ${GREEN}+${NC} abi"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} abi"
        sed 's/^/      /' /tmp/idk_abi.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES abi"
    fi
    TOTAL=$((TOTAL+1))
fi

# Diagnosis templat (SSR-09): pesan galat menyebut berkas, batas tetap
# berlaku, dan parsing linear terhadap jumlah tag. Portabel (bash + indk).
if [ -f tests/templat_diagnosis.sh ]; then
    if bash tests/templat_diagnosis.sh > /tmp/idk_templat_diag.log 2>&1; then
        echo -e "  ${GREEN}+${NC} templat_diagnosis"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} templat_diagnosis"
        sed 's/^/      /' /tmp/idk_templat_diag.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES templat_diagnosis"
    fi
    TOTAL=$((TOTAL+1))
fi

# Render templat lewat respons HTTP sungguhan (SSR-07): status, header, dan
# halaman galat yang tidak membocorkan jalur berkas. Butuh soket TCP lokal,
# jadi Linux/macOS saja — sub-suite Git Bash Windows tidak menjalankannya.
if [ -f tests/web_templat_server.sh ]; then
    if bash tests/web_templat_server.sh > /tmp/idk_web_templat.log 2>&1; then
        echo -e "  ${GREEN}+${NC} web_templat_server"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} web_templat_server"
        sed 's/^/      /' /tmp/idk_web_templat.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web_templat_server"
    fi
    TOTAL=$((TOTAL+1))
fi

# REST API di atas PostgreSQL (Fase 11 langkah 7): CRUD lewat HTTP sungguhan.
if [ -f tests/api_siswa_pg_server.sh ]; then
    if bash tests/api_siswa_pg_server.sh > /tmp/idk_apipg_uji.log 2>&1; then
        echo -e "  ${GREEN}+${NC} api_siswa_pg_server"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} api_siswa_pg_server"
        sed 's/^/      /' /tmp/idk_apipg_uji.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES api_siswa_pg_server"
    fi
    TOTAL=$((TOTAL+1))
fi

# Daftar builtin ekstensi VS Code harus sama persis dengan defineNative().
# Daftar yang diketik tangan pernah tertinggal 4 builtin tanpa gejala apa pun.
if [ -f tests/builtin_konsisten.sh ]; then
    if bash tests/builtin_konsisten.sh > /tmp/idk_builtin_kons.log 2>&1; then
        echo -e "  ${GREEN}+${NC} builtin_konsisten"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} builtin_konsisten"
        sed 's/^/      /' /tmp/idk_builtin_kons.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES builtin_konsisten"
    fi
    TOTAL=$((TOTAL+1))
fi

# Katalog referensi API di situs harus cocok dengan kode, dan setiap contohnya
# benar-benar dijalankan. Butuh binary yang baru dibangun di atas.
if [ -f tests/referensi_api.sh ]; then
    if bash tests/referensi_api.sh > /tmp/idk_referensi_api.log 2>&1; then
        echo -e "  ${GREEN}+${NC} referensi_api"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} referensi_api"
        sed 's/^/      /' /tmp/idk_referensi_api.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES referensi_api"
    fi
    TOTAL=$((TOTAL+1))
fi

# Format id-ID/en-US di pustaka/lokalisasi.idk melawan CLDR (Intl di Node).
if [ -f tests/lokalisasi_cldr.sh ]; then
    if bash tests/lokalisasi_cldr.sh > /tmp/idk_lokalisasi.log 2>&1; then
        echo -e "  ${GREEN}+${NC} lokalisasi_cldr"
        grep "LEWAT" /tmp/idk_lokalisasi.log
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} lokalisasi_cldr"
        sed 's/^/      /' /tmp/idk_lokalisasi.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES lokalisasi_cldr"
    fi
    TOTAL=$((TOTAL+1))
fi

# Setiap contoh di /tutorial/ dijalankan dan keluarannya harus sama persis.
if [ -f tests/tutorial.sh ]; then
    if bash tests/tutorial.sh > /tmp/idk_tutorial.log 2>&1; then
        echo -e "  ${GREEN}+${NC} tutorial"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} tutorial"
        sed 's/^/      /' /tmp/idk_tutorial.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES tutorial"
    fi
    TOTAL=$((TOTAL+1))
fi

# Aset ikon pemasang Windows. Berkas .iss tidak pernah dikompilasi di CI
# Linux/macOS, jadi ikon yang rusak atau terlepas dari .iss baru ketahuan
# setelah rilis sampai ke pengguna.
if [ -f tests/aset_pemasang.sh ]; then
    if bash tests/aset_pemasang.sh > /tmp/idk_aset_pemasang.log 2>&1; then
        echo -e "  ${GREEN}+${NC} aset_pemasang"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} aset_pemasang"
        sed 's/^/      /' /tmp/idk_aset_pemasang.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES aset_pemasang"
    fi
    TOTAL=$((TOTAL+1))
fi

# Sumber acak kriptografis: acak_bita() harus berbeda lintas proses, sesuatu
# yang GAGAL pada acak_bulat() (rand() + srand(time(NULL))) dan membuat ID
# sesi dapat ditebak dari header Date.
if [ -f tests/acak_aman.sh ]; then
    if bash tests/acak_aman.sh > /tmp/idk_acak_aman.log 2>&1; then
        echo -e "  ${GREEN}+${NC} acak_aman"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} acak_aman"
        sed 's/^/      /' /tmp/idk_acak_aman.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES acak_aman"
    fi
    TOTAL=$((TOTAL+1))
fi

# Performa pustaka: json_teks/bita.ke_teks/base64.enkode harus linear.
# Sama seperti di atas, yang diperiksa bentuk pertumbuhan, bukan ambang detik.
if [ -f tests/pustaka_performa.sh ]; then
    if bash tests/pustaka_performa.sh > /tmp/idk_pustaka_perf.log 2>&1; then
        echo -e "  ${GREEN}+${NC} pustaka_performa"
        PASSED=$((PASSED+1))
    else
        echo -e "  ${RED}x${NC} pustaka_performa"
        sed 's/^/      /' /tmp/idk_pustaka_perf.log
        FAILED=$((FAILED+1)); FAILURES="$FAILURES pustaka_performa"
    fi
    TOTAL=$((TOTAL+1))
fi

# Parsing badan (WEB-02): upload >64KB membuktikan gelung baca, bukan satu recv.
if [ -f tests/web_badan_server.sh ]; then
    echo ""
    if bash tests/web_badan_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-badan"
    fi
    TOTAL=$((TOTAL+1))
fi

# Kuki dan sesi (WEB-04): flag keamanan, Set-Cookie berganda, rotasi ID.
if [ -f tests/web_kuki_sesi.sh ]; then
    echo ""
    if bash tests/web_kuki_sesi.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-kuki-sesi"
    fi
    TOTAL=$((TOTAL+1))
fi

# Proteksi CSRF (WEB-05): serangan lintas situs nyata harus dijawab 403.
if [ -f tests/web_csrf.sh ]; then
    echo ""
    if bash tests/web_csrf.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-csrf"
    fi
    TOTAL=$((TOTAL+1))
fi

# Autentikasi dan otorisasi (WEB-06): login, peran, pembatas percobaan.
if [ -f tests/web_auth.sh ]; then
    echo ""
    if bash tests/web_auth.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-auth"
    fi
    TOTAL=$((TOTAL+1))
fi

# CORS dan trusted-proxy (WEB-05): header lintas asal dan alamat klien.
if [ -f tests/web_cors.sh ]; then
    echo ""
    if bash tests/web_cors.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-cors"
    fi
    TOTAL=$((TOTAL+1))
fi

# Penjaga cakupan lintas-OS: .ps1 yatim dan sub-suite portabel yang lupa
# didaftarkan ke Windows. Keduanya pernah terjadi dan tidak memerahkan apa pun.
if [ -f tests/cakupan_lintas_os.sh ]; then
    echo ""
    if bash tests/cakupan_lintas_os.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES cakupan-lintas-os"
    fi
    TOTAL=$((TOTAL+1))
fi

# Regresi keamanan menyeluruh (Fase 13): fixation, CSRF, izin, XSS, SQLi,
# enumerasi nama, kuncian brute force — diuji pada aplikasi CRUD nyata.
if [ -f tests/keamanan_app.sh ]; then
    echo ""
    if bash tests/keamanan_app.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES keamanan-app"
    fi
    TOTAL=$((TOTAL+1))
fi

# Aplikasi administrasi mahasiswa: alur nyata lewat HTTP (masuk, peran, CRUD,
# cari, unggah) beserta uji negatif keamanannya.
if [ -f tests/administrasi_mahasiswa.sh ]; then
    echo ""
    if bash tests/administrasi_mahasiswa.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES administrasi-mahasiswa"
    fi
    TOTAL=$((TOTAL+1))
fi

# REST API perpustakaan: token, peran, CRUD, paginasi, konflik, dan uji
# negatifnya lewat HTTP, di SQLite lalu PostgreSQL (dilewati tanpa Docker).
if [ -f tests/api_perpustakaan.sh ]; then
    echo ""
    if bash tests/api_perpustakaan.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES api-perpustakaan"
    fi
    TOTAL=$((TOTAL+1))
fi

if [ -f tests/api_perpustakaan_pg.sh ]; then
    echo ""
    if bash tests/api_perpustakaan_pg.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES api-perpustakaan-pg"
    fi
    TOTAL=$((TOTAL+1))
fi

# Aplikasi otomasi server: cadangan terenkripsi, retensi, pemulihan, FTPS dan
# HTTPS lokal, beserta kegagalannya (disk penuh, kill -9, wadah rusak).
if [ -f tests/otomasi_server.sh ]; then
    echo ""
    if bash tests/otomasi_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES otomasi-server"
    fi
    TOTAL=$((TOTAL+1))
fi

# Bundel AOT V1 (Fase 8): skrip tunggal ditempel ke biner indk, dijalankan
# tanpa argumen, keluaran harus identik dengan run biasa.
if [ -f tests/bundel_aot.sh ]; then
    echo ""
    if bash tests/bundel_aot.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES bundel-aot"
    fi
    TOTAL=$((TOTAL+1))
fi

# Tag versi (image playground, LABEL rilis, cache-buster website) harus
# mengikuti INDK_VERSION; yang tertinggal tidak pernah gagal sendiri.
if [ -f tests/versi_konsisten.sh ]; then
    echo ""
    if bash tests/versi_konsisten.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES versi-konsisten"
    fi
    TOTAL=$((TOTAL+1))
fi

# Klien HTTP melawan server HTTP sendiri. Ada di CI tetapi dulu tidak di
# sini, sehingga regresi UTF-8 (server menggantung) lolos dari suite lokal.
#
# timeout(1) adalah perintah GNU; macOS tidak memilikinya. Dipakai bila ada
# supaya kemacetan gagal cepat, dan dilewati bila tidak -- lebih baik
# daripada seluruh tes gagal dengan "command not found".
if [ -f tests/test_klien_http.sh ]; then
    echo ""
    if command -v timeout >/dev/null 2>&1; then
        BATAS_WAKTU="timeout 120"
    else
        BATAS_WAKTU=""
    fi
    if $BATAS_WAKTU bash tests/test_klien_http.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES klien-http"
    fi
    TOTAL=$((TOTAL+1))
fi

# Paket .deb: klaim "tidak perlu uninstall versi lama" harus terbukti.
if [ -f tests/paket_deb.sh ]; then
    echo ""
    if bash tests/paket_deb.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES paket-deb"
    fi
    TOTAL=$((TOTAL+1))
fi

# Modul web harus terbukti melayani HTTP sungguhan, bukan hanya lulus uji teks.
if [ -f tests/web_router_server.sh ]; then
    echo ""
    if bash tests/web_router_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-router"
    fi
    TOTAL=$((TOTAL+1))
fi

# Penyajian berkas statis: yang dibuktikan di sini adalah berkas BINER sampai
# utuh dan percobaan traversal ditolak oleh server yang benar-benar berjalan.
if [ -f tests/web_statis_server.sh ]; then
    echo ""
    if bash tests/web_statis_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-statis"
    fi
    TOTAL=$((TOTAL+1))
fi

# CRUD REST API di atas SQLite: contoh gabungan web + db + json.
if [ -f tests/api_siswa_server.sh ]; then
    echo ""
    if bash tests/api_siswa_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES api-siswa"
    fi
    TOTAL=$((TOTAL+1))
fi

# Klien HTTPS: verifikasi sertifikat terhadap host sungguhan. Sebagian besar
# isinya tes NEGATIF (badssl.com) -- "berhasil mengambil halaman" juga terjadi
# kalau verifikasi dimatikan, jadi yang membuktikan benar adalah penolakannya.
# Melewati diri sendiri bila jaringan tidak tersedia.
if [ -f tests/https_klien.sh ]; then
    echo ""
    if bash tests/https_klien.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES https-klien"
    fi
    TOTAL=$((TOTAL+1))
fi

# Klien TLS 1.3 dan 1.2 terhadap server lokal; tidak butuh internet (T-W14).
if [ -f tests/tls_lokal.sh ]; then
    echo ""
    if bash tests/tls_lokal.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES tls-lokal"
    fi
    TOTAL=$((TOTAL+1))
fi

# Gelung server bawaan pustaka (app.jalankan): batas waktu aktif tanpa
# disetel pemakai, penangan yang meledak tidak mematikan server, dan
# berhenti() melepas port setelah balasan terkirim.
if [ -f tests/web_jalankan_server.sh ]; then
    echo ""
    if bash tests/web_jalankan_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-jalankan"
    fi
    TOTAL=$((TOTAL+1))
fi

# Observability (Fase 22): app.pantau() -> /health, /ready, /metrics, dan
# X-Request-ID yang sama dengan request_id di log JSON.
if [ -f tests/web_pantau_server.sh ]; then
    echo ""
    if bash tests/web_pantau_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-pantau"
    fi
    TOTAL=$((TOTAL+1))
fi

# Batas waktu soket: satu klien yang diam tidak boleh membekukan server.
# Hanya bisa dibuktikan dengan koneksi sungguhan yang sengaja tidak
# mengirim apa pun.
if [ -f tests/web_batas_waktu_server.sh ]; then
    echo ""
    if bash tests/web_batas_waktu_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-batas-waktu"
    fi
    TOTAL=$((TOTAL+1))
fi

# Mengikuti pengalihan HTTP perlu server sungguhan: klien memblokir saat
# menunggu balasan, jadi tidak bisa diuji dalam satu proses.
if [ -f tests/http_pengalihan_server.sh ]; then
    echo ""
    if bash tests/http_pengalihan_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES http-pengalihan"
    fi
    TOTAL=$((TOTAL+1))
fi

# jaringan.unduh() (Fase 17) terhadap server HTTP lokal: streaming ke disk,
# checksum, batas ukuran/waktu, dan tidak ada berkas parsial tertinggal.
if [ -f tests/unduh_server.sh ]; then
    echo ""
    if bash tests/unduh_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES unduh-server"
    fi
    TOTAL=$((TOTAL+1))
fi

# Modul antrean (Fase 21): beberapa proses pekerja berebut tugas, dan tugas
# dari pekerja yang dibunuh diambil lagi.
if [ -f tests/antrean_pekerja.sh ]; then
    echo ""
    if bash tests/antrean_pekerja.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES antrean-pekerja"
    fi
    TOTAL=$((TOTAL+1))
fi

# Modul ftp (Fase 17) terhadap server FTP/FTPS palsu lokal: sesi TLS yang
# diteruskan, PASV ke host lain, transfer terpotong, dan balasan rusak.
if [ -f tests/ftp_server.sh ]; then
    echo ""
    if bash tests/ftp_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES ftp-server"
    fi
    TOTAL=$((TOTAL+1))
fi

# Modul asinkron (Fase 20): urutan giliran dikocok dengan banyak benih.
if [ -f tests/asinkron_acak.sh ]; then
    echo ""
    if bash tests/asinkron_acak.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES asinkron-acak"
    fi
    TOTAL=$((TOTAL+1))
fi

# app.jalankan(serentak=): 1000 koneksi, kebocoran, fd habis, penutupan.
if [ -f tests/web_serentak_server.sh ]; then
    echo ""
    if bash tests/web_serentak_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES web-serentak"
    fi
    TOTAL=$((TOTAL+1))
fi

# Modul surel (Fase 21) terhadap server SMTP palsu lokal: TLS/STARTTLS, AUTH,
# server yang putus atau diam, dan sandi yang tidak pernah bocor.
if [ -f tests/surel_server.sh ]; then
    echo ""
    if bash tests/surel_server.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES surel-server"
    fi
    TOTAL=$((TOTAL+1))
fi

# Modul mqtt (Fase 25) terhadap broker tiruan lokal: QoS 1, paket rusak,
# broker yang diam, sambung ulang, dan TLS.
if [ -f tests/mqtt_broker.sh ]; then
    echo ""
    if bash tests/mqtt_broker.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES mqtt-broker"
    fi
    TOTAL=$((TOTAL+1))
fi

# Modul berkas: tautan simbolik tidak pernah diikuti dalam operasi pohon.
if [ -f tests/berkas_tautan.sh ]; then
    echo ""
    if bash tests/berkas_tautan.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES berkas-tautan"
    fi
    TOTAL=$((TOTAL+1))
fi

# Template playground juga dipamerkan ke pengunjung — ikut diuji berjalan.
if [ -f tests/test_templat_playground.sh ]; then
    echo ""
    if bash tests/test_templat_playground.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES templat-playground"
    fi
    TOTAL=$((TOTAL+1))
fi

if [ -f tests/test_lint.sh ]; then
    echo ""
    if bash tests/test_lint.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES linter"
    fi
    TOTAL=$((TOTAL+1))
fi

if [ -f tests/test_uji.sh ]; then
    echo ""
    if bash tests/test_uji.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES uji"
    fi
    TOTAL=$((TOTAL+1))
fi

if [ -f tests/lengkapi_shell.sh ]; then
    echo ""
    if bash tests/lengkapi_shell.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES lengkapi_shell"
    fi
    TOTAL=$((TOTAL+1))
fi

if [ -f tests/test_tabel_mask.sh ]; then
    echo ""
    if bash tests/test_tabel_mask.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES tabel_mask"
    fi
    TOTAL=$((TOTAL+1))
fi

if [ -f tests/test_awakutu.sh ]; then
    echo ""
    if bash tests/test_awakutu.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES awakutu"
    fi
    TOTAL=$((TOTAL+1))
fi

if [ -f tests/test_benchmark.sh ]; then
    echo ""
    if bash tests/test_benchmark.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES benchmark"
    fi
    TOTAL=$((TOTAL+1))
fi

if [ -f tests/test_profil.sh ]; then
    echo ""
    if bash tests/test_profil.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES profil"
    fi
    TOTAL=$((TOTAL+1))
fi

if [ -f tests/test_format.sh ]; then
    echo ""
    if bash tests/test_format.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES format"
    fi
    TOTAL=$((TOTAL+1))
fi

# Formatter VS Code memanggil `indk rapikan`; butuh node, dilewati bila tidak ada.
if [ -f editors/vscode-indonesiaku/test-format.js ] && command -v node >/dev/null 2>&1; then
    echo ""
    if node editors/vscode-indonesiaku/test-format.js; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES formatter-vscode"
    fi
    TOTAL=$((TOTAL+1))
fi

# Anotasi tipe tidak boleh mengubah bytecode sedikit pun.
if [ -f tests/test_anotasi_bytecode.sh ]; then
    echo ""
    if bash tests/test_anotasi_bytecode.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES anotasi-bytecode"
    fi
    TOTAL=$((TOTAL+1))
fi

# Manajer paket `indk paket` (Fase 14): git lokal, kunci, checksum, impor.
if [ -f tests/test_paket.sh ]; then
    echo ""
    if bash tests/test_paket.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES paket"
    fi
    TOTAL=$((TOTAL+1))
fi

# Generator proyek `indk buat` (Fase 14): hasilnya dijalankan sungguhan.
if [ -f tests/test_buat.sh ]; then
    echo ""
    if bash tests/test_buat.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES buat"
    fi
    TOTAL=$((TOTAL+1))
fi

# pustaka/ harus ditemukan dari lokasi interpreter, dari direktori kerja mana pun.
if [ -f tests/test_impor_lokasi.sh ]; then
    echo ""
    if bash tests/test_impor_lokasi.sh; then
        PASSED=$((PASSED+1))
    else
        FAILED=$((FAILED+1)); FAILURES="$FAILURES impor-lokasi"
    fi
    TOTAL=$((TOTAL+1))
fi

echo -e "${BLUE}=================================================${NC}"
echo -e "TOTAL: ${GREEN}$PASSED/$TOTAL PASSED${NC}"
if [ "$FAILED" -eq 0 ]; then
    echo -e "${GREEN}SUCCESS: ALL TESTS PASSING!${NC}"
    exit 0
else
    echo -e "${RED}FAILURE: $FAILED test(s) failed:${NC}"
    for f in $FAILURES; do echo -e "  ${RED}- $f${NC}"; done
    exit 1
fi
