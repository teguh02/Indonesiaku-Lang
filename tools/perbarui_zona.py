#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

"""Buat ulang data zona waktu bawaan: pustaka/zona_data.idk.

    python3 tools/perbarui_zona.py [direktori]            tulis
    python3 tools/perbarui_zona.py --periksa [direktori]  bandingkan; kode 1 bila beda

`direktori` (bawaan /usr/share/zoneinfo) adalah pohon TZif yang memuat
tzdata.zi, seperti paket `tzdata` Debian/Ubuntu. Skrip ini tidak mengunduh apa
pun: perbarui paket sistemnya dulu, lalu jalankan ini di sana. Versi, asal, dan
hash-nya ikut ditulis ke pustaka/ZONA_DATA_PROVENANCE.md, yang diperiksa CI
lewat tools/rantai_pasok.py.

Bentuk satu zona per baris (dibaca `_dari_bawaan` di pustaka/zona_waktu.idk):

    nama|detik,singkatan;...|indeks tipe, satu karakter basis 36 per transisi|
        selisih antartransisi, detik desimal dipisah spasi|aturan POSIX TZ

Tipe ke-0 berlaku sebelum transisi pertama; aturan POSIX berlaku sejak transisi
terakhir. Alias ditulis `nama=zona`.
"""
import hashlib
import re
import struct
import subprocess
import sys
from datetime import datetime, timedelta, timezone
from io import BytesIO
from pathlib import Path
from zoneinfo import ZoneInfo

KELUARAN = Path(__file__).resolve().parent.parent / "pustaka" / "zona_data.idk"
CATATAN = KELUARAN.with_name("ZONA_DATA_PROVENANCE.md")
BAWAAN = Path("/usr/share/zoneinfo")
DIGIT = "0123456789abcdefghijklmnopqrstuvwxyz"
HARI = 86400


def baca_tzif(isi):
    """-> (transisi, indeks tipe, tipe[(offset, singkatan)], aturan)."""
    def kepala(p):
        if isi[p:p + 4] != b"TZif":
            raise ValueError("bukan TZif")
        return struct.unpack(">6l", isi[p + 20:p + 44])

    ut, std, kabisat, nt, ntipe, nsing = kepala(0)
    p = 44 + nt * 5 + ntipe * 6 + nsing + kabisat * 8 + std + ut
    ut, std, kabisat, nt, ntipe, nsing = kepala(p)
    if kabisat:
        raise ValueError("data berdetik kabisat (right/) tidak didukung")
    p += 44
    waktu = list(struct.unpack(f">{nt}q", isi[p:p + nt * 8]))
    p += nt * 8
    indeks = list(isi[p:p + nt])
    p += nt
    mentah = [struct.unpack(">lBB", isi[p + i * 6:p + i * 6 + 6]) for i in range(ntipe)]
    p += ntipe * 6
    singkatan = isi[p:p + nsing]
    tipe = [(o, singkatan[a:singkatan.index(b"\0", a)].decode()) for o, _, a in mentah]
    p += nsing + std + ut
    return waktu, indeks, tipe, isi[p:].decode().strip("\n")


def ringkas(waktu, indeks, tipe, aturan):
    """Buang transisi semu, tipe kembar, dan ekor yang sudah dinyatakan aturan."""
    # zic -b fat menulis transisi semu di awal waktu; isinya sama dengan tipe 0.
    kini, hasil = tipe[0], []
    for t, i in zip(waktu, indeks):
        if tipe[i] != kini:
            kini = tipe[i]
            hasil.append((t, kini))
    if aturan:
        cari = PembacaAturan(aturan)
        while len(hasil) > 1:
            (a, sebelum), (b, _) = hasil[-2:]
            if any(cari(t) != sebelum for t in range(a, b, 5 * HARI)) or cari(b - 1) != sebelum:
                break
            if cari(a - 1) == sebelum:  # aturan tidak bertransisi tepat di a: simpan
                break
            hasil.pop()
    urutan = [tipe[0]]
    for _, t in hasil:
        if t not in urutan:
            urutan.append(t)
    return [t for t, _ in hasil], [urutan.index(t) for _, t in hasil], urutan


class PembacaAturan:
    """Aturan POSIX TZ -> (offset, singkatan), lewat zoneinfo Python."""

    def __init__(self, aturan):
        kepala = struct.pack(">4sc15x6l", b"TZif", b"2", 0, 0, 0, 0, 1, 4)
        badan = struct.pack(">lBB", 0, 0, 0) + b"UTC\0"
        berkas = (kepala + badan) * 2 + b"\n" + aturan.encode() + b"\n"
        self.zona = ZoneInfo.from_file(BytesIO(berkas))

    def __call__(self, detik):
        d = (datetime(1970, 1, 1, tzinfo=timezone.utc) + timedelta(seconds=detik)).astimezone(self.zona)
        return int(d.utcoffset().total_seconds()), d.tzname()


def buat(akar):
    zi = (akar / "tzdata.zi").read_text(encoding="utf-8").splitlines()
    versi = zi[0].removeprefix("# version ").strip()
    zona = sorted(b.split()[1] for b in zi if b.startswith("Z "))
    alias = {b.split()[2]: b.split()[1] for b in zi if b.startswith("L ")}
    baris = {}
    for nama in zona:
        waktu, indeks, tipe, aturan = baca_tzif((akar / nama).read_bytes())
        waktu, indeks, tipe = ringkas(waktu, indeks, tipe, aturan)
        selisih = [b - a for a, b in zip([0] + waktu, waktu)]
        baris[nama] = "|".join([
            nama, ";".join(f"{o},{s}" for o, s in tipe),
            "".join(DIGIT[i] for i in indeks), " ".join(map(str, selisih)), aturan])
    for nama, tujuan in alias.items():
        while tujuan in alias:
            tujuan = alias[tujuan]
        assert tujuan in baris, tujuan
        baris[nama] = f"{nama}={tujuan}"
    return versi, [baris[n] for n in sorted(baris)]


def susun(akar):
    versi, baris = buat(akar)
    return (
        "# pustaka/zona_data.idk - Data zona waktu bawaan untuk modul `zona_waktu`.\n"
        "# DIBUAT OTOMATIS oleh tools/perbarui_zona.py; jangan disunting.\n"
        f"# Asal: IANA Time Zone Database versi {versi} (domain publik,\n"
        "# https://www.iana.org/time-zones). Pihak ketiga: lihat REUSE.toml.\n\n"
        f"VERSI = \"{versi}\"\n"
        "DATA = \"\"\"\n" + "\n".join(baris) + "\n\"\"\"\n")


def asal_data(akar):
    """Paket sistem pemilik data, atau direktorinya bila tidak diketahui."""
    if akar == BAWAAN:
        try:
            jawab = subprocess.run(["dpkg-query", "-W", "-f=${Version}", "tzdata"],
                                   capture_output=True, text=True)
            if jawab.returncode == 0 and jawab.stdout:
                return f"system package tzdata {jawab.stdout}, {akar}"
        except FileNotFoundError:
            pass
    return f"directory {akar.as_posix()} (package unknown)"


def catat(teks, versi, isi, asal, hash_zi):
    """Teks PROVENANCE dengan versi, asal, dan hash yang baru."""
    for pola, baru in [
            (r"^Version: .*$", f"Version: {versi}"),
            (r"^Derived from: .*$", f"Derived from: {asal}"),
            (r"^Source `tzdata\.zi` SHA256: .*$", f"Source `tzdata.zi` SHA256: `{hash_zi}`"),
            (r"^Package URL: .*$", f"Package URL: `pkg:generic/tzdata@{versi}`"),
            (r"^- `zona_data\.idk` SHA256: .*$",
             f"- `zona_data.idk` SHA256: `{hashlib.sha256(isi).hexdigest()}`")]:
        teks, n = re.subn(pola, lambda _: baru, teks, flags=re.M)
        if n != 1:
            sys.exit(f"{CATATAN.name}: harus ada tepat satu baris {pola}")
    return teks


def main():
    argumen = sys.argv[1:]
    periksa = "--periksa" in argumen
    argumen = [a for a in argumen if a != "--periksa"]
    if len(argumen) > 1 or any(a.startswith("-") for a in argumen):
        sys.exit(__doc__)
    akar = Path(argumen[0]) if argumen else BAWAAN
    isi = susun(akar)
    versi = isi.split('VERSI = "')[1].split('"')[0]
    if periksa:
        sama = KELUARAN.read_bytes().replace(b"\r\n", b"\n") == isi.encode("ascii")
        print(f"zona {versi}: {'sama' if sama else 'BERBEDA dari ' + KELUARAN.name}")
        return 0 if sama else 1
    mentah = isi.encode("ascii")
    catatan = catat(CATATAN.read_text(encoding="utf-8"), versi, mentah, asal_data(akar),
                    hashlib.sha256((akar / "tzdata.zi").read_bytes()).hexdigest())
    KELUARAN.write_bytes(mentah)
    CATATAN.write_bytes(catatan.encode("utf-8"))
    print(f"zona {versi}: {len(isi)} bita -> {KELUARAN.name}, {CATATAN.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
