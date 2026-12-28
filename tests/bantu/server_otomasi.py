#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

"""Server FTPS dan HTTPS lokal untuk tests/otomasi_server.sh.

    server_otomasi.py <dir>

FTPS memakai protokol server_ftp.py; berkasnya disimpan di <dir>/jauh, yang
juga dilayani HTTPS di /toko/ (Bearer, Range, If-Range). Port ditulis ke
<dir>/port.txt sebagai "FTPS HTTPS". Bila <dir>/putus_ftp atau <dir>/putus_http
ada, satu transfer besar berikutnya diputus di tengah dan berkas itu dihapus.
"""
import hashlib
import http.server
import os
import re
import socket
import ssl
import sys
import threading
import time

from server_ftp import Sesi, layani

TOKEN = "t0ken-R4hasia"


def sekali(dir_, nama):
    """True tepat sekali sesudah <dir>/<nama> dibuat."""
    try:
        os.remove(os.path.join(dir_, nama))
        return True
    except OSError:
        return False


class Isi:
    """Antarmuka dict yang dipakai Sesi, di atas direktori <dir>/jauh."""

    def __init__(self, akar):
        self.akar = akar

    def _j(self, jalur):
        return os.path.join(self.akar, os.path.basename(jalur))

    def __contains__(self, jalur):
        return os.path.isfile(self._j(jalur))

    def __getitem__(self, jalur):
        with open(self._j(jalur), "rb") as f:
            return f.read()

    def __setitem__(self, jalur, isi):
        with open(self._j(jalur), "wb") as f:
            f.write(isi)

    def pop(self, jalur, bawaan=None):
        if jalur not in self:
            return bawaan
        isi = self[jalur]
        os.remove(self._j(jalur))
        return isi

    def items(self):
        return [("/" + n, self[n]) for n in sorted(os.listdir(self.akar))]


class SesiOtomasi(Sesi):
    def __init__(self, dir_, nama, soket):
        super().__init__(dir_, nama, soket)
        self.isi = Isi(os.path.join(dir_, "jauh"))

    def simpan(self, jalur):
        if jalur.endswith(".cad.sebagian") and sekali(self.dir, "putus_ftp"):
            d = self.terima_data()
            d.recv(1000)
            d.close()
            raise ConnectionError
        super().simpan(jalur)


class Http(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    dir_ = ""

    def log_message(self, *_):
        pass

    def do_GET(self):
        self.close_connection = True
        jauh = os.path.join(self.dir_, "jauh")
        if self.headers.get("Authorization") != "Bearer " + TOKEN:
            return self.balas(401, b"")
        # Nama diambil dari isi direktori, jadi permintaan tidak bisa menunjuk ke luar.
        nama = next((n for n in os.listdir(jauh) if self.path == "/toko/" + n), None)
        if nama is None:
            return self.balas(404, b"")
        j = os.path.join(jauh, nama)
        with open(j, "rb") as f:
            isi = f.read()
        etag = '"' + hashlib.sha256(isi).hexdigest() + '"'
        m = re.fullmatch(r"bytes=(\d+)-", self.headers.get("Range", ""))
        with open(os.path.join(self.dir_, "http.log"), "a", encoding="utf-8") as f:
            f.write(f"{os.path.splitext(j)[1]} {'Range' if m else 'utuh'}\n")
        if m and self.headers.get("If-Range") == etag:
            a = int(m[1])
            return self.balas(206, isi[a:], etag, f"bytes {a}-{len(isi) - 1}/{len(isi)}")
        self.balas(200, isi, etag)

    def balas(self, kode, isi, etag="", rentang=""):
        self.send_response(kode)
        self.send_header("Content-Length", str(len(isi)))
        self.send_header("Connection", "close")
        if etag:
            self.send_header("ETag", etag)
        if rentang:
            self.send_header("Content-Range", rentang)
        self.end_headers()
        if len(isi) > 100_000 and sekali(self.dir_, "putus_http"):
            isi = isi[:len(isi) // 2]
        self.wfile.write(isi)


def dengar(pabrik):
    """Port yang sama di 127.0.0.1 dan ::1; "localhost" bisa berarti keduanya."""
    p = pabrik(socket.AF_INET, "127.0.0.1", 0)
    try:
        return [p, pabrik(socket.AF_INET6, "::1", p.getsockname()[1])]
    except OSError:
        return [p]


def utama(dir_):
    os.makedirs(os.path.join(dir_, "jauh"), exist_ok=True)
    pendengar = dengar(lambda k, h, p: socket.create_server((h, p), family=k))
    for q in pendengar:
        threading.Thread(target=layani, args=(dir_, "tls13", q, SesiOtomasi), daemon=True).start()

    Http.dir_ = dir_
    k = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    k.minimum_version = ssl.TLSVersion.TLSv1_2
    k.load_cert_chain(os.path.join(dir_, "sertifikat.pem"), os.path.join(dir_, "kunci.pem"))
    http_ = dengar(lambda kel, h, p: socket.create_server((h, p), family=kel))
    port = f"{pendengar[0].getsockname()[1]} {http_[0].getsockname()[1]}\n"
    for q in http_:
        s = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Http, bind_and_activate=False)
        s.socket.close()
        s.socket = k.wrap_socket(q, server_side=True, do_handshake_on_connect=False)
        s.daemon_threads = True
        threading.Thread(target=s.serve_forever, daemon=True).start()

    sementara = os.path.join(dir_, "port.tmp")
    with open(sementara, "w", encoding="utf-8", newline="\n") as f:
        f.write(port)
    os.replace(sementara, os.path.join(dir_, "port.txt"))
    time.sleep(1200)


utama(sys.argv[1])
