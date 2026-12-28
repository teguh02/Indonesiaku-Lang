// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

/* =====================================================================
   Portal referensi API. Isi sepenuhnya dari referensi/katalog.json.

   Bagian pertama murni (tanpa DOM) dan dipakai juga oleh
   tests/referensi_api.js, supaya slug dan pencarian yang diuji sama
   dengan yang dipakai halaman. Isi katalog selalu dipasang lewat
   textContent, tidak pernah innerHTML.
   ===================================================================== */
(function (akar) {
  "use strict";

  // Modul bernama ruang (`impor web` lalu web.json). Tanpa awalan ini
  // web.json, web.teks dan berkas.sha256 bertabrakan dengan nama lain.
  function berawalan(katalog, modul) {
    var m = katalog.modul.find(function (x) { return x.nama === modul; });
    return !!m && m.impor === "impor " + modul;
  }

  function slug(katalog, e) {
    return e.modul && berawalan(katalog, e.modul) ? e.modul + "." + e.nama : e.nama;
  }

  // #terurut · #kategori/teks · #modul/web · #az · #az/K · (kosong)
  function rute(hash) {
    var s = String(hash || "").replace(/^#/, "");
    try { s = decodeURIComponent(s); } catch (e) { /* pakai apa adanya */ }
    if (!s) return { jenis: "beranda", nilai: "" };
    var m = s.match(/^(kategori|modul|az)(?:\/(.*))?$/);
    if (m && (m[2] || m[1] === "az")) return { jenis: m[1], nilai: m[2] || "" };
    return { jenis: "entri", nilai: s };
  }

  function skorKata(k, kata) {
    if (k.nama === kata || k.slug === kata) return 100;
    if (k.nama.startsWith(kata) || k.slug.startsWith(kata)) return 80;
    if (k.sinonim.indexOf(kata) >= 0) return 70;
    if (k.slug.includes(kata)) return 60;
    if (k.sinonim.some(function (s) { return s.includes(kata); })) return 40;
    if (k.metode.includes(kata)) return 30;
    return k.uraian.includes(kata) ? 10 : 0;
  }

  // Semua kata harus cocok. Uraian ID dan EN sama-sama dicari, jadi "sort"
  // dan "urutkan" menemukan hal yang sama dalam bahasa mana pun.
  function cari(katalog, kueri) {
    var kata = String(kueri).toLowerCase().replace(/\(\)?/g, " ").trim().split(/\s+/).filter(Boolean);
    if (!kata.length) return [];
    return katalog.entri
      .map(function (e, urut) {
        var k = {
          nama: e.nama.toLowerCase(),
          slug: slug(katalog, e).toLowerCase(),
          sinonim: (e.sinonim || []).map(function (s) { return s.toLowerCase(); }),
          metode: (e.metode || []).map(function (m) { return m.signature; }).join(" ").toLowerCase(),
          uraian: (e.ringkas.id + " " + e.ringkas.en).toLowerCase()
        };
        var frasa = kata.join(" ");
        var skor = k.sinonim.indexOf(frasa) >= 0 ? 70 : 0;
        var rinci = kata.map(function (w) { return skorKata(k, w); });
        if (rinci.every(Boolean)) skor = Math.max(skor, Math.min.apply(null, rinci));
        return { e: e, skor: skor, urut: urut };
      })
      .filter(function (x) { return x.skor > 0; })
      .sort(function (a, b) { return b.skor - a.skor || a.urut - b.urut; })
      .map(function (x) { return x.e; });
  }

  function indeksAZ(katalog) {
    var peta = {};
    katalog.entri.forEach(function (e) {
      var h = e.nama[0].toUpperCase();
      (peta[h] = peta[h] || []).push(e);
    });
    return Object.keys(peta).sort().map(function (h) {
      var isi = peta[h].slice().sort(function (a, b) {
        return a.nama.toLowerCase() < b.nama.toLowerCase() ? -1 : a.nama.toLowerCase() > b.nama.toLowerCase() ? 1 : 0;
      });
      return { huruf: h, entri: isi };
    });
  }

  var api = { slug: slug, rute: rute, cari: cari, indeksAZ: indeksAZ, berawalan: berawalan };
  if (typeof module === "object" && module.exports) { module.exports = api; return; }

  // ------------------------------------------------------------------ DOM
  var REPO = "https://github.com/teguh02/Indonesiaku-Lang/blob/main/";
  var K = {
    tautan: "font-medium text-brand-700 underline-offset-4 hover:underline dark:text-brand-300",
    redup: "text-ink-3 dark:text-paper/60",
    garis: "border-ink/10 dark:border-white/10",
    label: "font-mono text-[11px] font-bold uppercase tracking-[0.14em] text-ink-3 dark:text-paper/60",
    h2: "mt-10 text-xl font-bold tracking-tight",
    nama: "font-mono text-[13px]"
  };

  function el(tag, atribut) {
    var n = document.createElement(tag);
    Object.keys(atribut || {}).forEach(function (k) {
      if (atribut[k] === null || atribut[k] === undefined) return;
      if (k === "kelas") n.className = atribut[k];
      else if (k === "klik") n.addEventListener("click", atribut[k]);
      else n.setAttribute(k, atribut[k]);
    });
    for (var i = 2; i < arguments.length; i++) {
      [].concat(arguments[i]).forEach(function (a) {
        if (a !== null && a !== undefined && a !== "") n.append(a);
      });
    }
    return n;
  }

  // Tautan di dalam halaman: anchor biasa, jadi klik tengah, salin alamat
  // dan tombol Kembali bekerja tanpa penanganan khusus. Senna dilewati
  // karena tujuannya halaman yang sama.
  function tautan(tujuan, isi, kelas, lain) {
    return el("a", Object.assign({ href: "#" + tujuan, "data-senna-off": "", kelas: kelas || K.tautan }, lain), isi);
  }

  function mulai() {
    var utama = document.getElementById("ref-isi");
    var nav = document.getElementById("ref-nav");
    var kotak = document.getElementById("ref-cari");
    var status = document.getElementById("ref-status");
    var panel = document.getElementById("ref-panel");
    var buka = document.getElementById("ref-buka");
    if (!utama || utama.dataset.siap) return;
    utama.dataset.siap = "1";

    var katalog = null;
    var gagal = "";
    var t = function (k) { return window.t18n(k); };
    var b = function (o) { return o ? o[window.indkLang()] || o.id : ""; };
    var judulKategori = function (id) {
      return b(katalog.kategori.find(function (k) { return k.id === id; }).judul);
    };
    var S = function (e) { return slug(katalog, e); };

    function salin(ambil, nama) {
      var label = el("span", { "aria-live": "polite" }, t("ui_copy"));
      var timer;
      return el("button", {
        type: "button",
        "aria-label": t("ui_copy") + ": " + nama,
        kelas: "rounded-md border border-white/20 px-2.5 py-1 font-mono text-[11px] text-paper/80 transition hover:border-white/50 hover:text-paper",
        klik: function () {
          window.indkSalinTeks(ambil()).then(function () {
            label.textContent = t("ui_copied");
            clearTimeout(timer);
            timer = setTimeout(function () { label.textContent = t("ui_copy"); }, 1500);
          });
        }
      }, label);
    }

    function kode(judul, teks, sorot) {
      var c = el("code", { kelas: sorot ? "language-indonesiaku" : "" }, teks);
      if (sorot && window.hljs && window.hljs.getLanguage("indonesiaku")) window.hljs.highlightElement(c);
      c.classList.add("!bg-transparent", "!p-0", "!overflow-visible");   // yang bergulir <pre>, bukan <code>
      return el("div", { kelas: "mt-3 overflow-hidden rounded-xl border border-ink/10 bg-night-2 text-paper dark:border-white/10" },
        el("div", { kelas: "flex items-center justify-between gap-3 border-b border-white/10 px-4 py-2" },
          el("span", { kelas: "font-mono text-[11px] text-paper/60" }, judul),
          salin(function () { return teks; }, judul)),
        el("pre", { tabindex: "0", kelas: "overflow-x-auto px-4 py-3.5 font-mono text-[13px] leading-relaxed" }, c));
    }

    function baris(e) {
      return el("li", { kelas: "border-b " + K.garis },
        tautan(S(e), [
          el("span", { kelas: K.nama + " font-bold text-brand-700 dark:text-brand-300 sm:w-60 sm:shrink-0 [overflow-wrap:anywhere]" }, S(e)),
          el("span", { kelas: "text-sm text-ink-2 dark:text-paper/75" }, b(e.ringkas))
        ], "flex flex-col gap-0.5 px-2 py-2.5 transition hover:bg-ink/[0.04] dark:hover:bg-white/5 sm:flex-row sm:gap-4"));
    }
    function daftar(isi) { return el("ul", { kelas: "mt-5 border-t " + K.garis }, isi.map(baris)); }

    function judul(teks, kelas) {
      return el("h1", { id: "ref-judul", tabindex: "-1", kelas: "text-3xl font-extrabold tracking-tight outline-none [overflow-wrap:anywhere] " + (kelas || "") }, teks);
    }

    function remah(bagian) {
      var ol = el("ol", { kelas: "mb-4 flex flex-wrap items-center gap-x-2 text-sm " + K.redup });
      [[t("ref_judul"), ""]].concat(bagian).forEach(function (x, i, semua) {
        var akhir = i === semua.length - 1;
        ol.append(el("li", { kelas: "flex items-center gap-2" },
          i ? el("span", { "aria-hidden": "true" }, "/") : null,
          akhir ? el("span", { "aria-current": "page" }, x[0]) : tautan(x[1], x[0])));
      });
      return el("nav", { "aria-label": t("ref_remah") }, ol);
    }

    function halBeranda() {
      var h = [judul(t("ref_judul")),
        el("p", { kelas: "mt-3 max-w-prose2 leading-relaxed text-ink-2 dark:text-paper/75" }, t("ref_intro")),
        el("p", { kelas: "mt-3 text-sm" }, tautan("az", t("ref_az") + " →"))];
      katalog.kategori.forEach(function (k) {
        var isi = katalog.entri.filter(function (e) { return e.kategori === k.id; });
        h.push(el("section", { kelas: "mt-6 grid gap-x-8 gap-y-2 border-t pt-5 sm:grid-cols-[11rem_minmax(0,1fr)] " + K.garis },
          el("h2", { kelas: "text-base font-bold leading-snug" }, tautan("kategori/" + k.id, b(k.judul), "hover:text-brand-700 dark:hover:text-brand-300"),
            el("span", { kelas: "ml-2 font-mono text-xs font-normal " + K.redup }, String(isi.length))),
          el("ul", { kelas: "flex flex-wrap gap-x-4 gap-y-1" }, isi.map(function (e) {
            return el("li", {}, tautan(S(e), S(e), K.nama + " inline-block py-0.5 text-ink-2 underline-offset-4 hover:text-brand-700 hover:underline dark:text-paper/75 dark:hover:text-brand-300", { title: b(e.ringkas) }));
          }))));
      });
      h.push(el("h2", { kelas: K.h2 }, t("ref_modul_ada")),
        el("ul", { kelas: "mt-3 flex flex-wrap gap-x-5 gap-y-1" }, katalog.modul.map(function (m) {
          return el("li", {}, tautan("modul/" + m.nama, m.nama, K.nama + " " + K.tautan));
        })));
      if (katalog.belum_tercakup.length) h.push(
        el("h2", { kelas: K.h2 }, t("ref_belum")),
        el("p", { kelas: "mt-2 max-w-prose2 text-sm " + K.redup }, t("ref_belum_ket") + " ",
          el("a", { href: "../docs.html#panduan/07_PUSTAKA_STANDAR.md", kelas: K.tautan }, t("ref_panduan")), "."),
        el("ul", { kelas: "mt-4 grid gap-x-8 sm:grid-cols-2" }, katalog.belum_tercakup.map(function (m) {
          return el("li", { kelas: "flex gap-3 border-b py-2 text-sm " + K.garis },
            el("span", { kelas: K.nama + " w-32 shrink-0 font-bold" }, m.nama), el("span", { kelas: K.redup }, b(m.ringkas)));
        })));
      return h;
    }

    function halAZ(huruf) {
      var grup = indeksAZ(katalog);
      return [remah([[t("ref_az")]]), judul(t("ref_az")),
        el("nav", { "aria-label": t("ref_az"), kelas: "mt-5 flex flex-wrap gap-1.5" }, grup.map(function (g) {
          return tautan("az/" + g.huruf, g.huruf, "grid h-9 w-9 place-items-center rounded-lg border font-mono text-sm font-bold transition hover:border-brand-600 hover:text-brand-700 dark:hover:text-brand-300 " + K.garis,
            { "aria-current": g.huruf === huruf ? "true" : null });
        }))].concat(grup.map(function (g) {
        return el("section", { "aria-labelledby": "az-" + g.huruf },
          el("h2", { id: "az-" + g.huruf, tabindex: "-1", kelas: "outline-none " + K.h2 }, g.huruf), daftar(g.entri));
      }));
    }

    function halModul(nama) {
      var m = katalog.modul.find(function (x) { return x.nama === nama; });
      if (!m) return halTakAda("modul/" + nama);
      return [remah([[nama]]), judul(nama, "font-mono"),
        el("p", { kelas: "mt-3 text-ink-2 dark:text-paper/75" }, b(m.ringkas)),
        kode(t("ref_impor"), m.impor, true),
        daftar(katalog.entri.filter(function (e) { return e.modul === nama; }))];
    }

    function halKategori(id) {
      if (!katalog.kategori.some(function (k) { return k.id === id; })) return halTakAda("kategori/" + id);
      return [remah([[judulKategori(id)]]), judul(judulKategori(id)),
        daftar(katalog.entri.filter(function (e) { return e.kategori === id; }))];
    }

    function halTakAda(nama) {
      return [remah([[t("ref_takada")]]), judul(t("ref_takada")),
        el("p", { kelas: "mt-3" }, t("ref_takada_ket") + " ", el("code", { kelas: K.nama }, nama)),
        el("p", { kelas: "mt-4" }, tautan("", t("ref_judul") + " →"))];
    }

    // Uraian tersusun: [istilah, tipe, keterangan, catatan kecil]
    function uraian(isi) {
      return el("dl", { kelas: "mt-3 border-t " + K.garis }, isi.map(function (x) {
        return el("div", { kelas: "grid gap-x-6 gap-y-1 border-b py-3 sm:grid-cols-[13rem_minmax(0,1fr)] " + K.garis },
          el("dt", { kelas: K.nama + " font-bold [overflow-wrap:anywhere]" }, x.istilah,
            x.tipe ? el("span", { kelas: "block font-normal " + K.redup }, x.tipe) : null),
          el("dd", { kelas: "text-sm leading-relaxed text-ink-2 dark:text-paper/75" }, x.ket,
            x.kecil ? el("span", { kelas: "mt-1 block text-xs " + K.redup }, x.kecil) : null));
      }));
    }

    function tautanGalat(e, nama) {
      var ada = [e.modul + "." + nama, nama].find(function (s) {
        return katalog.entri.some(function (x) { return S(x) === s; });
      });
      return ada ? tautan(ada, nama) : nama;
    }

    function bagianContoh(e) {
      var c = e.contoh, h = [el("h2", { kelas: K.h2 }, t("ref_contoh")), kode("contoh.idk", c.kode.join("\n"), true)];
      // Contoh yang butuh server luar ditandai, bukan diberi keluaran karangan.
      if (c.tidak_dijalankan) return h.concat(el("p", { kelas: "mt-3 border-l-2 border-amber-500 pl-3 text-sm leading-relaxed text-ink-2 dark:text-paper/75" },
        t("ref_tak_dijalankan") + " " + b(c.tidak_dijalankan) + "."));
      if (c.masukan) h.push(kode(t("ref_masukan"), c.masukan.join("\n")));
      h.push(kode(t("ref_keluaran"), c.keluaran.join("\n")));
      if (c.stderr) h.push(kode("stderr", c.stderr.join("\n")));
      if (c.kode_keluar) h.push(el("p", { kelas: "mt-2 text-sm " + K.redup }, t("ref_kode_keluar") + " ", el("code", { kelas: K.nama }, String(c.kode_keluar))));
      return h;
    }

    function bagianRinci(e) {
      var h = [];
      var tambah = function (kunci, isi) { h.push(el("h2", { kelas: K.h2 }, t(kunci)), isi); };
      if (e.parameter) tambah("ref_parameter", uraian(e.parameter.map(function (p) {
        return { istilah: p.nama, tipe: p.tipe, ket: b(p.ket),
          kecil: p.bawaan !== undefined ? t("ref_bawaan") + " " + p.bawaan : p.wajib ? "" : t("ref_opsional") };
      })));
      if (e.kembali) tambah("ref_kembali", uraian([{ istilah: e.kembali.tipe, ket: b(e.kembali.ket) }]));
      if (e.galat) tambah("ref_galat", uraian(e.galat.map(function (g) {
        return { istilah: tautanGalat(e, g.nama), ket: b(g.ket) };
      })));
      if (e.metode) tambah("ref_metode", uraian(e.metode.map(function (m) {
        return { istilah: m.signature, ket: b(m.ringkas) };
      })));
      if (e.catatan) tambah("ref_catatan", el("ul", { kelas: "mt-3 list-disc space-y-2 pl-5 text-sm leading-relaxed text-ink-2 dark:text-paper/75" },
        e.catatan.map(function (c) { return el("li", {}, b(c)); })));
      return h;
    }

    function tetangga(e) {
      var isi = katalog.entri.filter(function (x) { return x.kategori === e.kategori; });
      var i = isi.indexOf(e), sebelum = isi[i - 1], sesudah = isi[i + 1];
      return el("nav", { "aria-label": judulKategori(e.kategori), kelas: "mt-12 flex justify-between gap-4 border-t pt-5 text-sm [overflow-wrap:anywhere] " + K.garis },
        sebelum ? tautan(S(sebelum), "← " + S(sebelum)) : el("span"),
        sesudah ? tautan(S(sesudah), S(sesudah) + " →", K.tautan + " text-right") : null);
    }

    function halEntri(s) {
      var e = katalog.entri.find(function (x) { return S(x) === s; });
      if (!e) return halTakAda(s);
      var modul = katalog.modul.find(function (m) { return m.nama === e.modul; });
      var awalan = S(e).slice(0, S(e).length - e.nama.length);
      var fakta = [t("ref_jenis_" + e.jenis),
        e.sejak ? t("ref_sejak") + " " + e.sejak : t("ref_belum_rilis")];
      var h = [remah([[judulKategori(e.kategori), "kategori/" + e.kategori], [S(e)]]),
        judul(S(e), "font-mono"),
        el("p", { kelas: "mt-2 " + K.label }, fakta.join(" · ")),
        el("p", { kelas: "mt-4 max-w-prose2 text-lg leading-relaxed" }, b(e.ringkas)),
        kode(t("ref_bentuk"), (modul ? modul.impor + "\n" : "") + awalan + e.signature, true)];
      if (e.metode_dari) h.push(el("p", { kelas: "mt-3 text-sm text-ink-2 dark:text-paper/75" },
        t("ref_metode_dari") + " ", el("code", { kelas: K.nama }, e.metode_dari.map(function (m) { return m + "." + e.nama + "(…)"; }).join(", "))));
      h = h.concat(bagianContoh(e), bagianRinci(e));
      if (e.terkait) h.push(el("h2", { kelas: K.h2 }, t("ref_terkait")),
        el("ul", { kelas: "mt-3 flex flex-wrap gap-x-5 gap-y-1" }, e.terkait.map(function (x) {
          return el("li", {}, tautan(x, x, K.nama + " " + K.tautan));
        })));
      h.push(el("p", { kelas: "mt-8 text-sm " + K.redup }, t("ref_sumber") + " ",
        el("a", { href: REPO + e.sumber, target: "_blank", rel: "noopener", kelas: K.tautan }, e.sumber + " ↗")), tetangga(e));
      return h;
    }

    function gambarNav(r) {
      var aktif = r.jenis === "entri"
        ? (katalog.entri.find(function (e) { return S(e) === r.nilai; }) || {}).kategori
        : r.jenis === "kategori" ? r.nilai : r.jenis === "az" ? "az" : "";
      var satu = function (tujuan, teks, on, jumlah) {
        return tautan(tujuan, [el("span", {}, teks), jumlah ? el("span", { kelas: "font-mono text-xs opacity-70" }, String(jumlah)) : null],
          "flex items-center justify-between gap-2 rounded-lg px-3 py-2 text-sm font-medium transition " + (on
            ? "bg-brand-600 text-white"
            : "text-ink-2 hover:bg-ink/[0.04] hover:text-ink dark:text-paper/75 dark:hover:bg-white/5 dark:hover:text-paper"),
          { "aria-current": on ? (r.jenis === "entri" ? "true" : "page") : null });
      };
      nav.replaceChildren(satu("az", t("ref_az"), aktif === "az"));
      katalog.kategori.forEach(function (k) {
        nav.append(satu("kategori/" + k.id, b(k.judul), aktif === k.id,
          katalog.entri.filter(function (e) { return e.kategori === k.id; }).length));
      });
    }

    function gambarCari() {
      var q = kotak.value.trim();
      var hasil = cari(katalog, q);
      status.textContent = hasil.length + " " + t("ref_hasil");
      utama.replaceChildren(
        el("h1", { kelas: "text-2xl font-extrabold tracking-tight [overflow-wrap:anywhere]" }, t("ref_hasil_untuk") + " “" + q + "”"),
        el("p", { kelas: "mt-1 text-sm " + K.redup }, hasil.length ? hasil.length + " " + t("ref_hasil") : t("ref_nihil")),
        daftar(hasil));
      // Jujur soal cakupan: "redis" bukan berarti tidak ada di Indonesiaku.
      var belum = katalog.belum_tercakup.filter(function (m) {
        return (m.nama + " " + m.ringkas.id + " " + m.ringkas.en).toLowerCase().includes(q.toLowerCase());
      });
      if (belum.length) utama.append(el("h2", { kelas: K.h2 }, t("ref_belum")), uraian(belum.map(function (m) {
        return { istilah: m.nama, ket: b(m.ringkas) };
      })));
    }

    // Tailwind CDN baru menyusun gaya setelah elemennya ada, jadi tinggi
    // halaman masih berubah sesaat sesudah digulir. Huruf ditahan di tempat
    // selama itu, dan dilepas begitu pembaca menggulir sendiri.
    function tahanGulir(sasaran) {
      var ke = function () { sasaran.scrollIntoView({ behavior: "instant" }); };
      var ulang = setInterval(ke, 200);
      var lepas = function () { clearInterval(ulang); };
      ke();
      var tunggu = function () { setTimeout(lepas, 2000); };
      if (document.readyState === "complete") tunggu();
      else window.addEventListener("load", tunggu, { once: true });
      ["wheel", "touchstart", "keydown", "mousedown"].forEach(function (j) {
        window.addEventListener(j, lepas, { once: true, passive: true });
      });
    }

    // Alamat berasal dari luar, jadi halamannya dipilih dengan perbandingan
    // tetap, bukan dengan memanggil metode yang namanya ikut dari alamat.
    function isiHalaman(r) {
      if (r.jenis === "beranda") return halBeranda();
      if (r.jenis === "az") return halAZ(r.nilai);
      if (r.jenis === "modul") return halModul(r.nilai);
      if (r.jenis === "kategori") return halKategori(r.nilai);
      return halEntri(r.nilai);
    }

    function gambar(pindah) {
      if (!utama.isConnected) return;   // katalog tiba setelah pembaca pindah halaman
      if (gagal) {
        utama.replaceChildren(judul(t("docs_err_title")), el("p", { kelas: "mt-3", role: "alert" }, gagal),
          el("p", { kelas: "mt-2 text-sm " + K.redup }, t("docs_err_hint")));
        return;
      }
      if (!katalog) return;
      var r = rute(location.hash);
      gambarNav(r);
      if (kotak.value.trim()) return gambarCari();
      status.textContent = "";
      utama.replaceChildren.apply(utama, isiHalaman(r));
      var h1 = document.getElementById("ref-judul");
      document.title = (r.jenis === "beranda" ? "" : h1.textContent + " — ") + t("ref_judul") + " — Indonesiaku";
      if (!pindah) return;
      var huruf = r.jenis === "az" && r.nilai ? document.getElementById("az-" + r.nilai) : null;
      window.scrollTo({ top: 0, behavior: "instant" });
      if (huruf) tahanGulir(huruf);
      (huruf || h1).focus({ preventScroll: true });   // pembaca layar tahu isinya berganti
    }

    // Senna membuang #konten tanpa memberi tahu, jadi pendengar global
    // melepas dirinya sendiri begitu halaman ini tidak lagi terpasang.
    function dengar(sasaran, jenis, fn) {
      sasaran.addEventListener(jenis, function f(ev) {
        if (!utama.isConnected) return sasaran.removeEventListener(jenis, f);
        fn(ev);
      });
    }
    function tutupPanel() { panel.classList.add("hidden"); buka.setAttribute("aria-expanded", "false"); }

    dengar(window, "hashchange", function () { kotak.value = ""; tutupPanel(); gambar(true); });
    dengar(document.documentElement, "indk:lang", function () { gambar(false); });
    dengar(document.documentElement, "indk:i18n", function () { gambar(!!location.hash); });   // sekali saat muat
    dengar(document, "keydown", function (ev) {
      if (ev.key !== "/" || ev.ctrlKey || ev.metaKey || ev.altKey) return;
      if (/^(INPUT|TEXTAREA|SELECT)$/.test(ev.target.tagName) || ev.target.isContentEditable) return;
      ev.preventDefault();
      kotak.focus();
    });
    // Klik pada tautan ke hash yang sedang aktif tidak memicu hashchange,
    // padahal hasil pencarian menutupi halamannya.
    [utama, nav].forEach(function (n) {
      n.addEventListener("click", function (ev) {
        var a = ev.target.closest('a[href^="#"]');
        if (a && a.hash === location.hash && kotak.value) { kotak.value = ""; tutupPanel(); gambar(true); }
      });
    });
    // Hash adalah rute di halaman ini, jadi #ref-isi tidak boleh masuk alamat.
    document.getElementById("ref-loncat").addEventListener("click", function (ev) {
      ev.preventDefault();
      utama.focus();
    });
    buka.addEventListener("click", function () {
      buka.setAttribute("aria-expanded", String(!panel.classList.toggle("hidden")));
    });
    kotak.addEventListener("input", function () { gambar(false); });
    kotak.addEventListener("keydown", function (ev) {
      if (ev.key === "Escape" && kotak.value) { ev.preventDefault(); kotak.value = ""; gambar(false); }
      if (!kotak.value.trim()) return;
      var pertama = utama.querySelector("li a");
      if (!pertama) return;
      if (ev.key === "ArrowDown") { ev.preventDefault(); pertama.focus(); }
      if (ev.key === "Enter") { ev.preventDefault(); pertama.click(); }
    });
    utama.addEventListener("keydown", function (ev) {
      if (!kotak.value.trim() || (ev.key !== "ArrowDown" && ev.key !== "ArrowUp")) return;
      var semua = Array.from(utama.querySelectorAll("li a")), i = semua.indexOf(document.activeElement);
      if (i < 0) return;
      ev.preventDefault();
      (semua[i + (ev.key === "ArrowDown" ? 1 : -1)] || (ev.key === "ArrowUp" ? kotak : semua[i])).focus();
    });

    fetch("katalog.json" + (window.indkVersi ? "?v=" + window.indkVersi : ""))
      .then(function (res) {
        if (!res.ok) throw new Error("katalog.json: " + res.status);
        return res.json();
      })
      .then(function (d) { katalog = d; gambar(!!location.hash); })
      .catch(function (e) { gagal = e.message; gambar(false); });
  }

  akar.indkReferensi = Object.assign({ mulai: mulai }, api);
})(typeof window === "object" ? window : this);
