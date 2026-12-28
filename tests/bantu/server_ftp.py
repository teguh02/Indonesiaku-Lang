#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

"""Server FTP/FTPS palsu untuk tests/ftp_server.sh.

    server_ftp.py <dir>    satu port acak per skenario; peta skenario -> port
                           ditulis ke <dir>/port.json, perintah klien ke
                           <dir>/<skenario>.log (dengan TLS/POLOS)

Kanal data FTPS WAJIB meneruskan sesi TLS kanal kendali (session_reused),
seperti vsftpd dan ProFTPD. <dir>/sertifikat.pem dan kunci.pem dipakai.
"""
import json
import os
import socket
import ssl
import sys
import threading
import time

PENGGUNA, SANDI = "toko", "S4ndi-R4hasia!"
SKENARIO = ["tls12", "tls13", "polos", "nlst", "dos", "tanpa_auth", "injeksi",
            "auth_gagal", "gema", "prot_tolak", "putus", "potong_tls",
            "potong_tanpa_size", "tanpa_notify", "pendek",
            "bukan_ftp", "diam", "menetes", "berbelit", "port_rusak", "diam_tls", "diam_unggah",
            "nama_jahat", "tanpa_batas", "penuh", "tolak", "diam_data",
            "lebih_awal", "anonim"]
POLOS = {"polos", "nlst", "dos", "anonim"}
BESAR = bytes((i * 7 + i // 251) % 256 for i in range(3_000_000))


class Sesi:
    def __init__(self, dir_, nama, soket):
        self.dir, self.nama, self.s = dir_, nama, soket
        self.f = soket.makefile("rb")
        self.aman = False
        self.konteks = None
        self.data = None
        self.isi = {"/a b.txt": b"halo", "/besar.bin": BESAR, "/kosong": b""}
        self.asal = None

    def catat(self, t):
        with open(os.path.join(self.dir, self.nama + ".log"), "a", encoding="utf-8") as f:
            f.write(("TLS " if self.aman else "POLOS ") + t + "\n")

    def kirim(self, t):
        self.s.sendall(t.encode() + b"\r\n")

    def naik_tls(self):
        k = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        versi = ssl.TLSVersion.TLSv1_2 if self.nama == "tls12" else ssl.TLSVersion.TLSv1_3
        k.minimum_version = k.maximum_version = versi
        k.load_cert_chain(os.path.join(self.dir, "sertifikat.pem"), os.path.join(self.dir, "kunci.pem"))
        self.konteks = k
        self.s = k.wrap_socket(self.s, server_side=True)
        self.f = self.s.makefile("rb")
        self.aman = True

    def pasif(self):
        # Keluarga alamat kanal kendali: kliennya menyambung ke IP yang sama.
        self.data = socket.create_server((self.s.getsockname()[0], 0), family=self.s.family)
        self.data.settimeout(10)
        return self.data.getsockname()[1]

    def terima_data(self):
        """Balas 150, terima kanal data, lalu TLS dengan sesi yang diteruskan."""
        self.kirim("150 mulai")
        d, _ = self.data.accept()
        self.data.close()
        d.settimeout(10)
        if self.konteks:
            d = self.konteks.wrap_socket(d, server_side=True)
            self.catat("DATA diteruskan=" + str(d.session_reused))
            if not d.session_reused:
                d.close()
                self.kirim("425 sesi TLS harus diteruskan")
                return None
        return d

    @staticmethod
    def tutup_data(d):
        try:
            if isinstance(d, ssl.SSLSocket):
                d = d.unwrap()
        except (OSError, ssl.SSLError):
            pass
        d.close()

    def kirim_data(self, isi):
        d = self.terima_data()
        if d is None:
            return
        if self.nama == "putus":
            d.sendall(isi[:len(isi) // 2])
            d.close()
            raise ConnectionError
        if self.nama in ("potong_tls", "potong_tanpa_size"):
            # FIN tanpa close_notify lalu mengaku berhasil: pemotongan oleh
            # penyerang di tengah jalan terlihat persis seperti ini.
            d.sendall(isi[:len(isi) // 2])
            socket.socket.shutdown(d, socket.SHUT_WR)
            time.sleep(0.3)
            d.close()
            return self.kirim("226 selesai")
        if self.nama == "tanpa_notify":
            d.sendall(isi)
            socket.socket.shutdown(d, socket.SHUT_WR)
            time.sleep(0.3)
            d.close()
            return self.kirim("226 selesai")
        if self.nama == "pendek":
            isi = isi[:-1]
        if self.nama == "diam_data":
            time.sleep(3)
        if self.nama == "tanpa_batas":
            try:
                while True:
                    d.sendall(b"x" * 65536)
            except OSError:
                raise ConnectionError from None
        d.sendall(isi)
        self.tutup_data(d)
        self.kirim("226 selesai")

    def simpan(self, jalur):
        if self.nama == "tolak":
            return self.kirim("553 tidak boleh")
        d = self.terima_data()
        if d is None:
            return
        if self.nama == "diam_unggah":
            time.sleep(4)
            raise ConnectionError
        # Lambat di awal: RST dari klien yang menutup terlalu cepat akan
        # membuang ekor data yang belum dibaca.
        time.sleep(0.3)
        isi = b""
        while b := d.recv(65536):
            isi += b
        self.tutup_data(d)
        if self.nama == "penuh":
            return self.kirim("452 disk penuh")
        self.isi[jalur] = isi
        self.kirim("226 selesai")

    def daftar(self, kata, arg):
        if self.nama == "nama_jahat":
            return self.kirim_data(b"type=file;size=1; ../../etc/passwd\r\n")
        if kata == "MLSD":
            if self.nama in ("polos", "nlst", "dos"):
                return self.kirim("500 tidak dikenal")
            baris = ["type=cdir;modify=20260102030405; .", "type=pdir; ..",
                     "Type=dir;Modify=20260102030405.123; sub", "type=OS.unix=slink:/x; taut"]
            baris += [f"type=file;size={len(v)};modify=20260102030405; {k[1:]}" for k, v in self.isi.items()]
            baris.append("type=file;size=3; ☕ é.txt")
        elif kata == "LIST" and self.nama == "nlst":
            baris = ["format aneh"]
        elif kata == "LIST" and self.nama == "dos":
            baris = ["12-27-26  10:00AM       <DIR>          Dir Satu", "12-27-26  10:00AM                 12 a.txt"]
        elif kata == "LIST":
            baris = ["total 8", "drwxr-xr-x   2 u g 4096 Dec 27 10:00 sub",
                     "-rw-r--r--   1 u g    4 Dec 27  2025 a b.txt", "lrwxrwxrwx   1 u g    1 Dec 27 10:00 t -> a b.txt"]
        else:
            baris = ["/masuk/satu.txt", "dua.txt"]
        self.kirim_data("".join(b + "\r\n" for b in baris).encode())

    def masuk(self, t):
        if t == "USER anonymous" and self.nama == "anonim":
            return self.kirim("331 email")
        if t.startswith("USER "):
            self.pengguna = t[5:]
            return self.kirim("331 sandi")
        if self.nama == "auth_gagal":
            return self.kirim(f"530-salah {t[5:]}\r\n530 {t}")
        benar = (self.pengguna, t[5:]) == (PENGGUNA, SANDI) if self.nama != "anonim" else t == "PASS anonymous@"
        self.kirim("230 masuk" if benar else "530 salah")

    def jalan(self):
        if self.nama == "diam":
            return time.sleep(3)
        if self.nama == "menetes":
            for _ in range(16):
                self.s.sendall(b"2")
                time.sleep(0.25)
            return None
        if self.nama == "bukan_ftp":
            return self.kirim("SSH-2.0-OpenSSH_9.6")
        self.kirim("220-contoh\r\n 220 bukan akhir\r\n220-bukan juga\r\n220 siap")
        while True:
            b = self.f.readline()
            if not b:
                return None
            t = b.decode().rstrip("\r\n")
            self.catat(t)
            kata, _, arg = t.partition(" ")
            if self.nama == "gema" and kata in ("DELE", "RNTO"):
                self.kirim(f"550 {arg} {SANDI} \x1b[31m")
            elif kata == "AUTH":
                if self.nama == "tanpa_auth":
                    self.kirim("502 tidak ada")
                elif self.nama == "injeksi":
                    self.kirim("234 siap\r\n230 disisipkan")
                else:
                    self.kirim("234 siap")
                    if self.nama == "diam_tls":
                        return time.sleep(4)
                    self.naik_tls()
            elif kata in ("USER", "PASS"):
                self.masuk(t)
            elif kata == "PROT" and self.nama == "prot_tolak":
                self.kirim("536 tidak bisa")
            elif kata in ("PBSZ", "PROT", "TYPE"):
                if kata == "TYPE" and self.nama == "berbelit":
                    self.s.sendall(b"200-x\r\n" * 20000)
                    return None
                self.kirim("200 ok")
            elif kata == "EPSV" and self.nama == "polos":
                self.kirim("500 tidak dikenal")
            elif kata == "EPSV" and self.nama == "port_rusak":
                self.kirim("229 Pasif (|||0|)")
            elif kata == "EPSV":
                self.kirim(f"229 Pasif (|||{self.pasif()}|)")
            elif kata == "PASV":
                p = self.pasif()
                self.kirim(f"227 Pasif (10,255,255,1,{p // 256},{p % 256}).")
            elif kata in ("MLSD", "LIST", "NLST"):
                self.daftar(kata, arg)
            elif kata == "SIZE":
                if self.nama in ("tanpa_batas", "potong_tanpa_size"):
                    self.kirim("502 tidak ada")
                elif arg in self.isi:
                    self.kirim(f"213 {len(self.isi[arg])}")
                else:
                    self.kirim("550 tidak ada berkas")
            elif kata == "RETR":
                if arg in self.isi:
                    self.kirim_data(self.isi[arg])
                else:
                    self.kirim("550 tidak ada berkas")
            elif kata == "STOR":
                self.simpan(arg)
            elif kata == "RNFR":
                self.asal = arg
                self.kirim("350 lanjut" if arg in self.isi else "550 tidak ada berkas")
            elif kata == "RNTO":
                self.isi[arg] = self.isi.pop(self.asal)
                self.kirim("250 ok")
            elif kata == "DELE":
                self.kirim("250 ok" if self.isi.pop(arg, None) is not None else "550 tidak ada berkas")
            elif kata == "MKD":
                self.kirim(f'257 "{arg}" dibuat' + ("\r\n250 tidak diminta" if self.nama == "lebih_awal" else ""))
            elif kata == "QUIT":
                return self.kirim("221 dadah")
            else:
                self.kirim("500 tidak dikenal")


def layani(dir_, nama, pendengar, kelas=Sesi):
    while True:
        s, _ = pendengar.accept()

        def satu(s=s):
            sesi = kelas(dir_, nama, s)
            try:
                sesi.jalan()
            except (OSError, ConnectionError, ssl.SSLError) as e:
                sesi.catat("GALAT " + repr(e))
            finally:
                # makefile() menahan fd; tanpa ini klien tidak melihat EOF.
                sesi.f.close()
                sesi.s.close()
        threading.Thread(target=satu, daemon=True).start()


def utama(dir_):
    port = {}
    for nama in SKENARIO:
        p = socket.create_server(("127.0.0.1", 0))
        port[nama] = p.getsockname()[1]
        pendengar = [p]
        try:
            # "localhost" sering berarti ::1 dulu; tanpa ini tiap sambungan di
            # Windows menunggu 2 detik sebelum jatuh ke IPv4.
            pendengar.append(socket.create_server(("::1", port[nama]), family=socket.AF_INET6))
        except OSError:
            pass
        for q in pendengar:
            threading.Thread(target=layani, args=(dir_, nama, q), daemon=True).start()
    sementara = os.path.join(dir_, "port.tmp")
    with open(sementara, "w", encoding="utf-8") as f:
        json.dump(port, f)
    os.replace(sementara, os.path.join(dir_, "port.json"))
    time.sleep(300)


if __name__ == "__main__":
    utama(sys.argv[1])
