<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Program pertama

## Tujuan

- Menulis dan menjalankan berkas `.idk`.
- Menyimpan nilai di variabel dan menyisipkannya ke teks.
- Membaca masukan dan mengubahnya menjadi angka.

Belum memasang Indonesiaku? Ikuti [panduan instalasi](../docs.html#panduan/02_INSTALASI.md),
atau pakai tombol **coba di playground** pada contoh tanpa memasang apa pun.

## Menjalankan program

Simpan kode ini sebagai `program.idk`, lalu ketik `indk program.idk` di terminal,
di direktori yang sama:

```indonesiaku coba
# Baris yang diawali tanda pagar adalah komentar.
cetak("Halo, dunia!")
cetak("2 + 3 =", 2 + 3)
```

```keluaran
Halo, dunia!
2 + 3 = 5
```

`cetak` memisahkan nilainya dengan spasi dan mengakhirinya dengan baris baru.

## Variabel

Nama dibuat saat diberi nilai pertama kali. Teks berawalan `f` boleh memuat
nilai di dalam kurung kurawal:

```indonesiaku coba
judul = "Laskar Pelangi"
halaman = 529
harga = 89_000

cetak(f"{judul}: {halaman} halaman")
cetak(f"Beli dua: Rp{harga * 2}")
cetak(halaman / 2, halaman // 2)
```

```keluaran
Laskar Pelangi: 529 halaman
Beli dua: Rp178000
264.5 264
```

`/` selalu menghasilkan desimal, sedangkan `//` membuang pecahannya. Garis bawah
pada `89_000` hanya membantu mata.

## Membaca masukan

`input` selalu mengembalikan **teks**. Ubah dulu dengan `ke_bulat` sebelum
dihitung, karena `"20" + 1` adalah galat:

```indonesiaku coba
nama = input("Nama: ")
umur = ke_bulat(input("Umur: "))
cetak()
cetak(f"Halo {nama}, tahun depan umurmu {umur + 1}.")
```

```masukan
Sari
20
```

```keluaran
Nama: Umur: 
Halo Sari, tahun depan umurmu 21.
```

Di layar Anda, jawaban yang diketik ikut terlihat setelah `Nama:`. Kotak keluaran
di atas hanya memuat apa yang dicetak program.

## Latihan

Baca panjang dan lebar sebuah kamar (boleh pecahan, misalnya `3.5`), lalu cetak
luasnya dalam meter persegi. Petunjuk: `ke_desimal`.

<details>
<summary>Jawaban</summary>

```indonesiaku coba
p = ke_desimal(input("Panjang: "))
l = ke_desimal(input("Lebar: "))
cetak()
cetak(f"Luas: {p * l} m2")
```

```masukan
3.5
4
```

```keluaran
Panjang: Lebar: 
Luas: 14.0 m2
```

</details>

## Referensi terkait

- [`cetak`](../referensi/#cetak), [`input`](../referensi/#input),
  [`ke_bulat`](../referensi/#ke_bulat), [`ke_desimal`](../referensi/#ke_desimal)
- Aturan lengkap: [Panduan Sintaks](../docs.html#panduan/03_PANDUAN_SINTAKS.md)
