// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// Tutorial di situs (website/tutorial/) harus benar. Dijalankan oleh
// tests/tutorial.sh. Yang diperiksa:
//   1. daftar.json, susunan tiap pelajaran, kunci i18n, dan navigasi situs
//   2. semua tautan hidup, termasuk ke entri referensi API
//   3. fitur yang belum dirilis ditandai
//   4. setiap contoh dan jawaban dijalankan, keluarannya sama persis
// Arti tiap pagar kode: docs/RENCANA_FITUR/selesai/tutorial_per_topik.md §3.
"use strict";

const { spawn } = require("child_process");
const fs = require("fs");
const http = require("http");
const net = require("net");
const os = require("os");
const path = require("path");

const AKAR = path.join(__dirname, "..");
const WEB = path.join(AKAR, "website");
const TUT = path.join(WEB, "tutorial");
const BATAS_MS = 60000;
const TAK_DIJALANKAN = ["bash", "text"];
const JENIS_BLOK = ["indonesiaku", "masukan", "keluaran", "galat", "konsol", ...TAK_DIJALANKAN];
const BELUM_RILIS = "> **Belum dirilis.**";
const baca = (p) => fs.readFileSync(p, "utf8").replace(/\r\n/g, "\n");

const daftar = JSON.parse(baca(path.join(TUT, "daftar.json")));
// Katalog lain boleh diberikan, misalnya dari branch yang melengkapinya.
const katalog = JSON.parse(baca(process.argv[2] || path.join(WEB, "referensi", "katalog.json")));
const { slug } = require(path.join(WEB, "assets", "referensi.js"));
const { atributBlok, rute } = require(path.join(WEB, "assets", "tutorial.js"));

let gagal = 0;
function lapor(rinci, pesan) {
    console.log(`  ${rinci.length ? "GAGAL" : "OK   "} ${pesan}`);
    if (!rinci.length) return;
    gagal = 1;
    rinci.forEach((x) => console.log("          " + x.replace(/\n/g, "\n          ")));
}

// --- membaca pelajaran --------------------------------------------------------
// [{ jenis, atribut, isi, baris, jawaban }]
function pisahBlok(md) {
    const blok = [];
    let buka = null;
    let jawaban = false;
    md.split("\n").forEach((b, i) => {
        if (buka) {
            if (b.trim() === "```") { blok.push({ ...buka, isi: buka.isi.join("\n") }); buka = null; }
            else buka.isi.push(b);
            return;
        }
        if (/^<details>/.test(b)) jawaban = true;
        if (/^<\/details>/.test(b)) jawaban = false;
        const m = b.match(/^```(.*)$/);
        if (m) buka = { ...atributBlok(m[1]), isi: [], baris: i + 1, jawaban };
    });
    if (buka) blok.push({ ...buka, jenis: "(pagar tidak ditutup)", isi: "" });
    return blok;
}

const urutan = daftar.bab.flatMap((b) => b.pelajaran);
const pelajaran = urutan.map((p) => {
    const jalur = path.join(TUT, p.id + ".md");
    const md = fs.existsSync(jalur) ? baca(jalur) : "";
    return { ...p, md, blok: pisahBlok(md) };
});

// --- 1. susunan ----------------------------------------------------------------
const salahSusun = [];
const idAda = urutan.map((p) => p.id);
const duaBahasa = (o, di) => {
    if (!o || !["id", "en"].every((b) => typeof o[b] === "string" && o[b].trim())) salahSusun.push(`${di}: teks id/en tidak lengkap`);
};
idAda.filter((x, i) => idAda.indexOf(x) !== i).forEach((x) => salahSusun.push(`${x}: id ganda`));
fs.readdirSync(TUT).filter((f) => f.endsWith(".md") && !idAda.includes(f.slice(0, -3)))
    .forEach((f) => salahSusun.push(`${f}: tidak terdaftar di daftar.json`));
daftar.bab.forEach((b, i) => duaBahasa(b.judul, `bab ${i + 1}`));
for (const p of pelajaran) {
    if (!p.md) { salahSusun.push(`${p.id}.md: tidak ada`); continue; }
    if (rute("#" + p.id) !== p.id) salahSusun.push(`${p.id}: tidak bisa dipakai sebagai rute`);
    duaBahasa(p.judul, p.id);
    duaBahasa(p.ringkas, p.id);
    if (p.lanjutan && idAda.indexOf(p.lanjutan) !== idAda.indexOf(p.id) - 1) salahSusun.push(`${p.id}: lanjutan harus pelajaran tepat sebelumnya`);
    // Contoh kode juga memakai '# komentar', jadi judul dicari di luar pagar.
    const h = p.md.replace(/^```[^\n]*\n[\s\S]*?^```$/gm, "").match(/^#{1,6} .*$/gm) || [];
    if (h.filter((x) => x.startsWith("# ")).join() !== "# " + p.judul.id) salahSusun.push(`${p.id}: judul berkas harus "# ${p.judul.id}"`);
    for (const wajib of ["## Tujuan", "## Latihan", "## Referensi terkait"]) {
        if (!h.includes(wajib)) salahSusun.push(`${p.id}: bagian "${wajib}" tidak ada`);
    }
    if (!p.blok.some((b) => b.jawaban && b.jenis === "indonesiaku")) salahSusun.push(`${p.id}: latihan tanpa jawaban yang bisa dijalankan`);
    p.blok.forEach((b, i) => {
        const di = `${p.id}.md:${b.baris}`;
        const lanjut = (p.blok[i + 1] || {}).jenis === "masukan" ? p.blok[i + 2] : p.blok[i + 1];
        const berhasil = lanjut && ["keluaran", "galat"].includes(lanjut.jenis);
        if (!b.berkas && !JENIS_BLOK.includes(b.jenis)) salahSusun.push(`${di}: pagar "${b.jenis}" tidak dikenal; lihat tests/tutorial.js`);
        if (b.jenis === "indonesiaku" && !b.berkas && !berhasil) salahSusun.push(`${di}: contoh tanpa keluaran`);
        if (b.coba && b.berkas) salahSusun.push(`${di}: playground hanya menerima satu berkas`);
        if (b.berkas && (path.isAbsolute(b.berkas) || b.berkas.includes(".."))) salahSusun.push(`${di}: berkas di luar direktori pelajaran`);
    });
}
lapor(salahSusun, `susunan pelajaran lengkap (${pelajaran.length} pelajaran)`);

// --- 2. halaman dan tautan -------------------------------------------------------
const salahTaut = [];
const js = baca(path.join(WEB, "assets", "tutorial.js"));
const html = baca(path.join(TUT, "index.html"));
const i18n = JSON.parse(baca(path.join(WEB, "assets", "i18n.json")));
const kunci = new Set([...js.matchAll(/["']((?:tut|docs|ui)_[a-z_]+)["']/g), ...html.matchAll(/\bt\('(\w+)'\)/g)].map((m) => m[1]));
for (const k of kunci) for (const b of ["id", "en"]) if (!i18n[b][k]) salahTaut.push(`i18n.json ${b}: kunci ${k} tidak ada`);
for (const m of html.matchAll(/(?:href|src)="(?!https?:|#)([^"?#]+)/g)) {
    if (!fs.existsSync(path.join(TUT, m[1]))) salahTaut.push(`tutorial/index.html: ${m[1]} tidak ada`);
}
for (const f of ["index", "about", "author", "disclaimer", "docs", "playground/index", "referensi/index"]) {
    if (!/href="(\.\.\/)?tutorial\/"/.test(baca(path.join(WEB, f + ".html")))) salahTaut.push(`${f}.html: tidak menautkan tutorial/`);
}
const slugs = new Set(katalog.entri.map((e) => slug(katalog, e)));
const menunggu = new Set();
function periksaRef(s, di) {
    if (slugs.has(s)) return;
    // Modul yang diakui katalog tetapi belum punya halaman: tautannya hidup
    // begitu entrinya masuk. Salah ketik nama modul tetap gagal.
    if (katalog.belum_tercakup.some((m) => m.nama === s.split(".")[0])) menunggu.add(s);
    else salahTaut.push(`${di}: entri referensi #${s} tidak ada`);
}
function periksaTautan(t, di) {
    if (/^https?:\/\//.test(t)) return;
    const [jalur, hash = ""] = t.split("#");
    if (!jalur) { if (!idAda.includes(hash)) salahTaut.push(`${di}: pelajaran #${hash} tidak ada`); return; }
    if (jalur === "../referensi/") return hash ? periksaRef(hash, di) : undefined;
    if (jalur === "../docs.html" && hash) {
        // docs.html memilih dokumen dari hash dan tidak mengenal anchor lain.
        if (!baca(path.join(WEB, "docs.html")).includes(`file: "${hash}"`)) salahTaut.push(`${di}: docs.html#${hash} tidak ada`);
        return;
    }
    if (hash || !fs.existsSync(path.join(TUT, jalur))) salahTaut.push(`${di}: ${t} tidak ada`);
}
for (const p of pelajaran) {
    const prosa = p.md.replace(/^```[^\n]*\n[\s\S]*?^```$/gm, "");
    const semua = [...prosa.matchAll(/\]\(([^)\s]+)\)/g)].map((m) => m[1]);
    semua.forEach((t) => periksaTautan(t, p.id + ".md"));
    if (!semua.some((t) => t.startsWith("../referensi/#"))) salahTaut.push(`${p.id}.md: tidak menautkan entri referensi`);
}
lapor(salahTaut, "navigasi, kunci i18n, dan semua tautan hidup");
if (menunggu.size) console.log(`  CATAT ${menunggu.size} tautan menunggu entri katalog modulnya: ${[...menunggu].join(", ")}`);

// --- 3. belum dirilis --------------------------------------------------------------
const salahRilis = [];
const baru = katalog.entri.filter((e) => e.sejak === null).map((e) => slug(katalog, e));
for (const p of pelajaran) {
    const kode = p.blok.filter((b) => b.jenis === "indonesiaku").map((b) => b.isi).join("\n") + p.md;
    const dipakai = baru.filter((s) => new RegExp(`(?<![\\w.])${s.replace(/[.*+?^${}()|[\]\\]/g, "\\$&")}\\b`).test(kode));
    if (dipakai.length && !p.md.includes(BELUM_RILIS)) salahRilis.push(`${p.id}: memakai ${dipakai.join(", ")} tanpa penanda "${BELUM_RILIS}"`);
}
lapor(salahRilis, "fitur yang belum dirilis ditandai");

// --- 4. contoh ---------------------------------------------------------------------
const indk = ["indk.exe", "indk"].map((f) => path.join(AKAR, f)).find((f) => fs.existsSync(f));
if (!indk) {
    console.log("GAGAL: indk belum dibangun; jalankan make dulu");
    process.exit(1);
}
const kerja = fs.mkdtempSync(path.join(os.tmpdir(), "indk_tutorial_"));

function jalankan(argumen, cwd, masukan) {
    return new Promise((selesai) => {
        const p = spawn(indk, argumen, { cwd, timeout: BATAS_MS });
        let out = "", err = "";
        p.stdout.setEncoding("utf8").on("data", (d) => { out += d; });
        p.stderr.setEncoding("utf8").on("data", (d) => { err += d; });
        p.stdin.on("error", () => {});          // program selesai tanpa membaca stdin
        p.stdin.end(masukan || "");
        const rapi = (s) => s.replace(/\r\n/g, "\n").replace(/\n+$/, "");
        p.on("error", (e) => selesai({ out: "", err: String(e), kode: -1 }));
        p.on("close", (kode, sinyal) => selesai({ out: rapi(out), err: rapi(err), kode: sinyal || kode }));
    });
}

const portBebas = () => new Promise((selesai) => {
    const s = net.createServer().listen(0, "127.0.0.1", () => { const { port } = s.address(); s.close(() => selesai(port)); });
});
const minta = (port, jalur) => new Promise((selesai) => {
    http.get({ host: "127.0.0.1", port, path: jalur, timeout: 2000 }, (r) => { r.resume(); selesai(r.statusCode); })
        .on("error", () => selesai(0)).on("timeout", function () { this.destroy(); });
});

async function ujiServer(berkas, cwd, jalur) {
    const port = await portBebas();
    const p = spawn(indk, [berkas], { cwd, env: { ...process.env, PORT: String(port), RAK_PORT: String(port) } });
    let teks = "";
    p.stdout.on("data", (d) => { teks += d; });
    p.stderr.on("data", (d) => { teks += d; });
    const tutup = new Promise((s) => p.on("close", s));
    let status = 0;
    for (let i = 0; i < 100 && !status && p.exitCode === null; i++) {
        status = await minta(port, jalur);
        if (!status) await new Promise((s) => setTimeout(s, 100));
    }
    p.kill();
    await tutup;
    return status === 200 ? [] : [`GET ${jalur} -> ${status || "tidak dijawab"}\n${teks}`];
}

function beda(nama, harap, nyata) {
    return harap === nyata ? [] : [`${nama}\n--- harap\n${harap}\n--- dapat\n${nyata}`];
}

let dijalankan = 0;
async function ujiProgram(blok, i, dir) {
    const b = blok[i];
    const ambil = (jenis) => blok.slice(i + 1, i + 4).filter((x, j, a) => x.jenis === jenis &&
        a.slice(0, j).every((y) => ["masukan", "keluaran", "galat"].includes(y.jenis)))[0];
    const [masukan, keluaran, galat] = ["masukan", "keluaran", "galat"].map(ambil);
    const nama = b.berkas || "program.idk";
    if (b.server) { dijalankan++; return ujiServer(nama, dir, b.server); }
    if (!keluaran && !galat) {                  // modul: dipakai contoh lain
        const h = await jalankan(["--dis", nama], dir);
        return h.kode === 0 ? [] : [`tidak bisa dikompilasi\n${h.err}`];
    }
    dijalankan++;
    const salah = [];
    for (const cara of ["", "jalan kedua: "].concat(b.coba ? ["--sandbox"] : [])) {
        const h = await jalankan([...(cara === "--sandbox" ? [cara] : []), nama], dir, masukan && masukan.isi + "\n");
        salah.push(...beda(cara + " stdout", keluaran ? keluaran.isi : "", h.out),
            ...beda(cara + " stderr", galat ? galat.isi : "", h.err),
            ...((h.kode !== 0) === !!galat ? [] : [`${cara} kode keluar ${h.kode}`]));
        if (salah.length) break;
    }
    return salah;
}

async function ujiKonsol(b, dir) {
    const salah = [];
    for (const bagian of b.isi.split(/^(?=\$ )/m)) {
        const [perintah, ...sisa] = bagian.split("\n");
        const kata = perintah.replace(/^\$ /, "").trim().split(/\s+/);
        if (kata.shift() !== "indk") { salah.push(`hanya perintah indk yang boleh di pagar konsol: ${perintah}`); continue; }
        dijalankan++;
        const h = await jalankan(kata, dir);
        salah.push(...beda(perintah, sisa.join("\n").replace(/\n+$/, ""), [h.out, h.err].filter(Boolean).join("\n")));
    }
    return salah;
}

async function ujiPelajaran(p, dir) {
    const salah = [];
    for (let i = 0; i < p.blok.length; i++) {
        const b = p.blok[i];
        // Jawaban boleh menimpa berkas pelajaran, jadi bekerja di salinannya.
        const tempat = b.jawaban ? dir + "_jawaban" : dir;
        if (b.jawaban && !fs.existsSync(tempat)) fs.cpSync(dir, tempat, { recursive: true });
        if (b.berkas || b.jenis === "indonesiaku") {
            const jalur = path.join(tempat, b.berkas || "program.idk");
            fs.mkdirSync(path.dirname(jalur), { recursive: true });
            fs.writeFileSync(jalur, b.isi + "\n");
        }
        const hasil = b.jenis === "indonesiaku" ? await ujiProgram(p.blok, i, tempat)
            : b.jenis === "konsol" ? await ujiKonsol(b, tempat) : [];
        salah.push(...hasil.map((x) => `${p.id}.md:${b.baris}: ${x}`));
    }
    return salah;
}

(async () => {
    const salah = [];
    try {
        for (const p of pelajaran) {
            const dir = path.join(kerja, p.id);
            const asal = p.lanjutan && path.join(kerja, p.lanjutan);
            if (asal && fs.existsSync(asal)) fs.cpSync(asal, dir, { recursive: true });
            fs.mkdirSync(dir, { recursive: true });
            salah.push(...await ujiPelajaran(p, dir));
        }
    } finally {
        fs.rmSync(kerja, { recursive: true, force: true, maxRetries: 5, retryDelay: 200 });
    }
    lapor(salah, `setiap contoh dijalankan dan keluarannya sama persis (${dijalankan})`);
    const lewat = pelajaran.flatMap((p) => p.blok.filter((b) => TAK_DIJALANKAN.includes(b.jenis) && !b.berkas));
    console.log(`  CATAT ${lewat.length} blok ${TAK_DIJALANKAN.join("/")} tidak dijalankan`);
    process.exit(gagal);
})();
