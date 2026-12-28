<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Pengujian

## Tujuan

- Menulis uji dengan `pastikan` dan menjalankannya dengan `indk uji`.
- Menguji aplikasi web utuh tanpa membuka port.
- Membaca laporan uji yang gagal.

Aplikasinya melanjutkan [Masuk dan sesi](#masuk).

## Uji pertama

Setiap fungsi yang namanya diawali `uji_` dijalankan sebagai satu uji. Simpan
sebagai `uji_rak.idk`:

```indonesiaku berkas=uji_rak.idk
impor rak

fungsi uji_buku_baru_belum_dibaca() {
    k = rak.buka()
    id = rak.tambah_buku(k, "Pulang", 2012)
    pastikan rak.cari_buku(k, id)["dibaca"] == 0
}

fungsi uji_hapus_id_tidak_dikenal() {
    k = rak.buka()
    pastikan rak.hapus_buku(k, 99) == salah, "id 99 tidak ada"
}
```

```konsol
$ indk uji uji_rak.idk
  LULUS  uji_buku_baru_belum_dibaca
  LULUS  uji_hapus_id_tidak_dikenal

2/2 uji lulus
```

Setiap uji membuka basis datanya sendiri di memori. Uji tidak bergantung pada
urutan, dan `rak.db` milik Anda tidak tersentuh.

## Saat uji gagal

Berkas ini memuat kesalahan yang disengaja:

```indonesiaku berkas=uji_gagal.idk
impor rak

fungsi uji_urutan() {
    k = rak.buka()
    rak.tambah_buku(k, "Pulang", 2012)
    rak.tambah_buku(k, "Bumi Manusia", 1980)
    pastikan rak.semua_buku(k)[0]["judul"] == "Pulang", "harus urut masuk"
}
```

```konsol
$ indk uji uji_gagal.idk
  GAGAL  uji_urutan: harus urut masuk

0/1 uji lulus
```

Tanyakan dulu mana yang salah: kodenya atau harapannya? Di sini harapannya,
karena `semua_buku` memang mengurutkan menurut judul. Kode keluarnya 1 bila ada
yang gagal, sehingga CI ikut berhenti.

## Menguji aplikasi web

Yang paling berharga diuji adalah aturan yang merugikan bila rusak: siapa yang
boleh masuk, dan kiriman mana yang ditolak. Simpan sebagai `uji_aplikasi.idk`:

```indonesiaku berkas=uji_aplikasi.idk
impor aplikasi
impor akun
impor pola
impor rak
impor uji_http

SANDI = "kucing makan ikan"

fungsi klien_baru() {
    k = rak.buka()
    klien = uji_http.klien(aplikasi.buat(k))
    akun.simpan(k, "sari", SANDI)
    kembalikan klien
}

fungsi klien_masuk() {
    klien = klien_baru()
    klien.kirim("/masuk", form = {"nama": "sari", "sandi": SANDI}).pastikan_status(303)
    halaman = klien.ambil("/").pastikan_status(200).badan
    token = pola.cari("name=\"_csrf\" value=\"([0-9a-f]+)\"", halaman).grup(1)
    klien.kepala["X-CSRF-Token"] = token         # ikut di setiap permintaan
    kembalikan klien
}

fungsi uji_semua_rute_terkunci() {
    klien = klien_baru()
    klien.ambil("/").pastikan_status(303).pastikan_kepala("location", "/masuk")
    klien.ambil("/api/buku").pastikan_status(401)
    klien.hapus("/api/buku/1").pastikan_status(401)
}

fungsi uji_sandi_salah_tidak_memberi_sesi() {
    klien = klien_baru()
    klien.kirim("/masuk", form = {"nama": "sari", "sandi": "salah"}).pastikan_status(401)
    klien.ambil("/api/buku").pastikan_status(401)
}

fungsi uji_tambah_lewat_api() {
    klien = klien_masuk()
    r = klien.kirim("/api/buku", json = {"judul": "Pulang", "tahun": 2012})
    r.pastikan_status(201).pastikan_json_berisi({"judul": "Pulang"})
    klien.kirim("/api/buku", json = {"judul": "", "tahun": 2012}).pastikan_status(422)
    pastikan panjang(klien.ambil("/api/buku").json()) == 1
}

fungsi uji_judul_di_escape() {
    klien = klien_masuk()
    klien.kirim("/buku", form = {"judul": "<script>", "tahun": "2012"}).pastikan_status(303)
    pastikan "<script>" tidak dalam klien.ambil("/").badan
}

fungsi uji_keluar_mengakhiri_sesi() {
    klien = klien_masuk()
    klien.kirim("/keluar").pastikan_status(303)
    klien.ambil("/api/buku").pastikan_status(401)
}
```

```konsol
$ indk uji uji_aplikasi.idk
  LULUS  uji_judul_di_escape
  LULUS  uji_keluar_mengakhiri_sesi
  LULUS  uji_sandi_salah_tidak_memberi_sesi
  LULUS  uji_semua_rute_terkunci
  LULUS  uji_tambah_lewat_api

5/5 uji lulus
```

Coba hapus blok `app.gunakan` di `masuk.idk` lalu ulangi. Uji yang tidak pernah
bisa gagal tidak menjaga apa pun.

## Memeriksa tanpa menjalankan

`indk periksa` mencari variabel lokal yang diisi tetapi tidak pernah dibaca, sering
kali tanda salah ketik:

```konsol
$ indk periksa aplikasi.idk
0 temuan
```

## Latihan

Tulis uji bahwa `POST /buku` tanpa token CSRF dibalas 403 dan tidak menambah
buku.

<details>
<summary>Jawaban</summary>

```indonesiaku berkas=uji_csrf.idk
dari uji_aplikasi impor klien_masuk

fungsi uji_tanpa_token_ditolak() {
    klien = klien_masuk()
    hapus_kunci(klien.kepala, "X-CSRF-Token")
    klien.kirim("/buku", form = {"judul": "Pulang", "tahun": "2012"}).pastikan_status(403)
    pastikan klien.ambil("/api/buku").json() == []
}
```

```konsol
$ indk uji uji_csrf.idk
  LULUS  uji_tanpa_token_ditolak

1/1 uji lulus
```

</details>

## Referensi terkait

- [`uji_http.klien`](../referensi/#uji_http.klien),
  [`uji_http.KlienUji`](../referensi/#uji_http.KlienUji),
  [`uji_http.ResponsUji`](../referensi/#uji_http.ResponsUji),
  [`pola.cari`](../referensi/#pola.cari)
- `indk uji` dan `indk periksa`: bagian Perkakas baris perintah di
  [Panduan Sintaks](../docs.html#panduan/03_PANDUAN_SINTAKS.md)
