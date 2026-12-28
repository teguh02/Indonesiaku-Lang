<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Fungsi

## Tujuan

- Membuat fungsi dengan parameter, nilai bawaan, dan nilai kembali.
- Memahami variabel mana yang terlihat di dalam fungsi.
- Mengirim fungsi sebagai nilai, dan memindahkannya ke modul sendiri.

## Membuat fungsi

```indonesiaku coba
fungsi harga_akhir(harga, diskon = 0, ongkir = 10_000) {
    kembalikan harga - harga * diskon // 100 + ongkir
}

cetak(harga_akhir(100_000))
cetak(harga_akhir(100_000, 20))
cetak(harga_akhir(100_000, ongkir = 0))
```

```keluaran
110000
90000
100000
```

Parameter yang punya nilai bawaan boleh dilewati, dan boleh diisi dengan namanya.
Fungsi tanpa `kembalikan` menghasilkan `kosong`.

## Variabel di dalam fungsi

Memberi nilai di dalam fungsi membuat variabel **lokal**. Variabel luar bernama
sama tidak ikut berubah:

```indonesiaku coba
total = 100

fungsi hitung() {
    total = 5
    kembalikan total
}

cetak(hitung(), total)
```

```keluaran
5 100
```

Lebih baik kirim nilai lewat parameter dan ambil hasilnya lewat `kembalikan`.
`global` tersedia bila memang harus mengubah variabel luar.

## Fungsi sebagai nilai

Fungsi bisa dikirim ke fungsi lain, juga tanpa nama. Fungsi yang dibuat di dalam
fungsi mengingat variabel di sekitarnya:

```indonesiaku coba
cetak(saring(fungsi(n) { kembalikan n % 2 == 0 }, rentang(1, 9)))

fungsi pembuat_nomor(awalan) {
    urutan = 0
    fungsi berikutnya() {
        nonlokal urutan
        urutan += 1
        kembalikan f"{awalan}-{urutan}"
    }
    kembalikan berikutnya
}

nota = pembuat_nomor("INV")
cetak(nota())
cetak(nota())
```

```keluaran
[2, 4, 6, 8]
INV-1
INV-2
```

Pola inilah yang nanti dipakai untuk mendaftarkan rute aplikasi web.

## Membagi ke modul

Satu berkas adalah satu modul. Simpan sebagai `toko.idk`:

```indonesiaku berkas=toko.idk
fungsi rupiah(angka) {
    hasil = ""
    sisa = ke_teks(angka)
    selagi panjang(sisa) > 3 {
        hasil = "." + sisa[-3:] + hasil
        sisa = sisa[:-3]
    }
    kembalikan "Rp" + sisa + hasil
}
```

Lalu di `program.idk`, di direktori yang sama:

```indonesiaku
impor toko
dari toko impor rupiah

cetak(toko.rupiah(1250000))
cetak(rupiah(900))
```

```keluaran
Rp1.250.000
Rp900
```

## Latihan

Tulis `rata_rata(angka)` yang mengembalikan rata-rata sebuah daftar, dan
`kosong` bila daftarnya kosong.

<details>
<summary>Jawaban</summary>

```indonesiaku coba
fungsi rata_rata(angka) {
    jika panjang(angka) == 0 {
        kembalikan kosong
    }
    kembalikan jumlah(angka) / panjang(angka)
}

cetak(rata_rata([80, 90, 70]))
cetak(rata_rata([]))
```

```keluaran
80.0
kosong
```

</details>

## Referensi terkait

- [`saring`](../referensi/#saring), [`peta`](../referensi/#peta),
  [`jumlah`](../referensi/#jumlah), [`panjang`](../referensi/#panjang)
- Lingkup variabel, closure, dan modul:
  [Panduan Sintaks](../docs.html#panduan/03_PANDUAN_SINTAKS.md)
