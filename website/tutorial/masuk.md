<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Masuk dan sesi

## Tujuan

- Menyimpan kata sandi sebagai hash, bukan teks aslinya.
- Mengenali pengguna lewat kuki sesi.
- Menolak formulir palsu (CSRF) dan tebakan kata sandi beruntun.

Aplikasinya melanjutkan [Halaman dan formulir](#halaman-dan-formulir). Setelah
pelajaran ini, seluruh rak hanya bisa dibuka setelah masuk.

## Kata sandi

Simpan **hash** kata sandi. Hash tidak bisa dibalik, dan sengaja lambat dihitung
supaya menebaknya mahal. Simpan sebagai `akun.idk`:

```indonesiaku berkas=akun.idk
impor web

fungsi siapkan(k) {
    k.eksekusi("CREATE TABLE IF NOT EXISTS akun (nama TEXT PRIMARY KEY, sandi TEXT NOT NULL)")
}

# Membuat akun, atau mengganti sandinya bila namanya sudah ada.
fungsi simpan(k, nama, sandi) {
    k.eksekusi("""INSERT INTO akun (nama, sandi) VALUES (?, ?)
        ON CONFLICT (nama) DO UPDATE SET sandi = excluded.sandi""",
        [nama, web.hash_sandi(sandi)])
}

fungsi cocok(k, nama, sandi) {
    baris = k.ambil_satu("SELECT sandi FROM akun WHERE nama = ?", [nama])
    jika baris adalah kosong {
        # Kerja yang sama beratnya, supaya lamanya balasan tidak membocorkan
        # apakah sebuah nama terdaftar.
        web.hash_sandi(sandi)
        kembalikan salah
    }
    kembalikan web.periksa_sandi(sandi, baris["sandi"])
}
```

Akun pertama dibuat dari terminal, bukan ditulis di kode. Simpan sebagai
`buat_akun.idk`:

```indonesiaku berkas=buat_akun.idk
impor akun
impor rak

k = rak.buka("rak.db")
akun.siapkan(k)
nama = input("Nama: ")
sandi = input("Sandi (minimal 10 karakter): ")
cetak()
jika nama == "" atau panjang(sandi) < 10 {
    cetak("Ditolak: nama kosong atau sandi terlalu pendek.")
} selain {
    akun.simpan(k, nama, sandi)
    cetak(f"Akun {nama} disimpan.")
}
k.tutup()
```

```masukan
sari
kucing makan ikan
```

```keluaran
Nama: Sandi (minimal 10 karakter): 
Akun sari disimpan.
```

`input` menampilkan sandi yang diketik. Pastikan tidak ada yang melihat layar.

## Sesi

Setelah masuk, server menyimpan catatan sesi dan memberi peramban sebuah id acak
dalam kuki. Peramban mengirim kuki itu kembali di setiap permintaan.

| Opsi kuki | Gunanya |
|---|---|
| `httponly` | Tidak bisa dibaca JavaScript |
| `samesite` | Tidak ikut dalam `POST` dari situs lain |
| `secure` | Hanya dikirim lewat HTTPS |

**CSRF** adalah serangan ketika situs lain membuat peramban korban mengirim
formulir ke aplikasi Anda. Penangkalnya token acak yang hanya ada di halaman
Anda sendiri, dan diperiksa pada setiap permintaan yang mengubah data.

Simpan sebagai `masuk.idk`:

```indonesiaku berkas=masuk.idk
impor web
impor akun
impor api
impor templat
impor "pustaka/teks.idk"

tampilan = templat.mesin("tampilan")
TANPA_MASUK = ["/masuk"]

fungsi sid_dari(req) {
    kembalikan ambil(web.baca_kuki(req), "sesi", "")
}

fungsi tampil_masuk(kode, pesan) {
    kembalikan web.html(kode, tampilan.render("masuk.html",
        {"judul_halaman": "Masuk", "pesan": pesan}))
}

fungsi pasang(app, k, toko, https) {
    batas = web.PembatasPercobaan(5, 300)       # 5 kali gagal, tunggu 5 menit
    periksa_csrf = web.wajib_csrf(toko)

    # Dijalankan sebelum semua rute. Yang tidak ada di TANPA_MASUK otomatis
    # terkunci, termasuk rute yang baru ditambahkan nanti.
    app.gunakan(fungsi(req, teruskan) {
        jika req["path"] dalam TANPA_MASUK {
            kembalikan teruskan(req)
        }
        jika toko.ambil(sid_dari(req)) adalah kosong {
            jika teks_mulai_dengan(req["path"], "/api/") {
                kembalikan api.balas(401, {"galat": "harus masuk"})
            }
            kembalikan web.alihkan("/masuk")
        }
        penolakan = periksa_csrf(req)
        jika penolakan != kosong {
            kembalikan penolakan
        }
        kembalikan teruskan(req)
    })

    app.rute("GET", "/masuk", fungsi(req) {
        kembalikan tampil_masuk(200, "")
    })

    app.rute("POST", "/masuk", fungsi(req) {
        nama = ambil(req["form"], "nama", "")
        kunci_batas = f"{req["alamat"]} {nama}"
        jika batas.terkunci(kunci_batas) {
            kembalikan tampil_masuk(429, "Terlalu banyak percobaan. Coba lagi nanti.")
        }
        jika tidak akun.cocok(k, nama, ambil(req["form"], "sandi", "")) {
            batas.gagal(kunci_batas)
            kembalikan tampil_masuk(401, "Nama atau sandi salah.")
        }
        batas.berhasil(kunci_batas)
        sid = toko.buat({"nama": nama})         # id selalu baru setelah masuk
        kembalikan web.set_kuki(web.alihkan("/"), "sesi", sid,
            {"httponly": benar, "samesite": "Lax", "secure": https})
    })

    app.rute("POST", "/keluar", fungsi(req) {
        toko.hapus(sid_dari(req))
        kembalikan web.alihkan("/masuk")
    })
}
```

Pesannya sengaja sama untuk nama yang salah dan sandi yang salah. Dan `masuk.html`
di direktori `tampilan`:

```html berkas=tampilan/masuk.html
{% perluas "dasar.html" %}
{% blok isi %}
<h1>Masuk</h1>
{% jika pesan %}<p role="alert">{{ pesan }}</p>{% akhirjika %}
<form method="post" action="/masuk">
  <p><label>Nama <input name="nama" autocomplete="username" required></label></p>
  <p><label>Sandi <input name="sandi" type="password" autocomplete="current-password" required></label></p>
  <button>Masuk</button>
</form>
{% akhirblok %}
```

## Token di formulir

Dua berkas lama perlu diganti. `rak.html` mendapat isian tersembunyi `_csrf` di
setiap formulir, dan tombol keluar:

```html berkas=tampilan/rak.html
{% perluas "dasar.html" %}
{% blok isi %}
<h1>Rak buku {{ nama }}</h1>
<form method="post" action="/keluar">
  <input type="hidden" name="_csrf" value="{{ csrf }}">
  <button>Keluar</button>
</form>
{% jika buku %}
<ul>
{% untuk b dalam buku %}  <li>{{ b.judul }} ({{ b.tahun }})</li>
{% akhiruntuk %}</ul>
{% selain %}
<p>Belum ada buku.</p>
{% akhirjika %}
<h2>Tambah buku</h2>
<form method="post" action="/buku">
  <input type="hidden" name="_csrf" value="{{ csrf }}">
  <p><label>Judul <input name="judul" value="{{ isian.judul }}" required></label>
     {% jika galat.judul %}<strong>{{ galat.judul }}</strong>{% akhirjika %}</p>
  <p><label>Tahun <input name="tahun" value="{{ isian.tahun }}" inputmode="numeric" required></label>
     {% jika galat.tahun %}<strong>{{ galat.tahun }}</strong>{% akhirjika %}</p>
  <button>Simpan</button>
</form>
{% akhirblok %}
```

`halaman.idk` mengirim token dan nama pengguna ke templat:

```indonesiaku berkas=halaman.idk
impor web
impor rak
impor api
impor masuk
impor validasi

ISIAN_KOSONG = {"judul": "", "tahun": ""}

fungsi pasang(app, k, toko) {
    fungsi tampil_rak(req, kode = 200, isian = ISIAN_KOSONG, galat = ISIAN_KOSONG) {
        sid = masuk.sid_dari(req)
        kembalikan web.html(kode, masuk.tampilan.render("rak.html", {
            "judul_halaman": "Rak buku",
            "nama": toko.ambil(sid)["nama"],
            "csrf": web.token_csrf(toko, sid),
            "buku": rak.semua_buku(k),
            "isian": isian,
            "galat": galat
        }))
    }

    app.rute("GET", "/", fungsi(req) {
        kembalikan tampil_rak(req)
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
        kembalikan tampil_rak(req, 422, isian, galat)
    })
}
```

Terakhir, rangkai di `aplikasi.idk`:

```indonesiaku berkas=aplikasi.idk
impor web
impor akun
impor api
impor halaman
impor masuk

fungsi buat(k, https = salah) {
    akun.siapkan(k)
    toko = web.TokoSesi(8 * 3600)               # sesi berakhir setelah 8 jam
    app = web.Aplikasi()
    masuk.pasang(app, k, toko, https)
    api.pasang(app, k)
    halaman.pasang(app, k, toko)
    kembalikan app
}
```

## Mencoba

Klien uji menyimpan kuki seperti peramban:

```indonesiaku
impor aplikasi
impor akun
impor pola
impor rak
impor uji_http

k = rak.buka()
klien = uji_http.klien(aplikasi.buat(k))
akun.simpan(k, "sari", "kucing makan ikan")

cetak(klien.ambil("/").kepala["location"], klien.ambil("/api/buku").status)
cetak(klien.kirim("/masuk", form = {"nama": "sari", "sandi": "tebakan"}).status)
cetak(klien.kirim("/masuk", form = {"nama": "sari", "sandi": "kucing makan ikan"}).status)
cetak(klien.ambil("/").status, klien.ambil("/api/buku").badan)

# Tanpa token ditolak; dengan token dari halaman diterima.
buku = {"judul": "Pulang", "tahun": "2012"}
cetak(klien.kirim("/buku", form = buku).status)
buku["_csrf"] = pola.cari("name=\"_csrf\" value=\"([0-9a-f]+)\"", klien.ambil("/").badan).grup(1)
cetak(klien.kirim("/buku", form = buku).status, klien.ambil("/api/buku").badan)
```

```keluaran
/masuk 401
401
303
200 []
403
303 [{"id":1,"judul":"Pulang","tahun":2012,"dibaca":0}]
```

Untuk peramban, buat akun dengan `indk buat_akun.idk`, lalu
`indk jalankan.idk` seperti sebelumnya.

> Sesi disimpan di memori: semua pengguna harus masuk lagi setelah server
> dinyalakan ulang.

## Latihan

Pembatas percobaan memakai alamat dan nama. Buktikan bahwa setelah lima kali
gagal, percobaan keenam dibalas 429, walaupun sandinya benar.

<details>
<summary>Jawaban</summary>

```indonesiaku
impor aplikasi
impor akun
impor rak
impor uji_http

k = rak.buka()
klien = uji_http.klien(aplikasi.buat(k))
akun.simpan(k, "sari", "kucing makan ikan")

untuk i dalam rentang(5) {
    klien.kirim("/masuk", form = {"nama": "sari", "sandi": "tebakan"}).pastikan_status(401)
}
cetak(klien.kirim("/masuk", form = {"nama": "sari", "sandi": "kucing makan ikan"}).status)
```

```keluaran
429
```

</details>

## Referensi terkait

- [`web.hash_sandi`](../referensi/#web.hash_sandi),
  [`web.periksa_sandi`](../referensi/#web.periksa_sandi),
  [`web.PembatasPercobaan`](../referensi/#web.PembatasPercobaan)
- [`web.TokoSesi`](../referensi/#web.TokoSesi),
  [`web.set_kuki`](../referensi/#web.set_kuki),
  [`web.wajib_csrf`](../referensi/#web.wajib_csrf),
  [`web.token_csrf`](../referensi/#web.token_csrf)
- Hak akses berbeda per pengguna: [`web.wajib_peran`](../referensi/#web.wajib_peran)
