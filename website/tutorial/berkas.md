<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Berkas

## Tujuan

- Menulis, menambah, dan membaca berkas teks.
- Membaca berkas besar baris demi baris.
- Menangani berkas yang tidak ada.

## Menulis dan membaca sekaligus

```indonesiaku coba
tulis_semua("catatan.txt", "beli beras\n")
tambah_berkas("catatan.txt", "bayar listrik\n")

cetak(baca_semua("catatan.txt"), akhir = "")
cetak(ada_berkas("catatan.txt"), ada_berkas("lain.txt"))
```

```keluaran
beli beras
bayar listrik
benar salah
```

`tulis_semua` **menghapus isi lama**. Untuk menambah di akhir, pakai
`tambah_berkas`.

## Baris demi baris

`baca_semua` memuat seluruh berkas ke memori. Untuk berkas besar, buka dengan
`buka_berkas` lalu baca satu baris setiap kali. Mode `"t"` untuk menulis, `"b"`
untuk membaca. `baca_baris` mengembalikan `kosong` di akhir berkas.

```indonesiaku coba
tulis_semua("suhu.txt", "31\n29\n\n33\n")

berkas = buka_berkas("suhu.txt", "b")
banyak = 0
total = 0
coba {
    baris = baca_baris(berkas)
    selagi baris != kosong {
        jika baris != "" {
            banyak += 1
            total += ke_bulat(baris)
        }
        baris = baca_baris(berkas)
    }
} akhirnya {
    tutup(berkas)
}
cetak(f"{banyak} catatan, rata-rata {total / banyak}")
```

```keluaran
3 catatan, rata-rata 31.0
```

`akhirnya` memastikan berkas ditutup walaupun ada baris yang bukan angka.

## Berkas yang tidak ada

Memeriksa dengan `ada_berkas` lalu membuka tetap bisa gagal bila berkasnya
dihapus di antaranya. Langsung buka, dan tangani galatnya:

```indonesiaku coba
fungsi baca_pengaturan(nama) {
    coba {
        kembalikan baca_semua(nama)
    } kecuali GalatOS sebagai e {
        kembalikan "bahasa=id"
    }
}

cetak(baca_pengaturan("tidak-ada.ini"))
```

```keluaran
bahasa=id
```

## CSV

Jangan memotong CSV sendiri di setiap koma, karena isinya boleh memuat koma di
dalam tanda kutip. Modul `csv` sudah menanganinya:

```indonesiaku coba
impor csv

tulis_semua("buku.csv", "judul,tahun\n\"Bumi, Bulan\",2014\nPulang,2012\n")
untuk b dalam csv.urai_kamus(baca_semua("buku.csv")) {
    cetak(b["tahun"], b["judul"])
}
```

```keluaran
2014 Bumi, Bulan
2012 Pulang
```

## Latihan

Buat fungsi `catat(nama, pesan)` yang menambahkan satu baris bernomor ke sebuah
berkas. Nomornya melanjutkan jumlah baris yang sudah ada.

<details>
<summary>Jawaban</summary>

```indonesiaku coba
impor "pustaka/teks.idk"

fungsi catat(nama, pesan) {
    lama = baca_semua(nama) jika ada_berkas(nama) selain ""
    nomor = panjang(teks_pisah(lama, "\n"))
    tambah_berkas(nama, f"{nomor}. {pesan}\n")
}

tulis_semua("jurnal.txt", "")
catat("jurnal.txt", "mulai belajar")
catat("jurnal.txt", "membuat berkas")
cetak(baca_semua("jurnal.txt"), akhir = "")
```

```keluaran
1. mulai belajar
2. membuat berkas
```

Setiap baris diakhiri `\n`, jadi hasil pemisahan selalu satu lebih banyak dari
jumlah baris. Itulah nomor berikutnya.

</details>

## Referensi terkait

- [`baca_semua`](../referensi/#baca_semua), [`tulis_semua`](../referensi/#tulis_semua),
  [`tambah_berkas`](../referensi/#tambah_berkas),
  [`buka_berkas`](../referensi/#buka_berkas), [`baca_baris`](../referensi/#baca_baris),
  [`GalatOS`](../referensi/#GalatOS)
- [`csv.urai_kamus`](../referensi/#csv.urai_kamus)
- Menyalin, memindahkan, dan menjelajahi direktori:
  [`berkas.salin_berkas`](../referensi/#berkas.salin_berkas),
  [`berkas.jelajahi_direktori`](../referensi/#berkas.jelajahi_direktori)
