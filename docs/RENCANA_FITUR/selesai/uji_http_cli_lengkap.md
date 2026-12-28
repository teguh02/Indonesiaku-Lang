<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: melengkapi `uji_http` dan `cli` (Fase 25 langkah 2–4)

- **Status:** selesai
- **Target versi:** rilis minor berikutnya
- **Pemilik:** maintainer Indonesiaku
- **Lanjutan dari:** [cli_http_test_broker.md](cli_http_test_broker.md) ("Ditunda")

## 1. Masalah

- Menguji halaman ber-CSRF harus mencari token di HTML sendiri, menyusun badan
  multipart sendiri, dan tidak bisa mengirim berkas biner: teks `.idk` tidak
  bisa dirangkai dari byte sembarang.
- Kode yang mengirim email, membaca jam, atau membuka basis data tidak bisa
  diuji tanpa server SMTP, `tidur()`, dan berkas nyata.
- `cli` tidak bisa mengambil nilai opsi dari lingkungan atau berkas, dan hanya
  punya autocomplete Bash. Skrip Bash itu menyalin nama opsi apa adanya, jadi
  opsi bernama `--x$(perintah)` menjadi perintah shell.

## 2. API

```indonesiaku
# cli
app.konfigurasi("alat.toml", opsional = benar)
app.argumen("--port", bawaan = 80, jenis_nilai = "bulat", lingkungan = "ALAT_PORT", kunci = "server.port")
app.argumen("--sandi", lingkungan = "ALAT_SANDI", rahasia = benar)
app.jalankan([...], isi_lingkungan = {"ALAT_PORT": "81"})
app.skrip_lengkapi_zsh()   # juga _fish() dan _powershell()

# uji_http
k.pakai_bearer(token)      # pakai_basic(nama, sandi), tanpa_auth()
k.masuk("/masuk", {"nama": "ayu", "sandi": "..."})
k.kirim("/dokumen", form = {...}, berkas = {"dokumen": {"nama_berkas": "a.png", "isi": [137, 80, ...]}})
r.csrf(); r.bita(); r.pastikan_snapshot("tests/snapshot/daftar.txt", samar = {token: "<csrf>"})
dengan uji_http.tiru_waktu("2026-08-17T10:00:00+07:00") sebagai jam { jam.maju(60) }
dengan uji_http.tiru_surel() sebagai kotak { ... kotak.terkirim ... }
dengan uji_http.tiru_basis_data() sebagai bd { db.sambung({...}) }
```

## 3. Semantik

### `cli`

- **Prioritas:** argumen > lingkungan > berkas > bawaan. Sumber yang kalah
  tidak dibaca dan tidak divalidasi.
- Hanya opsi yang menyebut `lingkungan=`/`kunci=` yang bisa diisi dari luar.
  Tidak ada nama yang ditebak dari nama opsi: variabel lingkungan yang kebetulan
  bernama sama tidak mengubah perilaku program. Argumen posisi ditolak.
- Nilai luar diubah ke teks lalu diurai aturan yang sama dengan baris perintah
  (jenis, pilihan, validasi). Bendera menerima kata logika `konfigurasi`
  (`benar`/`ya`/`true`/`1`/...), dengan arti "seolah benderanya ditulis".
  `tambahkan` menerima larik atau teks dipisah koma.
- Variabel lingkungan yang isinya kosong dianggap tidak diisi.
- Berkas dibaca lewat `konfigurasi.muat()` (TOML/YAML/INI/.env), hanya bila
  dibutuhkan. Berkas atau nilai yang salah adalah kesalahan pemakaian (kode 2),
  dan pesannya menyebut sumbernya.
- `rahasia = benar`: nilainya tidak muncul di pesan galat, dan `cetak(a)`
  menampilkan `***`. Token tak dikenal juga disamarkan bila perintah itu punya
  opsi rahasia (`--sandii abc` adalah salah ketik yang memuat sandi). `pilihan`
  ditolak untuk opsi rahasia karena bantuan mencetaknya.
- **Autocomplete:** hanya kata statis (tanpa deskripsi). Setiap kata harus
  ASCII huruf/angka/`-`/`_`/`.`; selain itu pembuat skrip menaikkan `GalatCli`.
  Daftar izin dipilih, bukan escaping, karena empat shell punya aturan kutip
  yang berbeda (`compgen -W` mengembangkan `$(...)` untuk kedua kalinya, dan
  PowerShell menerima kutip tipografis sebagai penutup).

### `uji_http`

- `berkas=` memakai bentuk yang sama dengan `req["berkas"]`, ditambah `tipe`.
  `isi` boleh teks (termasuk hasil `baca_semua()`) atau daftar bita. Pembatas
  dipilih deterministik dan dipastikan tidak ada di isi.
- `masuk()` mengambil halaman, membaca token dari `<input>`, lalu mengirim
  formulirnya. Isian pemanggil menang atas token, supaya token palsu bisa diuji.
- **Snapshot** tidak pernah ditulis diam-diam: berkas yang belum ada adalah
  kegagalan. Pembaruan hanya dengan `INDK_PERBARUI_SNAPSHOT=1` atau
  `perbarui = benar`. Akhir baris dinormalkan (checkout Windows memakai CRLF).
- **Peniru** adalah manajer konteks, jadi `dengan` memulihkannya juga saat tes
  gagal; `indk uji` tidak perlu diubah.

### Mengapa peniru memakai kait di pustaka

Atribut modul tidak bisa diganti dari luar (`modul.nama = f` ditolak VM), dan
`src/` tidak diubah. `tanggal_waktu`, `surel`, dan `db` masing-masing mendapat
satu variabel modul dan satu fungsi internal `_ganti_*()`. Hasilnya lebih kuat
daripada mengganti atribut: `dari surel impor Klien` dan klien yang dibuat
sebelum peniru aktif ikut tertiru.

**Batas:** builtin `waktu()`/`tanggal()` tidak tertiru, jadi umur sesi
`web.TokoSesi` tetap memakai jam sistem. Kode yang menerima `jam=` (`antrean`,
`penjadwal`) diberi `jam.kini`.

## 4. Berkas

`pustaka/{cli,opsi,uji_http,tanggal_waktu,surel,db}.idk`. API publik `opsi`
tidak berubah. `web.idk` dan `src/` tidak disentuh.

## 5. Pengujian

- Golden `cli_sumber_nilai`, `cli_lengkapi`, `uji_http_lengkap`,
  `uji_http_tiruan`; galat `cli_nama_opsi_berbahaya`, `uji_http_snapshot_belum_ada`.
- `indk uji`: `tests/uji/uji_http_pulih.idk` (tes gagal di dalam `dengan`, tes
  berikutnya membuktikan pemulihan) dan `examples/administrasi_mahasiswa/uji_aplikasi.idk`.
- `tests/lengkapi_shell.sh`: skrip autocomplete dijalankan di shell aslinya;
  shell yang tidak terpasang dilaporkan LEWAT.
- Golden lama tidak berubah.

## 6. Di luar ruang lingkup

Broker (langkah 5–8), peniru filesystem (pakai `berkas.direktori_sementara()`),
peniru `waktu()` global, dan deskripsi di menu autocomplete.
