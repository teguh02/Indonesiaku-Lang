<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Menangani galat

## Tujuan

- Membaca pesan galat dan menemukan barisnya.
- Menangkap galat yang memang bisa ditangani.
- Menaikkan galat dengan jenis sendiri.

## Membaca pesan galat

Program ini sengaja salah:

```indonesiaku
harga = "15000"
cetak(harga + 500)
```

```galat
Operand '+' harus dua angka, dua teks, dua daftar, atau dua tupel.
[baris 2, kolom 15] dalam skrip
    cetak(harga + 500)
                  ^
```

Pesannya menyebut sebabnya, lalu baris dan tempatnya. Di sini `harga` adalah
teks; perbaikannya `ke_bulat(harga) + 500`.

## Menangkap galat

Kode di dalam `coba` berhenti di titik galat, lalu `kecuali` yang jenisnya cocok
dijalankan. `akhirnya` selalu dijalankan.

```indonesiaku coba
fungsi bagi_rata(total, orang) {
    coba {
        kembalikan total // ke_bulat(orang)
    } kecuali GalatBagiNol sebagai e {
        kembalikan "tidak ada orangnya"
    } kecuali GalatNilai sebagai e {
        kembalikan "bukan angka: " + e.pesan
    } akhirnya {
        cetak("diperiksa:", orang)
    }
}

cetak(bagi_rata(100, "4"))
cetak(bagi_rata(100, "0"))
cetak(bagi_rata(100, "empat"))
```

```keluaran
diperiksa: 4
25
diperiksa: 0
tidak ada orangnya
diperiksa: empat
bukan angka: ke_bulat() gagal: 'empat' bukan bilangan bulat
```

`sebagai e` menyimpan objek galatnya. Bentuk tanpa `sebagai` hanya boleh menjadi
klausa terakhir, jadi membiasakan diri menulisnya paling aman.

Tangkap hanya galat yang bisa Anda tangani. Menangkap semuanya lalu diam membuat
kesalahan lain ikut tersembunyi.

## Menaikkan galat sendiri

Buat kelas turunan `Galat`, supaya pemanggil bisa membedakannya:

```indonesiaku coba
kelas GalatStok < Galat {
    init(pesan) { diri.pesan = pesan }
}

fungsi ambil_stok(stok, nama, banyak) {
    tersedia = ambil(stok, nama, 0)
    jika banyak > tersedia {
        naikkan GalatStok(f"{nama}: diminta {banyak}, tersedia {tersedia}")
    }
    stok[nama] = tersedia - banyak
}

gudang = {"beras": 10}
ambil_stok(gudang, "beras", 4)
coba {
    ambil_stok(gudang, "beras", 7)
} kecuali GalatStok sebagai e {
    cetak("Ditolak.", e.pesan)
}
cetak(gudang)
```

```keluaran
Ditolak. beras: diminta 7, tersedia 6
{"beras": 6}
```

Pemeriksaan dilakukan sebelum `stok` diubah, jadi permintaan yang ditolak tidak
meninggalkan data setengah jadi.

## Latihan

Minta angka berulang kali sampai pengguna mengetik angka yang sah, lalu cetak
kuadratnya.

<details>
<summary>Jawaban</summary>

```indonesiaku coba
angka = kosong
selagi angka adalah kosong {
    coba {
        angka = ke_bulat(input("Angka: "))
    } kecuali GalatNilai sebagai e {
        cetak("Itu bukan bilangan bulat.")
    }
}
cetak(angka ** 2)
```

```masukan
dua belas
12
```

```keluaran
Angka: Itu bukan bilangan bulat.
Angka: 144
```

</details>

## Referensi terkait

- [`Galat`](../referensi/#Galat), [`GalatNilai`](../referensi/#GalatNilai),
  [`GalatBagiNol`](../referensi/#GalatBagiNol),
  [`GalatTipe`](../referensi/#GalatTipe)
- Bagian Penanganan Kesalahan di
  [Panduan Sintaks](../docs.html#panduan/03_PANDUAN_SINTAKS.md)
