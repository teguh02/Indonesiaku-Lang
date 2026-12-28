#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

"""Pemeriksa rantai pasok: kode vendor, pin action GitHub, SBOM, checksum rilis.

    python3 tools/rantai_pasok.py periksa               vendor + aksi (dipakai CI)
    python3 tools/rantai_pasok.py vendor                kode vendor == hash tercatat
    python3 tools/rantai_pasok.py aksi [--daring]       action dipatok ke SHA commit;
                                                        --daring: SHA == tag (butuh gh)
    python3 tools/rantai_pasok.py sbom [BERKAS]         SBOM SPDX 2.3 (bawaan: stdout)
    python3 tools/rantai_pasok.py rilis ARTEFAK TUJUAN  paket + SBOM + SHA256SUMS.txt

Sumber kebenaran: *PROVENANCE.md (versi, arsip, hash per berkas) dan REUSE.toml
(lisensi, hak cipta). SBOM diturunkan dari keduanya, tidak menyimpan data sendiri.
Rancangan: docs/RENCANA_FITUR/selesai/rantai_pasok.md.
"""
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tomllib
from datetime import datetime, timezone
from pathlib import Path

from hak_cipta import AKAR, PEMILIK, daftar_berkas, pola_ke_regex

REPO = "https://github.com/teguh02/Indonesiaku-Lang"
# Catatan milik kita di dalam pohon vendor, bukan kode pihak ketiga.
CATATAN = re.compile(r"(.*PROVENANCE\.md|SHA256SUMS|VERSI)")
HEKSA = r"`?([0-9a-f]{64})`?"


class Galat(Exception):
    pass


def sha256(isi):
    return hashlib.sha256(isi).hexdigest()


# --- Kode vendor --------------------------------------------------------------

def anotasi_pihak_ketiga():
    """[(regex jalur, lisensi, hak cipta)] dari REUSE.toml, tanpa milik sendiri."""
    data = tomllib.loads((AKAR / "REUSE.toml").read_text(encoding="utf-8"))
    hasil = []
    for a in data["annotations"]:
        if a["SPDX-FileCopyrightText"] == PEMILIK:
            continue
        for pola in [a["path"]] if isinstance(a["path"], str) else a["path"]:
            hasil.append((pola_ke_regex(pola), a["SPDX-License-Identifier"],
                          a["SPDX-FileCopyrightText"]))
    return hasil


def bidang(teks, nama, pola, sumber):
    cocok = re.search(rf"^{re.escape(nama)}: {pola}", teks, re.M)
    if not cocok:
        raise Galat(f"{sumber}: baris '{nama}:' tidak ada atau bentuknya salah")
    return cocok.group(1)


def baca_komponen(jalur, anotasi):
    """Uraikan satu PROVENANCE.md menjadi kamus komponen."""
    teks = (AKAR / jalur).read_text(encoding="utf-8")
    induk = Path(jalur).parent
    judul = re.search(r"^# (.+) vendor provenance$", teks, re.M)
    if not judul:
        raise Galat(f"{jalur}: judul '# <nama> vendor provenance' tidak ada")
    pola_berkas, sumber = rf"^- `([^`]+)` SHA256: {HEKSA}$", teks
    daftar = induk / "SHA256SUMS"
    if (AKAR / daftar).is_file():
        pola_berkas = r"^([0-9a-f]{64})  (.+)$"
        sumber = (AKAR / daftar).read_text(encoding="utf-8")
    pasangan = re.findall(pola_berkas, sumber, re.M)
    if sumber is not teks:
        pasangan = [(nama, nilai) for nilai, nama in pasangan]
    berkas = {(induk / nama).as_posix(): nilai for nama, nilai in pasangan}
    if not berkas or len(berkas) != len(pasangan):
        raise Galat(f"{jalur}: daftar hash berkas kosong atau ganda")
    lisensi = {(l, h) for b in berkas for r, l, h in anotasi if r.fullmatch(b)}
    if len(lisensi) != 1:
        raise Galat(f"{jalur}: REUSE.toml harus memberi tepat satu lisensi, "
                    f"ditemukan {len(lisensi)}")
    versi = bidang(teks, "Version", r"([0-9][0-9.]*[0-9])", jalur)
    purl = bidang(teks, "Package URL", r"`(pkg:[^`]+)`", jalur)
    if not re.search(rf"@(?:.*-)?{re.escape(versi)}(?:\?|$)", purl):
        raise Galat(f"{jalur}: Package URL tidak memuat versi {versi}")
    cpe = re.search(r"^CPE: `(cpe:2\.3:[^`]+)`", teks, re.M)
    if cpe and f":{versi}:" not in cpe.group(1):
        raise Galat(f"{jalur}: CPE tidak memuat versi {versi}")
    penanda = induk / "VERSI"
    if (AKAR / penanda).is_file() and (AKAR / penanda).read_text().strip() != versi:
        raise Galat(f"{penanda.as_posix()}: tidak sama dengan versi {versi} di {jalur}")
    (nama_lisensi, hak_cipta), = lisensi
    return {"nama": judul.group(1), "versi": versi, "purl": purl,
            "cpe": cpe and cpe.group(1), "berkas": berkas,
            "arsip": bidang(teks, "Official archive", r"(https://\S+)", jalur),
            "sha256_arsip": bidang(teks, "Archive SHA256", HEKSA, jalur),
            "lisensi": nama_lisensi, "hak_cipta": hak_cipta}


def baca_vendor():
    anotasi = anotasi_pihak_ketiga()
    catatan = [b for b in daftar_berkas()
               if b.startswith("src/") and b.endswith("PROVENANCE.md")]
    return [baca_komponen(c, anotasi) for c in catatan]


def periksa_vendor():
    komponen = baca_vendor()
    tercatat = {b: h for k in komponen for b, h in k["berkas"].items()}
    anotasi = anotasi_pihak_ketiga()
    ada = {b for b in daftar_berkas() if not CATATAN.fullmatch(Path(b).name)
           and any(r.fullmatch(b) for r, _, _ in anotasi)}
    galat = [f"{b}: tercatat tetapi tidak ada" for b in sorted(tercatat.keys() - ada)]
    galat += [f"{b}: berkas vendor tanpa hash tercatat"
              for b in sorted(ada - tercatat.keys())]
    for b in sorted(ada & tercatat.keys()):
        isi = (AKAR / b).read_bytes()
        # Checkout Windows lama menulis CRLF; isinya tetap sama bagi git.
        if tercatat[b] not in (sha256(isi), sha256(isi.replace(b"\r\n", b"\n"))):
            galat.append(f"{b}: isi berbeda dari hash tercatat")
    if galat:
        raise Galat("\n".join(galat))
    ringkas = ", ".join(f"{k['nama']} {k['versi']}" for k in komponen)
    print(f"VENDOR: {len(tercatat)} berkas cocok ({ringkas})")
    return komponen


# --- Action GitHub ------------------------------------------------------------

def periksa_aksi(daring=False):
    galat, pin = [], set()
    for jalur in sorted((AKAR / ".github/workflows").glob("*.y*ml")):
        teks = jalur.read_text(encoding="utf-8")
        if not re.search(r"^permissions: \{\}$", teks, re.M):
            galat.append(f"{jalur.name}: 'permissions: {{}}' tingkat atas tidak ada; "
                         "beri izin per job")
        for no, baris in enumerate(teks.splitlines(), 1):
            if baris.lstrip().startswith("#") or not re.search(r"\buses['\"]?\s*:", baris):
                continue
            cocok = re.fullmatch(r"\s*(?:- )?uses: ([\w.-]+/[\w./-]+)@([0-9a-f]{40})"
                                 r" # (v\d+\.\d+\.\d+)", baris)
            if cocok:
                pin.add(cocok.groups())
            else:
                galat.append(f"{jalur.name}:{no}: tulis 'uses: pemilik/aksi@<SHA 40 "
                             f"heksa> # vX.Y.Z', bukan: {baris.strip()}")
    for aksi, sha, versi in sorted(pin) if daring else []:
        repo = "/".join(aksi.split("/")[:2])
        jawab = subprocess.run(["gh", "api", f"repos/{repo}/commits/{versi}", "--jq", ".sha"],
                               capture_output=True, text=True)
        if jawab.returncode or jawab.stdout.strip() != sha:
            galat.append(f"{aksi}: {sha} bukan commit {versi} "
                         f"({(jawab.stdout or jawab.stderr).strip()[:80]})")
    if galat:
        raise Galat("\n".join(galat))
    print(f"AKSI: {len(pin)} action dipatok ke SHA"
          + (", semuanya sama dengan tagnya" if daring else ""))


# --- SBOM ---------------------------------------------------------------------

def versi_indk():
    teks = (AKAR / "src/common.h").read_text(encoding="utf-8")
    return re.search(r'#define INDK_VERSION "([^"]+)"', teks).group(1)


def waktu_sbom():
    """Waktu commit, bukan waktu sekarang: SBOM commit yang sama selalu identik."""
    detik = os.environ.get("SOURCE_DATE_EPOCH") or subprocess.run(
        ["git", "log", "-1", "--format=%ct"], cwd=AKAR, check=True,
        capture_output=True, text=True).stdout
    return datetime.fromtimestamp(int(detik), timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def paket_spdx(k):
    rujukan = [("PACKAGE-MANAGER", "purl", k["purl"])]
    if k["cpe"]:
        rujukan.append(("SECURITY", "cpe23Type", k["cpe"]))
    return {
        "SPDXID": "SPDXRef-" + re.sub(r"[^A-Za-z0-9.-]", "-", k["nama"]),
        "name": k["nama"], "versionInfo": k["versi"], "downloadLocation": k["arsip"],
        "filesAnalyzed": False, "primaryPackagePurpose": "LIBRARY",
        "checksums": [{"algorithm": "SHA256", "checksumValue": k["sha256_arsip"]}],
        "licenseConcluded": k["lisensi"], "licenseDeclared": k["lisensi"],
        "copyrightText": k["hak_cipta"],
        "externalRefs": [{"referenceCategory": kat, "referenceType": jenis,
                          "referenceLocator": nilai} for kat, jenis, nilai in rujukan]}


def susun_sbom(komponen):
    versi = versi_indk()
    utama = {
        "SPDXID": "SPDXRef-Indonesiaku", "name": "Indonesiaku", "versionInfo": versi,
        "downloadLocation": f"{REPO}/releases/tag/v{versi}", "filesAnalyzed": False,
        "primaryPackagePurpose": "APPLICATION", "licenseConcluded": "MIT",
        "licenseDeclared": "MIT", "copyrightText": PEMILIK}
    pustaka = [paket_spdx(k) for k in komponen]
    hubungan = [("SPDXRef-DOCUMENT", "DESCRIBES", utama["SPDXID"])]
    hubungan += [(utama["SPDXID"], "STATIC_LINK", p["SPDXID"]) for p in pustaka]
    waktu = waktu_sbom()
    # Namespace harus unik per isi dokumen.
    ciri = sha256(json.dumps([waktu, utama, pustaka]).encode())[:16]
    return {
        "spdxVersion": "SPDX-2.3", "dataLicense": "CC0-1.0", "SPDXID": "SPDXRef-DOCUMENT",
        "name": f"indonesiaku-{versi}",
        "documentNamespace": f"{REPO}/sbom/indonesiaku-{versi}-{ciri}",
        "comment": "Pustaka C yang dikompilasi ke dalam biner indk. Pustaka sistem "
                   "(libc dan sejenisnya) tidak termasuk.",
        "creationInfo": {"created": waktu,
                         "creators": ["Tool: indonesiaku-rantai_pasok.py"]},
        "packages": [utama, *pustaka],
        "relationships": [{"spdxElementId": a, "relationshipType": j,
                           "relatedSpdxElement": b} for a, j, b in hubungan]}


def teks_sbom(komponen):
    return json.dumps(susun_sbom(komponen), indent=2, ensure_ascii=False) + "\n"


# --- Paket rilis --------------------------------------------------------------

def paket_wajib(versi):
    """Nama yang dijanjikan panduan instalasi dan `indk --periksa-pembaruan`."""
    return {"indk-linux.tar.gz", "indk-macos.tar.gz", "indk-windows.zip",
            f"indonesiaku_{versi}_amd64.deb", f"Indonesiaku-Setup-{versi}.exe"}


def kumpulkan_rilis(asal, tujuan):
    komponen, versi = periksa_vendor(), versi_indk()
    berkas = sorted(p for p in Path(asal).rglob("*") if p.is_file())
    nama, wajib = [p.name for p in berkas], paket_wajib(versi)
    galat = [f"paket tidak ada: {n}" for n in sorted(wajib - set(nama))]
    galat += [f"berkas tidak dikenal: {n}" for n in sorted(set(nama) - wajib)]
    galat += [f"paket ganda: {n}" for n in sorted(set(nama)) if nama.count(n) > 1]
    galat += [f"paket kosong: {p.name}" for p in berkas if p.stat().st_size == 0]
    if galat:
        raise Galat("\n".join(galat))
    tujuan = Path(tujuan)
    if tujuan.exists():
        raise Galat(f"{tujuan}: sudah ada; hapus dulu supaya berkas lama tidak ikut terbit")
    tujuan.mkdir(parents=True)
    for p in berkas:
        shutil.copyfile(p, tujuan / p.name)
    (tujuan / f"indonesiaku-{versi}.spdx.json").write_bytes(teks_sbom(komponen).encode())
    baris = [f"{sha256(p.read_bytes())}  {p.name}\n" for p in sorted(tujuan.iterdir())]
    (tujuan / "SHA256SUMS.txt").write_bytes("".join(baris).encode())
    print("".join(baris) + f"RILIS: {len(baris)} berkas ber-checksum di {tujuan}")


def main(arg):
    match arg:
        case ["periksa"]:
            periksa_vendor()
            periksa_aksi()
        case ["vendor"]:
            periksa_vendor()
        case ["aksi"] | ["aksi", "--daring"]:
            periksa_aksi(daring=len(arg) == 2)
        case ["sbom"]:
            sys.stdout.buffer.write(teks_sbom(baca_vendor()).encode())
        case ["sbom", berkas]:
            Path(berkas).write_bytes(teks_sbom(baca_vendor()).encode())
        case ["rilis", asal, tujuan]:
            kumpulkan_rilis(asal, tujuan)
        case _:
            sys.exit(__doc__)


if __name__ == "__main__":
    try:
        main(sys.argv[1:])
    except Galat as e:
        sys.exit("GAGAL:\n" + str(e))
