#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

"""Server SMTP palsu untuk tests/surel_server.sh.

    server_surel.py layani <dir>    satu port acak per skenario; peta
                                    skenario -> port ditulis ke <dir>/port.json,
                                    perintah klien ke <dir>/<skenario>.log,
                                    pesan (sesudah un-stuffing) ke .eml
    server_surel.py periksa <dir>   mengurai .eml dengan parser `email` Python,
                                    pembanding yang tidak ditulis bersama surel.idk

<dir>/sertifikat.pem dan <dir>/kunci.pem dipakai untuk skenario TLS.
"""
import base64
import email
import email.policy
import json
import os
import socket
import ssl
import sys
import threading
import time

PENGGUNA, SANDI = "toko@contoh.id", "S4ndi-R4hasia!"
PLAIN = base64.b64encode(f"\0{PENGGUNA}\0{SANDI}".encode()).decode()

SKENARIO = ["login", "auth_gagal", "tanpa_starttls", "starttls", "injeksi",
            "tls", "putus_data", "putus_sesudah", "diam", "menetes",
            "ukuran", "gema", "ulang", "bukan_smtp", "berbelit", "putus_sekali"]
SUDAH_PUTUS = set()


class Sesi:
    def __init__(self, dir_, nama, soket):
        self.dir, self.nama, self.s = dir_, nama, soket
        self.f = soket.makefile("rb")
        self.aman = False
        self.jumlah = 0

    def catat(self, t):
        with open(os.path.join(self.dir, self.nama + ".log"), "a", encoding="utf-8") as f:
            f.write(("TLS " if self.aman else "POLOS ") + t + "\n")

    def kirim(self, t):
        self.s.sendall(t.encode() + b"\r\n")

    def naik_tls(self):
        k = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        k.minimum_version = ssl.TLSVersion.TLSv1_2
        k.load_cert_chain(os.path.join(self.dir, "sertifikat.pem"), os.path.join(self.dir, "kunci.pem"))
        self.s = k.wrap_socket(self.s, server_side=True)
        self.f = self.s.makefile("rb")
        self.aman = True

    def baris(self):
        b = self.f.readline()
        if not b:
            raise ConnectionError
        t = b.decode().rstrip("\r\n")
        self.catat(t)
        return t

    def kemampuan(self):
        if self.nama == "berbelit":
            return ["X"] * 12000
        k = ["contoh menyapa", "8BITMIME"]
        if self.nama in ("starttls", "injeksi") and not self.aman:
            return k + ["STARTTLS"]
        if self.nama == "login":
            k.append("AUTH LOGIN")
        elif self.nama == "tanpa_starttls" or self.nama in ("auth_gagal", "gema") or self.aman:
            k.append("AUTH LOGIN PLAIN")
        k.append("SIZE 100" if self.nama == "ukuran" else "SIZE 50000000")
        return k

    def auth(self, t):
        if t == "AUTH LOGIN":
            self.kirim("334 VXNlcm5hbWU6")
            u = base64.b64decode(self.baris()).decode()
            self.kirim("334 UGFzc3dvcmQ6")
            p = base64.b64decode(self.baris()).decode()
        else:
            _, u, p = base64.b64decode(t.split()[2]).decode().split("\0")
        if self.nama == "auth_gagal":
            # Server buruk yang menggemakan kredensial.
            return self.kirim(f"535-5.7.8 {u} {p}\r\n535 5.7.8 {t}")
        self.kirim("235 ok" if (u, p) == (PENGGUNA, SANDI) else "535 salah")

    def data(self):
        self.kirim("354 kirim")
        if self.nama == "putus_data":
            raise ConnectionError
        isi = []
        while (b := self.f.readline()) != b".\r\n":
            if not b:
                raise ConnectionError
            isi.append(b[1:] if b.startswith(b".") else b)
        self.jumlah += 1
        with open(os.path.join(self.dir, f"{self.nama}.eml"), "wb") as f:
            f.write(b"".join(isi))
        if self.nama == "putus_sesudah":
            raise ConnectionError
        self.kirim("250 diterima")

    def jalan(self):
        if self.nama == "diam":
            return time.sleep(4)
        if self.nama == "menetes":
            for _ in range(20):
                self.s.sendall(b"2")
                time.sleep(0.25)
            return
        if self.nama == "bukan_smtp":
            return self.kirim("HTTP/1.1 400 Bad Request")
        if self.nama == "tls":
            self.naik_tls()
        self.kirim("220-contoh\r\n220 siap")
        while True:
            t = self.baris()
            kata = t.split(" ")[0].upper()
            if kata == "EHLO":
                k = self.kemampuan()
                self.kirim("\r\n".join(["250-" + x for x in k[:-1]] + ["250 " + k[-1]]))
            elif kata == "STARTTLS":
                if self.nama == "injeksi":
                    self.kirim("220 siap\r\n250 disisipkan")
                    continue
                self.kirim("220 siap")
                self.naik_tls()
            elif kata == "AUTH":
                self.auth(t)
            elif kata == "MAIL" and self.nama == "gema":
                self.kirim(f"451 coba lagi {SANDI} {PLAIN} {base64.b64encode(SANDI.encode()).decode()}")
            elif kata == "MAIL" and self.nama == "putus_sekali" and self.jumlah and not SUDAH_PUTUS:
                SUDAH_PUTUS.add(1)
                return
            elif kata == "RCPT" and "sibuk" in t:
                self.kirim("450 4.2.0 coba lagi")
            elif kata == "RCPT" and "tolak" in t:
                self.kirim("550 5.1.1 tidak dikenal")
            elif kata == "DATA":
                self.data()
            elif kata == "QUIT":
                return self.kirim("221 dadah")
            else:
                self.kirim("250 ok")


def tangani(dir_, nama, soket):
    try:
        with soket:
            Sesi(dir_, nama, soket).jalan()
    except (OSError, ConnectionError):
        pass  # klien menolak TLS atau skenario memang memutus


def terima(dir_, nama, server):
    while True:
        s, _ = server.accept()
        threading.Thread(target=tangani, args=(dir_, nama, s), daemon=True).start()


def layani(dir_):
    port = {}
    for nama in SKENARIO:
        srv = socket.create_server(("127.0.0.1", 0))
        port[nama] = srv.getsockname()[1]
        servers = [srv]
        try:  # "localhost" sering diresolusi ke ::1 lebih dulu
            servers.append(socket.create_server(("::1", port[nama]), family=socket.AF_INET6))
        except OSError:
            pass
        for x in servers:
            threading.Thread(target=terima, args=(dir_, nama, x), daemon=True).start()
    tmp = os.path.join(dir_, "port.tmp")
    with open(tmp, "w") as f:
        json.dump(port, f)
    os.replace(tmp, os.path.join(dir_, "port.json"))
    time.sleep(120)  # jaring pengaman bila runner mati tanpa membunuh server


def periksa(dir_):
    def baca(nama):
        with open(os.path.join(dir_, nama), "rb") as f:
            return f.read()

    mentah = baca("starttls.eml")
    assert all(len(b) <= 78 for b in mentah.split(b"\r\n")), "baris terlalu panjang"
    assert b"\n" not in mentah.replace(b"\r\n", b""), "LF telanjang"
    m = email.message_from_bytes(mentah, policy=email.policy.default)
    assert not any(b.defects for b in m.walk()), [b.defects for b in m.walk()]
    assert m["subject"] == "Nota ☕ " + "panjang " * 20 + "akhir", m["subject"]
    assert m["from"].addresses[0].display_name == "Toko Çelik"
    assert [a.addr_spec for a in m["to"].addresses] == ["budi@contoh.id", "b2@contoh.id"]
    assert m["to"].addresses[1].display_name == 'Santoso, "Budi"'
    assert b"buta@contoh.id" not in mentah, "tembusan buta bocor ke header"
    teks = m.get_body(("plain",)).get_content().replace("\r\n", "\n")
    assert teks == ".titik di awal\n..dua\n.\nQUIT\n" + "é" * 200 + "\nspasi \n= 10", repr(teks)
    assert m.get_body(("html",)).get_content() == "<p>Halo &amp; ☕</p>"
    lampiran = list(m.iter_attachments())
    assert [x.get_filename() for x in lampiran] == ["data.bin", 'nota "日本" 1.txt']
    assert lampiran[0].get_content() == bytes(range(256)) * 3
    assert lampiran[1].get_content() == "total ☕"

    log = baca("starttls.log").decode()
    assert "POLOS AUTH" not in log and "POLOS MAIL" not in log and "TLS AUTH" in log, log
    assert "RCPT TO:<buta@contoh.id>" in log, log
    for nama in ("tanpa_starttls", "injeksi"):
        log = baca(nama + ".log").decode()
        assert "AUTH" not in log and "MAIL" not in log, log
    assert "MAIL" not in baca("ukuran.log").decode()
    assert baca("ulang.log").decode().count("EHLO") == 2, "koneksi tidak dipakai ulang"
    # Sesudah putus, `dengan` menyambung ulang SEKALI, bukan per pesan.
    assert baca("putus_sekali.log").decode().count("EHLO") == 2, "koneksi ulang tidak dipertahankan"
    print("ok")


if __name__ == "__main__":
    {"layani": layani, "periksa": periksa}[sys.argv[1]](sys.argv[2])
