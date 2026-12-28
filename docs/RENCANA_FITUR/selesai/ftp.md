<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: klien FTP/FTPS (`pustaka/ftp.idk`)

- **Status:** selesai (V1)
- **Target versi:** rilis sesudah 1.8.0 (Fase 17 langkah 4)

## 1. Masalah

Banyak hosting, bank, dan mitra data hanya menyediakan FTP/FTPS. Program
Indonesiaku harus memanggil `curl` lewat `proses`, yang menaruh sandi di
daftar proses dan tidak memberi galat bertipe.

## 2. API

```indonesiaku
impor ftp
dengan ftp.Klien("ftp.contoh.id", pengguna="toko", sandi=ambil_lingkungan("FTP_SANDI")) sebagai k {
    untuk e dalam k.daftar("/masuk") { cetak(e["nama"], e["ukuran"]) }
    k.unduh("/masuk/stok.csv", "stok.csv", timpa=benar, maks_ukuran=10000000)
    k.unggah("nota.pdf", "/keluar/nota.baru")
    k.ganti_nama("/keluar/nota.baru", "/keluar/nota.pdf")
}
```

`Klien(host, port=21, pengguna, sandi, keamanan="tls"|"polos", batas_waktu=30)`
dengan `sambung`, `tutup`, `daftar`, `ukuran`, `unduh`, `unggah`, `ganti_nama`,
`hapus`, `buat_direktori`.

## 3. Invarian

1. Bawaannya FTPS eksplisit: `AUTH TLS` sebelum sandi, `PBSZ 0`, `PROT P`, dan
   sertifikat selalu diverifikasi. Penolakan server adalah galat, tidak pernah
   penurunan. Bita yang tiba sesudah `234` sebelum TLS membatalkan koneksi
   (kelas CVE-2011-0411).
2. FTP polos hanya dengan `keamanan="polos"`, dan tiap koneksi menulis
   peringatan ke stderr.
3. Semua perintah lewat `_perintah()`, yang menolak karakter kontrol.
4. Kanal data selalu ke alamat IP kanal kendali; IP dari balasan `PASV` dibuang.
5. Sandi tidak pernah ada di galat atau peringatan. Galat login hanya memuat
   kode; teks server lain disaring dari sandi.
6. Unduhan ditulis ke berkas sementara di direktori tujuan dan di-rename hanya
   sesudah balasan `226`, ukuran `SIZE`, dan SHA-256 (bila diminta) cocok.
7. Kanal data TLS yang ditutup tanpa `close_notify` dianggap terpotong, kecuali
   jumlah bitanya sudah sama dengan `SIZE`.
8. Kegagalan di tengah transfer menutup koneksi, karena urutan balasan server
   sesudahnya tidak bisa dipercaya.
9. Nama dari `daftar()` yang memuat `/`, `\` atau karakter kontrol ditolak,
   sebab pemanggil memakainya untuk membentuk jalur lokal.
10. `--sandbox` menolak dengan `GalatIzin`.

`daftar()` memakai `MLSD`; bila tidak dikenal, `LIST` (gaya Unix dan DOS/IIS);
bila formatnya asing, `NLST` (nama saja, jenis `kosong`). Mode pasif: `EPSV`,
lalu `PASV`.

## 4. Berkas tersentuh, dan alasan setiap tambahan C

| Berkas | Perubahan | Mengapa tidak cukup di Indonesiaku |
|---|---|---|
| `pustaka/ftp.idk` | klien | |
| `src/tls.c`, `_tls_mulai_sesi` | sesi TLS kanal kendali diteruskan ke kanal data | vsftpd (`require_ssl_reuse`) dan ProFTPD menolak kanal data tanpa itu secara bawaan; objek sesi hanya ada di mbedTLS |
| `_soket_akhiri_tulis` | `close_notify` + FIN, soket tetap bisa dibaca | menutup soket dengan tiket TLS 1.3 yang belum terbaca membuat OS mengirim RST dan ekor unggahan hilang |
| `_baca_potongan` | baca berkas paling banyak n bita | `baca()` memuat seluruh berkas ke memori |
| `src/tls.c`, batas waktu | batas waktu soket dikenali sebagai batas waktu | mbedTLS melaporkannya sebagai koneksi rusak untuk soket yang memblokir; berlaku juga untuk HTTPS, SMTP, dan Redis |

## 5. Pengujian

- `tests/ftp_server.sh` dengan server palsu `tests/bantu/server_ftp.py`: TLS 1.2
  dan 1.3 dengan penerusan sesi wajib, 3 MB bolak-balik, auth salah, AUTH/PROT
  ditolak, sisipan sesudah 234, sertifikat salah nama dan CA lain, PASV ke host
  lain, MLSD/LIST/NLST, putus, terpotong, diam, menetes, balasan rusak, disk
  penuh, batal, batas ukuran, SHA-256, sandi tidak bocor, sandbox.
- Golden `pustaka_ftp`; `tests/galat/ftp_injeksi`, `tests/galat/ftp_tanpa_sandi`.

## 6. Ditunda

FTPS implisit (port 990), mode aktif, resume (`REST`), hapus direktori (`RMD`),
transfer pohon, nama berkas non-UTF-8, sertifikat klien, batas waktu *connect*.
SFTP adalah protokol lain (langkah 5-6).

## 7. Risiko

- Belum diuji terhadap vsftpd, ProFTPD, FileZilla Server, atau IIS sungguhan;
  server palsunya memakai OpenSSL lewat modul `ssl` Python.
- Server yang memakai tiket TLS 1.3 sekali pakai dan tidak mengirim tiket baru
  bisa menolak transfer kedua.
- Server yang tidak mengirim `close_notify` membuat `daftar()` gagal, karena
  isi direktori tidak punya ukuran pembanding.
- `batas_waktu` belum mencakup pembukaan koneksi TCP. Port pasif yang ditutup
  firewall (kesalahan konfigurasi FTP yang umum) menunggu batas bawaan OS.
- Di TLS, server yang menetes satu bita per selang di dalam satu record bisa
  melampaui tenggat balasan: mbedTLS membaca record utuh dulu, dan batas waktu
  soket berlaku per `recv`.
- `daftar()` untuk jalur berkas (bukan direktori) bisa ditolak: sebagian server
  menggemakan jalur lengkapnya, yang dianggap nama tidak aman.
- `STOR` menimpa langsung di server: unggahan yang putus menyisakan berkas
  separuh. Panduan menyarankan unggah ke nama lain lalu `ganti_nama()`.
