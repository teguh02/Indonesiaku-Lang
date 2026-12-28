<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Keputusan dan perulangan

## Tujuan

- Memilih jalan dengan `jika`, `jika_lain`, dan `selain`.
- Mengulang dengan `untuk` dan `selagi`, serta berhenti lebih awal.

## Memilih jalan

Isi blok ditulis di antara `{` dan `}`. Indentasi hanya untuk kerapian.

```indonesiaku coba
nilai = 78

jika nilai >= 85 {
    cetak("Sangat baik")
} jika_lain nilai >= 70 {
    cetak("Baik")
} selain {
    cetak("Perlu belajar lagi")
}

cuaca = "hujan"
bawa_payung = cuaca == "hujan" atau cuaca == "mendung"
cetak("Payung:", "bawa" jika bawa_payung selain "tinggal")
```

```keluaran
Baik
Payung: bawa
```

Gabungkan syarat dengan `dan`, `atau`, dan `tidak`. Syarat boleh dirangkai:
`70 <= nilai < 85`.

## Mengulang untuk setiap elemen

`rentang(1, 6)` menghasilkan 1 sampai 5; batas akhirnya tidak ikut.
`enumerasi` memberi pasangan nomor dan isi, dengan nomor mulai dari 0.

```indonesiaku coba
untuk n dalam rentang(1, 6) {
    cetak(n, "x 7 =", n * 7)
}

untuk pasangan dalam enumerasi(["Bandung", "Medan", "Ambon"]) {
    nomor, kota = pasangan
    cetak(nomor + 1, kota)
}
```

```keluaran
1 x 7 = 7
2 x 7 = 14
3 x 7 = 21
4 x 7 = 28
5 x 7 = 35
1 Bandung
2 Medan
3 Ambon
```

## Mengulang selama syarat terpenuhi

Pakai `selagi` bila banyaknya putaran belum diketahui. `lanjut` melompat ke
putaran berikutnya, `hentikan` keluar dari perulangan.

```indonesiaku coba
tabungan = 0
bulan = 0
selagi tabungan < 1_000_000 {
    bulan += 1
    jika bulan % 4 == 0 {
        lanjut                  # setiap bulan keempat libur menabung
    }
    tabungan += 150_000
}
cetak(f"Tercapai pada bulan ke-{bulan}: Rp{tabungan}")

untuk kata dalam ["apel", "jeruk", "stop", "mangga"] {
    jika kata == "stop" { hentikan }
    cetak(kata)
}
```

```keluaran
Tercapai pada bulan ke-9: Rp1050000
apel
jeruk
```

Pastikan sesuatu di dalam `selagi` akan membuat syaratnya salah. Kalau tidak,
program tidak pernah selesai; hentikan dengan Ctrl+C.

## Latihan

Cetak angka 1 sampai 15. Ganti kelipatan 3 dengan `Fizz`, kelipatan 5 dengan
`Buzz`, dan kelipatan keduanya dengan `FizzBuzz`.

<details>
<summary>Jawaban</summary>

Kelipatan keduanya harus diperiksa lebih dulu, karena hanya cabang pertama yang
cocok yang dijalankan.

```indonesiaku coba
untuk n dalam rentang(1, 16) {
    jika n % 15 == 0 {
        cetak("FizzBuzz")
    } jika_lain n % 3 == 0 {
        cetak("Fizz")
    } jika_lain n % 5 == 0 {
        cetak("Buzz")
    } selain {
        cetak(n)
    }
}
```

```keluaran
1
2
Fizz
4
Buzz
Fizz
7
8
Fizz
Buzz
11
Fizz
13
14
FizzBuzz
```

</details>

## Referensi terkait

- [`rentang`](../referensi/#rentang), [`enumerasi`](../referensi/#enumerasi)
- Bagian Percabangan dan Perulangan di
  [Panduan Sintaks](../docs.html#panduan/03_PANDUAN_SINTAKS.md)
