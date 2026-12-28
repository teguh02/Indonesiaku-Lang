# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

"""Bandingkan pustaka/zona_waktu.idk dengan zoneinfo Python secara acak.

    uji_zona.py INDK [benih]

Data bawaan diberikan ke Python sebagai TZif, jadi yang diuji algoritmanya dan
hasilnya tidak bergantung pada versi tzdata mesin. Sumber "sistem" dibandingkan
bila /usr/share/zoneinfo ada. Bila tzdata mesin sama dengan asal data bawaan,
data bawaan juga dibandingkan langsung dengan berkas sistemnya.
"""
import random
import struct
import subprocess
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from io import BytesIO
from pathlib import Path
from zoneinfo import ZoneInfo

AKAR = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(AKAR / "tools"))
import perbarui_zona as pz  # noqa: E402

SISTEM = Path("/usr/share/zoneinfo")
EPOCH = datetime(1970, 1, 1)
AWAL = int((datetime(1, 1, 3) - EPOCH).total_seconds())
AKHIR = int((datetime(9999, 12, 29) - EPOCH).total_seconds())


def tzif(waktu, indeks, tipe, aturan):
    singkatan = b"".join(s.encode() + b"\0" for _, s in tipe)
    posisi, p = [], 0
    for _, s in tipe:
        posisi.append(p)
        p += len(s) + 1
    # Penanda DST hanya memengaruhi tipe sebelum transisi pertama di Python.
    badan = (struct.pack(f">{len(waktu)}q", *waktu) + bytes(indeks)
             + b"".join(struct.pack(">lBB", o, 0, a) for (o, _), a in zip(tipe, posisi)) + singkatan)
    kosong = struct.pack(">4sc15x6l", b"TZif", b"2", 0, 0, 0, 0, 1, 4) + struct.pack(">lBB", 0, 0, 0) + b"UTC\0"
    kepala = struct.pack(">4sc15x6l", b"TZif", b"2", 0, 0, 0, len(waktu), len(tipe), len(singkatan))
    return kosong + kepala + badan + b"\n" + aturan.encode() + b"\n"


def baca_bawaan():
    isi = pz.KELUARAN.read_text(encoding="ascii").split('"""\n')[1].splitlines()
    data, alias = {}, {}
    for b in isi:
        if "|" not in b:
            nama, _, tujuan = b.partition("=")
            alias[nama] = tujuan
            continue
        nama, tipe, indeks, selisih, aturan = b.split("|")
        waktu, u = [], 0
        for s in selisih.split():
            u += int(s)
            waktu.append(u)
        tipe = [(int(t.split(",")[0]), t.split(",")[1]) for t in tipe.split(";")]
        data[nama] = (waktu, [pz.DIGIT.index(c) for c in indeks], tipe, aturan)
    data.update({n: data[t] for n, t in alias.items()})
    return data


def pergeseran_aturan(zona, tahun):
    """Saat offset berubah pada `tahun`, dicari dari Python sendiri."""
    def offset(u):
        return (datetime(1970, 1, 1, tzinfo=timezone.utc) + timedelta(seconds=u)).astimezone(zona).utcoffset()
    a = int((datetime(tahun, 1, 1) - EPOCH).total_seconds())
    hasil = []
    for u in range(a, a + 366 * 86400, 14 * 86400):
        lo, hi = u, u + 14 * 86400
        if offset(lo) != offset(hi):
            while hi - lo > 1:
                m = (lo + hi) // 2
                lo, hi = (m, hi) if offset(m) == offset(lo) else (lo, m)
            hasil.append(hi)
    return hasil


def harapan(zona, jenis, detik, lipatan):
    if jenis == "U":
        d = (EPOCH.replace(tzinfo=timezone.utc) + timedelta(seconds=detik)).astimezone(zona)
        iso = d.isoformat()
        return f"{int(d.utcoffset().total_seconds())} {d.tzname()} {iso[:-6] + 'Z' if iso.endswith('+00:00') else iso}"
    d = (EPOCH + timedelta(seconds=detik)).replace(tzinfo=zona)
    o = [int(d.replace(fold=f).utcoffset().total_seconds()) for f in (0, 1)]
    status = "tunggal" if o[0] == o[1] else "ambigu" if o[0] > o[1] else "tidak_ada"
    return f"{status} {detik - o[lipatan]}"


def kasus_zona(acak, nama, sumber, zona, transisi):
    titik = [acak.randrange(AWAL, AKHIR) for _ in range(2)] + [acak.randrange(-3 * 10**9, 4 * 10**9)]
    dekat = acak.sample(transisi, min(4, len(transisi))) + transisi[-1:]
    dekat += pergeseran_aturan(zona, acak.choice([2027, 2037, 2038, acak.randrange(2039, 9990)]))
    titik += [t + acak.choice([-1, 0, 1]) for t in dekat]
    for u in titik:
        yield nama, sumber, zona, "U", u, 0
    for t in dekat:
        o = int(harapan(zona, "U", t, 0).split()[0])
        d = t + o + acak.choice([-7200, -3600, -1800, -1, 0, 1, 1799, 1800, 3599, 3600, 7200, acak.randrange(-90000, 90000)])
        for f in (0, 1):
            yield nama, sumber, zona, "L", d, f


def main():
    indk, benih = sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else "19"
    acak = random.Random(benih)
    bawaan, kasus = baca_bawaan(), []
    try:
        sama = pz.KELUARAN.read_text(encoding="ascii") == pz.susun(SISTEM)
    except OSError:  # tidak ada tzdata.zi, atau kemasannya tidak lengkap
        sama = False
    for nama, data in bawaan.items():
        berkas = SISTEM / nama
        zona = ZoneInfo.from_file(BytesIO(tzif(*data)))
        if sama and berkas.exists():
            zona = ZoneInfo.from_file(berkas.open("rb"))
        kasus += kasus_zona(acak, nama, "bawaan", zona, data[0])
        if berkas.exists():
            zona = ZoneInfo.from_file(berkas.open("rb"))
            waktu = [t for t in pz.baca_tzif(berkas.read_bytes())[0] if t > AWAL]
            kasus += kasus_zona(acak, nama, "sistem", zona, waktu)
    with tempfile.TemporaryDirectory() as d:
        masukan = Path(d, "kasus.txt")
        masukan.write_text("".join(f"{n} {s} {j} {t} {f}\n" for n, s, _, j, t, f in kasus), newline="\n")
        p = subprocess.run([indk, str(AKAR / "tests/bantu/uji_zona.idk"), str(masukan)],
                           cwd=AKAR, capture_output=True, text=True, timeout=300)
    if p.returncode or p.stderr:
        sys.exit(f"GAGAL: indk keluar {p.returncode}\n{p.stderr[:2000]}")
    hasil = p.stdout.splitlines()
    beda = [(k, h, harap) for k, h in zip(kasus, hasil)
            if h != (harap := harapan(k[2], *k[3:]))]
    for (n, s, _, j, t, f), h, harap in beda[:20]:
        print(f"GAGAL {n} ({s}) {j} {t} lipatan={f}: {h!r}, Python {harap!r}")
    if beda or len(hasil) != len(kasus):
        sys.exit(f"GAGAL: {len(beda)} dari {len(kasus)} berbeda, {len(hasil)} jawaban")
    sistem = sum(k[1] == "sistem" for k in kasus)
    print(f"zona_waktu: {len(kasus)} kasus sama dengan Python, {len(bawaan)} zona, "
          f"{sistem} dari data sistem, data bawaan {'=' if sama else 'tidak dibandingkan dengan'} sistem")


if __name__ == "__main__":
    main()
