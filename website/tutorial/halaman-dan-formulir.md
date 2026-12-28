<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Halaman dan formulir

## Tujuan

- Membuat halaman HTML dari templat di server.
- Menerima formulir, dan menampilkan galat di samping isiannya.
- Memahami mengapa isian pengguna harus di-escape.

Aplikasinya melanjutkan [REST API](#rest-api).

## Templat

`{{ nama }}` menyisipkan nilai, `{% ... %}` mengatur alur. Tanda seperti `<`
diubah otomatis, sehingga teks dari pengguna tidak pernah menjadi HTML:

```indonesiaku coba
impor templat

sumber = "{% jika buku %}{% untuk b dalam buku %}<li>{{ b.judul }}</li>{% akhiruntuk %}{% selain %}Rak kosong.{% akhirjika %}"
cetak(templat.render_teks(sumber, {"buku": [{"judul": "Pulang"}, {"judul": "<script>jahat()</script>"}]}))
cetak(templat.render_teks(sumber, {"buku": []}))
```

```keluaran
<li>Pulang</li><li>&lt;script&gt;jahat()&lt;/script&gt;</li>
Rak kosong.
```

Tanpa escaping, judul kedua akan berjalan sebagai program di peramban setiap
pengunjung. Serangan ini disebut XSS.

## Kerangka dan isi

Simpan di direktori `tampilan`. `dasar.html` adalah kerangka semua halaman:

```html berkas=tampilan/dasar.html
<!doctype html>
<html lang="id">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>{{ judul_halaman }}</title>
</head>
<body>
{% blok isi %}{% akhirblok %}
</body>
</html>
```

`rak.html` mengisi blok `isi`:

```html berkas=tampilan/rak.html
{% perluas "dasar.html" %}
{% blok isi %}
<h1>Rak buku</h1>
{% jika buku %}
<ul>
{% untuk b dalam buku %}  <li>{{ b.judul }} ({{ b.tahun }})</li>
{% akhiruntuk %}</ul>
{% selain %}
<p>Belum ada buku.</p>
{% akhirjika %}
<h2>Tambah buku</h2>
<form method="post" action="/buku">
  <p><label>Judul <input name="judul" value="{{ isian.judul }}" required></label>
     {% jika galat.judul %}<strong>{{ galat.judul }}</strong>{% akhirjika %}</p>
  <p><label>Tahun <input name="tahun" value="{{ isian.tahun }}" inputmode="numeric" required></label>
     {% jika galat.tahun %}<strong>{{ galat.tahun }}</strong>{% akhirjika %}</p>
  <button>Simpan</button>
</form>
{% akhirblok %}
```

`required` hanya membantu pengguna. Siapa pun bisa mengirim permintaan tanpa
peramban, jadi server tetap memeriksa sendiri.

## Rute halaman

Simpan sebagai `halaman.idk`:

```indonesiaku berkas=halaman.idk
impor web
impor rak
impor api
impor templat
impor validasi

tampilan = templat.mesin("tampilan")
ISIAN_KOSONG = {"judul": "", "tahun": ""}

fungsi tampil_rak(k, kode = 200, isian = ISIAN_KOSONG, galat = ISIAN_KOSONG) {
    kembalikan web.html(kode, tampilan.render("rak.html", {
        "judul_halaman": "Rak buku",
        "buku": rak.semua_buku(k),
        "isian": isian,
        "galat": galat
    }))
}

fungsi pasang(app, k) {
    app.rute("GET", "/", fungsi(req) {
        kembalikan tampil_rak(k)
    })

    app.rute("POST", "/buku", fungsi(req) {
        hasil = validasi.periksa(req["form"], api.SKEMA_BUKU)
        jika hasil.sah {
            rak.tambah_buku(k, hasil.nilai["judul"], hasil.nilai["tahun"])
            kembalikan web.alihkan("/")
        }
        isian = {}
        galat = {}
        untuk nama dalam ISIAN_KOSONG {
            isian[nama] = ambil(req["form"], nama, "")
            galat[nama] = hasil.pesan_pertama(nama)
        }
        kembalikan tampil_rak(k, 422, isian, galat)
    })
}
```

- **Berhasil:** dialihkan ke `/`. Kalau halaman langsung dikirim sebagai balasan
  `POST`, menekan muat ulang akan menambah buku yang sama dua kali.
- **Gagal:** formulir yang sama ditampilkan lagi dengan isian semula.
- Skema validasinya sama dengan API, jadi aturannya tidak bisa berbeda.

Perbarui `aplikasi.idk`:

```indonesiaku berkas=aplikasi.idk
impor web
impor api
impor halaman

fungsi buat(k) {
    app = web.Aplikasi()
    api.pasang(app, k)
    halaman.pasang(app, k)
    kembalikan app
}
```

Coba tanpa peramban. Jalankan dari direktori `rak-buku`, karena `tampilan`
dicari dari direktori kerja:

```indonesiaku
impor aplikasi
impor rak
impor uji_http
impor "pustaka/teks.idk"

klien = uji_http.klien(aplikasi.buat(rak.buka()))

r = klien.kirim("/buku", form = {"judul": "Bumi & Bulan", "tahun": "2014"})
cetak(r.status, "->", r.kepala["location"])
cetak("Bumi &amp; Bulan (2014)" dalam klien.ambil("/").badan)

r = klien.kirim("/buku", form = {"judul": "Pulang", "tahun": "dua ribu"})
cetak(r.status)
untuk baris dalam teks_pisah(r.badan, "\n") {
    jika "Tahun" dalam baris atau "strong" dalam baris { cetak(baris) }
}
```

```keluaran
303 -> /
benar
422
  <p><label>Tahun <input name="tahun" value="dua ribu" inputmode="numeric" required></label>
     <strong>harus bilangan bulat</strong></p>
```

Untuk melihatnya di peramban, jalankan `indk jalankan.idk` seperti sebelumnya
dan buka `http://127.0.0.1:8080/`.

## Latihan

Buat fungsi `kartu(buku)` yang menghasilkan `<p class="dibaca">Judul</p>` untuk
buku yang sudah dibaca, dan `<p>Judul</p>` untuk yang belum.

<details>
<summary>Jawaban</summary>

```indonesiaku coba
impor templat

fungsi kartu(buku) {
    sumber = "<p{% jika b.dibaca %} class=\"dibaca\"{% akhirjika %}>{{ b.judul }}</p>"
    kembalikan templat.render_teks(sumber, {"b": buku})
}

cetak(kartu({"judul": "Pulang", "dibaca": 1}))
cetak(kartu({"judul": "Tom & Jerry", "dibaca": 0}))
```

```keluaran
<p class="dibaca">Pulang</p>
<p>Tom &amp; Jerry</p>
```

</details>

## Referensi terkait

- [`templat.mesin`](../referensi/#templat.mesin),
  [`templat.render_teks`](../referensi/#templat.render_teks)
- [`web.html`](../referensi/#web.html), [`web.alihkan`](../referensi/#web.alihkan),
  [`validasi.Hasil`](../referensi/#validasi.Hasil)
