#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
"""Server Redis palsu untuk tests/redis_driver.sh.

Redis sungguhan selalu jujur, jadi ia tidak bisa membuktikan klien tahan
terhadap balasan terbelah, koneksi putus di tengah bulk, atau balasan basi.
Perintah buatan di bawah memicu keadaan itu satu per satu.

Pemakaian: redis_server_palsu.py [sertifikat.pem kunci.pem]
Mencetak "siap <port>" setelah mendengarkan di port bebas 127.0.0.1.
"""
import socket
import ssl
import sys
import threading
import time

SANDI = b"rahasia-uji"


def bulk(isi):
    return b"$%d\r\n%s\r\n" % (len(isi), isi)


def baca_perintah(f):
    kepala = f.readline()
    if not kepala:
        return None
    # Perintah inline berarti klien tidak memakai larik berawalan panjang.
    assert kepala[:1] == b"*", kepala
    hasil = []
    for _ in range(int(kepala[1:])):
        n = int(f.readline()[1:])
        hasil.append(f.read(n))
        assert f.read(2) == b"\r\n"
    return hasil


def layani(c, konteks):
    simpanan = {}
    masuk = False
    try:
        if konteks:
            c = konteks.wrap_socket(c, server_side=True)
        f = c.makefile("rb")
        while True:
            p = baca_perintah(f)
            if p is None:
                return
            nama = p[0].upper()
            if nama == b"AUTH":
                masuk = p[-1] == SANDI
                # Meniru server lama yang menggemakan argumen, termasuk sandi.
                c.sendall(b"+OK\r\n" if masuk else
                          b"-ERR unknown command 'AUTH', with args beginning with: '%s'\r\n" % p[-1])
            elif not masuk:
                c.sendall(b"-NOAUTH Authentication required.\r\n")
            elif nama == b"SELECT":
                c.sendall(b"+OK\r\n" if p[1] == b"2" else b"-ERR DB index is out of range\r\n")
            elif nama == b"SET":
                simpanan[p[1]] = p[2]
                c.sendall(b"+OK\r\n")
            elif nama == b"GET":
                c.sendall(bulk(simpanan[p[1]]) if p[1] in simpanan else b"$-1\r\n")
            elif nama == b"JUMLAH":
                c.sendall(b":%d\r\n" % len(simpanan))
            elif nama == b"PECAH":
                c.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
                for b in b"*3\r\n" + bulk("é世".encode()) + b":-7\r\n" + bulk(b"a\r\nb"):
                    c.sendall(bytes([b]))
                    time.sleep(0.003)
            elif nama == b"BESAR":
                c.sendall(bulk(b"x" * int(p[1])))
            elif nama == b"SALAH":
                c.sendall(b"-WRONGTYPE tipe tidak cocok\r\n")
            elif nama == b"GEMA":
                c.sendall(b"-ERR gema " + b" ".join(p[1:]) + b"\r\n")
            elif nama == b"PUTUS":
                c.sendall(b"$10\r\nabc")
                return
            elif nama == b"RAKSASA":
                c.sendall(b"$999999999999\r\n")
            elif nama == b"RUSAK":
                c.sendall(b"HTTP/1.1 400 Bad Request\r\n\r\n")
            elif nama == b"LAMBAT":
                time.sleep(1.5)
                c.sendall(b"+BASI\r\n")
            elif nama == b"LEBIH":
                c.sendall(b"+OK\r\n+BASI\r\n")
            else:
                c.sendall(b"-ERR unknown command\r\n")
    except (OSError, ssl.SSLError):
        pass
    finally:
        c.close()


def main():
    konteks = None
    if len(sys.argv) == 3:
        konteks = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        konteks.load_cert_chain(sys.argv[1], sys.argv[2])
    srv = socket.socket()
    srv.bind(("127.0.0.1", 0))
    srv.listen(16)
    srv.settimeout(60)  # tidak pernah tertinggal bila skrip uji mati
    print("siap", srv.getsockname()[1], flush=True)
    while True:
        try:
            c, _ = srv.accept()
        except OSError:
            return
        c.settimeout(20)
        threading.Thread(target=layani, args=(c, konteks), daemon=True).start()


if __name__ == "__main__":
    main()
