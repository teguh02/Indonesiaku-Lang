<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: Keamanan rantai pasok (Fase 18 langkah 9, V1)

- **Status:** selesai (V1)
- **Target versi:** 1.9.0
- **Pemilik:** Teguh Rijanandi
- **Batas:** hanya CI, alat, dan dokumen. `src/*.c` dan `pustaka/` tidak diubah.

## 1. Masalah

Keadaan sebelum pekerjaan ini, dari pembacaan repo dan `gh api`:

| Bagian | Keadaan | Risiko |
|---|---|---|
| Action GitHub | memakai tag (`actions/checkout@v4`) | tag bisa dipindah; isi action berubah tanpa ada commit di repo ini |
| Izin workflow | tidak dinyatakan kecuali di satu job | mengikuti pengaturan repositori; job yang menerbitkan rilis juga men-checkout repo |
| Rahasia Docker Hub | `env` tingkat job | terbaca oleh setiap action di job itu |
| Checksum rilis | `SHA256SUMS.txt` ada sejak rilis lama | tidak pernah diperiksa ulang dan tidak ada panduan memakainya |
| Kode vendor | hash SQLite dan miniz tercatat, mbedTLS hanya `VERSI` | tidak ada yang membandingkan kode dengan catatannya |
| SBOM, bukti asal build | tidak ada | pengguna tidak bisa tahu versi pustaka C di dalam biner |
| Pelaporan kerentanan | tidak ada `SECURITY.md` | laporan bisa masuk ke issue publik |

## 2. Rancangan

Satu alat tanpa dependensi luar, `tools/rantai_pasok.py`:

| Perintah | Kerja |
|---|---|
| `periksa` | `vendor` lalu `aksi`; dipakai CI |
| `vendor` | hash setiap berkas vendor sama dengan catatannya |
| `aksi [--daring]` | setiap `uses:` dipatok ke SHA 40 heksa dengan komentar versi; `--daring` mencocokkan SHA dengan tag lewat `gh api`, karena SHA bisa menunjuk commit milik fork; dijalankan CI di setiap PR |
| `sbom [BERKAS]` | SBOM SPDX 2.3 JSON |
| `rilis ARTEFAK TUJUAN` | kumpulkan paket, tulis SBOM dan `SHA256SUMS.txt`, lalu baca ulang |

**Sumber kebenaran tunggal** adalah berkas `PROVENANCE.md` tiap komponen:
versi, URL dan SHA-256 arsip resmi, Package URL, CPE, serta hash per berkas.
mbedTLS terlalu banyak berkasnya untuk ditulis di Markdown, jadi hash-nya di
`src/vendor/mbedtls/SHA256SUMS`; keduanya ditulis `tools/vendor_mbedtls.sh`.
Lisensi dan hak cipta diambil dari `REUSE.toml`. SBOM tidak menyimpan data
sendiri, sehingga tidak bisa berbeda dari catatan itu.

**Data hasil olahan** (`pustaka/zona_data.idk` dari tzdata) tidak punya arsip
untuk dibandingkan. Catatannya memuat `Derived by` (skrip pembuat) dan `Derived
from` (sumber apa adanya) sebagai ganti kolom arsip; hash berkasnya tetap wajib.
Bentuk ini ditolak di `src/`, jadi kode vendor tidak bisa memakainya untuk
menghindari catatan arsip. Di SBOM lokasi unduhnya `NOASSERTION`, checksum-nya
milik berkas olahan, dan hubungannya `CONTAINS`, bukan `STATIC_LINK`.

**Aturan pemeriksa vendor:** himpunan berkas yang menurut `REUSE.toml` milik
pihak ketiga harus SAMA dengan himpunan berkas ber-hash. Berkas berubah,
hilang, *dan berkas tambahan* adalah galat; yang terakhir penting karena
Makefile mengompilasi `library/*.c` dengan wildcard.

**Akhir baris.** Git di Windows men-checkout `sqlite3.c` sebagai CRLF. Pohon
vendor kini `eol=lf`, dan pemeriksa juga menerima berkas yang cocok setelah
CRLF dikembalikan ke LF, supaya checkout lama tidak gagal tanpa sebab.

**Workflow rilis** dipisah menurut izin:

1. `periksa-sumber` (`contents: read`): kode vendor dan pin action diperiksa
   sebelum apa pun dibangun. Tag tidak memicu `test.yml`.
2. `build-artifacts`, `docker-build-push` (`contents: read`).
3. `kumpulkan` (`contents: read`, `id-token: write`, `attestations: write`):
   SBOM, checksum, dan attestation. Attestation hanya pada tag.
4. `create-release` (`contents: write`): hanya mengunduh hasil langkah 3 dan
   menerbitkannya. Tidak men-checkout dan tidak menjalankan kode repo.

Attestation memakai `actions/attest` dengan token bawaan workflow; tidak ada
kunci yang disimpan. Bila attestation gagal, rilis berhenti, karena panduan
menyuruh pengguna memeriksanya.

`workflow_dispatch` kini dapat dipakai menguji langkah 1–3 tanpa menerbitkan:
sebelumnya nama branch terbaca sebagai versi paket sehingga `.deb` gagal.

## 3. Yang sengaja tidak dikerjakan

- **Versi mayor action tidak dinaikkan.** Pin mengikuti mayor yang sudah
  terbukti di rilis 1.8.0; menaikkan mayor adalah perubahan perilaku sendiri.
- **Base image Docker tetap tag `alpine:3.20`**, begitu juga paket `apt`,
  `apk`, `brew`, dan `choco` di runner. Digest tanpa jadwal pembaruan
  membekukan paket sistem. Dikerjakan bersama kenaikan versi Alpine.
- **Biner tidak dibangun reproducible**, jadi attestation membuktikan
  *siapa yang membangun dari commit mana*, bukan bahwa hasilnya bisa diulang.
- Dependensi situs yang dimuat dari CDN: di luar batas pekerjaan ini.

## 4. Keputusan yang menunggu pemilik proyek

Tidak ada kunci, token, atau rahasia yang dibuat untuk pekerjaan ini.

| Keputusan | Pilihan | Catatan |
|---|---|---|
| Tanda tangan kode Windows | (a) tetap tanpa tanda tangan; (b) layanan penandatanganan terkelola; (c) sertifikat OV/EV dari CA | (b) dan (c) butuh identitas hukum, biaya, dan rahasia/OIDC di CI. Kunci pribadi sertifikat kode publik wajib di perangkat keras, jadi berkas `.pfx` di secret GitHub bukan pilihan. **Anjuran:** (a) sampai ada anggaran, dengan checksum dan attestation sebagai penggantinya |
| Tanda tangan dan notarisasi macOS | butuh Apple Developer Program | berlaku pertimbangan yang sama |
| Tanda tangan GPG untuk `.deb`/tag | butuh kunci jangka panjang milik pemilik | baru berguna bila ada repositori apt |
| Pembaruan pin otomatis (Dependabot) | tambah `.github/dependabot.yml` untuk `github-actions` | membuka PR otomatis, jadi pemilik yang memutuskan |
| Masa dukungan versi | `SECURITY.md` hanya menjanjikan rilis minor terbaru | boleh diperluas bila ada tenaga untuk backport |

## 5. Pengujian

`tests/rantai_pasok.py` menyalin berkas yang diperlukan ke repo sementara lalu
merusaknya satu per satu. Wajib gagal: satu byte vendor berubah, berkas vendor
hilang, berkas asing di pohon vendor, `VERSI` tidak cocok, komponen vendor
tanpa catatan, action memakai tag atau tanpa komentar versi, workflow tanpa
`permissions: {}`, paket rilis kurang, ganda, kosong, atau tak dikenal. Wajib
lulus: pohon asli dan checkout CRLF. SBOM diperiksa isinya, dan divalidasi
terhadap skema JSON SPDX 2.3 resmi secara manual. Sintaks workflow diperiksa
dengan `actionlint`.

**Tidak bisa dibuktikan sebelum rilis sungguhan:** penerbitan attestation dan
isi halaman rilis. Hasilnya dicatat di `docs/TESTING/` pada rilis berikutnya.

## 6. Dampak dokumentasi

- [x] `SECURITY.md`, `docs/MEMPERBARUI_DEPENDENSI.md`
- [x] `website/panduan/02_INSTALASI.md` (memeriksa unduhan di tiga OS)
- [x] `README.md`, `CONTRIBUTING.md`, `docs/README.md`, `AGENTS.md`
- [x] `docs/ANALISIS/05_OPEN_SOURCE.md`, `docs/ROADMAP.md`, `CHANGELOG.md`
- [x] `docs/TESTING/{WINDOWS,MACOS,LINUX}.md`: OTO-36 sampai OTO-38
- Tidak ada sintaks, builtin, atau modul baru, jadi golden, `katalog.json`,
  dan ekstensi editor tidak berubah.
