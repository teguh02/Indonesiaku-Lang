#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

"""Uji tools/rantai_pasok.py: setiap jenis perusakan harus ditolak.

Berkas yang diperlukan disalin ke repo git sementara, lalu dirusak satu per
satu. Alat dijalankan lewat CLI-nya, sama seperti di CI. Tidak butuh indk.
"""
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from contextlib import contextmanager
from pathlib import Path

AKAR = Path(__file__).resolve().parent.parent
SALIN = ["tools", ".github", "src/vendor", "src/sqlite3.c", "src/sqlite3.h",
         "src/SQLITE_PROVENANCE.md", "pustaka/zona_data.idk",
         "pustaka/ZONA_DATA_PROVENANCE.md", "src/common.h", "REUSE.toml", ".gitignore"]
AES = "src/vendor/mbedtls/library/aes.c"
ZONA = "pustaka/zona_data.idk"
CATATAN_ZONA = "pustaka/ZONA_DATA_PROVENANCE.md"


class RantaiPasok(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory()
        cls.pohon = Path(cls.temp.name) / "repo"
        for nama in SALIN:
            asal, tujuan = AKAR / nama, cls.pohon / nama
            tujuan.parent.mkdir(parents=True, exist_ok=True)
            if asal.is_dir():
                shutil.copytree(asal, tujuan,
                                ignore=shutil.ignore_patterns("*.o", "__pycache__"))
            else:
                shutil.copyfile(asal, tujuan)
        subprocess.run(["git", "init", "-q"], cwd=cls.pohon, check=True)

    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def jalankan(self, *arg):
        return subprocess.run(
            [sys.executable, "tools/rantai_pasok.py", *map(str, arg)], cwd=self.pohon,
            capture_output=True, text=True, encoding="utf-8",
            env={**os.environ, "SOURCE_DATE_EPOCH": "1700000000",
                 "PYTHONIOENCODING": "utf-8"})

    @contextmanager
    def isi(self, nama, baru):
        """Ganti isi berkas (None = hapus) selama blok berjalan."""
        p = self.pohon / nama
        lama = p.read_bytes() if p.exists() else None
        try:
            if baru is None:
                p.unlink()
            else:
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_bytes(baru)
            yield
        finally:
            if lama is None:
                p.unlink(missing_ok=True)
            else:
                p.write_bytes(lama)

    def baca(self, nama):
        return (self.pohon / nama).read_bytes()

    def lulus(self, *arg):
        h = self.jalankan(*arg)
        self.assertEqual(h.returncode, 0, h.stderr)
        return h.stdout

    def gagal(self, pesan, *arg):
        h = self.jalankan(*arg)
        self.assertEqual(h.returncode, 1, h.stdout)
        self.assertNotIn("Traceback", h.stderr)
        self.assertIn(pesan, h.stderr)

    # --- vendor ---

    def test_pohon_asli_lulus(self):
        keluaran = self.lulus("periksa")
        for nama in ("SQLite", "mbedTLS", "miniz", "tzdata"):
            self.assertIn(nama, keluaran)

    def test_satu_byte_berubah(self):
        for nama in ("src/sqlite3.c", AES, "src/vendor/miniz/miniz.c", ZONA):
            asli = self.baca(nama)
            with self.subTest(nama), self.isi(nama, bytes([asli[0] ^ 1]) + asli[1:]):
                self.gagal(f"{nama}: isi berbeda dari hash tercatat", "vendor")

    def test_berkas_hilang(self):
        with self.isi(AES, None):
            self.gagal(f"{AES}: tercatat tetapi tidak ada", "vendor")

    def test_berkas_asing_di_pohon_vendor(self):
        asing = "src/vendor/mbedtls/library/sisipan.c"
        with self.isi(asing, b"int x;\n"):
            self.gagal(f"{asing}: berkas vendor tanpa hash tercatat", "vendor")

    def test_catatan_hash_diubah(self):
        for nama in ("src/SQLITE_PROVENANCE.md", "src/vendor/mbedtls/SHA256SUMS"):
            hash_asli = hashlib.sha256(
                self.baca("src/sqlite3.c" if "SQLITE" in nama else AES)
                .replace(b"\r\n", b"\n")).hexdigest().encode()
            asli = self.baca(nama)
            self.assertIn(hash_asli, asli)
            with self.subTest(nama), self.isi(nama, asli.replace(hash_asli, b"0" * 64)):
                self.gagal("isi berbeda dari hash tercatat", "vendor")

    def test_checkout_crlf_lulus(self):
        lf = self.baca(AES).replace(b"\r\n", b"\n")
        with self.isi(AES, lf.replace(b"\n", b"\r\n")):
            self.lulus("vendor")

    def test_versi_tidak_sejalan(self):
        with self.isi("src/vendor/mbedtls/VERSI", b"3.6.7\n"):
            self.gagal("tidak sama dengan versi", "vendor")
        catatan = "src/SQLITE_PROVENANCE.md"
        with self.isi(catatan, self.baca(catatan).replace(b"Version: 3.50.4",
                                                          b"Version: 3.50.5")):
            self.gagal("Package URL tidak memuat versi 3.50.5", "vendor")

    def test_catatan_tidak_lengkap(self):
        catatan = "src/vendor/miniz/PROVENANCE.md"
        with self.isi(catatan, self.baca(catatan).replace(b"Archive SHA256:", b"Hash:")):
            self.gagal("baris 'Archive SHA256:' tidak ada", "vendor")
        with self.isi(catatan, None):
            self.gagal("miniz.c: berkas vendor tanpa hash tercatat", "vendor")

    def test_data_olahan(self):
        asli = self.baca(CATATAN_ZONA).replace(b"\r\n", b"\n")
        versi = asli.split(b"Version: ")[1].split(b"\n")[0]
        for lama, baru, pesan in (
                (b"Derived by: `tools/perbarui_zona.py`", b"Derived by: `tools/entah.py`",
                 "tools/entah.py tidak ada"),
                (b"Derived from:", b"Asal:", "baris 'Derived from:' tidak ada"),
                (b"License statement:", b"Lisensi:", "baris 'License statement:' tidak ada"),
                (b"Version: " + versi, b"Version: 2026.5", "baris 'Version:' tidak ada"),
                (versi, b"1999z", "tidak memuat versi 1999z yang tercatat")):
            with self.subTest(pesan), self.isi(CATATAN_ZONA, asli.replace(lama, baru)):
                self.gagal(pesan, "vendor")
        with self.isi(CATATAN_ZONA, None):
            self.gagal(f"{ZONA}: berkas vendor tanpa hash tercatat", "vendor")

    def test_kode_vendor_tetap_wajib_arsip(self):
        catatan = "src/vendor/miniz/PROVENANCE.md"
        asli = self.baca(catatan)
        with self.isi(catatan, asli.replace(b"Official archive:", b"Derived by:")):
            self.gagal("harus mencatat arsip resmi", "vendor")
        with self.isi(catatan, asli.replace(b"3.1.2", b"2026e")):
            self.gagal("Package URL tidak memuat versi 2026", "vendor")

    def test_pembaruan_zona_mencatat_hash(self):
        baru = self.baca(ZONA).replace(b"\r\n", b"\n")
        versi = baru.split(b'VERSI = "')[1].split(b'"')[0]
        baru = baru.replace(versi, b"2031b")
        sys.path.insert(0, str(AKAR / "tools"))
        try:
            import perbarui_zona
        finally:
            sys.path.pop(0)
        catatan = perbarui_zona.catat(self.baca(CATATAN_ZONA).decode().replace("\r\n", "\n"),
                                      "2031b", baru, "directory /x", "a" * 64)
        with self.isi(ZONA, baru):
            self.gagal("isi berbeda", "vendor")
            with self.isi(CATATAN_ZONA, catatan.encode()):
                self.assertIn("tzdata 2031b", self.lulus("vendor"))

    # --- aksi ---

    def test_aksi_tidak_dipatok(self):
        kepala = b"permissions: {}\njobs:\n  a:\n    steps:\n"
        sha = b"a" * 40
        for baris in (b"      - uses: actions/checkout@v4", b"      - uses: a/b@main # v1.0.0",
                      b"      - uses: a/b@" + sha, b"      - uses: a/b@" + sha + b" # v4",
                      b"      - 'uses': a/b@v1", b"      - {uses: a/b@v1}"):
            with self.subTest(baris), self.isi(".github/workflows/x.yml", kepala + baris):
                self.gagal("x.yml:5: tulis 'uses:", "aksi")
        with self.isi(".github/workflows/x.yml",
                      kepala + b"      - uses: a/b/c@" + sha + b" # v1.2.3\n"
                               b"      # uses: contoh@v1\n"):
            self.lulus("aksi")

    def test_workflow_tanpa_izin_minimal(self):
        for izin in (b"", b"permissions: write-all\n", b"permissions:\n  contents: write\n"):
            with self.subTest(izin), self.isi(".github/workflows/x.yaml", izin + b"jobs:\n"):
                self.gagal("x.yaml: 'permissions: {}' tingkat atas tidak ada", "aksi")

    # --- SBOM ---

    def test_sbom_sesuai_provenance(self):
        teks = self.lulus("sbom")
        self.assertEqual(teks, self.lulus("sbom"), "SBOM harus deterministik")
        dok = json.loads(teks)
        self.assertEqual(dok["spdxVersion"], "SPDX-2.3")
        self.assertEqual(dok["creationInfo"]["created"], "2023-11-14T22:13:20Z")
        paket = {p["name"]: p for p in dok["packages"]}
        self.assertEqual(set(paket), {"Indonesiaku", "SQLite", "mbedTLS", "miniz", "tzdata"})
        lisensi = {n: p["licenseDeclared"] for n, p in paket.items()}
        self.assertEqual(lisensi, {"Indonesiaku": "MIT", "SQLite": "blessing",
                                   "mbedTLS": "Apache-2.0 OR GPL-2.0-or-later",
                                   "miniz": "MIT",
                                   "tzdata": "LicenseRef-IANA-tzdata-Public-Domain"})
        for nama, catatan in (("SQLite", "src/SQLITE_PROVENANCE.md"),
                              ("mbedTLS", "src/vendor/mbedtls/PROVENANCE.md"),
                              ("miniz", "src/vendor/miniz/PROVENANCE.md")):
            asal = self.baca(catatan).decode()
            self.assertIn(f"Version: {paket[nama]['versionInfo']}", asal)
            self.assertIn(paket[nama]["checksums"][0]["checksumValue"], asal)
        tertaut = {r["relatedSpdxElement"] for r in dok["relationships"]
                   if r["relationshipType"] == "STATIC_LINK"}
        self.assertEqual(tertaut, {p["SPDXID"] for n, p in paket.items()
                                   if n not in ("Indonesiaku", "tzdata")})

    def test_sbom_data_olahan(self):
        dok = json.loads(self.lulus("sbom"))
        zona, = [p for p in dok["packages"] if p["name"] == "tzdata"]
        self.assertIn(f"Version: {zona['versionInfo']}\n",
                      self.baca(CATATAN_ZONA).decode().replace("\r\n", "\n"))
        self.assertEqual(zona["downloadLocation"], "NOASSERTION")
        self.assertEqual(zona["packageFileName"], ZONA)
        self.assertEqual(zona["checksums"][0]["checksumValue"], hashlib.sha256(
            self.baca(ZONA).replace(b"\r\n", b"\n")).hexdigest())
        self.assertIn("tools/perbarui_zona.py", zona["sourceInfo"])
        self.assertIn({"spdxElementId": "SPDXRef-Indonesiaku", "relationshipType": "CONTAINS",
                       "relatedSpdxElement": zona["SPDXID"]}, dok["relationships"])
        self.assertEqual([x["licenseId"] for x in dok["hasExtractedLicensingInfos"]],
                         [zona["licenseDeclared"]])

    # --- rilis ---

    def siapkan_artefak(self, akar):
        teks = self.baca("src/common.h").decode()
        versi = teks.split('INDK_VERSION "')[1].split('"')[0]
        paket = {"indk-linux": ["indk-linux.tar.gz", f"indonesiaku_{versi}_amd64.deb"],
                 "indk-macos": ["indk-macos.tar.gz"],
                 "indk-windows.exe": ["indk-windows.zip", f"Indonesiaku-Setup-{versi}.exe"]}
        for folder, berkas in paket.items():
            (akar / folder).mkdir(parents=True)
            for b in berkas:
                (akar / folder / b).write_bytes(b.encode())
        return versi

    def test_rilis_lengkap(self):
        with tempfile.TemporaryDirectory() as d:
            asal, tujuan = Path(d) / "artifacts", Path(d) / "rilis"
            versi = self.siapkan_artefak(asal)
            self.lulus("rilis", asal, tujuan)
            daftar = (tujuan / "SHA256SUMS.txt").read_bytes()
            self.assertNotIn(b"\r", daftar)
            tercatat = {n: h for h, n in (b.split("  ") for b in daftar.decode().splitlines())}
            ada = {p.name for p in tujuan.iterdir()} - {"SHA256SUMS.txt"}
            self.assertEqual(set(tercatat), ada)
            self.assertEqual(len(ada), 6)
            self.assertIn(f"indonesiaku-{versi}.spdx.json", ada)
            for nama, nilai in tercatat.items():
                self.assertEqual(
                    hashlib.sha256((tujuan / nama).read_bytes()).hexdigest(), nilai)
            self.gagal("sudah ada", "rilis", asal, tujuan)

    def test_rilis_cacat(self):
        def ubah(nama, isi):
            return lambda a: (a / nama).write_bytes(isi)
        kasus = {
            "paket tidak ada: indk-macos.tar.gz":
                lambda a: (a / "indk-macos/indk-macos.tar.gz").unlink(),
            "berkas tidak dikenal: lain.zip": ubah("indk-macos/lain.zip", b"x"),
            "paket ganda: indk-linux.tar.gz": ubah("indk-macos/indk-linux.tar.gz", b"x"),
            "paket kosong: indk-windows.zip": ubah("indk-windows.exe/indk-windows.zip", b""),
        }
        for pesan, rusak in kasus.items():
            with self.subTest(pesan), tempfile.TemporaryDirectory() as d:
                asal = Path(d) / "artifacts"
                self.siapkan_artefak(asal)
                rusak(asal)
                self.gagal(pesan, "rilis", asal, Path(d) / "rilis")
                self.assertFalse((Path(d) / "rilis").exists())

    def test_rilis_menolak_vendor_yang_berubah(self):
        with tempfile.TemporaryDirectory() as d, self.isi(AES, b"int x;\n"):
            self.siapkan_artefak(Path(d) / "artifacts")
            self.gagal("isi berbeda", "rilis", Path(d) / "artifacts", Path(d) / "rilis")

    def test_perintah_salah(self):
        self.assertEqual(self.jalankan("entah").returncode, 1)


if __name__ == "__main__":
    unittest.main()
