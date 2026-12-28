<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Koleksi

## Tujuan

- Menyimpan banyak nilai dalam daftar dan kamus.
- Menyaring, mengubah, dan mengurutkan isinya.
- Mengenal tupel dan himpunan.

## Daftar

Daftar berurutan dan bisa diubah. Posisi dihitung dari 0, dan `-1` berarti yang
terakhir.

```indonesiaku coba
belanja = ["beras", "telur", "gula"]
tambah(belanja, "teh")
belanja[1] = "telur ayam"
hapus_pada(belanja, 2)

cetak(belanja)
cetak(belanja[0], belanja[-1], panjang(belanja))
cetak(belanja[:2])
cetak("teh" dalam belanja)
```

```keluaran
["beras", "telur ayam", "teh"]
beras teh 3
["beras", "telur ayam"]
benar
```

## Kamus

Kamus memasangkan kunci dengan nilai. Membaca kunci yang tidak ada adalah galat;
`ambil` memberi nilai pengganti.

```indonesiaku coba
buku = {"judul": "Bumi Manusia", "tahun": 1980}
buku["penulis"] = "Pramoedya Ananta Toer"

cetak(buku["judul"], buku["tahun"])
cetak(ambil(buku, "penerbit", "tidak diketahui"))
untuk k dalam buku {
    cetak("-", k, "=", buku[k])
}
```

```keluaran
Bumi Manusia 1980
tidak diketahui
- judul = Bumi Manusia
- tahun = 1980
- penulis = Pramoedya Ananta Toer
```

> `{` di awal baris selalu membuka blok. Karena itu simpan kamus ke variabel atau
> kirimkan ke fungsi, jangan ditulis sendirian di satu baris.

## Mengolah isi

Bentuk `[hasil untuk x dalam urutan jika syarat]` membuat daftar baru tanpa
mengubah yang lama:

```indonesiaku coba
rak = [
    {"judul": "Laskar Pelangi", "tahun": 2005},
    {"judul": "Bumi Manusia", "tahun": 1980},
    {"judul": "Cantik Itu Luka", "tahun": 2002}
]

cetak([b["judul"] untuk b dalam rak jika b["tahun"] > 2000])
cetak(terurut([b["tahun"] untuk b dalam rak]))
cetak("tertua:", min([b["tahun"] untuk b dalam rak]))

impor fungsional
untuk b dalam fungsional.urutkan_dengan(rak, fungsi(b) { kembalikan b["judul"] }) {
    cetak(b["tahun"], b["judul"])
}
```

```keluaran
["Laskar Pelangi", "Cantik Itu Luka"]
[1980, 2002, 2005]
tertua: 1980
1980 Bumi Manusia
2002 Cantik Itu Luka
2005 Laskar Pelangi
```

## Tupel dan himpunan

Tupel seperti daftar yang tidak bisa diubah. Himpunan hanya menyimpan nilai unik.

```indonesiaku coba
titik = (3, 4)
x, y = titik
cetak(x + y)

pagi = himpunan(["Ani", "Budi", "Ani"])
sore = himpunan(["Budi", "Citra"])
cetak(panjang(pagi))
cetak("keduanya:", daftar(pagi & sore))
cetak("semua:", terurut(daftar(pagi | sore)))
```

```keluaran
7
2
keduanya: ["Budi"]
semua: ["Ani", "Budi", "Citra"]
```

| Kebutuhan | Pakai |
|---|---|
| Urutan yang berubah-ubah | daftar |
| Mencari berdasarkan nama atau id | kamus |
| Beberapa nilai yang selalu bersama | tupel |
| Nilai unik, irisan, gabungan | himpunan |

## Latihan

Hitung berapa kali setiap kata muncul dalam kalimat
`"satu dua satu tiga dua satu"`. Petunjuk: `teks_pisah` dari
`impor "pustaka/teks.idk"`.

<details>
<summary>Jawaban</summary>

```indonesiaku coba
impor "pustaka/teks.idk"

hitungan = {}
untuk kata dalam teks_pisah("satu dua satu tiga dua satu", " ") {
    hitungan[kata] = ambil(hitungan, kata, 0) + 1
}
cetak(hitungan)
```

```keluaran
{"satu": 3, "dua": 2, "tiga": 1}
```

Pustaka standar sudah menyediakannya sebagai `koleksi.Penghitung`.

</details>

## Referensi terkait

- [`daftar`](../referensi/#daftar), [`tambah`](../referensi/#tambah),
  [`hapus_pada`](../referensi/#hapus_pada), [`terurut`](../referensi/#terurut)
- [`kamus`](../referensi/#kamus), [`ambil`](../referensi/#ambil),
  [`himpunan`](../referensi/#himpunan), [`teks_pisah`](../referensi/#teks_pisah)
- [`koleksi.Penghitung`](../referensi/#koleksi.Penghitung),
  [`fungsional.urutkan_dengan`](../referensi/#fungsional.urutkan_dengan)
