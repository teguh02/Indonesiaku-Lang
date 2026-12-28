<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Memasang di server

## Tujuan

- Memisahkan pengaturan dari kode.
- Menambah pemeriksaan kesehatan dan log.
- Tahu apa saja yang harus siap sebelum aplikasi dibuka ke internet.

Ini pelajaran terakhir untuk aplikasi rak buku. Rincian Docker, nginx, dan TLS
ada di [panduan Deployment](../docs.html#panduan/08_DEPLOYMENT.md); di sini kita
menyiapkan aplikasinya.

## Pengaturan dari luar

Port, lokasi basis data, dan apakah situs memakai HTTPS berbeda di setiap mesin.
Simpan sebagai `pengaturan.idk`:

```indonesiaku berkas=pengaturan.idk
impor konfigurasi

SKEMA = {
    "port": {"tipe": "bulat", "bawaan": 8080},
    "alamat": {"bawaan": "127.0.0.1"},
    "basis_data": {"bawaan": "rak.db"},
    "https": {"tipe": "logika", "bawaan": salah}
}

# Urutan menang: variabel lingkungan RAK_*, lalu berkas .env, lalu bawaan.
fungsi muat(isi_lingkungan = kosong) {
    kembalikan konfigurasi.muat(berkas = ".env", berkas_opsional = benar,
        awalan_lingkungan = "RAK_", skema = SKEMA, isi_lingkungan = isi_lingkungan)
}
```

Nilai yang salah menghentikan program saat dinyalakan, bukan di tengah jalan:

```indonesiaku
impor pengaturan
dari konfigurasi impor GalatKonfigurasi

cetak(pengaturan.muat({})["port"])
cetak(pengaturan.muat({"RAK_PORT": "9000", "RAK_HTTPS": "true"}))
coba {
    pengaturan.muat({"RAK_PORT": "banyak"})
} kecuali GalatKonfigurasi sebagai e {
    cetak(e.pesan)
}
```

```keluaran
8080
Konfigurasi({"port": 9000, "alamat": "127.0.0.1", "basis_data": "rak.db", "https": benar})
konfigurasi tidak sah:
  - 'port' dari lingkungan RAK_PORT bukan bulat: "banyak"
```

Kata sandi dan kunci rahasia juga ditaruh di lingkungan atau `.env`, dan `.env`
tidak pernah dimasukkan ke git.

## Titik masuk produksi

Ganti `jalankan.idk`:

```indonesiaku berkas=jalankan.idk server=/health
impor aplikasi
impor log
impor masuk
impor pengaturan
impor rak

p = pengaturan.muat()
log.atur(format = "json")
k = rak.buka(p["basis_data"])

app = aplikasi.buat(k, https = p["https"])
untuk jalur dalam ["/health", "/ready", "/metrics"] {
    tambah(masuk.TANPA_MASUK, jalur)
}
app.pantau(periksa_siap = fungsi() {
    k.ambil_satu("SELECT 1")
    kembalikan benar
})

log.info(f"mendengarkan di {p["alamat"]}:{p["port"]}")
app.jalankan(p["port"], alamat = p["alamat"])
```

`app.pantau` menambah tiga rute untuk alat pemantau. Alat itu tidak punya akun,
jadi ketiganya didaftarkan ke `TANPA_MASUK`; tanpa itu mereka ikut terkunci.

| Rute | Isi |
|---|---|
| `/health` | Proses hidup |
| `/ready` | Siap melayani; di sini, basis data bisa dibaca |
| `/metrics` | Angka untuk Prometheus; jangan dibuka ke publik |

`https = benar` membuat kuki sesi hanya dikirim lewat HTTPS. Nyalakan segera
setelah TLS terpasang di reverse proxy.

## Susunan di server

```text
peramban --HTTPS--> nginx (TLS, batas laju) --HTTP--> indk jalankan.idk
                                                       127.0.0.1:8080
```

Biarkan `alamat` tetap `127.0.0.1` supaya aplikasi hanya bisa dicapai lewat
nginx. Contoh `/etc/systemd/system/rak-buku.service`, supaya aplikasi menyala
sendiri dan dihidupkan lagi bila berhenti:

```text
[Unit]
Description=Rak buku
After=network.target

[Service]
User=rakbuku
WorkingDirectory=/srv/rak-buku
Environment=RAK_HTTPS=true
ExecStart=/usr/local/bin/indk jalankan.idk
Restart=on-failure

[Install]
WantedBy=multi-user.target
```

Di belakang nginx, semua permintaan tampak datang dari alamat nginx. Daftarkan
alamat itu supaya pembatas percobaan masuk melihat alamat pengunjung yang asli:
`app.proxy_tepercaya(["127.0.0.1"])`.

## Daftar periksa

- [ ] `indk uji uji_aplikasi.idk` lulus di mesin yang sama dengan server.
- [ ] HTTPS aktif, dan `RAK_HTTPS=true`.
- [ ] Aplikasi berjalan sebagai pengguna biasa, bukan root.
- [ ] `/metrics` ditutup dari publik di nginx.
- [ ] `rak.db` dicadangkan, dan cadangannya pernah dicoba dipulihkan.
- [ ] Tahu batasnya: server melayani satu permintaan pada satu waktu.

Daftar yang lebih lengkap ada di
[panduan Deployment](../docs.html#panduan/08_DEPLOYMENT.md).

> **Belum dirilis.** Versi sesudah 1.8.0 menyediakan `indk buat aplikasi nama`,
> yang menyiapkan susunan seperti ini lengkap dengan uji dan CI. Lihat
> [Membuat Proyek](../docs.html#panduan/11_MEMBUAT_PROYEK.md).

## Latihan

Tambahkan pengaturan `log` yang hanya boleh berisi `debug`, `info`, atau
`peringatan`, dengan bawaan `info`. Buktikan bahwa nilai lain ditolak. Petunjuk:
atribut skema `pilihan`.

<details>
<summary>Jawaban</summary>

```indonesiaku
impor konfigurasi
impor pengaturan

skema = pengaturan.SKEMA
skema["log"] = {"pilihan": ["debug", "info", "peringatan"], "bawaan": "info"}

fungsi tingkat_log(isi) {
    kembalikan konfigurasi.muat(awalan_lingkungan = "RAK_", skema = skema,
        isi_lingkungan = isi)["log"]
}

cetak(tingkat_log({}), tingkat_log({"RAK_LOG": "debug"}))
coba {
    tingkat_log({"RAK_LOG": "semua"})
} kecuali e {
    cetak(e.pesan)
}
```

```keluaran
info debug
konfigurasi tidak sah:
  - 'log' dari lingkungan RAK_LOG harus salah satu dari ["debug", "info", "peringatan"], bukan "semua"
```

Di `jalankan.idk`, teruskan nilainya: `log.atur(p["log"], "json")`.

</details>

## Setelah ini

Anda sudah membuat aplikasi web lengkap. Untuk menambah kemampuan:

- pengiriman email, antrean, dan penjadwal:
  [Pustaka Standar](../docs.html#panduan/07_PUSTAKA_STANDAR.md)
- memakai pustaka orang lain:
  [Manajer Paket](../docs.html#panduan/10_MANAJER_PAKET.md)

## Referensi terkait

- [`konfigurasi.muat`](../referensi/#konfigurasi.muat),
  [`web.Aplikasi`](../referensi/#web.Aplikasi),
  [`log.atur`](../referensi/#log.atur), [`log.info`](../referensi/#log.info)
