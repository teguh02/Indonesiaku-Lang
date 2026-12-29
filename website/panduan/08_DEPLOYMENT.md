<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# 8. Deployment

Bab ini tentang menaruh server Indonesiaku di internet tanpa membuat lubang.

Semua konfigurasi di sini ada di repo sebagai `docker/aplikasi/` dan sudah
dijalankan sungguhan: image dibangun, stack dinyalakan, permintaan dikirim,
dan isolasinya diperiksa. Angka-angka di bawah adalah hasil pengujian itu,
bukan perkiraan.

---

## 8.1 Batas yang harus disadari lebih dulu

Bawaan `app.jalankan()` melayani **satu permintaan pada satu waktu**, dan VM
Indonesiaku hanya satu utas, jadi:

- permintaan yang lambat **menahan** permintaan berikutnya. `serentak = N`
  menghilangkan ini untuk penangan yang menunggu jaringan, tetapi tidak untuk
  hitungan, SQLite, berkas, TLS keluar, dan `hash_sandi()`;
- reverse proxy **tidak** mengubah itu — ia hanya menampung koneksi di depan;
- server ini **bukan** server produksi mandiri.

Yang masuk akal: aplikasi internal, prototipe, API dengan trafik kecil, atau
layanan di belakang proxy yang sudah membatasi laju. Yang tidak: situs publik
bertrafik tinggi.

Sisanya bab ini menjelaskan cara memperkecil akibat dari batasan itu.

---

## 8.2 Risiko membuka port

Jalur termudah adalah yang paling berbahaya:

```bash
# JANGAN. Server langsung menghadap internet.
indk server.idk
```

Bawaan `app.jalankan()` mengikat `127.0.0.1`, jadi di VPS biasa server itu
belum terbuka ke luar — ini disengaja. Masalahnya muncul ketika orang
"memperbaiki" keterbatasan itu dengan `"0.0.0.0"` supaya bisa diakses, lalu
server berada di internet tanpa TLS, tanpa batas laju, dan tanpa batas ukuran
permintaan.

### Docker menembus ufw

Ini jebakan yang memakan banyak orang:

```bash
ufw default deny incoming
ufw allow 22
docker run -p 8080:80 ...     # port 8080 TETAP terbuka ke seluruh internet
```

`ufw` hanya mengatur chain `INPUT`. Docker menulis aturan iptables-nya sendiri
di chain `DOCKER` yang digantung pada `FORWARD`/`PREROUTING`, dan paket untuk
port yang dipublikasikan dialihkan **sebelum** aturan `ufw` sempat dilihat.
Ini perilaku terdokumentasi Docker, bukan bug.

Cara menutupnya: **ikat ke localhost**, lalu biarkan hanya reverse proxy yang
menghadap keluar.

```yaml
ports:
  - "127.0.0.1:8080:80"     # hanya dari host ini
```

Bedakan dengan `"8080:80"` yang berarti seluruh internet.

---

## 8.3 Dockerfile aplikasi

`docker/aplikasi/Dockerfile` — dua tahap, supaya toolchain C tidak ikut ke
image akhir:

```dockerfile
FROM alpine:3.20 AS build
RUN apk add --no-cache build-base
WORKDIR /src
COPY src ./src
COPY Makefile .
RUN make clean && make && strip indk

FROM alpine:3.20
RUN addgroup -g 10001 -S app && adduser -u 10001 -S -G app app
COPY --from=build /src/indk /usr/local/bin/indk
COPY pustaka /usr/local/share/indonesiaku/pustaka
WORKDIR /app
COPY --chown=app:app docker/aplikasi/server.idk ./server.idk
USER app
EXPOSE 8080
ENTRYPOINT ["indk", "server.idk"]
```

Empat hal yang penting dan mudah terlewat:

- **`USER app` dengan UID tetap `10001`.** Proses tidak berjalan sebagai root;
  UID yang pasti membuat izin bind mount bisa diatur dari host tanpa menebak.
- **Pustaka di `/usr/local/share/indonesiaku/pustaka`.** Interpreter di
  `/usr/local/bin` menemukannya sendiri, jadi `impor web` bekerja dari
  direktori kerja mana pun.
- **`ENTRYPOINT` bentuk exec**, bukan bentuk shell. Dengan bentuk exec `indk`
  menjadi PID 1 dan menerima `SIGTERM` dari `docker stop` langsung; dengan
  bentuk shell, shell menelan sinyalnya dan container baru mati setelah
  timeout.
- **`EXPOSE` tidak membuka apa pun.** Itu hanya dokumentasi di metadata image.

---

## 8.4 Mengikat `0.0.0.0` di dalam container

Di dalam container, bawaan `127.0.0.1` **tidak cukup**: loopback di sana
adalah loopback milik container itu sendiri, jadi reverse proxy di container
lain mendapat `Connection refused` padahal server jelas hidup dan log-nya
menulis "server siap".

```indonesiaku-takjalan
# Di dalam container, argumen kelima wajib "0.0.0.0".
app.jalankan(8080, 10, 0, benar, "0.0.0.0")
```

`soket_dengar()` juga menerima argumen kedua yang sama:

```indonesiaku-takjalan
variabel server = soket_dengar(8080, "0.0.0.0")
```

Hanya `"127.0.0.1"` dan `"0.0.0.0"` yang diterima; teks lain ditolak dengan
galat, bukan diam-diam jatuh ke loopback — salah ketik yang didiamkan membuat
server tampak hidup tapi tidak bisa dihubungi.

Yang membuat `"0.0.0.0"` tetap aman di sini adalah lapisan compose: aplikasi
tidak punya `ports:` dan berada di jaringan `internal`, jadi "semua
antarmuka" berarti jaringan Docker internal — bukan internet.

---

## 8.5 Compose: aplikasi + reverse proxy

`docker/aplikasi/docker-compose.yml`. Pembagiannya sederhana: **hanya proxy
yang menghadap keluar.**

```yaml
services:
  proxy:
    image: nginx:1.27-alpine
    ports:
      - "127.0.0.1:8080:80"      # hanya localhost
    volumes:
      - ./nginx.conf:/etc/nginx/nginx.conf:ro
    networks: [publik, internal]
    read_only: true
    tmpfs:
      - /var/cache/nginx:size=32m
      - /var/run:size=1m
    cap_drop: [ALL]
    cap_add: [CHOWN, SETUID, SETGID, DAC_OVERRIDE, NET_BIND_SERVICE]
    security_opt: [no-new-privileges:true]
    pids_limit: 128
    mem_limit: 128m
    cpus: 0.50

  app:
    build:
      context: ../..
      dockerfile: docker/aplikasi/Dockerfile
    # TIDAK ADA ports: sama sekali
    networks: [internal]
    user: "10001:10001"
    read_only: true
    tmpfs: [/tmp:size=16m]
    cap_drop: [ALL]
    security_opt: [no-new-privileges:true]
    pids_limit: 64
    mem_limit: 128m
    cpus: 0.50

networks:
  publik:
    driver: bridge
  internal:
    driver: bridge
    internal: true     # tanpa gateway → tidak bisa keluar internet
```

Jalankan:

```bash
docker compose -f docker/aplikasi/docker-compose.yml up -d --build
curl http://127.0.0.1:8080/
```

### Apa arti tiap pembatas

| Pengaturan | Akibatnya |
|---|---|
| `read_only: true` | Rootfs tidak bisa ditulis. Penyerang tidak bisa menaruh berkas. |
| `tmpfs` | Satu-satunya tempat tulis, di memori, hilang saat restart. |
| `cap_drop: ALL` | Semua privilege Linux dilepas. |
| `no-new-privileges` | Proses tidak bisa menaikkan privilege lewat setuid. |
| `user: "10001:10001"` | Bukan root di dalam container. |
| `pids_limit` | Fork bomb tidak menjatuhkan host. |
| `mem_limit`, `cpus` | Satu container tidak menghabiskan mesin. |
| `internal: true` | Aplikasi tidak bisa menghubungi internet keluar. |

Isolasi ini diperiksa, bukan diasumsikan:

```
app dari host        : tidak terjangkau
app ke internet      : wget: bad address 'example.com'
user di container    : 10001
tulis ke /app        : Read-only file system
```

---

## 8.6 Reverse proxy

`docker/aplikasi/nginx.conf` — proxy menyelesaikan yang tidak dilakukan
aplikasi:

```nginx
client_max_body_size 1m;
limit_req_zone $binary_remote_addr zone=perip:10m rate=10r/s;
client_body_timeout 10s;
client_header_timeout 10s;
server_tokens off;

upstream aplikasi {
    server app:8080;
    keepalive 16;
}

server {
    listen 80;
    location / {
        limit_req zone=perip burst=20 nodelay;
        proxy_pass http://aplikasi;
        proxy_http_version 1.1;
        proxy_set_header Connection "";
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
        proxy_connect_timeout 3s;
        proxy_read_timeout 15s;
    }
}
```

**Batas laju bukan hiasan di sini.** Aplikasi hanya punya satu utas, jadi
satu klien yang membanjiri membuat semua yang lain menunggu.
Dengan konfigurasi di atas, 40 permintaan beruntun menghasilkan 24 × `200` dan
16 × `503` — yang berlebih ditolak proxy sebelum menyentuh aplikasi.

Batas ukuran juga ditegakkan sebelum aplikasi membaca sebita pun: unggahan 2 MB
dijawab `413`.

---

## 8.7 TLS

Stack bawaan jalan di HTTP karena sertifikat butuh domain. Untuk produksi,
ubah blok server menjadi:

```nginx
server {
    listen 443 ssl;
    http2 on;
    server_name contoh.id;

    ssl_certificate     /etc/nginx/tls/fullchain.pem;
    ssl_certificate_key /etc/nginx/tls/privkey.pem;
    ssl_protocols       TLSv1.2 TLSv1.3;
    ssl_prefer_server_ciphers off;
    ssl_session_cache   shared:SSL:10m;
    ssl_session_timeout 1d;

    add_header Strict-Transport-Security "max-age=31536000" always;

    location / {
        proxy_pass http://aplikasi;
        # ... header proxy seperti di atas
    }
}

# HTTP hanya untuk mengalihkan.
server {
    listen 80;
    server_name contoh.id;
    return 301 https://$host$request_uri;
}
```

Sertifikat gratis dengan Let's Encrypt:

```bash
docker run --rm -it \
  -v "$PWD/tls:/etc/letsencrypt" \
  -p 80:80 \
  certbot/certbot certonly --standalone -d contoh.id
```

Lalu pasang `./tls/live/contoh.id` sebagai volume ke `/etc/nginx/tls` dan
jadwalkan `certbot renew` — sertifikat Let's Encrypt berlaku 90 hari.

> **TLS berhenti di proxy.** Lalu lintas proxy → aplikasi tetap HTTP di dalam
> jaringan Docker internal. Itu memadai selama keduanya di host yang sama;
> bila berbeda host, jalur itu harus diamankan sendiri.

---

## 8.8 Aplikasi dengan templat (SSR)

Aplikasi yang merender HTML dari `pustaka/templat.idk` punya dua hal yang
tidak dipunyai API JSON: direktori templat yang harus ikut ke container, dan
cache parsing.

### Direktori templat harus ikut

`templat.mesin(akar)` membaca berkas saat render, bukan saat build. Kalau
direktorinya tidak ikut disalin, aplikasi tetap start dan baru gagal pada
permintaan pertama.

```dockerfile
COPY pustaka/ ./pustaka/
COPY tampilan/ ./tampilan/
COPY app.idk .
```

Akar templat sebaiknya mutlak atau relatif terhadap direktori kerja yang
Anda tetapkan sendiri — jangan bergantung pada direktori kerja pemanggil:

```indonesiaku-takjalan
variabel tampilan = templat.mesin("/app/tampilan")
```

Dengan `read_only: true` di Compose, direktori templat tetap terbaca karena
hanya perlu akses baca. Yang butuh tulis hanya berkas basis data.

### Cache parsing

Cache aktif secara bawaan dan **aman untuk produksi**: setiap render
memeriksa ukuran dan waktu-ubah berkas, lalu mengurai ulang hanya bila
berubah. Tidak ada mode yang perlu dinyalakan saat deploy, dan tidak ada
yang perlu dimatikan saat mengembangkan.

Mematikannya (`templat.mesin(akar, salah)`) hanya masuk akal pada kasus
aneh seperti direktori templat di atas filesystem jaringan yang metadatanya
tidak tepercaya. Biayanya besar: parsing adalah sekitar tiga perempat kerja
tiap render.

### Basis data

Untuk SQLite, yang perlu ditulis adalah berkas DB beserta berkas `-wal` dan
`-shm` di sisinya — jadi yang dipasang sebagai volume adalah
**direktori**-nya, bukan satu berkas:

```yaml
    read_only: true
    volumes:
      - ./data:/app/data
```

> **Satu kueri pada satu waktu.** SQLite menahan seluruh proses, juga dengan
> `serentak`, jadi satu kueri lambat menahan semua permintaan lain. Beri
> indeks pada kolom yang dipakai `WHERE`, dan hindari N+1 — satu kueri untuk
> daftar, bukan satu kueri per baris.

### Troubleshooting

| Gejala | Sebab yang paling sering |
|---|---|
| `templat tidak ditemukan: ...` | Direktori templat tidak ikut `COPY`, atau akar relatif sedangkan direktori kerja container berbeda |
| Tag HTML tampil mentah sebagai `&lt;b&gt;` | Memang benar — escaping otomatis. Data Anda sudah berisi HTML, bukan templat yang salah |
| `<script>` pengguna ikut berjalan di browser | Markup itu tidak datang dari `{{ ... }}`. Periksa HTML yang Anda rakit sendiri lalu serahkan ke `web.html()` |
| Perubahan templat tidak muncul | Berkasnya tertulis di luar container, atau yang tersalin saat build adalah salinan lain |
| `berkas.html:baris 7: ...` | Nama berkas di depan menunjuk templat **tempat** kesalahan, bukan halaman yang Anda minta |
| Galat 500 tanpa detail di respons | Memang disengaja; pesan lengkapnya ada di log stderr container |
| `basis data terkunci` | Dua proses menulis ke berkas SQLite yang sama; jalankan satu instansi, atau naikkan `db_batas_tunggu()` |

---

## 8.9 Daftar periksa sebelum publik

- [ ] Port diikat `127.0.0.1:...`, bukan `0.0.0.0` — ingat ufw ditembus Docker
- [ ] TLS aktif, HTTP dialihkan ke HTTPS
- [ ] `read_only`, `cap_drop: ALL`, `no-new-privileges`, `user:` non-root
- [ ] `mem_limit`, `cpus`, `pids_limit` terpasang
- [ ] Aplikasi di jaringan `internal`, tanpa `ports:`
- [ ] Batas laju dan `client_max_body_size` di proxy
- [ ] `server_tokens off`
- [ ] Log aplikasi tidak memuat badan atau header (bawaan `app.jalankan()`)
- [ ] Rencana pembaruan sertifikat
- [ ] Disadari: satu permintaan pada satu waktu, atau `serentak` dengan data dan koneksi bersama sudah diperiksa
- [ ] `app.pantau()` aktif, `/metrics` dibatasi di proxy (§8.10)
- [ ] Disadari: belum ada graceful shutdown lewat SIGTERM (§8.10)

## 8.10 Health check, metrics, dan log terstruktur

`app.pantau()` (lihat [bab 7](07_PUSTAKA_STANDAR.md), *Observability*)
memberi tiga rute dan ID permintaan; `log.atur(format = "json")` membuat
setiap baris log satu objek JSON.

```indonesiaku-takjalan
impor web
impor log

log.atur(format = "json")                 # stderr -> docker logs -> Loki/ELK
app = web.Aplikasi()
app.proxy_tepercaya(["172.20.0.2"])       # alamat nginx di jaringan compose
app.pantau(periksa_siap = fungsi() {
    db_eksekusi(db, "SELECT 1")           # galat -> 503, detail hanya di log
    kembalikan benar
})
app.jalankan(8080, alamat = "0.0.0.0")
```

**Healthcheck container.** Image runtime tidak membawa `curl`; pakai
interpreter itu sendiri, yang selalu ada. Salin skrip kecil ini ke image:

```indonesiaku-takjalan
# cek_sehat.idk -- keluar 0 bila /health menjawab 200, selain itu 1.
impor "pustaka/http.idk"
coba {
    keluar(0 jika http_ambil("http://127.0.0.1:8080/health").status == 200 selain 1)
} kecuali e {
    keluar(1)
}
```

```yaml
    healthcheck:
      test: ["CMD", "indk", "/app/cek_sehat.idk"]
      interval: 30s
      timeout: 5s
```

`/health` (liveness) hanya memastikan proses melayani; arahkan *readiness*
orchestrator ke `/ready`.

**Nginx.** Teruskan ID permintaan nginx supaya log proxy dan log aplikasi
memakai ID yang sama, dan jangan buka `/metrics` ke publik:

```nginx
location / {
    proxy_set_header X-Request-ID $request_id;
    proxy_pass http://app:8080;
}
location = /metrics {
    allow 10.0.0.0/8;      # jaringan Prometheus
    deny all;
    proxy_pass http://app:8080;
}
```

`X-Request-ID` dari nginx hanya dipakai bila alamat nginx terdaftar di
`proxy_tepercaya()`; dari alamat lain header itu diabaikan dan aplikasi
membuat ID sendiri.

**Prometheus.** Scrape `/metrics` seperti target biasa. Contoh kueri:
`rate(indk_http_permintaan_total{status=~"5.."}[5m])` untuk error rate dan
`histogram_quantile(0.95, rate(indk_http_durasi_detik_bucket[5m]))` untuk p95.

**Belum ada (jangan diasumsikan):**

- **Graceful shutdown lewat SIGTERM.** `docker stop` mengirim SIGTERM lalu
  SIGKILL setelah 10 detik; permintaan yang sedang berjalan saat itu terputus.
  Satu-satunya jalur berhenti anggun hari ini adalah `app.berhenti()` dari
  dalam aplikasi, misalnya dari rute khusus admin seperti di
  `examples/api_perpustakaan/`. Menangkap sinyal membutuhkan dukungan C dan masih
  direncanakan (Fase 22 roadmap).
- Tracing terdistribusi (OpenTelemetry) dan metrics memori/GC.
- Angka kapasitas resmi. `tests/api_perpustakaan.sh` hanya melaporkan latensi
  dan memori dari beban singkat; ukur sendiri di mesin Anda sebelum
  mengandalkan server ini.

## 8.11 Tugas terjadwal

Modul `penjadwal` ([bab 7](07_PUSTAKA_STANDAR.md), §2.37) berjalan di proses
sendiri, terpisah dari server web. Pilih **salah satu** cara.

**A. Proses yang terus hidup.** Layanan kedua dari image yang sama:

```yaml
  penjadwal:
    build: .
    command: ["indk", "/app/tugas.idk"]     # memanggil p.jalankan()
    restart: unless-stopped
```

Jangan menaikkan jumlah replikanya: tidak ada kunci antarproses, jadi dua
replika menjalankan setiap tugas dua kali. `docker stop` memutus tugas yang
sedang berjalan (SIGTERM belum ditangani), jadi tugas harus aman diulang.

**B. Cron sistem, sekali per menit.** Tidak ada proses yang menetap:

```indonesiaku-takjalan
# tugas.idk
impor penjadwal
p = penjadwal.Penjadwal()
p.tambah("laporan", penjadwal.Cron("0 6 * * *", "+07:00"), buat_laporan, ulang = 2)
keluar(1 jika panjang(p.jalankan_jatuh_tempo()) > 0 selain 0)
```

```cron
* * * * * flock -n /run/lock/tugas.lock indk /app/tugas.idk
```

`jalankan_jatuh_tempo()` menjalankan jadwal dalam 60 detik yang berakhir di
awal menit ini, jadi cron harus memanggilnya **setiap menit**. Menit yang tidak
terpanggil tidak dikejar, dan `misfire` tidak berlaku. `flock -n` mencegah dua
proses berjalan bersamaan; akibatnya, jadwal pada menit saat proses
sebelumnya masih bekerja terlewat. Bila ada tugas yang lebih lama dari satu
menit, pakai cara A atau pisahkan ke skrip dan berkas kunci tersendiri.

## 8.12 Pekerja antrean tugas

Modul `antrean` ([bab 7](07_PUSTAKA_STANDAR.md), §2.42) memerlukan proses
pekerja di samping server web. Keduanya membuka berkas SQLite yang sama, jadi
harus berada di satu mesin dan berbagi satu volume lokal (bukan NFS):

```yaml
  pekerja:
    build: .
    command: ["indk", "/app/pekerja.idk"]     # memanggil p.jalankan()
    volumes: ["data:/data"]                   # volume yang sama dengan web
    restart: unless-stopped
    deploy:
      replicas: 2                             # aman: klaim tugas atomik
```

`restart` wajib ada: pekerja berhenti dengan galat bila basis datanya tidak
bisa dipakai, misalnya disk penuh.

**Berhenti rapi.** SIGTERM belum ditangani, jadi `docker stop` memutus tugas
yang sedang berjalan; tugas itu diambil lagi setelah sewanya habis dan
**dikerjakan ulang**. Untuk membiarkannya selesai dulu, periksa berkas penanda:

```indonesiaku-takjalan
p.jalankan(henti_bila = fungsi() { kembalikan ada_berkas("/data/pekerja.berhenti") })
```

Buat berkas itu, tunggu pekerja keluar, baru hentikan kontainernya, lalu hapus
berkasnya sebelum memulai lagi. Dengan `restart: unless-stopped` pekerja yang
dimulai ulang langsung keluar lagi selama berkas itu ada.

**Perawatan.** Tugas selesai tetap tersimpan sebagai ingatan kunci
idempotensi. Hapus berkala dan pantau tugas mati, misalnya dari `penjadwal`
(§8.11):

```indonesiaku-takjalan
q.bersihkan(7 * 86400)
untuk t dalam q.tugas_mati() { cetak(t["id"], t["nama"], t["galat"]) }
```

## 8.13 Cadangan server

`examples/otomasi_server/` mencadangkan direktori dan basis data SQLite yang
sedang dipakai ke berkas terenkripsi, menghapus yang lama menurut aturan
retensi, lalu mengirimnya ke server FTPS. Salin direktori itu ke server dan
isi `otomasi.toml` dari `otomasi.contoh.toml`:

```bash
indk utama.idk -k /etc/otomasi/otomasi.toml siapkan      # gudang dan kunci, sekali saja
indk utama.idk -k /etc/otomasi/otomasi.toml cadangkan
indk utama.idk -k /etc/otomasi/otomasi.toml periksa --penuh
indk utama.idk -k /etc/otomasi/otomasi.toml pulihkan terbaru /srv/hasil
```

> **Simpan salinan berkas kunci di luar server itu.** Tanpa kunci, tidak ada
> cadangan yang bisa dibuka, dan tidak ada cara memulihkannya.

**Jadwal.** Pakai cron sistem, supaya kode keluarnya terlihat:

```cron
OTOMASI_FTPS_SANDI=...
0 2 * * * indk /opt/otomasi/utama.idk -k /etc/otomasi/otomasi.toml cadangkan 2>> /var/log/otomasi.log
```

Crontab yang berisi sandi harus hanya bisa dibaca pemiliknya. Pilihan lain
adalah `utama.idk jalan` sebagai layanan yang terus hidup (§8.11 cara A).
Dua proses tidak pernah bekerja bersamaan di gudang yang sama.

| Kode keluar | Arti |
|---|---|
| 0 | berhasil |
| 1 | gagal: disk, jaringan, sumber hilang, atau pengiriman gagal (cadangan lokalnya mungkin sudah jadi) |
| 2 | perintah, konfigurasi, atau berkas kunci salah |
| 3 | proses lain sedang memakai gudang |
| 4 | cadangan rusak atau kuncinya salah |

**Pemulihan.** Tujuan harus direktori yang belum ada, jadi tidak ada berkas
yang tertimpa. Direktori sumber ada di `direktori/<label>/` dan basis data di
`basis_data/<label>.db`. Hentikan aplikasinya, pindahkan berkas basis data lama
**beserta** `-wal` dan `-shm`-nya, baru letakkan hasil pemulihan. Latih langkah
ini sebelum dibutuhkan.

**Yang tidak dicakup:**

- Pemilik, izin, waktu ubah, dan tautan simbolik tidak ikut dipulihkan.
- Isi direktori disalin berkas demi berkas, bukan sebagai snapshot sesaat.
  Hanya basis data SQLite yang dijamin konsisten.
- Isi berkas belum dipaksa ke disk (`fsync` belum ada di bahasa ini). Mati
  listrik sesaat sesudah pencadangan bisa merusak cadangan terbaru, jadi simpan
  lebih dari satu (`simpan.terakhir`) dan salin ke server lain.
- Pemulihan yang dimatikan paksa meninggalkan `.pulih-*` berisi data yang sudah
  terbuka di samping tujuannya. Hapus sendiri.
- Setiap cadangan lengkap; belum ada cadangan inkremental.
- PostgreSQL dan MySQL: pakai alat cadangan bawaannya.
- SFTP belum tersedia. FTPS atau volume yang di-mount bisa dipakai.
- Cadangan lama di server FTPS tidak dihapus. Atur retensinya di sana, dengan
  akun yang tidak boleh menghapus.
- Kunci antarproses tidak bisa diandalkan di NFS.

---

Bab sebelumnya: [7. Referensi Pustaka Standar](07_PUSTAKA_STANDAR.md)
