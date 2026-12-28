<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: Baca/tulis biner bertahap (Fase 23 langkah 1–4, V1)

- **Status:** selesai (V1; sisanya di §7)
- **Target versi:** rilis minor berikutnya
- **Pemilik:** Teguh Rijanandi (dikerjakan oleh Claude Code)

Lanjutan [`data_biner_stream_arsip.md`](data_biner_stream_arsip.md), yang
menyelesaikan kompresi dan arsip.

## 1. Masalah

`baca_semua()` dan `bita.baca_berkas()` memuat seluruh berkas ke RAM.
`bita.baca_berkas()` memakai 16 bita per bita data, jadi berkas 200 MB butuh
lebih dari 3 GB. Handle `buka_berkas()` hanya mengenal teks: `baca()` membaca
semua sisa berkas, `baca_baris()` tidak membatasi panjang baris, dan tidak ada
pindah posisi. Program tidak bisa menyalin, memeriksa, atau mengunggah berkas
besar sambil mengolah isinya.

### Audit representasi biner

| Bagian | Keadaan | Dipakai V1 ini |
|---|---|---|
| `ObjString` | Boleh memuat bita apa pun, tetapi indeks, panjang, dan irisannya menghitung karakter UTF-8. Bukan wadah biner. | Hanya untuk teks yang sudah diperiksa UTF-8-nya |
| Daftar bita (bulat 0..255) | Konvensi `bita`, `kompres`, `kripto`, `soket_baca_bita`, `soket_tulis`, BLOB `db_*` | Ya, satu potongan per kali |
| `ObjFile` | `FILE*`, jalur, status terbuka; ditutup GC; dibuka lewat `sistemBukaBerkas` | Ya, tanpa perubahan |
| `_baca_berkas_bita`, `_tulis_berkas_bita` | Utuh, sekali jalan | Tetap untuk berkas kecil |
| `soket_*` | Sudah bertahap (`soket_baca_bita`) | Tidak disentuh; milik Fase 20 |
| BLOB SQLite | Daftar bita utuh | Tidak disentuh (langkah 6) |

### Keputusan: tidak ada tipe `bita` baru di VM

Tipe VM baru menyentuh `Value`, GC, `formatValue`, kesamaan, hash, iterasi, dan
semua native yang menerima data. Alasannya hanya memori dan kecepatan, dan
keduanya diukur dulu dengan pembacaan per potongan 64 KiB
(Windows, `-O2`, berkas dibuat, disalin, dan di-hash):

| Ukuran berkas | Memori puncak proses | Salin sambil hash |
|---|---|---|
| 5 MB | 12,7 MB | < 1 detik |
| 200 MB | 12,7 MB | 7 detik (± 29 MB/detik) |

Memori tidak mengikuti ukuran berkas. Daftar 64 KiB memakan sekitar 1 MB dan
langsung menjadi sampah. Jadi tipe baru hanya akan menambah kecepatan, dan
operasi yang benar-benar perlu cepat sudah berjalan di C dari berkas ke berkas
(`berkas.salin_berkas`, `berkas.sha256`, `kompres.gzip_berkas`, `arsip`).

## 2. Sintaks usulan

Tidak ada sintaks dan builtin publik baru.

```indonesiaku
impor aliran
impor kripto

h = kripto.Sha256()
dengan aliran.buka("asal.bin") sebagai masuk {
    dengan aliran.buka("salinan.bin", "t") sebagai keluaran {
        untuk p dalam masuk.potongan() {
            h.perbarui(p)
            keluaran.tulis(p)
        }
    }
}
cetak(h.heksa())
```

## 3. Semantik

**`aliran.buka(jalur, mode="b")`** memakai huruf mode yang sama dengan
`buka_berkas()`: `"b"` baca, `"t"` tulis (dikosongkan), `"s"` sambung.

| Metode | Hasil |
|---|---|
| `baca(n)` | Daftar paling banyak `n` bita; `[]` di akhir berkas |
| `baca_teks(n)` | Teks; karakter yang terpotong di ujung dilengkapi (paling banyak 3 bita); `""` di akhir |
| `baca_baris(batas, mentah)` | Teks tanpa `\n`/`\r\n`, atau dengan `mentah=benar` daftar bita apa adanya; `kosong` di akhir |
| `potongan(ukuran)`, `baris(batas, mentah)` | Generator dari dua yang di atas |
| `tulis(data)` | Teks atau daftar bita; mengembalikan jumlah bita |
| `posisi()`, `pindah(geser, asal)` | Bita dari awal; `asal` = `"awal"`, `"kini"`, `"akhir"` |
| `siram()`, `tutup()` | Menyerahkan penampung ke OS; `tutup()` aman diulang |

- `n`, `ukuran`, dan `batas` dibatasi 16 MiB per panggilan (256 MB memori VM).
- Baris yang melebihi `batas` adalah `GalatNilai`, sehingga berkas tanpa baris
  baru tidak bisa menghabiskan memori. Posisi sesudah galat itu tidak
  dijanjikan.
- UTF-8 diperiksa ketat (RFC 3629); BOM tidak dibuang. Bita yang ditolak tidak
  hilang: posisi dikembalikan ke sebelum pembacaan.
- Pindah ke posisi sebelum awal ditolak dan posisi lama dipertahankan. Pindah
  melewati akhir boleh, seperti Python. Mode `"s"` menolak `pindah()`.
- **Galat:** `GalatOS` untuk penolakan OS (alasan sama di semua OS, direktori
  ditolak di semua OS), `GalatNilai` untuk aliran tertutup, mode yang tidak
  cocok, batas, dan UTF-8 rusak, `GalatTipe` untuk tipe argumen. Kegagalan
  menulis penampung terakhir (disk penuh) dilaporkan `siram()`, `tutup()`, dan
  akhir blok `dengan`; builtin `tutup()` mengabaikannya.
- **Sandbox:** sama dengan `buka_berkas()`, yaitu diizinkan.
- Tidak ada batas waktu atau pembatalan: operasi berkas lokal bersifat
  sinkron, dan pemanggil menarik potongan berikutnya hanya saat siap.

**`kripto.Sha256(data="")`** — `perbarui(data)`, `heksa()`, `bita()`. Hasil
antara boleh diminta tanpa mengakhiri hash.

**`bita.paket_bulat(nilai, ukuran, urutan="besar", bertanda=salah)`** dan
**`bita.urai_bulat(data, urutan="besar", bertanda=salah)`** — 1..8 bita, big
atau little endian. Nilai yang tidak muat ditolak, tidak dipotong. Delapan bita
tak bertanda di atas 2⁶³−1 ditolak karena `bulat` adalah 64-bit bertanda.

Tidak diduplikasi: heksa sudah ada di `bita.ke_heksa`/`dari_heksa`, Base64 di
`base64`, CRC-32 dan Adler-32 bertahap di `kompres.crc32(data, awal)`.

## 4. Rencana implementasi

| Bagian | Perubahan |
|---|---|
| `src/aliran.{h,c}` | Sembilan native `_aliran_*` di atas `ObjFile`; `aliranUtf8Sah()` menggantikan salinan di `src/arsip.c` |
| `src/sistem.{h,c}` | `sistemBukaBerkasAtauGalat()`: menolak direktori dan menaikkan `GalatOS` beralasan |
| `src/kripto.{h,c}` | `_kripto_sha256_lanjut`, `_kripto_sha256_akhir` (mbedTLS) |
| `pustaka/aliran.idk` | Kelas `Aliran`, fungsi `buka()` |
| `pustaka/bita.idk`, `pustaka/kripto.idk` | `paket_bulat`/`urai_bulat`, `Sha256` |

**Keadaan SHA-256** disimpan sebagai daftar bita berisi struktur mbedTLS, yang
tidak memuat pointer. Dengan begitu tidak perlu objek VM baru. Isi yang diubah
pengguna hanya menghasilkan hash yang salah: mbedTLS menghitung indeks
penampungnya dengan `total & 63`, dan penanda SHA-224 selalu dikembalikan ke 0.

**GC:** native tidak memegang objek VM saat bekerja. Data disalin ke `malloc`,
dan daftar hasil dibangun `kompresDaftarBita()` yang sudah berakar.

## 5. Pengujian

- Golden `examples/pustaka_aliran.idk`: semua bita 0..255, posisi, UTF-8
  terpotong pada setiap ukuran 1..12, baris, berkas kosong, galat, penutupan
  saat blok gagal, jalur non-ASCII, SHA-256 di batas blok, bilangan bulat.
- `tests/galat/aliran_tertutup`, `aliran_tidak_ada`, `bita_paket_bulat`.
- `tests/aliran_besar.sh`: 64 MB dibuat, disalin, dan di-hash dengan ruang
  alamat 48 MB (`ulimit -v`, Linux), memuat utuh di bawah batas yang sama
  gagal, `/dev/full`, dan `--sandbox`. `MB=200` untuk ukuran penuh.
- ASan + UBSan + `-DDEBUG_STRESS_GC` di WSL.

## 6. Dampak dokumentasi & tooling

- [x] `website/panduan/07_PUSTAKA_STANDAR.md` §2.43, §2.18, §2.25
- [x] `editors/vscode-indonesiaku/`: tidak berubah, tidak ada builtin publik baru
- [x] `CHANGELOG.md`, `docs/ROADMAP.md`, katalog pustaka, `AGENTS.md`
- [x] `docs/TESTING/{WINDOWS,MACOS,LINUX}.md`: ALR-01, ALR-02, WIN-27, LIN-19, MAC-15

## 7. Risiko & alternatif

- **Kecepatan.** Sekitar 29 MB/detik untuk salin sambil hash. Bila nanti ada
  beban nyata yang membutuhkannya, tipe `bita` bisa ditambahkan di belakang API
  yang sama.
- **`siram()` bukan `fsync`.** Data sampai ke sistem operasi, belum tentu ke
  piringan. Belum ada kebutuhan yang meminta `fsync`.
- **Ditunda:** mode baca-tulis sekaligus, aliran di atas soket atau gzip,
  integrasi unggah HTTP/SFTP/BLOB (langkah 6), `float` di paket/urai, tipe
  `bita`/`larik_bita` di VM.
