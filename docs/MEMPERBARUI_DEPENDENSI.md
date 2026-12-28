<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Memperbarui Dependensi

Untuk pemelihara. Setiap pembaruan adalah satu branch dan satu PR. Bila
pembaruan menutup kerentanan yang memengaruhi Indonesiaku dan belum diumumkan,
siapkan di advisory privat, bukan di PR publik ([SECURITY.md](../SECURITY.md)).

| Dependensi | Catatan versi dan hash | Tempat memantau |
|---|---|---|
| SQLite | [`src/SQLITE_PROVENANCE.md`](../src/SQLITE_PROVENANCE.md) | <https://www.sqlite.org/cves.html>, <https://www.sqlite.org/changes.html> |
| mbedTLS | [`src/vendor/mbedtls/PROVENANCE.md`](../src/vendor/mbedtls/PROVENANCE.md) + `SHA256SUMS` | <https://github.com/Mbed-TLS/mbedtls/security/advisories> |
| miniz | [`src/vendor/miniz/PROVENANCE.md`](../src/vendor/miniz/PROVENANCE.md) | <https://github.com/richgel999/miniz/releases> |
| tzdata (data zona waktu) | [`pustaka/ZONA_DATA_PROVENANCE.md`](../pustaka/ZONA_DATA_PROVENANCE.md) | <https://www.iana.org/time-zones> |
| Action GitHub | `.github/workflows/*.yml` | halaman rilis tiap action |
| Alpine | `docker/images/Dockerfile`, job `test-musl` di `test.yml` | <https://alpinelinux.org/releases/> |

SBOM rilis (sesudah 1.8.0) memuat Package URL dan CPE, jadi pemindai yang membaca SPDX
bisa mencocokkannya dengan basis data kerentanan.

## Aturan umum

1. Ambil hanya arsip rilis **resmi**, dan ambil checksum-nya dari halaman
   proyeknya, **bukan** dari berkas yang baru diunduh.
2. Jangan mengubah kode vendor. Penyesuaian ditaruh di luar pohonnya:
   `src/mbedtls_user_config.h`, `src/miniz_bungkus.c`, atau flag di `Makefile`.
3. Jangan mengubah hash hanya supaya CI hijau. Hash yang tidak cocok berarti
   kodenya bukan kode rilis resmi; cari dulu sebabnya.
4. Baca catatan rilisnya, lalu jalankan:

   ```bash
   python3 tools/rantai_pasok.py periksa
   python3 tests/rantai_pasok.py
   make clean && make
   bash tests/test_all.sh
   ```

   Untuk mbedTLS, uji TLS wajib lulus di CI Windows juga: 3.6.2 pernah lolos di
   Linux tetapi gagal di paket Windows.
5. Catat versi barunya di `CHANGELOG.md`.

## mbedTLS

Tetap di cabang LTS 3.6. Salin SHA-256 `mbedtls-<versi>.tar.bz2` dari halaman
rilis resminya, ubah `MBEDTLS_VERSI` dan `MBEDTLS_SHA256` di
`tools/vendor_mbedtls.sh`, lalu:

```bash
bash tools/vendor_mbedtls.sh
```

Skrip itu menolak arsip yang hash-nya berbeda, mengganti pohon vendor, dan
menulis ulang `VERSI`, `SHA256SUMS`, serta `PROVENANCE.md`. Bila daftar berkas
`.c` berubah, periksa juga perintah gcc manual di `test.yml` dan panduan
instalasi.

## SQLite

1. Unduh `sqlite-amalgamation-<angka>.zip` dari <https://www.sqlite.org/download.html>.
2. Halaman itu mencantumkan **SHA3-256**, bukan SHA-256. Cocokkan dulu:

   ```bash
   python3 -c "import hashlib,sys; print(hashlib.sha3_256(open(sys.argv[1],'rb').read()).hexdigest())" sqlite-amalgamation-<angka>.zip
   ```

3. Salin `sqlite3.c` dan `sqlite3.h` ke `src/`.
4. Perbarui `src/SQLITE_PROVENANCE.md`: versi, URL, Package URL, CPE, dan
   SHA-256 arsip serta kedua berkas (`sha256sum`).

## miniz

1. Unduh `miniz-<versi>.zip` dari halaman rilisnya dan cocokkan SHA-256 dengan
   `digest` yang ditampilkan GitHub:

   ```bash
   gh api repos/richgel999/miniz/releases/tags/<versi> --jq '.assets[] | .name + " " + .digest'
   ```

2. Salin `miniz.c`, `miniz.h`, dan `LICENSE` ke `src/vendor/miniz/`.
3. Perbarui `src/vendor/miniz/PROVENANCE.md`.

## tzdata

`pustaka/zona_data.idk` adalah data hasil olahan, jadi asalnya paket `tzdata`
sistem, bukan arsip yang diunduh. Di Debian/Ubuntu, perbarui paket `tzdata`,
lalu:

```bash
python3 tools/perbarui_zona.py
bash tests/zona_waktu.sh
```

Skrip itu menulis datanya beserta versi, asal, dan hash di
`ZONA_DATA_PROVENANCE.md`. Baca diff keduanya. Sebutkan versi barunya juga di
panduan `07_PUSTAKA_STANDAR.md` bila tertulis di sana.

## Action GitHub

Setiap `uses:` dipatok ke SHA commit, dengan versi lengkap sebagai komentar:

```yaml
- uses: actions/checkout@11d5960a326750d5838078e36cf38b85af677262 # v4.4.0
```

1. Baca catatan rilis action itu, terutama bila mayornya naik.
2. Ambil SHA dari tag versi lengkap, bukan dari tag mayor yang bisa berpindah:

   ```bash
   gh api repos/actions/checkout/commits/v4.4.0 --jq .sha
   ```

3. Ganti SHA dan komentarnya di semua workflow, lalu pastikan keduanya cocok:

   ```bash
   python3 tools/rantai_pasok.py aksi --daring
   ```

4. Job baru harus menyebut `permissions:` sendiri. Tingkat atas tetap
   `permissions: {}`. `contents: write` hanya untuk `create-release`, yang tidak
   boleh men-checkout atau menjalankan kode repo.

## Sebelum memberi tag rilis

Jalankan workflow **Build & Release** lewat *Run workflow* di branch yang akan
dirilis. Semua paket, SBOM, dan checksum dibuat tanpa menerbitkan apa pun;
hasilnya ada di artefak `rilis`. Attestation, push Docker, dan halaman rilis
hanya berjalan untuk tag.
