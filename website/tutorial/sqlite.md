<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Basis data SQLite

## Tujuan

- Membuat tabel, lalu menambah, mencari, dan mengubah baris.
- Mengirim nilai ke SQL dengan aman.
- Menjaga beberapa perubahan tetap utuh dengan transaksi.

Mulai pelajaran ini kita membangun satu aplikasi, **rak buku**, yang diteruskan
sampai pelajaran terakhir. Buat direktori `rak-buku` dan simpan semua berkasnya
di sana.

## Tabel pertama

SQLite sudah termasuk di Indonesiaku. Nama `":memory:"` berarti basis data
sementara di memori, cocok untuk mencoba. Setiap baris hasil berupa kamus.

```indonesiaku coba
impor db

k = db.sambung({"jenis": "sqlite", "berkas": ":memory:"})
k.eksekusi("CREATE TABLE buku (id INTEGER PRIMARY KEY, judul TEXT, tahun INTEGER)")
k.eksekusi("INSERT INTO buku (judul, tahun) VALUES (?, ?)", ["Pulang", 2012])
k.eksekusi("INSERT INTO buku (judul, tahun) VALUES (?, ?)", ["Bumi Manusia", 1980])

untuk b dalam k.ambil_semua("SELECT * FROM buku WHERE tahun > ? ORDER BY judul", [1970]) {
    cetak(b["id"], b["judul"], b["tahun"])
}
cetak(k.ambil_satu("SELECT * FROM buku WHERE id = ?", [99]))
k.tutup()
```

```keluaran
2 Bumi Manusia 1980
1 Pulang 2012
kosong
```

## Selalu pakai `?`

Jangan merangkai SQL dengan `+` atau f-string. Nilai dari pengguna bisa berubah
menjadi perintah:

```indonesiaku coba
impor db

k = db.sambung({"jenis": "sqlite", "berkas": ":memory:"})
k.eksekusi("CREATE TABLE buku (judul TEXT, rahasia INTEGER)")
k.eksekusi("INSERT INTO buku VALUES ('Pulang', 0), ('Buku harian', 1)")

ketikan = "x' OR rahasia = 1 --"
cetak("dirangkai:", k.ambil_semua(f"SELECT judul FROM buku WHERE judul = '{ketikan}'"))
cetak("parameter:", k.ambil_semua("SELECT judul FROM buku WHERE judul = ?", [ketikan]))
k.tutup()
```

```keluaran
dirangkai: [{"judul": "Buku harian"}]
parameter: []
```

Dengan `?`, nilai dikirim terpisah dari perintahnya, sehingga selalu dianggap
data.

## Modul `rak.idk`

Semua SQL aplikasi kita dikumpulkan di satu modul. Bagian lain cukup memanggil
fungsinya. Simpan sebagai `rak.idk`:

```indonesiaku berkas=rak.idk
impor db

fungsi buka(berkas = ":memory:") {
    k = db.sambung({"jenis": "sqlite", "berkas": berkas})
    k.eksekusi("""CREATE TABLE IF NOT EXISTS buku (
        id     INTEGER PRIMARY KEY,
        judul  TEXT NOT NULL,
        tahun  INTEGER NOT NULL,
        dibaca INTEGER NOT NULL DEFAULT 0
    )""")
    kembalikan k
}

fungsi tambah_buku(k, judul, tahun) {
    k.eksekusi("INSERT INTO buku (judul, tahun) VALUES (?, ?)", [judul, tahun])
    kembalikan k.id_terakhir()
}

fungsi semua_buku(k) {
    kembalikan k.ambil_semua("SELECT * FROM buku ORDER BY judul")
}

fungsi cari_buku(k, id) {
    kembalikan k.ambil_satu("SELECT * FROM buku WHERE id = ?", [id])
}

# benar bila ada baris yang berubah, salah bila id-nya tidak dikenal.
fungsi tandai_dibaca(k, id) {
    kembalikan k.eksekusi("UPDATE buku SET dibaca = 1 WHERE id = ?", [id]) > 0
}

fungsi hapus_buku(k, id) {
    kembalikan k.eksekusi("DELETE FROM buku WHERE id = ?", [id]) > 0
}
```

Coba dari `program.idk`:

```indonesiaku
impor rak

k = rak.buka()
id = rak.tambah_buku(k, "Laut Bercerita", 2017)
rak.tambah_buku(k, "Cantik Itu Luka", 2002)

cetak(rak.tandai_dibaca(k, id), rak.tandai_dibaca(k, 99))
untuk b dalam rak.semua_buku(k) {
    cetak("[x]" jika b["dibaca"] == 1 selain "[ ]", b["judul"])
}
k.tutup()
```

```keluaran
benar salah
[ ] Cantik Itu Luka
[x] Laut Bercerita
```

Ganti `rak.buka()` menjadi `rak.buka("rak.db")` untuk menyimpannya ke berkas.

## Transaksi

Bila beberapa perubahan harus berhasil semua atau batal semua, bungkus dengan
`mulai` dan `komit`, lalu `batal` saat ada galat:

```indonesiaku
impor rak

fungsi impor_buku(k, kiriman) {
    k.mulai()
    coba {
        untuk b dalam kiriman {
            rak.tambah_buku(k, b["judul"], b["tahun"])
        }
        k.komit()
        kembalikan benar
    } kecuali Galat sebagai e {
        k.batal()
        cetak("dibatalkan:", e.pesan)
        kembalikan salah
    }
}

k = rak.buka()
cetak(impor_buku(k, [{"judul": "Pulang", "tahun": 2012}, {"judul": "Tanpa tahun"}]))
cetak(panjang(rak.semua_buku(k)))
k.tutup()
```

```keluaran
dibatalkan: SQLite: NOT NULL constraint failed: buku.tahun
salah
0
```

Buku pertama sudah sempat ditambahkan, tetapi ikut dibatalkan.

## Latihan

Tulis kueri yang menghitung jumlah buku per dasawarsa, misalnya
`2010: 2`. Petunjuk: `tahun / 10 * 10` di SQL membulatkan ke bawah, dan
`GROUP BY` mengelompokkan.

<details>
<summary>Jawaban</summary>

```indonesiaku
impor rak

k = rak.buka()
untuk b dalam [["Pulang", 2012], ["Laut Bercerita", 2017], ["Cantik Itu Luka", 2002]] {
    rak.tambah_buku(k, b[0], b[1])
}

sql = """SELECT tahun / 10 * 10 AS dasawarsa, COUNT(*) AS banyak
         FROM buku GROUP BY dasawarsa ORDER BY dasawarsa"""
untuk baris dalam k.ambil_semua(sql) {
    cetak(f"{baris["dasawarsa"]}: {baris["banyak"]}")
}
k.tutup()
```

```keluaran
2000: 1
2010: 2
```

</details>

## Referensi terkait

- [`db.sambung`](../referensi/#db.sambung),
  [`db.KoneksiSqlite`](../referensi/#db.KoneksiSqlite)
- Mengubah tabel yang sudah berisi data:
  [`migrasi.naikkan_semua`](../referensi/#migrasi.naikkan_semua)
- MySQL dan PostgreSQL memakai `db.sambung` yang sama:
  [Pustaka Standar](../docs.html#panduan/07_PUSTAKA_STANDAR.md)
