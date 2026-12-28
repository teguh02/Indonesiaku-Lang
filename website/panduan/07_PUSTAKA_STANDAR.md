<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# 📚 Referensi Pustaka Standar — Indonesiaku

Dokumen ini mendaftar semua **fungsi bawaan** (ditulis dalam C, selalu tersedia)
dan **pustaka standar** (ditulis dalam Indonesiaku, di folder `pustaka/`,
di-`impor` sesuai kebutuhan).

Mencari satu fungsi? Pakai [Referensi API](https://idk-lang.web.id/referensi/):
tiap builtin dan modul inti punya halaman sendiri dengan parameter, galat, dan
contoh. Halaman ini tetap memuat semua modul, termasuk yang belum ada di sana.

Kesalahan pada fungsi bawaan (argumen salah, berkas gagal dibuka, dll.) dapat
ditangkap dengan `coba/kecuali`, kecuali kesalahan internal seperti indeks di
luar jangkauan.

---

## 1. Fungsi Bawaan (Built-in)

### 1.1 Matematika

| Fungsi | Deskripsi |
|--------|-----------|
| `min(a, b, ...)` / `min(daftar)` | Nilai terkecil. Dua bentuk: beberapa argumen, **atau** satu urutan (daftar/rentang/teks) |
| `max(a, b, ...)` / `max(daftar)` | Nilai terbesar. Dua bentuk, sama seperti `min` |
| `abs(x)` | Nilai absolut |
| `akar(x)` | Akar kuadrat (x ≥ 0) |
| `pangkat(x, y)` | x pangkat y. `bulat ** bulat` (pangkat ≥ 0) tetap `bulat`, seperti operator `**` |
| `bulat(x)` | Pembulatan ke bilangan terdekat, **menjauhi nol** pada nilai ½ (`bulat(2.5) == 3`). Mengembalikan `bulat` |
| `bulatkan(x, digit=0)` | Pembulatan ke `digit` angka desimal dengan **banker's rounding** (`bulatkan(2.5) == 2`). Tanpa `digit` hasilnya `bulat`; dengan `digit` hasilnya `desimal` — baca peringatan di bawah |
| `lantai(x)` | Pembulatan ke bawah (floor). Mengembalikan `bulat`, seperti `math.floor` |
| `atap(x)` | Pembulatan ke atas (ceil). Mengembalikan `bulat`, seperti `math.ceil` |
| `bagi_sisa(a, b)` | Daftar `[hasil_bagi, sisa]` sekaligus, konsisten dengan `//` dan `%` |
| `biner(n)` | Teks representasi biner: `"0b1010"` |
| `oktal(n)` | Teks representasi oktal: `"0o12"` |
| `heksa(n)` | Teks representasi heksadesimal: `"0xff"` |
| `sin(x)`, `cos(x)`, `tan(x)` | Trigonometri, sudut dalam **radian** (seperti `math`). Hasil `desimal` |
| `asin(x)`, `acos(x)`, `atan(x)` | Kebalikan trigonometri → radian. `asin`/`acos` hanya menerima `[-1, 1]` (selain itu `GalatNilai`) |
| `atan2(y, x)` | Sudut titik `(x, y)` dalam radian, `-π..π` — kuadrannya benar, tidak seperti `atan(y / x)` |
| `radian(derajat)`, `derajat(radian)` | Konversi satuan sudut |
| `acak()` | Angka acak `[0, 1)` — **tidak untuk keamanan**, lihat catatan di bawah |
| `acak_bulat(min, maks)` | Bilangan bulat acak `[min, maks]` — **tidak untuk keamanan** |
| `acak_bita(n)` | Daftar `n` bita `0..255` dari sumber acak kriptografis sistem (`1 ≤ n ≤ 1048576`) |

#### `acak()` bukan untuk token, sesi, atau sandi

`acak()` dan `acak_bulat()` memakai generator cepat yang disemai dari **jam
sistem saat proses dimulai**. Barisannya bisa direproduksi: tiga proses `indk`
yang dijalankan pada detik yang sama mengembalikan angka yang sama persis.

```indonesiaku
cetak(acak_bulat(0, 999999999))   # proses 1 -> 440825032
cetak(acak_bulat(0, 999999999))   # proses 2 -> 440825032  (sama!)
```

Untuk aplikasi web itu berbahaya: penyerang tahu kira-kira kapan server
dinyalakan dari header `Date` di setiap respons, jadi ID sesi yang dibangun
dari `acak_bulat()` dapat ditebak dalam beberapa percobaan.

Pakai `acak_bita()` untuk apa pun yang tidak boleh tertebak — ID sesi, token
reset sandi, garam, nonce, kunci API:

```indonesiaku
variabel bita = acak_bita(16)      # 128 bit dari sumber acak sistem
variabel token = ""
untuk b dalam bita {
    token = token + heksa(b).ganti("0x", "")
}
```

Pembagian ini sengaja dibuat sama seperti `random` dan `secrets` di Python:
`acak()` tetap cepat dan dapat direproduksi untuk simulasi, `acak_bita()`
untuk keamanan. `acak_bita()` **tidak pernah diam-diam turun mutu** — bila
sumber acak sistem gagal dibaca, ia menaikkan galat.

`bulat`, `lantai`, `atap`, dan `bulatkan` tanpa `digit` selalu menghasilkan
`bulat`. Karena itu `nan` menaikkan `GalatNilai`, sedangkan `takhingga` atau
hasil di luar jangkauan int64 menaikkan `GalatLuapan`, seperti `math.floor`
di Python.

#### Trigonometri — radian, bukan derajat

```indonesiaku
cetak(sin(radian(30)))            # 0.49999999999999994 (desimal, bukan 0.5 persis)
cetak(bulatkan(cos(radian(60)), 10))   # 0.5
cetak(derajat(atan2(1, -1)))      # 135.0 -- kuadran II
coba {
    asin(2)
} kecuali GalatNilai sebagai e {
    cetak(e.pesan)                # asin(): argumen di luar domain [-1, 1]
}
```

`sin`/`cos`/`tan` menolak tak hingga dengan `GalatNilai`, sama seperti Python.

#### `min` / `max` — dua bentuk pemanggilan

```indonesiaku
cetak(min([5, 2, 9]))        # 2
cetak(max([5, 2, 9]))        # 9
cetak(max(5, 2, 9))          # 9
coba {
    cetak(max([]))
} kecuali e {
    cetak(e.pesan)           # max() dari urutan kosong
}
```

Bentuk lama `max(a, b, c)` tetap berlaku — tidak ada program lama yang rusak.
Bentuk baru menerima daftar, rentang, atau teks. Urutan **kosong** menimbulkan
galat, jadi periksa `panjang()` dulu bila daftarnya mungkin kosong.

#### ⚠️ `bulat` vs `bulatkan` — jangan tertukar!

Ini jebakan paling sering. Kedua fungsi membulatkan, tetapi **aturan pada nilai
tepat ½ berbeda**:

| x | `bulat(x)` (menjauhi nol) | `bulatkan(x)` (banker's rounding) |
|---|---|---|
| `0.5` | `1` | `0` |
| `1.5` | `2` | `2` |
| `2.5` | `3` | `2` |
| `3.5` | `4` | `4` |
| `-0.5` | `-1` | `0` |

```indonesiaku
cetak(bulat(0.5), bulat(1.5), bulat(2.5), bulat(3.5), bulat(-0.5))
# 1 2 3 4 -1

cetak(bulatkan(0.5), bulatkan(1.5), bulatkan(2.5), bulatkan(3.5), bulatkan(-0.5))
# 0 2 2 4 0
```

`bulatkan` memakai *banker's rounding* (pembulatan ke genap terdekat), persis
seperti `round()` di Python: nilai tepat ½ dibulatkan ke bilangan **genap**
terdekat, bukan selalu ke atas. Aturan ini sengaja dipakai di dunia keuangan
dan statistik karena tidak menggeser rata-rata ke atas saat banyak angka
dibulatkan.

**Pilih yang mana?**
- Butuh aturan sekolah ("½ dibulatkan ke atas")? Pakai **`bulat`**.
- Butuh hasil yang sama persis dengan Python, atau butuh argumen `digit`? Pakai **`bulatkan`**.

Hanya `bulatkan` yang menerima argumen kedua, yaitu jumlah angka di belakang
koma (boleh negatif untuk membulatkan ke puluhan/ratusan):

```indonesiaku
cetak(bulatkan(3.14159, 2))    # 3.14
cetak(bulatkan(1234.5678, -2)) # 1200.0  (ada 'digit' -> hasilnya desimal)
```

#### `bagi_sisa` — hasil bagi dan sisa sekaligus

```indonesiaku
hb = bagi_sisa(17, 5)
cetak(hb)                     # [3, 2]
cetak(hb[0], hb[1])           # 3 2
cetak(17 // 5, 17 % 5)        # 3 2  -- hasil yang sama
cetak(bagi_sisa(-7, 2))       # [-4, 1]
coba {
    bagi_sisa(5, 0)
} kecuali e {
    cetak(e.pesan)            # Pembagian dengan nol.
}
```

Hasilnya selalu konsisten dengan operator `//` (pembagian bulat ke bawah) dan
`%`, termasuk untuk bilangan negatif. Pembagi `0` menimbulkan galat.

#### `biner`, `oktal`, `heksa` — angka ke teks berbasis lain

```indonesiaku
cetak(biner(10))      # 0b1010
cetak(oktal(10))      # 0o12
cetak(heksa(255))     # 0xff
cetak(biner(-255))    # -0b11111111
coba {
    biner(1.5)
} kecuali e {
    cetak(e.pesan)    # biner() memerlukan bilangan bulat
}
```

Ketiganya mengembalikan **teks** (bukan angka) lengkap dengan awalan `0b`,
`0o`, atau `0x`; tanda minus diletakkan di depan awalan. Argumen harus
bilangan bulat — pecahan menimbulkan `GalatTipe`. `bulat` sampai 64 bit
dikonversi dengan tepat; hanya `desimal` di luar jangkauan int64 yang
menimbulkan `GalatNilai`.

### 1.2 String / Teks

| Fungsi | Deskripsi |
|--------|-----------|
| `panjang(x)` | Panjang teks (karakter), list, kamus, atau rentang. Mengembalikan `bulat` |
| `panjang_byte(teks)` | Panjang teks dalam **byte**, bukan karakter. Mengembalikan `bulat` |
| `rentang([awal,] akhir[, langkah])` | Deret bilangan bulat malas: `rentang(5)` → 0, 1, 2, 3, 4. Dipakai di `untuk`, bisa `panjang()`, `r[i]`, `x dalam r` |
| `huruf_besar(s)` | Ubah ke huruf kapital |
| `huruf_kecil(s)` | Ubah ke huruf kecil |
| `ganti(teks, cari, ganti)` | Ganti semua kemunculan substring |
| `karakter(teks, i)` | Karakter (string 1 huruf) pada indeks `i` |
| `potong(teks, mulai, jumlah)` | Substring mulai dari `mulai` sepanjang `jumlah` |
| `ord(karakter)` | Kode Unicode dari karakter sebagai `bulat` (`ord("é") == 233`) |
| `chr(kode)` | Karakter dari kode Unicode 0–1114111 (`chr(233) == "é"`) |

Panjang, indeks, `karakter`, dan `potong` menghitung **karakter**, bukan byte,
sehingga teks beraksen dan emoji aman: `panjang("héllo") == 5`,
`"café"[3] == "é"`.

Bila yang dibutuhkan adalah jumlah **byte** — misalnya mengisi `Content-Length`
sebuah respons HTTP atau menghitung data yang akan dikirim lewat soket — pakai
`panjang_byte()`:

```indonesiaku
cetak(panjang("héllo"))         # 5 karakter
cetak(panjang_byte("héllo"))    # 6 byte: "é" memakan 2 byte
```

Pembedaan ini penting untuk data biner. Teks di Indonesiaku menyimpan byte apa
adanya, jadi `baca_semua()` sebuah berkas PNG menghasilkan teks yang utuh,
tetapi jumlah karakternya lebih kecil daripada ukuran berkasnya. Menghitung
ulang lebar UTF-8 per karakter **tidak** menghasilkan ukuran yang benar untuk
isi seperti itu — `panjang_byte()` mengembalikan ukuran byte yang sebenarnya.

Pengindeksan string juga tersedia: `teks[i]` mengembalikan karakter ke-`i`
(string bersifat immutable — tidak dapat diubah lewat indeks).

### 1.3 List

| Fungsi | Deskripsi |
|--------|-----------|
| `tambah(list, nilai)` | Tambah elemen ke akhir list |
| `hapus(list)` | Hapus & kembalikan elemen terakhir |
| `hapus_pada(list, i)` | Hapus & kembalikan elemen pada indeks `i` (geser sisanya) |
| `sisip(list, i, nilai)` | Sisipkan `nilai` pada indeks `i` |
| `panjang(list)` | Jumlah elemen |
| `jumlah(d, awal=0)` | Total semua elemen angka, dimulai dari `awal`. Semua `bulat` → hasil `bulat`; satu `desimal` → hasil `desimal` |
| `semua(d)` | `benar` jika **semua** elemen bernilai benar |
| `ada_yang(d)` | `benar` jika **ada minimal satu** elemen bernilai benar |
| `terurut(d, menurun=salah)` | **Daftar baru** yang terurut; argumen aslinya tidak berubah. Objek dengan `_kurang_dari_` ikut diterima |
| `terbalik(d)` | **Daftar baru** dengan urutan dibalik |
| `pasangkan(a, b, ...)` | Gabungkan beberapa urutan jadi daftar pasangan (zip) |
| `peta(f, d)` | Daftar hasil penerapan fungsi `f` ke tiap elemen (map) |
| `saring(f, d)` | Daftar elemen yang membuat `f` bernilai benar (filter) |

Literal: `[1, 2, 3]`. Indeks baca/tulis: `list[i]`, `list[i] = x`.

> Kedelapan fungsi baru di atas (`jumlah`, `semua`, `ada_yang`, `terurut`,
> `terbalik`, `pasangkan`, `peta`, `saring`) tidak hanya menerima daftar —
> **rentang** dan **teks** juga boleh, karena ketiganya sama-sama urutan.
> Semuanya mengembalikan **daftar baru** dan tidak pernah mengubah argumennya.

#### `jumlah` — menjumlahkan isi urutan

```indonesiaku
cetak(jumlah([1, 2, 3, 4]))     # 10
cetak(jumlah([]))               # 0
cetak(jumlah([1, 2], 10))       # 13
cetak(jumlah(rentang(1, 101)))  # 5050
coba {
    jumlah([1, "dua"])
} kecuali e {
    cetak(e.pesan)              # jumlah() hanya menerima angka
}
```

Urutan kosong menghasilkan `0` (bukan galat). Argumen kedua `awal` adalah nilai
awal penjumlahan, berguna untuk menambahkan ke total yang sudah ada. Semua
elemen harus angka — elemen lain menimbulkan `GalatTipe`.

#### `semua` dan `ada_yang` — memeriksa syarat sekaligus

```indonesiaku
cetak(semua([benar, benar]))    # benar
cetak(semua([1, 0, 3]))         # salah
cetak(semua([]))                # benar
cetak(ada_yang([salah, benar])) # benar
cetak(ada_yang([]))             # salah
```

Keduanya memakai aturan *truthiness* Indonesiaku (lihat `ke_logika`), jadi `0`
dan `""` dianggap salah. Perhatikan dua kasus kosong yang terasa aneh tetapi
memang benar secara logika (dan sama dengan Python): `semua([])` adalah
`benar` ("tidak ada elemen yang melanggar"), sedangkan `ada_yang([])` adalah
`salah` ("tidak ada satu pun elemen yang memenuhi").

#### `terurut` dan `terbalik` — selalu daftar baru

```indonesiaku
d = [3, 1, 2]
cetak(terurut(d))               # [1, 2, 3]
cetak(terurut(d, benar))        # [3, 2, 1]
cetak(d)                        # [3, 1, 2]  -- argumen asli tetap utuh
cetak(terurut(["pisang", "apel"]))  # ["apel", "pisang"]
cetak(terbalik([1, 2, 3]))      # [3, 2, 1]
cetak(terbalik("halo"))         # ["o", "l", "a", "h"]
coba {
    terurut([1, "dua"])
} kecuali e {
    cetak(e.pesan)              # terurut() tidak dapat membandingkan angka dengan teks
}
```

`terurut`, `min`, dan `max` juga menerima **objek** yang punya metode
`_kurang_dari_` — pengurutannya stabil:

```indonesiaku
kelas Siswa {
    init(nama, nilai) {
        diri.nama = nama
        diri.nilai = nilai
    }
    _kurang_dari_(lain) { kembalikan diri.nilai < lain.nilai }
    _teks_() { kembalikan f"{diri.nama}({diri.nilai})" }
}

siswa = [Siswa("Budi", 80), Siswa("Ani", 92)]
cetak(min(siswa))            # Budi(80)
cetak(max(siswa))            # Ani(92)
cetak(terurut(siswa)[0])     # Budi(80)
```

Argumen kedua `terurut` adalah `menurun`: isi `benar` untuk urutan dari besar
ke kecil. Kirim secara **posisional** (`terurut(d, benar)`) — fungsi bawaan
belum menerima argumen bernama, jadi `terurut(d, menurun=benar)` ditolak.
Isi daftar harus **seragam** — campuran angka dan teks tidak bisa
dibandingkan dan menimbulkan `GalatTipe`. Perhatikan bahwa `terbalik("halo")`
mengembalikan daftar karakter, bukan teks; gunakan `teks_balik` dari
`pustaka/teks.idk` bila Anda butuh teks.

#### `pasangkan` — menyandingkan beberapa urutan (zip)

```indonesiaku
cetak(pasangkan([1, 2, 3], ["a", "b"]))
# [[1, "a"], [2, "b"]]
cetak(pasangkan([1, 2], ["a", "b"], [benar, salah]))
# [[1, "a", benar], [2, "b", salah]]

untuk p dalam pasangkan(["Ani", "Budi"], [80, 95]) {
    cetak(p[0], "mendapat nilai", p[1])
}
# Ani mendapat nilai 80
# Budi mendapat nilai 95
```

Panjang hasilnya mengikuti argumen **terpendek** — kelebihan elemen dibuang
tanpa peringatan (lihat contoh pertama: `3` tidak muncul karena daftar kedua
hanya berisi dua elemen).

#### `peta` dan `saring` — mengolah tiap elemen

```indonesiaku
fungsi kuadrat(x) { kembalikan x * x }
fungsi ganjil(x) { kembalikan x % 2 == 1 }

cetak(peta(kuadrat, [1, 2, 3, 4]))   # [1, 4, 9, 16]
cetak(saring(ganjil, rentang(10)))   # [1, 3, 5, 7, 9]
cetak(jumlah(peta(kuadrat, saring(ganjil, rentang(10)))))  # 165
```

Perhatikan urutan argumen: **fungsi dulu, baru urutan** (kebalikan dari
`daftar_peta`/`daftar_saring` di `pustaka/daftar.idk`). Keduanya langsung
mengembalikan daftar jadi (*eager*, bukan malas seperti `rentang`), sehingga
hasilnya bisa langsung di-`panjang()`, diindeks, atau dirangkai seperti pada
baris terakhir.

### 1.3b Tupel

| Fungsi | Deskripsi |
|--------|-----------|
| `tupel()` | Tupel kosong `()` |
| `tupel(urutan)` | Tupel baru dari daftar, tupel, teks (per karakter), rentang, atau kamus (kuncinya) |

Metode yang tersedia pada tupel hanya yang **tidak mengubah**: `panjang`,
`terurut`, `terbalik`, `jumlah`, `semua`, `ada_yang`, `enumerasi`. Fungsi yang
mengubah daftar (`tambah`, `hapus`, `hapus_pada`, `sisip`) menolak tupel
dengan `GalatTipe`.

### 1.3c Himpunan

| Fungsi | Deskripsi |
|--------|-----------|
| `himpunan()` | Himpunan kosong |
| `himpunan(urutan)` | Himpunan baru dari daftar, tupel, himpunan, teks (per karakter), rentang, atau kamus (kuncinya); duplikat dibuang |
| `tambah(s, x)` / `s.tambah(x)` | Tambah anggota (tanpa galat bila sudah ada) |
| `s.hapus(x)` | Buang anggota; `GalatKunci` bila tidak ada |

Metode lain: `panjang`, `terurut`, `jumlah`, `semua`, `ada_yang`. Operator
`| & - ^` membuat himpunan baru. Anggota harus dapat di-hash (seperti kunci
kamus); himpunan biasa **tidak** dapat di-hash — gunakan `himpunan_beku`.

### 1.3d Himpunan Beku

| Fungsi | Deskripsi |
|--------|-----------|
| `himpunan_beku()` | Himpunan beku kosong |
| `himpunan_beku(urutan)` | Himpunan beku dari daftar, tupel, himpunan, teks, rentang, atau kamus (kuncinya) |

`himpunan_beku` adalah himpunan yang tidak dapat diubah, dan karena itu
**dapat di-hash**: ia boleh menjadi kunci kamus atau anggota himpunan lain.

```indonesiaku
variabel beku = himpunan_beku([3, 1, 2])
cetak(beku)                               # himpunan_beku([3, 1, 2])
cetak(jenis(beku))                        # himpunan_beku

variabel peta = {himpunan_beku([1, 2]): "pasangan"}
cetak(peta[himpunan_beku([2, 1])])        # pasangan
```

Isi yang sama berarti sama, beku atau tidak:

```indonesiaku
cetak(himpunan([1, 2]) == himpunan_beku([1, 2]))   # benar
```

Operator `| & - ^` bekerja untuk keduanya. Hasilnya beku hanya bila **kedua**
operand beku:

```indonesiaku
variabel beku = himpunan_beku([1, 2])
cetak(jenis(beku | himpunan_beku([3])))   # himpunan_beku
cetak(jenis(beku | himpunan([3])))        # himpunan
```

`tambah` dan `hapus` menolak himpunan beku dengan `GalatTipe`.

### 1.3e Iterator

| Fungsi | Deskripsi |
|--------|-----------|
| `iter(urutan)` | Iterator atas daftar, tupel, himpunan, teks, rentang, atau kamus (kuncinya) |
| `lanjutkan(it)` | Elemen berikutnya; `HentiIterasi` bila sudah habis |
| `lanjutkan(it, bawaan)` | Elemen berikutnya, atau `bawaan` bila sudah habis |

Dinamai `lanjutkan` karena `lanjut` sudah menjadi kata kunci perulangan.

```indonesiaku
variabel it = iter([10, 20])
cetak(lanjutkan(it))          # 10
cetak(lanjutkan(it))          # 20
cetak(lanjutkan(it, "habis")) # habis
```

Tanpa nilai bawaan, iterator yang habis menaikkan `HentiIterasi`:

```indonesiaku
coba {
    lanjutkan(iter([]))
} kecuali HentiIterasi sebagai e {
    cetak("tertangkap:", e.pesan)   # tertangkap: Iterator sudah habis.
}
```

Untuk perulangan biasa, `untuk ... dalam` lebih ringkas; `iter` berguna saat
posisi iterasi perlu disimpan atau dilanjutkan belakangan.

### 1.4 Kamus (Dictionary)

| Fungsi | Deskripsi |
|--------|-----------|
| `kamus()` | Buat kamus kosong |
| `punya(kamus, kunci)` | Apakah kunci ada → boolean. Kunci boleh nilai apa pun yang hashable |
| `ambil(kamus, kunci[, bawaan])` | Nilai kunci, atau `bawaan` bila kunci tidak ada. Tanpa `bawaan` → `kosong` |
| `kunci(kamus)` | List semua kunci, urutan penyisipan |
| `hapus_kunci(kamus, kunci)` | Hapus pasangan kunci-nilai |
| `enumerasi(urutan, awal=0)` | List pasangan `[indeks, nilai]` untuk list, teks, rentang, atau kamus |

Akses: `k[kunci]`, `k[kunci] = nilai`. Kunci boleh teks, angka (`bulat`/
`desimal`), `benar`/`salah`, atau `kosong`; `1` dan `1.0` adalah kunci yang
sama. Daftar/kamus/rentang tidak bisa menjadi kunci (`GalatTipe`).

#### `ambil` — membaca dengan nilai bawaan

`k[kunci]` memberi `kosong` untuk kunci yang tidak ada, sehingga "tidak ada"
dan "ada tapi bernilai `kosong`" tidak bisa dibedakan. `ambil()` memberi nilai
bawaan yang jelas:

```indonesiaku
variabel d = {"a": 1, "nol": 0, "kosongan": kosong}

cetak(ambil(d, "a"))             # 1
cetak(ambil(d, "zz"))            # kosong
cetak(ambil(d, "zz", 99))        # 99
cetak(ambil(d, "nol", 99))       # 0  -- nilai falsy tetap dipakai
cetak(ambil(d, "kosongan", 99))  # kosong  -- kuncinya ADA

cetak(d.ambil("zz", "bawaan"))   # bawaan  -- juga sebagai metode
```

Yang menentukan adalah **keberadaan kunci**, bukan kebenaran nilainya: kunci
yang ada tetapi bernilai `kosong` mengembalikan `kosong`, bukan `bawaan`.
Gunakan `punya()` bila yang dibutuhkan hanya pemeriksaan keberadaan. `ambil()`
tidak pernah mengubah kamus.

### 1.5 Konversi & Format

| Fungsi | Deskripsi |
|--------|-----------|
| `ke_angka(teks)` | String → angka (gagal dapat ditangkap) |
| `ke_teks(nilai)` | Nilai apa pun → string; objek memakai `_teks_` bila ada (lihat *Metode ajaib*) |
| `ke_bulat(x)` | Angka/teks/boolean → `bulat`, **memotong ke arah nol** |
| `ke_desimal(x)` | Angka/teks/logika → `desimal`, selalu berkoma |
| `ke_logika(x)` | Nilai apa pun → `benar`/`salah` menurut aturan *truthiness* |
| `daftar([urutan])` | Daftar baru dari daftar, tupel, himpunan, teks, rentang, atau kamus (kuncinya) |
| `hash(x)` | Nilai hash (bulat); `GalatTipe` bila tidak dapat di-hash |
| `turunan_dari(kelas, induk)` | `benar` bila `kelas` turunan `induk` (kelas adalah turunan dirinya sendiri) |
| `repr(x)` | Representasi untuk **debug**: teks ditampilkan **dengan tanda kutip**; objek memakai `_repr_` bila ada |
| `format(pola, ...)` | Ganti setiap `{}` di pola dengan argumen |
| `jenis(x)` | Nama tipe: `"angka"`, `"teks"`, `"logika"`, `"kosong"`, `"daftar"`, `"tupel"`, `"himpunan"`, `"himpunan_beku"`, `"iterator"`, `"kamus"`, `"objek"`, `"kelas"`, `"berkas"`, `"modul"`, `"fungsi"`, `"rentang"` |

#### `ke_desimal` — memaksa desimal

Sejak `bulat` dan `desimal` dipisah (K2), `ke_angka("3")` memberi **bulat**.
Pakai `ke_desimal` bila hasilnya harus desimal:

```indonesiaku
cetak(ke_angka("3"))      # 3
cetak(ke_desimal("3"))    # 3.0
cetak(ke_desimal(3))      # 3.0
cetak(ke_desimal(benar))  # 1.0
```

#### `daftar` — selalu salinan baru

```indonesiaku
cetak(daftar("abc"))              # ["a", "b", "c"]
cetak(daftar(rentang(3)))         # [0, 1, 2]
cetak(daftar({"a": 1, "b": 2}))   # ["a", "b"]

variabel asal = [1, 2]
variabel salinan = daftar(asal)
salinan.tambah(3)
cetak(asal, salinan)              # [1, 2] [1, 2, 3]
```

#### `ke_bulat` — memotong, bukan membulatkan

```indonesiaku
cetak(ke_bulat(3.9))     # 3
cetak(ke_bulat(-3.9))    # -3  <- memotong ke arah nol
cetak(lantai(-3.9))      # -4  <- bandingkan: floor ke bawah
cetak(ke_bulat("12"))    # 12
cetak(ke_bulat(benar))   # 1
coba {
    ke_bulat("dua belas")
} kecuali e {
    cetak(e.pesan)       # ke_bulat() gagal: 'dua belas' bukan bilangan bulat
}
```

Hati-hati pada bilangan negatif: `ke_bulat` membuang bagian desimal (menuju
nol), sedangkan `lantai` selalu turun. Untuk angka positif keduanya sama.
Teks yang tidak bisa dibaca sebagai bilangan bulat menimbulkan `GalatNilai`
yang bisa ditangkap `coba/kecuali`.

#### `ke_logika` — aturan benar/salah yang dipakai seluruh bahasa

```indonesiaku
cetak(ke_logika(0), ke_logika(""), ke_logika([]), ke_logika(kosong))
# salah salah salah salah
cetak(ke_logika(5), ke_logika("hai"), ke_logika([0]))
# benar benar benar
```

Yang dianggap **salah**: `salah`, `kosong`, angka `0`, teks kosong `""`, serta
daftar, kamus, dan rentang yang kosong. Semua nilai lain `benar` — termasuk
`[0]`, karena daftarnya sendiri tidak kosong. Aturan ini sama dengan yang
dipakai `jika`, `selama`, `semua`, dan `ada_yang`.

#### `repr` — teks dengan tanda kutip untuk debug

```indonesiaku
cetak(ke_teks("halo"))   # halo
cetak(repr("halo"))      # "halo"
cetak(repr(5))           # 5
cetak(repr(benar), repr(kosong))   # benar kosong
cetak(repr([1, "a"]))    # [1, "a"]
```

Pakai `ke_teks` untuk ditampilkan ke pengguna, dan `repr` saat men-*debug* —
tanda kutip membuat Anda bisa membedakan angka `5` dari teks `"5"`, dan
melihat spasi tersembunyi di ujung teks.


### 1.6 Berkas (File I/O)

Semua kesalahan dapat ditangkap `coba/kecuali`.

Di Windows, jalur yang lebih panjang dari 260 karakter didukung oleh fungsi
berkas dan direktori di bawah ini, juga saat menjalankan skrip dan `impor`.
Setelan registri `LongPathsEnabled` tidak diperlukan.

| Fungsi | Deskripsi |
|--------|-----------|
| `buka_berkas(path, mode)` | Buka berkas → handle. Mode: `"b"` baca, `"t"` tulis, `"s"` sambung |
| `tutup(berkas)` | Tutup handle |
| `baca(berkas)` | Baca seluruh sisa isi → string |
| `baca_baris(berkas)` | Baca satu baris → string, atau `kosong` di akhir |
| `tulis(berkas, teks)` | Tulis ke handle → jumlah byte |
| `baca_semua(path)` | Baca seluruh berkas dari path → string |
| `tulis_semua(path, teks)` | Tulis (timpa) ke path |
| `tambah_berkas(path, teks)` | Tambahkan ke akhir berkas |
| `ada_berkas(path)` | Apakah ada berkas (bukan direktori) di path → boolean. Berkas yang sedang dikunci program lain tetap `benar`. Untuk berkas **atau** direktori, pakai `jalur.ada(path)` |
| `hapus_berkas(path)` | Hapus berkas |

Fungsi di atas untuk teks. Untuk data biner, berkas besar, pindah posisi, atau
baris dengan batas panjang, pakai modul `aliran` (§2.43).

### 1.7 Waktu & Tanggal

| Fungsi | Deskripsi |
|--------|-----------|
| `waktu()` | Detik sejak epoch (Unix time) |
| `tanggal()` | Kamus `{tahun, bulan, hari, jam, menit, detik, hari_minggu, hari_tahun}` |
| `format_tanggal(pola)` | Format waktu sekarang dengan pola `strftime` |
| `jam()` | Waktu CPU yang dipakai proses (detik), bukan waktu dinding: tidak bertambah selama `henti()`. Untuk mengukur waktu dinding pakai `waktu()` |
| `henti(detik)` | Jeda eksekusi. Di dalam tugas [`asinkron`](#247-pustakaasinkronidk--tugas-serentak-dalam-satu-utas) hanya tugas itu yang berhenti |

Untuk mengurai/menulis ISO 8601, offset UTC dan aritmetika tanggal, pakai
modul `tanggal_waktu` (§2.31).

### 1.8 Lain-lain

| Fungsi / Variabel | Deskripsi |
|-------------------|-----------|
| `cetak(...)` | Cetak nilai ke output |
| `input(prompt)` | Baca satu baris dari stdin |
| `adalah_instansi(objek, kelas)` | Apakah `objek` instansi `kelas` (termasuk lewat pewarisan) → boolean |
| `bisa_dipanggil(x)` | Apakah `x` bisa dipanggil seperti fungsi → boolean |
| `id(x)` | Identitas objek berupa angka, konsisten dengan operator `adalah` |
| `argumen` | Variabel global: list argumen baris perintah |

#### `adalah_instansi` dan `bisa_dipanggil` — memeriksa tipe dengan aman

```indonesiaku
kelas Hewan {
    init(nama) { diri.nama = nama }
}
kelas Anjing < Hewan {
    init(nama) { super.init(nama) }
}
a = Anjing("Rex")
cetak(adalah_instansi(a, Anjing))   # benar
cetak(adalah_instansi(a, Hewan))    # benar  <- lewat pewarisan
cetak(adalah_instansi(5, Hewan))    # salah

fungsi sapa(n) { kembalikan "Halo " + n }
cetak(bisa_dipanggil(sapa))         # benar
cetak(bisa_dipanggil(Anjing))       # benar  <- kelas dipanggil untuk membuat objek
cetak(bisa_dipanggil(5))            # salah
```

`adalah_instansi` ikut memperhitungkan **pewarisan**, jadi lebih tepat daripada
membandingkan `jenis(x)` yang hanya mengembalikan `"objek"` untuk semua
instansi. `bisa_dipanggil` berguna sebelum memanggil nilai yang Anda terima
sebagai parameter, misalnya di `peta`/`saring`.

#### `id` — identitas objek

```indonesiaku
a = [1, 2]
b = a
c = [1, 2]
cetak(id(a) == id(b))   # benar  <- a dan b objek yang sama
cetak(id(a) == id(c))   # salah  <- isinya sama, objeknya beda
cetak(a adalah b)       # benar
cetak(a adalah c)       # salah
```

`id(x) == id(y)` selalu memberi jawaban yang sama dengan `x adalah y`. Pakai
`id` saat Anda ingin **mencatat atau mencetak** identitas (misalnya untuk
men-*debug* daftar yang tidak sengaja dibagi-pakai); pakai `adalah` saat cukup
membandingkan. Nilainya tidak punya arti di luar jalannya program — jangan
disimpan ke berkas.


### 1.9 Soket TCP

Server mendengarkan di `127.0.0.1` saja (localhost). Semua kesalahan dapat
ditangkap `coba/kecuali`. Untuk server **dan klien** HTTP, gunakan
`pustaka/http.idk`.

| Fungsi | Deskripsi |
|--------|-----------|
| `soket_dengar(port [, alamat [, antrean]])` | Buat soket server. `alamat` bawaan `"127.0.0.1"`; `"0.0.0.0"` untuk semua antarmuka (wajib di dalam container). Hanya dua nilai itu yang diterima. `antrean` (bawaan 16) adalah jumlah koneksi yang boleh menunggu `soket_terima()`; OS bisa memotongnya. Satu port hanya untuk satu server: `soket_dengar` kedua pada port yang sedang dipakai gagal, di semua OS |
| `soket_terima(server)` | Blocking (di dalam tugas `asinkron`: hanya menunda tugas itu): terima koneksi → soket klien |
| `soket_baca(klien)` | Baca data yang diterima (satu recv) → string |
| `soket_tulis(klien, teks)` | Kirim teks → jumlah byte |
| `soket_tulis(klien, daftar_bita)` | Kirim byte mentah (daftar bulat 0..255) → jumlah byte. Dipakai protokol biner: `chr(255)` di dalam teks ter-enkode UTF-8 jadi **dua** byte di kawat |
| `soket_baca_bita(klien)` | Baca → daftar bulat 0..255. Daftar kosong = koneksi ditutup rapi; batas waktu menaikkan galat |
| `soket_tutup(soket)` | Tutup soket (server atau klien) |
| `soket_batas_waktu(soket, detik)` | Batas waktu baca **dan** tulis untuk satu soket. `0` berarti tanpa batas (bawaan). Detik boleh pecahan (`0.5`) |
| `soket_sambung(host, port)` | Klien: sambung ke `host:port` (nama host atau IP, IPv4/IPv6) → soket. Host tak dikenal atau koneksi ditolak → `GalatOS`. Ditolak (`GalatIzin`) di `indk --sandbox` |
| `tls_mulai(soket, host)` | Meningkatkan soket yang sudah tersambung menjadi TLS terverifikasi. Sesudahnya `soket_baca`/`soket_tulis`/`soket_tutup` tetap dipakai seperti biasa, tetapi terenkripsi. `host` dipakai untuk SNI sekaligus verifikasi nama. Sertifikat tidak sah → `GalatOS` yang menyebut sebabnya. **Verifikasi tidak bisa dimatikan** |

#### Batas waktu soket: satu klien diam bisa membekukan server

Tanpa batas waktu, `soket_baca()` menunggu selamanya. Satu klien yang menyambung
lalu **tidak mengirim apa pun** sudah cukup membuat server berhenti melayani
siapa pun — penyerang hanya perlu satu koneksi (serangan *slowloris*).

Setel batas waktu pada setiap soket klien yang diterima (potongan ini bagian
dari gelung server, jadi tidak bisa dijalankan sendiri):

```indonesiaku-takjalan
variabel klien = soket_terima(server)
soket_batas_waktu(klien, 5)

coba {
    variabel mentah = web.baca_permintaan(klien)
    soket_tulis(klien, app.tangani(mentah))
} kecuali e {
    # Klien lambat atau diam: lewati saja, server tetap melayani yang lain.
    cetak("koneksi dilewati:", e)
}
soket_tutup(klien)
```

Batas waktu yang terlampaui **menaikkan galat** yang bisa ditangkap
`coba/kecuali`, bukan mengembalikan string kosong. Keduanya sengaja dibedakan:
string kosong berarti klien menutup koneksi dengan sopan, sedangkan batas waktu
berarti permintaannya belum lengkap. Kalau disamakan, server akan menjawab
`400` untuk klien yang sebenarnya hanya lambat.

Bawaannya tetap tanpa batas supaya program lama tidak berubah perilaku, jadi
batas waktu harus disetel secara eksplisit.

### 1.10 Basis Data (SQLite)

SQLite tertanam langsung di dalam `indk` — tidak ada yang perlu dipasang.
Semua kesalahan dapat ditangkap `coba/kecuali`.

| Fungsi | Deskripsi |
|--------|-----------|
| `db_buka(jalur)` | Buka/buat basis data → handle. `":memory:"` = di memori saja |
| `db_eksekusi(db, sql, params)` | Jalankan satu pernyataan (DDL/DML) → `kosong` |
| `db_ambil_semua(db, sql, params)` | Jalankan kueri → daftar kamus (satu kamus per baris) |
| `db_ambil_satu(db, sql, params)` | Baris pertama saja → kamus, atau `kosong` bila tidak ada |
| `db_baris_terpengaruh(db)` | Jumlah baris yang diubah pernyataan terakhir |
| `db_id_terakhir(db)` | `id` baris hasil INSERT terakhir |
| `db_batas_tunggu(db, ms)` | Lama menunggu (milidetik) bila basis data sedang dikunci koneksi lain. Bawaan `0` = langsung gagal |
| `db_mulai(db)` | Mulai transaksi |
| `db_komit(db)` | Simpan transaksi |
| `db_batal(db)` | Batalkan transaksi |
| `db_tutup(db)` | Tutup handle; aman dipanggil dua kali |

**Data biner (BLOB).** Bahasa ini belum punya tipe byte tersendiri, jadi BLOB
memakai konvensi yang sama dengan modul `bita`: **daftar bulat 0..255**.

```indonesiaku-takjalan
impor bita

db_eksekusi(db, "INSERT INTO berkas VALUES (?)", [[137, 80, 78, 71]])

# Teks <-> biner lewat modul bita:
db_eksekusi(db, "INSERT INTO berkas VALUES (?)", [bita.ke_bita("halo")])
```

Daftar kosong `[]` menjadi BLOB berukuran nol — itu **berbeda** dari `kosong`
yang menjadi `NULL`. Elemen di luar `0..255` ditolak dengan `GalatNilai` yang
menyebut posisinya.


`params` boleh dikosongkan bila SQL tidak memakai `?`.

**Selalu pakai `?`, jangan pernah merangkai SQL dengan `+`.** Nilai yang
dikirim lewat `params` disimpan sebagai data, tidak pernah dieksekusi:

```indonesiaku
variabel db = db_buka(":memory:")
db_eksekusi(db, "CREATE TABLE siswa (id INTEGER PRIMARY KEY, nama TEXT, nilai REAL)")
db_eksekusi(db, "INSERT INTO siswa (nama, nilai) VALUES (?, ?)", ["Budi", 85.5])

untuk b dalam db_ambil_semua(db, "SELECT nama, nilai FROM siswa WHERE nilai > ?", [80]) {
    cetak(b["nama"], b["nilai"])        # Budi 85.5
}
db_tutup(db)
```

Pemetaan tipe: `NULL` ↔ `kosong`, `INTEGER`/`REAL` ↔ angka, `TEXT` ↔ teks.

Batasan yang disengaja — semuanya bergalat, bukan diam-diam salah:

- **Satu pernyataan per panggilan.** `"INSERT ...; DROP TABLE ..."` ditolak
  sebelum apa pun dijalankan.
- **Jumlah `?` harus sama** dengan panjang `params`.
- **Hanya `?` anonim**, bukan `:nama` atau `?1`.
- **`BLOB` belum didukung** (menunggu tipe `bita`), dan `INTEGER` di luar
  jangkauan tepat angka desimal (±2⁵³) ditolak daripada dibulatkan diam-diam.
- Handle yang sudah ditutup → galat, bukan crash.

Contoh lengkap, termasuk transaksi dan uji anti-injeksi:

{{embed:examples/db_sqlite.idk}}

---

### 1.11 Sistem Operasi

| Fungsi | Deskripsi |
|--------|-----------|
| `keluar(kode=0)` | Akhiri program sekarang dengan kode keluar `kode` (`sys.exit`). `keluar("pesan")` mencetak pesan ke stderr lalu keluar dengan kode 1 |
| `tulis_galat(teks)` | Tulis teks apa adanya ke **stderr** (tanpa baris baru otomatis) |
| `lingkungan()` | Kamus semua variabel lingkungan (`os.environ`) |
| `ambil_lingkungan(nama, bawaan=kosong)` | Nilai satu variabel lingkungan, atau `bawaan` bila tidak ada (`os.getenv`) |
| `direktori_kini()` | Direktori kerja saat ini (`os.getcwd`) |
| `isi_direktori(jalur=".")` | Daftar nama isi direktori, **selalu terurut** (`os.listdir`) |
| `buat_direktori(jalur)` / `hapus_direktori(jalur)` | Buat / hapus satu direktori (yang dihapus harus kosong) |
| `jalur_indk()` | Jalur lengkap interpreter `indk` yang sedang berjalan (`sys.executable`) |
| `atur_atribut(objek, nama, nilai)` | Isi atribut dengan nama berupa teks (`setattr`) |
| `ambil_atribut(objek, nama, bawaan)` | Baca atribut dengan nama berupa teks; `bawaan` bila tidak ada, selain itu `GalatAtribut` (`getattr`) |
| `punya_atribut(objek, nama)` | `benar` bila atribut itu ada (`hasattr`) |

```indonesiaku
cetak(ambil_lingkungan("VARIABEL_TIDAK_ADA", "bawaan"))   # bawaan

d = "_panduan_direktori_sementara"
buat_direktori(d)
tulis_semua(d + "/b.txt", "isi")
tulis_semua(d + "/a.txt", "isi")
cetak(isi_direktori(d))            # ["a.txt", "b.txt"]
hapus_berkas(d + "/a.txt")
hapus_berkas(d + "/b.txt")
hapus_direktori(d)

kelas Kotak {
}
k = Kotak()
atur_atribut(k, "lebar", 3)
cetak(k.lebar, punya_atribut(k, "tinggi"), ambil_atribut(k, "tinggi", 0))   # 3 salah 0
```

Kesalahan sistem operasi (direktori tidak ada, sudah ada, tidak kosong, ...)
adalah `GalatOS`, seperti `OSError` Python, dengan alasan yang sama di semua
sistem operasi:

```indonesiaku
coba {
    isi_direktori("direktori_yang_tidak_ada")
} kecuali GalatOS sebagai e {
    cetak(e.pesan)    # isi_direktori(): 'direktori_yang_tidak_ada' tidak ada
}
```

`keluar` dan `tulis_galat` dipakai untuk program baris perintah:

```indonesiaku-takjalan
jika panjang(argumen) == 0 {
    tulis_galat("pemakaian: program.idk BERKAS\n")
    keluar(2)
}
```

`keluar` mengakhiri program **saat itu juga**. Berbeda dengan `sys.exit`
Python, blok `akhirnya` dan `dengan` yang sedang berjalan tidak dijalankan
lagi.

**Mode `--sandbox`.** `indk --sandbox program.idk` menolak `lingkungan`,
`ambil_lingkungan`, `isi_direktori`, membuka koneksi atau port
(`soket_sambung`, `soket_dengar`), dan menjalankan program lain (modul
`proses`) dengan `GalatIzin`, turunan `GalatOS`. Playground web menjalankan
setiap program dengan mode ini.

Flag hanya dikenali **sebelum** path skrip, sehingga skrip tetap bisa
menerima argumennya sendiri yang kebetulan bernama `--sandbox`.

> **Batas yang disadari.** Mode ini **bukan** jail filesystem: membaca dan
> menulis berkas tetap diizinkan. Batas itu ditegakkan container, bukan flag
> ini — jangan jadikan `--sandbox` satu-satunya pengaman saat menjalankan
> kode tidak tepercaya. Dijaga `tests/sandbox.sh`.

### 1.12 Hash Kriptografis

| Fungsi | Deskripsi |
|--------|-----------|
| `md5(data)` | Hash MD5, 32 karakter heksa |
| `sha1(data)` | Hash SHA-1, 40 karakter heksa |
| `sha256(data)` | Hash SHA-256, 64 karakter heksa |
| `hmac_sha256(kunci, pesan)` | HMAC-SHA-256 → daftar 32 bita (bukan heksa: dipakai untuk XOR dan perbandingan byte) |
| `pbkdf2_sha256(sandi, garam, iterasi, panjang)` | Turunkan kunci → daftar bita. Iterasi dibatasi 1..10.000.000 karena nilainya bisa datang dari server |
| `sha512(data)` | Hash SHA-512, 128 karakter heksa |

Untuk enkripsi, hash kata sandi, HKDF, dan perbandingan waktu-tetap, pakai
modul [`kripto`](#225-pustakakriptoidk--kriptografi-modern) (bagian 2.25).

Padanan `hashlib` Python, tetapi langsung mengembalikan **teks heksa huruf
kecil** (seperti `.hexdigest()`). `data` berupa teks (di-hash sebagai UTF-8)
atau daftar byte `0..255`; keduanya memberi hasil yang sama untuk isi yang
sama.

```indonesiaku
cetak(sha256("abc"))
# ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
cetak(md5(""))                                   # d41d8cd98f00b204e9800998ecf8427e
cetak(sha256("Halo") == sha256([72, 97, 108, 111]))   # benar
```

Nama modulnya bukan `hash` karena nama itu sudah dipakai fungsi bawaan
`hash(x)` (nilai hash untuk kunci kamus, bukan hash kriptografis).
Untuk menyimpan kata sandi, jangan memakai MD5/SHA-1 polos: keduanya
dipertahankan untuk kecocokan dengan sistem lama dan pemeriksaan isi berkas.


## Database: PostgreSQL dan MySQL/MariaDB

Selain builtin `db_*` untuk SQLite, ada dua driver jaringan yang bicara
protokol server langsung — tanpa libpq maupun libmysqlclient, jadi `indk`
tetap hanya menaut libc dan libm.

```indonesiaku-takjalan
impor "pustaka/pg.idk"      # PostgreSQL
# atau
impor "pustaka/my.idk"      # MySQL / MariaDB

variabel k = sambung({"host": "127.0.0.1", "port": 5432,
                      "pengguna": "postgres", "sandi": ambil_lingkungan("PGSANDI"),
                      "basisdata": "sekolah"})

k.eksekusi("INSERT INTO siswa (nama, nilai) VALUES ($1, $2)", ["Budi", 80])
variabel b = k.ambil_semua("SELECT * FROM siswa", kosong)
variabel satu = k.ambil_satu("SELECT * FROM siswa WHERE id = $1", [1])
k.mulai() ; k.komit() ; k.batal()
k.tutup()
```

| Metode | Hasil |
|---|---|
| `sambung(konfigurasi)` | Koneksi. Kunci: `host`, `port`, `pengguna`, `sandi`, `basisdata` |
| `k.eksekusi(sql, parameter)` | Jumlah baris terpengaruh |
| `k.ambil_satu(sql, parameter)` | Kamus, atau `kosong` bila tak ada baris |
| `k.ambil_semua(sql, parameter)` | Daftar kamus |
| `k.mulai()` / `k.komit()` / `k.batal()` | Transaksi |
| `k.tutup()` | Idempoten; aman dipanggil dua kali |

**Penanda parameter berbeda dan sengaja tidak disembunyikan**: PostgreSQL
memakai `$1, $2`, MySQL memakai `?`. Membungkusnya akan membuat query
terlihat portabel padahal dialek SQL-nya tetap berbeda.

Nilai selalu dikirim sebagai parameter protokol, tidak pernah dirangkai ke
teks SQL, jadi payload injeksi tersimpan sebagai data biasa.

**Autentikasi yang didukung**: PostgreSQL `SCRAM-SHA-256`; MySQL/MariaDB
`mysql_native_password`. Metode lain — `password` polos, `md5`, dan
`caching_sha2_password` (bawaan MySQL 8) — **ditolak dengan pesan jelas**,
bukan didukung diam-diam.

**Belum didukung**: TLS ke database, timeout per-query. MySQL 8 belum pernah
diuji (butuh CPU `x86-64-v2`) dan bawaannya memakai metode autentikasi yang
ditolak di atas.


## Satu API untuk ketiga backend: `pustaka/db.idk`

Ketiga backend di atas dipakai dengan tiga cara berbeda: SQLite lewat fungsi
global `db_*`, sedangkan MySQL dan PostgreSQL lewat metode objek. `db.idk`
menyeragamkannya supaya kode yang berpindah backend tidak perlu ditulis ulang
hanya karena bentuk pemanggilannya berbeda.

```indonesiaku-takjalan
impor db

# satu-satunya baris yang berubah saat pindah backend
variabel k = db.sambung({"jenis": "sqlite", "berkas": "data.db"})
# variabel k = db.sambung({"jenis": "mysql",    "host": "127.0.0.1", "pengguna": "root",
#                          "sandi": ambil_lingkungan("MYSANDI"), "basisdata": "sekolah"})
# variabel k = db.sambung({"jenis": "postgres", "host": "127.0.0.1", "pengguna": "postgres",
#                          "sandi": ambil_lingkungan("PGSANDI"), "basisdata": "sekolah"})

cetak(k.jenis())                                  # "sqlite" | "mysql" | "postgres"
k.eksekusi("INSERT INTO siswa (nama) VALUES (?)", ["Budi"])
k.ambil_semua("SELECT * FROM siswa")              # parameter boleh diabaikan
k.ambil_satu("SELECT * FROM siswa WHERE id = ?", [1])
k.mulai() ; k.komit() ; k.batal()
k.tutup()
```

| Metode | Hasil |
|---|---|
| `db.sambung(konfigurasi)` | Koneksi. `jenis` wajib: `sqlite`, `mysql`, atau `postgres` |
| `k.jenis()` | Nama backend yang sedang dipakai |
| `k.eksekusi(sql, parameter)` | Jumlah baris terpengaruh — **juga di SQLite** |
| `k.ambil_satu(sql, parameter)` | Kamus, atau `kosong` bila tak ada baris |
| `k.ambil_semua(sql, parameter)` | Daftar kamus |
| `k.mulai()` / `k.komit()` / `k.batal()` | Transaksi |
| `k.tutup()` | Idempoten di ketiga backend |

`parameter` boleh diabaikan di ketiga backend. Kunci konfigurasi selain
`jenis` diteruskan apa adanya ke driver, jadi opsi khusus seperti `tls` pada
PostgreSQL tetap bisa dipakai.

**Batas waktu dan TLS.** Kedua driver jaringan menerima `batas_waktu` (detik,
bawaan `30`, `0` berarti tanpa batas) — 30 detik terlalu lama untuk aplikasi
yang ingin gagal cepat dan terlalu pendek untuk kueri analitik:

```indonesiaku-takjalan
variabel k = db.sambung({"jenis":"postgres", "host":"127.0.0.1", "pengguna":"postgres",
                         "sandi": ambil_lingkungan("PGSANDI"), "basisdata":"sekolah",
                         "tls": benar, "batas_waktu": 5})
```

`"tls": benar` pada PostgreSQL **tidak pernah turun diam-diam ke teks polos**:
bila server menolak `SSLRequest`, koneksi dibatalkan dengan galat. Driver
MySQL belum punya jalur TLS.

**SQL tetap ditulis sesuai dialek backend.** `db.idk` tidak menerjemahkan
penanda parameter: PostgreSQL memakai `$1`, SQLite dan MySQL memakai `?`.
Menerjemahkannya berarti memindai teks SQL, dan pemindai yang tidak memahami
literal string akan merusak query yang sah — pada
`SELECT * FROM t WHERE nama = 'siapa?' AND id = ?` tanda tanya pertama ada di
dalam literal, bukan parameter.

**Data biner (BLOB/bytea)** memakai konvensi yang sama dengan SQLite dan modul
`bita`: **daftar bulat 0..255** dikirim sebagai byte mentah, bukan sebagai teks
representasinya.

```indonesiaku-takjalan
k.eksekusi("INSERT INTO berkas (isi) VALUES ($1)", [[137, 80, 78, 71]])
```

Dua beda yang perlu diketahui dibanding SQLite:

- **Daftar kosong `[]` tidak dianggap biner** di MySQL/PostgreSQL. Dari daftar
  kosong tidak mungkin dibedakan "BLOB nol byte" dari "daftar kosong biasa",
  jadi ia melewati jalur nilai biasa. Untuk BLOB kosong, kirim teks kosong
  `""`. Di SQLite `[]` tetap menjadi BLOB nol byte seperti sebelumnya.
- **Jalur baca tidak otomatis**: `bytea` kembali dari PostgreSQL sebagai teks
  heksadesimal `\x...`, dan `blob` MySQL sebagai teks. Pakai
  `encode(isi,'hex')` / `HEX(isi)` di SQL bila ingin bentuk yang pasti.

**API lama tetap berjalan**: `db_*` untuk SQLite serta `my.sambung`/`pg.sambung`
langsung. `db.idk` adalah lapisan tipis di atasnya, bukan penggantinya.

### Satu koneksi, satu tugas

Di dalam [`asinkron`](#247-pustakaasinkronidk--tugas-serentak-dalam-satu-utas)
dan `app.jalankan(serentak = N)`, satu koneksi `pg`, `my`, atau `redis` hanya
boleh dipakai satu tugas pada satu waktu. Tugas kedua langsung menerima galat
"koneksi ... sedang dipakai tugas lain", bukan jawaban milik tugas pertama:

- **Selama satu perintah** belum selesai dijawab.
- **Selama transaksi terbuka**, dari `mulai()` sampai `komit()` atau `batal()`
  (di Redis: dari `MULTI`/`WATCH` sampai `EXEC`/`DISCARD`). Tanpa ini, tulisan
  tugas lain ikut masuk ke transaksi itu dan hilang saat dibatalkan.
  Bila tugasnya selesai tanpa menutup transaksi, koneksinya diputus pada
  pemakaian berikutnya supaya server membatalkan transaksi itu.

Memakainya bergantian tetap boleh. Untuk bekerja serentak, buka satu koneksi per
tugas:

```indonesiaku-takjalan
app.rute("GET", "/siswa", fungsi(req) {
    k = db.sambung(KONFIGURASI)
    coba {
        kembalikan web.json(200, json_teks(k.ambil_semua("SELECT * FROM siswa")))
    } akhirnya { k.tutup() }
})
```

**Perintah yang terputus di tengah menutup koneksinya**, misalnya karena batas
waktu atau tugasnya dibatalkan: jawaban yang datang terlambat tidak boleh
terbaca sebagai jawaban perintah berikutnya. Ini berlaku juga tanpa `asinkron`.
Pemakaian berikutnya menaikkan "koneksi ... sudah ditutup (terputus di tengah
kueri)"; panggil `sambung()` lagi, atau `sambung_ulang()` di Redis. Galat biasa
dari server, seperti SQL yang salah, tidak menutup koneksi.

**Email.** `surel.Klien` mengikuti aturan yang sama: `kirim()` dari tugas kedua
selagi klien itu bekerja menerima `GalatSurel`, dan tidak ada yang terkirim. Buat
satu `Klien` untuk tiap tugas. Pengiriman yang dibatalkan di tengah menutup
koneksinya; pesannya bisa saja sudah diterima server.

**MQTT.** Selagi satu tugas menunggu di `terima()`, tugas lain yang memakai
`mqtt.Klien` yang sama, termasuk untuk `terbit()` dan `ping()`, menerima
`GalatMqtt`, dan koneksinya tetap utuh. Pakai satu klien untuk menerima dan satu
lagi untuk menerbitkan, dengan `id_klien` yang berbeda (bawaannya memang acak).
`terima()` boleh dibatalkan tanpa memutus koneksi; permintaan lain yang dibatalkan
di tengah menutupnya. `tutup()` boleh dipanggil tugas mana pun: tugas yang sedang
memakai klien itu menerima galat.

**FTP.** Satu `ftp.Klien` juga hanya untuk satu tugas: tugas kedua menerima
`GalatFtp`, dan transfer yang sedang berjalan tidak terganggu. Transfer yang
dibatalkan menutup koneksinya; panggil `sambung()` untuk memakainya lagi.
`tutup()` dari tugas lain menghentikan transfer itu dengan galat.

**SQLite.** Satu panggilan `db_*` selalu utuh, jadi satu pegangan boleh dipakai
bersama. Yang dijaga hanya transaksi: sejak `db_mulai()` (atau `BEGIN`
dan `SAVEPOINT` lewat `db_eksekusi()`) sampai ditutup, tugas lain yang memakai
pegangan itu menerima `GalatNilai`. Bila tugasnya selesai tanpa menutup
transaksi, transaksi itu dibatalkan pada pemakaian berikutnya, yang diberi tahu
lewat satu galat; sesudah itu pegangannya bisa dipakai lagi.

"Tugas lain" termasuk tugas anak: tugas yang membuka transaksi lalu membagi
pekerjaannya ke `kelompok()` harus menulis sendiri hasil anak-anaknya.
`db_tutup()` dari tugas lain juga ditolak selama transaksi itu terbuka. Tugas
pemiliknya boleh menutup pegangan di tengah transaksi; transaksinya dibatalkan.

Untuk bekerja serentak, buka satu pegangan per tugas dan panggil
`db_batas_tunggu(d, 5000)` pada masing-masing. Selama menunggu kunci hanya tugas
itu yang tertahan, dan pembatalan serta `asinkron.batas_waktu()` tetap berlaku.
Tanpa `db_batas_tunggu()`, menulis selagi tugas lain memegang kunci langsung
gagal dengan "database is locked". Tetap usahakan transaksi pendek: penulis lain
menunggu sampai transaksi itu ditutup. Dua batasan di dalam tugas: jangan
mengubah daftar parameter selagi panggilannya menunggu, dan `PRAGMA
wal_checkpoint(FULL)` atau `(TRUNCATE)` tidak menunggu pembaca, melainkan langsung
mengembalikan `busy: 1`.

## Migrasi skema: `pustaka/migrasi.idk`

Perubahan skema yang tercatat, jadi menjalankan program dua kali tidak
menjalankan ulang `CREATE TABLE` yang sama.

```python
impor db
impor migrasi

variabel k = db.sambung({"jenis": "sqlite", "berkas": "app.db"})

variabel m = daftar()
m.tambah(migrasi.langkah("001", "buat tabel siswa",
    fungsi(k) { k.eksekusi("CREATE TABLE siswa (id INTEGER PRIMARY KEY, nama TEXT)") },
    fungsi(k) { k.eksekusi("DROP TABLE siswa") }))

cetak(migrasi.naikkan_semua(k, m))   # 1 pada run pertama, 0 sesudahnya
```

| Fungsi | Hasil |
|---|---|
| `migrasi.langkah(versi, nama, naik, turun)` | Satu migrasi. `versi` harus teks; `turun` boleh `kosong` |
| `migrasi.naikkan_semua(k, daftar)` | Jumlah langkah yang baru dijalankan |
| `migrasi.turunkan_satu(k, daftar)` | Versi yang dibatalkan, atau `kosong` bila tidak ada yang terpasang |
| `migrasi.status(k, daftar)` | Daftar `{"versi", "nama", "terpasang"}`, urut menaik |

Versi terpasang dicatat di tabel `_migrasi_indk`, dibuat otomatis. Langkah
dijalankan **urut menaik menurut versi**, bukan urutan penulisan, dan berhenti
pada galat pertama. Versi ganda dan `turunkan_satu` pada langkah tanpa `turun`
ditolak dengan `GalatMigrasi` yang bisa ditangkap `coba/kecuali`.

> **Peringatan MySQL/MariaDB.** DDL di MySQL memicu *implicit commit*, jadi
> `batal()` tidak bisa mengembalikan `CREATE`/`ALTER` yang sudah terlanjur
> jalan. Rollback transaksional di sini hanya sepenuhnya aman pada SQLite dan
> PostgreSQL; pada MySQL sebuah langkah yang gagal di tengah dapat
> meninggalkan skema separuh jadi.

SQL di dalam `naik`/`turun` tetap ditulis sesuai dialek backend (`$1` di
PostgreSQL, `?` di SQLite dan MySQL) — pustaka ini tidak merakit maupun
menerjemahkan SQL. Tabel catatannya sendiri bekerja di ketiganya.

Belum termasuk: pool koneksi, ORM, query builder, dan penyeragaman tipe data
antar backend.


## 2. Pustaka Standar (`pustaka/`)

Di-`impor` sesuai kebutuhan. Fungsi diberi awalan agar tidak bentrok dengan
namespace global.

### 2.1 `pustaka/teks.idk`

```python
impor "pustaka/teks.idk"
```

| Fungsi | Deskripsi |
|--------|-----------|
| `teks_cari(teks, cari)` | Indeks kemunculan pertama, atau `-1` |
| `teks_berisi(teks, cari)` | Apakah `cari` ada di `teks` |
| `teks_mulai_dengan(teks, awalan)` | Boolean |
| `teks_akhiri_dengan(teks, akhiran)` | Boolean |
| `teks_pisah(teks, pemisah)` | List bagian |
| `teks_gabung(daftar, perekat)` | Gabungkan list jadi string. **Builtin** (bukan fungsi `pustaka/teks.idk`), jadi tersedia tanpa impor dan berbiaya linear terhadap panjang hasil |
| `teks_ulang(teks, n)` | Ulang `teks` sebanyak `n` |
| `teks_balik(teks)` | Teks terbalik |
| `teks_pangkas(teks)` | Hilangkan spasi di awal/akhir |

### 2.2 `pustaka/daftar.idk`

```python
impor "pustaka/daftar.idk"
```

| Fungsi | Deskripsi |
|--------|-----------|
| `daftar_peta(daftar, fn)` | Terapkan `fn` ke tiap elemen (map) |
| `daftar_saring(daftar, fn)` | Elemen yang `fn`-nya benar (filter) |
| `daftar_lipat(daftar, awal, fn)` | Reduksi (reduce) |
| `daftar_berisi(daftar, nilai)` | Boolean |
| `daftar_indeks_dari(daftar, nilai)` | Indeks pertama, atau `-1` |
| `daftar_iris(daftar, mulai, akhir)` | Sublist `[mulai, akhir)` |
| `daftar_balik(daftar)` | Urutan terbalik |
| `daftar_salin(daftar)` | Salinan dangkal |
| `daftar_urutkan(daftar)` | Terurut menaik (angka atau string) |

### 2.3 `pustaka/matematika.idk`

```python
impor "pustaka/matematika.idk"
```

| Fungsi / Konstanta | Deskripsi |
|--------------------|-----------|
| `MAT_PI`, `MAT_E` | Konstanta π dan e |
| `mat_genap(n)`, `mat_ganjil(n)` | Boolean |
| `mat_faktorial(n)` | n! |
| `mat_fpb(a, b)` | Faktor persekutuan terbesar |
| `mat_kpk(a, b)` | Kelipatan persekutuan terkecil |
| `mat_jumlah(daftar)` | Jumlah elemen |
| `mat_rata_rata(daftar)` | Rata-rata |
| `mat_maks_list(daftar)`, `mat_min_list(daftar)` | Nilai maks/min |
| `mat_adalah_prima(n)` | Boolean |

### 2.4 `pustaka/kamus.idk`

```python
impor "pustaka/kamus.idk"
```

| Fungsi | Deskripsi |
|--------|-----------|
| `kamus_nilai(k)` | List semua nilai |
| `kamus_gabung(a, b)` | Kamus baru: `a` ditimpa `b` |
| `kamus_dari_pasangan(pasangan)` | Kamus dari list `[[kunci, nilai], ...]` |
| `kamus_salin(k)` | Salinan dangkal |
| `kamus_ambil(k, kunci, bawaan)` | Nilai jika ada, jika tidak `bawaan` |

### 2.5 `pustaka/json.idk`

```python
impor "pustaka/json.idk"
```

| Fungsi | Deskripsi |
|--------|-----------|
| `json_teks(nilai)` | Serialisasi kamus/list/angka/string/boolean/kosong → string JSON |
| `json_urai(teks)` | Parsing string JSON → nilai Indonesiaku (kesalahan dapat ditangkap) |

Keduanya mengikuti RFC 8259, seperti modul `json` di Python:

- `json_urai` mendekode `\uXXXX` (termasuk pasangan surrogate untuk emoji),
  `\b`, `\f`, dan escape baku lainnya. Galat dinaikkan untuk escape tidak
  sah, karakter kontrol mentah di dalam string, angka cacat (`01`, `1.`,
  `-`), kunci objek yang bukan string, dan data tambahan setelah nilai
  (`"1 2"`, `"[1]x"`).
- `json_teks` meng-escape karakter kontrol (`\u0001`), menolak `nan` dan
  `takhingga` (JSON tidak punya bentuk untuknya), dan mengubah kunci
  angka/logika/kosong menjadi teks (`{1: "a"}` → `{"1":"a"}`).

Contoh:
```python
db = kamus()
db["todos"] = [kamus()]
teks = json_teks(db)          # {"todos":[{}]}
kembali = json_urai(teks)     # kamus dengan list
```

Digunakan oleh aplikasi contoh `examples/todo_cli.idk` (CRUD Todo-list
berbasis berkas JSON) dan `examples/todo_demo.idk`.

### 2.6 `pustaka/http.idk`

```python
impor "pustaka/http.idk"
```

| Fungsi | Deskripsi |
|--------|-----------|
| `http_urai_request(teks)` | Parse request HTTP mentah → kamus `{metode, path, versi, header, badan}` |
| `http_response(kode, tipe_konten, badan)` | Bangun string response HTTP |
| `http_response_json(kode, badan)` | Pintasan response JSON |
| `http_ambil(url, metode="GET", kepala=kosong, badan="", maks_pengalihan=5)` | **Klien**: kirim permintaan → objek `Respons`. Pengalihan 301/302/303/307/308 diikuti sampai `maks_pengalihan` lompatan; beri `0` untuk menerima respons pengalihan apa adanya |
| `http_urai_url(url)` | `[host, port, jalur]` dari url `http://` |

### Modul `web` — server HTTP

`pustaka/web.idk` menggantikan rantai `jika metode == ... dan path == ...`
dengan routing. `app.tangani()` bekerja pada **teks** request dan
mengembalikan **teks** respons, jadi server dapat diuji tanpa jaringan dan
gelung soket yang sudah ada tetap dipakai.

| Fungsi | Keterangan |
|---|---|
| `web.Aplikasi()` | Buat aplikasi |
| `app.rute(metode, pola, penangan)` | Daftarkan rute; `:nama` menjadi parameter URL |
| `app.statis(prefiks, akar)` | Sajikan berkas di `akar` pada URL berawalan `prefiks` |
| `app.gunakan(mw)` | Middleware `mw(req, teruskan)` |
| `app.galat(penangan)` | Timpa respons 500 bawaan dengan `penangan(req, e)` |
| `app.tangani(mentah)` | Teks request → teks respons |
| `app.jalankan(port, batas_waktu, maks_permintaan, catat, alamat, tenggat, serentak)` | Gelung server lengkap; mengembalikan jumlah koneksi yang dilayani |
| `app.berhenti()` | Hentikan gelung **setelah** balasan saat ini terkirim |
| `app.pantau(kesehatan, kesiapan, periksa_siap, metrik)` | Rute `/health`, `/ready`, `/metrics` (Prometheus) dan header `X-Request-ID`; lihat *Observability* di bawah |
| `app.metrik_teks()` | Teks metrics format Prometheus (setelah `pantau()`) |
| `web.teks(kode, isi)`, `web.json(kode, isi)`, `web.html(kode, isi)` | Pembantu respons |

#### Menjalankan server: `app.jalankan()`

`app.tangani()` hanya mengubah teks request menjadi teks respons. Untuk
benar-benar melayani jaringan, pakai `app.jalankan()` — jangan menulis gelung
soket sendiri:

```indonesiaku-takjalan
impor web

variabel app = web.Aplikasi()
app.rute("GET", "/halo", fungsi(req) { kembalikan web.teks(200, "halo") })

app.jalankan(8080)
```

Gelung itu sudah menyertakan hal-hal yang mudah terlupa kalau ditulis manual:

- **batas waktu per koneksi** (bawaan 10 detik) — tanpa ini satu klien yang
  menyambung lalu diam membekukan server selamanya;
- **galat satu koneksi tidak mematikan server** — permintaan rusak, klien yang
  pergi, atau penangan yang menaikkan galat hanya menutup koneksi itu;
- **soket selalu ditutup**, termasuk di jalur galat;
- **log per permintaan** lewat modul `log` (pencatat bernama `web`), memuat
  metode, path, status, dan durasi — tidak pernah badan atau header.

Parameternya:

| Parameter | Bawaan | Arti |
|---|---|---|
| `port` | wajib | Port TCP |
| `batas_waktu` | `10` | Detik menunggu tiap baca/tulis; `0` berarti tanpa batas |
| `maks_permintaan` | `0` | `0` melayani selamanya; angka positif berhenti setelah sekian koneksi (berguna untuk tes) |
| `catat` | `benar` | Tulis satu baris log per permintaan |
| `alamat` | `"127.0.0.1"` | Alamat dengar; `"0.0.0.0"` untuk container |
| `tenggat` | `30` | Detik untuk membaca satu permintaan utuh; `0` berarti tanpa batas |
| `serentak` | `1` | Jumlah koneksi yang dilayani sekaligus; lihat di bawah. Tulis dengan namanya: `serentak = 100` |

`batas_waktu` memutus klien yang **diam**, `tenggat` memutus klien yang terus
mengirim tetapi terlalu lambat. Keduanya perlu: selama satu permintaan dibaca,
klien lain menunggu (kecuali dengan `serentak`). `tenggat` diperiksa di antara
dua baca, jadi koneksi bisa bertahan paling lama `tenggat` + `batas_waktu`. Naikkan `tenggat` bila aplikasi menerima unggahan besar
lewat jaringan lambat; 1 MB dalam 30 detik berarti sekitar 35 KB per detik.

Berhenti dari dalam penangan:

```indonesiaku-takjalan
app.rute("POST", "/matikan", fungsi(req) {
    app.berhenti()
    kembalikan web.teks(200, "berhenti")
})
```

`berhenti()` membiarkan balasan yang sedang diproses terkirim lebih dulu, baru
menutup soket server.

Karena log memakai modul `log`, pengaturannya ikut pustaka itu:

```indonesiaku-takjalan
impor log
log.atur(berkas = "server.log")          # alihkan ke berkas
log.ambil_pencatat("web").atur_ambang(log.PERINGATAN)   # hanya 4xx/5xx
```

**Melayani banyak koneksi: `serentak`.** Bawaannya satu permintaan pada satu
waktu: klien yang lambat menahan semua yang lain. Dengan `serentak = 100`, tiap
koneksi menjadi tugas [`asinkron`](#247-pustakaasinkronidk--tugas-serentak-dalam-satu-utas),
paling banyak 100 sekaligus, dan sisanya mengantre di sistem operasi:

```indonesiaku-takjalan
app.rute("GET", "/cuaca", fungsi(req) {
    # Permintaan lain tetap dilayani selama menunggu layanan ini.
    r = http_ambil("http://layanan.dalam/cuaca")
    kembalikan web.json(200, r.badan)
})
app.jalankan(8080, serentak = 100)
```

Ini menolong bila permintaan banyak **menunggu jaringan**: klien lambat,
`http_ambil()` tanpa TLS, Redis, atau PostgreSQL. Tetap satu utas dan satu inti,
jadi penangan yang menghitung, membaca berkas, memakai SQLite, membuka TLS, atau
memanggil `hash_sandi()` masih menahan semua permintaan.

Periksa tiga hal sebelum menyalakannya:

- **Data bersama.** Permintaan lain bisa berjalan setiap kali penangan menunggu.
  Pola "baca, tunggu, tulis" bisa menimpa perubahan permintaan lain; contohnya
  ada di §2.47.
- **Koneksi bersama.** Satu koneksi `pg`, `my`, atau `redis` hanya bisa dipakai
  satu permintaan pada satu waktu; yang kedua ditolak dengan galat (lihat
  [Satu koneksi, satu tugas](#satu-koneksi-satu-tugas)). Buka koneksi di dalam
  penangan. Untuk `db` (SQLite), hanya transaksinya yang dijaga seperti itu.
- **Kedalaman panggilan.** Penangan berjalan di dalam tugas yang batasnya 256
  panggilan bersarang, bukan 1000.

`berhenti()` lalu menutup port, menyelesaikan semua permintaan yang sudah
diterima utuh, dan memutus klien yang permintaannya belum lengkap setelah 5
detik. Penangan yang tidak pernah selesai menahan penutupan; batasi dengan
`asinkron.batas_waktu()`. Bila berkas terbuka (fd) habis, koneksi baru ditunda
sampai koneksi lain selesai.

> **Batas yang jujur:** satu proses ini hanya memakai satu inti CPU, dengan atau
> tanpa `serentak`. Untuk beban publik, taruh reverse proxy (Nginx, Caddy) di
> depannya dan jangan perlakukan ini sebagai server produksi mandiri.

```indonesiaku-takjalan
impor web

variabel app = web.Aplikasi()

app.rute("GET", "/siswa/:id", fungsi(req) {
    kembalikan web.json(200, "{\"id\":\"" + req["params"]["id"] + "\"}")
})

app.gunakan(fungsi(req, teruskan) {
    jika tidak "authorization" dalam req["header"] {
        kembalikan web.teks(401, "perlu token")
    }
    kembalikan teruskan(req)
})
```

#### Berkas statis

`app.statis(prefiks, akar)` menyajikan CSS, JavaScript, gambar, dan font dari
disk. Berkas biner sampai utuh: `Content-Length` dihitung dengan
`panjang_byte()`, bukan dari jumlah karakter.

```indonesiaku-takjalan
impor web

variabel app = web.Aplikasi()
app.statis("/statis", "aset")     # GET /statis/gaya.css -> aset/gaya.css
```

Perilaku yang dijamin:

| Hal | Perilaku |
|---|---|
| Metode | Hanya `GET` dan `HEAD`; lainnya **405** dengan `Allow: GET, HEAD` |
| `HEAD` | Header identik dengan `GET`, tanpa badan |
| Berkas tak ada, direktori, atau tak terbaca | **404** dengan pesan yang sama |
| Daftar isi direktori | Tidak pernah ditampilkan |
| `Content-Type` | Dari ekstensi; tak dikenal → `application/octet-stream` |
| Cache | `ETag` lemah; `If-None-Match` yang cocok → **304** |
| Keamanan | `X-Content-Type-Options: nosniff` selalu dikirim |

**Keamanan jalur.** Segmen `..` ditolak **setelah** dekode persen, jadi
`%2e%2e%2f` tertutup serapat `../`; backslash diperlakukan sebagai pemisah
(penting di Windows); byte NUL ditolak. Permintaan yang memuat `..` ditolak
seluruhnya, bukan "dinaikkan satu level", sehingga tidak ada jalan keluar dari
`akar`.

Rute eksplisit diperiksa lebih dulu, jadi `app.rute()` selalu menang bila
polanya cocok. Berkas statis dicoba sebelum jawaban 404/405.

> Jangan menaruh berkas rahasia di dalam `akar`: semua yang ada di bawahnya
> dapat diunduh siapa pun yang tahu namanya.

Penangan menerima `req` berisi `metode`, `path`, `versi`, `header`,
`badan`, `params`, `query`, dan — setelah badan diurai — `form`, `berkas`,
dan `json`.

- Rute dicocokkan **berurutan**; yang pertama cocok dipakai.
- Path cocok tetapi metode tidak → **405** dengan header `Allow`, bukan 404.
- Query string diurai ke `req["query"]`; `%20` dan `+` didekode. Kunci
  berulang: yang terakhir menang.
- Galat dari penangan → **500**, dan detailnya **tidak bocor ke klien**;
  pesan aslinya ditulis ke `tulis_galat()` untuk operator. Ini berlaku untuk
  nilai apa pun yang dinaikkan, termasuk `naikkan "teks"`; penangan
  `app.galat()` menerima nilai itu apa adanya sebagai `e`.

**Nama header huruf kecil.** Sejak 1.4.0 `http_urai_request()`
menyeragamkan nama header menjadi huruf kecil, sesuai sifat
case-insensitive pada RFC 9110 §5.1 dan menyamai klien. Pakai
`req["header"]["host"]`, bukan `["Host"]`.

#### Membaca badan request

`Content-Type` menentukan parser yang dipakai. Ketiga kunci **selalu ada**,
jadi penangan tidak perlu memeriksa keberadaannya lebih dulu.

| Content-Type | Mengisi |
|---|---|
| `application/x-www-form-urlencoded` | `req["form"]` |
| `application/json` | `req["json"]` |
| `multipart/form-data` | `req["form"]` dan `req["berkas"]` |
| lainnya | tidak satu pun; `req["badan"]` tetap mentah |

```indonesiaku-takjalan
app.rute("POST", "/simpan", fungsi(req) {
    kembalikan web.teks(201, req["form"]["nama"])
})

app.rute("POST", "/unggah", fungsi(req) {
    variabel b = req["berkas"]["foto"]
    kembalikan web.teks(200, b["nama_berkas"] + " " + ke_teks(panjang_byte(b["isi"])))
})
```

Tiap entri `req["berkas"]` adalah kamus berisi `nama_berkas` dan `isi`. Isi
berkas biner utuh byte demi byte; hitung ukurannya dengan `panjang_byte()`,
karena `panjang()` menghitung karakter. `nama_berkas` ditulis klien: jangan
pernah memakainya sebagai jalur, dan tentukan jenis berkas dari isinya.
`examples/administrasi_mahasiswa/unggahan.idk` menunjukkan caranya.

**Batas ukuran.** `web.Aplikasi(maks_badan)` membatasi badan request; bawaan
**1 MB**. Badan yang melebihi batas dijawab **413** berdasarkan
`Content-Length`, yaitu **sebelum** datanya dikumpulkan di memori.

**Gunakan `web.baca_permintaan(klien)`, bukan `soket_baca()` langsung.**
`soket_baca()` mengembalikan apa pun yang sudah tiba — maksimal sekitar 64 KB
per panggilan — sehingga memanggilnya sekali **memotong badan besar secara
diam-diam**. `web.baca_permintaan()` menggelung sampai `Content-Length`
terpenuhi:

```indonesiaku-takjalan
variabel mentah = web.baca_permintaan(klien)
soket_tulis(klien, app.tangani(mentah))
```

Tanda tangan lengkapnya `web.baca_permintaan(klien, maks_badan, tenggat)`.
`tenggat` (bawaan 30 detik) membatasi seluruh pembacaan, tetapi klien yang diam
hanya terputus bila soketnya juga diberi `soket_batas_waktu()`.

**Yang ditolak terang-terangan:** `Transfer-Encoding: chunked` dijawab
**411**. JSON rusak, `Content-Length` tidak sah, badan yang lebih pendek dari
`Content-Length`, dan multipart tanpa pemisah penutup dijawab **400** (salah
klien, bukan 500). Kepala permintaan di atas 64 KB menutup koneksi. Berkas unggahan ditahan di memori, bukan ditulis ke disk.

#### Header tambahan

`web.tambah_header(res, nama, nilai)` menambahkan satu header ke respons yang
sudah jadi dan mengembalikan respons baru, misalnya dari middleware:

```indonesiaku
impor web

variabel app = web.Aplikasi()
app.gunakan(fungsi(req, teruskan) {
    kembalikan web.tambah_header(teruskan(req), "X-Frame-Options", "DENY")
})
app.rute("GET", "/", fungsi(req) { kembalikan web.teks(200, "hai") })
cetak("X-Frame-Options: DENY" dalam app.tangani("GET / HTTP/1.1\r\n\r\n"))   # benar
```

Nama atau nilai yang memuat baris baru menaikkan `GalatWeb`, begitu juga tujuan
`web.alihkan()`: tanpa itu, masukan pengguna dapat menyisipkan header sendiri.

#### Kuki dan sesi

`web.set_kuki(res, nama, nilai, opsi)` menambahkan `Set-Cookie` ke respons
yang sudah jadi dan mengembalikan respons baru:

```indonesiaku-takjalan
variabel res = web.teks(200, "selamat datang")
kembalikan web.set_kuki(res, "sesi", sid, {
    "httponly": benar,
    "secure": benar,
    "samesite": "Lax",
    "max-age": 3600
})
```

Opsi yang dikenal: `path` (bawaan `/`), `domain`, `max-age`, `samesite`,
`httponly`, `secure`. Memanggilnya dua kali menghasilkan **dua** baris
`Set-Cookie` — keduanya terkirim, tidak saling menimpa.

Nilai kuki di-encode persen pada karakter yang dilarang RFC 6265. Tanpa itu,
nilai yang memuat `;` akan **menyuntikkan atribut**: `"a; Domain=jahat.com"`
terbaca peramban sebagai domain kuki, bukan sebagai nilai.

`web.baca_kuki(req)` mengurai header `Cookie` menjadi kamus. Bila satu nama
muncul dua kali, yang **pertama** menang — sama seperti perilaku peramban.

```indonesiaku-takjalan
variabel kuki = web.baca_kuki(req)
jika "sesi" dalam kuki {
    variabel isi = toko.ambil(kuki["sesi"])
}
```

`web.TokoSesi(umur, maks)` menyimpan sesi di memori proses (bawaan 3600 detik
dan 10.000 sesi):

| Metode | Guna |
|---|---|
| `buat(isi)` | sesi baru, kembalikan ID 64 karakter heks |
| `ambil(sid)` | isi sesi, atau `kosong` bila tidak ada/kedaluwarsa |
| `hapus(sid)` | invalidasi — inilah logout |
| `putar(sid)` | ID baru, isi pindah, ID lama dihapus, token CSRF diganti |
| `bersihkan()` | buang semua yang kedaluwarsa |

**Panggil `putar()` tepat setelah login berhasil.** Tanpa rotasi, ID sesi yang
ditanam penyerang ke peramban korban sebelum ia masuk akan **tetap berlaku
sesudahnya** — penyerang memegang ID yang sama dan ikut masuk. Itu *session
fixation*.

ID sesi diambil dari `acak_bita()` (CSPRNG sistem), **bukan** `acak()`.
`acak()` adalah `rand()` yang disemai waktu, jadi ID-nya dapat ditebak dari
header `Date` respons.

Jumlah sesi dibatasi karena pengunjung tanpa akun pun bisa membuatnya, misalnya
lewat halaman masuk yang ber-CSRF. Saat penuh, yang dibuang berturut-turut:
sesi kedaluwarsa, sesi anonim terlama (kosong atau hanya berisi token CSRF),
lalu sesi berisi yang terlama. Naikkan `maks` bila pengguna yang masuk bersamaan
lebih dari 10.000; `0` berarti tanpa batas.

Sesi pengunjung yang diisi hal lain, misalnya pilihan bahasa atau keranjang,
dihitung berisi dan setara dengan sesi pengguna yang masuk. Pasang batas laju
di reverse proxy; batas ini melindungi memori, bukan menggantikannya. Formulir
yang sesinya sudah dibuang dijawab 403 dan perlu dimuat ulang.

Toko ini berumur sama dengan proses: sesi hilang saat server dimulai ulang,
dan dua proses tidak berbagi sesi.

#### Proteksi CSRF

Sesi yang bekerja justru membuka lubang ini. Peramban melampirkan kuki sesi
**otomatis pada setiap permintaan ke domain itu**, tak peduli dari halaman
mana permintaan berasal. Jadi halaman jahat cukup memuat:

```html
<form action="https://aplikasi-anda/hapus" method="POST">
<body onload="document.forms[0].submit()">
```

Korban yang sedang masuk membukanya, peramban mengirimkan kukinya, dan server
memproses permintaan itu sebagai tindakan sah korban — tidak terbedakan dari
klik tombol asli. Satu hal yang **tidak** dimiliki penyerang: isi sesi korban.
Di situlah token bekerja.

```indonesiaku-takjalan
variabel token = web.token_csrf(toko, sid)
# sisipkan ke formulir:
#   <input type=hidden name=_csrf value=...>

jika web.periksa_csrf(toko, req) {
    # aman diproses
}
```

`web.token_csrf(toko, sid)` membuat token sekali lalu menyimpannya di dalam
data sesi, jadi nilainya tetap selama sesi hidup — dua tab tidak saling
membatalkan. Karena ikut tersimpan di sesi, logout otomatis membatalkannya.
`putar()` menggantinya: token yang diketahui sebelum login tidak berlaku
sesudahnya, jadi panggil `token_csrf()` lagi dengan ID yang baru.

`web.periksa_csrf(toko, req)` mengembalikan `benar`/`salah`. `GET`, `HEAD`,
dan `OPTIONS` selalu lolos — menurut definisi tidak mengubah keadaan. Token
diambil dari `req["form"]["_csrf"]`, atau header `X-CSRF-Token` untuk jalur
AJAX.

`web.wajib_csrf(toko)` mengembalikan penjaga siap pakai: `kosong` bila boleh
lanjut, atau respons 403 yang tinggal dikembalikan.

```indonesiaku-takjalan
variabel penjaga = web.wajib_csrf(toko)

app.rute("POST", "/hapus", fungsi(req) {
    variabel tolak = penjaga(req)
    jika tolak != kosong {
        kembalikan tolak
    }
    kembalikan web.teks(200, "terhapus")
})
```

Perbandingan token memakai **waktu-tetap**, bukan `==`. `==` berhenti di
karakter pertama yang berbeda, sehingga lama perbandingan membocorkan berapa
banyak awalan yang sudah benar — dengan cukup percobaan, token dapat ditebak
karakter demi karakter.

**`SameSite=Lax` bukan pengganti token.** Ia menahan sebagian besar POST
lintas situs, tetapi nilainya bisa dilonggarkan jadi `SameSite=None` untuk
kebutuhan embed, tidak melindungi dari subdomain yang dikuasai penyerang, dan
perilakunya berbeda di peramban lama. Pakai keduanya.

#### Sandi, login, dan peran

**Jangan pernah menyimpan sandi apa adanya, dan jangan memakai `sha256()`
untuk itu.** SHA-256 dirancang *cepat*: GPU modern menghitung miliaran per
detik, jadi basis data yang bocor dapat dipecahkan dengan daftar kata. Tanpa
garam, satu tabel pelangi memecahkan seluruh kolom sekaligus dan dua pengguna
bersandi sama langsung terlihat karena hash-nya identik.

```indonesiaku-takjalan
variabel hash = web.hash_sandi("rahasia123")

jika web.periksa_sandi(sandi_dari_formulir, hash) {
    variabel sid = toko.buat({"pengguna": nama, "peran": "admin"})
}
```

`web.hash_sandi(sandi, iterasi)` mengembalikan satu teks berisi **seluruh**
parameter:

```
pbkdf2_sha256$600000$<garam heks>$<turunan heks>
```

Algoritme dan jumlah iterasi ikut tersimpan di dalam hash, bukan di
konfigurasi. Itu disengaja: ketika iterasi dinaikkan nanti, hash lama tetap
dapat diverifikasi dengan parameternya sendiri — tanpa itu, menaikkan iterasi
akan mengunci semua pengguna lama di luar. Garam 16 byte diambil dari
`acak_bita()` dan berbeda untuk setiap sandi.

Bawaannya **600.000 iterasi**, mengikuti rekomendasi OWASP untuk
PBKDF2-HMAC-SHA256. Terukur: 100k ≈ 0,14 s, 210k ≈ 0,32 s, 600k ≈ 0,79 s.

> **Biaya itu disengaja — itulah pertahanannya.** Tapi server ini hanya punya
> satu utas, juga dengan `serentak`, jadi **setiap login memblokir server
> ~0,8 detik**. Turunkan lewat argumen `iterasi` bila beban menuntut, sadar
> bahwa itu memperlemah pertahanan terhadap pemecahan offline.

`web.perlu_hash_ulang(hash)` → `benar` bila hash dibuat dengan iterasi lebih
rendah dari standar sekarang. Panggil **sesudah** login berhasil, selagi sandi
mentah masih di tangan, lalu simpan hash baru — biaya naik bertahap tanpa
reset massal.

`web.wajib_peran(toko, ["admin"])` mengembalikan penjaga seperti
`wajib_csrf`:

| Keadaan | Jawaban |
|---|---|
| belum masuk / sesi mati | **401** `perlu masuk` |
| sudah masuk, peran tidak termasuk | **403** `tidak berhak` |
| berhak | `kosong` — lanjutkan |

401 dan 403 sengaja dibedakan: 401 berarti "masuk dulu", 403 berarti
"percuma mencoba lagi".

`web.PembatasPercobaan(maks, jeda, maks_catatan)` melambatkan tebakan beruntun:

```indonesiaku-takjalan
variabel batas = web.PembatasPercobaan(5, 300)

jika batas.terkunci(nama) {
    kembalikan web.teks(429, "terlalu banyak percobaan")
}
# ... verifikasi ...
batas.gagal(nama)      # saat salah
batas.berhasil(nama)   # saat benar, hitungan dikosongkan
```

**Periksa `terkunci()` sebelum memanggil `periksa_sandi()`**, bukan sesudah:
kalau tidak, penyerang tetap memaksa server menghitung PBKDF2 pada setiap
tebakan. Jeda dihitung sejak kegagalan terakhir, jadi yang terus mencoba tidak
pernah lolos dari kuncian. Kegagalan yang lebih tua dari `jeda` tidak dihitung
lagi. Hitungan ada di memori dan hilang saat server dimulai ulang.

Paling banyak `maks_catatan` kunci disimpan (bawaan 10.000, `0` tanpa batas).
Saat penuh, catatan yang belum terkunci dibuang lebih dulu; kuncian baru ikut
dibuang bila lebih dari 90% catatan sedang terkunci. Kunci teks di atas 64 byte,
juga di dalam tupel, disimpan sebagai hash.

Dua hal yang mudah terlewat saat menulis halaman login:

- **Samakan pesan** untuk "nama tidak dikenal" dan "sandi salah". Pesan yang
  berbeda memberi tahu penyerang nama mana yang benar-benar terdaftar.
- **Samakan juga lamanya.** Bila nama tidak dikenal, tetap panggil
  `periksa_sandi()` dengan hash umpan yang iterasinya sama. Melewatinya membuat
  jawaban datang jauh lebih cepat, dan itu sama jelasnya dengan pesan berbeda:

  ```indonesiaku-takjalan
  variabel HASH_UMPAN = web.hash_sandi("umpan")    # sekali, saat mulai
  variabel cocok = web.periksa_sandi(sandi, HASH_UMPAN jika u == kosong selain u["sandi"])
  jika u == kosong atau tidak cocok { ... }
  ```
- **Panggil `toko.putar(sid)` sesudah login berhasil** untuk menutup *session
  fixation*.

Argon2id belum tersedia: ia menuntut pustaka C pihak ketiga, sedangkan proyek
ini hanya bergantung pada libc dan mbedTLS. PBKDF2 dengan 600k iterasi adalah
pilihan sadar, bukan kelalaian.

#### Pengalihan sesudah formulir

`web.alihkan("/")` menjawab dengan **303** dan header `Location`. Dipakai
sesudah POST diproses, supaya menyegarkan halaman tidak mengirim ulang
formulir yang sama (pola POST-redirect-GET).

303, bukan 302: 303 mewajibkan peramban memakai GET pada tujuan, sedangkan
302 secara historis diperlakukan berbeda-beda untuk POST.

#### CORS: siapa boleh membaca jawaban kita

Peramban memblokir skrip dari asal lain membaca respons kita, kecuali kita
mengizinkannya. `app.cors()` menyebutkan siapa:

```indonesiaku-takjalan
app.cors(["https://situs-saya.id"], benar)   # benar = izinkan kredensial
```

Asal yang tidak terdaftar tidak mendapat header CORS sama sekali, dan
peramban menolak memberikan isinya kepada pemanggil.

**`"*"` ditolak, bukan didukung.** Ia melumpuhkan pertahanan bawaan peramban,
dan menurut spesifikasi Fetch `*` bahkan tidak sah bersama kredensial — jadi
aplikasi berkuki sesi justru tidak terlayani olehnya. Respons memantulkan asal
pemohon, satu-satunya bentuk yang sah bila kuki ikut dikirim.

`Vary: Origin` selalu disertakan. Tanpa itu, cache perantara dapat menyimpan
respons yang mengizinkan satu asal lalu menyajikannya kepada asal lain —
kebocoran lintas-asal lewat cache, bukan lewat kode.

Permintaan `OPTIONS` dari asal terdaftar dijawab **204** beserta
`Allow-Methods`, `Allow-Headers`, dan `Max-Age`, tanpa memanggil rute.
Peramban mengirimnya sebelum setiap `PUT`/`DELETE` atau permintaan
ber-header kustom.

#### Alamat klien di belakang proxy

Aplikasi di belakang Nginx melihat semua koneksi datang dari `127.0.0.1`.
Alamat sebenarnya ada di `X-Forwarded-For` — tetapi header itu dikirim klien,
jadi siapa pun dapat menuliskan apa saja di sana.

```indonesiaku-takjalan
app.proxy_tepercaya(["127.0.0.1"])
# lalu di penangan:
req["alamat"]
```

Header itu dipercaya **hanya** bila koneksinya memang datang dari alamat yang
terdaftar. Tanpa `proxy_tepercaya()`, `X-Forwarded-For` diabaikan sepenuhnya
dan `req["alamat"]` selalu alamat soket — aman secara bawaan.

Yang diambil adalah entri **paling kanan** yang bukan proxy tepercaya. Entri
paling kiri ditulis klien dan dapat dipalsukan; yang kanan ditambahkan proxy
kita sendiri. Memakai yang kiri adalah kesalahan klasik: penyerang cukup
mengganti alamat palsunya setiap kali gagal, dan pembatas percobaan di atas
tidak pernah mengunci siapa pun.

Builtin `soket_alamat_peer(soket)` mengembalikan alamat ujung lain sebuah
koneksi, dan inilah yang membuat pemeriksaan di atas mungkin.

**Yang sengaja tidak ada:** pola wildcard asal (`https://*.situs.id`) dan
rentang CIDR untuk proxy. Pencocokan subdomain mudah salah tulis dan menjadi
lubang; daftar eksplisit cukup sampai ada kebutuhan nyata.

#### Observability: health, readiness, metrics, ID permintaan

`app.pantau()` menyalakan observability minimum untuk server yang jalan
24/7 di belakang reverse proxy atau orchestrator:

```indonesiaku
impor web

app = web.Aplikasi()
app.pantau(periksa_siap = fungsi() { kembalikan benar })   # mis. db "SELECT 1"
app.rute("GET", "/", fungsi(req) {
    kembalikan web.teks(200, "permintaan " + req["id"])
})

res = app.tangani("GET /health HTTP/1.1\r\nHost: x\r\n\r\n")
cetak(potong(res, 0, 15))                     # HTTP/1.1 200 OK
cetak("X-Request-ID" dalam res)               # benar
cetak("indk_http_permintaan_total" dalam app.metrik_teks())   # benar
```

| Rute (bawaan) | Jawaban |
|---|---|
| `GET /health` | Liveness: selalu `200` `{"status":"ok"}` selama gelung melayani. Sengaja tidak memeriksa apa pun yang mahal |
| `GET /ready` | Readiness: `200` `{"status":"ok"}` bila `periksa_siap()` bernilai benar (atau tidak diberikan), `503` `{"status":"tidak siap"}` bila salah **atau menaikkan galat** — detail galat hanya ke log pencatat `web`, tidak ke klien |
| `GET /metrics` | Format teks Prometheus 0.0.4 |

Jalur bisa diganti (`pantau(kesehatan = "/hidup")`) atau dimatikan dengan
`kosong`; jalur yang tidak diawali `/` dan pemanggilan `pantau()` kedua kali
ditolak dengan `GalatWeb`.

**Metrics** yang tersedia:

| Nama | Jenis | Isi |
|---|---|---|
| `indk_http_permintaan_total{metode,status}` | counter | Permintaan yang dijawab. Metode di luar GET/HEAD/POST/PUT/PATCH/DELETE/OPTIONS digabung jadi `LAIN` |
| `indk_http_durasi_detik` | histogram | Durasi nyata `tangani()`, termasuk waktu menunggu, bucket bawaan Prometheus (5 ms – 10 s); p50/p95 lewat `histogram_quantile()` |
| `indk_http_koneksi_aktif` | gauge | Koneksi yang sedang dilayani. Hanya ada selama `app.jalankan()` berjalan dengan `serentak` lebih dari 1 |
| `indk_mulai_detik` | gauge | Waktu `pantau()` dipanggil — tanda proses baru restart |

Path **tidak** dijadikan label: tiap `/todos/123` akan menjadi deret waktu
baru tanpa batas. Error rate dihitung dari label `status` (mis. `5..`).

**ID permintaan.** Setiap permintaan mendapat `req["id"]` (16 digit heks
dari `acak_bita`) — juga tanpa `pantau()`, jadi penangan selalu bisa
mencatatnya. Dengan `pantau()`, ID itu dikirim balik sebagai header
`X-Request-ID`, dan baris log `app.jalankan()` membawa field `request_id`.
`X-Request-ID` kiriman luar dipakai **hanya** dari `proxy_tepercaya()` dan
hanya bila 1–64 karakter `[A-Za-z0-9._-]`, sehingga nginx dapat meneruskan
`$request_id`-nya tetapi klien tidak dapat menyuntikkan baris log.

**Batas yang jujur:**

- Rute ini rute biasa, jadi middleware ikut berlaku — dan `/metrics` **tidak
  punya autentikasi sendiri**. Batasi lewat reverse proxy
  (`location /metrics { allow 10.0.0.0/8; deny all; }`) atau middleware.
- Satu utas: `/metrics` dan `/ready` dilayani bergiliran dengan permintaan
  pengguna, jadi `periksa_siap` harus cepat.
- Counter ada di memori proses: hilang saat restart (Prometheus menangani ini
  lewat `rate()`).
- Belum ada graceful shutdown lewat SIGTERM dan belum ada tracing
  terdistribusi.

#### Contoh utuh: `examples/catatan_app.idk`

Semua potongan di atas baru terasa gunanya saat disatukan. `catatan_app.idk`
adalah CRUD catatan dengan login dan dua peran, memakai basis data (Fase 10),
HTTP (Fase 11), templat (Fase 12), dan keamanan (Fase 13) sekaligus:

```
indk examples/catatan_app.idk 8090
# admin / rahasia123  (boleh menghapus catatan siapa pun)
# budi  / rahasia123  (hanya catatannya sendiri)
```

Lima hal yang mudah terlewat, dan karena itu ditulis eksplisit di sana:

1. **Tiap formulir membawa `_csrf`** — termasuk formulir keluar. Tombol
   "keluar" berupa `<form method=post>`, bukan tautan, karena GET tidak boleh
   mengubah keadaan.
2. **`toko.putar()` dipanggil sesudah sandi terverifikasi**, bukan sebelum.
3. **Kepemilikan diperiksa ulang di `/hapus`.** Menyembunyikan tombol hanya
   kenyamanan tampilan — siapa pun dapat mengirim POST langsung.
4. **Parameter SQL terikat (`?`)**, tidak pernah disambung ke dalam query.
5. **Sandi diperiksa walau namanya tidak dikenal**, terhadap hash umpan, supaya
   lama jawabannya sama.

`tests/keamanan_app.sh` menyerang aplikasi ini lewat HTTP sungguhan: session
fixation, CSRF lintas situs, penghapusan milik pengguna lain, XSS tersimpan,
SQL injection, enumerasi nama pengguna (pesan dan lama jawaban), dan kuncian
brute force.

#### Contoh lebih besar: `examples/administrasi_mahasiswa/`

Administrasi mahasiswa dengan tiga peran, formulir tervalidasi, pencarian
berhalaman, dan unggah dokumen. Tidak ada akun bawaan; buat dulu satu admin,
sandinya dibaca dari masukan standar:

```
indk examples/administrasi_mahasiswa/utama.idk buat-pengguna budi admin
indk examples/administrasi_mahasiswa/utama.idk jalankan 8095
```

Di belakang reverse proxy TLS, isi `ADMINISTRASI_HTTPS=1` (kuki `Secure`) dan
`ADMINISTRASI_PROXY=127.0.0.1` (alamat proxy). Tanpa yang kedua, semua
pengunjung tampak beralamat sama, jadi lima sandi salah dari satu orang
mengunci akun itu untuk semua. Sesi disimpan di memori dan hilang saat server
dimulai ulang.

#### Contoh REST API: `examples/api_perpustakaan/`

Buku dan peminjaman lewat JSON, dengan token, tiga peran, halaman, saringan,
dan galat yang seragam. Tidak ada akun atau token bawaan:

```
indk examples/api_perpustakaan/utama.idk pengguna ayu admin
indk examples/api_perpustakaan/utama.idk token ayu 30
indk examples/api_perpustakaan/utama.idk jalankan
curl -H "Authorization: Bearer TOKEN" "http://127.0.0.1:8096/v1/buku?urut=-tahun&halaman=1"
```

`token` mencetak token satu kali; basis data hanya menyimpan hash-nya. Bawaannya
SQLite. Untuk PostgreSQL isi `PERPUSTAKAAN_JENIS=postgres` dan
`PERPUSTAKAAN_PG_*`; daftar lengkapnya di awal `utama.idk`. Pasang reverse proxy
TLS di depannya (bab 8), karena token dikirim di setiap permintaan.

#### Contoh otomasi server: `examples/otomasi_server/`

Cadangan terenkripsi untuk direktori dan basis data SQLite, dengan retensi,
pemulihan, jadwal, serta pengiriman lewat FTPS dan unduhan lewat HTTPS. Cara
memasangnya ada di [bab 8](08_DEPLOYMENT.md), §8.13.


Digunakan oleh `examples/todo_server.idk` — REST API Todo-list berbasis HTTP
di atas soket TCP.

#### Klien: `http_ambil`

Padanan `urllib.request.urlopen`/`requests.get`, khusus `http://`:

```python
impor "pustaka/http.idk"

r = http_ambil("http://127.0.0.1:8080/todos")
cetak(r.status, r.ok(), r.kepala["content-type"])   # 200 benar application/json
cetak(r.badan)

r = http_ambil("http://127.0.0.1:8080/todos", "POST",
               {"Content-Type": "application/json"}, "{\"teks\":\"Beli kopi\"}")
r.periksa()   # GalatJaringan bila status 4xx/5xx
```

`Respons` punya `url`, `status` (bulat), `alasan` (`"Not Found"`), `kepala`
(kamus, **nama header huruf kecil**), dan `badan` (teks). Sama seperti
`requests`, status 4xx/5xx **bukan** galat — `ok()` memberi `salah`, dan
`periksa()` baru melempar `GalatJaringan`. Host yang tidak ditemukan atau
koneksi yang ditolak menjadi `GalatOS` dari `soket_sambung`.

```indonesiaku
impor "pustaka/http.idk"

cetak(http_urai_url("http://contoh.id:8080/a?b=1#c"))   # ["contoh.id", 8080, "/a?b=1", salah]
cetak(http_urai_url("https://contoh.id/"))              # ["contoh.id", 443, "/", benar]
```

**HTTPS didukung sejak 1.5.0.** Verifikasi sertifikat selalu aktif dan tidak
bisa dimatikan: sertifikat kedaluwarsa, nama host tidak cocok, atau penerbit
tak dikenal menaikkan `GalatOS` dengan pesan yang menyebut sebabnya. Daftar CA
diambil dari `INDK_CA_BUNDLE` bila disetel, selain itu dari jalur sistem yang
umum; bila tak satu pun ditemukan, koneksi **gagal** alih-alih diam-diam
melewati verifikasi. Di Windows, mbedTLS tidak membaca Certificate Store, dan jalur PEM gaya Unix
di atas umumnya tidak ada — setel `INDK_CA_BUNDLE` ke berkas bundel CA
(mis. `cacert.pem`) bila HTTPS gagal dengan pesan "tidak menemukan bundel CA
sistem". (Catatan: biner MinGW yang dijalankan lewat Wine tetap menemukan
jalur Unix tersebut, jadi pengujian Wine tidak membuktikan perilaku Windows
asli.)

Batasan lain: permintaan dikirim sebagai HTTP/1.0, sehingga server tidak mengirim `chunked` dan badan dibaca sampai
koneksi ditutup; tidak ada pengalihan (redirect) otomatis maupun **batas
waktu** (server yang diam membuat program menunggu); url dengan nama pengguna
(`user@host`) atau alamat IPv6 berkurung (`[::1]`) belum didukung. CR/LF di
url, metode, atau header ditolak dengan `GalatJaringan` supaya tidak bisa
menyisipkan header. Di playground (`--sandbox`) koneksi keluar ditolak.

**Pengalihan.** `http_ambil()` mengikuti `301`, `302`, `303`, `307`, dan `308`
sampai lima lompatan. `303` selalu dilanjutkan dengan `GET` tanpa badan;
`307`/`308` mempertahankan metode dan badan. `301`/`302` juga mempertahankan
metode — peramban mengubahnya menjadi `GET`, tetapi itu kekeliruan historis
yang justru melahirkan `307`/`308`.

Header `Authorization`, `Cookie`, dan `Proxy-Authorization` hanya ikut selama
skema, host, dan port tujuannya sama; begitu berpindah, ketiganya dibuang untuk
sisa rantai. Header rahasia dengan nama lain (mis. `X-Api-Key`) tetap ikut:
pakai `maks_pengalihan=0` bila Anda mengirimnya. Penurunan dari `https` ke
`http` selalu ditolak.

`.url` pada hasil berisi URL **terakhir**, bukan yang diminta:

```indonesiaku-takjalan
variabel r = http_ambil("http://contoh.id/lama")
cetak(r.status)   # 200, bukan 301
cetak(r.url)      # alamat setelah pengalihan

# Jangan ikuti, lihat respons aslinya:
cetak(http_ambil("http://contoh.id/lama", "GET", kosong, "", 0).status)   # 301
```

Rantai yang berputar atau melewati batas lompatan menimbulkan
`GalatJaringan` yang menyebutkan rantai URL-nya. Pengalihan tanpa header
`Location` dikembalikan apa adanya — itu server yang melanggar spesifikasi,
dan Anda berhak melihatnya.

### 2.7 `pustaka/koleksi.idk` — wadah data

Padanan `collections` Python. Di-`impor` sebagai **modul** bernamespace, jadi
nama di dalamnya tidak perlu awalan:

```indonesiaku
impor koleksi
dari koleksi impor Penghitung, KamusBawaan, Antrian

c = Penghitung("abracadabra")
cetak(c["a"], c["z"])            # 5 0  -- kunci absen = 0
cetak(c.paling_umum(2))           # [["a", 5], ["b", 2]]
cetak(terurut(c.ke_daftar()))     # ["a", "b", "c", "d", "r"]

kb = KamusBawaan(daftar)          # nilainya daftar baru tiap kunci baru
tambah(kb["buah"], "apel")
cetak(kb["buah"], kb["sayur"])  # ["apel"] []

q = Antrian([1, 2, 3])
q.tambah_kiri(0)
cetak(q.ambil_kanan(), q.daftar())  # 3 [0, 1, 2]
```

| Nama | Deskripsi |
|------|-----------|
| `Penghitung(urutan=kosong)` | Pencacah ala `Counter`. `c[k]` = hitungan (0 bila absen), `paling_umum(n)`, `total()`, `kunci()`, `nilai()`, `tambah(v, n=1)`, `kurang(v, n=1)`, `tambah_banyak(urutan)`, `ke_daftar()`; operator `+` dan `-`; `==` mengabaikan urutan |
| `KamusBawaan(pabrik)` | Kamus dengan nilai bawaan ala `defaultdict`. `kb[k]` memanggil `pabrik()` saat kunci absen lalu menyimpannya; `ambil(k, bawaan=kosong)` **tidak** membuat nilai baru |
| `KamusBerurut` | Alias `kamus` biasa — kamus diIndonesiaku sudah berurut penyisipan |
| `Antrian(urutan=kosong, maks_panjang=kosong)` | Antrian dua ujung ala `deque`: `tambah_kiri`, `tambah_kanan`, `ambil_kiri`, `ambil_kanan`, `putar(n=1)`, `daftar()`, `panjang()`. `maks_panjang` membuang ujung yang berlawanan saat penuh |

`tupel_bernama` (namedtuple) belum ada: membuat konstruktor dengan jumlah
bidang dinamis butuh fungsi variadik (`*args`), yang belum didukung bahasa.

### 2.8 `pustaka/statistik.idk` — statistik dasar

```indonesiaku
impor statistik
cetak(statistik.rata_rata([1, 2, 3, 4]))   # 2.5
cetak(statistik.median([1, 2, 3, 4]))      # 2.5
cetak(statistik.modus("aabbbc"))           # b
cetak(statistik.kuantil([1, 2, 3, 4]))     # [1.25, 2.5, 3.75]
```

| Fungsi | Deskripsi |
|--------|-----------|
| `rata_rata(urutan)` | Rata-rata (`mean`) |
| `median(urutan)` | Nilai tengah; rata-rata dua tengah bila genap |
| `modus(urutan)` | Nilai paling sering; seri dimenangkan yang muncul lebih dulu |
| `varians(urutan)` / `simpangan_baku(urutan)` | **Sampel** (bagi `n-1`), seperti `statistics.variance` |
| `varians_populasi` / `simpangan_baku_populasi` | Populasi (bagi `n`) |
| `kuantil(urutan, n=4)` | `n-1` titik potong, metode *exclusive* seperti `statistics.quantiles` |

Urutan kosong (atau data kurang dari dua untuk sebaran) menaikkan
`GalatStatistik` yang membawa `.pesan` dan bisa ditangkap:

```indonesiaku
impor statistik
dari statistik impor GalatStatistik
coba {
    statistik.rata_rata([])
} kecuali GalatStatistik sebagai e {
    cetak(e.pesan)                 # rata_rata: urutan kosong
}
```

### 2.9 `pustaka/iterasi.idk` — alat iterasi

Padanan `itertools`. Karena bahasa belum punya generator (Fase 5), semuanya
**eager**: mengembalikan daftar, bukan iterator malas. Karena itu fungsi yang
di Python tak hingga (`hitung_naik`, `putar_ulang`, `ulangi`) mewajibkan
jumlah elemennya.

```indonesiaku
impor iterasi
cetak(iterasi.akumulasi([1, 2, 3, 4]))        # [1, 3, 6, 10]
cetak(iterasi.berpasangan([1, 2, 3]))         # [[1, 2], [2, 3]]
cetak(iterasi.rangkai([[1, 2], [3]]))         # [1, 2, 3]
cetak(iterasi.kombinasi([1, 2, 3], 2))        # [[1, 2], [1, 3], [2, 3]]
```

Isi: `hitung_naik`, `ulangi`, `putar_ulang`, `cabang`, `akumulasi`, `rangkai`,
`saring_dengan`, `ambil_selama`, `lewati_selama`, `saring_salah`,
`kelompokkan`, `iris`, `berpasangan`, `kelompok_per`, `peta_bintang`,
`pasangkan_terpanjang`, `produk`, `permutasi`, `kombinasi`,
`kombinasi_berulang`.

Dua penyesuaian karena bahasa belum punya `*args`: `rangkai` dan `produk`
menerima **satu daftar urutan** (`rangkai([[1], [2]])`, bukan
`rangkai([1], [2])`), dan `peta_bintang(f, urutan)` meneruskan tiap elemen
utuh ke `f` (Python membongkarnya jadi beberapa argumen).

### 2.10 `pustaka/fungsional.idk` — alat fungsional

```indonesiaku
impor fungsional
cetak(fungsional.lipat(fungsi(a, b) { kembalikan a + b }, [1, 2, 3, 4]))  # 10
orang = [["Budi", 80], ["Ani", 95]]
cetak(fungsional.urutkan_dengan(orang, fungsi(o) { kembalikan o[1] }))
# [["Budi", 80], ["Ani", 95]]
```

| Fungsi | Deskripsi |
|--------|-----------|
| `lipat(f, urutan, awal=kosong)` | Reduksi kiri (`functools.reduce`). Tanpa `awal`, elemen pertama jadi nilai awal; urutan kosong lalu menaikkan `GalatFungsional` |
| `parsial(f, arg_depan)` | `arg_depan` adalah **daftar**; mengembalikan fungsi satu argumen `g(x) = f(arg_depan..., x)` |
| `urutkan_dengan(urutan, kunci)` | Daftar baru terurut berdasar `kunci(nilai)`, stabil seperti `sorted(key=...)` |
| `urutkan_dengan_banding(urutan, banding)` | Terurut memakai pembanding tiga arah `banding(a, b)` (`< 0`, `0`, `> 0`) |
| `banding_ke_kunci(banding)` | Kelas pembungkus ala `cmp_to_key`; bungkus tiap nilai lalu serahkan ke `terurut` |

`@cache_lru` dan `urutan_lengkap` belum ada: masing-masing butuh fungsi
variadik dan penyuntikan metode ke kelas saat runtime.

### 2.11 `pustaka/salin.idk` — penyalinan

```indonesiaku
impor salin
asal = {"x": [1]}
salinan = salin.salin_dalam(asal)
tambah(salinan["x"], 2)
cetak(asal["x"], salinan["x"])     # [1] [1, 2]
```

| Fungsi | Deskripsi |
|--------|-----------|
| `salin(x)` | Salinan **dangkal** untuk daftar/kamus/himpunan; nilai lain dikembalikan apa adanya. Elemen di dalamnya masih dibagi |
| `salin_dalam(x)` | Salinan **rekursif** untuk daftar/kamus/himpunan/tupel; struktur bersiklus aman. Objek buatan sendiri dikembalikan apa adanya |

> Hati-hati: `dari salin impor salin` menimpa nama modul dengan fungsinya,
> persis seperti `from copy import copy` di Python. Pakai alias bila butuh
> keduanya: `dari salin impor salin sebagai kopi`.

### 2.12 Catatan: objek ber-`_iter_` dan fungsi urutan

Objek dengan metode `_iter_` sudah bisa dipakai di `untuk ... dalam` dan
`panjang()`, tetapi **belum** dikenali `daftar()`, `tupel()`, `terurut()`,
`jumlah()`, dan `semua()`. Untuk itu, kelas di modul ini menyediakan
`ke_daftar()`/`daftar()` sehingga Anda menulis:

```indonesiaku
dari koleksi impor Penghitung
c = Penghitung("abracadabra")
cetak(terurut(c.ke_daftar()))     # ["a", "b", "c", "d", "r"]
cetak(jumlah(c.nilai()))          # 11
```

---

Lihat contoh lengkap di folder `examples/` (mis. `pustaka_teks.idk`,
`pustaka_daftar.idk`, `pustaka_koleksi.idk`, `pustaka_statistik.idk`,
`pustaka_iterasi.idk`, `pustaka_fungsional.idk`, `pustaka_salin.idk`,
`berkas.idk`, `konversi.idk`, `json_pakai.idk`, `todo_demo.idk`,
`todo_server.idk`, `http_pakai.idk`).

---

### 2.13 `pustaka/jalur.idk` — jalur berkas

Padanan `os.path` Python untuk **mengolah jalur sebagai teks**: menggabung,
memecah, mengambil ekstensi, dan merapikan jalur. Hasilnya persis
`posixpath` Python. Hanya `/` yang memisahkan bagian jalur, di semua sistem
operasi, sehingga program yang sama memberi hasil yang sama di Windows,
Linux, dan macOS. Windows sendiri menerima `/`.

```indonesiaku
impor jalur
dari jalur impor gabung, pisah_ekstensi

cetak(gabung("data", "2026", "laporan.csv"))   # data/2026/laporan.csv
cetak(gabung("data", "/etc", "passwd"))         # /etc/passwd
cetak(jalur.nama_dasar("/rumah/budi/a.txt"))    # a.txt
cetak(jalur.nama_direktori("/rumah/budi/a.txt"))  # /rumah/budi
cetak(pisah_ekstensi("arsip.tar.gz"))           # ("arsip.tar", ".gz")
cetak(pisah_ekstensi(".bashrc"))                # (".bashrc", "")
cetak(jalur.normalisasi("a/./b//c/../d"))       # a/b/d
cetak(jalur.dari_windows("C:\\data\\a.txt"))    # C:/data/a.txt

# Ganti ekstensi setiap berkas:
untuk nama dalam ["foto/a.png", "foto/b.jpeg"] {
    akar, ekst = pisah_ekstensi(nama)
    cetak(akar + ".webp")                      # foto/a.webp, lalu foto/b.webp
}
```

| Nama | Deskripsi |
|------|-----------|
| `gabung(a, b, ...)` | `os.path.join`: sampai enam bagian; bagian yang diawali `/` membuang bagian sebelumnya |
| `gabung_semua(daftar)` | Seperti `gabung` untuk daftar bagian berapa pun panjangnya |
| `pisah(j)` | Tupel `(kepala, ekor)`: semua kecuali bagian terakhir, dan bagian terakhir |
| `nama_dasar(j)` / `nama_direktori(j)` | Bagian terakhir / semua kecuali bagian terakhir (`basename` / `dirname`) |
| `pisah_ekstensi(j)` / `ekstensi(j)` | Tupel `(akar, ekstensi)` / ekstensi saja termasuk titiknya; titik di awal nama bukan ekstensi |
| `normalisasi(j)` | Buang `.` dan `//`, selesaikan `..` (`os.path.normpath`) |
| `adalah_absolut(j)` | `benar` bila diawali `/` |
| `dari_windows(j)` | Ganti setiap `\` dengan `/` |
| `pemisah` | Konstanta `"/"` |
| `ada(j)` | `benar` bila ada berkas **atau** direktori di `j` (`os.path.exists`) |
| `adalah_berkas(j)` / `adalah_direktori(j)` | Jenis isi jalur (`isfile` / `isdir`) |
| `ukuran(j)` / `waktu_ubah(j)` | Ukuran dalam byte / waktu terakhir diubah dalam detik sejak 1970 (`getsize` / `getmtime`) |
| `absolut(j)` | Jalur absolut yang dinormalkan, selalu dengan `/` (`abspath`) |

`gabung` menerima paling banyak enam bagian karena bahasa ini belum punya
fungsi variadik; untuk lebih banyak, pakai `gabung_semua([...])`.
`ukuran`/`waktu_ubah` pada jalur yang tidak ada menghasilkan `GalatJalur`,
turunan `GalatOS`. Isi direktori dan direktori kini ada di fungsi bawaan
`isi_direktori` dan `direktori_kini` (bagian 1.11).

### 2.14 `pustaka/pola.idk` — ekspresi reguler

Padanan `re` Python: mencari, mengambil, mengganti, dan memecah teks
berdasarkan pola.

```indonesiaku
impor pola
dari pola impor GalatPola

m = pola.cari("(\\d{3})-(\\d+)", "telepon: 021-5550123")
cetak(m.grup(), m.grup(1), m.grup(2))      # 021-5550123 021 5550123
cetak(m.rentang(), m[1])                   # (9, 20) 021

cetak(pola.cari_semua("\\d+", "3 apel, 12 jeruk"))       # ["3", "12"]
cetak(pola.cari_semua("(\\w+)=(\\d+)", "a=1, b=22"))      # [("a", "1"), ("b", "22")]
cetak(pola.ganti("\\s+", " ", "terlalu    banyak   spasi"))  # terlalu banyak spasi
cetak(pola.ganti("(\\w+)@(\\w+)", "\\2 (\\1)", "budi@rumah"))  # rumah (budi)
cetak(pola.pisah("[,;]\\s*", "a, b;c;  d"))              # ["a", "b", "c", "d"]

# Grup bernama:
t = pola.cari("(?P<tahun>\\d{4})-(?P<bulan>\\d{2})", "2026-10")
cetak(t.grup("tahun"), t.kamus_grup())    # 2026 {"tahun": "2026", "bulan": "10"}

# Pengganti berupa fungsi:
fungsi kali_dua(m) {
    kembalikan ke_teks(ke_angka(m.grup()) * 2)
}
cetak(pola.ganti("\\d+", kali_dua, "3 apel dan 12 jeruk"))  # 6 apel dan 24 jeruk

# Pola dipakai berulang? Kompilasi sekali.
vokal = pola.kompilasi("[aiueo]", pola.ABAIKAN_KAPITAL)
cetak(vokal.cari_semua("IndONEsia"))     # ["I", "O", "E", "i", "a"]

coba {
    pola.kompilasi("(a")
} kecuali GalatPola sebagai e {
    cetak("pola salah:", e.pesan)
}
```

Di dalam teks Indonesiaku, `\` harus ditulis `\\`, jadi pola `\d+` ditulis
`"\\d+"`.

**Fungsi modul** (semuanya juga tersedia sebagai metode objek `Pola` hasil
`kompilasi`, tanpa argumen pola):

| Nama | Deskripsi |
|------|-----------|
| `kompilasi(pola, bendera=0)` | Objek `Pola` untuk dipakai berulang |
| `cari(pola, teks, bendera=0)` | `Cocokan` pertama di mana pun, atau `kosong` (`re.search`) |
| `cocok(pola, teks, bendera=0)` | Cocokan yang harus dimulai di awal teks (`re.match`) |
| `cocok_penuh(pola, teks, bendera=0)` | Cocokan yang harus meliputi seluruh teks (`re.fullmatch`) |
| `cari_semua(pola, teks, bendera=0)` | Daftar semua cocokan: teks bila tanpa grup, isi grup bila satu grup, tupel grup bila lebih (`re.findall`) |
| `iter_cari(pola, teks, bendera=0)` | Daftar objek `Cocokan` (`re.finditer`) |
| `ganti(pola, pengganti, teks, jumlah=0, bendera=0)` | Ganti cocokan; `pengganti` berupa teks (`\1`, `\g<nama>`, `\g<0>`) atau fungsi yang menerima `Cocokan` (`re.sub`) |
| `ganti_n(...)` | Seperti `ganti`, tetapi mengembalikan tupel `(teks_baru, banyak_penggantian)` |
| `pisah(pola, teks, maks=0, bendera=0)` | Pecah teks di setiap cocokan; isi grup ikut dimasukkan (`re.split`) |
| `lolos(teks)` | Beri `\` pada karakter khusus agar teks dicari apa adanya (`re.escape`) |

**Objek `Cocokan`:** `grup(g=0)` (nomor atau nama; `kosong` bila grup tidak
ikut cocok), `m[g]`, `grup_semua(bawaan=kosong)`, `kamus_grup()`,
`awal(g=0)`, `akhir(g=0)`, `rentang(g=0)`. Posisi dihitung **per karakter**,
bukan per byte, sama seperti indeks teks di bahasa ini.

**Bendera:** `pola.ABAIKAN_KAPITAL`, `pola.MULTIBARIS` (`^`/`$` di setiap
baris), `pola.TITIK_SEMUA` (`.` juga cocok dengan baris baru). Gabungkan
dengan `|`: `pola.ABAIKAN_KAPITAL | pola.MULTIBARIS`.

**Sintaks pola** sama dengan Python: `.`, `[abc]`, `[^0-9]`, `\d \w \s` dan
kebalikannya, `\b`, `^ $`, `* + ? {m,n}` beserta versi malasnya (`*?`),
grup `( )`, `(?: )`, `(?P<nama> )`, dan alternatif `|`.

Yang perlu diketahui:

- **Tidak ada pola yang membuat program macet.** Mesinnya bekerja dalam
  waktu linear terhadap panjang teks, jadi pola seperti `(a*)*b` yang
  membuat banyak mesin regex lain berjalan bertahun-tahun di sini selesai
  seketika.
- Karena itu, fitur yang membutuhkan penelusuran mundur **tidak didukung**
  dan ditolak dengan `GalatPola`: *backreference* (`\1` di dalam pola),
  *lookaround* (`(?=...)`, `(?!...)`), dan kuantifier posesif (`a++`).
  `\1` di dalam **teks pengganti** `ganti` tetap boleh.
- `\d`, `\w`, `\s`, `\b`, dan `ABAIKAN_KAPITAL` hanya mengenal huruf dan angka
  ASCII, seperti bendera `re.ASCII` di Python: `\w` tidak cocok dengan `é`.
- Tangkap galatnya dengan `dari pola impor GalatPola` lalu
  `kecuali GalatPola`; bentuk `kecuali pola.GalatPola` belum didukung.

### 2.15 `pustaka/opsi.idk` — argumen baris perintah

Padanan `argparse` Python. Daftarkan argumen yang diharapkan, lalu `urai()`
membaca daftar global `argumen` dan mengembalikan objek dengan satu atribut
per argumen.

```indonesiaku-takjalan
# hitung.idk
dari opsi impor PenguraiArgumen

p = PenguraiArgumen("hitung", "Menghitung baris berkas.")
p.tambah_argumen("berkas", bantuan = "berkas yang dihitung")
p.tambah_argumen("--jumlah", pendek = "-j", bawaan = 1, jenis_nilai = "bulat", bantuan = "berapa kali")
p.tambah_argumen("--verbose", pendek = "-v", aksi = "hitung")
a = p.urai()
cetak(a.berkas, a.jumlah, a.verbose)
```

```text
$ indk hitung.idk data.txt -j 3 -vv
data.txt 3 2
$ indk hitung.idk -h
pemakaian: hitung [-h] [-j JUMLAH] [-v] berkas

Menghitung baris berkas.

argumen posisi:
  berkas                berkas yang dihitung

opsi:
  -h, --bantuan         tampilkan bantuan ini lalu keluar
  -j, --jumlah JUMLAH   berapa kali
  -v, --verbose
$ indk hitung.idk data.txt --jumlah x
pemakaian: hitung [-h] [-j JUMLAH] [-v] berkas
hitung: galat: argumen --jumlah: nilai bulat tidak sah: "x"
```

Seperti `argparse`, `-h`/`--bantuan` mencetak bantuan lalu keluar dengan
kode 0, dan argumen yang salah mencetak pemakaian serta pesan galat ke
stderr lalu keluar dengan kode 2. Dengan `keluar_saat_galat = salah`
(`exit_on_error=False`), galat pemakaian menjadi `GalatOpsi` yang bisa
ditangkap — berguna untuk menguji, dan daftar argumen boleh diberikan
langsung ke `urai`:

```indonesiaku
dari opsi impor PenguraiArgumen, GalatOpsi

p = PenguraiArgumen("salin", keluar_saat_galat = salah)
p.tambah_argumen("sumber")
p.tambah_argumen("--paksa", pendek = "-p", aksi = "benar")
p.tambah_argumen("--mode", pilihan = ["cepat", "teliti"], bawaan = "cepat")
p.tambah_argumen("--tag", aksi = "tambahkan")

a = p.urai(["a.txt", "-p", "--tag", "x", "--tag", "y"])
cetak(a)          # Hasil(sumber="a.txt", paksa=benar, mode="cepat", tag=["x", "y"])
cetak(a["mode"], a.ke_kamus()["paksa"])   # cepat benar

coba {
    p.urai(["a.txt", "--mode", "lambat"])
} kecuali GalatOpsi sebagai e {
    cetak(e.pesan)  # argumen --mode: pilihan tidak sah: "lambat" (pilih dari "cepat", "teliti")
}
```

`tambah_argumen(nama, pendek=, bawaan=, jenis_nilai=, bantuan=, wajib=,
aksi=, pilihan=, metavar=)`:

| Parameter | Arti |
|---|---|
| `nama` | `"berkas"` = argumen posisi (wajib); `"--nama"` = opsi. `-` di nama menjadi `_` di atribut (`--jumlah-baris` → `a.jumlah_baris`) |
| `pendek` | Bentuk satu huruf, mis. `"-j"`. Bendera pendek boleh digabung: `-vq` sama dengan `-v -q` |
| `jenis_nilai` | `"teks"` (bawaan), `"bulat"`, `"desimal"`, atau fungsi pengubah |
| `aksi` | `"simpan"` (bawaan), `"benar"`/`"salah"` (bendera), `"hitung"` (`-vv` → 2), `"tambahkan"` (boleh berulang → daftar) |
| `pilihan` | Daftar nilai yang diizinkan |
| `wajib` | Jadikan opsi wajib diisi |

Didukung juga `--nama=nilai`, `-j3`, angka negatif sebagai nilai (`-j -5`),
dan `--` untuk mengakhiri opsi. Belum didukung: singkatan opsi panjang
(`--jum` untuk `--jumlah`), `nargs`, grup argumen, dan sub-perintah.

### 2.16 `pustaka/log.idk` — pencatatan

Padanan `logging` Python. Bawaannya menulis ke **stderr** dengan format
`LEVEL:nama:pesan`, dan hanya level `PERINGATAN` ke atas yang ditampilkan:

```indonesiaku-takjalan
impor log
log.info("tidak tampil")             # di bawah ambang PERINGATAN
log.peringatan("disk hampir penuh")  # stderr: PERINGATAN:akar:disk hampir penuh
```

`atur(ambang=, format=, berkas=)` (`basicConfig`) mengubah ambang, format,
dan tujuan. Format memakai `{level}`, `{nama}`, `{pesan}`, dan `{waktu}`.

```indonesiaku
impor log

log.atur(ambang = log.INFO, format = "[{level}] {nama}: {pesan}", berkas = "_panduan_log_sementara.txt")
log.info("aplikasi mulai")
db = log.ambil_pencatat("app.db")
db.galat("koneksi putus")
cetak(baca_semua("_panduan_log_sementara.txt"))
# [INFO] akar: aplikasi mulai
# [GALAT] app.db: koneksi putus
hapus_berkas("_panduan_log_sementara.txt")
```

| Nama | Deskripsi |
|------|-----------|
| `debug`, `info`, `peringatan`, `galat`, `kritis` | Catat pesan lewat pencatat akar |
| `DEBUG`, `INFO`, `PERINGATAN`, `GALAT`, `KRITIS` | Level: 10, 20, 30, 40, 50 |
| `ambil_pencatat(nama)` | `Pencatat` bernama; nama sama → objek sama. Bertingkat dengan titik: `"app.db"` mewarisi ambang `"app"` bila ambangnya sendiri belum diatur |
| `Pencatat.atur_ambang(level)` | Ambang khusus pencatat itu |
| `atur(ambang, format, berkas)` | Pengaturan bersama; `berkas = ""` kembali ke stderr; `format = "json"` untuk log terstruktur. Format bukan teks → `GalatLog` |
| `debug(pesan, data)` … `kritis(pesan, data)` | `data` (kamus, opsional) menjadi field tambahan di mode JSON; mode teks mengabaikannya. Bukan kamus → `GalatLog` |

**Log terstruktur (JSON).** `log.atur(format = "json")` menulis satu objek
JSON per baris — siap diurai Loki, ELK, atau `jq`. Kunci baku `waktu`
(waktu lokal `YYYY-MM-DDTHH:MM:SS`), `level`, `modul`, `pesan` selalu ada dan
tidak bisa ditimpa lewat `data`; nilai yang tidak punya bentuk JSON ditulis
sebagai teks alih-alih menggagalkan pencatatan.

```indonesiaku
impor log

log.atur(format = "json", berkas = "_panduan_log_json.txt")
log.peringatan("stok menipis", {"request_id": "9f2c01", "sisa": 3})
cetak(baca_semua("_panduan_log_json.txt"))
# {"waktu":"2026-11-21T10:00:00","level":"PERINGATAN","modul":"akar","pesan":"stok menipis","request_id":"9f2c01","sisa":3}
hapus_berkas("_panduan_log_json.txt")
```

Baris permintaan `app.jalankan()` membawa field `request_id`, `metode`,
`path`, `status`, dan `durasi_ms`. Header dan badan tetap tidak pernah
dicatat.

### 2.17 `pustaka/proses.idk` — menjalankan program lain

Padanan `subprocess.run` Python. Perintah **wajib berupa daftar teks** dan
dijalankan **tanpa shell**, jadi tidak ada injeksi lewat `;` atau `|` dan
tidak ada aturan kutip yang perlu diingat.

```indonesiaku
impor proses

# Program anak kecil: membaca satu baris, mencetaknya dalam huruf besar.
tulis_semua("_panduan_anak_sementara.idk", "cetak(input().huruf_besar())\n")

h = proses.jalankan([jalur_indk(), "_panduan_anak_sementara.idk"], masukan = "halo\n")
cetak(h.kode_keluar, repr(h.keluaran), repr(h.galat))   # 0 "HALO\n" ""
cetak(proses.keluaran([jalur_indk(), "_panduan_anak_sementara.idk"], masukan = "lagi\n"))
# LAGI
hapus_berkas("_panduan_anak_sementara.idk")
```

| Nama | Deskripsi |
|------|-----------|
| `jalankan(perintah, masukan="", periksa=salah)` | Jalankan dan tunggu sampai selesai. Mengembalikan `Hasil` dengan `kode_keluar`, `keluaran` (stdout), `galat` (stderr), dan `perintah`. `masukan` dikirim ke stdin. `periksa=benar` → `GalatProses` bila kode keluar bukan 0 |
| `keluaran(perintah, masukan="")` | Hanya stdout; `GalatProses` bila gagal (`check_output`) |
| `GalatProses` | Punya `.pesan` dan `.hasil` |

Baris baru di keluaran dinormalkan ke `\n` di semua sistem operasi.
Program yang tidak ditemukan menghasilkan `GalatOS`. Belum ada
`batas_waktu` (timeout). Ditolak dengan `GalatIzin` di `indk --sandbox`.

**Berkas `.bat`/`.cmd` di Windows.** Windows selalu menjalankan berkas
batch lewat `cmd.exe`, yang punya aturan kutipnya sendiri: `&` dan `|`
memisahkan perintah, dan `%VAR%` diperluas walau berada di dalam kutip.
Supaya janji "tanpa shell" tetap berlaku, `jalankan` selalu mengutip setiap
argumen untuk berkas batch, dan menolak argumen (juga jalur programnya) yang
memuat `"`, `%`, `!`, atau baris baru dengan `GalatNilai`. Karakter itu
tidak bisa diteruskan ke berkas batch dengan aman. Kalau perlu
melewatkannya, jalankan programnya langsung (`.exe`), bukan lewat berkas
batch. Program biasa (`.exe`) tidak terpengaruh.

### 2.18 `pustaka/bita.idk` — data biner

Bahasa ini belum punya tipe byte tersendiri, jadi **data biner adalah daftar
bulat `0..255`**. Modul `bita` mengubah teks ke byte UTF-8 dan sebaliknya,
serta dari dan ke heksa (padanan `str.encode`/`bytes.decode`/`bytes.hex`).

```indonesiaku
dari bita impor ke_bita, ke_teks, ke_heksa, dari_heksa, GalatBita

cetak(ke_bita("café"))            # [99, 97, 102, 195, 169]
cetak(ke_teks([72, 97, 108, 111]))  # Halo
cetak(ke_heksa(ke_bita("abc")))   # 616263
cetak(ke_teks(dari_heksa("c3a9")))  # é

coba {
    ke_teks([226, 130])
} kecuali GalatBita sebagai e {
    cetak(e.pesan)                # ke_teks: urutan UTF-8 terpotong
}
```

| Nama | Deskripsi |
|------|-----------|
| `ke_bita(teks)` | Daftar byte dari teks apa adanya: UTF-8 untuk teks biasa, byte asli untuk isi biner (mis. berkas unggahan) |
| `ke_teks(data)` | Teks dari daftar byte UTF-8; `GalatBita` bila urutannya tidak sah menurut RFC 3629, seperti `bytes.decode("utf-8")`: byte lanjutan menggantung atau salah, urutan terpotong, bentuk *overlong* (`C0 80`), surrogate `D800..DFFF`, atau kode di atas `U+10FFFF` |
| `ke_heksa(data)` | Teks heksa huruf kecil (`bytes.hex()`) |
| `dari_heksa(teks)` | Daftar byte dari teks heksa (panjang harus genap; `bytes.fromhex`) |
| `baca_berkas(jalur, batas=256 MiB)` | Isi berkas sebagai daftar bita, byte-exact (`open(..., "rb").read()`); `GalatBita` bila lebih dari `batas` |
| `tulis_berkas(jalur, data)` | Tulis daftar bita (atau teks sebagai UTF-8) apa adanya → jumlah bita. `tulis_semua()` hanya menerima teks, jadi gambar, arsip, dan data terkompresi ditulis lewat fungsi ini |
| `paket_bulat(nilai, ukuran, urutan="besar", bertanda=salah)` | Bulat menjadi 1..8 bita (`int.to_bytes`). `urutan`: `"besar"` = big-endian (urutan jaringan), `"kecil"` = little-endian. Nilai yang tidak muat → `GalatBita`, tidak dipotong |
| `urai_bulat(data, urutan="besar", bertanda=salah)` | Kebalikannya (`int.from_bytes`). Delapan bita tak bertanda di atas 2⁶³−1 → `GalatBita` |

```indonesiaku
impor bita

cetak(bita.paket_bulat(1000, 4))                        # [0, 0, 3, 232]
cetak(bita.paket_bulat(1000, 4, "kecil"))               # [232, 3, 0, 0]
cetak(bita.urai_bulat([255, 24], bertanda = benar))     # -232
```

Untuk berkas besar, baca sepotong demi sepotong dengan `aliran` (§2.43).

### 2.19 `pustaka/base64.idk` — Base64

Padanan modul `base64` Python. `enkode` menerima teks (dienkode UTF-8 dulu)
atau daftar byte; `dekode` mengembalikan daftar byte, dan `dekode_teks`
langsung teks. Padding `=` dipertahankan.

```indonesiaku
impor base64

cetak(base64.enkode("Halo"))            # SGFsbw==
cetak(base64.dekode_teks("SGFsbw=="))   # Halo
cetak(base64.dekode("SGFsbw=="))        # [72, 97, 108, 111]
cetak(base64.enkode_url([251, 255]))    # -_8=
```

| Nama | Deskripsi |
|------|-----------|
| `enkode(data)` / `dekode(teks)` / `dekode_teks(teks)` | Base64 standar (`b64encode`/`b64decode`) |
| `enkode_url(data)` / `dekode_url(teks)` / `dekode_url_teks(teks)` | Alfabet aman-URL dengan `-` dan `_` (`urlsafe_b64encode`) |
| `GalatBase64` | Panjang atau karakter base64 tidak sah |

### 2.20 `pustaka/csv.idk` — CSV

Mengurai dan membentuk CSV **sebagai teks** (bukan objek berkas), mengikuti
RFC 4180 dan perilaku modul `csv` Python: kolom yang memuat pemisah, kutip,
atau baris baru diapit kutip ganda, dan `""` berarti satu kutip.

```indonesiaku
impor csv

cetak(csv.urai("nama,catatan\nBudi,\"a,b\"\n"))
# [["nama", "catatan"], ["Budi", "a,b"]]

data = csv.urai_kamus("nama,umur\nBudi,20\nAni,21\n")
cetak(data)    # [{"nama": "Budi", "umur": "20"}, {"nama": "Ani", "umur": "21"}]
cetak(csv.bentuk_kamus(data, ["umur", "nama"]))
# umur,nama
# 20,Budi
# 21,Ani
```

| Nama | Deskripsi |
|------|-----------|
| `urai(teks, pemisah=",", kutip="\"")` | Daftar baris, tiap baris daftar kolom (teks). Baris kosong menjadi `[]`, seperti `csv.reader` |
| `bentuk(baris, pemisah=",", kutip="\"")` | Teks CSV; kutip hanya bila perlu. Nilai bukan teks diubah dengan `ke_teks` |
| `urai_kamus(teks, ...)` | Daftar kamus; baris pertama menjadi header (`csv.DictReader`) |
| `bentuk_kamus(daftar, kolom=kosong, ...)` | CSV dengan header; tanpa `kolom`, urutan kunci kamus pertama (`csv.DictWriter`) |

Untuk berkas, gabungkan dengan `baca_semua`/`tulis_semua`. Berbeda dengan
`csv.writer` Python yang memakai `\r\n`, `bentuk` mengakhiri setiap baris
dengan `\n`.

### 2.21 `pustaka/kura.idk` — grafika kura-kura

Padanan `turtle` Python, tanpa jendela: kura menggambar garis dan hasilnya
disimpan sebagai **SVG** yang bisa dibuka di peramban mana pun. Arah dan
koordinat mengikuti turtle: mulai di `(0, 0)` menghadap timur, sumbu y ke
atas, `kiri()` berlawanan arah jarum jam, sudut dalam **derajat**.

```indonesiaku
impor kura

untuk i dalam rentang(4) {
    kura.maju(100)
    kura.kiri(90)
}
cetak(kura.posisi(), kura.arah())   # (0.0, 0.0) 0.0
# kura.selesai("persegi.svg")      # tulis gambar ke berkas
cetak(kura.svg())
# <svg xmlns="http://www.w3.org/2000/svg" viewBox="-10 -110 120 120" ...>
# ...
#   <polyline points="0,0 100,0 100,-100 0,-100 0,0" stroke="black" stroke-width="1"/>
# ...
```

Kura sendiri, dengan pemanggilan berantai:

```indonesiaku
dari kura impor Kura, svg_dari

bintang = Kura()
bintang.warna("#c0392b").tebal(2)
untuk i dalam rentang(5) {
    bintang.maju(80).kanan(144)
}
lingkar = Kura()
lingkar.angkat_pena()
lingkar.ke(40, -60)
lingkar.turunkan_pena()
lingkar.warna("teal").lingkaran(30)
cetak(panjang(svg_dari([bintang, lingkar])) > 0)    # benar
```

| Nama (fungsi modul / metode `Kura`) | Padanan `turtle` | Deskripsi |
|------|------|-----------|
| `maju(n)`, `mundur(n)` | `forward`, `backward` | Bergerak `n` satuan |
| `kiri(d)`, `kanan(d)` | `left`, `right` | Berputar `d` derajat |
| `ke(x, y)` | `goto` | Pindah lurus ke titik; menggambar bila pena turun |
| `hadap(d)` | `setheading` | Arah mutlak: 0 timur, 90 utara |
| `pulang()` | `home` | Ke `(0, 0)` menghadap timur |
| `lingkaran(jari, busur=360, langkah=kosong)` | `circle` | Pusat `jari` satuan di kiri kura; `jari` negatif = searah jarum jam. Poligon dengan jumlah langkah bawaan yang sama seperti turtle |
| `angkat_pena()`, `turunkan_pena()` | `penup`, `pendown` | |
| `warna(w)` | `pencolor` | Nama warna SVG atau `"#rrggbb"` |
| `tebal(n)` | `pensize` | Tebal garis |
| `kecepatan(n)` | `speed` | 0–10, disimpan saja (SVG tidak beranimasi) |
| `posisi()`, `arah()` | `position`, `heading` | Dibulatkan 2 desimal |
| `svg()` | — | Teks SVG |
| `selesai(berkas="kura.svg")` / `k.simpan(berkas)` | `done` | Tulis SVG ke berkas |
| `reset()` | `reset` | Kura bawaan baru, kanvas kosong (fungsi modul) |
| `svg_dari(daftar_kura, tepi=10)` | — | Satu SVG dari beberapa kura |

Angka di SVG dibulatkan 2 desimal, jadi gambar yang sama selalu menghasilkan
teks yang sama persis. Kesalahan argumen menimbulkan `GalatKura`. Belum ada:
isian bentuk (`begin_fill`), teks (`write`), dan kanvas animasi di playground.

### 2.22 `pustaka/templat.idk` — templat HTML server-side

Merangkai HTML dengan `+` di dalam loop punya dua masalah: data pengguna
masuk mentah ke halaman (XSS), dan penggabungan string berulang bersifat
kuadratik. Pustaka `templat` menyelesaikan keduanya.

```indonesiaku
impor templat
impor jalur

# Dari string
cetak(templat.render_teks("<h1>{{ judul }}</h1>", {"judul": "Daftar"}))

# Dari berkas, dengan akar yang dikunci
buat_direktori("tampilan")
variabel berkas = jalur.gabung("tampilan", "siswa.html")
tulis_semua(berkas,
            "<ul>\n{% untuk s dalam siswa %}  <li>{{ s }}</li>\n{% akhiruntuk %}</ul>")
variabel m = templat.mesin("tampilan")
cetak(m.render("siswa.html", {"siswa": ["Budi", "Ani"]}))
hapus_berkas(berkas)
hapus_direktori("tampilan")
```

Berkas templat adalah HTML biasa dengan dua penanda:

```html
<h1>{{ judul }}</h1>
<ul>
{% untuk s dalam siswa %}  <li>{{ s }}</li>
{% akhiruntuk %}</ul>
{% jika kosong %}<p>Belum ada data.</p>{% akhirjika %}
```

| Penanda | Arti |
|---|---|
| `{{ a }}`, `{{ a.b }}`, `{{ a[0] }}` | Interpolasi, **selalu di-escape** |
| `{% untuk x dalam y %}` … `{% akhiruntuk %}` | Perulangan |
| `{% jika x %}` … `{% selain %}` … `{% akhirjika %}` | Kondisi |

| Fungsi | Keterangan |
|---|---|
| `render_teks(sumber, data)` | Render dari string |
| `mesin(akar)` → `.render(nama, data)` | Render berkas di bawah `akar` |
| `aman(teks)` | Tandai HTML tepercaya agar tidak di-escape |
| `GalatTemplat` | Kelas galat; semua kesalahan templat bisa di-`coba`/`kecuali` |

**`{{ }}` bukan kode Indonesiaku.** Yang diterima hanya rantai akses: nama,
`.kunci`, dan `[indeks]`. Pemanggilan fungsi dan operator ditolak dengan galat,
supaya berkas `.html` tidak pernah menjadi titik eksekusi kode.

**Escaping otomatis dan tidak bisa dimatikan per-templat.** `&`, `<`, `>`,
`"`, dan `'` selalu diganti. Satu-satunya jalan keluar adalah `aman()`, yang
namanya sengaja mencolok saat ditinjau. Nama yang tidak ada di data menaikkan
`GalatTemplat` dengan nomor baris — typo tidak berubah menjadi string kosong
diam-diam. Nama templat yang memuat `..` atau dimulai dari akar ditolak, karena
nama itu sering datang dari rute HTTP.

**Batas yang perlu diketahui.** Escaping ini benar untuk isi elemen dan untuk
nilai atribut yang diapit kutip — kutip tunggal maupun ganda, karena keduanya
di-escape. Ia **tidak** cukup untuk tiga konteks lain:

- atribut tanpa kutip (`<a title={{ x }}>`) — selalu apit dengan kutip;
- URL (`<a href="{{ u }}">`) — nilai `javascript:...` tetap lolos, periksa
  skema URL sendiri sebelum memasukkannya;
- di dalam `<script>` atau `<style>` — aturan escaping JS/CSS berbeda sama
  sekali; jangan interpolasi data pengguna ke sana.

Variabel `{% untuk %}` hanya hidup di dalam bloknya dan tidak menimpa data
bernama sama. Batas bawaan: sumber 1 MB, 10.000 tag, kedalaman 64.

**Komponen dan kerangka halaman.** `{% sertakan "komponen/kartu.html" %}`
menyisipkan templat lain dengan data yang sama, dan `{% perluas "dasar.html" %}`
membuat sebuah berkas mengisi lubang `{% blok %}` milik induknya:

```indonesiaku
impor templat
impor jalur

# Contoh ini membuat templatnya sendiri supaya benar-benar bisa dijalankan:
# contoh yang tak pernah dieksekusi gampang busuk.
buat_direktori("tampilan")
tulis_semua(jalur.gabung("tampilan", "dasar.html"),
    "<!doctype html>\n<title>{{ judul }}</title>\n"
    + "<body>{% blok isi %}isi bawaan{% akhirblok %}</body>\n")
tulis_semua(jalur.gabung("tampilan", "anak.html"),
    "{% perluas \"dasar.html\" %}\n"
    + "{% blok isi %}<p>Halo {{ nama }}</p>{% akhirblok %}\n")

variabel m = templat.mesin("tampilan")
cetak(m.render("anak.html", {"judul": "Daftar", "nama": "Budi"}))

hapus_berkas(jalur.gabung("tampilan", "dasar.html"))
hapus_berkas(jalur.gabung("tampilan", "anak.html"))
hapus_direktori("tampilan")
```

Isi kedua berkas di atas:

```html
<!-- tampilan/dasar.html -->
<!doctype html>
<title>{{ judul }}</title>
<body>{% blok isi %}isi bawaan{% akhirblok %}</body>
```

```html
<!-- tampilan/anak.html -->
{% perluas "dasar.html" %}
{% blok isi %}<p>Halo {{ nama }}</p>{% akhirblok %}
```

Blok yang tidak ditimpa anak memakai isi bawaan induk. Aturan yang berlaku:

- nama templat wajib literal berkutip, bukan ekspresi — nama yang berasal dari
  data berarti penyerang memilih berkas mana yang dibuka;
- `{% perluas %}` harus menjadi tag pertama, dan berkas yang memakainya hanya
  boleh berisi `{% blok %}` (teks di luar blok ditolak, bukan dibuang diam-diam);
- siklus (`a` → `b` → `a`) ditolak dengan menyebut rantainya, bukan
  menggantung; kedalaman sertakan dibatasi 32;
- `{% sertakan %}` hanya tersedia lewat `templat.mesin(akar)`. `render_teks()`
  menolaknya karena tanpa akar tidak ada yang membatasi berkas yang dibaca.

**Filter.** `{{ nilai | filter | filter:argumen }}` mengolah nilai sebelum
di-escape, dari kiri ke kanan. Argumen hanya satu dan harus literal (teks
berkutip atau bulat). Tanda kurung tetap ditolak di dalam `{{ }}`, jadi
tulis `potong:80`, bukan `potong(80)`.

| Filter | Hasil |
|---|---|
| `huruf_besar`, `huruf_kecil` | Seperti fungsi bawaan bernama sama |
| `judul` | Huruf pertama tiap kata kapital |
| `rapikan` | Spasi di awal dan akhir dibuang |
| `panjang` | Panjang teks, daftar, tupel, atau kamus |
| `potong:n` | Paling banyak `n` karakter, ditambah `…` bila dipotong |
| `gabung`, `gabung:"pemisah"` | Gabung daftar/tupel (pemisah bawaan `", "`); tiap elemen di-escape sendiri |
| `bawaan:"x"` | `x` bila nilainya `kosong` atau `""` |
| `angka:n` | Angka dengan tepat `n` digit di belakang titik |

Nama yang tidak ada di data tetap galat, **kecuali** filter pertamanya
`bawaan`: `{{ pengguna.julukan | bawaan:"Tamu" }}` adalah cara menulis kolom
opsional. **Tidak ada filter `aman`** (padanan `| safe` di Jinja) — HTML
tepercaya tetap hanya bisa ditandai dengan `aman()` di kode `.idk`. Filter
sendiri didaftarkan pada mesin:

```indonesiaku
impor templat
impor jalur

cetak(templat.render_teks(
    "{{ nama | judul }}: {{ bio | bawaan:\"-\" }} [{{ tag | gabung:\" / \" }}]",
    {"nama": "budi santoso", "bio": "", "tag": ["<a>", "b"]}))

buat_direktori("tampilan")
tulis_semua(jalur.gabung("tampilan", "harga.html"), "{{ harga | rupiah }}")
variabel m = templat.mesin("tampilan")
m.filter("rupiah", fungsi(nilai, arg) { kembalikan "Rp" + ke_teks(nilai) })
cetak(m.render("harga.html", {"harga": 15000}))
hapus_berkas(jalur.gabung("tampilan", "harga.html"))
hapus_direktori("tampilan")
```

Pada nilai `aman()`, `huruf_besar`, `huruf_kecil`, `judul`, dan `potong`
ditolak karena merusak HTML (`&amp;` menjadi `&AMP;`, potongan membelah tag);
olah teksnya di `.idk` sebelum `aman()`.

Fungsi filter menerima nilai dan argumennya (`kosong` bila tidak diberi).
Hasilnya di-escape seperti interpolasi biasa kecuali dibungkus `aman()`.
Nama filter bawaan tidak bisa ditimpa. Filter sendiri hanya tersedia lewat
`m.render()`, bukan `render_teks()`.

**Isi blok induk, komponen berparameter, dan makro.** Padanan `@parent`,
`@include(..., [...])`, dan komponen di Blade, atau `super()`, `with … only`,
dan `{% macro %}` di Jinja:

```html
<!-- di dalam berkas yang memakai {% perluas %} -->
{% blok kepala %}{% induk %}<script src="halaman.js"></script>{% akhirblok %}

{% sertakan "kartu.html" dengan judul=produk.nama, harga=produk.harga %}
{% sertakan "kartu.html" dengan judul=artikel.judul hanya %}

{% makro tombol(teks, jenis="utama") %}
  <button class="btn-{{ jenis }}">{{ teks }}</button>
{% akhirmakro %}
{% panggil tombol("Simpan") %}
{% panggil tombol(teks=label, jenis="bahaya") %}

{% impor "komponen/makro.html" %}
```

- `{% induk %}` hanya sah di dalam `{% blok %}` dan merender isi blok yang
  sama satu tingkat di atasnya, bertingkat bila induknya juga memakai
  `{% induk %}`. Blok tanpa tingkat di atasnya ditolak.
- `sertakan … dengan a=x, b="teks"` memberi komponen salinan data pemanggil
  ditambah nilai itu; data pemanggil tidak berubah. Akhiran `hanya` membuat
  komponen melihat nilai yang diberikan saja. Berkas yang disertakan punya
  makro dan bloknya sendiri.
- Badan makro hanya melihat parameternya, bukan data halaman. Nilai argumen
  dan parameter bawaan berupa jalan akses atau literal. Makro boleh dipanggil
  sebelum definisinya, dari berkas anak atau induk pada rantai `perluas`,
  atau dari berkas yang di-`{% impor %}` (hanya definisi makronya yang dibaca).
  Makro yang memanggil makro lain mencari di berkas tempat ia didefinisikan,
  jadi makro halaman tidak bisa membajak isi pustaka makro. Kedalaman
  panggilan makro dibatasi 32.
- `impor`, seperti `sertakan`, hanya tersedia lewat `templat.mesin(akar)`.

Hasil parsing di-cache secara bawaan oleh `templat.mesin(akar)`: tiap render
memeriksa ukuran dan waktu-ubah berkas, dan mengurai ulang hanya bila berubah.
Matikan dengan `templat.mesin(akar, salah)` bila metadata berkas tidak
tepercaya — biayanya sekitar tiga perempat kerja tiap render.

### Contoh lengkap: website dinamis dengan SQLite

`examples/web_mahasiswa.idk` menyambung templat, SQLite, dan router web:
halaman daftar dan halaman detail, parameter SQL yang diikat (bukan
dirangkai), id tak dikenal yang membalas 404, dan nama berisi `<script>`
yang ter-escape otomatis. Lihat juga
[§8.8 Aplikasi dengan templat](08_DEPLOYMENT.md) untuk menjalankannya di
container berikut tabel troubleshooting.

### 2.23 `pustaka/konfigurasi.idk` — konfigurasi aplikasi

Membaca berkas `.env`, INI, TOML dan YAML, lalu menggabungkan beberapa sumber dengan
prioritas yang jelas dan memvalidasinya dengan skema sederhana. BOM UTF-8 dan
akhir baris CRLF (berkas dari Notepad) ditangani otomatis; galat format
menyebut sumber dan nomor baris.

```indonesiaku
impor konfigurasi

env = konfigurasi.urai_env("PORT=8080  # komentar\nNAMA=\"Toko ☕\"\n")
cetak(env)        # {"PORT": "8080", "NAMA": "Toko ☕"}

ini = konfigurasi.urai_ini("[db]\nhost = localhost\nport: 5432\n")
cetak(ini)        # {"db": {"host": "localhost", "port": "5432"}}

konf = konfigurasi.muat(
    bawaan = {"mode": "dev"},
    awalan_lingkungan = "APP_",
    isi_lingkungan = {"APP_PORT": "9000", "APP_TOKEN": "abc"},
    skema = {
        "port": {"tipe": "bulat", "bawaan": 8000},
        "mode": {"pilihan": ["dev", "produksi"]},
        "token": {"tipe": "teks", "wajib": benar}
    }
)
cetak(konf["port"], konf.sumber("port"))   # 9000 lingkungan APP_PORT
cetak(konf)       # Konfigurasi({"port": 9000, "mode": "dev", "token": "***"})
```

| Nama | Deskripsi |
|------|-----------|
| `urai_env(teks, sumber="<teks>", batas_ukuran=BATAS_UKURAN)` | Kamus `KUNCI → teks`. Baris `KUNCI=nilai`, awalan `export ` boleh, `#` komentar (juga ` #` di belakang nilai tanpa kutip), `'...'` literal, `"..."` mengenal `\n \t \r \" \\`. Kunci ganda: yang terakhir menang |
| `urai_ini(teks, sumber="<teks>", batas_ukuran=BATAS_UKURAN)` | Kamus `bagian → kamus`. `kunci = nilai` atau `kunci: nilai`; komentar `;`/`#` di awal baris; kunci sebelum bagian pertama masuk bagian `""`. Bagian/kunci ganda adalah galat |
| `baca_env(jalur)`, `baca_ini(jalur)` | Sama, dari berkas; ukuran diperiksa **sebelum** berkas dibaca |
| `urai_toml(teks, sumber, batas_ukuran)`, `baca_toml(jalur)` | Kamus bertingkat dengan nilai bertipe, lewat modul `toml` (§2.38) |
| `urai_yaml(teks, sumber, batas_ukuran)`, `baca_yaml(jalur)` | Sama untuk YAML, lewat modul `yaml` (§2.39). Akarnya harus pemetaan dan semua kuncinya teks; dokumen kosong menjadi kamus kosong |
| `muat(bawaan, berkas, awalan_lingkungan, skema, isi_lingkungan, berkas_opsional=salah, batas_ukuran)` | Objek `Konfigurasi` (lihat di bawah) |
| `BATAS_UKURAN` | 1048576 bita (1 MiB) per sumber |
| `GalatKonfigurasi` | Galat format/validasi; `.pesan` (`"sumber:baris: alasan"`), `.sumber`, `.baris` |

**Prioritas `muat`** (yang kanan menimpa yang kiri): `bawaan` di skema <
argumen `bawaan` < `berkas` (urut daftar) < lingkungan.

- `berkas`: satu jalur atau daftar. `.env` (atau nama `.env`/`.env.*`) diurai
  sebagai `.env`; `.ini`/`.cfg`/`.conf` sebagai INI dan diratakan menjadi
  kunci `bagian.kunci`; `.toml` dan `.yaml`/`.yml` diratakan dengan cara yang sama
  sedalam apa pun (`[server.batas] detik = 2` → `server.batas.detik`),
  nilainya sudah bertipe, dan larik tetap satu nilai. Di YAML, `kunci:` tanpa
  nilai menghasilkan `kosong`. Berkas yang tidak ada adalah galat, kecuali
  `berkas_opsional = benar`.
- Lingkungan hanya dibaca bila `awalan_lingkungan` diberikan (boleh `""`), dan
  **hanya untuk kunci yang dikenal** (skema, bawaan, berkas) dengan nama
  `awalan + KUNCI` — huruf besar, `.` dan `-` menjadi `_` (`db.port` →
  `APP_DB_PORT`). Variabel lingkungan lain tidak pernah disalin.
  `isi_lingkungan` (kamus) menggantikan lingkungan OS, berguna untuk tes.
  Dalam mode `--sandbox` membaca lingkungan ditolak.
- `skema`: kunci → nama tipe (`"teks"`, `"bulat"`, `"desimal"`, `"logika"`,
  `"daftar"`) atau kamus `{tipe, wajib, bawaan, rahasia, pilihan}`. Teks
  dari berkas/lingkungan diubah ke tipenya: `logika` menerima
  `benar/salah/ya/tidak/true/false/yes/no/on/off/1/0`, `daftar` dipisah
  koma, `desimal` menolak `nan`/takhingga. Atribut atau tipe yang salah ketik
  adalah galat. Semua pelanggaran dilaporkan sekaligus dalam satu
  `GalatKonfigurasi`. Kunci di luar skema tetap ada sebagai teks.

**Objek `Konfigurasi`:** `konf["k"]` (`GalatKunci` bila tidak ada),
`konf.ambil(k, bawaan)`, `konf.punya(k)`, `konf.kunci()`, `konf.sumber(k)`
(`"bawaan"`, `"berkas <jalur>"` atau `"lingkungan <NAMA>"`),
`konf.adalah_rahasia(k)`, `konf.samarkan()`, `konf.ke_kamus()`, `panjang()`
dan `untuk k dalam konf`.

**Rahasia:** kunci bertanda `"rahasia": benar`, atau yang namanya memuat
`SANDI`, `PASSWORD`, `PASSWD`, `SECRET`, `RAHASIA`, `TOKEN`, `KEY` atau
`KUNCI` (tak peka huruf), tampil `***` saat objek dicetak, di `repr()` dan
`samarkan()` (larik TOML/YAML yang berisi tabel dengan kunci seperti itu
disamarkan seluruhnya), dan nilainya tidak pernah dimasukkan ke pesan galat.
`ke_kamus()` dan `konf["k"]` tetap mengembalikan nilai asli.

Sengaja **tidak** didukung: interpolasi `${VAR}`, nilai `.env` multi-baris,
baris lanjutan INI, dan pengecilan kunci INI otomatis (beda dengan
`configparser` Python, kunci INI peka huruf besar).

### 2.24 `pustaka/unicode.idk` — huruf dan spasi Unicode

Builtin `huruf_besar()`/`huruf_kecil()` hanya mengubah huruf ASCII, dan itu
**tidak diubah** agar keluaran program lama tetap sama. Modul `unicode`
memberi versi yang hasilnya identik dengan `str.upper()`, `str.lower()` dan
`str.casefold()` Python (data Unicode 16.0) untuk code point U+0000–U+052F:
Latin (termasuk Latin Extended dan IPA), Yunani/Koptik dan Sirilik.

```indonesiaku
impor unicode

cetak(huruf_besar("straße"), unicode.huruf_besar("straße"))   # STRAßE STRASSE
cetak(unicode.huruf_kecil("ΟΔΥΣΣΕΥΣ"))                        # οδυσσευς
cetak(unicode.sama_tanpa_huruf("Straße", "STRASSE"))          # benar
cetak("[" + unicode.pangkas(chr(12288) + "halo" + chr(160)) + "]")   # [halo]
cetak(unicode.pisah_spasi("a" + chr(160) + "b  c"))           # ["a", "b", "c"]
```

| Nama | Deskripsi |
|------|-----------|
| `huruf_besar(t)` | Seperti `str.upper()`; bisa mengubah panjang (`"ß"` → `"SS"`) |
| `huruf_kecil(t)` | Seperti `str.lower()`, termasuk sigma akhir Yunani (`Σ` di akhir kata → `ς`) dan `"İ"` → `"i̇"` (2 karakter) |
| `lipat_huruf(t)` | Seperti `str.casefold()`, untuk membandingkan tanpa memedulikan huruf |
| `sama_tanpa_huruf(a, b)` | `lipat_huruf(a) == lipat_huruf(b)` |
| `adalah_spasi(c)` | Benar bila karakter `c` adalah spasi Unicode (29 code point `str.isspace()`, termasuk NBSP U+00A0 dan U+3000; *zero width space* U+200B bukan spasi) |
| `pangkas(t)` | Seperti `str.strip()` tanpa argumen |
| `pisah_spasi(t)` | Seperti `str.split()` tanpa argumen |

Batasan: karakter di luar U+0000–U+052F (misalnya Yunani politonik, Armenia,
huruf lebar penuh) dikembalikan apa adanya walau Python mengubahnya; aksara
tanpa huruf besar/kecil (CJK, emoji) memang tidak berubah. Aturan khusus
locale (huruf i Turki) tidak diterapkan, sama seperti Python. `panjang()`
tetap menghitung code point: `panjang("e" + chr(769))` adalah 2. Normalisasi
NFC/NFD dan kategori Unicode **belum tersedia**.

### 2.25 `pustaka/kripto.idk` — kriptografi modern

Enkripsi terautentikasi, penurunan kunci, hash kata sandi, dan bilangan acak
aman, semuanya dari mbedTLS yang sama dengan HTTPS — **tidak ada algoritme
yang ditulis sendiri**. Tersedia sejak 1.8.0 (Fase 18 V1).
Bita adalah daftar bulat `0..255`; setiap masukan data juga menerima teks
(dienkode UTF-8).

**Enkripsi data** (AES-256-GCM). `enkripsi()` membuat nonce acak sendiri,
jadi nonce tidak mungkin terpakai ulang tanpa sengaja. `aad` (data tambahan
terautentikasi) tidak dienkripsi tetapi ikut dikunci: dekripsi gagal bila
nilainya berbeda — cocok untuk mengikat sandi ke ID pengguna.

```indonesiaku
impor kripto
impor base64
dari kripto impor GalatKripto   # `kecuali` butuh nama kelas polos

k = kripto.buat_kunci()
cetak(k)                                   # <Kunci 256-bit tersembunyi>

kemasan = kripto.enkripsi(k, "nomor kartu 4111", "pengguna:42")
disimpan = base64.enkode(kemasan)          # teks untuk basis data/cookie
cetak(kripto.dekripsi_teks(k, base64.dekode(disimpan), "pengguna:42"))

coba {
    kripto.dekripsi(k, base64.dekode(disimpan), "pengguna:43")
} kecuali GalatKripto sebagai e {
    cetak(e.pesan)   # dekripsi gagal: data rusak, atau kunci/nonce/AAD salah
}
```

Setiap kegagalan — tag, kunci, nonce, AAD salah, data rusak atau terpotong —
menaikkan `GalatKripto` dengan **pesan yang sama**, supaya penyerang tidak
mendapat petunjuk bagian mana yang salah. Tag diperiksa dalam waktu tetap
oleh mbedTLS sebelum satu bita pun plaintext dikembalikan.

**Hash kata sandi.** Simpan hasil `hash_kata_sandi()`, jangan `sha256()`:

```indonesiaku
impor kripto

h = kripto.hash_kata_sandi("rahasia-123")
cetak(h[:23])            # $pbkdf2-sha256$i=600000
cetak(kripto.verifikasi_kata_sandi("rahasia-123", h))   # benar
cetak(kripto.verifikasi_kata_sandi("rahasia-124", h))   # salah
jika kripto.perlu_hash_ulang(h) {
    h = kripto.hash_kata_sandi("rahasia-123")   # setelah login berhasil
}
```

Algoritmenya PBKDF2-HMAC-SHA-256, 600.000 iterasi (rekomendasi OWASP),
garam acak 16 bita, dalam format PHC
`$pbkdf2-sha256$i=<iterasi>$<garam>$<hash>` (base64 tanpa padding) — dapat
diverifikasi oleh `hashlib.pbkdf2_hmac` Python. **Argon2id belum tersedia**
karena mbedTLS tidak menyediakannya; PBKDF2 tidak *memory-hard* sehingga lebih
murah dipecahkan dengan GPU. Format yang memuat nama algoritme membuat migrasi
ke Argon2id kelak cukup lewat `perlu_hash_ulang()`. MD5/SHA-1/SHA-256 polos
**tidak boleh** dipakai untuk sandi.

**Token, MAC, dan kunci turunan:**

```indonesiaku
impor kripto

cetak(panjang(kripto.token_url()))          # 43  (32 bita acak, aman-URL)
dadu = kripto.bulat_acak_aman(6) + 1         # 1..6 tanpa bias modulo

k = kripto.buat_kunci()
tag = kripto.hmac_sha256(k, "id=42")
cetak(kripto.verifikasi_hmac(k, "id=42", tag))       # benar, waktu-tetap
k_enkripsi = kripto.hkdf_sha256(k, 32, "garam-app", "enkripsi")
k_mac = kripto.hkdf_sha256(k, 32, "garam-app", "mac")
cetak(k_enkripsi != k_mac)                            # benar
```

**AEAD dengan nonce eksplisit** — hanya untuk interoperabilitas dengan sistem
lain yang menentukan formatnya. **Satu nonce hanya untuk satu pesan per
kunci**: memakai ulang nonce membocorkan isi pesan dan memungkinkan pemalsuan.
Nonce acak 12 bita aman sampai sekitar 2³² pesan per kunci; untuk volume
lebih besar pakai `PenghitungNonce` atau ganti kunci.

```indonesiaku
impor kripto

k = kripto.buat_kunci()
pn = kripto.PenghitungNonce()          # satu objek per kunci
n = pn.berikutnya()                    # 12 bita, tidak pernah berulang
ct = kripto.aead_enkripsi(kripto.CHACHA20_POLY1305, k, n, "halo", "hdr")
cetak(panjang(ct))                     # 20 = 4 bita sandi + 16 bita tag
cetak(kripto.aead_dekripsi(kripto.CHACHA20_POLY1305, k, n, ct, "hdr"))
# [104, 97, 108, 111]
```

| Nama | Deskripsi |
|------|-----------|
| `acak_aman(n)` | `n` bita dari CSPRNG sistem (sama dengan `acak_bita`); gagal → `GalatOS`, tidak pernah turun ke `acak()` |
| `token_heksa(n=32)` / `token_url(n=32)` | Token acak heksa / base64url tanpa padding |
| `bulat_acak_aman(batas)` | Bulat `0..batas-1` merata (`secrets.randbelow`) |
| `buat_kunci()` / `Kunci(bita)` / `k.bita()` | Kunci 32 bita; isi tidak tampil di `cetak`/`repr`/f-string |
| `enkripsi(kunci, pesan, aad="")` | AES-256-GCM, nonce acak otomatis → kemasan `01 ‖ nonce(12) ‖ sandi ‖ tag(16)` |
| `dekripsi(kunci, kemasan, aad="")` / `dekripsi_teks(...)` | Buka kemasan → bita / teks; `GalatKripto` bila gagal |
| `aead_enkripsi(alg, kunci, nonce, pesan, aad="")` | `alg` = `AES_256_GCM` atau `CHACHA20_POLY1305`; hasil `sandi ‖ tag` |
| `aead_dekripsi(alg, kunci, nonce, sandi_tag, aad="")` | Kebalikannya; `GalatKripto` bila tag tidak cocok |
| `nonce_acak()` / `PenghitungNonce()` | Nonce 12 bita acak / berurutan |
| `hkdf_sha256(ikm, panjang, garam="", info="")` | HKDF RFC 5869 |
| `hmac_sha256(kunci, pesan)` / `verifikasi_hmac(kunci, pesan, tag)` | HMAC-SHA-256; verifikasi waktu-tetap |
| `sama_aman(a, b)` | Bandingkan rahasia (token, tag) dalam waktu tetap — jangan pakai `==` |
| `hash_kata_sandi(sandi, iterasi=600000)` | Hash sandi format PHC; iterasi `10.000..10.000.000` |
| `verifikasi_kata_sandi(sandi, tersimpan)` | `benar`/`salah`; `GalatKripto` bila format tersimpan rusak |
| `perlu_hash_ulang(tersimpan, iterasi=600000)` | `benar` bila hash dibuat dengan parameter lebih lemah |
| `Sha256(data="")` | SHA-256 bertahap (`hashlib.sha256`): `h.perbarui(data)` berulang, lalu `h.heksa()` atau `h.bita()`. Untuk data utuh cukup builtin `sha256()` |
| `GalatKripto` | Autentikasi gagal atau format hash rusak |

> **Batas jaminan.** Kunci yang masih berupa daftar bita di memori VM tidak
> bisa dihapus secara terjamin (salinan di C dihapus). Modul ini melindungi
> data aplikasi Anda; ia **tidak** membuat aman menjalankan kode `.idk` tak
> tepercaya — itu tugas isolasi container (lihat `--sandbox` di atas). Belum
> tersedia: Argon2id, tanda tangan Ed25519, XChaCha20.

### 2.26 `pustaka/kompres.idk` — gzip, zlib, deflate

Padanan modul `gzip`/`zlib` Python, di atas **miniz** yang di-vendor (bukan
deflate buatan sendiri). Masukan boleh teks (dikompresi sebagai bita
UTF-8-nya) atau daftar bita; keluaran selalu daftar bita — kembalikan ke teks
dengan `bita.ke_teks()`.

```indonesiaku
impor kompres
impor bita
dari kompres impor GalatKompres

variabel teks = "halo dunia " * 100
variabel padat = kompres.gzip(teks)
cetak(panjang(padat) < 100)                         # benar
cetak(bita.ke_teks(kompres.buka_gzip(padat)) == teks)   # benar
cetak(kompres.crc32("hello"))                       # 907060870 (= zlib.crc32)

# Bom dekompresi: 64 KB nol -> beberapa ratus bita. Membukanya selalu dibatasi.
variabel bom = kompres.gzip([0] * 65535)
coba {
    kompres.buka_gzip(bom, 1000)
} kecuali GalatKompres sebagai e {
    cetak(e.pesan)        # kompres: hasil melebihi batas 1000 bita
}
```

| Nama | Deskripsi |
|------|-----------|
| `gzip(data, tingkat=6)` / `buka_gzip(data, batas=64 MiB)` | Format gzip (RFC 1952). Keluaran deterministik (MTIME 0). `buka_gzip` menerima gzip multi-anggota dan memeriksa CRC-32 serta ukuran tiap anggota |
| `zlib(data, tingkat=6)` / `buka_zlib(data, batas)` | Format zlib (RFC 1950), Adler-32 diperiksa |
| `deflate(data, tingkat=6)` / `buka_deflate(data, batas)` | Deflate mentah (RFC 1951) tanpa kepala/ekor |
| `gzip_berkas(sumber, tujuan, tingkat=6)` | Berkas → `.gz`, per potongan 64 KB (tidak dibaca penuh ke RAM) → ukuran hasil |
| `buka_gzip_berkas(sumber, tujuan, batas)` | `.gz` → berkas; berkas tujuan **dihapus** bila data rusak atau melewati `batas` |
| `crc32(data, awal=0)` / `adler32(data, awal=1)` | Checksum, sama dengan `zlib.crc32`/`zlib.adler32`; bisa disambung per potongan |
| `GalatKompres` | Turunan `GalatNilai`: data rusak/terpotong, data sisa setelah akhir aliran, `batas` terlampaui, tingkat bukan 0..9 |

`tingkat` 0 berarti disimpan tanpa kompresi, 9 paling kecil. **Setiap
dekompresi punya `batas` keluaran** (bawaan 64 MiB) yang diperiksa *selagi*
data dibuka: beberapa KB gzip dari pengguna bisa mengembang menjadi
gigabita. Naikkan `batas` hanya untuk data yang memang Anda percaya. Hasil
berupa daftar bita dibatasi 256 MiB apa pun `batas`-nya (satu nilai per bita
memakan memori); data sebesar itu proses lewat `gzip_berkas`/
`buka_gzip_berkas`.

### 2.27 `pustaka/arsip.idk` — TAR, TAR.GZ dan ZIP

Padanan `tarfile`/`zipfile` Python, dengan **ekstraksi yang aman secara
bawaan**. Format dikenali dari isinya, bukan dari ekstensi.

```indonesiaku
impor arsip
impor bita
dari arsip impor GalatArsip

# Buat: jalur berkas/direktori (direktori diambil seluruhnya) atau [nama, data].
arsip.buat("_panduan.tar.gz", [["info/versi.txt", "1.0\n"], ["nol.bin", [0, 0, 255]]])

untuk e dalam arsip.daftar_isi("_panduan.tar.gz") {
    cetak(e["nama"], e["jenis"], e["ukuran"])
}
# info/versi.txt berkas 4
# nol.bin berkas 3

cetak(arsip.ekstrak("_panduan.tar.gz", "_panduan_hasil"))   # ["info/versi.txt", "nol.bin"]
cetak(bita.baca_berkas("_panduan_hasil/nol.bin"))           # [0, 0, 255]

# Nama yang keluar dari direktori tujuan tidak bisa dibuat...
coba {
    arsip.buat("_panduan_jahat.zip", [["../../luar.txt", "x"]])
} kecuali GalatArsip sebagai e {
    cetak(e.pesan)   # arsip.buat(): nama '../../luar.txt' ditolak: memuat komponen '..'
}
# ...dan arsip dari luar yang memuatnya ditolak ekstrak() dengan pesan yang sama.

hapus_berkas("_panduan_hasil/info/versi.txt")
hapus_direktori("_panduan_hasil/info")
hapus_berkas("_panduan_hasil/nol.bin")
hapus_direktori("_panduan_hasil")
hapus_berkas("_panduan.tar.gz")
```

| Nama | Deskripsi |
|------|-----------|
| `daftar_isi(jalur, batas_entri=10000, batas_rasio=200)` | Daftar kamus `{"nama", "jenis", "ukuran", "terkompres"}`; `jenis` = `berkas`, `direktori`, `tautan_simbolik`, `tautan_keras`, `lain`. Nama ditampilkan **apa adanya** — cocok untuk memeriksa arsip mencurigakan. Untuk `.tar.gz` seluruh aliran dibuka, jadi `batas_rasio` tetap berlaku |
| `ekstrak(jalur, tujuan, batas_ukuran=1 GiB, batas_entri=10000, batas_rasio=200, lewati_tautan=salah)` | Ekstrak ke `tujuan` (dibuat bila belum ada) → daftar nama yang ditulis. Berkas yang sudah ada ditimpa |
| `buat(jalur, isi, format=kosong, tingkat=6, dasar=kosong)` | Buat arsip → jumlah entri. `isi`: jalur teks atau `[nama, data]`. Format dari ekstensi (`.tar`, `.tar.gz`/`.tgz`, `.zip`) bila `format` kosong. Jalur dibaca relatif terhadap `dasar` bila diberikan. Gagal → berkas setengah jadi dihapus |
| `GalatArsip` | Turunan `GalatNilai` untuk arsip rusak, entri yang ditolak, dan batas yang terlampaui. Berkas yang tidak bisa dibuka tetap `GalatOS` |

**Yang ditolak `ekstrak()`** — dan karena seluruh arsip diperiksa (termasuk
didekompresi dan CRC-nya dicek) **sebelum** satu berkas pun ditulis, arsip
yang ditolak tidak meninggalkan apa pun di tujuan:

- nama absolut (`/etc/passwd`), berisi komponen `..` (*zip slip*), `\`, `:`
  (`C:/...`, aliran data NTFS), karakter kendali, atau bukan UTF-8 sah; di
  Windows juga nama perangkat (`CON`, `NUL`, `COM1`, ...) dan akhiran titik/spasi;
- tautan simbolik dan tautan keras — atau dilewati dengan `lewati_tautan=benar`.
  Modul ini **tidak pernah membuat tautan**; entri khusus lain (perangkat,
  FIFO) selalu ditolak;
- isi total di atas `batas_ukuran`, lebih dari `batas_entri` entri, atau
  rasio kompresi di atas `batas_rasio` untuk data di atas 1 MiB (tanda *bom
  dekompresi*). Rasio diperiksa pada data yang benar-benar dibuka, bukan
  hanya pada ukuran yang diklaim kepala arsip;
- tautan/junction yang **sudah ada** di bawah direktori tujuan: tidak pernah
  diikuti (direktori `tujuan` itu sendiri boleh berupa tautan, mis. `/tmp` di
  macOS).

Batasan V1: hak akses (chmod) dan waktu ubah dari arsip tidak dipulihkan;
`buat()` tidak menyimpan tautan simbolik (dilewati); ZIP terenkripsi tidak
didukung. Jangan mengekstrak ke direktori yang pada saat yang sama dapat
ditulis pihak lain yang tidak tepercaya: pemeriksaan tautan dan pembukaan
berkas bukan satu operasi atomik di semua OS.

### 2.28 `pustaka/cli.idk` — aplikasi baris perintah dengan sub-perintah

`cli` adalah kerangka CLI di atas [`opsi`](#215-pustakaopsiidk--argumen-baris-perintah):
setiap tingkat perintah memakai satu `opsi.PenguraiArgumen`, jadi parameter
`argumen()` sama persis dengan `tambah_argumen()` (jenis nilai, pilihan,
wajib, bawaan, bendera). Yang ditambahkan: sub-perintah bertingkat, bantuan
otomatis per tingkat, `--versi`, validasi khusus, kode keluar yang tetap,
nilai dari lingkungan dan berkas konfigurasi, dan skrip autocomplete. `opsi` tetap bisa dipakai langsung tanpa kerangka.

```indonesiaku
impor cli

variabel app = cli.Perintah("siswa", "Mengelola data siswa.", versi = "1.0")
app.argumen("--rinci", pendek = "-r", aksi = "benar")

fungsi nilai_sah(n) {
    jika n < 0 atau n > 100 {
        kembalikan "harus 0..100"     # teks = pesan galat pemakaian
    }
    kembalikan kosong                 # kosong/benar = sah
}

variabel tambah_siswa = app.sub("tambah", "tambahkan siswa")
tambah_siswa.argumen("nama", bantuan = "nama siswa")
tambah_siswa.argumen("--nilai", pendek = "-n", bawaan = 0, jenis_nilai = "bulat",
                     validasi = nilai_sah)
tambah_siswa.tangani(fungsi(a) {
    # `a` berisi argumen SEMUA tingkat, ditambah a.perintah = "tambah"
    cetak(f"{a.perintah}: {a.nama} = {a.nilai} (rinci: {a.rinci})")
})

app.sub("hapus", "hapus siswa").argumen("nama").tangani(fungsi(a) {
    naikkan cli.GalatCli(f"siswa {repr(a.nama)} tidak ada")
})

cetak(app.jalankan(["-r", "tambah", "Siti", "-n", "92"]))   # tambah: Siti = 92 (rinci: benar), lalu 0
cetak(app.jalankan(["tambah", "-h"]))                      # bantuan sub-perintah, lalu 0
```

Pada program sungguhan, akhiri skrip dengan `app.utama()`: ia mengurai
`argumen` lalu memanggil `keluar(kode)`. `jalankan()` **tidak pernah**
memanggil `keluar()`, jadi alur perintah bisa diuji dalam satu proses.
Pesan galat ditulis ke stderr; `Perintah(..., keluaran=f, galat=f)` mengalihkan
keduanya (fungsi menerima satu baris tanpa `"\n"`).

| Kode keluar | Arti |
|------|-----------|
| `0` | Sukses, termasuk `-h`/`--bantuan` dan `--versi` |
| `1` | Penangan menaikkan `cli.GalatCli(pesan)` — dicetak sebagai `<program>: galat: <pesan>`; `GalatCli(pesan, kode=3)` memilih kode lain |
| `2` | Pemakaian salah: argumen salah/kurang, validasi gagal, sub-perintah tidak dikenal atau tidak diberikan (sama dengan `argparse`) |
| `n` | Bilangan bulat 0..255 yang dikembalikan penangan (`kosong` = 0) |

| Nama | Deskripsi |
|------|-----------|
| `Perintah(nama, deskripsi="", versi=kosong, penangan=kosong, keluaran=kosong, galat=kosong)` | Perintah akar; `versi` menambah opsi `--versi` |
| `.argumen(nama, ..., validasi=kosong, lingkungan=kosong, kunci=kosong, rahasia=salah)` | Parameter `opsi.tambah_argumen()` ditambah `validasi(nilai)` dan sumber nilai (di bawah); mengembalikan perintahnya (bisa dirantai pada satu baris). Nama `perintah` dicadangkan |
| `.konfigurasi(berkas, opsional=salah)` | Berkas untuk opsi ber-`kunci=`; hanya pada perintah akar |
| `.sub(nama, deskripsi="", penangan=kosong)` | Sub-perintah baru (boleh bertingkat: `siswa ekspor csv`) |
| `.tangani(f)` | Penangan `f(a)`; `a` adalah `opsi.Hasil` |
| `.jalankan(daftar=argumen, isi_lingkungan=kosong)` / `.utama(daftar=argumen)` | Kembalikan kode keluar / keluar dengan kode itu. `isi_lingkungan` (kamus) menggantikan lingkungan proses, untuk tes |
| `.bantuan()` / `.pemakaian()` | Teks bantuan / baris pemakaian |
| `.skrip_lengkapi_bash()` / `_zsh()` / `_fish()` / `_powershell()` | Skrip autocomplete untuk shell itu (di bawah) |
| `GalatCli(pesan, kode=1)` | Kegagalan wajar dari penangan; juga dinaikkan untuk pendaftaran yang salah |

Opsi milik perintah induk ditulis **sebelum** nama sub-perintah
(`siswa -r tambah ...`, seperti `git -C dir status`). `-h`/`--versi` dilayani
walau argumen wajib belum diisi. Galat lain dari penangan (bug) tidak
ditelan.

#### Nilai dari lingkungan dan berkas konfigurasi

Opsi yang tidak ditulis di baris perintah bisa diisi dari luar. Urutannya
tetap, yang lebih atas menang:

1. argumen baris perintah
2. variabel lingkungan `lingkungan=`
3. berkas konfigurasi, kunci `kunci=`
4. `bawaan=`

```indonesiaku
impor cli

variabel app = cli.Perintah("server", "Server contoh.")
app.konfigurasi("server.toml", opsional = benar)      # [server] port = 8080
app.argumen("--port", bawaan = 80, jenis_nilai = "bulat",
            lingkungan = "SERVER_PORT", kunci = "server.port")
app.argumen("--sandi", lingkungan = "SERVER_SANDI", rahasia = benar)
app.tangani(fungsi(a) { cetak(a.port, a) })

app.jalankan([])                                                   # port 80
app.jalankan([], isi_lingkungan = {"SERVER_PORT": "9000", "SERVER_SANDI": "s3"})  # port 9000, sandi=***
app.jalankan(["--port", "1"], isi_lingkungan = {"SERVER_PORT": "9000"})           # port 1
```

- Hanya opsi yang menyebut `lingkungan=` atau `kunci=` yang bisa diisi dari
  luar; bantuannya menampilkan keduanya. Argumen posisi tidak bisa.
- Nilainya lewat aturan yang sama dengan baris perintah (jenis, pilihan,
  validasi). Yang salah menghasilkan kode keluar 2 dan menyebut sumbernya.
- Sumber yang kalah tidak diperiksa. Variabel lingkungan yang isinya kosong
  dianggap tidak diisi. `indk --sandbox` melarang membaca lingkungan, jadi di
  sana opsi ber-`lingkungan=` menaikkan `GalatIzin` bila tidak ditulis.
- Bendera (`aksi = "benar"`) menerima `ya`/`tidak`, `benar`/`salah`, `1`/`0`,
  dan sejenisnya; `aksi = "tambahkan"` menerima larik, atau teks dipisah koma.
- Berkas dibaca oleh modul `konfigurasi` (TOML, YAML, INI, `.env`), dan hanya
  bila ada opsi yang membutuhkannya. Tanpa `opsional = benar`, berkas yang
  tidak ada adalah kesalahan.
- `rahasia = benar` menyamarkan nilainya sebagai `***` di pesan galat dan saat
  hasil penguraian dicetak. Sandi yang diketik di baris perintah tetap terlihat
  di riwayat shell dan daftar proses, jadi berikan lewat lingkungan.

#### Autocomplete shell

Sediakan opsi atau sub-perintah yang mencetak skripnya, lalu muat di shell:

| Shell | Memasang |
|---|---|
| Bash | `alat lengkapi bash > ~/.alat.bash`, lalu `source ~/.alat.bash` di `~/.bashrc` |
| zsh | `alat lengkapi zsh > ~/.alat.zsh`, lalu `source ~/.alat.zsh` di `~/.zshrc` **sesudah** `compinit` |
| fish | `alat lengkapi fish > ~/.config/fish/completions/alat.fish` |
| PowerShell | `alat lengkapi powershell > alat.ps1`, lalu `. .\alat.ps1` di `$PROFILE` |

```indonesiaku
impor cli

variabel app = cli.Perintah("alat")
variabel lengkapi = app.sub("lengkapi", "cetak skrip autocomplete")
lengkapi.argumen("shell", pilihan = ["bash", "zsh", "fish", "powershell"])
lengkapi.tangani(fungsi(a) {
    cocokkan a.shell {
        kasus "bash" { cetak(app.skrip_lengkapi_bash()) }
        kasus "zsh" { cetak(app.skrip_lengkapi_zsh()) }
        kasus "fish" { cetak(app.skrip_lengkapi_fish()) }
        kasus _ { cetak(app.skrip_lengkapi_powershell()) }
    }
})
app.jalankan(["lengkapi", "zsh"])
```

Yang dilengkapi adalah nama sub-perintah dan opsi. Nama program, sub-perintah,
dan opsi hanya boleh berisi huruf ASCII, angka, `-`, `_`, dan `.`; nama lain
menaikkan `GalatCli` saat skrip dibuat, karena di dalam skrip shell nama
seperti `--x$(perintah)` akan dijalankan. Windows PowerShell 5.1 tidak
memanggil pelengkap sesudah `-` diketik, jadi di sana tekan Tab sebelum `-`.

### 2.29 `pustaka/uji_http.idk` — klien uji untuk aplikasi `web`

`uji_http.klien(app)` mengirim permintaan ke aplikasi `web.Aplikasi`
**tanpa membuka port**: klien memanggil `app.tangani()` langsung di proses
yang sama, lalu mengurai teks responsnya. Tes jadi cepat, deterministik, dan
tetap jalan di CI tanpa jaringan.

```indonesiaku
impor web
impor uji_http
impor "pustaka/json.idk"

variabel app = web.Aplikasi()
app.rute("POST", "/masuk", fungsi(req) {
    jika req["form"]["sandi"] != "rahasia" {
        kembalikan web.teks(401, "sandi salah")
    }
    kembalikan web.set_kuki(web.teks(200, "ok"), "sesi", "abc123")
})
app.rute("GET", "/profil", fungsi(req) {
    kembalikan web.json(200, json_teks({"sesi": web.baca_kuki(req)["sesi"]}))
})

variabel k = uji_http.klien(app)
k.kirim("/masuk", form = {"sandi": "salah"}).pastikan_status(401)
k.kirim("/masuk", form = {"sandi": "rahasia"}).pastikan_status(200).pastikan_kuki("sesi", "abc123")
variabel r = k.ambil("/profil")          # kuki "sesi" dikirim balik otomatis
r.pastikan_status(200).pastikan_kepala("Content-Type", "application/json")
r.pastikan_json({"sesi": "abc123"})
cetak(r, r.json())                       # <ResponsUji 200 OK> {"sesi": "abc123"}
```

Bersama `indk uji`, tulis asersinya di fungsi `uji_*`. Asersi yang gagal
menaikkan `GalatUjiHttp` (turunan `GalatPenegasan`) dan pesannya muncul di
laporan, lengkap dengan ringkasan respons:

```indonesiaku-takjalan
$ indk uji uji_app.idk
  LULUS  uji_lulus
  GAGAL  uji_status_salah: status diharapkan 201, didapat 200 [GET /ok -> 200; badan: "ok"]

1/2 uji lulus
```

Contoh lengkap: `examples/uji_api_siswa.idk` menguji CRUD REST
`examples/api_siswa.idk` (SQLite) lewat `impor api_siswa`. Agar aplikasi
bisa diimpor tanpa menyalakan server, panggil `app.jalankan()` hanya di
dalam `jika __nama__ == "__utama__" { ... }`.

| Nama | Deskripsi |
|------|-----------|
| `klien(app, peer=kosong)` | `KlienUji`; `peer` = alamat klien palsu (untuk `proxy_tepercaya()`) |
| `k.minta(metode, jalur, json=, form=, badan="", kepala=, kuki=, berkas=)` | Permintaan apa pun; `json=` mengisi badan + `Content-Type: application/json`, `form=` (kamus) badan urlencoded, `berkas=` unggahan multipart |
| `k.ambil` / `k.kirim` / `k.perbarui` / `k.tambal` / `k.hapus` | GET / POST / PUT / PATCH / DELETE |
| `k.kuki` / `k.kepala` | Toples kuki (dikirim balik otomatis; `Max-Age=0` menghapus) / header bawaan setiap permintaan |
| `k.pakai_bearer(token)` / `k.pakai_basic(nama, sandi)` / `k.tanpa_auth()` | Pasang atau lepas header `Authorization` untuk permintaan berikutnya |
| `k.masuk(jalur, isian, tujuan=jalur, kolom_csrf="_csrf")` | Ambil halaman, baca token CSRF-nya, kirim formulirnya |
| `r.status`, `r.alasan`, `r.kepala`, `r.kepala_semua`, `r.badan`, `r.kuki` | Respons terurai; nama di `r.kepala` huruf kecil, `kepala_semua` memuat header ganda |
| `r.json()` / `r.bita()` / `r.csrf(nama="_csrf")` | Badan sebagai JSON / daftar bita / token dari `<input>` di halaman |
| `r.pastikan_status(kode)` | Asersi status |
| `r.pastikan_kepala(nama, nilai=kosong)` / `r.pastikan_kepala_berisi(nama, potongan)` / `r.pastikan_tanpa_kepala(nama)` | Asersi header |
| `r.pastikan_json(harapan)` / `r.pastikan_json_berisi(sebagian)` | Seluruh JSON sama / objek memuat kunci-kunci ini |
| `r.pastikan_kuki(nama, nilai=kosong)` / `r.pastikan_badan_berisi(potongan)` | Asersi `Set-Cookie` / isi badan |
| `r.pastikan_snapshot(berkas, kepala=["Content-Type"], samar=, perbarui=)` | Asersi seluruh respons terhadap berkas snapshot |
| `tiru_waktu(mulai)` / `tiru_surel()` / `tiru_basis_data(siapkan=kosong)` | Peniru untuk `dengan` (di bawah) |
| `permintaan_mentah(metode, jalur, json=, form=, badan="", kepala=, berkas=)` | Teks request HTTP/1.1 untuk `app.tangani()` langsung |
| `GalatUjiHttp` / `GalatUji` | Asersi gagal / pemakaian klien salah (jalur tanpa `/`, header berisi baris baru) |

Semua asersi mengembalikan responsnya, jadi bisa dirantai pada satu baris.
Toples kuki satu-domain: atribut `Path`/`Domain`/`Expires` diabaikan.

#### Masuk, unggah, dan snapshot

```indonesiaku
impor web
impor uji_http

variabel app = web.Aplikasi()
variabel toko = web.TokoSesi(600)
app.rute("GET", "/masuk", fungsi(req) {
    variabel sid = toko.buat({})
    variabel isi = f"<form method=post><input name=\"_csrf\" value=\"{web.token_csrf(toko, sid)}\"></form>"
    kembalikan web.set_kuki(web.html(200, isi), "sesi", sid)
})
app.rute("POST", "/masuk", fungsi(req) {
    kembalikan web.teks(200 jika web.periksa_csrf(toko, req) selain 403, "halo " + req["form"]["nama"])
})
app.rute("POST", "/foto", fungsi(req) {
    kembalikan web.teks(200, f"{panjang_byte(req["berkas"]["foto"]["isi"])} bita")
})

variabel k = uji_http.klien(app)
k.masuk("/masuk", {"nama": "Ayu"}).pastikan_status(200)
k.masuk("/masuk", {"nama": "Ayu", "_csrf": "palsu"}).pastikan_status(403)
cetak(k.kirim("/foto", form = {"judul": "Wisuda"},
              berkas = {"foto": {"nama_berkas": "a.png", "isi": [137, 80, 78, 71, 0, 255]}}).badan)   # 6 bita
```

`isi` berkas unggahan boleh teks (juga hasil `baca_semua()`) atau daftar bita
berisi byte apa pun; `tipe` mengisi `Content-Type` bagiannya. `masuk()` tidak
memeriksa hasilnya, jadi rantai dengan `pastikan_status()`.

`r.pastikan_snapshot("snapshot/masuk.txt", samar = {r.csrf(): "<csrf>"})`
membandingkan metode, jalur, status, header pilihan, dan badan dengan sebuah
berkas. Berkas itu **tidak pernah ditulis diam-diam**: yang belum ada adalah
kegagalan. Buat atau perbarui dengan sengaja, lalu tinjau diff-nya di git:

```bash
INDK_PERBARUI_SNAPSHOT=1 indk uji uji_app.idk
```

`samar` mengganti nilai yang selalu berubah (token, ID) dengan teks tetap.
Akhir baris CRLF dan LF dianggap sama, dan badan yang bukan UTF-8 diwakili
ukuran dan SHA-256-nya. Jangan menyimpan rahasia di snapshot.

#### Meniru waktu, email, dan basis data

```indonesiaku
impor uji_http
impor tanggal_waktu
impor surel
impor db

dengan uji_http.tiru_waktu("2026-08-17T10:00:00+07:00") sebagai jam {
    jam.maju(3600)
    cetak(tanggal_waktu.sekarang_lokal().iso())       # 2026-08-17T11:00:00+07:00
}
dengan uji_http.tiru_surel() sebagai kotak {
    surel.Klien("smtp.contoh.id").kirim(surel.Pesan("a@contoh.id", "b@contoh.id", "Halo", teks = "Hai"))
    cetak(kotak.terkirim[0]["subjek"])                # Halo; tidak ada koneksi
}
dengan uji_http.tiru_basis_data() {
    variabel k = db.sambung({"jenis": "sqlite", "berkas": "toko.db"})
    k.eksekusi("CREATE TABLE barang (nama TEXT)")     # di memori; toko.db tidak dibuat
}
```

`dengan` mengembalikan yang asli di akhir blok, juga bila tesnya gagal di
tengah, jadi tes berikutnya di `indk uji` tidak terpengaruh. Peniru boleh
bersarang.

- **Waktu:** jam hanya bergerak lewat `jam.maju(detik)`. Berlaku untuk
  `tanggal_waktu.sekarang()`, `sekarang_lokal()`, dan `offset_lokal()`. Builtin
  `waktu()` dan `tanggal()` **tidak** tertiru, termasuk umur sesi
  `web.TokoSesi`. Untuk `antrean.Antrean` dan `penjadwal.Penjadwal`, berikan
  `jam = jam.kini`.
- **Email:** setiap isi `kotak.terkirim` adalah kamus `pengirim`, `penerima`,
  `subjek`, `teks`, `html`, `mime`, `host`, `id`. `kotak.tolak(alamat, 451)`
  meniru penolakan, `kotak.putuskan()` meniru server yang mati. Pemeriksaan
  alamat dan header tetap yang asli.
- **Basis data:** `db.sambung()` membuka SQLite di memori apa pun jenisnya, dan
  konfigurasi yang sama berbagi isi. `siapkan(k)` dipanggil untuk setiap basis
  data baru. SQL khusus PostgreSQL atau MySQL tidak ditiru, dan `pg.sambung()`,
  `my.sambung()`, `db_buka()` yang dipanggil langsung tidak terpengaruh.
- **Berkas:** tidak ada peniru; pakai `berkas.direktori_sementara()`.

Contoh nyata: `examples/administrasi_mahasiswa/uji_aplikasi.idk`.

### 2.30 `pustaka/validasi.idk` — validasi input formulir

Memeriksa data dari formulir (`req["form"]`), query, atau JSON terhadap
skema sederhana dan **mengumpulkan semua galat per field**, jadi formulir
bisa menampilkan setiap kesalahan sekaligus. Tersedia sejak 1.8.0 (Fase 19 V1). Atribut `tipe`, `wajib`, `bawaan` dan `pilihan` sama
dengan skema `konfigurasi.muat()`.

```indonesiaku
impor validasi

skema = {
    "nama":  {"tipe": "teks", "wajib": benar, "panjang_min": 2, "panjang_maks": 50},
    "umur":  {"tipe": "bulat", "min": 17, "maks": 120},
    "surel": {"tipe": "email", "wajib": benar},
    "situs": {"tipe": "url", "skema_url": ["https"]},
    "kota":  {"pilihan": ["Bandung", "Medan"]}
}
h = validasi.periksa({"nama": "A", "umur": "15", "surel": "siti@contoh.id",
                      "situs": "javascript:alert(1)", "admin": "1"}, skema)
cetak(h.sah)                     # salah
cetak(h.galat["umur"])           # ["minimal 17"]
cetak(h.pesan_pertama("situs"))  # bukan URL yang sah (skema yang diizinkan: https)

h = validasi.periksa({"nama": " Siti ", "umur": "30", "surel": "siti@contoh.id"}, skema)
cetak(h.nilai)   # nama dipangkas, umur jadi bulat; "admin" tidak pernah disalin
cetak(validasi.adalah_email("andré@exämple.de"), validasi.adalah_url("http://127.0.0.1:8080/"))
```

| Nama | Deskripsi |
|------|-----------|
| `periksa(data, skema)` | → `Hasil` dengan `sah` (logika), `galat` (kamus field → daftar pesan), `nilai` (kamus HANYA field skema, sudah dikonversi); `pesan_pertama(field)` |
| `sahkan(data, skema)` | Seperti `periksa`, tetapi mengembalikan `nilai` atau melempar `GalatValidasi` (`.galat` per field) |
| `adalah_email(t)` | Bentuk `lokal@domain` praktis; huruf non-ASCII diterima, kutip/komentar/literal IP ditolak. Tidak memeriksa kotak surat |
| `adalah_url(t, skema=["http", "https"])` | URL absolut dengan skema dari daftar izin; userinfo (`user:sandi@`), spasi, karakter kendali dan `\` ditolak |
| `adalah_bulat(t)` / `adalah_desimal(t)` | Teks/angka berbentuk bilangan; `nan`/takhingga ditolak |
| `GalatValidasi` | Galat skema (atribut/tipe tak dikenal — kesalahan program) atau dari `sahkan` |

Atribut skema: `tipe` (`teks` bawaan, `bulat`, `desimal`, `logika`, `daftar`,
`email`, `url`), `wajib`, `bawaan`, `pilihan`, `min`/`maks` (angka),
`panjang_min`/`panjang_maks` (karakter atau item), `pola` (regex penuh,
`pustaka/pola.idk`), `skema_url`, `pangkas` (bawaan `benar` untuk teks).
Skema boleh hanya nama tipe: `{"tinggi": "desimal"}`. Teks kosong atau
berisi spasi saja dianggap tidak diisi.

```indonesiaku
impor validasi
dari validasi impor GalatValidasi

coba {
    validasi.sahkan({"surel": "salah"}, {"surel": "email", "nama": {"wajib": benar}})
} kecuali GalatValidasi sebagai e {
    cetak(e.galat)   # {"surel": ["bukan alamat email yang sah"], "nama": ["wajib diisi"]}
}
```

> **Validasi bukan escaping.** Teks yang lolos `periksa()` masih bisa berisi
> `<script>`: tetap tulis ke HTML lewat templat (auto-escape) atau
> `templat.aman`, kirim ke SQL lewat parameter `?`/`$1`, dan lindungi
> formulir dengan token CSRF (`web.wajib_csrf`).

### 2.31 `pustaka/tanggal_waktu.idk` — tanggal & waktu ISO 8601

Mengurai dan menulis ISO 8601/RFC 3339, mengubah offset UTC, aritmetika
tanggal, dan format dengan nama hari/bulan bahasa Indonesia. Tersedia
sejak 1.8.0 (Fase 19 V1). Semua hitungan memakai bilangan
bulat, kalender Gregorian, tahun 1–9999, presisi mikrodetik.

```indonesiaku
impor tanggal_waktu sebagai tw

w = tw.dari_iso("2024-08-17T10:00:00+07:00")
cetak(w.ke_utc())                 # 2024-08-17T03:00:00Z
cetak(w.ke_offset(tw.WITA))       # 2024-08-17T11:00:00+08:00
cetak(w.unix())                   # 1723863600
cetak(w.format("%A, %d %B %Y"))   # Sabtu, 17 Agustus 2024
cetak(tw.buat(2024, 1, 31).tambah_bulan(1))   # 2024-02-29T00:00:00
cetak(w.tambah(hari=1, jam=-2).iso())         # 2024-08-18T08:00:00+07:00
cetak(tw.dari_iso("2024-08-17T03:00:00Z") == w)                  # benar
cetak(tw.dari_iso("2024-08-18T00:00:00+07:00").selisih(w))       # 50400
cetak(tw.dari_unix(0), tw.sekarang().offset)                      # 1970-01-01T00:00:00Z 0
```

| Nama | Deskripsi |
|------|-----------|
| `dari_iso(t)` | `YYYY-MM-DD` atau `YYYY-MM-DD[T\|spasi]HH:MM[:SS[.f]]` + `Z`/`±HH:MM`/`±HHMM`/`±HH`; tanpa offset → naif |
| `buat(tahun, bulan, hari, jam=0, menit=0, detik=0, mikrodetik=0, offset=kosong)` | Sama dengan `TanggalWaktu(...)`; `offset` dalam menit atau teks `"+07:00"` |
| `dari_unix(detik, offset=0)` | Dari detik epoch (boleh desimal) |
| `sekarang()` / `sekarang_lokal()` / `offset_lokal()` | Waktu saat ini (UTC / offset sistem saat ini) dan offset sistem dalam menit |
| `adalah_kabisat(tahun)`, `hari_dalam_bulan(tahun, bulan)` | Kalender |
| `urai_offset(o)`, `teks_offset(menit)` | `"+05:30"` ↔ `330` |
| `UTC`, `WIB`, `WITA`, `WIT` | Offset 0, 420, 480, 540 menit |
| `GalatTanggal` | Tanggal/offset tidak sah, atau mencampur naif dan ber-offset |

Metode `TanggalWaktu` (objek tidak pernah berubah; semua mengembalikan
objek baru): `iso(pemisah="T")` (UTC ditulis `Z`), `tanggal_iso()`,
`waktu_iso()`, `format(pola)` (`%Y %m %d %H %M %S %f %z %j %u %A %a %B %b %%`),
`tambah(hari, jam, menit, detik, mikrodetik)`, `tambah_bulan(n)` dan
`tambah_tahun(n)` (tanggal dijepit ke akhir bulan), `selisih(lain)` (detik),
`ke_offset(o)` / `ke_utc()` (titik waktu sama, offset lain), `beri_offset(o)`
(jam dinding sama, offset baru), `unix()`, `hari_minggu()` (1 = Senin … 7 =
Minggu), `hari_tahun()`, `punya_offset()`; bidang `tahun bulan hari jam menit
detik mikrodetik offset`. Operator `== != < <= > >=` membandingkan titik
waktu; `terurut()` bekerja.

```indonesiaku
impor tanggal_waktu
dari tanggal_waktu impor GalatTanggal

untuk s dalam ["2023-02-29", "2024-01-01T24:00", "2024-01-01T10:00+24:00"] {
    coba {
        tanggal_waktu.dari_iso(s)
    } kecuali GalatTanggal sebagai e {
        cetak(e.pesan)
    }
}
```

Modul ini hanya mengenal offset tetap. Itu tepat untuk WIB/WITA/WIT dan
untuk stempel waktu API dalam UTC; untuk zona bernama seperti
`America/New_York` dan aturan DST pakai [`zona_waktu`](#246-pustakazona_waktuidk--zona-waktu-bernama-dan-dst) (§2.46).
`offset_lokal()` hanya benar untuk saat ini. Offset lama yang berdetik
(`+07:07:12`) disimpan persis di bidang `offset_detik`, sedangkan `offset`
dibulatkan ke bawah ke menit. Detik kabisat (`:60`), jam
`24:00`, bentuk dasar (`20240817T1000`), minggu (`2024-W33`) dan ordinal
(`2024-230`) ditolak. Builtin lama `waktu()`, `tanggal()` dan
`format_tanggal()` (§1.7) tidak berubah.

### 2.32 `pustaka/xml.idk` — XML aman

Mengurai dan membuat XML: elemen, atribut, teks, CDATA, rujukan karakter
dan namespace. Tersedia sejak 1.8.0 (Fase 19 V1).

```indonesiaku
impor xml

akar = xml.urai("""<?xml version="1.0" encoding="UTF-8"?>
<katalog xmlns="urn:buku">
  <buku id="b1"><judul>Laskar &amp; Pelangi</judul></buku>
  <buku id="b2"><judul><![CDATA[日本語 <tebal>]]></judul></buku>
</katalog>""")
untuk b dalam akar.cari_semua("buku") {
    cetak(b.ambil("id"), b.cari("judul").teks())
}
# b1 Laskar & Pelangi
# b2 日本語 <tebal>
cetak(akar.ns, akar.cari("buku", "urn:buku").ambil("id"))   # urn:buku b1

pesan = xml.buat("pesan", {"untuk": "Budi & Ani"}, "1 < 2")
pesan.tambah(xml.buat("tanda", kosong, "✓"))
cetak(xml.bentuk(pesan))
# <pesan untuk="Budi &amp; Ani">1 &lt; 2<tanda>✓</tanda></pesan>
cetak(xml.bentuk(xml.buat("r").tambah(xml.buat("a")).tambah(xml.buat("b")), benar, "  "))
```

| Nama | Deskripsi |
|------|-----------|
| `urai(teks, batas_ukuran, batas_kedalaman, batas_elemen, batas_atribut)` | → `Elemen` akar; komentar dan instruksi pemrosesan dibuang |
| `buat(nama, atribut=kosong, teks=kosong)` | Elemen baru; atribut `xmlns`/`xmlns:p` menjadi deklarasi namespace |
| `bentuk(elemen, deklarasi=salah, indentasi=kosong)` | → teks XML ter-escape; `indentasi` (mis. `"  "`) merapikan elemen yang anaknya hanya elemen |
| `lolos(t)` / `lolos_atribut(t)` | Escaping manual untuk isi elemen / nilai atribut |
| `nama_sah(t)` | Benar bila `t` nama XML (QName) |
| `BATAS_UKURAN`, `BATAS_KEDALAMAN`, `BATAS_ELEMEN`, `BATAS_ATRIBUT` | Bawaan 1 MiB, 256, 100.000, 256 per elemen |
| `GalatXML` | Dokumen tidak well-formed, ditolak, atau melewati batas; `.baris` dan `.kolom` |

`Elemen` punya bidang `nama` (QName seperti ditulis), `atribut` (kamus,
tanpa xmlns), `anak` (daftar `Elemen` dan teks), `ns` (URI namespace atau
`kosong`), `ns_dekl`, dan metode `lokal()`, `awalan()`, `ambil(nama,
bawaan)`, `atur(nama, nilai)`, `tambah(anak)`, `elemen()`, `cari(nama,
ns=kosong)`, `cari_semua(nama, ns=kosong)`, `teks()`. Tanpa `ns`, `cari`
mencocokkan QName persis; dengan `ns`, nama lokal dalam namespace itu.

**Keamanan — selalu aktif, tidak bisa dimatikan pada V1:**

```indonesiaku
impor xml
dari xml impor GalatXML

serangan = "<!DOCTYPE r [<!ENTITY xxe SYSTEM \"file:///etc/passwd\">]><r>&xxe;</r>"
coba {
    xml.urai(serangan)
} kecuali GalatXML sebagai e {
    cetak(e.pesan)   # baris 1, kolom 1: DTD (<!DOCTYPE>) tidak diizinkan: ...
}
coba {
    xml.urai("<a>" * 1000 + "</a>" * 1000)
} kecuali GalatXML sebagai e {
    cetak(e.pesan)   # ... kedalaman elemen melebihi batas 256
}
```

- `<!DOCTYPE>` **selalu ditolak**, jadi tidak ada entitas eksternal (XXE:
  membaca berkas atau URL) dan tidak ada entitas bersarang ("billion laughs").
- Hanya `&lt; &gt; &amp; &apos; &quot;` dan rujukan karakter (`&#65;`,
  `&#x41;`) yang dikenali; entitas lain ditolak.
- Ukuran (dihitung dalam bita UTF-8, sebelum diurai), kedalaman, jumlah
  elemen dan atribut dibatasi; parser iteratif sehingga dokumen dalam tidak
  menghabiskan tumpukan panggilan.
- Hanya UTF-8: deklarasi `encoding` lain ditolak, bukan ditebak.

Batasan V1: belum ada streaming/SAX (seluruh dokumen dimuat ke memori; urai
±0,5 MB/detik), XPath, validasi skema (XSD/DTD), komentar sebagai simpul,
maupun akses atribut per namespace (atribut dibaca dengan QName-nya,
mis. `b.ambil("dc:bahasa")`).

### 2.33 `pustaka/berkas.idk` — salin, pindah, hapus pohon, berkas sementara

Operasi berkas dan direktori ala `shutil`/`tempfile` Python. Tersedia sejak
1.8.0 (Fase 17 V1). Menghapus **satu** berkas tetap memakai
builtin `hapus_berkas`.

```indonesiaku
impor berkas

d = berkas.direktori_sementara()              # direktori baru yang unik
tulis_semua(d + "/catatan.txt", "isi")
berkas.salin_berkas(d + "/catatan.txt", d + "/cadangan.txt")
berkas.ganti_nama(d + "/cadangan.txt", d + "/arsip ☕.txt")
cetak(berkas.sha256(d + "/arsip ☕.txt") == sha256("isi"))   # benar

buat_direktori(d + "/proyek")
tulis_semua(d + "/proyek/README", "baca aku")
berkas.salin_direktori(d + "/proyek", d + "/proyek-lama")
untuk entri dalam berkas.jelajahi_direktori(d) {
    dir, subdir, isi = entri
    cetak(dir[panjang(d):] atau ".", subdir, isi)
}
# . ["proyek", "proyek-lama"] ["arsip ☕.txt", "catatan.txt"]
# /proyek [] ["README"]
# /proyek-lama [] ["README"]

coba {
    berkas.salin_berkas(d + "/catatan.txt", d + "/arsip ☕.txt")
} kecuali GalatOS sebagai e {
    cetak("sudah ada" dalam e.pesan)          # benar: tanpa timpa=benar ditolak
}
berkas.hapus_direktori_bertingkat(d)
```

Aturan yang sama untuk semua fungsi:

- **Tidak menimpa tanpa diminta.** Tujuan yang sudah ada menaikkan `GalatOS`
  (`... sudah ada`) kecuali `timpa=benar`. Tujuan berupa direktori selalu
  ditolak — tidak ada "salin ke dalam direktori" ala `cp`; tulis jalur
  lengkapnya.
- **Galat portabel.** `GalatOS` dengan alasan yang sama di semua OS:
  `tidak ada`, `sudah ada`, `akses ditolak`, `adalah direktori`,
  `berkas yang sama`, `tautan simbolik`, `beda perangkat`. Galat dari modul
  sendiri memakai `GalatBerkas`, turunan `GalatOS`.
- **Tautan simbolik tidak diikuti dalam operasi pohon.** `salin_direktori`
  menolak tautan di dalam pohon kecuali `lewati_tautan=benar`;
  `hapus_direktori_bertingkat` menghapus tautannya saja (isi target aman) dan
  menolak akar yang berupa tautan; `jelajahi_direktori` mencantumkan tautan di
  daftar berkas tanpa menelusurinya. `salin_berkas` mengikuti tautan pada
  **asal** (seperti `cp`) tetapi tidak pernah menulis melalui tautan di
  **tujuan**. Di Windows, symlink dan *junction* sama-sama dianggap tautan.
- **Jalur Unicode** berfungsi di semua OS, termasuk Windows di luar code page.
- **`--sandbox`**: semua yang membuat, memindah, atau menghapus ditolak
  (`GalatIzin`); `info` dan `sha256` tetap boleh, seperti `baca_semua`.

| Nama | Deskripsi |
|------|-----------|
| `salin_berkas(asal, tujuan, timpa=salah)` | Salin isi + bit izin, per 64 KB (tidak dimuat ke memori). Menyalin ke dirinya sendiri ditolak (`berkas yang sama`) sebelum apa pun terpotong |
| `salin_direktori(asal, tujuan, timpa=salah, lewati_tautan=salah)` | Salin pohon. Dengan `timpa=benar` direktori yang ada dipakai ulang. Menyalin ke dalam dirinya sendiri ditolak. **Tidak atomik**: galat di tengah meninggalkan salinan sebagian |
| `ganti_nama(asal, tujuan, timpa=salah)` | Rename atomik di sistem berkas yang sama; lintas perangkat → `GalatBerkas` `beda perangkat` |
| `pindahkan(asal, tujuan, timpa=salah)` | Seperti `ganti_nama`, lintas perangkat jatuh ke salin + hapus (`shutil.move`) |
| `hapus_direktori_bertingkat(jalur)` | `rm -r` tanpa mengikuti tautan |
| `jelajahi_direktori(akar)` | Daftar tupel `(direktori, subdirektori, berkas)` dari atas ke bawah, nama terurut (`os.walk`) |
| `berkas_sementara(awalan="indk-", akhiran="", direktori=kosong)` | Buat berkas kosong **baru** bernama acak (CSPRNG), eksklusif, izin `0600`; kembalikan jalurnya. Anda yang menghapusnya |
| `direktori_sementara(awalan="indk-", direktori=kosong)` | Sama, untuk direktori (izin `0700`) |
| `direktori_sementara_sistem()` | `TMPDIR`, `TEMP`, `TMP`, lalu `/tmp`, lalu `.` |
| `info(jalur)` | Kamus `jenis` (`berkas`/`direktori`/`tautan`/`lain`), `ukuran`, `waktu_ubah`, `mode` (bit izin POSIX, `kosong` di Windows), `baca_saja`; tautan **tidak** diikuti |
| `sha256(jalur)` | SHA-256 heksa isi berkas, dibaca bertahap |
| `GalatBerkas` | Turunan `GalatOS` untuk galat dari modul ini |

> **Belum tersedia:** mengubah izin/pemilik (`chmod`/`chown`) dan membuat
> tautan. Berkas baca-saja di Windows (mis. objek `.git`) membuat
> `hapus_direktori_bertingkat` gagal dengan `akses ditolak` — tidak dihapus
> paksa diam-diam. Tanpa `timpa`, `ganti_nama` di Linux/macOS memeriksa
> tujuan sebelum rename, jadi ada jendela balapan yang sempit; Windows
> menolaknya secara atomik. Berkas skrip bernama `berkas.idk` di direktori
> yang sama membayangi modul ini (direktori skrip dicari lebih dulu).

### 2.34 `pustaka/jaringan.idk` — unduh berkas HTTP/HTTPS

`unduh()` menyimpan respons HTTP/HTTPS langsung ke disk **tanpa menampung
seluruh badan di memori**. Tersedia sejak 1.8.0 (Fase 17 V1).

```indonesiaku-takjalan
impor jaringan
dari jaringan impor GalatUnduhan

coba {
    hasil = jaringan.unduh(
        "https://contoh.invalid/rilis/indk-1.7.0.tar.gz", "indk.tar.gz",
        sha256="9f86d081884c7d659a2feaa0c55ad015a3bf4f1b2b0b822cd15d6c15b0f00a08",
        maks_ukuran=50 * 1024 * 1024,           # byte
        batas_waktu=30,                          # detik per baca/tulis soket
        kemajuan=fungsi(n, total) { cetak(n, "/", total) })
    cetak(hasil["ukuran"], hasil["sha256"], hasil["url"])
} kecuali GalatUnduhan sebagai e {
    cetak("unduhan gagal:", e.pesan)   # 4xx/5xx, checksum, ukuran, batal, terputus
}
```

Jaminan:

- **Tidak ada berkas setengah jadi.** Badan ditulis ke berkas sementara
  bernama acak **di direktori tujuan**, lalu di-rename (atomik) ke tujuan
  hanya setelah statusnya 2xx, panjangnya sama dengan `Content-Length`,
  tidak melewati `maks_ukuran`, dan SHA-256-nya cocok. Galat apa pun —
  termasuk koneksi putus atau checksum salah — menghapus berkas sementara
  itu; tujuan tidak pernah tersentuh.
- **Streaming.** Badan ditulis per potongan soket (paling banyak 64 KB);
  pemakaian memori tidak bergantung pada ukuran berkas. Data biner disimpan
  byte demi byte, apa adanya.
- **TLS selalu diverifikasi** (sama seperti `http_ambil`), dan pengalihan
  diikuti dengan aturan yang sama: paling banyak `maks_pengalihan` lompatan
  (bawaan 5, `0` = tidak diikuti), `Authorization`/`Cookie`/
  `Proxy-Authorization` tidak ikut ke host atau port lain, penurunan `https` →
  `http` ditolak,
  putaran ditolak.
- **Tujuan yang sudah ada** ditolak sebelum koneksi dibuka kecuali
  `timpa=benar`. Hanya `http://` dan `https://` yang diterima.
- `kemajuan(diterima, total)` dipanggil setiap potongan tiba (`total` adalah
  `kosong` bila server tidak mengirim `Content-Length`). Kembalikan `salah`
  untuk **membatalkan**.

| Parameter | Bawaan | Arti |
|-----------|--------|------|
| `timpa` | `salah` | Izinkan mengganti berkas yang sudah ada (atomik) |
| `batas_waktu` | `30` | Detik per operasi baca/tulis soket; lewat → `Galat` "melewati batas waktu" |
| `maks_ukuran` | `kosong` | Batas byte, dicek terhadap `Content-Length` **dan** byte yang benar-benar tiba |
| `sha256` | `kosong` | Heksa yang diharapkan (huruf besar/kecil) |
| `kemajuan` | `kosong` | `fungsi(diterima, total)`; `salah` = batal |
| `maks_pengalihan` | `5` | Lompatan pengalihan maksimum |
| `kepala` | `kosong` | Kamus header tambahan, mis. `{"Authorization": "Bearer ..."}` |
| `lanjutkan` | `salah` | Simpan yang sudah diterima bila koneksi putus, teruskan pada panggilan berikut |

Hasilnya kamus `{"jalur", "url" (URL terakhir setelah pengalihan), "ukuran",
"sha256", "tipe" (Content-Type atau kosong), "dilanjutkan_dari" (byte yang
dipakai ulang, 0 = dari awal)}`. `GalatUnduhan` adalah turunan
`GalatJaringan` → `GalatOS`, jadi penangan `GalatOS` yang sudah ada ikut
menangkapnya. Ditolak (`GalatIzin`) di `--sandbox`.

**Melanjutkan unduhan yang putus** (sejak 1.9.0). Panggil lagi
dengan argumen yang sama; hanya byte yang belum ada yang diminta:

```indonesiaku-takjalan
impor jaringan
dari jaringan impor GalatJaringan

untuk percobaan dalam rentang(5) {
    coba {
        h = jaringan.unduh("https://contoh.invalid/data.tar", "data.tar",
                           lanjutkan=benar, timpa=benar)
        cetak("selesai, dilanjutkan dari bita", h["dilanjutkan_dari"])
        hentikan
    } kecuali Galat sebagai e {
        cetak("putus:", e.pesan)
        henti(2 ** percobaan)
    }
}
```

- Yang sudah diterima disimpan di `.data.tar.unduh-parsial` (dan
  `.unduh-parsial.info`) di samping tujuan, bertahan walau program dihentikan
  dengan Ctrl+C. Keduanya hilang begitu unduhan selesai; hapus sendiri bila
  Anda tidak jadi melanjutkan.
- Diteruskan **hanya** bila server memberi `ETag` kuat atau `Last-Modified`
  yang lebih lama dari `Date`, lalu menjawab `206` dengan `Content-Range` dan
  validator yang cocok. Berkas di server berubah, server tidak mendukung
  `Range`, atau jawabannya janggal → diulang dari awal, bukan disambung.
- `sha256`, `maks_ukuran`, dan `kemajuan` menghitung **seluruh** berkas. Bila
  checksum salah, parsialnya dibuang supaya panggilan berikut mulai bersih.
- Dua proses yang mengunduh ke tujuan yang sama: yang datang belakangan
  mengambil alih, yang lama berhenti dengan `GalatUnduhan`.

> **Belum tersedia:** batas waktu untuk
> *membuka* koneksi dan batas waktu total (yang ada adalah batas per operasi
> baca/tulis), serta HTTP/1.1 *chunked* (permintaan dikirim sebagai HTTP/1.0,
> jadi server tidak boleh memakainya). SSH dan SFTP direncanakan
> (Fase 17 langkah 5–6) dan belum ada; untuk FTP/FTPS lihat §2.40.

### 2.35 `pustaka/surel.idk` — mengirim email (SMTP)

Menyusun email (teks, HTML, lampiran) dan mengirimkannya lewat server SMTP
dengan TLS. Tersedia sejak 1.9.0 (Fase 21 V1).

**Reset sandi.** Kredensial dibaca dari lingkungan, tidak pernah ditulis di
kode:

```indonesiaku
impor surel
impor kripto
dari surel impor GalatSurel

fungsi surel_reset(alamat, token) {
    tautan = "https://contoh.id/reset?token=" + token
    kembalikan surel.Pesan("Toko Kami <no-reply@contoh.id>", alamat, "Atur ulang sandi",
        teks="Buka tautan ini dalam 30 menit:\n" + tautan + "\n\nAbaikan bila bukan Anda.",
        html="<p><a href=\"" + tautan + "\">Atur ulang sandi</a></p>")
}

fungsi kirim_surel(pesan) {
    # SMTP_HOST=smtp.contoh.id SMTP_PENGGUNA=toko SMTP_SANDI=... indk app.idk
    host = ambil_lingkungan("SMTP_HOST")
    jika host == kosong {
        cetak("SMTP_HOST belum disetel, email tidak dikirim")
        kembalikan salah
    }
    coba {
        surel.Klien(host, pengguna=ambil_lingkungan("SMTP_PENGGUNA"),
                    sandi=ambil_lingkungan("SMTP_SANDI")).kirim(pesan)
        kembalikan benar
    } kecuali GalatSurel sebagai e {
        tulis_galat("email gagal: " + e.pesan + "\n")   # tidak pernah memuat sandi
        kembalikan salah
    }
}

kirim_surel(surel_reset("budi@contoh.id", kripto.token_url()))
```

Simpan **hash** token di basis data, bukan tokennya, dan beri masa berlaku.

**Notifikasi** ke beberapa orang dengan lampiran, tanpa mengirim (berguna di
tes):

```indonesiaku
impor surel
p = surel.Pesan("toko@contoh.id", ["Budi <budi@contoh.id>", ("Santoso, Ani", "ani@contoh.id")],
    "Pesanan 1042 dibayar ☕", teks="Total: Rp10.000",
    tembusan_buta="arsip@contoh.id", kepala={"Auto-Submitted": "auto-generated"})
p.lampirkan("nota.csv", "barang,harga\nkopi,10000\n")
cetak(p.penerima())          # ["budi@contoh.id", "ani@contoh.id", "arsip@contoh.id"]
cetak("arsip@" dalam p.mime())   # salah — tembusan buta tidak masuk header
```

Banyak pesan lewat satu koneksi:

```indonesiaku-takjalan
dengan surel.Klien("smtp.contoh.id", pengguna=u, sandi=s) sebagai k {
    untuk p dalam antrean {
        hasil = k.kirim(p)
        cetak(hasil["diterima"], hasil["ditolak"])   # ditolak: {alamat: (kode, teks)}
    }
}
```

#### `surel.Pesan(pengirim, kepada, subjek, ...)`

| Parameter | Arti |
|---|---|
| `teks`, `html` | Isi; minimal salah satu. Keduanya → penerima memilih (`multipart/alternative`) |
| `kepada`, `tembusan`, `tembusan_buta`, `balas_ke` | Satu alamat atau daftar alamat: `"budi@x.id"`, `"Budi <budi@x.id>"`, atau tupel `("Budi", "budi@x.id")` |
| `kepala` | Kamus header tambahan, mis. `{"List-Unsubscribe": "<https://...>"}` |
| `tanggal`, `id_pesan` | Bawaan: sekarang (UTC) dan acak; diisi hanya untuk tes |
| `maks_ukuran` | Batas bita pesan jadi, bawaan 25 MiB (`surel.MAKS_UKURAN`) |

`.lampirkan(nama, data, tipe=)` menerima teks atau daftar bita;
`.lampirkan_berkas(jalur, nama=, tipe=)` membaca dari disk. Tipe ditebak dari
ekstensi. `.mime()` mengembalikan pesan jadinya sebagai teks.

#### `surel.Klien(host, ...)`

| Parameter | Bawaan | Arti |
|---|---|---|
| `keamanan` | `"starttls"` | `"starttls"` (port 587), `"tls"` (465), `"tanpa"` (25, hanya server lokal) |
| `port` | menurut `keamanan` | |
| `pengguna`, `sandi` | `kosong` | Diisi keduanya atau tidak sama sekali (`AUTH PLAIN`/`LOGIN`) |
| `batas_waktu` | `30` | Detik per operasi soket dan per balasan server |
| `izinkan_auth_polos` | `salah` | Izinkan sandi lewat `keamanan="tanpa"` |
| `nama_ehlo` | `"localhost"` | Nama yang diperkenalkan ke server |

`kirim(pesan)` membuka dan menutup koneksi sendiri, dan mengembalikan kamus
`{"id", "diterima", "ditolak"}`. **Periksa `"ditolak"`** bila penerimanya lebih
dari satu: sebagian ditolak bukan galat.

#### Jaminan

- **Tidak pernah diam-diam turun ke koneksi polos.** Server yang tidak
  menawarkan STARTTLS menghasilkan `GalatKeamananSurel` sebelum sandi atau
  pesan terkirim. Sertifikat selalu diverifikasi; untuk CA internal setel
  `INDK_CA_BUNDLE`.
- **Header injection ditolak.** CR, LF, dan karakter kontrol di subjek, nama,
  alamat, header tambahan, atau nama lampiran menghasilkan `GalatPesanSurel`.
  Satu teks adalah satu alamat, jadi `"a@x.id, b@y.id"` dari formulir ditolak.
- **Pesan galat tidak memuat sandi**, juga bila server menggemakannya.
- Isi HTML **tidak** di-escape: escape data pengguna dulu (lihat
  `templat.aman`).

| Galat | Kapan |
|---|---|
| `GalatSurel` | Induk semuanya |
| `GalatPesanSurel` | Alamat, header, atau ukuran tidak sah; belum ada yang terkirim |
| `GalatKeamananSurel` | STARTTLS tidak tersedia, atau sandi lewat koneksi polos |
| `GalatSambunganSurel` | Koneksi, TLS, batas waktu. `.mungkin_terkirim` benar bila koneksi putus sesudah isi dikirim: mengulang bisa menggandakan email |
| `GalatSmtp` | Server menolak: `.kode`, `.ditolak`, dan `.sementara` (4xx, coba lagi nanti) |
| `GalatAutentikasiSurel` | Pengguna/sandi ditolak (turunan `GalatSmtp`) |

`kirim()` memblokir sampai server menjawab; di aplikasi web, permintaan
pengguna ikut menunggu. Ditolak (`GalatIzin`) di `--sandbox`.

> **Belum tersedia:** batas waktu untuk *membuka* koneksi, OAuth2 (`XOAUTH2`),
> gambar sebaris (`cid:`), DKIM (biasanya dikerjakan server SMTP), alamat
> non-ASCII, antrean dan pengiriman ulang otomatis.

### 2.36 `pustaka/redis.idk` — klien Redis dan cache

Klien Redis tanpa pustaka luar: cache, data ber-TTL, penghitung lintas
proses, hash dan daftar. Bicara protokol RESP2; diuji dengan Redis 7. Ditolak (`GalatIzin`) di `--sandbox`.

```indonesiaku-takjalan
impor redis
dari redis impor GalatRedis          # `kecuali` butuh nama kelas polos

r = redis.sambung({"host": "127.0.0.1", "port": 6379,
                   "sandi": ambil_lingkungan("REDIS_SANDI")})
r.simpan("halo", "dunia", ttl=60)    # detik
cetak(r.ambil("halo"))               # dunia
cetak(r.ambil("tidak-ada"))          # kosong
cetak(r.naik("kunjungan"))           # 1, lalu 2, 3, ...
r.hash_simpan("pengguna:7", {"nama": "Budi", "kota": "Bandung"})
cetak(r.hash_semua("pengguna:7")["kota"])
r.tutup()
```

`redis.sambung()` menerima kamus dengan kunci berikut; kunci lain ditolak
supaya salah ketik `password` tidak berarti "tersambung tanpa sandi".

| Kunci | Bawaan | Arti |
|---|---|---|
| `host`, `port` | `"127.0.0.1"`, `6379` | Alamat server |
| `sandi`, `pengguna` | `""` | `AUTH`; `pengguna` hanya untuk ACL Redis 6+ |
| `basisdata` | `0` | Nomor basis data (`SELECT`) |
| `tls` | `salah` | `benar` = TLS, sertifikat dan nama host **selalu** diverifikasi. CA sendiri lewat `INDK_CA_BUNDLE` |
| `batas_waktu` | `5` | Detik per baca/tulis soket; `0` = tanpa batas |
| `maks_balasan` | `16777216` | Bita maksimum satu balasan |

> **Sandi dan data melintas sebagai teks polos tanpa `tls`.** Pakai `tls`, atau
> jaringan privat, bila Redis tidak satu mesin dengan aplikasi.

| Metode | Hasil |
|---|---|
| `ambil(k)`, `ambil_bita(k)` | Teks / daftar bita; `kosong` bila tidak ada |
| `simpan(k, nilai, ttl=kosong, hanya_baru=salah)` | `benar`; `salah` bila `hanya_baru` dan kuncinya sudah ada |
| `ambil_banyak([k, ...])`, `simpan_banyak({k: nilai})` | Daftar nilai / `benar` |
| `hapus(k)` atau `hapus([k, ...])`, `ada(k)` | Jumlah terhapus / logika |
| `kedaluwarsa(k, detik)`, `abadikan(k)` | Pasang / cabut TTL; `salah` bila tidak berlaku |
| `sisa_umur(k)` | Detik tersisa; `-1` tanpa TTL, `-2` tidak ada |
| `naik(k, sebesar=1)`, `turun(k, sebesar=1)` | Nilai baru |
| `hash_simpan(k, {f: v})`, `hash_ambil(k, f)`, `hash_semua(k)` | Jumlah field baru / nilai / kamus |
| `hash_hapus(k, f)`, `hash_ada(k, f)`, `hash_naik(k, f, sebesar=1)` | Jumlah / logika / nilai baru |
| `dorong_kiri(k, v)`, `dorong_kanan(k, v)` | Panjang daftar sesudahnya |
| `cabut_kiri(k)`, `cabut_kanan(k)`, `panjang_daftar(k)` | Elemen atau `kosong` / panjang |
| `irisan_daftar(k, awal=0, akhir=-1)` | Daftar; **`akhir` ikut terbawa**, seperti `LRANGE` |
| `perintah(nama, [arg, ...], bita=salah)` | Perintah Redis apa pun |
| `pipa([[nama, arg, ...], ...], bita=salah)` | Banyak perintah dalam satu perjalanan |
| `ping()`, `hidup()`, `sambung_ulang()`, `tutup()` | Siklus koneksi; `dengan redis.sambung(...) sebagai r { }` juga bisa |

**Nilai** boleh teks, angka, atau daftar bita `0..255`. `kosong`, logika dan
kamus ditolak dengan `GalatTipe`. Semua nilai yang dibaca kembali berupa
**teks**, termasuk angka: pakai `ke_bulat()`.

**Isi argumen tidak pernah bisa menjadi perintah**, karena panjangnya
dinyatakan lebih dulu:

```indonesiaku
impor redis

nama = "Budi\r\nFLUSHALL"
cetak(repr(redis.enkode(["SET", "nama", nama])))
# "*3\r\n$3\r\nSET\r\n$4\r\nnama\r\n$14\r\nBudi\r\nFLUSHALL\r\n"
```

#### Cache-aside: `Tembolok`

`ingat()` mengambil dari cache, atau menghitung lalu menyimpannya. Nilai
disimpan sebagai JSON di kunci `ruang:kunci` dan selalu ber-TTL.

```indonesiaku-takjalan
cache = redis.Tembolok(r, "toko", ttl=300, toleran=benar)

fungsi produk(id) {
    kembalikan cache.ingat(f"produk:{id}", fungsi() {
        kembalikan basisdata.ambil_satu("SELECT * FROM produk WHERE id = ?", [id])
    })
}

fungsi ubah_harga(id, harga) {
    basisdata.eksekusi("UPDATE produk SET harga = ? WHERE id = ?", [harga, id])
    cache.hapus(f"produk:{id}")      # invalidasi SESUDAH data berubah
}
```

- `ambil(k, bawaan)`, `simpan(k, nilai, ttl)`, `hapus(k)` juga tersedia.
  `kosong` yang di-cache dibedakan dari "tidak ada".
- `toleran=benar`: bila Redis mati, nilai dihitung langsung dan aplikasi tetap
  jalan; sambung ulang dicoba paling sering tiap 5 detik. `hapus()` tetap
  menaikkan galat, karena invalidasi yang gagal diam-diam berarti data basi.
- Jangan menyimpan kata sandi, token, atau kunci di cache.
- Di dalam tugas serentak, satu `Tembolok` untuk semua tugas berarti satu koneksi
  bersama. Saat koneksinya dipakai tugas lain, `toleran=benar` menghitung ulang
  tanpa cache, dan `toleran=salah` menaikkan galat.
  [Penjelasannya](#satu-koneksi-satu-tugas).

#### Galat

| Kelas | Kapan | Koneksi |
|---|---|---|
| `GalatKoneksiRedis` | Gagal tersambung, putus, batas waktu | ditutup |
| `GalatProtokolRedis` (turunannya) | Balasan rusak atau melewati batas | ditutup |
| `GalatServerRedis` | Server menolak; `.kode` mis. `"WRONGTYPE"` | tetap dipakai |
| `GalatDekodeRedis` | Isi bukan UTF-8; minta dengan `bita=benar` | tetap dipakai |

Semuanya turunan `GalatRedis` → `GalatOS`. Koneksi yang rusak **tidak pernah
dipakai lagi** dan tidak disambung ulang sendiri: setelah batas waktu, klien
tidak tahu apakah `INCR` tadi sudah dijalankan. Panggil `sambung_ulang()` bila
mengulangnya aman. Di `pipa()`, galat satu perintah menjadi objek
`GalatServerRedis` di posisinya; hasil perintah lain tetap ada. `pipa()` bukan
transaksi; untuk itu kirim `["MULTI"]` ... `["EXEC"]`.

> **Belum tersedia:** batas waktu untuk *membuka* koneksi TCP (`batas_waktu`
> berlaku sesudah tersambung), kumpulan koneksi (*pool*), penyimpanan sesi web
> di Redis, pub/sub (`SUBSCRIBE` ditolak, juga `RESET`), RESP3, Cluster dan Sentinel.

### 2.37 `pustaka/penjadwal.idk` — tugas terjadwal

Menjalankan fungsi sekali pada waktu tertentu, setiap sekian detik, atau
menurut ekspresi cron. (Fase 21, V1.)

```indonesiaku-takjalan
impor penjadwal

p = penjadwal.Penjadwal()
p.tambah("laporan", penjadwal.Cron("0 6 * * 1-5", "+07:00"), buat_laporan,
         ulang = 3, jeda_ulang = 30, jeda_maks = 600)
p.tambah("bersih", penjadwal.Setiap(900), hapus_sesi, misfire = "lewati")
p.tambah("migrasi", penjadwal.Sekali("2027-01-01T00:00:00+07:00"), migrasi)
p.jalankan()          # memblokir: jalankan sebagai proses tersendiri
```

**Batas yang perlu diketahui lebih dulu.** VM Indonesiaku satu utas, jadi:

- Tugas berjalan **berurutan**. Tugas yang lama menunda semua tugas lain, dan
  tugas yang macet tidak bisa dihentikan penjadwal; beri batas waktu pada
  soket atau proses di dalam tugas itu.
- `p.jalankan()` dan `app.jalankan()` sama-sama memblokir. Keduanya perlu
  proses masing-masing.
- **Jalankan satu proses penjadwal saja.** Tidak ada kunci antarproses; dua
  proses berarti setiap tugas berjalan dua kali.
- Tidak ada yang disimpan ke disk. Jadwal yang lewat selagi proses mati tidak
  dikejar, dan proses yang mati di tengah tugas tidak tahu sampai di mana.
  Buat tugas yang aman bila terulang.

#### Jadwal

| Nama | Deskripsi |
|------|-----------|
| `Cron(ekspresi, offset)` | Lima field pada offset UTC tetap. `offset` wajib: `"+07:00"`, atau `penjadwal.WIB`/`WITA`/`WIT`/`UTC` |
| `Setiap(detik, mulai=kosong)` | Kisi tetap `mulai + n × detik`. Tanpa `mulai` kisinya berpangkal epoch UTC: `Setiap(3600)` jatuh di jam bulat UTC, juga setelah proses dimulai ulang |
| `Sekali(kapan)` | Satu kali. `kapan` berupa `TanggalWaktu` ber-offset atau teks ISO 8601 ber-offset |
| `.berikutnya(setelah)` | Pada semua jadwal: waktu berikutnya **setelah** `setelah`, dalam offset yang sama dengan `setelah`, atau `kosong`. Tidak membaca jam |

```indonesiaku
impor penjadwal
dari penjadwal impor Cron, GalatPenjadwal

w = "2026-12-31T23:59:30+07:00"
cetak(Cron("*/15 * * * *", "+07:00").berikutnya(w))    # 2027-01-01T00:00:00+07:00
cetak(Cron("0 0 31 * *", "+07:00").berikutnya(w))      # 2027-01-31T00:00:00+07:00
cetak(Cron("0 0 29 2 *", "+07:00").berikutnya(w))      # 2028-02-29T00:00:00+07:00

coba {
    Cron("0 24 * * *", "+07:00")
} kecuali GalatPenjadwal sebagai e {
    cetak(e.pesan)      # cron "0 24 * * *" tidak sah: field jam: 24 di luar rentang 0-23
}
```

Ekspresi cron: `menit jam tanggal bulan hari`, masing-masing berisi `*`, angka,
rentang `a-b`, langkah `*/n` atau `a-b/n`, atau daftar berkoma dari semuanya.
Hari `0` dan `7` adalah Minggu. Seperti Vixie cron, bila **tanggal dan hari
sama-sama dibatasi, cukup salah satu yang cocok**: `0 0 13 * 5` berarti setiap
tanggal 13 *dan* setiap Jumat. Field yang diawali `*` tidak dihitung membatasi.
`*/7` pada menit berarti menit 0, 7, …, 56 lalu 0 lagi, bukan tepat tiap 7
menit; pakai `Setiap(420)` untuk itu.

Ditolak saat pendaftaran: nama hari/bulan (`SEN`, `JAN`), `@daily`, field
detik, `5/15` (tulis `5-59/15`), langkah yang terlalu besar (`*/60`), dan
tanggal yang tidak pernah ada (`0 0 30 2 *`).

#### `Penjadwal`

| Nama | Deskripsi |
|------|-----------|
| `Penjadwal(jam=waktu, tidur=henti)` | `jam()` memberi detik epoch, `tidur(detik)` menunggu; ganti keduanya untuk pengujian |
| `.tambah(nama, jadwal, kerja, misfire="sekali", toleransi=60, ulang=0, jeda_ulang=30, jeda_maks=3600)` | Daftarkan fungsi tanpa argumen. Nama harus unik. Boleh dipanggil dari dalam tugas |
| `.jalankan()` | Gelung; kembali bila `berhenti()` dipanggil atau semua jadwal habis |
| `.berhenti()` | Panggil dari dalam tugas: tugas itu diselesaikan, tidak ada tugas lain yang dimulai |
| `.jalankan_jatuh_tempo()` | Untuk cron sistem, sekali per menit → daftar nama tugas yang gagal atau tidak sempat selesai karena `berhenti()` ([bab 8](08_DEPLOYMENT.md), §8.11) |
| `.daftar_tugas()` | Daftar kamus `nama`, `jadwal`, `berikut` (UTC), `sukses`, `gagal`, `dilewati`, `galat_terakhir` |
| `GalatPenjadwal` | Kesalahan pemakaian, dinaikkan saat pendaftaran |

**Terlambat (misfire).** Sebuah jadwal terlambat bila tugasnya baru bisa mulai
lebih dari `toleransi` detik sesudahnya, misalnya karena tugas lain lama atau
komputer tidur. `"sekali"` menjalankannya satu kali, berapa pun jadwal yang
terlewat. `"lewati"` membuangnya dan hanya menjalankan jadwal terakhir yang
masih dalam toleransi, bila ada. Tidak ada mode "kejar semua".

**Gagal.** Galat dari satu tugas dicatat dan tidak menghentikan tugas lain.
Dengan `ulang = n`, tugas dicoba lagi setelah `jeda_ulang` detik, lalu dua
kalinya, dan seterusnya sampai `jeda_maks`. Tugas lain tetap jalan selama
menunggu; jadwal tugas itu sendiri yang lewat selama rangkaian percobaan
digabung ke rangkaian itu.

**Log** ditulis lewat pencatat `penjadwal` dari modul `log` (§2.16): gagal
sebagai `GALAT`, percobaan ulang dan jadwal yang dilewati sebagai
`PERINGATAN`, sukses sebagai `INFO`.

#### Menguji tanpa menunggu

```indonesiaku
impor penjadwal

kini = 0
fungsi jam_palsu() { kembalikan kini }
fungsi tidur_palsu(detik) {
    global kini
    kini += detik
}

p = penjadwal.Penjadwal(jam = jam_palsu, tidur = tidur_palsu)
p.tambah("tiap jam", penjadwal.Setiap(3600), fungsi() { cetak("jam", kini // 3600) })
p.tambah("tutup", penjadwal.Sekali("1970-01-01T03:00:00Z"), p.berhenti)
p.jalankan()          # jam 0, jam 1, jam 2, jam 3 -- selesai seketika
```

> **Belum tersedia:** cron pada zona waktu IANA dan DST (offset tetap sudah
> tepat untuk WIB/WITA/WIT), kunci antarproses, penyimpanan keadaan, batas waktu per
> tugas, dan berhenti anggun lewat SIGTERM. `keluar()` di dalam tugas
> mengakhiri seluruh proses.

### 2.38 `pustaka/toml.idk` — membaca dan menulis TOML

Mengurai [TOML 1.0](https://toml.io/en/v1.0.0) menjadi kamus dan menulis kamus
kembali sebagai TOML. Untuk konfigurasi aplikasi dengan skema dan lingkungan,
pakai `konfigurasi.muat(berkas = "aplikasi.toml")` (§2.23).

```indonesiaku
impor toml

data = toml.urai("""
judul = "Toko ☕"
buka = 07:30:00

[db]
port = 5432
cadangan = ["10.0.0.1", "10.0.0.2"]

[[produk]]
nama = "Palu"
harga = 12_500
[[produk]]
nama = "Paku"
""")
cetak(data["db"]["port"], data["buka"].jam)    # 5432 7
untuk p dalam data["produk"] {
    cetak(p["nama"], ambil(p, "harga", 0))     # Palu 12500, lalu Paku 0
}
data["db"]["port"] = 6543
cetak(toml.bentuk(data))
cetak(toml.urai(toml.bentuk(data)) == data)    # benar
```

| Nama | Deskripsi |
|------|-----------|
| `urai(teks, sumber="<teks>", batas_ukuran=BATAS_UKURAN, batas_kedalaman=BATAS_KEDALAMAN)` | Kamus dari teks TOML. `sumber` hanya dipakai di pesan galat |
| `baca(jalur, batas_ukuran, batas_kedalaman)` | Sama, dari berkas; ukuran diperiksa **sebelum** berkas dibaca |
| `bentuk(kamus)` | Teks TOML; hasil `urai`-nya sama dengan data asal |
| `TanggalLokal(tahun, bulan, hari)` | Tanggal tanpa jam. Turunan `TanggalWaktu` (§2.31), jadi semua operasinya berlaku; hasil operasi seperti `tambah()` adalah `TanggalWaktu` |
| `WaktuLokal(jam, menit, detik=0, mikrodetik=0)` | Jam tanpa tanggal; bidang `jam`, `menit`, `detik`, `mikrodetik`, metode `iso()` |
| `BATAS_UKURAN`, `BATAS_KEDALAMAN` | 1048576 bita dan 100 tingkat |
| `GalatTOML` | `.pesan` (`"sumber:baris:kolom: alasan"`), `.alasan`, `.sumber`, `.baris`, `.kolom` |

| TOML | Indonesiaku |
|------|-------------|
| string (`"..."`, `'...'`, dan bentuk tiga kutip) | teks |
| integer (`42`, `1_000`, `0xFF`, `0o7`, `0b1`) | bulat; di luar 64-bit adalah galat |
| float, `inf`, `nan` | desimal; di luar jangkauan (`1e999`) adalah galat |
| `true` / `false` | `benar` / `salah` |
| array, `[[larik tabel]]` | daftar |
| table, `{ tabel sebaris }` | kamus, urutan kunci dipertahankan |
| tanggal + jam | `TanggalWaktu`: ber-offset, atau naif bila tanpa offset |
| tanggal saja / jam saja | `TanggalLokal` / `WaktuLokal` |

```indonesiaku
impor toml
dari toml impor GalatTOML

untuk isi dalam ["[db]\nsandi = rahasia123", "[a]\n[a]", "a = 1\na = 2"] {
    coba {
        toml.urai(isi, "aplikasi.toml")
    } kecuali GalatTOML sebagai e {
        cetak(e.pesan)
    }
}
# aplikasi.toml:2:9: nilai tidak dikenal (teks harus berkutip)
# aplikasi.toml:2:1: tabel [a] didefinisikan dua kali
# aplikasi.toml:2:1: kunci 'a' ganda
```

- Pesan galat menyebut lokasi dan nama kunci, tetapi **tidak pernah mengutip
  nilainya**, supaya sandi yang salah tulis tidak masuk log.
- BOM UTF-8 di awal diabaikan dan CRLF dibaca sebagai baris baru. UTF-8 rusak
  dan karakter kendali mentah ditolak.
- Pecahan detik dipotong ke mikrodetik; detik 60 dan tahun 0000 ditolak.
- `bentuk()` menolak `kosong` (TOML tidak punya padanannya), kunci bukan teks,
  dan tipe lain. Tupel ditulis sebagai larik. Komentar dan tata letak berkas
  asal tidak dipertahankan.

> **Belum tersedia:** sintaks baru TOML 1.1 (tabel sebaris beberapa
> baris, escape `\e` dan `\xHH`, detik opsional).

### 2.39 `pustaka/yaml.idk` — membaca dan menulis YAML

Mengurai subset aman [YAML 1.2](https://yaml.org/spec/1.2.2/) (skema inti) dan
menulis data kembali sebagai YAML. Untuk konfigurasi aplikasi dengan skema dan
lingkungan, pakai `konfigurasi.muat(berkas = "aplikasi.yaml")` (§2.23).

```indonesiaku
impor yaml

data = yaml.urai("""
nama: Toko ☕          # komentar
negara: no            # teks "no", bukan salah
db:
  port: 5432
  cadangan: [10.0.0.1, 10.0.0.2]
produk:
- nama: Palu
  harga: 12500
- nama: Paku
catatan: |
  baris satu
  baris dua
""")
cetak(data["db"]["port"], data["negara"])      # 5432 no
untuk p dalam data["produk"] {
    cetak(p["nama"], ambil(p, "harga", 0))     # Palu 12500, lalu Paku 0
}
data["db"]["port"] = 6543
cetak(yaml.ke_yaml(data))
cetak(yaml.urai(yaml.ke_yaml(data)) == data)   # benar
```

| Nama | Deskripsi |
|------|-----------|
| `urai(teks, sumber="<teks>", batas_ukuran=BATAS_UKURAN, batas_kedalaman=BATAS_KEDALAMAN)` | Kamus, daftar, atau skalar. Dokumen kosong menghasilkan `kosong`. `sumber` hanya dipakai di pesan galat |
| `baca(jalur, batas_ukuran, batas_kedalaman)` | Sama, dari berkas; ukuran diperiksa **sebelum** berkas dibaca |
| `ke_yaml(nilai)` | Teks YAML; hasil `urai`-nya sama dengan data asal |
| `BATAS_UKURAN`, `BATAS_KEDALAMAN` | 1048576 bita dan 100 tingkat |
| `GalatYAML` | `.pesan` (`"sumber:baris:kolom: alasan"`), `.alasan`, `.sumber`, `.baris`, `.kolom` |

| YAML | Indonesiaku |
|------|-------------|
| pemetaan blok, `{a: 1}` | kamus, urutan kunci dipertahankan |
| daftar blok (`- x`), `[1, 2]` | daftar |
| teks polos, `'...'`, `"..."`, blok <code>&#124;</code> dan `>` (dengan `-`, `+`, 1–9) | teks |
| `42`, `0xFF`, `0o17` | bulat; di luar 64-bit adalah galat |
| `1.5`, `.5`, `1e3`, `.inf`, `.nan` | desimal; di luar jangkauan (`1e999`) adalah galat |
| `true` / `false` (juga `True`, `TRUE`) | `benar` / `salah` |
| `null`, `~`, tanpa nilai | `kosong` |
| `yes`, `no`, `on`, `off`, `2026-12-27`, `12:30`, `1_000` | **teks** |

**Yang tidak didukung selalu menjadi galat**, tidak pernah dibaca dengan
menebak:

- anchor `&a`, alias `*a`, kunci gabung `<<`, tag `!x` / `!!str`, dan direktif
  `%YAML`. Karena alias tidak ada, "YAML bomb" tidak mungkin, dan mengurai
  tidak pernah membangun objek;
- lebih dari satu dokumen, dan kunci ganda;
- bulat berawalan nol seperti `0812345678`: beri kutip supaya nolnya tidak
  hilang;
- kunci selain teks, bulat, dan logika (`3.10: x` harus ditulis `"3.10": x`),
  kunci eksplisit `? x`, dan `[a: 1]` atau `{a}` tanpa nilai;
- tab sebagai indentasi.

```indonesiaku
impor yaml
dari yaml impor GalatYAML

untuk isi dalam ["db:\n  sandi: \"rahasia123", "a: &x [1]\nb: *x", "a: 1\na: 2", "telepon: 0812345678"] {
    coba {
        yaml.urai(isi, "aplikasi.yaml")
    } kecuali GalatYAML sebagai e {
        cetak(e.pesan)
    }
}
# aplikasi.yaml:2:10: teks tanpa kutip penutup
# aplikasi.yaml:1:4: anchor dan alias tidak didukung (beri kutip bila ini teks)
# aplikasi.yaml:2:1: kunci 'a' ganda
# aplikasi.yaml:1:10: bilangan bulat berawalan nol ambigu (beri kutip bila ini teks)
```

- Pesan galat menyebut lokasi dan nama kunci, tetapi **tidak pernah mengutip
  nilainya**, supaya sandi yang salah tulis tidak masuk log.
- `ke_yaml()` mengutip teks yang bisa berubah tipe, termasuk bagi pembaca YAML
  1.1 (`"no"`, `"2026-12-27"`). Tupel menjadi daftar. Himpunan dan objek
  ditolak; tanggal ditulis sebagai teks lewat `w.iso()`. Komentar dan tata
  letak berkas asal tidak dipertahankan.
- BOM UTF-8 di awal diabaikan dan CRLF dibaca sebagai baris baru. UTF-8 rusak
  dan karakter kendali mentah ditolak.

### 2.40 `pustaka/ftp.idk` — klien FTP/FTPS

Memindahkan berkas ke dan dari server FTP. Tersedia sejak 1.9.0
(Fase 17 langkah 4).

```indonesiaku
impor ftp

fungsi tukar_berkas() {
    dengan ftp.Klien("ftp.contoh.id", pengguna="toko",
                     sandi=ambil_lingkungan("FTP_SANDI")) sebagai k {
        untuk e dalam k.daftar("/masuk") {
            cetak(e["nama"], e["jenis"], e["ukuran"])
        }
        k.unduh("/masuk/stok.csv", "stok.csv", timpa=benar, maks_ukuran=10000000)

        # Unggah ke nama lain dulu: unggahan yang putus tidak merusak yang lama.
        k.unggah("nota.pdf", "/keluar/nota.baru")
        k.ganti_nama("/keluar/nota.baru", "/keluar/nota.pdf")
    }
}
cetak("siap")      # panggil tukar_berkas() dengan server Anda
```

**Aman secara bawaan.** Koneksi memakai FTPS eksplisit (`AUTH TLS`): sertifikat
server selalu diverifikasi, sandi baru dikirim sesudah TLS aktif, dan isi berkas
ikut dienkripsi. Server yang tidak mendukungnya menghasilkan
`GalatKeamananFtp`; klien tidak pernah beralih diam-diam ke koneksi polos.
Untuk CA internal, isi variabel lingkungan `INDK_CA_BUNDLE`.

**FTP polos** hanya untuk server lama di jaringan tepercaya. Sandi dan isi
berkas bisa dibaca siapa pun di jalurnya, jadi harus diminta terang-terangan
dan setiap koneksi menulis peringatan ke stderr:

```indonesiaku-takjalan
ftp.Klien("192.168.1.20", pengguna="u", sandi=s, keamanan="polos")
```

| Metode | Keterangan |
|--------|-----------|
| `Klien(host, port=21, pengguna, sandi, keamanan="tls", batas_waktu=30)` | Tanpa `pengguna` dan `sandi`: login anonim. `batas_waktu` dalam detik per operasi soket dan per balasan |
| `sambung()` / `tutup()` | Dipanggil otomatis oleh `dengan` |
| `daftar(jalur=".")` | Daftar kamus `nama`, `jenis` (`"berkas"`, `"direktori"`, `"tautan"`, `"lain"`), `ukuran`, `waktu_ubah` (ISO 8601 UTC). Yang tidak diberikan server bernilai `kosong` |
| `ukuran(jalur)` | Bita, atau `kosong` bila server tidak mendukung `SIZE` |
| `unduh(jauh, lokal, timpa=salah, maks_ukuran, sha256, kemajuan)` | Kamus `jalur`, `ukuran`, `sha256`. Tujuan hanya diganti sesudah transfer terbukti lengkap |
| `unggah(lokal, jauh, maks_ukuran, kemajuan)` | Jumlah bita. **Menimpa** berkas di server |
| `ganti_nama(asal, tujuan)`, `hapus(jalur)`, `buat_direktori(jalur)` | Operasi di server |

`kemajuan(terkirim, total)` dipanggil tiap potongan; kembalikan `salah` untuk
membatalkan. Berkas besar tidak dimuat ke memori.

**Galat.** Semuanya turunan `GalatFtp`, yang turunan `GalatOS`:

| Kelas | Kapan |
|-------|-------|
| `GalatKeamananFtp` | Server menolak TLS atau perlindungan kanal data |
| `GalatSambunganFtp` | Koneksi, sertifikat, batas waktu, balasan rusak, transfer terputus |
| `GalatAutentikasiFtp` | Login ditolak |
| `GalatBalasanFtp` | Server menolak perintah; lihat `.kode` dan `.sementara` (benar untuk 4xx) |
| `GalatTransferFtp` | Batas ukuran, dibatalkan, SHA-256 salah, tujuan sudah ada |

```indonesiaku
dari ftp impor Klien, GalatBalasanFtp, GalatFtp

fungsi hapus_bila_ada(k, jalur_jauh) {
    coba {
        k.hapus(jalur_jauh)
    } kecuali GalatBalasanFtp sebagai e {
        jika e.kode != 550 { naikkan e }
    }
}

coba {
    Klien("ftp.contoh.id").hapus("/a\r\nDELE /b")
} kecuali Galat sebagai e {
    cetak(e.pesan)      # CR/LF ditolak: tidak bisa menjadi perintah kedua
}
```

Koneksi yang gagal di tengah transfer ditutup; panggil `sambung()` untuk
mencoba lagi. Ditolak (`GalatIzin`) di `--sandbox`.

> **Belum tersedia:** FTPS implisit (port 990), mode aktif, melanjutkan
> transfer, menghapus direktori, dan batas waktu untuk *membuka* koneksi.
> **SFTP bukan FTPS**: SFTP berjalan di atas SSH dan masih direncanakan
> (Fase 17 langkah 5–6).

### 2.42 `pustaka/antrean.idk` — antrean tugas latar belakang

Menyimpan pekerjaan di SQLite untuk dikerjakan proses lain, sehingga server web
bisa langsung menjawab dan pekerjaan yang gagal dicoba lagi. (Fase 21, V1.)

```indonesiaku-takjalan
impor antrean

# Di server web
q = antrean.Antrean("antrean.db")
q.masukkan("kirim_surel", {"pesanan": 17}, kunci = "surel-17")

# Di pekerja.idk: proses tersendiri, boleh dijalankan beberapa kali
p = antrean.Pekerja(antrean.Antrean("antrean.db"), sewa = 300)
p.tangani("kirim_surel", fungsi(t) { kirim(t.muatan["pesanan"]) }, ulang = 5)
p.jalankan()
```

**Jaminannya *at least once*, bukan *exactly once*.** Tugas yang berhasil
dimasukkan akan dikerjakan sampai selesai atau masuk penampungan tugas mati,
tetapi **tugas yang sama bisa berjalan lebih dari sekali**: bila pekerja mati
setelah email terkirim namun sebelum sempat melapor, email itu dikirim lagi.
Penangan harus aman diulang. `t.id` sama di setiap percobaan, jadi pakai itu
untuk memeriksa "sudah pernah?" atau sebagai kunci idempotensi ke layanan luar.

#### `Antrean`

| Nama | Deskripsi |
|------|-----------|
| `Antrean(jalur, jam=waktu)` | Buka/buat antrean di berkas SQLite. Boleh berkas yang sama dengan basis data aplikasi; tabelnya `antrean_tugas` |
| `.masukkan(nama, muatan=kosong, tunda=0, pada=kosong, kunci=kosong, koneksi=kosong)` | Tambah tugas → `id`. `tunda` dalam detik, atau `pada` berupa `TanggalWaktu`/teks ISO 8601 ber-offset |
| `.lihat(id)` | Kamus `id`, `nama`, `muatan` (teks JSON), `status`, `kunci`, `percobaan`, `siap_pada`, `galat`, `dibuat_pada`, `akhir_pada` (detik epoch), atau `kosong` |
| `.statistik()` | Per nama tugas: jumlah `menunggu`, `berjalan`, `selesai`, `mati`, dan `telat` |
| `.tugas_mati(batas=100)` | Tugas yang jatah percobaannya habis, terbaru dulu, dalam bentuk yang sama dengan `lihat()` |
| `.ulangi(id)` | Kembalikan satu tugas mati ke antrean dengan jatah penuh → `benar`/`salah` |
| `.bersihkan(umur, status="selesai")` | Hapus tugas `"selesai"` (atau `"mati"`) yang berakhir `umur` detik lalu atau lebih → jumlahnya |
| `.tutup()` | Tutup basis data |

**Muatan** adalah data JSON, paling besar 16 KB dan 100 tingkat sarang: teks,
angka, logika, `kosong`, daftar, dan kamus. Kunci kamus selalu menjadi teks. Kirim `id` pesanan, bukan
isi pesanannya. Muatan tidak pernah dijalankan sebagai kode. Muatan dan pesan
galat tersimpan apa adanya di berkas SQLite, jadi jangan memasukkan kata sandi.

**Kunci idempotensi** unik per nama tugas. Memasukkan `kunci` yang sudah ada
memberi `id` lama dan tidak mengubah apa pun, juga bila tugas itu sudah selesai
atau mati. Kuncinya dilupakan setelah tugasnya dihapus `bersihkan()`.

**Ikut transaksi aplikasi.** Dengan `koneksi`, tugas disisipkan lewat pegangan
`db_buka()` Anda ke berkas yang sama: tersimpan bersama datanya, atau batal
bersama. Tanpa `koneksi`, memanggil `masukkan()` selagi transaksi tulis Anda
masih terbuka akan menunggu 5 detik lalu gagal "database is locked".

```indonesiaku-takjalan
d = db_buka("aplikasi.db")          # berkas yang sama dengan Antrean
db_batas_tunggu(d, 5000)            # tanpa ini: gagal bila pekerja sedang menulis

db_mulai(d)
db_eksekusi(d, "INSERT INTO pesanan (barang) VALUES (?)", ["buku"])
q.masukkan("kirim_surel", {"pesanan": db_id_terakhir(d)}, koneksi = d)
db_komit(d)
```

#### `Pekerja`

| Nama | Deskripsi |
|------|-----------|
| `Pekerja(q, sewa=300, jeda_kosong=1, tidur=henti)` | `sewa`: detik sebelum tugas yang tidak dilaporkan boleh diambil pekerja lain. `jeda_kosong`: detik tidur bila tidak ada tugas |
| `.tangani(nama, kerja, ulang=3, jeda_ulang=30, jeda_maks=3600)` | Daftarkan fungsi satu argumen. Pekerja hanya mengambil nama yang ia tangani |
| `.jalankan(henti_bila=kosong)` | Gelung pekerja. `henti_bila()` diperiksa sebelum setiap tugas |
| `.berhenti()` | Panggil dari dalam penangan: tugas itu diselesaikan, lalu `jalankan()` kembali |
| `.kerjakan_satu()` | Ambil satu tugas → `salah` bila tidak ada yang siap. Dari cron: `selagi p.kerjakan_satu() { lewati }` |
| `t.id`, `t.nama`, `t.muatan`, `t.kunci`, `t.percobaan` | Isi tugas yang diterima penangan; `percobaan` mulai dari 1 |
| `t.perpanjang()` | Mulai lagi sewa penuh dari sekarang. `GalatAntrean` bila tugas sudah diambil pekerja lain |
| `GalatAntrean` | Kesalahan pemakaian |

**Sewa** harus lebih lama daripada penangan terlama. Bila tidak, pekerja lain
mengira pemegangnya mati dan mengerjakan tugas yang sama. Penangan yang panjang
memanggil `t.perpanjang()` di antara langkah-langkahnya; tidak ada perpanjangan
otomatis karena VM satu utas. Hasil dari pekerja yang sewanya sudah diambil
alih dibuang dan dicatat sebagai peringatan.

**Gagal.** Galat dari penangan membuat tugas menunggu `jeda_ulang` detik, lalu
dua kalinya, dan seterusnya sampai `jeda_maks`. Setelah `1 + ulang` percobaan
tugas menjadi `mati`. Pekerja yang mati di tengah tugas juga menghabiskan satu
percobaan, jadi tugas yang selalu mematikan prosesnya tidak berputar selamanya.
Muatan yang tidak bisa diurai langsung `mati`.

Tugas `mati` karena sewanya habis belum tentu tidak jadi: pekerjanya bisa mati
tepat sesudah pekerjaannya selesai. Periksa `galat` sebelum memanggil
`ulangi()`.

**Menunggu kunci.** `masukkan()` menunggu kunci SQLite paling lama 5 detik.
`Pekerja(q)` menaikkannya menjadi 60 detik untuk `q` itu, jadi beri pekerja
`Antrean` sendiri bila `q` juga dipakai untuk menjawab permintaan web. Sesudah
setiap tugas pekerja berhenti 10 ms supaya proses lain mendapat giliran menulis.

**Transaksi di dalam penangan** harus dibatalkan (`db_batal`) sebelum galatnya
diteruskan. Bila berkasnya sama dengan antrean, transaksi yang ditinggalkan
terbuka menguncinya: laporan gagal tidak bisa ditulis dan pekerja berhenti
setelah 60 detik dengan "database is locked". Sebab aslinya tetap tercatat di log.

```indonesiaku
impor antrean
impor log

log.ambil_pencatat("antrean").atur_ambang(log.KRITIS)     # contoh ini sengaja gagal
kini = 0
fungsi jam_palsu() { kembalikan kini }
fungsi tidur_palsu(detik) {
    global kini
    kini += detik
}

q = antrean.Antrean(":memory:", jam = jam_palsu)
p = antrean.Pekerja(q, tidur = tidur_palsu)
p.tangani("laporan", fungsi(t) {
    cetak("detik", kini, "percobaan", t.percobaan)
    naikkan "layanan mati"
}, ulang = 2, jeda_ulang = 10)

id = q.masukkan("laporan", {"bulan": 7})
p.jalankan(henti_bila = fungsi() { kembalikan panjang(q.tugas_mati()) > 0 })
# detik 0 percobaan 1, detik 10 percobaan 2, detik 30 percobaan 3
cetak(q.lihat(id)["status"], q.lihat(id)["galat"])     # mati layanan mati
cetak(q.ulangi(id))                                    # benar
```

**Memantau.** `telat` adalah berapa detik tugas tertua sudah boleh dikerjakan
tetapi belum diambil. Angka yang terus naik berarti pekerja kurang, mati, atau
tidak ada yang menangani nama itu. Hasil tiap tugas dicatat lewat pencatat
`antrean` dari modul `log` (§2.16): mati sebagai `GALAT`, percobaan ulang
sebagai `PERINGATAN`, sukses sebagai `INFO`.

> **Batas V1:** semua proses harus di satu mesin (kunci SQLite tidak andal di
> sistem berkas jaringan), dan penulisannya bergantian, jadi cocok untuk
> puluhan tugas per detik, bukan ribuan. Belum ada: backend Redis, prioritas,
> batas waktu per tugas, dan berhenti anggun lewat SIGTERM. Urutan tugas tidak
> dijamin bila pekerjanya lebih dari satu. Cara menjalankan pekerja di server
> ada di [bab 8](08_DEPLOYMENT.md), §8.12.

### 2.43 `pustaka/aliran.idk` — baca dan tulis biner bertahap

`baca_semua()` dan `bita.baca_berkas()` memuat seluruh berkas ke memori.
Modul `aliran` membacanya sepotong demi sepotong, sehingga memori mengikuti
ukuran potongan, bukan ukuran berkas: berkas 200 MB yang disalin sambil
di-hash memakai sekitar 13 MB. Datanya daftar bita (bulat `0..255`), sama
dengan modul `bita` (§2.18).

```indonesiaku
impor aliran
impor kripto

dengan aliran.buka("contoh_asal.bin", "t") sebagai f {
    f.tulis([0, 255, 128])                  # daftar bita
    f.tulis("teks ☕")                       # atau teks, sebagai UTF-8
}

# Menyalin sambil menghitung SHA-256, 64 KiB per kali
h = kripto.Sha256()
dengan aliran.buka("contoh_asal.bin") sebagai masuk {
    dengan aliran.buka("contoh_salinan.bin", "t") sebagai keluaran {
        untuk potongan dalam masuk.potongan() {
            h.perbarui(potongan)
            keluaran.tulis(potongan)
        }
    }
}
cetak(h.heksa()[:16])                       # 1cc9ff8af36fbecf

dengan aliran.buka("contoh_salinan.bin") sebagai f {
    cetak(f.pindah(1), f.baca(2))           # 1 [255, 128]
    cetak(f.baca_teks())                    # teks ☕
    cetak(f.baca(), f.posisi())             # [] 11
}
hapus_berkas("contoh_asal.bin")
hapus_berkas("contoh_salinan.bin")
```

`dengan` menutup aliran walaupun bloknya gagal. `aliran.buka(jalur, mode="b")`
memakai mode yang sama dengan `buka_berkas()`: `"b"` baca, `"t"` tulis (berkas
lama dikosongkan), `"s"` sambung di akhir.

| Metode | Hasil |
|------|-----------|
| `baca(n=65536)` | Paling banyak `n` bita; lebih pendek hanya di akhir berkas, `[]` bila habis |
| `baca_teks(n=65536)` | Teks UTF-8 dari sekitar `n` bita. Karakter yang terpotong di ujung dilengkapi; `""` bila habis |
| `baca_baris(batas=1048576, mentah=salah)` | Satu baris tanpa `\n`/`\r\n`, atau `kosong` bila habis. `mentah=benar` memberi daftar bita apa adanya, termasuk `\n` |
| `potongan(ukuran=65536)` | Generator: `untuk p dalam f.potongan()` |
| `baris(batas=1048576, mentah=salah)` | Generator: `untuk b dalam f.baris()` |
| `tulis(data)` | Menulis teks atau daftar bita → jumlah bita |
| `posisi()` | Posisi sekarang, dalam bita dari awal |
| `pindah(geser, asal="awal")` | Pindah posisi → posisi baru. `asal`: `"awal"`, `"kini"`, `"akhir"`. Tidak untuk mode `"s"` |
| `siram()` | Menyerahkan data yang ditampung ke sistem operasi |
| `tutup()` | Menutup; aman dipanggil berulang |

**Membaca baris dari berkas yang tidak dipercaya.** `batas` adalah bita
terbanyak sebelum `\n`. Baris yang lebih panjang menjadi `GalatNilai`, jadi
berkas tanpa baris baru tidak bisa menghabiskan memori. Tutup alirannya sesudah
galat ini; posisinya tidak dijanjikan.

```indonesiaku
impor aliran

tulis_semua("contoh_log.txt", "baris satu\nbaris dua\n" + "x" * 5000)
dengan aliran.buka("contoh_log.txt") sebagai f {
    coba {
        untuk baris dalam f.baris(1000) {
            cetak(baris)
        }
    } kecuali GalatNilai sebagai e {
        cetak(e.pesan)      # aliran.baca_baris(): baris melebihi batas 1000 bita
    }
}
hapus_berkas("contoh_log.txt")
```

**Galat.** `GalatOS` bila sistem operasi menolak (tidak ada, akses ditolak,
adalah direktori, disk penuh). `GalatNilai` untuk aliran yang sudah ditutup,
mode yang tidak cocok, baris terlalu panjang, dan UTF-8 rusak. `GalatTipe`
untuk tipe argumen. Sesudah galat UTF-8, posisi kembali ke sebelum pembacaan,
jadi datanya masih bisa dibaca dengan `baca()` atau `mentah=benar`. Data yang ditulis ditampung dulu, jadi disk penuh bisa baru
dilaporkan oleh `siram()`, `tutup()`, atau akhir blok `dengan`.

> **Batas V1:** satu panggilan membaca paling banyak 16 MiB, dan mode
> baca-tulis sekaligus belum ada. `siram()` tidak memaksa data sampai ke
> piringan (`fsync`). Bila isinya tidak perlu diolah, `berkas.salin_berkas()`,
> `berkas.sha256()` (§2.33), dan `kompres.gzip_berkas()` jauh lebih cepat
> karena seluruhnya berjalan di C.

### 2.44 `pustaka/mqtt.idk` — klien MQTT

MQTT adalah protokol pesan ringan yang banyak dipakai sensor dan perangkat IoT.
Pengirim **menerbitkan** pesan ke sebuah topik di **broker** (mis. Mosquitto),
dan broker meneruskannya ke semua yang **berlangganan**. Modul ini berbicara
MQTT 3.1.1 dengan QoS 0 dan 1. Ditolak (`GalatIzin`) di `--sandbox`.

```indonesiaku-takjalan
impor mqtt

k = mqtt.sambung({"host": "broker.contoh.id",           # TLS menyala sendiri
                  "pengguna": "gudang", "sandi": ambil_lingkungan("MQTT_SANDI")})
k.langgan("gudang/+/suhu", qos=1)
k.terbit("gudang/a/suhu", "27.5", qos=1)

pesan = k.terima(10)                 # paling lama 10 detik; kosong bila tidak ada
jika pesan != kosong {
    cetak(pesan.topik, pesan.teks()) # gudang/a/suhu 27.5
}
k.tutup()
```

`mqtt.sambung()` menerima kamus dengan kunci berikut; kunci lain ditolak.

| Kunci | Bawaan | Arti |
|---|---|---|
| `host` | `"127.0.0.1"` | Alamat broker |
| `tls` | menyala, kecuali host lokal | Sertifikat dan nama host **selalu** diverifikasi. CA sendiri lewat `INDK_CA_BUNDLE` |
| `port` | `8883` dengan TLS, `1883` tanpa | |
| `pengguna`, `sandi` | `""` | Kredensial |
| `sandi_tanpa_tls` | `salah` | Izin eksplisit mengirim sandi sebagai teks polos ke host bukan lokal |
| `id_klien` | acak | Harus unik di broker; wajib diisi bila `sesi_bersih: salah` |
| `sesi_bersih` | `benar` | `salah`: broker menyimpan langganan dan pesan QoS 1 selagi klien pergi |
| `jaga_hidup` | `60` | Detik keep-alive; `0` mematikannya |
| `wasiat` | `kosong` | `{"topik", "isi", "qos", "simpan"}`: diterbitkan broker bila klien hilang tanpa `tutup()` |
| `batas_waktu` | `10` | Detik menunggu satu jawaban broker |
| `maks_paket` | `1048576` | Bita terbesar satu paket masuk |
| `jeda_awal`, `jeda_maks` | `1`, `30` | Detik jeda `sambung_ulang()` |

Host lokal adalah `localhost`, `127.x.x.x`, dan `::1`. Untuk broker di jaringan
sendiri yang memang tanpa TLS, matikan TLS secara eksplisit. Sandi tetap ditolak
sampai Anda juga menyetujuinya:

```indonesiaku
impor mqtt

coba {
    mqtt.sambung({"host": "192.168.1.5", "tls": salah,
                  "pengguna": "gudang", "sandi": "rahasia"})
} kecuali GalatNilai sebagai e {
    cetak(e.pesan)
}
# mqtt.sambung(): sandi tidak dikirim tanpa TLS ke host bukan lokal; nyalakan tls, atau setel sandi_tanpa_tls: benar bila disengaja
```

| Metode | Hasil |
|---|---|
| `terbit(topik, isi, qos=0, simpan=salah)` | `isi` teks atau daftar bita. `simpan=benar`: broker menyimpannya untuk pelanggan berikutnya. QoS 1 kembali setelah broker mengakui |
| `langgan(pola, qos=0)` | QoS yang diberikan broker. `+` satu tingkat, `#` semua tingkat sisanya |
| `berhenti_langgan(pola)` | |
| `terima(tenggat=kosong)` | `Pesan`, atau `kosong` bila tenggat (detik) lewat. Tanpa tenggat menunggu terus |
| `akui()` | Mengakui pesan QoS 1 terakhir sekarang; `salah` bila tidak ada |
| `ping()` | `benar` bila broker menjawab |
| `sambung_ulang(percobaan=10)` | Nomor percobaan yang berhasil |
| `hidup()`, `ada_tertunda()`, `sesi_ada` | Tersambung? / ada pesan QoS 1 belum diakui broker? / broker masih menyimpan sesi lama? |
| `tutup()` | Pamit ke broker; wasiat tidak diterbitkan. `dengan mqtt.sambung(...) sebagai k { }` juga bisa |

`Pesan` punya `topik`, `isi` (daftar bita `0..255`, apa adanya), `teks()`
(menguraikan UTF-8), `qos`, `disimpan` (pesan tersimpan dari broker), dan `ganda`.

#### Jaminan pengiriman

- **QoS 0: paling banyak sekali.** `terbit()` tidak tahu apakah pesannya sampai.
- **QoS 1: minimal sekali, dan bisa ganda.** Bila koneksi putus sebelum
  pengakuan tiba, tidak ada yang tahu apakah pesannya sudah sampai, jadi ia
  dikirim lagi. Buat pengolahan yang aman diulang, atau sertakan nomor unik di
  isi pesan dan abaikan yang sudah pernah diolah. Jangan mengandalkan
  `pesan.ganda`: pesan ganda bisa datang tanpa tanda itu.
- **QoS 2 tidak didukung** dan ditolak dengan galat, bukan diturunkan diam-diam.

Pesan QoS 1 yang diterima baru diakui saat `terima()` berikutnya atau `akui()`,
yaitu setelah Anda selesai mengolahnya. `tutup()` tidak mengakui. Bila program
mati di tengah pengolahan, broker mengirim pesan itu lagi, asalkan
`sesi_bersih: salah`; dengan sesi bersih, pesan yang belum diolah hilang.

#### Koneksi putus

Klien tidak menyambung ulang sendiri. `sambung_ulang()` mencoba dengan jeda yang
berlipat dan diacak, memasang lagi langganan bila broker melupakannya, lalu
mengirim ulang pesan QoS 1 yang belum diakui:

```indonesiaku-takjalan
dari mqtt impor GalatKoneksiMqtt

selagi benar {
    coba {
        pesan = k.terima(30)
        jika pesan != kosong { olah(pesan) }
    } kecuali GalatKoneksiMqtt {
        k.sambung_ulang()
    }
}
```

Langganan yang kini ditolak broker dilepas; sisanya tetap dipulihkan, lalu
`sambung_ulang()` menaikkan `GalatDitolakMqtt` dengan koneksi tetap terbuka.

Bila `terbit(..., qos=1)` menaikkan `GalatKoneksiMqtt`, **jangan** memanggil
`terbit()` lagi untuk pesan itu: `sambung_ulang()` yang mengirimnya. Pesan yang
tertunda hanya ada di memori, jadi hilang bila programnya berhenti.

> **Keep-alive hanya jalan di dalam metode klien.** Bila program sibuk lebih lama
> dari `jaga_hidup` tanpa memanggil klien, broker memutus koneksi. Panggil
> `ping()` sesekali, atau naikkan `jaga_hidup`.

#### Galat

| Kelas | Kapan | Koneksi |
|---|---|---|
| `GalatKoneksiMqtt` | Gagal tersambung, putus, broker tidak menjawab | ditutup |
| `GalatProtokolMqtt` (turunannya) | Paket rusak atau melewati batas, antrean masuk penuh | ditutup |
| `GalatDitolakMqtt` | Broker menolak; `.kode` `1`–`5` saat menyambung (`4`/`5` kredensial), `128` untuk langganan | tertutup saat menyambung, tetap dipakai untuk langganan |

Semuanya turunan `GalatMqtt` → `GalatOS`, dan sandi tidak pernah muncul di
pesannya. Argumen yang salah menaikkan `GalatNilai` atau `GalatTipe`. Selama
menunggu jawaban, paling banyak 1000 pesan masuk (atau 4 × `maks_paket` bita)
ditampung untuk `terima()`.

> **Belum tersedia:** QoS 2, MQTT 5, MQTT lewat WebSocket, sertifikat klien, dan
> batas waktu untuk *membuka* koneksi TCP. Versi ini diuji dengan broker tiruan,
> belum dengan Mosquitto atau broker sungguhan lain.

### 2.45 `pustaka/lokalisasi.idk` — angka, uang, tanggal, dan pesan dua bahasa

Menulis angka, uang, dan tanggal menurut kebiasaan pembaca Indonesia (`id-ID`)
atau Amerika (`en-US`), dan menyimpan pesan aplikasi dalam beberapa bahasa.
Locale sistem operasi tidak pernah dibaca, jadi hasilnya sama di semua OS.

```indonesiaku
impor lokalisasi
impor tanggal_waktu

cetak(lokalisasi.format_angka(1234567.891, "id-ID"))      # 1.234.567,891
cetak(lokalisasi.format_angka(1234567.891, "en-US"))      # 1,234,567.891
cetak(lokalisasi.format_persen(0.256, "id-ID"))           # 26%
cetak(lokalisasi.format_uang(15000, "IDR", "id-ID"))      # Rp 15.000
cetak(lokalisasi.format_uang("1234.5", "USD", "en-US"))   # $1,234.50

w = tanggal_waktu.buat(2024, 3, 5, 13, 7)
cetak(lokalisasi.format_tanggal(w, "id-ID", "lengkap"))   # Selasa, 05 Maret 2024
cetak(lokalisasi.format_tanggal_jam(w, "en-US"))          # March 5, 2024 at 1:07 PM
```

| Fungsi | Hasil |
|---|---|
| `format_angka(nilai, lokal, desimal, pembulatan)` | Tanpa `desimal`: paling banyak tiga angka pecahan, tanpa nol di ekor |
| `format_persen(nilai, lokal, desimal = 0, pembulatan)` | `1` berarti `100%` |
| `format_uang(jumlah, kode, lokal, desimal, pembulatan)` | `IDR`, `USD`, `JPY`, dan yang didaftarkan sendiri |
| `format_tanggal(waktu, lokal, gaya = "panjang")` | Gaya `lengkap`, `panjang`, `sedang`, `pendek` |
| `format_jam(waktu, lokal, gaya = "pendek")` | Gaya `sedang` (dengan detik) dan `pendek` |
| `format_tanggal_jam(waktu, lokal, gaya, gaya_jam)` | Tanggal dan jam |
| `format_pola(waktu, pola, lokal)` | Pola sendiri: `"EEEE, d MMMM 'pukul' HH.mm"` |
| `bentuk_jamak(nilai, lokal)` | `nol`, `satu`, `dua`, `sedikit`, `banyak`, `lain` |

`lokal` boleh ditulis `id-ID`, `id_id`, atau `id`. Locale yang tidak terdaftar
adalah `GalatLokalisasi`, termasuk `en-GB`: menebak `en-US` akan menukar hari
dan bulan. Waktu ditampilkan pada jam dindingnya sendiri; ubah offsetnya lebih
dulu bila perlu (§2.31).

Hasil `format_uang` untuk simbol yang berakhir huruf (`Rp`) memakai spasi
tak-putus U+00A0, seperti CLDR, supaya simbol dan angkanya tidak terpisah
baris. Saat membandingkan teks, pakai `"Rp" + chr(160) + "15.000"`.

**Uang dan pembulatan.** `jumlah` hanya menerima:

- **bulat**, dalam satuan terkecil: `1250` dengan `"USD"` adalah `$12.50`;
- **teks desimal**, dalam satuan utama: `"12.50"`.

Tipe desimal ditolak, karena `0.1 + 0.2` sudah bergeser sebelum diformat.
Satuan terkecil `IDR` di modul ini adalah **1 rupiah**, bukan sen seperti di
ISO 4217. Layanan pembayaran yang mengirim rupiah dalam sen harus dibagi 100
dulu.

Pembulatan dikerjakan pada digitnya, bukan lewat desimal biner. Parameter
`pembulatan`:

| Nilai | Aturan | `"2.5"` tanpa desimal |
|---|---|---|
| `"menjauhi_nol"` (bawaan) | Tepat setengah dibulatkan menjauhi nol | `3` |
| `"genap"` | Tepat setengah ke digit genap | `2` |
| `"tolak"` | Galat bila ada digit bukan nol yang akan hilang | galat |

**Katalog pesan.**

```indonesiaku
impor lokalisasi

pesan = lokalisasi.Katalog({
    "id": {
        "salam": "Halo, {nama}!",
        "barang": "{n} barang di keranjang"
    },
    "en": {
        "salam": "Hello, {nama}!",
        "barang": {"satu": "{n} item in your cart", "lain": "{n} items in your cart"}
    }
}, "id")

cetak(pesan.pesan("salam", "en-US", {"nama": "Budi"}))    # Hello, Budi!
cetak(pesan.jamak("barang", 1, "en-US"))                  # 1 item in your cart
cetak(pesan.jamak("barang", 1200, "id-ID"))               # 1.200 barang di keranjang
cetak(pesan.pesan("salam", "fr-FR", {"nama": "Budi"}))    # Halo, Budi!
cetak(pesan.periksa())                                    # []
```

- Pesan dicari di `en-US`, lalu `en`, lalu bahasa bawaan (argumen kedua). Beri
  nama bahasanya `id` atau `en`; tambahkan `en-GB` hanya untuk pesan yang
  berbeda.
- `jamak()` memilih bentuk dan mengisi `{n}` dengan jumlah yang sudah diformat.
  Bahasa selain Indonesia dan Inggris harus didaftarkan dulu dengan
  `daftarkan()`. `lain` wajib ada. Bentuk yang tersedia mengikuti aturan bahasa, jadi `nol`
  tidak pernah dipakai untuk bahasa Inggris atau Indonesia.
- Parameter harus teks atau bulat. Bulat ditulis apa adanya (`2024`, bukan
  `2.024`); nilai lain diformat dulu dengan `format_*`.
- Parameter yang kurang adalah galat. Parameter berlebih diabaikan.
- Kunci yang tidak ada di semua cadangan adalah galat. Dengan
  `kunci_hilang = "kunci"`, nama kuncinya yang ditampilkan.
- `periksa()` mendaftar terjemahan yang belum ada atau parameternya berbeda.
  Panggil di `indk uji` supaya terjemahan yang tertinggal ketahuan.
- Kurung kurawal biasa ditulis `{{` dan `}}`.

> **Hasil katalog bukan HTML aman.** Parameter hanya disalin, tidak pernah
> dijalankan sebagai kode, tetapi juga tidak di-escape. Tampilkan lewat
> `{{ salam }}` di `templat` (§2.22), yang meng-escape sendiri. Jangan
> membungkusnya dengan `aman()`, dan jangan merangkainya langsung ke HTML.

**Locale dan mata uang sendiri.** Yang tidak ditulis diambil dari `dasar`.
Datanya diperiksa saat didaftarkan dan berlaku untuk seluruh proses.

```indonesiaku
impor lokalisasi
impor tanggal_waktu

lokalisasi.daftarkan("en-GB", {
    "tanggal": {"lengkap": "EEEE, d MMMM y", "panjang": "d MMMM y",
                "sedang": "d MMM y", "pendek": "dd/MM/y"},
    "jam": {"sedang": "HH:mm:ss", "pendek": "HH:mm"}
}, dasar = "en-US")
lokalisasi.daftarkan_mata_uang("GBP", 2, "£")

cetak(lokalisasi.format_tanggal(tanggal_waktu.buat(2024, 3, 5), "en-GB", "pendek"))  # 05/03/2024
cetak(lokalisasi.format_uang(1999, "GBP", "en-GB"))                                  # £19.99
```

| Kunci data | Isi |
|---|---|
| `desimal`, `ribuan` | Pemisah |
| `pola_persen`, `pola_uang` | `"{angka}%"`, `"{simbol}{angka}"` |
| `simbol_uang` | Kamus kode → simbol; yang tidak ada ditulis kodenya |
| `hari`, `hari_singkat`, `bulan`, `bulan_singkat` | Daftar nama; hari mulai Senin |
| `penanda_jam` | `["AM", "PM"]` |
| `tanggal`, `jam`, `tanggal_jam` | Kamus gaya → pola |
| `jamak` | `fungsi(bulat, pecahan)` yang mengembalikan nama bentuk; `pecahan` adalah digit di belakang koma sebagai teks |

Aplikasi web dua bahasa lengkap ada di `examples/web_dwibahasa.idk`, dan ujinya
di `examples/uji_web_dwibahasa.idk`:

{{embed:examples/web_dwibahasa.idk}}

Format `id-ID` dan `en-US` dicocokkan dengan CLDR 47. Tiga hal sengaja berbeda:
rupiah tanpa sen, nol tidak pernah bertanda minus, dan spasi biasa sebelum
`AM`/`PM`.

> **Batas V1:** belum ada nama zona waktu, bentuk ringkas (`1,2 rb`), format
> akuntansi, pemilihan bahasa dari `Accept-Language`, dan pembacaan angka
> berformat lokal. Nama `format_tanggal` juga dipakai builtin lama; pakai
> bentuk `lokalisasi.format_tanggal(...)` supaya tidak tertukar.

### 2.46 `pustaka/zona_waktu.idk` — zona waktu bernama dan DST

Mengubah waktu ke zona IANA seperti `Asia/Jakarta` atau `America/New_York`,
termasuk pergantian jam musim panas (DST). Tersedia sejak 1.9.0 (Fase 19).
Hasilnya `TanggalWaktu` biasa (§2.31) dengan offset yang berlaku saat itu.

```indonesiaku
impor tanggal_waktu
impor zona_waktu

w = tanggal_waktu.dari_iso("2026-07-01T12:00:00Z")
jkt = zona_waktu.zona("Asia/Jakarta")
ny = zona_waktu.zona("America/New_York")
cetak(jkt.ubah(w), jkt.singkatan(w))     # 2026-07-01T19:00:00+07:00 WIB
cetak(ny.ubah(w), ny.singkatan(w))       # 2026-07-01T08:00:00-04:00 EDT

rapat = ny.buat(2026, 1, 15, 9)          # jam 9 pagi di New York
cetak(rapat, ny.singkatan(rapat))        # 2026-01-15T09:00:00-05:00 EST
cetak(jkt.ubah(rapat))                   # 2026-01-15T21:00:00+07:00
```

| Nama | Deskripsi |
|------|-----------|
| `zona(nama, sumber="otomatis")` | → `Zona`. `sumber`: `"otomatis"`, `"sistem"`, atau `"bawaan"` |
| `Zona.ubah(w)` | Titik waktu yang sama pada jam zona ini; `w` harus ber-offset |
| `Zona.buat(tahun, bulan, hari, jam=0, menit=0, detik=0, mikrodetik=0, lipatan=0)` | Jam dinding di zona ini |
| `Zona.lokal(w, lipatan=0)` | Seperti `buat()`, dari `TanggalWaktu` tanpa offset |
| `Zona.status(w)` | `"tunggal"`, `"ambigu"`, atau `"tidak_ada"` untuk jam dinding `w` |
| `Zona.singkatan(w)`, `Zona.offset_detik(w)` | `"WIB"`, `25200` pada saat `w` |
| `Zona.sekarang()` | Waktu saat ini di zona ini |
| `Zona.nama`, `Zona.sumber` | Nama yang diminta; `"sistem"` atau `"bawaan"` |
| `daftar_zona()`, `versi_data()` | Semua nama di data bawaan, dan versinya (mis. `"2026e"`) |
| `GalatZona` | Nama tidak dikenal atau argumen salah; turunan `GalatTanggal` |

**Jam yang terjadi dua kali atau terlewat.** Saat jam dimundurkan, satu jam
terulang; saat dimajukan, satu jam tidak pernah ada. `lipatan` memilih
artinya, dengan titik waktu yang sama seperti `fold` di Python:

| Jam dinding | `lipatan=0` (bawaan) | `lipatan=1` |
|---|---|---|
| ambigu | kejadian pertama | kejadian kedua |
| tidak ada | digeser maju selebar celah | digeser mundur selebar celah |

```indonesiaku
impor tanggal_waktu
impor zona_waktu

ny = zona_waktu.zona("America/New_York")
cetak(ny.buat(2026, 11, 1, 1, 30))              # 2026-11-01T01:30:00-04:00
cetak(ny.buat(2026, 11, 1, 1, 30, lipatan=1))   # 2026-11-01T01:30:00-05:00
cetak(ny.buat(2026, 3, 8, 2, 30))               # 2026-03-08T03:30:00-04:00

# Menolak jam yang tidak ada, misalnya dari formulir:
pilihan = tanggal_waktu.dari_iso("2026-03-08T02:30:00")
jika ny.status(pilihan) == "tidak_ada" {
    cetak("jam itu dilewati di New York")
}
```

**Besok jam yang sama.** `tambah(hari=1)` selalu berarti 24 jam. Untuk jam
dinding yang sama, buang offsetnya, geser, lalu kembalikan ke zona:

```indonesiaku
impor zona_waktu

ny = zona_waktu.zona("America/New_York")
w = ny.buat(2026, 3, 7, 12)
cetak(ny.ubah(w.tambah(hari=1)))                             # 2026-03-08T13:00:00-04:00
cetak(ny.lokal(w.beri_offset(kosong).tambah(hari=1)))        # 2026-03-08T12:00:00-04:00
```

**Sumber data.** Di Linux dan macOS dipakai berkas sistem di
`/usr/share/zoneinfo`, jadi aturan baru ikut pembaruan sistem. Di Windows dan
image tanpa tzdata dipakai data bawaan. Aturan zona bisa berubah beberapa kali
setahun: simpan waktu yang sudah lewat dalam UTC, dan simpan janji di masa
depan sebagai jam dinding ditambah nama zona. Riwayat sebelum 1970 bisa sedikit
berbeda antarkemasan data; pakai `sumber="bawaan"` bila hasilnya harus sama di
semua mesin.

Nama zona peka huruf besar/kecil dan aman diterima dari pengguna: hanya
huruf, angka, `_`, `+`, `-`, dan `/` yang diterima, jadi `../` selalu ditolak.
Nama yang tidak dikenal melempar `GalatZona`.

### 2.47 `pustaka/asinkron.idk` — tugas serentak dalam satu utas

Menunggu beberapa hal sekaligus: beberapa layanan, atau beberapa klien. Selagi
satu tugas menunggu soket atau `henti()`, tugas lain berjalan. (Fase 20.)

```indonesiaku
impor asinkron

fungsi ambil(nama, lama) {              # pengganti panggilan ke layanan lain
    henti(lama)
    kembalikan "data " + nama
}

hasil = asinkron.jalankan(fungsi() {
    kembalikan asinkron.kelompok(fungsi(k) {
        a = k.mulai(fungsi() { kembalikan ambil("stok", 0.1) })
        b = k.mulai(fungsi() { kembalikan ambil("harga", 0.1) })
        kembalikan [a.tunggu(), b.tunggu()]
    })
})
cetak(hasil)      # ["data stok", "data harga"], sekitar 0,1 detik, bukan 0,2
```

Tidak ada kata kunci baru, dan fungsi biasa seperti `ambil()` tidak perlu ditulis
ulang. Pustaka di atas `soket_*` polos (misalnya `http`, `redis`, `pg` tanpa TLS)
ikut bisa berjalan serentak.

| Fungsi | Deskripsi |
|--------|-----------|
| `asinkron.jalankan(kerja)` | Menjalankan `kerja()` sebagai tugas pertama sampai selesai. Mengembalikan hasilnya atau menaikkan galatnya |
| `asinkron.kelompok(kerja, batas = 0)` | Memanggil `kerja(k)`, lalu menunggu semua tugas yang dimulai lewat `k`. `batas` membatasi jumlah tugas serentak (0 = tanpa batas) |
| `k.mulai(kerja, nama = kosong)` | Memulai `kerja()` sebagai tugas; mengembalikan `Tugas`. Menunggu bila kelompok sudah penuh |
| `k.galat_lain` | Galat yang muncul sesudah galat pertama |
| `t.tunggu()` | Hasil tugas, atau menaikkan galatnya. Boleh dipanggil lebih dari sekali |
| `t.batalkan()` | Meminta tugas berhenti; tidak menunggu |
| `t.selesai()` | Apakah tugas sudah selesai |
| `asinkron.batas_waktu(detik, kerja)` | Hasil `kerja()`, atau `GalatBatasWaktu` sesudah `detik` |
| `asinkron.lindungi(detik, kerja)` | Menjalankan pembersihan yang perlu menunggu walau tugasnya sudah dibatalkan, paling lama `detik` |
| `asinkron.tidur(detik)` | Sama dengan `henti()`. `tidur(0)` hanya menyerahkan giliran |

Selain `jalankan()`, semuanya hanya berlaku di dalam `asinkron.jalankan()`.

**Galat.** Galat pertama yang lolos dari sebuah tugas membatalkan tugas lain di
kelompoknya. `kelompok()` menunggu semuanya bersih, lalu menaikkan galat itu.
Menangkapnya di `t.tunggu()` tidak mencegah pembatalan: bila satu kegagalan
boleh terjadi, tangkap **di dalam** tugasnya. Tugas yang dibatalkan bukan
kegagalan: kelompoknya tetap sukses, termasuk bila tugas itu berhenti karena
`tunggu()` pada tugas lain yang dibatalkan.

```indonesiaku
impor asinkron
dari asinkron impor GalatBatasWaktu

asinkron.jalankan(fungsi() {
    coba {
        asinkron.kelompok(fungsi(k) {
            k.mulai(fungsi() {
                coba { henti(60) } akhirnya { cetak("ditutup rapi") }
            })
            k.mulai(fungsi() { henti(0.01); naikkan GalatNilai("stok habis") })
        })
    } kecuali GalatNilai sebagai e {
        cetak(e.pesan)                        # ditutup rapi, lalu stok habis
    }

    coba {
        asinkron.batas_waktu(0.05, fungsi() { henti(60) })
    } kecuali GalatBatasWaktu {
        cetak("terlalu lama")
    }
})
```

**Pembatalan** tiba sebagai `GalatDibatalkan` di titik tunda berikutnya, jadi
`akhirnya` dan `dengan` tetap berjalan. Pembatalan melekat: bila `kecuali e`
menelannya, ia muncul lagi di titik tunda sesudahnya. Karena itu pembersihan
yang perlu menunggu, misalnya mengirim `ROLLBACK`, harus dibungkus
`asinkron.lindungi()`. Tulis `dari asinkron impor GalatDibatalkan` lalu naikkan
lagi galatnya bila Anda menangkapnya.

**Kapan tugas berganti.** Hanya di titik tunda: `henti()`, `soket_terima()`,
`soket_baca()`, `soket_baca_bita()`, `soket_tulis()`, `soket_sambung()`,
`tunggu()`, akhir `kelompok()`, dan `mulai()` pada kelompok yang penuh. Di
antara dua titik itu tidak ada tugas lain yang menyela. Pola "baca, tunggu,
tulis" pada data bersama tetap berbahaya:

```indonesiaku
impor asinkron
s = {"saldo": 100}
fungsi tarik() {
    lama = s["saldo"]
    henti(0.01)                    # tugas lain berjalan di sini
    s["saldo"] = lama - 10         # menimpa penarikan tugas lain
}
asinkron.jalankan(fungsi() {
    asinkron.kelompok(fungsi(k) { k.mulai(tarik); k.mulai(tarik) })
})
cetak(s["saldo"])                  # 90, bukan 80
```

Hitung ulang dari `s["saldo"]` sesudah menunggu, atau jangan menunggu di antara
membaca dan menulis.

**Yang tetap menahan semua tugas:**

- Perhitungan panjang, termasuk `hash_sandi()`. Semuanya satu utas dan satu
  inti CPU; `asinkron` tidak mempercepat hitungan.
- Soket TLS (`tls_mulai`), pencarian nama host, SQLite, berkas, dan program lain
  yang dijalankan lewat modul `proses`.
- Menunggu di dalam panggilan balik bawaan (`peta`, `saring`), metode ajaib,
  generator, atau badan modul yang sedang diimpor. Hasilnya tetap benar, hanya
  tidak serentak. `kelompok()` dan `tunggu()` di sana menaikkan galat.

Server web memakainya lewat `app.jalankan(port, serentak = N)`; lihat §*Menjalankan
server* pada modul `web`. Debugger `indk awakutu` belum mengenal tugas: langkah dan tumpukan hanya
memperlihatkan tugas yang sedang berjalan.

**Kapan memakainya?** Bila program menghabiskan waktu untuk **menunggu** beberapa
hal. Untuk satu hal setiap saat, kode biasa lebih sederhana. Untuk pekerjaan yang
harus selamat bila proses mati, pakai [`antrean`](#242-pustakaantreanidk--antrean-tugas-latar-belakang).

## 3. Aplikasi Contoh: Todo-list JSON DB

Dua aplikasi contoh lengkap menunjukkan penggunaan pustaka standar untuk
membangun aplikasi nyata dengan penyimpanan JSON.

### 3.1 CRUD berbasis command-line

`examples/todo_cli.idk` — memetakan operasi REST ke perintah CLI
(`tambah`=POST, `daftar`/`lihat`=GET, `selesai`/`ubah`=PUT, `hapus`=DELETE):

{{embed:examples/todo_cli.idk}}

### 3.2 Server REST API (HTTP)

`examples/todo_server.idk` — server HTTP sungguhan (soket TCP) dengan endpoint
`GET/POST/PUT/DELETE /todos`:

{{embed:examples/todo_server.idk}}

### 3.3 CRUD REST API di atas SQLite

`examples/api_siswa.idk` — menggabungkan tiga bagian yang sudah dibahas
menjadi satu aplikasi: `web.Aplikasi` untuk routing dan `app.jalankan()`,
builtin `db_*` untuk SQLite, dan `pustaka/json.idk` untuk badan respons.

Bedanya dengan `todo_server.idk`: penyimpanannya SQLite (bukan JSON di
memori), gelung servernya milik pustaka (bukan ditulis tangan), dan validasi
badan ada di satu fungsi yang dipakai POST maupun PUT.

Dua hal yang mudah salah dan sengaja ditunjukkan di sini:

- **`db_baris_terpengaruh()` sesudah UPDATE/DELETE.** Tanpa itu, `PUT` atau
  `DELETE` ke id yang tidak ada tetap menjawab `200` seolah berhasil, padahal
  tidak ada baris yang tersentuh.
- **Parameter `?`, bukan perangkaian teks SQL.** Nama dari klien tidak pernah
  masuk ke dalam teks query, jadi badan seperti
  `{"nama": "Evil'); DROP TABLE siswa;--"}` tersimpan sebagai nama biasa dan
  tabelnya tetap utuh. `tests/api_siswa_server.sh` membuktikannya.

{{embed:examples/api_siswa.idk}}

---

Bab berikutnya: [8. Deployment](08_DEPLOYMENT.md) — menaruh server ini di
internet dengan Docker, reverse proxy, dan TLS.
