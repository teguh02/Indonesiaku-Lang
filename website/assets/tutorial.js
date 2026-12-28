// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

/* =====================================================================
   Tutorial per topik. Urutan dari tutorial/daftar.json, isi tiap pelajaran
   dari tutorial/<id>.md.

   Bagian pertama murni (tanpa DOM) dan dipakai juga oleh tests/tutorial.js,
   supaya pagar kode dan rute yang diuji sama dengan yang dipakai halaman.
   ===================================================================== */
(function (akar) {
  "use strict";

  // 'indonesiaku berkas=rak.idk coba' -> { jenis, berkas: "rak.idk", coba: true }
  function atributBlok(info) {
    var kata = String(info || "").trim().split(/\s+/);
    return kata.slice(1).reduce(function (o, k) {
      var i = k.indexOf("=");
      o[i < 0 ? k : k.slice(0, i)] = i < 0 ? true : k.slice(i + 1);
      return o;
    }, { jenis: kata[0] || "text" });
  }

  function rute(hash) {
    var s = String(hash || "").replace(/^#/, "");
    return /^[a-z0-9-]*$/.test(s) ? s : "?";
  }

  var api = { atributBlok: atributBlok, rute: rute };
  if (typeof module === "object" && module.exports) { module.exports = api; return; }

  // ------------------------------------------------------------------ DOM
  var K = {
    tautan: "font-medium text-brand-700 underline-offset-4 hover:underline dark:text-brand-300",
    redup: "text-ink-3 dark:text-paper/60",
    garis: "border-ink/10 dark:border-white/10",
    tombol: "rounded-md border border-white/20 px-2.5 py-1 font-mono text-[11px] text-paper/80 transition hover:border-white/50 hover:text-paper"
  };
  var LABEL = { masukan: "tut_masukan", keluaran: "tut_keluaran", galat: "tut_galat", konsol: "tut_terminal", bash: "tut_terminal" };

  function el(tag, atribut) {
    var n = document.createElement(tag);
    Object.keys(atribut || {}).forEach(function (k) {
      if (k === "kelas") n.className = atribut[k];
      else if (k === "klik") n.addEventListener("click", atribut[k]);
      else if (atribut[k] !== null && atribut[k] !== undefined) n.setAttribute(k, atribut[k]);
    });
    for (var i = 2; i < arguments.length; i++) {
      [].concat(arguments[i]).forEach(function (a) { if (a) n.append(a); });
    }
    return n;
  }

  function mulai() {
    var utama = document.getElementById("tut-isi");
    var nav = document.getElementById("tut-nav");
    var panel = document.getElementById("tut-panel");
    var buka = document.getElementById("tut-buka");
    if (!utama || utama.dataset.siap) return;
    utama.dataset.siap = "1";

    var daftar = null;
    var urut = 0;                      // permintaan terbaru yang boleh menggambar
    var t = function (k) { return window.t18n(k); };
    var b = function (o) { return o[window.indkLang()] || o.id; };
    var semua = function () { return daftar.bab.flatMap(function (x) { return x.pelajaran; }); };
    var alamat = function (f) { return f + (window.indkVersi ? "?v=" + window.indkVersi : ""); };

    function ambil(f, jenis) {
      return fetch(alamat(f)).then(function (res) {
        if (!res.ok) throw new Error(f + ": " + res.status);
        return res[jenis]();
      });
    }

    // Anchor biasa: klik tengah, salin alamat dan tombol Kembali bekerja
    // sendiri. Senna dilewati karena tujuannya halaman yang sama.
    function tautan(id, isi, kelas, lain) {
      return el("a", Object.assign({ href: "#" + id, "data-senna-off": "", kelas: kelas || K.tautan }, lain), isi);
    }

    // ---- blok kode
    function tombolSalin(teks, nama) {
      var label = el("span", { "aria-live": "polite" }, t("ui_copy"));
      var timer;
      return el("button", { type: "button", "aria-label": t("ui_copy") + ": " + nama, kelas: K.tombol, klik: function () {
        window.indkSalinTeks(teks).then(function () {
          label.textContent = t("ui_copied");
          clearTimeout(timer);
          timer = setTimeout(function () { label.textContent = t("ui_copy"); }, 1500);
        });
      } }, label);
    }

    // Kode dititipkan lewat sessionStorage, bukan alamat, supaya tautan dari
    // luar tidak bisa mengisi editor. Playground membacanya sekali.
    function tombolCoba(kode, masukan) {
      return el("a", { href: "../playground/", kelas: K.tombol, klik: function () {
        try {
          sessionStorage.setItem("indk-titip-kode", JSON.stringify({ kode: kode, masukan: masukan || "" }));
        } catch (e) { /* mode privat: playground terbuka dengan kode bawaan */ }
      } }, t("tut_coba"));
    }

    function kartu(blok, sesudah) {
      var idk = blok.jenis === "indonesiaku";
      var nama = blok.berkas || (idk ? "program.idk" : LABEL[blok.jenis] ? t(LABEL[blok.jenis]) : blok.jenis);
      var c = el("code", { kelas: idk ? "language-indonesiaku" : "" }, blok.isi);
      if (idk && window.hljs && window.hljs.getLanguage("indonesiaku")) window.hljs.highlightElement(c);
      c.classList.add("!bg-transparent", "!p-0", "!overflow-visible");   // yang bergulir <pre>, bukan <code>
      var masukan = sesudah && sesudah.jenis === "masukan" ? sesudah.isi : "";
      var hasil = ["masukan", "keluaran", "galat"].indexOf(blok.jenis) >= 0;
      return el("div", { kelas: "not-prose overflow-hidden rounded-xl border border-ink/10 bg-night-2 text-paper dark:border-white/10 " + (hasil ? "mt-2 mb-5" : "my-4") },
        el("div", { kelas: "flex items-center gap-2 border-b border-white/10 px-4 py-2" },
          el("span", { kelas: "mr-auto font-mono text-[11px] text-paper/70" }, nama),
          blok.coba ? tombolCoba(blok.isi, masukan) : null,
          hasil ? null : tombolSalin(blok.jenis === "konsol" ? perintahSaja(blok.isi) : blok.isi, nama)),
        el("pre", { tabindex: "0", "aria-label": nama, role: "region", kelas: "overflow-x-auto px-4 py-3.5 font-mono text-[13px] leading-relaxed" }, c));
    }
    function perintahSaja(isi) {
      return isi.split("\n").filter(function (x) { return x.startsWith("$ "); })
        .map(function (x) { return x.slice(2); }).join("\n");
    }

    // Instance sendiri: marked global dipakai docs.html, dan halaman SPA
    // berbagi satu window.
    function render(md) {
      var blok = [];
      var m = new window.marked.Marked({ gfm: true, renderer: { code: function (kode, info) {
        blok.push(Object.assign(atributBlok(info), { isi: kode }));
        return '<div data-blok="' + (blok.length - 1) + '"></div>';
      } } });
      var wadah = el("div", { kelas: "prose prose-ink max-w-prose2 break-words dark:prose-invert prose-headings:tracking-tight prose-a:text-brand-700 dark:prose-a:text-brand-300 doc-body" });
      wadah.innerHTML = m.parse(md);              // berkas repo sendiri, bukan masukan pengguna
      wadah.querySelectorAll("[data-blok]").forEach(function (n) {
        var i = Number(n.dataset.blok);
        n.replaceWith(kartu(blok[i], blok[i + 1]));
      });
      wadah.querySelectorAll("a[href]").forEach(function (a) {
        var h = a.getAttribute("href");
        if (h.startsWith("#")) a.setAttribute("data-senna-off", "");
        if (/^https?:/.test(h)) { a.target = "_blank"; a.rel = "noopener"; }
      });
      wadah.querySelectorAll("summary").forEach(function (s) {
        s.className = "cursor-pointer rounded-lg border px-4 py-2.5 font-semibold transition hover:border-brand-600 " + K.garis;
      });
      return wadah;
    }

    // ---- halaman
    function judulHal(teks) {
      return el("h1", { id: "tut-judul", tabindex: "-1", kelas: "text-3xl font-extrabold tracking-tight outline-none" }, teks);
    }

    function halBeranda() {
      var nomor = 0;
      return [judulHal(t("tut_judul")),
        el("p", { kelas: "mt-3 max-w-prose2 leading-relaxed text-ink-2 dark:text-paper/75" }, t("tut_intro")),
        el("p", { kelas: "mt-5" }, tautan(semua()[0].id, t("tut_mulai") + " →", "inline-block rounded-full bg-brand-600 px-5 py-2.5 text-sm font-bold text-white transition hover:bg-brand-700"))]
        .concat(daftar.bab.map(function (bab) {
          return el("section", { kelas: "mt-10 grid gap-x-8 gap-y-3 border-t pt-5 md:grid-cols-[10rem_minmax(0,1fr)] " + K.garis },
            el("h2", { kelas: "text-base font-bold leading-snug" }, b(bab.judul)),
            el("ol", { kelas: "grid", start: String(nomor + 1) }, bab.pelajaran.map(function (p) {
              nomor++;
              return el("li", { kelas: "border-b last:border-0 " + K.garis }, tautan(p.id, [
                el("span", { kelas: "w-7 shrink-0 font-mono text-sm " + K.redup, "aria-hidden": "true" }, String(nomor)),
                el("span", {}, el("span", { kelas: "block font-bold" }, b(p.judul)),
                  el("span", { kelas: "block text-sm leading-relaxed text-ink-2 dark:text-paper/75" }, b(p.ringkas)))
              ], "flex gap-2 rounded-lg px-2 py-3 transition hover:bg-ink/[0.04] dark:hover:bg-white/5"));
            })));
        }));
    }

    function tetangga(p) {
      var s = semua(), i = s.indexOf(p);
      var satu = function (x, arah, kelas) {
        if (!x) return el("span");
        return tautan(x.id, [el("span", { kelas: "block text-xs " + K.redup }, t(arah)), el("span", { kelas: "block font-semibold" }, b(x.judul))],
          "block rounded-xl border px-4 py-3 text-sm transition hover:border-brand-600 " + K.garis + kelas);
      };
      return el("nav", { "aria-label": t("tut_urutan"), kelas: "mt-12 grid max-w-prose2 grid-cols-2 gap-3 border-t pt-6 " + K.garis },
        satu(s[i - 1], "tut_sebelum", ""), satu(s[i + 1], "tut_sesudah", " text-right"));
    }

    function halPelajaran(p, md) {
      var s = semua();
      var bab = daftar.bab.find(function (x) { return x.pelajaran.indexOf(p) >= 0; });
      var isi = render(md);
      var h1 = isi.querySelector("h1");
      h1.replaceWith(judulHal(b(p.judul)));
      return [
        el("nav", { "aria-label": t("tut_remah") }, el("ol", { kelas: "mb-4 flex flex-wrap gap-x-2 text-sm " + K.redup },
          el("li", {}, tautan("", t("tut_judul"))), el("li", { "aria-hidden": "true" }, "/"), el("li", {}, b(bab.judul)))),
        el("p", { kelas: "mb-2 font-mono text-[11px] font-bold uppercase tracking-[0.14em] " + K.redup },
          t("tut_pelajaran") + " " + (s.indexOf(p) + 1) + " / " + s.length),
        window.indkLang() === "en" ? el("p", { kelas: "mb-4 max-w-prose2 rounded-lg border px-3 py-2 text-sm " + K.garis }, t("tut_bahasa")) : null,
        isi, tetangga(p)
      ].filter(Boolean);
    }

    function halGalat(judul, rinci) {
      return [judulHal(judul), el("p", { kelas: "mt-3", role: "alert" }, rinci),
        el("p", { kelas: "mt-4" }, tautan("", t("tut_judul") + " →"))];
    }

    function gambarNav(aktif) {
      var nomor = 0;
      nav.replaceChildren.apply(nav, daftar.bab.map(function (bab) {
        return el("div", { kelas: "mb-4" },
          el("p", { kelas: "px-3 pb-1 font-mono text-[11px] font-bold uppercase tracking-[0.1em] " + K.redup }, b(bab.judul)),
          el("ol", { kelas: "grid gap-0.5" }, bab.pelajaran.map(function (p) {
            var on = p.id === aktif;
            nomor++;
            return el("li", {}, tautan(p.id, nomor + ". " + b(p.judul), "block rounded-lg px-3 py-2 text-sm font-medium transition " + (on
              ? "bg-brand-600 text-white"
              : "text-ink-2 hover:bg-ink/[0.04] hover:text-ink dark:text-paper/75 dark:hover:bg-white/5 dark:hover:text-paper"),
              { "aria-current": on ? "page" : null }));
          })));
      }));
    }

    function pasang(isi, judul, pindah) {
      utama.replaceChildren.apply(utama, isi);
      utama.removeAttribute("aria-busy");
      document.title = (judul ? judul + " — " : "") + t("tut_judul") + " — Indonesiaku";
      if (!pindah) return;
      window.scrollTo({ top: 0, behavior: "instant" });
      document.getElementById("tut-judul").focus({ preventScroll: true });   // pembaca layar tahu isinya berganti
    }

    function gambar(pindah) {
      if (!daftar || !utama.isConnected) return;
      var id = rute(location.hash);
      var p = semua().find(function (x) { return x.id === id; });
      var giliran = ++urut;
      gambarNav(id);
      if (!id) return pasang(halBeranda(), "", pindah);
      if (!p) return pasang(halGalat(t("tut_takada"), location.hash), t("tut_takada"), pindah);
      utama.setAttribute("aria-busy", "true");
      ambil(p.id + ".md", "text").then(function (md) {
        if (giliran === urut && utama.isConnected) pasang(halPelajaran(p, md), b(p.judul), pindah);
      }).catch(function (e) {
        if (giliran === urut && utama.isConnected) pasang(halGalat(t("docs_err_title"), e.message + ". " + t("docs_err_hint")), "", pindah);
      });
    }

    // Senna membuang #konten tanpa memberi tahu, jadi pendengar global
    // melepas dirinya sendiri begitu halaman ini tidak lagi terpasang.
    function dengar(sasaran, jenis, fn) {
      sasaran.addEventListener(jenis, function f(ev) {
        if (!utama.isConnected) return sasaran.removeEventListener(jenis, f);
        fn(ev);
      });
    }
    function setPanel(tampil) {
      panel.classList.toggle("hidden", !tampil);
      buka.setAttribute("aria-expanded", String(tampil));
    }

    dengar(window, "hashchange", function () { setPanel(false); gambar(true); });
    dengar(document.documentElement, "indk:lang", function () { gambar(false); });
    dengar(document.documentElement, "indk:i18n", function () { gambar(false); });
    dengar(document, "keydown", function (ev) {
      if (ev.key !== "Escape" || buka.getAttribute("aria-expanded") !== "true") return;
      setPanel(false);
      buka.focus();
    });
    buka.addEventListener("click", function () { setPanel(panel.classList.contains("hidden")); });
    // Hash adalah rute di halaman ini, jadi #tut-isi tidak boleh masuk alamat.
    document.getElementById("tut-loncat").addEventListener("click", function (ev) {
      ev.preventDefault();
      utama.focus();
    });

    ambil("daftar.json", "json").then(function (d) { daftar = d; gambar(!!location.hash); })
      .catch(function (e) { pasang(halGalat(t("docs_err_title"), e.message + ". " + t("docs_err_hint")), "", false); });
  }

  akar.indkTutorial = Object.assign({ mulai: mulai }, api);
})(typeof window === "object" ? window : this);
