// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// Membandingkan pustaka/lokalisasi.idk dengan CLDR lewat Intl (ICU bawaan
// Node). Tidak mengunduh apa pun. Kasus acak memakai benih tetap.
//
// Perbedaan yang disengaja (docs/RENCANA_FITUR/selesai/lokalisasi.md):
//   - nol tanpa minus        -> signDisplay "negative"
//   - IDR 0 digit pecahan    -> jumlah digit selalu diberikan ke Intl
//   - spasi biasa sebelum AM -> U+202F disamakan dengan spasi
"use strict";
const { execFileSync } = require("child_process");
const fs = require("fs");
const os = require("os");
const path = require("path");

const akar = path.join(__dirname, "..");
const LOKAL = ["id-ID", "en-US"];
if (LOKAL.some((l) => Intl.NumberFormat.supportedLocalesOf(l)[0] !== l)) {
    console.log("LEWAT: ICU di Node ini tidak memuat id-ID dan en-US");
    process.exit(0);
}
const indk = process.env.INDK_BIN || ["indk.exe", "indk"].map((n) => path.join(akar, n)).find((p) => fs.existsSync(p));
if (!indk) {
    console.log("GAGAL: biner indk tidak ditemukan");
    process.exit(1);
}

let benih = 20261227;
const acak = (n) => (benih = (benih * 48271) % 2147483647) % n;
const digit = (n) => Array.from({ length: n }, () => acak(10)).join("");

const nilai = ["0", "-0", "-0.4", "-0.5", "0.5", "1.5", "2.5", "-2.5", "0.125", "0.0005", "-0.0004", "999", "1000", "-1000",
    "999.9995", "999999.5", "1.005", "9223372036854775807", "-9223372036854775808", "123456789012345678901234567890.125"];
for (let i = 0; i < 150; i++) nilai.push((acak(2) ? "-" : "") + String(BigInt(digit(1 + acak(25)))) + (acak(3) ? "." + digit(1 + acak(6)) : ""));
const CARA = { menjauhi_nol: "halfExpand", genap: "halfEven" };

const kasus = [];
const harap = [];
const tambah = (k, h) => { kasus.push(k); harap.push(h); };
for (const lokal of LOKAL) {
    for (const v of nilai) {
        for (const cara of Object.keys(CARA)) {
            const n = acak(5);
            const opsi = { roundingMode: CARA[cara], signDisplay: "negative" };
            const tetap = { ...opsi, minimumFractionDigits: n, maximumFractionDigits: n };
            tambah({ op: "angka", lokal, nilai: v, desimal: null, cara }, new Intl.NumberFormat(lokal, opsi).format(v));
            tambah({ op: "angka", lokal, nilai: v, desimal: n, cara }, new Intl.NumberFormat(lokal, tetap).format(v));
            tambah({ op: "persen", lokal, nilai: v, desimal: n, cara }, new Intl.NumberFormat(lokal, { ...tetap, style: "percent" }).format(v));
            for (const [kode, d] of [["IDR", 0], ["USD", 2], ["JPY", 0]]) {
                const uang = { ...opsi, style: "currency", currency: kode, minimumFractionDigits: d, maximumFractionDigits: d };
                tambah({ op: "uang", lokal, nilai: v, kode, desimal: null, cara }, new Intl.NumberFormat(lokal, uang).format(v));
            }
        }
    }
    // Desimal biner: bentuk terpendek, sama dengan Intl.
    for (const v of [1.005, 0.1 + 0.2, 1e21, 1.5e-7, 2.675, 1e16, 123456.789]) {
        for (const d of [0, 2]) tambah({ op: "angka", lokal, nilai: v, desimal: d, cara: "menjauhi_nol" },
            new Intl.NumberFormat(lokal, { minimumFractionDigits: d, maximumFractionDigits: d }).format(v));
    }
    const JAMAK = { zero: "nol", one: "satu", two: "dua", few: "sedikit", many: "banyak", other: "lain" };
    for (const v of [0, 1, -1, 2, 3, 11, 21, 101, 1.5, 0.1, 1000000]) {
        tambah({ op: "jamak", lokal, nilai: v }, JAMAK[new Intl.PluralRules(lokal).select(v)]);
    }
    const GAYA = { lengkap: "full", panjang: "long", sedang: "medium", pendek: "short" };
    const waktu = [[2024, 1, 29], [2000, 0, 1], [1999, 11, 31], [2005, 4, 9], [1900, 2, 1], [2099, 6, 4]];
    for (let b = 0; b < 12; b++) waktu.push([2026, b, 1 + acak(28)]);
    for (let h = 0; h < 24; h++) waktu.push([2025, acak(12), 1 + acak(28), h]);
    for (const [y, m, d, h = acak(24)] of waktu) {
        const t = new Date(Date.UTC(y, m, d, h, acak(60), acak(60)));
        const iso = t.toISOString().slice(0, 19);
        const intl = (o) => new Intl.DateTimeFormat(lokal, { timeZone: "UTC", ...o }).format(t).replace(/\u202f/g, " ");
        for (const g of Object.keys(GAYA)) {
            tambah({ op: "tanggal", lokal, waktu: iso, gaya: g }, intl({ dateStyle: GAYA[g] }));
            for (const j of ["sedang", "pendek"]) {
                tambah({ op: "jam", lokal, waktu: iso, gaya_jam: j }, intl({ timeStyle: GAYA[j] }));
                tambah({ op: "tanggal_jam", lokal, waktu: iso, gaya: g, gaya_jam: j }, intl({ dateStyle: GAYA[g], timeStyle: GAYA[j] }));
            }
        }
        for (const [pola, o] of [["EEE", { weekday: "short" }], ["EEEE", { weekday: "long" }], ["MMM", { month: "short" }], ["MMMM", { month: "long" }]]) {
            tambah({ op: "pola", lokal, waktu: iso, pola }, intl(o));
        }
    }
}

const kerja = fs.mkdtempSync(path.join(os.tmpdir(), "indk_lokal_"));
let hasil;
try {
    const berkas = path.join(kerja, "kasus.json");
    fs.writeFileSync(berkas, JSON.stringify(kasus));
    hasil = execFileSync(indk, [path.join(__dirname, "bantu", "lokalisasi_banding.idk"), berkas],
        { cwd: akar, encoding: "utf8", stdio: "pipe", maxBuffer: 1 << 26 }).replace(/\r\n/g, "\n").trimEnd().split("\n");
} catch (g) {
    console.log(`GAGAL: indk berhenti dengan kode ${g.status}\n${g.stderr || g.message}`);
    process.exitCode = 1;
} finally {
    fs.rmSync(kerja, { recursive: true, force: true });
}

if (process.exitCode) process.exit();
let gagal = hasil.length === harap.length ? 0 : 1;
if (gagal) console.log(`GAGAL: ${hasil.length} hasil untuk ${harap.length} kasus`);
harap.forEach((h, i) => {
    if (hasil[i] === h) return;
    if (gagal++ < 20) console.log(`GAGAL ${JSON.stringify(kasus[i])}: CLDR ${JSON.stringify(h)}, indk ${JSON.stringify(hasil[i])}`);
});
const versi = `CLDR ${process.versions.cldr}, ICU ${process.versions.icu}`;
// Data CLDR berubah antar-rilis. Hanya versi yang pernah dicocokkan yang boleh
// memerahkan suite; golden examples/pustaka_lokalisasi*.idk menjaga sisanya.
if (gagal && hasil.length === harap.length && !(process.versions.cldr || "").startsWith("47.")) {
    console.log(`LEWAT: ${gagal} dari ${harap.length} kasus berbeda, tetapi ${versi} belum pernah dicocokkan (acuan CLDR 47)`);
    process.exit(0);
}
if (gagal) {
    console.log(`LOKALISASI: ${gagal} berbeda dari ${harap.length} kasus (${versi})`);
    process.exit(1);
}
console.log(`LOKALISASI: ${harap.length} kasus sama dengan ${versi}`);
