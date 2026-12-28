<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Perbaikan: `buang` pada sasaran bertingkat

- **Status:** selesai
- **Target versi:** rilis berikutnya
- **Pemilik:** pemeliharaan kompilator

## 1. Masalah

`buangFromBase()` memancarkan opcode hapus begitu melihat trailer pertama. Sisa
sasaran lalu dibaca sebagai pernyataan baru, sehingga data yang salah terhapus
tanpa galat:

| Kode | Dulu | Kini |
|---|---|---|
| `buang o.k["b"]` | atribut `k` hilang | kunci `"b"` hilang |
| `buang d["x"]["y"]` | `d["x"]` hilang | `d["x"]["y"]` hilang |
| `buang f()` | nama `f` hilang | galat kompilasi |
| `buang f()[0]` | nama `f` hilang | elemen hasil `f()` hilang |
| `buang o.a.b` | galat sintaks | atribut `b` hilang |

## 2. Semantik

Sama dengan `del` Python: semua bagian kecuali yang terakhir dibaca biasa, lalu
bagian terakhir dihapus. Berbeda dari Python, irisan (`buang a[0:2]`) ditolak,
karena irisan Indonesiaku hanya bisa dibaca. Hasil panggilan ditolak di keduanya.

## 3. Implementasi

`src/compiler.c`: tiap trailer dikompilasi oleh aturan baca biasa (`subscript`,
`dot`, `call`), lalu opcode baca terakhir diganti (`OP_INDEX_GET` menjadi
`OP_INDEX_DELETE`, `OP_GET_PROPERTY` menjadi `OP_DELETE_PROPERTY`). Ukuran
operannya sama, dan tidak ada opcode baru.

`pustaka/uji_http.idk` tidak lagi menghindari bug ini.

## 4. Pengujian

- Golden `examples/buang_bertingkat.idk`.
- `tests/galat/buang_irisan`, `buang_panggilan`, `buang_panggilan_metode`.
- `KOL-02` di ketiga berkas `docs/TESTING/`.

## 5. Risiko

Program yang tanpa sengaja bergantung pada penghapusan yang salah akan berubah.
Bentuk satu tingkat menghasilkan bytecode yang sama seperti sebelumnya.
