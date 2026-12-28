<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Kebijakan Keamanan

*English: please report vulnerabilities privately via
[GitHub private vulnerability reporting](https://github.com/teguh02/Indonesiaku-Lang/security/advisories/new),
not in public issues. Reports in English are welcome.*

## Melaporkan kerentanan

**Jangan** membuka issue, diskusi, atau PR publik untuk kerentanan yang belum
diperbaiki. Kirim laporan lewat salah satu jalur privat ini:

1. **[Laporkan kerentanan di GitHub](https://github.com/teguh02/Indonesiaku-Lang/security/advisories/new)**
   (tab *Security* → *Report a vulnerability*). Ini jalur utama.
2. Surel ke `teguhrijanandi02@gmail.com` bila Anda tidak punya akun GitHub.

Sertakan versi (`indk -v`), sistem operasi, cara mendapatkan `indk` (paket,
Docker, atau bangun sendiri), program `.idk` atau masukan terkecil yang memicu
masalah, dan dampaknya menurut Anda. Jangan sertakan kata sandi, token, atau
data orang lain.

Yang terjadi sesudahnya: laporan dibahas di advisory privat, perbaikan disiapkan
tanpa mengumumkan detailnya, lalu diterbitkan bersama rilis dan advisory publik.
Nama Anda dicantumkan bila Anda mau. Proyek ini dikelola secara sukarela, jadi
tidak ada janji waktu tanggap dan tidak ada program hadiah.

## Versi yang didukung

| Versi | Perbaikan keamanan |
|---|---|
| Rilis minor terbaru ([halaman rilis](https://github.com/teguh02/Indonesiaku-Lang/releases/latest)) | ✅ |
| Rilis minor sebelumnya | ❌ perbarui ke rilis terbaru |

Sebelum memperbarui, baca entri bertanda ⚠️ di [CHANGELOG.md](CHANGELOG.md):
perbaikan keamanan kadang mengubah perilaku. Jalankan `indk --periksa-pembaruan` untuk memeriksa versi terbaru.

## Cakupan

Termasuk: interpreter `indk`, pustaka standar `pustaka/`, manajer paket
`indk paket`, paket rilis dan pemasangnya, image Docker resmi, ekstensi VS Code,
serta kode situs dan playground di repo ini.

Perlu diketahui sebelum melapor:

- `indk --sandbox` **bukan** batas keamanan setara container. Kode yang tidak
  dipercaya harus dijalankan di dalam isolasi sistem operasi. Cara menembus
  `--sandbox` tetap berguna untuk dilaporkan.
- Kerentanan di SQLite, mbedTLS, atau miniz sebaiknya juga dilaporkan ke
  proyeknya. Versi yang kami pakai tercatat di berkas `PROVENANCE.md`
  masing-masing, dan di SBOM rilis sesudah 1.8.0.
- Uji hanya pada salinan Anda sendiri. Jangan menguji situs atau playground
  publik dengan cara yang mengganggu pengguna lain.

## Memeriksa keaslian unduhan

Checksum, SBOM, dan bukti asal build dijelaskan di
[panduan instalasi](website/panduan/02_INSTALASI.md#memeriksa-keaslian-unduhan).
Cara proyek ini memperbarui dependensinya ada di
[docs/MEMPERBARUI_DEPENDENSI.md](docs/MEMPERBARUI_DEPENDENSI.md).
