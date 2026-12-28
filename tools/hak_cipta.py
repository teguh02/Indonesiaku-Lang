#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

"""Pasang dan periksa pemberitahuan hak cipta di setiap berkas repositori.

    python3 tools/hak_cipta.py            periksa; kode 1 bila ada yang kurang
    python3 tools/hak_cipta.py --tulis    pasang di berkas yang belum punya

Setiap berkas harus memenuhi SATU dari dua hal:
  1. memuat pemberitahuan sebagai komentar di awal berkas; atau
  2. tercakup di REUSE.toml, untuk berkas yang isinya tidak boleh disisipi
     (JSON, gambar, fixture yang mengunci nomor baris, kode pihak ketiga).

Alasannya ada di docs/RENCANA_FITUR/selesai/hak_cipta_dan_lisensi.md.
"""
import re
import subprocess
import sys
import tomllib
from pathlib import Path

AKAR = Path(__file__).resolve().parent.parent
PEMILIK = "2025-2026 Teguh Rijanandi dan kontributor Indonesiaku"
LISENSI = "MIT"
TAUTAN = ("https://pdki-indonesia.dgip.go.id/link/"
          "45433030323032363236353238307c636f70797269676874")
ISI = [
    # Dipecah supaya pemeriksa SPDX tidak membaca baris ini sebagai deklarasi.
    "SPDX-" + f"FileCopyrightText: {PEMILIK}",
    "SPDX-" + f"License-Identifier: {LISENSI}",
    "Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):",
    TAUTAN,
    "Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); "
    "pemberitahuan ini wajib dipertahankan.",
]
PENANDA = ISI[0].encode()

GARIS = {  # awalan komentar per baris
    **dict.fromkeys([".idk", ".py", ".sh", ".ps1", ".toml", ".yml", ".conf"], "# "),
    **dict.fromkeys(["Dockerfile", "Makefile", ".gitignore", ".gitattributes",
                     ".dockerignore", ".editorconfig"], "# "),
    **dict.fromkeys([".c", ".cpp", ".h", ".js"], "// "),
    ".iss": "; ",
}
BLOK = {  # (pembuka, penutup)
    **dict.fromkeys([".md", ".html", ".svg"], ("<!--", "-->")),
    ".css": ("/*", "*/"),
}
# Baris yang wajib tetap paling atas: shebang, doctype, deklarasi XML.
KEPALA = re.compile(rb"(?i)#!|<!doctype |<\?xml ")


def pola_ke_regex(pola):
    """Glob REUSE.toml: `**` menembus direktori, `*` tidak."""
    bagian = re.split(r"(\*\*|\*)", pola)
    ganti = {"**": ".*", "*": "[^/]*"}
    return re.compile("".join(ganti.get(b, re.escape(b)) for b in bagian))


def baca_reuse():
    data = tomllib.loads((AKAR / "REUSE.toml").read_text(encoding="utf-8"))
    hasil = []
    for anotasi in data["annotations"]:
        pola = anotasi["path"]
        for p in [pola] if isinstance(pola, str) else pola:
            hasil.append((p, pola_ke_regex(p)))
    return hasil


def daftar_berkas():
    keluaran = subprocess.run(
        ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
        cwd=AKAR, check=True, capture_output=True).stdout.decode("utf-8")
    return sorted(f for f in set(keluaran.split("\0")) if f and (AKAR / f).is_file())


def komentar(nama):
    """Baris pemberitahuan dalam sintaks komentar berkas, atau None."""
    p = Path(nama)
    kunci = p.name if p.name in GARIS else p.suffix
    if kunci in GARIS:
        return [GARIS[kunci] + b for b in ISI]
    if kunci in BLOK:
        buka, tutup = BLOK[kunci]
        return [buka, *ISI, tutup]
    return None


def sisipkan(isi, baris):
    bom = b"\xef\xbb\xbf" if isi.startswith(b"\xef\xbb\xbf") else b""
    isi = isi[len(bom):]
    akhir = b"\r\n" if b"\r\n" in isi else b"\n"
    kepala = b""
    if KEPALA.match(isi):
        batas = isi.find(b"\n") + 1 or len(isi)
        kepala, isi = isi[:batas], isi[batas:]
        if not kepala.endswith(b"\n"):
            kepala += akhir
    blok = akhir.join(b.encode() for b in baris) + akhir
    if isi and not isi.startswith((b"\n", b"\r\n")):
        blok += akhir
    return bom + kepala + blok + isi


def main():
    if sys.argv[1:] not in ([], ["--tulis"]):
        sys.exit(__doc__)
    tulis = bool(sys.argv[1:])
    reuse = baca_reuse()
    terpakai, galat, ditulis, berkas = set(), [], 0, daftar_berkas()
    for nama in berkas:
        cocok = [p for p, r in reuse if r.fullmatch(nama)]
        terpakai.update(cocok)
        isi = (AKAR / nama).read_bytes()
        # Pemberitahuan harus di awal berkas, bukan sekadar disebut di dalamnya.
        ada = PENANDA in isi[:800]
        if cocok:
            if ada:
                galat.append(f"{nama}: tercakup REUSE.toml ({cocok[0]}) tetapi juga "
                             "memuat pemberitahuan; pilih salah satu")
            continue
        if ada:
            kurang = [b for b in ISI if b.encode() not in isi[:800]]
            if kurang:
                galat.append(f"{nama}: teks pemberitahuan tidak baku, kurang: {kurang[0]}")
            continue
        baris = komentar(nama)
        if baris is None:
            galat.append(f"{nama}: jenis berkas tidak dikenal; tambahkan ke "
                         "tools/hak_cipta.py atau REUSE.toml")
        elif tulis:
            (AKAR / nama).write_bytes(sisipkan(isi, baris))
            ditulis += 1
        else:
            galat.append(f"{nama}: tidak ada pemberitahuan hak cipta")
    for p, _ in reuse:
        if p not in terpakai:
            galat.append(f"REUSE.toml: pola '{p}' tidak cocok dengan berkas mana pun")
    for g in galat:
        print("GAGAL " + g)
    if galat:
        print(f"{len(galat)} masalah. Jalankan: python3 tools/hak_cipta.py --tulis")
        return 1
    print(f"hak cipta: {len(berkas)} berkas lengkap, {ditulis} baru ditulis")
    return 0


if __name__ == "__main__":
    sys.exit(main())
