<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# JSON

## Tujuan

- Mengubah nilai menjadi JSON dan sebaliknya.
- Menyimpan data program ke berkas.
- Memeriksa data dari luar sebelum dipakai.

## Dua arah

JSON adalah format teks yang dipahami hampir semua bahasa dan layanan web.

```indonesiaku coba
impor "pustaka/json.idk"

buku = {"judul": "Pulang", "tahun": 2012, "dibaca": benar, "catatan": kosong}
teks = json_teks(buku)
cetak(teks)

kembali = json_urai(teks)
cetak(kembali["judul"], kembali["dibaca"], kembali == buku)
```

```keluaran
{"judul":"Pulang","tahun":2012,"dibaca":true,"catatan":null}
Pulang benar benar
```

`benar`, `salah`, dan `kosong` menjadi `true`, `false`, dan `null`.

## Menyimpan ke berkas

```indonesiaku coba
impor "pustaka/json.idk"

NAMA = "rak.json"

fungsi muat() {
    jika tidak ada_berkas(NAMA) { kembalikan [] }
    kembalikan json_urai(baca_semua(NAMA))
}

fungsi simpan(rak) {
    tulis_semua(NAMA, json_teks(rak))
}

simpan([{"judul": "Pulang", "tahun": 2012}])

rak = muat()
tambah(rak, {"judul": "Laut Bercerita", "tahun": 2017})
simpan(rak)

cetak(baca_semua(NAMA))
```

```keluaran
[{"judul":"Pulang","tahun":2012},{"judul":"Laut Bercerita","tahun":2017}]
```

Cara ini cukup untuk data kecil milik satu program. Bila datanya banyak atau
ditulis beberapa program sekaligus, pakai basis data; itu pelajaran berikutnya.

## Data dari luar

JSON yang sah belum tentu berisi data yang benar. Periksa dua hal: teksnya bisa
diurai, dan isinya sesuai harapan. Modul `validasi` mengumpulkan semua kesalahan
sekaligus:

```indonesiaku coba
impor "pustaka/json.idk"
impor validasi

SKEMA = {
    "judul": {"wajib": benar, "panjang_maks": 100},
    "tahun": {"tipe": "bulat", "min": 1900, "maks": 2100}
}

fungsi terima(kiriman) {
    coba {
        data = json_urai(kiriman)
    } kecuali e {
        kembalikan "bukan JSON"
    }
    jika jenis(data) != "kamus" {
        kembalikan "harus berupa objek"
    }
    hasil = validasi.periksa(data, SKEMA)
    kembalikan hasil.nilai jika hasil.sah selain hasil.galat
}

cetak(terima("{\"judul\": \"Pulang\", \"tahun\": 2012, \"admin\": true}"))
cetak(terima("{\"tahun\": 1200}"))
cetak(terima("[1, 2]"))
cetak(terima("{judul"))
```

```keluaran
{"judul": "Pulang", "tahun": 2012}
{"judul": ["wajib diisi"], "tahun": ["minimal 1900"]}
harus berupa objek
bukan JSON
```

Perhatikan `admin` hilang dari hasil: hanya isian yang ada di skema yang lolos.

## Latihan

Diberikan JSON `[{"nama": "Ani", "nilai": 80}, {"nama": "Budi", "nilai": 65}]`,
hasilkan JSON baru yang hanya memuat nama siswa dengan nilai minimal 70.

<details>
<summary>Jawaban</summary>

```indonesiaku coba
impor "pustaka/json.idk"

masuk = """[{"nama": "Ani", "nilai": 80}, {"nama": "Budi", "nilai": 65}]"""
siswa = json_urai(masuk)
cetak(json_teks([s["nama"] untuk s dalam siswa jika s["nilai"] >= 70]))
```

```keluaran
["Ani"]
```

</details>

## Referensi terkait

- [`json_urai`](../referensi/#json_urai), [`json_teks`](../referensi/#json_teks)
- [`validasi.periksa`](../referensi/#validasi.periksa),
  [`validasi.Hasil`](../referensi/#validasi.Hasil)
