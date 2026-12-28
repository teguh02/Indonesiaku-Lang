<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Rencana Fitur: Klien MQTT 3.1.1 (Fase 25 langkah 5–7, bagian MQTT)

- **Status:** selesai (V1; yang ditunda di §6)
- **Target versi:** `[Belum dirilis]`
- **Pemilik:** Teguh Rijanandi dan kontributor

## 1. Masalah

Aplikasi web yang menerima data sensor atau mengirim perintah ke perangkat IoT
biasanya berbicara MQTT ke sebuah broker. Hari ini pengguna harus menyusun
paket biner sendiri di atas `soket_*`. AMQP/RabbitMQ di luar cakupan rencana ini.

## 2. API

```indonesiaku
impor mqtt
dari mqtt impor GalatKoneksiMqtt

k = mqtt.sambung({"host": "broker.contoh.id", "pengguna": "sensor",
                  "sandi": ambil_lingkungan("MQTT_SANDI"),
                  "id_klien": "gudang1", "sesi_bersih": salah})
k.langgan("gudang/+/suhu", qos=1)
k.terbit("gudang/a/suhu", "27.5", qos=1)
pesan = k.terima(10)          # Pesan, atau kosong bila 10 detik berlalu
k.tutup()
```

Tidak ada sintaks, kata kunci, builtin, atau kode C baru. Modul `.idk` murni di
atas `soket_sambung`, `tls_mulai`, `soket_baca_bita`, dan `soket_tulis`.

## 3. Semantik dan keputusan

| Hal | Keputusan | Alasan |
|---|---|---|
| Konfigurasi | kamus, kunci tak dikenal ditolak | sama dengan `redis`; salah ketik `password` tidak boleh berarti tanpa sandi |
| TLS | bawaan menyala, kecuali host lokal (`localhost`, `127.x.x.x`, `::1`); selalu terverifikasi | tidak ada cara mematikan verifikasi |
| Sandi tanpa TLS ke host bukan lokal | `GalatNilai` sebelum menyambung, kecuali `sandi_tanpa_tls: benar` | sandi MQTT melintas sebagai teks polos |
| QoS 2 | ditolak: terbit/langgan/wasiat `GalatNilai`, pesan masuk QoS 2 `GalatProtokolMqtt` | butuh penyimpanan status empat langkah yang bertahan lintas koneksi; tanpa itu janji "tepat sekali" bohong |
| `terbit(qos=1)` | menunggu PUBACK, satu pesan dalam perjalanan | galat muncul di tempat pesan dikirim |
| QoS 1 tanpa PUBACK | koneksi ditutup, pesan disimpan, `sambung_ulang()` mengirimnya lagi dengan DUP | minimal sekali, bisa ganda |
| PUBACK pesan masuk | dikirim saat `terima()` berikutnya atau `akui()`, tidak oleh `tutup()` | mengakui sebelum diolah berarti pesan hilang bila program mati |
| Sambung ulang | eksplisit, jeda berlipat dengan acakan, percobaan terbatas | pemanggil yang tahu kapan berhenti; penolakan kredensial tidak diulang |
| Langganan | dipasang ulang bila broker tidak menyimpan sesi; tanda itu bertahan sampai semuanya terpasang, dan yang kini ditolak dilepas lalu dilaporkan | tanpa itu klien hidup tetapi tidak pernah menerima apa pun |
| Paket rusak | `GalatProtokolMqtt`, koneksi ditutup | posisi aliran tidak lagi diketahui |
| Batas | `maks_paket` (bawaan 1 MiB) diperiksa dari kepala; antrean masuk 1000 pesan dan 4 × `maks_paket` | satu bita data memakai 16 bita RAM |
| Keep-alive | PINGREQ dikirim di dalam `terima()`/`terbit()`; tanpa jawaban dalam `batas_waktu` berarti putus | tidak ada utas latar; program yang lama tidak memanggil klien harus memanggil `ping()` |

Hierarki galat: `GalatMqtt < GalatOS`; `GalatKoneksiMqtt`,
`GalatProtokolMqtt < GalatKoneksiMqtt`, dan `GalatDitolakMqtt` (`.kode`).
Argumen yang salah tetap `GalatNilai`/`GalatTipe`. `--sandbox`: `GalatIzin`.

`waktu()` beresolusi satu detik dan bisa melompat, jadi tenggat dihitung dari
jumlah batas waktu baca yang habis, dengan `waktu()` sebagai pagar atas.

## 4. Berkas

`pustaka/mqtt.idk`, `examples/pustaka_mqtt.idk` + golden, `tests/galat/mqtt_*`,
`tests/mqtt_broker.sh` + `tests/bantu/broker_mqtt.py` +
`tests/bantu/klien_mqtt.idk` + `tests/data/mqtt_broker.txt`, `test_all.sh`,
`test.yml`, panduan §2.44, katalog, `docs/TESTING/` (MQT-01, OTO-33–35),
CHANGELOG, ROADMAP, README, AGENTS.

## 5. Pengujian

Broker tiruan lokal (Python, 127.0.0.1, port bebas) yang memeriksa setiap paket
klien dengan ketat dan memicu: kredensial salah, paket terbelah per bita,
terpotong, macet, raksasa, panjang rusak, bukan MQTT, QoS 2, topik bukan UTF-8,
SUBACK salah, tanpa PUBACK, tanpa PINGRESP, putus lalu sambung ulang, pesan QoS 1
ganda, wasiat, topik non-ASCII, payload 0..255. TLS: CA tepercaya, CA lain, nama
host salah, broker polos. `--sandbox`.

## 6. Risiko

- Belum diuji dengan broker sungguhan.
- Ditunda: QoS 2, MQTT 5, WebSocket, sertifikat klien, batas waktu membuka
  koneksi TCP, AMQP.
- Winsock menyatakan keadaan soket sesudah `SO_RCVTIMEO` habis tidak dijamin.
  Klien ini terus memakai soket itu saat menunggu pesan. Kehilangan data karena
  hal itu tidak pernah teramati, tetapi tidak bisa dikecualikan; jalan keluarnya
  adalah penantian kesiapan soket dari Fase 20.
