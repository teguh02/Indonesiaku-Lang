<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Kelas

## Tujuan

- Menyatukan data dan perilakunya dalam satu kelas.
- Mewarisi kelas lain dan mengubah sebagian perilakunya.
- Membuat objek tampil rapi saat dicetak.

## Data dan perilaku

`init` dijalankan saat objek dibuat. `diri` adalah objek itu sendiri.

```indonesiaku coba
kelas Buku {
    init(judul, halaman) {
        diri.judul = judul
        diri.halaman = halaman
        diri.dibaca = 0
    }

    baca(banyak) {
        diri.dibaca = min(diri.dibaca + banyak, diri.halaman)
    }

    persen() {
        kembalikan diri.dibaca * 100 // diri.halaman
    }

    _teks_() {
        kembalikan f"{diri.judul} ({diri.persen()}%)"
    }
}

b = Buku("Laskar Pelangi", 500)
b.baca(120)
cetak(b)
b.baca(1000)
cetak(b, b.dibaca)
```

```keluaran
Laskar Pelangi (24%)
Laskar Pelangi (100%) 500
```

Metode tidak memakai kata `fungsi`. `_teks_` dipanggil ketika objek diubah
menjadi teks, misalnya oleh `cetak`.

> `diri.dibaca += banyak` belum didukung. Tulis
> `diri.dibaca = diri.dibaca + banyak`.

## Pewarisan

Kelas anak mendapat semua metode induknya. `super` memanggil versi induk:

```indonesiaku coba
kelas Buku {
    init(judul, harga) {
        diri.judul = judul
        diri.harga = harga
    }
    bayar() { kembalikan diri.harga }
    label() { kembalikan f"{diri.judul}: Rp{diri.bayar()}" }
}

kelas BukuBekas < Buku {
    init(judul, harga, kondisi) {
        super.init(judul, harga)
        diri.kondisi = kondisi
    }
    bayar() { kembalikan diri.harga // 2 }
    label() { kembalikan super.label() + f" ({diri.kondisi})" }
}

untuk b dalam [Buku("Bumi", 90_000), BukuBekas("Bulan", 90_000, "baik")] {
    cetak(b.label(), adalah_instansi(b, BukuBekas))
}
```

```keluaran
Bumi: Rp90000 salah
Bulan: Rp45000 (baik) benar
```

`label` milik `Buku` memanggil `diri.bayar()`, jadi versi `BukuBekas` yang dipakai
untuk buku bekas.

## Kapan memakai kelas

Kamus cukup untuk data yang hanya dibawa ke sana kemari. Pakai kelas bila ada
aturan yang harus selalu dijaga, seperti `dibaca` yang tidak boleh melebihi
jumlah halaman.

## Latihan

Buat kelas `Rekening` dengan `setor(jumlah)` dan `tarik(jumlah)`. `tarik`
mengembalikan `salah` dan tidak mengubah saldo bila uangnya tidak cukup.

<details>
<summary>Jawaban</summary>

```indonesiaku coba
kelas Rekening {
    init(pemilik) {
        diri.pemilik = pemilik
        diri.saldo = 0
    }
    setor(banyak) {
        diri.saldo = diri.saldo + banyak
    }
    tarik(banyak) {
        jika banyak > diri.saldo {
            kembalikan salah
        }
        diri.saldo = diri.saldo - banyak
        kembalikan benar
    }
}

r = Rekening("Sari")
r.setor(50_000)
cetak(r.tarik(80_000), r.saldo)
cetak(r.tarik(20_000), r.saldo)
```

```keluaran
salah 50000
benar 30000
```

Parameternya bernama `banyak`, bukan `jumlah`, supaya tidak menutupi fungsi
bawaan `jumlah`.

</details>

## Referensi terkait

- [`adalah_instansi`](../referensi/#adalah_instansi),
  [`punya_atribut`](../referensi/#punya_atribut)
- Properti, metode kelas, dan metode ajaib lain: bagian Kelas & OOP di
  [Panduan Sintaks](../docs.html#panduan/03_PANDUAN_SINTAKS.md)
