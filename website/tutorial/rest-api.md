<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# REST API

## Tujuan

- Mendaftarkan rute dan membalas dengan JSON.
- Memvalidasi kiriman dan memilih kode status yang tepat.
- Menjalankan server dan memanggilnya.

Pelajaran ini memakai `rak.idk` dari [pelajaran sebelumnya](#sqlite).

## Rute pertama

`web.Aplikasi` mencocokkan metode dan alamat dengan sebuah fungsi. Bagian yang
diawali `:` menjadi parameter. `uji_http` memanggil aplikasi langsung, tanpa
menyalakan server, sehingga cocok untuk mencoba:

```indonesiaku coba
impor web
impor uji_http

app = web.Aplikasi()
app.rute("GET", "/halo/:nama", fungsi(req) {
    kembalikan web.teks(200, "Halo, " + req["params"]["nama"])
})

klien = uji_http.klien(app)
r = klien.ambil("/halo/Sari")
cetak(r.status, r.badan)
cetak(klien.ambil("/tidak-ada").status)
```

```keluaran
200 Halo, Sari
404
```

## API rak buku

Simpan sebagai `api.idk`. Fungsi `pasang` menambahkan rute ke aplikasi yang
diberikan, jadi pelajaran berikutnya bisa menambah bagian lain.

```indonesiaku berkas=api.idk
impor web
impor rak
impor validasi
impor "pustaka/json.idk"

SKEMA_BUKU = {
    "judul": {"wajib": benar, "panjang_maks": 200},
    "tahun": {"wajib": benar, "tipe": "bulat", "min": 1000, "maks": 2100}
}

fungsi balas(kode, isi) {
    kembalikan web.json(kode, json_teks(isi))
}

fungsi pasang(app, k) {
    app.rute("GET", "/api/buku", fungsi(req) {
        kembalikan balas(200, rak.semua_buku(k))
    })

    app.rute("POST", "/api/buku", fungsi(req) {
        jika jenis(req["json"]) != "kamus" {
            kembalikan balas(400, {"galat": "badan harus objek JSON"})
        }
        hasil = validasi.periksa(req["json"], SKEMA_BUKU)
        jika tidak hasil.sah {
            kembalikan balas(422, {"galat": hasil.galat})
        }
        id = rak.tambah_buku(k, hasil.nilai["judul"], hasil.nilai["tahun"])
        kembalikan balas(201, rak.cari_buku(k, id))
    })

    app.rute("GET", "/api/buku/:id", fungsi(req) {
        buku = rak.cari_buku(k, req["params"]["id"])
        jika buku adalah kosong {
            kembalikan balas(404, {"galat": "buku tidak ditemukan"})
        }
        kembalikan balas(200, buku)
    })

    app.rute("DELETE", "/api/buku/:id", fungsi(req) {
        jika tidak rak.hapus_buku(k, req["params"]["id"]) {
            kembalikan balas(404, {"galat": "buku tidak ditemukan"})
        }
        kembalikan balas(200, {"dihapus": benar})
    })
}
```

| Kode | Dipakai saat |
|---|---|
| 200, 201 | Berhasil; 201 bila ada yang dibuat |
| 400 | Kiriman tidak bisa dibaca |
| 404 | Alamat atau data tidak ada |
| 422 | Kiriman terbaca, tetapi isinya tidak sah |
| 500 | Kesalahan di program; dibuat otomatis bila rute menaikkan galat |

Lalu `aplikasi.idk`, tempat semua bagian dirangkai:

```indonesiaku berkas=aplikasi.idk
impor web
impor api

fungsi buat(k) {
    app = web.Aplikasi()
    api.pasang(app, k)
    kembalikan app
}
```

Cobalah semuanya:

```indonesiaku
impor aplikasi
impor rak
impor uji_http

klien = uji_http.klien(aplikasi.buat(rak.buka()))

fungsi tampil(r) { cetak(r.status, r.badan) }

tampil(klien.kirim("/api/buku", json = {"judul": "Pulang", "tahun": 2012}))
tampil(klien.kirim("/api/buku", json = {"tahun": "kemarin"}))
tampil(klien.ambil("/api/buku"))
tampil(klien.hapus("/api/buku/1"))
tampil(klien.ambil("/api/buku/1"))
```

```keluaran
201 {"id":1,"judul":"Pulang","tahun":2012,"dibaca":0}
422 {"galat":{"judul":["wajib diisi"],"tahun":["harus bilangan bulat"]}}
200 [{"id":1,"judul":"Pulang","tahun":2012,"dibaca":0}]
200 {"dihapus":true}
404 {"galat":"buku tidak ditemukan"}
```

## Menyalakan server

Simpan sebagai `jalankan.idk`:

```indonesiaku berkas=jalankan.idk server=/api/buku
impor aplikasi
impor rak

port = ke_bulat(ambil_lingkungan("PORT", "8080"))
app = aplikasi.buat(rak.buka("rak.db"))
cetak(f"Buka http://127.0.0.1:{port}/api/buku")
app.jalankan(port)
```

Jalankan `indk jalankan.idk`, lalu dari terminal lain:

```bash
curl http://127.0.0.1:8080/api/buku
curl -X POST http://127.0.0.1:8080/api/buku -H "Content-Type: application/json" -d "{\"judul\": \"Pulang\", \"tahun\": 2012}"
```

Hentikan server dengan Ctrl+C. Server hanya bisa dihubungi dari komputer ini,
karena alamat bawaannya `127.0.0.1`. **Jangan dibuka ke jaringan dulu:** siapa
pun masih bisa menghapus buku. Itu dibereskan di pelajaran [Masuk dan sesi](#masuk).

## Latihan

Tambahkan rute `GET /api/cari?judul=...` yang mengembalikan buku yang judulnya
memuat teks itu. Kiriman tanpa `judul` dibalas 400. Petunjuk: `req["query"]` dan
`LIKE '%' || ? || '%'`.

<details>
<summary>Jawaban</summary>

```indonesiaku
impor web
impor api
impor rak
impor uji_http

k = rak.buka()
rak.tambah_buku(k, "Laut Bercerita", 2017)
rak.tambah_buku(k, "Pulang", 2012)

app = web.Aplikasi()
app.rute("GET", "/api/cari", fungsi(req) {
    judul = ambil(req["query"], "judul", "")
    jika judul == "" {
        kembalikan api.balas(400, {"galat": "isi judul"})
    }
    kembalikan api.balas(200, k.ambil_semua(
        "SELECT id, judul FROM buku WHERE judul LIKE '%' || ? || '%' ORDER BY judul", [judul]))
})

klien = uji_http.klien(app)
cetak(klien.ambil("/api/cari?judul=laut").badan)
cetak(klien.ambil("/api/cari").status)
```

```keluaran
[{"id":1,"judul":"Laut Bercerita"}]
400
```

</details>

## Referensi terkait

- [`web.Aplikasi`](../referensi/#web.Aplikasi), [`web.json`](../referensi/#web.json),
  [`web.teks`](../referensi/#web.teks)
- [`validasi.periksa`](../referensi/#validasi.periksa),
  [`uji_http.klien`](../referensi/#uji_http.klien),
  [`ambil_lingkungan`](../referensi/#ambil_lingkungan)
