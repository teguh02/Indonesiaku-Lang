#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

"""Broker MQTT 3.1.1 tiruan untuk tests/mqtt_broker.sh.

Setiap paket klien diperiksa ketat (flag, panjang, UTF-8); penyimpangan dicatat
sebagai "PELANGGARAN" dan skrip uji gagal karenanya. ID klien memilih gangguan
yang dipicu, karena broker sungguhan tidak bisa disuruh memotong paket.

Pemakaian: broker_mqtt.py [sertifikat.pem kunci.pem]
Mencetak "siap <port>" lalu satu baris per kejadian ke stdout.
"""
import socket
import ssl
import struct
import sys
import threading
import time

PENGGUNA = "sensor"
SANDI = b"rahasia-uji"
KUNCI = threading.RLock()
SESI = {}       # id -> {"langganan": {filter: qos}, "tunggu": [(topik, isi, simpan)]}
TERHUBUNG = {}  # id -> Koneksi
TERSIMPAN = {}  # topik -> isi
SAMBUNGAN = {}  # id -> berapa kali CONNECT diterima


def catat(*isi):
    print(*isi, flush=True)


class Pelanggaran(Exception):
    pass


def pastikan(syarat, pesan):
    if not syarat:
        raise Pelanggaran(pesan)


def panjang_sisa(n):
    hasil = bytearray()
    while True:
        b, n = n % 128, n // 128
        hasil.append(b | (128 if n else 0))
        if not n:
            return bytes(hasil)


def paket(kepala, isi=b""):
    return bytes([kepala]) + panjang_sisa(len(isi)) + isi


def teks(isi):
    data = isi if isinstance(isi, bytes) else isi.encode()
    return struct.pack(">H", len(data)) + data


def terbitan(topik, isi, qos=0, pid=0, ganda=False, simpan=False):
    badan = teks(topik) + (struct.pack(">H", pid) if qos else b"") + isi
    return paket(0x30 | (8 if ganda else 0) | qos << 1 | int(simpan), badan)


def cocok(saring, topik):
    f, t = saring.split("/"), topik.split("/")
    for i, bagian in enumerate(f):
        if bagian == "#":
            return True
        if i >= len(t) or (bagian != "+" and bagian != t[i]):
            return False
    return len(f) == len(t)


class Pengurai:
    def __init__(self, data):
        self.data, self.pos = data, 0

    def ambil(self, n):
        pastikan(self.pos + n <= len(self.data), "paket lebih pendek dari isinya")
        self.pos += n
        return self.data[self.pos - n:self.pos]

    def bulat(self):
        return struct.unpack(">H", self.ambil(2))[0]

    def bita(self):
        return self.ambil(self.bulat())

    def teks(self):
        t = self.bita().decode("utf-8")
        pastikan("\0" not in t, "U+0000 di teks")
        return t

    def habis(self):
        pastikan(self.pos == len(self.data), "ada bita berlebih di paket")


class Koneksi:
    def __init__(self, s):
        self.s = s
        self.f = s.makefile("rb")
        self.id = ""
        self.pid = 100
        self.jalan = {}  # pid -> (topik, isi)
        self.wasiat = None
        self.ping = 0
        self.kunci = threading.Lock()

    def kirim(self, data):
        if self.id == "pecah":
            self.s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            for b in data:
                self.s.sendall(bytes([b]))
                time.sleep(0.002)
            return
        with self.kunci:
            self.s.sendall(data)

    def baca(self):
        b = self.f.read(1)
        if not b:
            return None
        n = geser = 0
        while True:
            c = self.f.read(1)
            if not c:
                return None
            n |= (c[0] & 127) << geser
            geser += 7
            if c[0] < 128:
                break
            pastikan(geser < 28, "panjang sisa lebih dari 4 bita")
        isi = self.f.read(n)
        return (b[0] >> 4, b[0] & 15, isi) if len(isi) == n else None

    def antar(self, topik, isi, qos, simpan=False, ganda=False):
        pid = 0
        if qos:
            self.pid += 1
            pid = self.pid
            self.jalan[pid] = (topik, isi)
        self.kirim(terbitan(topik, isi, qos, pid, ganda, simpan))


def edarkan(topik, isi, qos, simpan):
    with KUNCI:
        if simpan:
            TERSIMPAN[topik] = isi
        for nama, sesi in list(SESI.items()):
            q = max([min(qos, x) for f, x in sesi["langganan"].items() if cocok(f, topik)], default=-1)
            if q < 0:
                continue
            if nama in TERHUBUNG:
                TERHUBUNG[nama].antar(topik, isi, q)
            elif q:
                sesi["tunggu"].append((topik, isi, False))


def sambut(k):
    """Memproses CONNECT. True bila klien diterima."""
    p = k.baca()
    if p is None:
        return False
    pastikan(p[:2] == (1, 0), "paket pertama bukan CONNECT")
    u = Pengurai(p[2])
    pastikan(u.teks() == "MQTT" and u.ambil(1) == b"\x04", "bukan MQTT 3.1.1")
    flag = u.ambil(1)[0]
    pastikan(flag & 1 == 0, "bit cadangan CONNECT menyala")
    jaga = u.bulat()
    k.id = u.teks()
    bersih = bool(flag & 2)
    if flag & 4:
        k.wasiat = (u.teks(), u.bita(), flag >> 3 & 3, bool(flag & 32))
        pastikan(k.wasiat[2] < 3, "QoS wasiat 3")
    else:
        pastikan(flag & 0x38 == 0, "flag wasiat tanpa wasiat")
    pengguna = u.teks() if flag & 128 else None
    pastikan(flag & 128 or not flag & 64, "sandi tanpa pengguna")
    sandi = u.bita() if flag & 64 else None
    u.habis()
    pastikan(k.id or bersih, "ID kosong dengan sesi menetap")
    ke = SAMBUNGAN[k.id] = SAMBUNGAN.get(k.id, 0) + 1
    if k.id.startswith("idk") and len(k.id) == 19:
        catat("ID acak")
    else:
        catat("CONNECT", k.id, "ke", ke, "bersih", int(bersih), "jaga", jaga)
    if k.wasiat:
        catat("  wasiat", k.wasiat[0], list(k.wasiat[1]), k.wasiat[2], int(k.wasiat[3]))
    if jaga:
        k.s.settimeout(jaga * 1.5)

    awal = {"bisu": None, "macet_sambung": b"\x20\x02\x00", "bukan_connack": b"\xd0\x00",
            "sesi_palsu": b"\x20\x02\x01\x00", "connack_flag": b"\x20\x02\x02\x00",
            "bukan_mqtt": b"HTTP/1.1 400 Bad Request\r\n\r\n", "kode_aneh": b"\x20\x02\x00\x09",
            "id_ditolak": b"\x20\x02\x00\x02"}
    if k.id in awal:
        if awal[k.id]:
            k.kirim(awal[k.id])
        k.f.read(1)
        return False
    if k.id == "sibuk" and ke < 4:
        if ke < 3:
            k.kirim(b"\x20\x02\x00\x03")  # broker belum siap; ke-3 putus begitu saja
        return False
    if (pengguna, sandi) != (PENGGUNA, SANDI):
        k.kirim(b"\x20\x02\x00\x04")
        return False
    with KUNCI:
        if k.id == "sesi_hilang" and ke == 2:
            SESI.pop(k.id, None)
        ada = not bersih and k.id in SESI
        if not ada:
            SESI[k.id] = {"langganan": {}, "tunggu": []}
        k.bersih = bersih
        TERHUBUNG[k.id] = k
        k.kirim(bytes([0x20, 2, int(ada), 0]))
        tunggu, SESI[k.id]["tunggu"] = SESI[k.id]["tunggu"], []
        for topik, isi, ganda in tunggu:
            k.antar(topik, isi, 1, ganda=ganda)
    return True


# Yang dikirim sesudah SUBACK (atau sebagai pengganti SUBACK).
GANGGUAN = {
    "terpotong": b"\x30\x64\x00\x01tabc",           # menjanjikan 100 bita, lalu putus
    "macet": b"\x30\x64\x00\x01tabc",               # sama, tetapi koneksi tetap terbuka
    "raksasa": b"\x30\xff\xff\xff\x7f",             # 268435455 bita
    "panjang_rusak": b"\x30\xff\xff\xff\xff\x01",
    "tipe_nol": b"\x00\x00",
    "dari_klien": b"\x82\x05\x00\x01\x00\x00\x00",  # SUBSCRIBE dari broker
    "flag_rusak": b"\xd2\x00",
    "pong_berisi": b"\xd0\x01\x00",
    "qos2": b"\x34\x06\x00\x01t\x00\x01x",
    "qos3": b"\x36\x06\x00\x01t\x00\x01x",
    "dup_qos0": b"\x38\x03\x00\x01t",
    "id_nol": b"\x32\x05\x00\x01t\x00\x00",
    "tanpa_id": b"\x32\x03\x00\x01t",
    "topik_panjang": b"\x30\x04\x00\x09tt",
    "topik_kosong": b"\x30\x03\x00\x00x",
    "topik_rusak": b"\x30\x05\x00\x02\xc3\x28x",
    "topik_nol": b"\x30\x05\x00\x02t\x00x",
    "topik_pola": b"\x30\x05\x00\x02t#x",
    "suback_liar": b"\x90\x03\x77\x77\x00",
}


def langgan(k, isi):
    u = Pengurai(isi)
    pid = u.bulat()
    pastikan(pid, "ID paket 0")
    saring, qos = u.teks(), u.ambil(1)[0]
    u.habis()
    pastikan(saring and qos < 2, "SUBSCRIBE tidak sah")
    catat("SUBSCRIBE", k.id, saring, qos)
    nomor = struct.pack(">H", pid)
    if k.id == "sesi_hilang" and SAMBUNGAN[k.id] == 2:
        return "putus"  # sesi baru sudah ada, langganannya belum
    if k.id == "izin_dicabut" and SAMBUNGAN[k.id] == 2 and saring == "izin/a":
        return k.kirim(paket(0x90, nomor + b"\x80"))
    if saring == "terlarang":
        return k.kirim(paket(0x90, nomor + b"\x80"))
    salah = {"suback_id": nomor[::-1] + b"\x00", "suback_lebih": nomor + b"\x00\x00",
             "suback_qos": nomor + b"\x01", "suback_tiga": nomor + b"\x03"}
    if k.id in salah:
        return k.kirim(paket(0x90, salah[k.id]))
    if k.id == "tanpa_suback":
        return None
    with KUNCI:
        SESI[k.id]["langganan"][saring] = qos
        if k.id == "dahulu":  # pesan boleh tiba sebelum SUBACK
            k.antar("dahulu", b"1", 0)
        k.kirim(paket(0x90, nomor + bytes([qos])))
        for topik, isi_simpan in TERSIMPAN.items():
            if cocok(saring, topik):
                k.antar(topik, isi_simpan, qos, simpan=True)
    if k.id == "banjir":
        k.kirim(terbitan("t", b"x") * 1500)
    if k.id == "beruntun":
        k.kirim(terbitan("t", b"x") * 5)
    if k.id in GANGGUAN:
        k.kirim(GANGGUAN[k.id])
        if k.id == "terpotong":
            return "putus"
    return None


def layani(k):
    """True bila klien pamit dengan DISCONNECT."""
    while True:
        p = k.baca()
        if p is None:
            return False
        tipe, flag, isi = p
        if tipe == 3:
            qos, ganda, simpan = flag >> 1 & 3, bool(flag & 8), bool(flag & 1)
            pastikan(qos < 2 and not (ganda and not qos), "flag PUBLISH")
            u = Pengurai(isi)
            topik = u.teks()
            pastikan(topik and not set(topik) & {"+", "#"}, "topik PUBLISH")
            pid = u.bulat() if qos else 0
            pastikan(pid or not qos, "ID paket 0")
            muatan = u.data[u.pos:]
            catat("PUBLISH", k.id, topik, len(muatan), "qos", qos, "ganda", int(ganda), "simpan", int(simpan))
            pertama = SAMBUNGAN[k.id] == 1
            if k.id == "putus_dulu" and pertama:
                return False  # belum diedarkan: pengiriman ulang satu-satunya jalan
            edarkan(topik, muatan, qos, simpan)
            if k.id in ("putus_puback", "putus_bersih", "izin_dicabut") and pertama:
                return False  # sudah diedarkan: pengiriman ulang menjadi ganda
            if qos and k.id != "tanpa_puback":
                k.kirim(paket(0x40, struct.pack(">H", pid)))
        elif tipe == 4:
            pastikan(flag == 0 and len(isi) == 2, "PUBACK")
            pid = struct.unpack(">H", isi)[0]
            pastikan(pid in k.jalan, "PUBACK untuk ID %d yang tidak dikirim" % pid)
            topik, _ = k.jalan.pop(pid)
            catat("PUBACK", k.id, topik)
        elif tipe == 8:
            pastikan(flag == 2, "flag SUBSCRIBE")
            if langgan(k, isi) == "putus":
                return False
        elif tipe == 10:
            pastikan(flag == 2, "flag UNSUBSCRIBE")
            u = Pengurai(isi)
            pid, saring = u.bulat(), u.teks()
            u.habis()
            catat("UNSUBSCRIBE", k.id, saring)
            SESI[k.id]["langganan"].pop(saring, None)
            k.kirim(paket(0xB0, struct.pack(">H", pid)))
        elif tipe == 12:
            pastikan((flag, isi) == (0, b""), "PINGREQ")
            k.ping += 1
            if k.id != "tanpa_pong":
                k.kirim(b"\xd0\x00")
        elif tipe == 14:
            pastikan((flag, isi) == (0, b""), "DISCONNECT")
            return True
        else:
            raise Pelanggaran("tipe paket %d" % tipe)


def tangani(c, konteks):
    k = None
    pamit = diterima = False
    try:
        if konteks:
            c = konteks.wrap_socket(c, server_side=True)
        k = Koneksi(c)
        diterima = sambut(k)
        if diterima:
            pamit = layani(k)
    except Pelanggaran as e:
        catat("PELANGGARAN", k.id, e)
    except UnicodeDecodeError:
        catat("PELANGGARAN", k.id, "teks bukan UTF-8")
    except OSError:
        pass
    if diterima:
        with KUNCI:
            if TERHUBUNG.get(k.id) is k:
                del TERHUBUNG[k.id]
                if k.bersih:
                    SESI.pop(k.id, None)
                else:
                    SESI[k.id]["tunggu"][:0] = [(t, i, True) for t, i in k.jalan.values()]
        catat("SELESAI", k.id, "pamit" if pamit else "putus", *(["ping"] if k.ping else []))
        if k.wasiat and not pamit:
            edarkan(k.wasiat[0], k.wasiat[1], k.wasiat[2], k.wasiat[3])
    try:
        c.shutdown(socket.SHUT_RDWR)
    except OSError:
        pass
    c.close()


def main():
    sys.stdout.reconfigure(encoding="utf-8")  # konsol Windows memakai code page
    konteks = None
    if len(sys.argv) == 3:
        konteks = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        konteks.load_cert_chain(sys.argv[1], sys.argv[2])
    srv = socket.socket()
    srv.bind(("127.0.0.1", 0))
    srv.listen(16)
    srv.settimeout(60)  # tidak pernah tertinggal bila skrip uji mati
    catat("siap", srv.getsockname()[1])
    while True:
        try:
            c, _ = srv.accept()
        except OSError:
            return
        c.settimeout(20)
        threading.Thread(target=tangani, args=(c, konteks), daemon=True).start()


if __name__ == "__main__":
    main()
