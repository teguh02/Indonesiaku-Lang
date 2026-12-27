<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: klien email SMTP (`pustaka/surel.idk`)

- **Status:** selesai (V1)
- **Target versi:** rilis minor berikutnya
- **Roadmap:** Fase 21 langkah 4 (prioritas 1)

## 1. Masalah

Aplikasi web butuh mengirim email (reset sandi, notifikasi), tetapi belum ada
modulnya. Menulis SMTP langsung di atas `soket_sambung` mudah salah justru di
bagian berbahaya: header injection, penurunan diam-diam ke koneksi polos, dan
sandi yang ikut tercetak di pesan galat.

### Audit primitif yang ada

| Primitif | Temuan | Akibat bagi desain |
|---|---|---|
| `soket_sambung` | TCP IPv4/IPv6; ditolak di `--sandbox`; tanpa batas waktu *connect* | dipakai apa adanya; batas connect ditunda |
| `tls_mulai` | menaikkan soket yang SUDAH tersambung; verifikasi sertifikat dan nama selalu aktif, CA sendiri lewat `INDK_CA_BUNDLE` | cukup untuk TLS implisit **dan** STARTTLS; tidak ada opsi mematikan verifikasi |
| `soket_batas_waktu` | per operasi baca/tulis | ditambah tenggat per balasan di modul, supaya server yang menetes satu byte tetap dihentikan |
| `soket_tulis` di POSIX | **menulis ke soket yang ditutup lawan mematikan proses dengan SIGPIPE (kode 141)**, tidak pernah menjadi galat | wajib diperbaiki di C; lihat §4 |
| `base64` | idk murni, sekitar 1 MB/detik | lampiran dienkode sekali saat ditambahkan |
| `tanggal_waktu` | offset dan hari dalam minggu tersedia, nama hari berbahasa Indonesia | nama hari/bulan Inggris (RFC 5322) ditulis di modul |
| `kripto` | `token_heksa` (CSPRNG) | dipakai untuk `Message-ID` |

## 2. API

```indonesiaku
impor surel
p = surel.Pesan("Toko <toko@contoh.id>", "budi@contoh.id", "Halo", teks="Isi")
p.lampirkan("nota.txt", "total 10.000")
klien = surel.Klien("smtp.contoh.id", pengguna="toko", sandi=ambil_lingkungan("SMTP_SANDI"))
klien.kirim(p)                                  # sekali pakai
dengan klien sebagai k { k.kirim(p) }           # banyak pesan, satu koneksi
```

- `Pesan(pengirim, kepada, subjek, teks, html, tembusan, tembusan_buta,
  balas_ke, kepala, tanggal, id_pesan, maks_ukuran)`; `lampirkan()`,
  `lampirkan_berkas()`, `mime()`, `penerima()`.
- `Klien(host, port, keamanan, pengguna, sandi, batas_waktu,
  izinkan_auth_polos, nama_ehlo)`; `sambung()`, `kirim()`, `tutup()`, `dengan`.
- `keamanan`: `"starttls"` (bawaan, 587), `"tls"` (465), `"tanpa"` (25).
- Tidak ada kata kunci, opcode, atau builtin baru. `dari` adalah kata kunci,
  jadi parameternya bernama `pengirim`.

## 3. Semantik dan invarian keamanan

1. **Tidak ada penurunan diam-diam.** `keamanan="starttls"` dan server tidak
   menawarkannya → `GalatKeamananSurel`; tidak ada `MAIL`/`AUTH` yang terkirim.
2. **Sisa byte polos sesudah balasan STARTTLS ditolak** (kelas serangan
   CVE-2011-0411), dan kemampuan server dibaca ulang sesudah TLS.
3. **AUTH di koneksi polos ditolak** saat `Klien` dibuat, kecuali
   `izinkan_auth_polos=benar`.
4. **CR, LF dan karakter kontrol lain ditolak** di setiap nilai header, nama,
   alamat, nama berkas dan tipe. Lapis kedua: satu-satunya fungsi yang
   mengirim perintah SMTP menolak baris yang memuat CR/LF.
5. Alamat adalah *dot-atom* ASCII. Koma, spasi, tanda kutip dan `<>` ditolak,
   sehingga satu masukan pengguna tidak bisa menjadi dua penerima.
6. **Galat tidak pernah memuat sandi.** Galat AUTH hanya memuat kode balasan
   (teks server bisa menggemakan kredensial); balasan lain disaring dari
   sandi beserta bentuk base64-nya.
7. `tembusan_buta` hanya masuk amplop, tidak pernah ke header.

Badan selalu *quoted-printable* dan lampiran selalu base64, jadi pesan selalu
7-bit dengan baris badan ≤ 76 (header ≤ 998) dan tidak bergantung pada `8BITMIME`. Pembatas MIME
diawali `=_`, yang mustahil muncul di kedua penyandian itu, jadi tidak perlu
acak. Dot-stuffing dilakukan sekali, saat pengiriman.

`Message-ID` dibuat sekali per `Pesan`, jadi pengiriman ulang objek yang sama
bisa dikenali penerima. Koneksi putus sesudah isi pesan terkirim menandai
galat dengan `mungkin_terkirim = benar`.

Hierarki: `GalatSurel` < `Galat`, dengan turunan `GalatPesanSurel` (isi/alamat/
ukuran), `GalatSambunganSurel` (koneksi/TLS/batas waktu), `GalatKeamananSurel`
(kebijakan di atas), `GalatSmtp` (`kode`, `sementara`, `ditolak`) dan
`GalatAutentikasiSurel` < `GalatSmtp`. Mode `--sandbox` tetap `GalatIzin`.

## 4. Berkas tersentuh

| Berkas | Perubahan |
|---|---|
| `pustaka/surel.idk`, `pustaka/surel_pesan.idk` | klien, dan penyusun pesan (dipisah: batas 800 baris per berkas) |
| `src/native.c` | POSIX: abaikan SIGPIPE begitu program memakai soket |
| `src/sistem.c` | pulihkan SIGPIPE di proses anak sebelum `execvp` |
| `tests/surel_server.sh`, `tests/bantu/*surel*` | server SMTP palsu + klien |

`MSG_NOSIGNAL` tidak cukup: macOS tidak memilikinya, dan jalur TLS menulis
lewat `write()` di dalam mbedTLS. Perubahan dibatasi pada program yang memakai
soket supaya `indk x.idk | head` tetap berhenti seperti sebelumnya.

## 5. Pengujian

- Golden `pustaka_surel`: bentuk pesan (teks, HTML, lampiran, header UTF-8),
  pelipatan, batas ukuran, alamat sah/tidak sah.
- `tests/galat/surel_*`: injeksi lewat subjek, alamat, dan header khusus.
- `tests/surel_server.sh`: sukses polos dan TLS, STARTTLS, sertifikat tidak
  tepercaya, STARTTLS hilang, injeksi balasan STARTTLS, AUTH gagal (server
  menggemakan sandi), penerima sebagian ditolak, putus di tengah, server diam.
- Hasil `mime()` diurai ulang dengan parser `email` Python sebagai pembanding
  independen.

## 6. Ditunda

Batas waktu *connect*, OAuth2 (`XOAUTH2`), CRAM-MD5/SCRAM, gambar sebaris
(`cid:`), DKIM, SMTPUTF8/IDN otomatis, *pipelining*, antrean dan percobaan
ulang otomatis (Fase 21 langkah 5), penerimaan email (IMAP/POP3).

## 7. Risiko & alternatif

- Mengabaikan SIGPIPE mengubah disposisi sinyal proses inang bila VM ditanam
  lewat C API; hanya diubah bila masih `SIG_DFL`. Program bersoket yang
  keluarannya dipipakan ke `head` juga tidak lagi dihentikan sinyal itu.
- Alternatif "7bit bila ASCII, selain itu QP" ditolak: dua jalur penyandian
  untuk penghematan beberapa byte.
