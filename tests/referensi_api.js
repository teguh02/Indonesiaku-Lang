// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// Portal referensi API (website/referensi/) harus cocok dengan kodenya.
// Dijalankan oleh tests/referensi_api.sh. Lima hal yang diperiksa:
//   1. katalog dan kode saling mencakup (builtin, kelas galat, modul inti)
//   2. signature sama dengan kode; batas argumen builtin dibuktikan indk
//   3. slug, tautan, kategori, dan teks dua bahasa utuh
//   4. "sejak" sama dengan tag rilis pertama yang memuatnya
//   5. setiap contoh dijalankan dan keluarannya sama persis; yang butuh
//      server luar bertanda "tidak_dijalankan" dan hanya dikompilasi
"use strict";

const { execFile, execFileSync } = require("child_process");
const fs = require("fs");
const os = require("os");
const path = require("path");

const AKAR = path.join(__dirname, "..");
const WEB = path.join(AKAR, "website");
const PEKERJA = 4;
const baca = (p) => fs.readFileSync(path.join(AKAR, p), "utf8").replace(/\r\n/g, "\n");

// Jalur lain boleh diberikan untuk mencoba katalog yang sengaja dirusak.
const katalog = JSON.parse(fs.readFileSync(process.argv[2] || path.join(WEB, "referensi", "katalog.json"), "utf8"));
const { slug, cari, rute, indeksAZ } = require(path.join(WEB, "assets", "referensi.js"));
const S = (e) => slug(katalog, e);

let gagal = 0;
function lapor(rinci, pesan) {
    console.log(`  ${rinci.length ? "GAGAL" : "OK   "} ${pesan}`);
    if (!rinci.length) return;
    gagal = 1;
    rinci.forEach((x) => console.log("          " + x));
}
const beda = (a, b) => a.filter((x) => !b.includes(x));
const rapat = (s) => s.replace(/\s+/g, " ").trim();

// --- 1. cakupan dua arah ----------------------------------------------------
const vm = baca("src/vm.c");
const nama = (re) => [...new Set([...vm.matchAll(re)].map((m) => m[1]))];
const bawaan = nama(/defineNative\("([a-z_0-9]+)"/g).filter((n) => !n.startsWith("_"));
const kelasGalat = nama(/defineErrorClass\("(\w+)"/g);
if (bawaan.length < 100 || kelasGalat.length < 15) {
    console.log("GAGAL: builtin/kelas galat tidak terbaca dari src/vm.c; pola pembacanya rusak");
    process.exit(1);
}
const global = katalog.entri.filter((e) => !e.modul);
const diKode = [...bawaan, ...kelasGalat, "argumen"];
const petunjuk = "tambahkan entrinya di website/referensi/katalog.json";
lapor(beda(diKode, global.map((e) => e.nama)).map((n) => `${n}: ada di src/vm.c, belum di katalog; ${petunjuk}`),
    `semua builtin dan kelas galat ada di katalog (${diKode.length})`);
lapor(beda(global.map((e) => e.nama), diKode).map((n) => `${n}: ada di katalog, tidak ada di src/vm.c`),
    "katalog tidak memuat builtin yang sudah tidak ada");

const berkasModul = fs.readdirSync(path.join(AKAR, "pustaka")).filter((f) => f.endsWith(".idk")).map((f) => f.slice(0, -4));
const terdaftar = [...katalog.modul.map((m) => m.nama), ...katalog.belum_tercakup.map((m) => m.nama), ...katalog.internal];
lapor([
    ...beda(berkasModul, terdaftar).map((m) => `pustaka/${m}.idk: ${petunjuk}, atau daftarkan di "belum_tercakup"`),
    ...beda(terdaftar, berkasModul).map((m) => `${m}: terdaftar di katalog, pustaka/${m}.idk tidak ada`),
    ...terdaftar.filter((m, i) => terdaftar.indexOf(m) !== i).map((m) => `${m}: terdaftar dua kali`),
], "setiap modul pustaka/ tercakup atau ditandai belum tercakup");

// --- 2. signature -----------------------------------------------------------
// Deklarasi tingkat atas sebuah modul. Parameter boleh terpecah ke beberapa
// baris; nilai bawaan yang memuat kurung akan membuat entrinya tidak cocok,
// bukan lolos diam-diam.
function deklarasi(modul) {
    const teks = baca(`pustaka/${modul}.idk`);
    const hasil = {};
    for (const m of teks.matchAll(/^fungsi (\w+)\(([^)]*)\)/gm)) hasil[m[1]] = { sig: `${m[1]}(${rapat(m[2])})`, metode: [] };
    for (const m of teks.matchAll(/^kelas (\w+)[^{\n]*\{(\}|[\s\S]*?^\})/gm)) {
        const isi = [...m[2].matchAll(/^    (\w+)\(([^)]*)\) \{/gm)].map((x) => [x[1], rapat(x[2])]);
        const init = isi.find((x) => x[0] === "init");
        hasil[m[1]] = { sig: init ? `${m[1]}(${init[1]})` : m[1],
            metode: isi.filter((x) => !x[0].startsWith("_") && x[0] !== "init").map((x) => `${x[0]}(${x[1]})`) };
    }
    for (const m of teks.matchAll(/^(?:variabel )?([A-Za-z]\w*)\s*=(?!=)/gm)) hasil[m[1]] = { sig: m[1], metode: [] };
    return Object.fromEntries(Object.entries(hasil).filter(([n]) => !n.startsWith("_")));
}
const salahSig = [];
for (const { nama: modul } of katalog.modul) {
    const kode = deklarasi(modul);
    const entri = katalog.entri.filter((e) => e.modul === modul);
    if (!Object.keys(kode).length) salahSig.push(`${modul}: tidak ada deklarasi terbaca`);
    beda(Object.keys(kode), entri.map((e) => e.nama)).forEach((n) => salahSig.push(`${modul}.${n}: belum di katalog`));
    for (const e of entri) {
        const k = kode[e.nama];
        if (!k) { salahSig.push(`${modul}.${e.nama}: tidak ada di pustaka/${modul}.idk`); continue; }
        if (k.sig !== e.signature) salahSig.push(`${modul}: katalog "${e.signature}", kode "${k.sig}"`);
        const metode = (e.metode || []).map((m) => m.signature);
        beda(k.metode, metode).forEach((m) => salahSig.push(`${modul}.${e.nama}: metode ${m} belum di katalog`));
        beda(metode, k.metode).forEach((m) => salahSig.push(`${modul}.${e.nama}: metode ${m} tidak cocok dengan kode`));
    }
}
lapor(salahSig, "signature modul dan metode kelas sama dengan pustaka/");

const TABEL = { stringMethods: "teks", listMethods: "daftar", tupleMethods: "tupel", setMethods: "himpunan", dictMethods: "kamus" };
const metodeDari = {};
for (const [tabel, jenis] of Object.entries(TABEL)) {
    const awal = vm.indexOf(`NativeMethod ${tabel}[]`);
    const isi = awal < 0 ? "" : vm.slice(awal, vm.indexOf("};", awal));
    for (const m of isi.matchAll(/\{"(\w+)"/g)) (metodeDari[m[1]] = metodeDari[m[1]] || []).push(jenis);
}
lapor(global.filter((e) => String(e.metode_dari || []) !== String(metodeDari[e.nama] || []))
    .map((e) => `${e.nama}: katalog [${e.metode_dari || []}], src/vm.c [${metodeDari[e.nama] || []}]`),
"bentuk metode (\"a\".huruf_besar()) sama dengan tabel di src/vm.c");

// "f(a, b[, c])" -> [2, 3]; "nilai..." berarti tanpa batas atas.
function batas(e) {
    const isi = e.signature.slice(e.signature.indexOf("(") + 1, -1);
    const pilihan = [...isi.matchAll(/\[([^\]]*)\]/g)].map((m) => m[1]).join(",");
    const hitung = (s) => s.split(",").filter((x) => x.trim() && !/=|\.\.\./.test(x)).length;
    const wajib = hitung(isi.replace(/\[[^\]]*\]/g, "").replace(/=\s*"[^"]*"/g, "="));
    return [wajib, /\.\.\./.test(isi) ? Infinity : wajib + hitung(pilihan)];
}

// Banyaknya argumen tiap pemanggilan nama(...) di kode contoh. Pemanggilan
// lewat titik (x.nama()) dilewati: penerimanya argumen pertama.
function argumenDi(kode, n) {
    const hasil = [];
    for (const m of kode.matchAll(new RegExp(`(?<![\\w.])${n}\\(`, "g"))) {
        let dalam = 0, koma = 0, ada = false, kutip = false;
        for (let i = m.index + m[0].length; i < kode.length; i++) {
            const c = kode[i];
            if (kutip) { if (c === "\\") i++; else if (c === '"') kutip = false; continue; }
            if (c === ")" && dalam === 0) { hasil.push(ada ? koma + 1 : 0); break; }
            if (c === '"') kutip = true;
            else if ("([{".includes(c)) dalam++;
            else if (")]}".includes(c)) dalam--;
            else if (c === "," && dalam === 0) koma++;
            if (c.trim()) ada = true;
        }
    }
    return hasil;
}
// indk menolak argumen berlebih maupun bertipe salah dengan kelas galat yang
// sama, jadi uji batas di bawah tidak melihat parameter yang lupa dicatat;
// contoh yang benar-benar berjalan melihatnya.
lapor(global.filter((e) => e.jenis === "fungsi" && e.nama !== "cetak").flatMap((e) => {
    const [min, maks] = batas(e);
    return argumenDi(e.contoh.kode.join("\n"), e.nama).filter((j) => j < min || j > maks)
        .map((j) => `${e.nama}: contohnya memakai ${j} argumen, signature ${e.signature}`);
}), "jumlah argumen di contoh sesuai signature");

// --- 3. isi ------------------------------------------------------------------
const slugs = katalog.entri.map(S);
const adaSlug = new Set(slugs);
const idKategori = katalog.kategori.map((k) => k.id);
const JENIS = ["fungsi", "kelas", "konstanta", "variabel"];
const salahIsi = slugs.filter((s, i) => slugs.indexOf(s) !== i).map((s) => `${s}: slug ganda`);
const duaBahasa = (o, di) => {
    if (!o || !["id", "en"].every((b) => typeof o[b] === "string" && o[b].trim())) salahIsi.push(`${di}: teks id/en tidak lengkap`);
};
for (const x of [...katalog.kategori, ...katalog.modul, ...katalog.belum_tercakup]) duaBahasa(x.judul || x.ringkas, x.id || x.nama);
for (const e of katalog.entri) {
    const s = S(e);
    const r = rute("#" + encodeURIComponent(s));
    if (r.jenis !== "entri" || r.nilai !== s) salahIsi.push(`${s}: slug bertabrakan dengan rute halaman`);
    if (!JENIS.includes(e.jenis)) salahIsi.push(`${s}: jenis "${e.jenis}" tidak dikenal`);
    if (!idKategori.includes(e.kategori)) salahIsi.push(`${s}: kategori "${e.kategori}" tidak ada`);
    if (!fs.existsSync(path.join(AKAR, e.sumber))) salahIsi.push(`${s}: sumber ${e.sumber} tidak ada`);
    duaBahasa(e.ringkas, s);
    for (const p of e.parameter || []) duaBahasa(p.ket, `${s} parameter ${p.nama}`);
    for (const x of [...(e.metode || []).map((m) => m.ringkas), ...(e.galat || []).map((g) => g.ket), ...(e.catatan || [])]) duaBahasa(x, s);
    if (e.kembali && e.kembali.ket) duaBahasa(e.kembali.ket, s);
    for (const g of e.galat || []) {
        if (!adaSlug.has(g.nama) && !adaSlug.has(`${e.modul}.${g.nama}`)) salahIsi.push(`${s}: galat ${g.nama} tidak dikenal`);
    }
    for (const t of e.terkait || []) if (!adaSlug.has(t) || t === s) salahIsi.push(`${s}: tautan mati ke #${t}`);
    // Setiap parameter yang tertulis di signature punya uraian, dan sebaliknya.
    if (e.jenis === "fungsi" || e.parameter) {
        const isi = e.signature.slice(e.signature.indexOf("(") + 1, -1).replace(/"[^"]*"/g, "");
        const diSig = [...new Set(isi.split(/[,[\]]/).map((x) => x.split("=")[0].replace("...", "").trim()).filter(Boolean))];
        const diUraian = [...new Set((e.parameter || []).map((p) => p.nama.replace("...", "")))];
        for (const x of [...beda(diSig, diUraian), ...beda(diUraian, diSig)]) salahIsi.push(`${s}: parameter ${x} tidak cocok antara signature dan uraian`);
    }
}
idKategori.filter((k) => !katalog.entri.some((e) => e.kategori === k)).forEach((k) => salahIsi.push(`kategori ${k} kosong`));
lapor(salahIsi, `slug unik, tautan antar-entri hidup, teks dua bahasa lengkap (${slugs.length} entri)`);

const js = baca("website/assets/referensi.js");
const html = baca("website/referensi/index.html");
const i18n = JSON.parse(baca("website/assets/i18n.json"));
const kunci = [...new Set([...js.matchAll(/["']((?:ref|docs|ui)_[a-z_]+)["']/g), ...html.matchAll(/\bt\('(\w+)'\)/g)].map((m) => m[1])
    .concat(JENIS.map((j) => "ref_jenis_" + j)))].filter((k) => k !== "ref_jenis_");
const salahTaut = [];
for (const k of kunci) for (const b of ["id", "en"]) if (!i18n[b][k]) salahTaut.push(`i18n.json ${b}: kunci ${k} tidak ada`);
beda(Object.keys(i18n.id), Object.keys(i18n.en)).concat(beda(Object.keys(i18n.en), Object.keys(i18n.id))).forEach((k) => salahTaut.push(`i18n.json: ${k} hanya ada di satu bahasa`));
for (const m of html.matchAll(/(?:href|src)="(?!https?:|#)([^"?#]+)/g)) {
    if (!fs.existsSync(path.join(WEB, "referensi", m[1]))) salahTaut.push(`referensi/index.html: ${m[1]} tidak ada`);
}
for (const f of ["index", "about", "author", "disclaimer", "docs", "playground/index"]) {
    if (!/href="(\.\.\/)?referensi\/"/.test(baca(`website/${f}.html`))) salahTaut.push(`${f}.html: tidak menautkan referensi/`);
}
// Tautan #ref dari panduan ke halaman ini juga harus hidup.
for (const f of fs.readdirSync(path.join(WEB, "panduan")).filter((x) => x.endsWith(".md"))) {
    for (const m of baca(`website/panduan/${f}`).matchAll(/\/referensi\/#([^)\s"]+)/g)) {
        const r = rute(m[1]);
        if (r.jenis === "entri" && !adaSlug.has(r.nilai)) salahTaut.push(`panduan/${f}: #${m[1]} tidak ada`);
    }
}
lapor(salahTaut, "berkas, navigasi, dan kunci i18n halaman lengkap");

const CARI = [["sort", "terurut"], ["TERURUT(", "terurut"], ["web.json", "web.json"], ["open file", "buka_berkas"], ["range", "rentang"]];
lapor([
    ...CARI.filter(([q, h]) => !cari(katalog, q)[0] || S(cari(katalog, q)[0]) !== h).map(([q, h]) => `"${q}" tidak menaruh ${h} di urutan pertama`),
    ...beda(slugs, slugs.filter((s) => cari(katalog, s).some((e) => S(e) === s))).map((s) => `${s}: tidak bisa dicari`),
    ...(cari(katalog, "  ").length || cari(katalog, "zzqx").length ? ["kueri kosong/ngawur memberi hasil"] : []),
    ...(indeksAZ(katalog).reduce((n, g) => n + g.entri.length, 0) === slugs.length ? [] : ["indeks A-Z tidak memuat semua entri"]),
], "pencarian dan indeks A-Z");

// --- 4. sejak versi ----------------------------------------------------------
function periksaSejak() {
    const git = (...a) => execFileSync("git", a, { cwd: AKAR, encoding: "utf8", maxBuffer: 1 << 26, stdio: ["ignore", "pipe", "ignore"] });
    let tag;
    try {
        // Klon dangkal hanya memuat sebagian tag, jadi "tag pertama"-nya salah.
        const dangkal = git("rev-parse", "--is-shallow-repository").trim() === "true";
        tag = dangkal ? [] : git("tag").split(/\s+/).filter((t) => /^v?\d+\.\d+\.\d+$/.test(t));
    } catch (e) { tag = []; }
    if (!tag.length) return console.log("  LEWAT sejak versi: riwayat tag git tidak lengkap");
    const angka = (t) => t.replace("v", "").split(".").map(Number);
    tag.sort((a, b) => { const x = angka(a), y = angka(b); return x[0] - y[0] || x[1] - y[1] || x[2] - y[2]; });
    const POLA = 'defineNative\\("|defineErrorClass\\("|"argumen"|^(fungsi|kelas|variabel) |^[A-Za-z][A-Za-z0-9_]* *=';
    const isi = tag.map((t) => {
        const h = {};
        let keluaran = "";
        try { keluaran = git("grep", "-E", POLA, t, "--", "src/vm.c", "pustaka/"); } catch (e) { if (e.status !== 1) throw e; }
        for (const l of keluaran.split("\n")) {
            const [, f, ...sisa] = l.split(":");
            if (f) h[f] = (h[f] || "") + sisa.join(":") + "\n";
        }
        return h;
    });
    const muncul = (e) => {
        const re = e.modul ? new RegExp(`^(fungsi ${e.nama}\\(|kelas ${e.nama}\\b|(variabel )?${e.nama}\\s*=)`, "m")
            : e.nama === "argumen" ? /"argumen"/ : new RegExp(`(defineNative|defineErrorClass)\\("${e.nama}"`);
        const i = isi.findIndex((h) => re.test(h[e.modul ? e.sumber : "src/vm.c"] || ""));
        return i < 0 ? null : tag[i].replace("v", "");
    };
    const salah = [];
    let menunggu = 0;
    for (const e of katalog.entri) {
        const v = muncul(e);
        if (v === e.sejak) continue;
        // Entri baru dikirim dengan null dan baru bisa diisi setelah tagnya
        // ada. Menggagalkannya di sini akan menahan rilis itu sendiri.
        if (e.sejak === null) { menunggu++; continue; }
        salah.push(`${S(e)}: katalog ${e.sejak}, tag pertama ${v || "belum ada"}`);
    }
    lapor(salah, `"sejak" sama dengan tag rilis pertama (${tag.length} tag)`);
    if (menunggu) console.log(`  CATAT ${menunggu} entri bertanda belum dirilis sudah ada di sebuah tag; isi "sejak"-nya`);
}
periksaSejak();

// --- 5. contoh ----------------------------------------------------------------
const indk = ["indk.exe", "indk"].map((f) => path.join(AKAR, f)).find((f) => fs.existsSync(f));
if (!indk) {
    console.log("GAGAL: indk belum dibangun; jalankan make dulu");
    process.exit(1);
}
const kerja = fs.mkdtempSync(path.join(os.tmpdir(), "indk_ref_"));
let urut = 0;
function jalankan(kode, masukan, opsi = []) {
    const dir = path.join(kerja, String(urut++));
    fs.mkdirSync(path.join(dir, "kerja"), { recursive: true });
    fs.writeFileSync(path.join(dir, "contoh.idk"), kode);
    return new Promise((selesai) => {
        // cwd sendiri: contoh menulis berkas dengan nama yang sama.
        const p = execFile(indk, [...opsi, path.join(dir, "contoh.idk")], { cwd: path.join(dir, "kerja"), timeout: 30000 }, (g, out, err) => {
            const teks = (x) => x.replace(/\r\n/g, "\n");
            selesai({ keluaran: teks(out), stderr: teks(err), kode: g ? (typeof g.code === "number" ? g.code : `mati (${g.signal || g.code})`) : 0 });
        });
        p.stdin.on("error", () => {});     // program selesai tanpa membaca stdin
        p.stdin.end(masukan || "");
    });
}
async function kumpulan(isi, fn) {
    const antre = isi.slice();
    await Promise.all(Array.from({ length: PEKERJA }, async () => { while (antre.length) await fn(antre.shift()); }));
}

async function periksaContoh() {
    const salah = [];
    await kumpulan(katalog.entri, async (e) => {
        const c = e.contoh;
        const s = S(e);
        const kode = c.kode.join("\n") + "\n";
        const dipakai = c.kode.some((b) => new RegExp(`\\b${e.nama}\\b`).test(b));
        if (!dipakai) salah.push(`${s}: contohnya tidak memakai ${e.nama}`);
        if (c.tidak_dijalankan) {
            // Butuh server luar: hanya dikompilasi, dan tidak boleh mengaku punya keluaran.
            if (!["id", "en"].every((b) => (c.tidak_dijalankan[b] || "").trim())) salah.push(`${s}: alasan tidak_dijalankan harus dua bahasa`);
            if (c.keluaran || c.stderr || c.kode_keluar || c.masukan) salah.push(`${s}: contoh yang tidak dijalankan tidak boleh memuat keluaran`);
            const k = await jalankan(kode, "", ["--dis"]);
            if (k.kode !== 0) salah.push(`${s}: contohnya tidak bisa dikompilasi: ${k.stderr}`);
            return;
        }
        const h = await jalankan(kode, (c.masukan || []).map((x) => x + "\n").join(""));
        const harap = { keluaran: c.keluaran.join("\n"), stderr: (c.stderr || []).join("\n"), kode: c.kode_keluar || 0 };
        for (const k of Object.keys(harap)) {
            const nyata = k === "kode" ? h[k] : h[k].replace(/\n$/, "");
            if (nyata !== harap[k]) salah.push(`${s} (${k}): harap ${JSON.stringify(harap[k])}, dapat ${JSON.stringify(nyata)}`);
        }
    });
    const lewat = katalog.entri.filter((e) => e.contoh.tidak_dijalankan).length;
    lapor(salah, `setiap contoh dijalankan dan keluarannya sama persis (${katalog.entri.length - lewat}; ${lewat} butuh server luar, hanya dikompilasi)`);
}

// jam() (clockNative) mengabaikan argumennya; perilaku lama, bukan kesalahan katalog.
const ABAIKAN_ARGUMEN = ["jam"];

// Satu argumen kurang dari minimum dan satu lebih dari maksimum harus ditolak.
async function periksaBatas() {
    const uji = [];
    for (const e of global.filter((x) => x.jenis === "fungsi" && !ABAIKAN_ARGUMEN.includes(x.nama))) {
        const [min, maks] = batas(e);
        if (min > 0) uji.push([e.nama, min - 1]);
        if (maks !== Infinity) uji.push([e.nama, maks + 1]);
    }
    const kode = uji.map(([n, j]) => `coba {\n    ${n}(${Array(j).fill("kosong").join(", ")})\n    cetak("DITERIMA ${n} ${j}")\n} kecuali galat { lewati }\n`);
    const potongan = [];                    // satu chunk dibatasi 256 konstanta
    while (kode.length) potongan.push(kode.splice(0, 20).join(""));
    const salah = [];
    await kumpulan(potongan, async (p) => {
        const h = await jalankan(p + 'cetak("tamat")\n');
        const baris = h.keluaran.split("\n").filter(Boolean);
        if (h.kode !== 0 || baris.pop() !== "tamat") salah.push(`uji batas argumen berhenti: ${h.kode} ${h.stderr}`);
        baris.forEach((b) => salah.push(`${b} argumen, di luar signature katalog`));
    });
    lapor(salah, `indk menolak jumlah argumen di luar signature (${uji.length} panggilan)`);
}

(async () => {
    try {
        await periksaBatas();
        await periksaContoh();
    } finally {
        fs.rmSync(kerja, { recursive: true, force: true });
    }
    process.exit(gagal);
})();
