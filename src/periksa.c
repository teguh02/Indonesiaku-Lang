// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

// `indk periksa --produksi`: simbol yang tidak terjangkau dari titik masuk.
//
// Alurnya: muat berkas dan semua yang diimpornya -> token -> simbol tingkat
// atas + pemakaian nama -> tandai yang terjangkau -> laporkan sisanya.
// Prinsipnya satu: bila ragu, diam. Setiap pendekatan di sini boleh membuat
// temuan terlewat, tidak boleh membuat simbol yang dipakai dilaporkan.
//
// Berkas proyek dikompilasi lebih dulu, jadi penjelajah token hanya melihat
// sumber yang sah.

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "compiler.h"
#include "periksa.h"
#include "scanner.h"
#include "sistem.h"
#include "vm.h"

// ---------------------------------------------------------------------------
// Memori: semua hidup sampai pemeriksaan selesai, lalu dibebaskan sekaligus.
// ---------------------------------------------------------------------------

typedef union Blok { union Blok* berikut; max_align_t rata; } Blok;
static Blok* blokPertama = NULL;

static void* pesan(size_t ukuran) {
    Blok* b = (Blok*)calloc(1, sizeof(Blok) + ukuran);
    if (b == NULL) {
        fprintf(stderr, "Memori habis saat memeriksa.\n");
        exit(70);
    }
    b->berikut = blokPertama;
    blokPertama = b;
    return b + 1;
}

static void bebaskanSemua(void) {
    while (blokPertama != NULL) {
        Blok* berikut = blokPertama->berikut;
        free(blokPertama);
        blokPertama = berikut;
    }
}

static char* salin(const char* teks, size_t panjang) {
    char* hasil = (char*)pesan(panjang + 1);
    memcpy(hasil, teks, panjang);
    return hasil;
}

static char* gabung(const char* format, ...) {
    va_list args;
    va_start(args, format);
    int n = vsnprintf(NULL, 0, format, args);
    va_end(args);
    char* hasil = (char*)pesan((size_t)n + 1);
    va_start(args, format);
    vsnprintf(hasil, (size_t)n + 1, format, args);
    va_end(args);
    return hasil;
}

#define LARIK(T) struct { T* d; int n, kap; }

static void* tumbuh(void* lama, int n, int* kap, size_t ukuran) {
    if (n < *kap) return lama;
    *kap = *kap < 8 ? 8 : *kap * 2;
    void* baru = pesan((size_t)*kap * ukuran);
    if (n > 0) memcpy(baru, lama, (size_t)n * ukuran);
    return baru;
}

#define TAMBAH(l, nilai) do { \
    (l).d = tumbuh((l).d, (l).n, &(l).kap, sizeof *(l).d); \
    (l).d[(l).n++] = (nilai); \
} while (0)

typedef LARIK(int) LarikInt;

static bool memuat(const LarikInt* l, int nilai) {
    for (int i = 0; i < l->n; i++) if (l->d[i] == nilai) return true;
    return false;
}

// ---------------------------------------------------------------------------
// Data
// ---------------------------------------------------------------------------

typedef struct {
    TokenType jenis;
    const char* teks;
    int panjang;
    int baris;
    int id;          // nama yang sudah diinternalkan (hanya TOKEN_IDENTIFIER)
    int pasangan;    // kurung lawan; -1 bila bukan kurung
    int induk;       // indeks kurung pembuka yang memuat token ini, atau -1
    bool deklarasi;  // nama yang dideklarasikan, bukan pemakaian
} Tk;

// Badan fungsi (parameter + lokal implisit K3) atau badan kelas.
typedef struct {
    int awal, akhir;   // indeks token: '(' atau '{' .. '}'
    int badan;         // '{'
    int induk;
    bool kelas;
    LarikInt nama;     // terikat di sini
    LarikInt global;   // `global x`
    LarikInt nonlokal; // `nonlokal x`
    LarikInt param;    // indeks token parameter
} Lingkup;

typedef enum { S_FUNGSI, S_KELAS, S_GLOBAL, S_MODUL, S_ANGGOTA } JenisSimbol;

typedef struct {
    JenisSimbol jenis;
    int berkas, id, baris, barisAkhir;
    int awal, akhir;       // rentang token (fungsi/kelas)
    int lingkup;           // fungsi: indeks Lingkup
    int modul;             // impor: berkas tujuan, atau -1
    int anggota;           // `dari m impor x`: id x
    int pakaiAwal, pakaiAkhir;
    int berikut;           // simbol lain bernama sama
    bool dekorator, dalamCoba;
    bool hidup;
    bool nilai;            // dipakai selain dipanggil langsung
    bool disebut;          // disebut, tetapi hanya oleh kode mati
    int langkah[2];        // penelusuran impor terakhir yang lewat sini (nama, nama.atribut)
} Simbol;

// Fungsi/kelas bersarang.
typedef struct { int nama, awal, akhir, lingkup; bool kelas, dekorator; } Bersarang;

typedef struct {
    int berkas, pemilik;   // simbol yang badannya memuat pemakaian ini, -1 = tingkat atas
    int id, atribut;       // `id` atau `id.atribut`
    bool panggil;          // langsung diikuti '('
} Pakai;

typedef struct { int modul; bool teks; } Kaitan;

typedef struct {
    const char* jalur;     // seperti yang dibuka
    const char* tampil;    // untuk laporan
    const char* nyata;     // absolut
    LARIK(Tk) tk;
    LARIK(Lingkup) lingkup;
    LARIK(Bersarang) bersarang;
    LARIK(Kaitan) kaitan;
    LarikInt abai;         // baris bertanda '# periksa: abai'
    bool sasaran;          // disebut di baris perintah sebagai berkas
    bool proyek;           // boleh dilaporkan
    bool standar;          // pustaka standar
    bool tandaPustaka, paket;
    bool program, jaga, efek, punyaUji, uji;
    bool diimpor;
    bool aplikasi;         // nama publiknya bukan API
    bool lolos;            // modulnya dipakai sebagai nilai
    bool terbuka;          // `impor "berkas"`-nya tidak ditemukan
} Berkas;

typedef struct { int berkas, baris, urutan; const char* pesan; const char* lokal; } Temuan;
typedef struct { const char* nyata; bool direktori; } Akar;

static struct {
    LARIK(Berkas) berkas;
    LARIK(Simbol) simbol;
    LARIK(Pakai) pakai;
    LARIK(Temuan) temuan;
    LARIK(Akar) akar;
    LarikInt antrean;
    int langkah;
    // Nama terinternalisasi.
    LARIK(const char*) nama;
    LarikInt simbolPertama;
    int* hash;
    int kapHash;
    // Matriks n x n: anggota[r][f] = f mengisi ruang nama r (r sendiri +
    // `impor "berkas"` berantai); seruang[a][b] = ada ruang nama yang memuat keduanya.
    uint8_t* anggota;
    uint8_t* seruang;
} P;

#define BERKAS(i) (P.berkas.d[i])
#define SIMBOL(i) (P.simbol.d[i])
#define ANGGOTA(r, f) (P.anggota[(size_t)(r) * (size_t)P.berkas.n + (size_t)(f)])
#define SERUANG(a, b) (P.seruang[(size_t)(a) * (size_t)P.berkas.n + (size_t)(b)])

static uint32_t hashNama(const char* teks, int panjang) {   // FNV-1a
    uint32_t h = 2166136261u;
    for (int i = 0; i < panjang; i++) h = (h ^ (uint8_t)teks[i]) * 16777619u;
    return h;
}

static int idNama(const char* teks, int panjang) {
    if ((P.nama.n + 1) * 2 > P.kapHash) {
        int kapBaru = P.kapHash < 256 ? 256 : P.kapHash * 2;
        int* baru = (int*)pesan(sizeof(int) * (size_t)kapBaru);   // 0 = kosong, id + 1
        for (int i = 0; i < P.nama.n; i++) {
            uint32_t h = hashNama(P.nama.d[i], (int)strlen(P.nama.d[i]));
            while (baru[h % (uint32_t)kapBaru] != 0) h++;
            baru[h % (uint32_t)kapBaru] = i + 1;
        }
        P.hash = baru;
        P.kapHash = kapBaru;
    }
    uint32_t h = hashNama(teks, panjang);
    for (;; h++) {
        int* slot = &P.hash[h % (uint32_t)P.kapHash];
        if (*slot == 0) {
            TAMBAH(P.nama, salin(teks, (size_t)panjang));
            TAMBAH(P.simbolPertama, -1);
            *slot = P.nama.n;
            return P.nama.n - 1;
        }
        const char* ada = P.nama.d[*slot - 1];
        if (strncmp(ada, teks, (size_t)panjang) == 0 && ada[panjang] == '\0') return *slot - 1;
    }
}

static const char* namaDari(int id) { return P.nama.d[id]; }
static bool berawalan(const char* teks, const char* awalan) {
    return strncmp(teks, awalan, strlen(awalan)) == 0;
}

// ---------------------------------------------------------------------------
// Jalur
// ---------------------------------------------------------------------------

static bool pemisah(char c) {
#ifdef _WIN32
    return c == '/' || c == '\\';
#else
    return c == '/';
#endif
}

static const char* namaBerkas(const char* jalur) {
    const char* akhir = jalur;
    for (const char* c = jalur; *c != '\0'; c++) if (pemisah(*c)) akhir = c + 1;
    return akhir;
}

// Direktori tanpa pemisah di ujung; "" bila tidak ada.
static char* direktoriDari(const char* jalur) {
    const char* nama = namaBerkas(jalur);
    return salin(jalur, nama > jalur ? (size_t)(nama - jalur - 1) : 0);
}

static bool akhiranIdk(const char* nama) {
    size_t n = strlen(nama);
    return n > 4 && strcmp(nama + n - 4, ".idk") == 0;
}

static const char* jalurTampil(const char* jalur) {
    char* t = salin(jalur, strlen(jalur));
#ifdef _WIN32
    for (char* c = t; *c != '\0'; c++) if (*c == '\\') *c = '/';
#endif
    return t[0] == '.' && t[1] == '/' ? t + 2 : t;
}

// Jalur absolut supaya satu berkas tidak dimuat dua kali lewat dua ejaan.
static const char* jalurNyata(const char* jalur) {
    Value arg = OBJ_VAL(copyString(jalur, (int)strlen(jalur)));
    push(arg);
    Value hasil = nativeFnJalurNyata(1, &arg);
    pop();
    const char* teks = IS_STRING(hasil) ? AS_CSTRING(hasil) : jalur;
    return salin(teks, strlen(teks));
}

static bool jalurSama(const char* a, const char* b) {
#ifdef _WIN32
    for (; *a != '\0' && *b != '\0'; a++, b++) {   // NTFS tidak membedakan huruf besar
        char x = *a >= 'A' && *a <= 'Z' ? (char)(*a + 32) : *a;
        char y = *b >= 'A' && *b <= 'Z' ? (char)(*b + 32) : *b;
        if (x != y) return false;
    }
    return *a == *b;
#else
    return strcmp(a, b) == 0;
#endif
}

// Bagian `jalur` di bawah direktori `akar`, atau NULL.
static const char* relatifTerhadap(const char* jalur, const char* akar) {
    size_t n = strlen(akar);
    if (strlen(jalur) <= n) return NULL;
    if (!jalurSama(salin(jalur, n), akar)) return NULL;
    if (n > 0 && pemisah(akar[n - 1])) return jalur + n;   // akar sistem berkas
    return pemisah(jalur[n]) ? jalur + n + 1 : NULL;
}

static bool komponenSama(const char* rel, const char* const* daftar) {
    for (const char* c = rel; *c != '\0';) {
        size_t n = 0;
        while (c[n] != '\0' && !pemisah(c[n])) n++;
        if (c[n] == '\0') return false;   // komponen terakhir = nama berkas
        for (int i = 0; daftar[i] != NULL; i++) {
            if (strlen(daftar[i]) == n && strncmp(c, daftar[i], n) == 0) return true;
        }
        c += n + 1;
    }
    return false;
}

// Berkas pustaka standar di sebelah interpreter, atau salinannya di `pustaka/`.
static bool berkasStandar(const char* nyata) {
    const char* nama = namaBerkas(nyata);
    char ada[700];
    if (!vmCariPustakaInterpreter(nama, ada, sizeof ada)) return false;
    return jalurSama(jalurNyata(ada), nyata) ||
           strcmp(namaBerkas(direktoriDari(nyata)), "pustaka") == 0;
}

// `nama = "..."` pertama di manifest direktori `akar`, atau NULL.
static const char* namaPaket(const char* akar) {
    char* isi = vmBacaSumber(gabung("%s/indonesiaku.toml", akar));
    if (isi == NULL) return NULL;
    const char* hasil = NULL;
    for (char* baris = strtok(isi, "\n"); baris != NULL && hasil == NULL; baris = strtok(NULL, "\n")) {
        char nama[128];
        if (sscanf(baris, " nama = \"%127[^\"]\"", nama) == 1) hasil = salin(nama, strlen(nama));
    }
    free(isi);
    return hasil;
}

static void nilaiLetak(Berkas* b) {
    static const char* const DIR_PAKET[] = { ".indk_paket", NULL };
    static const char* const DIR_UJI[] = { "uji", "tests", "test", "contoh", "examples", NULL };
    const char* nama = namaBerkas(b->nyata);
    b->standar = berkasStandar(b->nyata);
    for (int i = 0; i < P.akar.n; i++) {
        const char* rel = relatifTerhadap(b->nyata, P.akar.d[i].nyata);
        if (rel == NULL || komponenSama(rel, DIR_PAKET)) continue;
        if (!b->standar || P.akar.d[i].direktori) b->proyek = true;
        if (komponenSama(rel, DIR_UJI)) b->uji = true;
    }
    if (berawalan(nama, "uji_") || berawalan(nama, "test_")) b->uji = true;
}

static int tambahBerkas(const char* jalur) {
    const char* nyata = jalurNyata(jalur);
    for (int i = 0; i < P.berkas.n; i++) {
        if (jalurSama(BERKAS(i).nyata, nyata)) return i;
    }
    Berkas b = { .jalur = salin(jalur, strlen(jalur)), .tampil = jalurTampil(jalur), .nyata = nyata };
    nilaiLetak(&b);
    TAMBAH(P.berkas, b);
    return P.berkas.n - 1;
}

// ---------------------------------------------------------------------------
// Token
// ---------------------------------------------------------------------------

static bool pembuka(TokenType t) {
    return t == TOKEN_LEFT_PAREN || t == TOKEN_LEFT_BRACKET || t == TOKEN_LEFT_BRACE;
}
static bool penutup(TokenType t) {
    return t == TOKEN_RIGHT_PAREN || t == TOKEN_RIGHT_BRACKET || t == TOKEN_RIGHT_BRACE;
}

static void tambahToken(Berkas* b, TokenType jenis, const char* teks, int panjang, int baris) {
    Tk t = { .jenis = jenis, .teks = teks, .panjang = panjang, .baris = baris,
             .id = jenis == TOKEN_IDENTIFIER ? idNama(teks, panjang) : -1,
             .pasangan = -1, .induk = -1 };
    TAMBAH(b->tk, t);
}

// "# periksa: <perintah>" di awal komentar, diikuti akhir kata.
static bool arahan(Token t, const char* perintah) {
    const char* c = t.start;
    const char* akhir = t.start + t.length;
    while (c < akhir && (*c == '#' || *c == ' ' || *c == '\t')) c++;
    const char* const bagian[] = { "periksa:", perintah };
    for (int i = 0; i < 2; i++) {
        size_t n = strlen(bagian[i]);
        while (c < akhir && (*c == ' ' || *c == '\t')) c++;
        if ((size_t)(akhir - c) < n || memcmp(c, bagian[i], n) != 0) return false;
        c += n;
    }
    return c == akhir || *c == ' ' || *c == '\t' || *c == ',' || *c == '-' || *c == '(' || *c == '.';
}

static void pindai(Berkas* b);

// Token ekspresi di dalam f"...{ekspresi}..." disisipkan di antara kurung,
// supaya nama di sana terbaca seperti kode biasa.
static void pindaiFstring(Berkas* b, Token token) {
    const char* src = token.start + 2;
    int n = token.length - 3;
    for (int i = 0; i < n; i++) {
        if (src[i] == '\\') { i++; continue; }
        if (src[i] != '{') continue;
        if (i + 1 < n && src[i + 1] == '{') { i++; continue; }
        int awal = i + 1, dalam = 1, j = awal;
        char kutip = '\0';
        for (; j < n; j++) {
            char c = src[j];
            if (kutip != '\0') {
                if (c == '\\') j++;
                else if (c == kutip) kutip = '\0';
            } else if (c == '"' || c == '\'') kutip = c;
            else if (c == '{') dalam++;
            else if (c == '}' && --dalam == 0) break;
        }
        if (j >= n) return;
        ScannerState simpan = saveScanner();
        initScannerAt(salin(src + awal, (size_t)(j - awal)), token.line);
        tambahToken(b, TOKEN_LEFT_PAREN, "(", 1, token.line);
        pindai(b);
        tambahToken(b, TOKEN_RIGHT_PAREN, ")", 1, token.line);
        restoreScanner(simpan);
        i = j;
    }
}

static void pindai(Berkas* b) {
    bool abaiBerikut = false;
    for (;;) {
        Token t = scanToken();
        if (t.type == TOKEN_EOF) return;
        if (t.type == TOKEN_ERROR) continue;
        if (t.type == TOKEN_KOMENTAR) {
            if (arahan(t, "pustaka")) b->tandaPustaka = true;
            if (!arahan(t, "abai")) continue;
            Tk* lalu = b->tk.n > 0 ? &b->tk.d[b->tk.n - 1] : NULL;
            bool diUjungBaris = lalu != NULL && lalu->jenis != TOKEN_NEWLINE && lalu->baris == t.line;
            if (diUjungBaris) TAMBAH(b->abai, t.line);
            else abaiBerikut = true;
            continue;
        }
        if (abaiBerikut && t.type != TOKEN_NEWLINE) {
            TAMBAH(b->abai, t.line);
            abaiBerikut = false;
        }
        tambahToken(b, t.type, t.start, t.length, t.line);
        if (t.type == TOKEN_FSTRING) pindaiFstring(b, t);
    }
}

static void pasangkanKurung(Berkas* b) {
    LarikInt tumpukan = { 0 };
    for (int i = 0; i < b->tk.n; i++) {
        Tk* t = &b->tk.d[i];
        if (penutup(t->jenis) && tumpukan.n > 0) {
            int buka = tumpukan.d[--tumpukan.n];
            t->pasangan = buka;
            b->tk.d[buka].pasangan = i;
        }
        t->induk = tumpukan.n > 0 ? tumpukan.d[tumpukan.n - 1] : -1;
        if (pembuka(t->jenis)) TAMBAH(tumpukan, i);
    }
    // Hanya mungkin pada berkas luar yang rusak: anggap tertutup di akhir.
    while (tumpukan.n > 0) b->tk.d[tumpukan.d[--tumpukan.n]].pasangan = b->tk.n - 1;
}

static TokenType jenisDi(const Berkas* b, int i) {
    return i >= 0 && i < b->tk.n ? b->tk.d[i].jenis : TOKEN_EOF;
}

static bool awalPernyataan(const Berkas* b, int i) {
    TokenType lalu = jenisDi(b, i - 1);
    return i == 0 || lalu == TOKEN_NEWLINE || lalu == TOKEN_SEMICOLON ||
           lalu == TOKEN_LEFT_BRACE || lalu == TOKEN_RIGHT_BRACE;
}

// Indeks pertama setelah pernyataan yang mulai di `i` (kurung dilompati).
static int akhirPernyataan(const Berkas* b, int i) {
    while (i < b->tk.n) {
        TokenType t = b->tk.d[i].jenis;
        if (t == TOKEN_NEWLINE || t == TOKEN_SEMICOLON || t == TOKEN_RIGHT_BRACE) break;
        i = pembuka(t) ? b->tk.d[i].pasangan + 1 : i + 1;
    }
    return i;
}

static int cariKurawal(const Berkas* b, int i) {
    while (i < b->tk.n && jenisDi(b, i) != TOKEN_LEFT_BRACE) i++;
    return i;
}

// '}' yang menutup `badan`. Berkas luar tidak dikompilasi, jadi badannya
// bisa saja tidak ada.
static int tutupBadan(const Berkas* b, int badan) {
    return badan < b->tk.n ? b->tk.d[badan].pasangan : b->tk.n - 1;
}

// ---------------------------------------------------------------------------
// Simbol
// ---------------------------------------------------------------------------

static int tambahSimbol(int berkas, JenisSimbol jenis, int id, int baris) {
    Simbol s = { .jenis = jenis, .berkas = berkas, .id = id, .baris = baris, .barisAkhir = baris,
                 .awal = -1, .akhir = -1, .lingkup = -1, .modul = -1, .anggota = -1,
                 .berikut = P.simbolPertama.d[id] };
    TAMBAH(P.simbol, s);
    P.simbolPertama.d[id] = P.simbol.n - 1;
    return P.simbol.n - 1;
}

static int bukaLingkup(Berkas* b, int awal, int badan, int induk, bool kelas) {
    Lingkup l = { .awal = awal, .akhir = tutupBadan(b, badan), .badan = badan, .induk = induk, .kelas = kelas };
    TAMBAH(b->lingkup, l);
    return b->lingkup.n - 1;
}

// `buka` = '(' daftar parameter. Mengembalikan indeks lingkup barunya.
static int bukaFungsi(Berkas* b, int buka, int induk) {
    int tutup = b->tk.d[buka].pasangan;
    int l = bukaLingkup(b, buka, cariKurawal(b, tutup), induk, false);
    for (int i = buka + 1; i < tutup; i++) {
        Tk* t = &b->tk.d[i];
        TokenType lalu = jenisDi(b, i - 1);
        if (t->jenis != TOKEN_IDENTIFIER || t->induk != buka) continue;
        if (lalu != TOKEN_LEFT_PAREN && lalu != TOKEN_COMMA) continue;
        t->deklarasi = true;
        TAMBAH(b->lingkup.d[l].nama, t->id);
        TAMBAH(b->lingkup.d[l].param, i);
    }
    return l;
}

static bool memanggil(const Berkas* b, int awal, int akhir) {
    for (int i = awal; i < akhir; i++) {
        TokenType lalu = jenisDi(b, i - 1);
        if (jenisDi(b, i) == TOKEN_NAIKKAN) return true;
        if (jenisDi(b, i) == TOKEN_LEFT_PAREN && i > awal &&
            (lalu == TOKEN_IDENTIFIER || lalu == TOKEN_RIGHT_PAREN || lalu == TOKEN_RIGHT_BRACKET)) return true;
    }
    return false;
}

// Atribut dan dekorator di badan kelas dijalankan saat kelasnya dibuat;
// badan metodenya tidak.
static bool kelasMemanggil(const Berkas* b, int badan) {
    int akhir = tutupBadan(b, badan);
    for (int i = badan + 1; i < akhir; i++) {
        if (jenisDi(b, i) == TOKEN_AT) return true;
        if (jenisDi(b, i) != TOKEN_LEFT_PAREN) continue;
        int tutup = b->tk.d[i].pasangan;
        if (jenisDi(b, tutup + 1) == TOKEN_LEFT_BRACE) i = tutupBadan(b, tutup + 1);
        else if (memanggil(b, i - 1, i + 1)) return true;
    }
    return false;
}

static void catatDefinisi(int nb, int i, int lingkup, bool kelas, bool dekorator, bool tingkatAtas) {
    Berkas* b = &BERKAS(nb);
    int akhir = b->lingkup.d[lingkup].akhir;
    b->tk.d[i + 1].deklarasi = true;
    // Membuat kelas ini sudah menjalankan sesuatu, sama seperti dekorator.
    if (kelas && kelasMemanggil(b, b->lingkup.d[lingkup].badan)) dekorator = true;
    if (!tingkatAtas) {
        Bersarang s = { .nama = i + 1, .awal = i, .akhir = akhir, .lingkup = lingkup,
                        .kelas = kelas, .dekorator = dekorator };
        TAMBAH(b->bersarang, s);
        return;
    }
    int s = tambahSimbol(nb, kelas ? S_KELAS : S_FUNGSI, b->tk.d[i + 1].id, b->tk.d[i].baris);
    SIMBOL(s).awal = i;
    SIMBOL(s).akhir = akhir;
    SIMBOL(s).barisAkhir = akhir < b->tk.n ? b->tk.d[akhir].baris : b->tk.d[i].baris;
    SIMBOL(s).lingkup = lingkup;
    SIMBOL(s).dekorator = dekorator;
    if (!kelas && berawalan(namaDari(SIMBOL(s).id), "uji_")) b->punyaUji = true;
}

static bool dalamCoba(const Berkas* b, int i) {
    for (int k = b->tk.d[i].induk; k >= 0; k = b->tk.d[k].induk) {
        if (jenisDi(b, k - 1) == TOKEN_COBA) return true;
    }
    return false;
}

static int muatModul(int nb, const char* nama, bool teks) {
    const char* dir = direktoriDari(BERKAS(nb).jalur);
    char hasil[700];
    bool ada = teks ? vmCariBerkasImpor(nama, hasil, sizeof hasil)
                    : vmCariModul(nama, dir, hasil, sizeof hasil);
    if (!ada && teks) {
        // Saat jalan jalurnya relatif terhadap direktori kerja; pemeriksaan
        // boleh dijalankan dari tempat lain, jadi coba setiap direktori di atas
        // pengimpornya.
        for (const char* d = direktoriDari(BERKAS(nb).nyata); !ada && d[0] != '\0'; d = direktoriDari(d)) {
            const char* dekat = gabung("%s/%s", d, nama);
            ada = sistemAdaBerkas(dekat) && snprintf(hasil, sizeof hasil, "%s", dekat) < (int)sizeof hasil;
        }
    }
    if (!ada) {
        if (teks) BERKAS(nb).terbuka = true;
        if (BERKAS(nb).proyek) {
            fprintf(stderr, "catatan: modul '%s' yang diimpor %s tidak ditemukan; isinya tidak diperiksa\n",
                    nama, BERKAS(nb).tampil);
        }
        return -1;
    }
    int tujuan = tambahBerkas(hasil);   // dapat memindahkan larik berkas
    Kaitan k = { .modul = tujuan, .teks = teks };
    TAMBAH(BERKAS(nb).kaitan, k);
    if (tujuan != nb) BERKAS(tujuan).diimpor = true;
    return tujuan;
}

// Pernyataan impor yang mulai di `i`. Mengembalikan token terakhirnya.
static int catatImpor(int nb, int i) {
    // Token disalin per indeks: muatModul() memindahkan larik berkas.
    LARIK(Tk) tk = { 0 };
    int akhir = akhirPernyataan(&BERKAS(nb), i);
    for (int k = i; k < akhir; k++) {
        BERKAS(nb).tk.d[k].deklarasi = true;
        TAMBAH(tk, BERKAS(nb).tk.d[k]);
    }
    bool coba = dalamCoba(&BERKAS(nb), i);
    if (tk.n < 2) return akhir - 1;

    if (tk.d[1].jenis == TOKEN_STRING) {
        muatModul(nb, salin(tk.d[1].teks + 1, (size_t)(tk.d[1].panjang - 2)), true);
        return akhir - 1;
    }
    const char* nama = "";
    int k = 1;
    int idAkhir = -1;
    for (; k < tk.n && (tk.d[k].jenis == TOKEN_IDENTIFIER || tk.d[k].jenis == TOKEN_DOT); k++) {
        nama = gabung("%s%.*s", nama, tk.d[k].panjang, tk.d[k].teks);
        if (tk.d[k].jenis == TOKEN_IDENTIFIER) idAkhir = tk.d[k].id;
    }
    if (idAkhir < 0) return akhir - 1;
    int modul = muatModul(nb, nama, false);
    bool dari = tk.d[0].jenis == TOKEN_DARI;
    if (dari) k++;   // 'impor'

    // `impor m [sebagai a]` adalah satu ikatan; `dari` boleh beberapa.
    do {
        int asal = idAkhir;
        if (dari) {
            if (k >= tk.n || tk.d[k].jenis != TOKEN_IDENTIFIER) break;
            asal = tk.d[k++].id;
        }
        int ikatan = asal, baris = tk.d[k > 0 ? k - 1 : 0].baris;
        if (k + 1 < tk.n && tk.d[k].jenis == TOKEN_SEBAGAI) {
            ikatan = tk.d[k + 1].id;
            k += 2;
        }
        int s = tambahSimbol(nb, dari ? S_ANGGOTA : S_MODUL, ikatan, baris);
        SIMBOL(s).modul = modul;
        SIMBOL(s).anggota = asal;
        SIMBOL(s).dalamCoba = coba;
    } while (dari && k < tk.n && tk.d[k].jenis == TOKEN_COMMA && k++ >= 0);
    return akhir - 1;
}

// `global a, b` / `nonlokal a, b`.
static int catatLuar(Berkas* b, int i, int kini) {
    bool global = b->tk.d[i].jenis == TOKEN_GLOBAL;
    int k = i + 1;
    while (jenisDi(b, k) == TOKEN_IDENTIFIER) {
        b->tk.d[k].deklarasi = true;
        if (kini >= 0) {
            Lingkup* l = &b->lingkup.d[kini];
            if (global) TAMBAH(l->global, b->tk.d[k].id);
            else TAMBAH(l->nonlokal, b->tk.d[k].id);
        }
        if (jenisDi(b, k + 1) != TOKEN_COMMA) break;
        k += 2;
    }
    return k;
}

static bool simbolGlobalAda(int nb, int id) {
    for (int s = P.simbolPertama.d[id]; s >= 0; s = SIMBOL(s).berikut) {
        if (SIMBOL(s).berkas == nb && SIMBOL(s).jenis == S_GLOBAL) return true;
    }
    return false;
}

// Lintasan pertama: lingkup, definisi, impor, dan nama yang terikat.
static void kumpulkanSimbol(int nb) {
    LarikInt kandidat = { 0 };      // token `x = ...` tingkat atas
    LarikInt lokalBlok = { 0 };     // `variabel x` di dalam blok tingkat atas
    bool dekorator = false;
    int kini = -1;
    for (int i = 0; i < BERKAS(nb).tk.n; i++) {
        Berkas* b = &BERKAS(nb);
        while (kini >= 0 && i > b->lingkup.d[kini].akhir) kini = b->lingkup.d[kini].induk;
        Tk* t = &b->tk.d[i];
        TokenType lanjut = jenisDi(b, i + 1);
        switch (t->jenis) {
            case TOKEN_AT:
                if (awalPernyataan(b, i)) dekorator = true;
                break;
            case TOKEN_FUNGSI: {
                bool bernama = lanjut == TOKEN_IDENTIFIER;
                int buka = bernama ? i + 2 : i + 1;
                if (jenisDi(b, buka) != TOKEN_LEFT_PAREN) break;
                int l = bukaFungsi(b, buka, kini);
                if (bernama) {
                    catatDefinisi(nb, i, l, false, dekorator, kini < 0 && t->induk < 0);
                    dekorator = false;
                }
                kini = l;
                break;
            }
            case TOKEN_KELAS: {
                if (lanjut != TOKEN_IDENTIFIER) break;
                int badan = cariKurawal(b, i);
                int l = bukaLingkup(b, badan, badan, kini, true);
                catatDefinisi(nb, i, l, true, false, kini < 0 && t->induk < 0);
                kini = l;
                break;
            }
            case TOKEN_VARIABEL:
                if (lanjut != TOKEN_IDENTIFIER) break;
                b->tk.d[i + 1].deklarasi = true;
                if (kini >= 0) break;
                if (t->induk < 0) TAMBAH(kandidat, i + 1);
                else TAMBAH(lokalBlok, b->tk.d[i + 1].id);
                break;
            case TOKEN_GLOBAL: case TOKEN_NONLOKAL:
                i = catatLuar(b, i, kini);
                break;
            case TOKEN_IMPOR: case TOKEN_DARI:
                i = catatImpor(nb, i);
                break;
            case TOKEN_IDENTIFIER: {
                if (!awalPernyataan(b, i)) break;
                bool badanKelas = kini >= 0 && b->lingkup.d[kini].kelas;
                if (badanKelas) {
                    if (lanjut != TOKEN_LEFT_PAREN || t->induk != b->lingkup.d[kini].badan) break;
                    t->deklarasi = true;                      // metode
                    dekorator = false;
                    kini = bukaFungsi(b, i + 1, kini);
                } else if (lanjut == TOKEN_EQUAL) {
                    if (kini >= 0) TAMBAH(b->lingkup.d[kini].nama, t->id);   // K3
                    else TAMBAH(kandidat, i);
                }
                break;
            }
            default: break;
        }
    }
    for (int k = 0; k < kandidat.n; k++) {
        Tk* t = &BERKAS(nb).tk.d[kandidat.d[k]];
        if (simbolGlobalAda(nb, t->id)) continue;
        if (t->induk >= 0 && memuat(&lokalBlok, t->id)) continue;
        tambahSimbol(nb, S_GLOBAL, t->id, t->baris);
    }
}

static bool terikatLokal(const Berkas* b, int kini, int id) {
    for (int l = kini; l >= 0; l = b->lingkup.d[l].induk) {
        const Lingkup* g = &b->lingkup.d[l];
        if (g->kelas) continue;
        if (memuat(&g->global, id)) return false;
        if (memuat(&g->nonlokal, id)) continue;
        if (memuat(&g->nama, id)) return true;
    }
    return false;
}

// Token `i` membaca sebuah nama (bukan mendeklarasikan atau menimpanya).
static bool membacaNama(const Berkas* b, int i) {
    return jenisDi(b, i) == TOKEN_IDENTIFIER && !b->tk.d[i].deklarasi &&
           jenisDi(b, i - 1) != TOKEN_DOT && jenisDi(b, i + 1) != TOKEN_EQUAL;
}

// Lintasan kedua: siapa memakai nama apa. simbolAwal = simbol pertama berkas ini.
static void kumpulkanPakai(int nb, int simbolAwal) {
    Berkas* b = &BERKAS(nb);
    LarikInt definisi = { 0 };   // fungsi/kelas tingkat atas, urut token
    for (int s = simbolAwal; s < P.simbol.n; s++) {
        if (SIMBOL(s).berkas == nb && SIMBOL(s).awal >= 0) TAMBAH(definisi, s);
    }
    int kini = -1, lingkupBerikut = 0, d = 0;
    if (definisi.n > 0) SIMBOL(definisi.d[0]).pakaiAwal = P.pakai.n;
    for (int i = 0; i < b->tk.n; i++) {
        while (kini >= 0 && i > b->lingkup.d[kini].akhir) kini = b->lingkup.d[kini].induk;
        while (lingkupBerikut < b->lingkup.n && b->lingkup.d[lingkupBerikut].awal <= i) {
            kini = lingkupBerikut++;
        }
        while (d < definisi.n && i > SIMBOL(definisi.d[d]).akhir) {
            SIMBOL(definisi.d[d++]).pakaiAkhir = P.pakai.n;
        }
        bool dalamDefinisi = d < definisi.n && i >= SIMBOL(definisi.d[d]).awal;
        if (dalamDefinisi && i == SIMBOL(definisi.d[d]).awal) {
            SIMBOL(definisi.d[d]).pakaiAwal = P.pakai.n;
        }
        if (!membacaNama(b, i) || terikatLokal(b, kini, b->tk.d[i].id)) continue;
        bool titik = jenisDi(b, i + 1) == TOKEN_DOT && jenisDi(b, i + 2) == TOKEN_IDENTIFIER;
        Pakai p = { .berkas = nb, .pemilik = dalamDefinisi ? definisi.d[d] : -1,
                    .id = b->tk.d[i].id, .atribut = titik ? b->tk.d[i + 2].id : -1,
                    .panggil = jenisDi(b, titik ? i + 3 : i + 1) == TOKEN_LEFT_PAREN };
        TAMBAH(P.pakai, p);
    }
    for (; d < definisi.n; d++) SIMBOL(definisi.d[d]).pakaiAkhir = P.pakai.n;
}

// Apa yang dikerjakan kode tingkat atas: `program` = menjalankan sesuatu,
// `efek` = memuatnya saja sudah dapat mengubah keadaan.
static void nilaiTingkatAtas(Berkas* b) {
    for (int i = 0; i < b->tk.n;) {
        TokenType t = b->tk.d[i].jenis;
        int akhir = akhirPernyataan(b, i);
        if (akhir == i) { i++; continue; }
        TokenType lanjut = jenisDi(b, i + 1);
        bool definisi = t == TOKEN_KELAS || (t == TOKEN_FUNGSI && lanjut == TOKEN_IDENTIFIER);
        if (definisi) {
            // Nilai bawaan parameter boleh memuat '{', jadi lompati '(...)'.
            int daftar = t == TOKEN_FUNGSI && jenisDi(b, i + 2) == TOKEN_LEFT_PAREN
                       ? b->tk.d[i + 2].pasangan : i;
            int badan = cariKurawal(b, daftar);
            akhir = tutupBadan(b, badan) + 1;
            if (t == TOKEN_KELAS && kelasMemanggil(b, badan)) b->efek = true;
        } else if (t == TOKEN_AT) {
            b->efek = true;
        } else if (t == TOKEN_JIKA && lanjut == TOKEN_IDENTIFIER &&
                   strcmp(namaDari(b->tk.d[i + 1].id), "__nama__") == 0) {
            b->jaga = true;
        } else if (t != TOKEN_IMPOR && t != TOKEN_DARI) {
            // Selain `x = nilai` tanpa panggilan, pernyataan apa pun (mis.
            // `m.d[0] = 1`) dianggap dapat mengubah keadaan modul lain.
            bool penugasan = t == TOKEN_VARIABEL ||
                             (t == TOKEN_IDENTIFIER && (lanjut == TOKEN_EQUAL || lanjut == TOKEN_COMMA));
            bool panggil = memanggil(b, i, akhir);
            if (panggil || !(penugasan || t == TOKEN_STRING || t == TOKEN_LEWATI)) b->efek = true;
            // Pustaka lazim mengisi tabelnya lewat `untuk`; itu belum program.
            if (panggil && !penugasan && t != TOKEN_UNTUK) b->program = true;
        }
        i = akhir;
    }
}

// ---------------------------------------------------------------------------
// Memuat berkas
// ---------------------------------------------------------------------------

static void laporkan(int berkas, int baris, const char* pesanTemuan) {
    Temuan t = { .berkas = berkas, .baris = baris, .urutan = P.temuan.n, .pesan = pesanTemuan };
    TAMBAH(P.temuan, t);
}

// Linter lama, per berkas. false = galat sintaks (sudah dicetak kompilator).
static bool periksaLokal(int nb, const char* sumber) {
    compilerSetLint(true);
    bool sah = compile(sumber) != NULL;
    compilerSetLint(false);
    if (!sah) {
        fprintf(stderr, "Tidak dapat memeriksa '%s': galat sintaks di atas.\n", BERKAS(nb).tampil);
        return false;
    }
    for (int i = 0; i < compilerLintCount(); i++) {
        int baris;
        const char* nama = compilerLintAt(i, &baris);
        laporkan(nb, baris, gabung("variabel lokal '%s' tidak pernah dipakai; "
                                   "hapus, atau awali namanya dengan '_'", nama));
        P.temuan.d[P.temuan.n - 1].lokal = salin(nama, strlen(nama));
    }
    return true;
}

static bool muatBerkas(int nb) {
    char* mentah = vmBacaSumber(BERKAS(nb).jalur);
    if (mentah == NULL && BERKAS(nb).diimpor && !BERKAS(nb).sasaran) {
        fprintf(stderr, "catatan: '%s' tidak dapat dibaca; isinya tidak diperiksa\n", BERKAS(nb).tampil);
        return true;
    }
    if (mentah == NULL) {
        fprintf(stderr, "Tidak dapat membaca '%s'.\n", BERKAS(nb).tampil);
        return false;
    }
    char* sumber = salin(mentah, strlen(mentah));
    free(mentah);
    if (BERKAS(nb).proyek && !periksaLokal(nb, sumber)) return false;

    scannerKeepComments(true);
    initScanner(sumber);
    pindai(&BERKAS(nb));
    scannerKeepComments(false);
    pasangkanKurung(&BERKAS(nb));
    int simbolAwal = P.simbol.n;
    kumpulkanSimbol(nb);
    kumpulkanPakai(nb, simbolAwal);
    nilaiTingkatAtas(&BERKAS(nb));
    return true;
}

static bool telusuriDirektori(const char* dir) {
    Value arg = OBJ_VAL(copyString(dir, (int)strlen(dir)));
    push(arg);
    Value isi = nativeFnIsiDirektori(1, &arg);
    pop();
    if (!IS_LIST(isi)) {
        fprintf(stderr, "Tidak dapat membaca direktori '%s'.\n", dir);
        return false;
    }
    push(isi);
    bool sukses = true;
    for (int i = 0; i < AS_LIST(isi)->items.count && sukses; i++) {
        const char* nama = AS_CSTRING(AS_LIST(isi)->items.values[i]);
        if (nama[0] == '.') continue;
        const char* anak = strcmp(dir, ".") == 0 ? salin(nama, strlen(nama))
                         : gabung(pemisah(dir[strlen(dir) - 1]) ? "%s%s" : "%s/%s", dir, nama);
        int jenis = sistemJenisTanpaTautan(anak);
        if (jenis == SISTEM_JALUR_DIREKTORI) sukses = telusuriDirektori(anak);
        else if (jenis == SISTEM_JALUR_BERKAS && akhiranIdk(nama)) tambahBerkas(anak);
    }
    pop();
    return sukses;
}

// Akar proyek sebuah titik masuk: direktori ber-indonesiaku.toml terdekat di
// atasnya, atau direktorinya sendiri.
static const char* akarProyek(const char* nyata) {
    const char* sendiri = direktoriDari(nyata);
    for (const char* dir = sendiri; dir[0] != '\0'; dir = direktoriDari(dir)) {
        if (sistemAdaBerkas(gabung("%s/indonesiaku.toml", dir))) return dir;
    }
    return sendiri;
}

// Berkas masuk paket diimpor proyek lain, jadi nama publiknya API.
static void tandaiPaket(const char* akar) {
    const char* nama = namaPaket(akar);
    if (nama == NULL) return;
    const char* masuk = jalurNyata(gabung("%s/%s.idk", akar, nama));
    for (int i = 0; i < P.berkas.n; i++) {
        if (jalurSama(BERKAS(i).nyata, masuk)) BERKAS(i).paket = true;
    }
}

static int muatSasaran(int jumlah, const char* const* sasaran) {
    // Semua akar dicatat dulu: letak berkas dinilai terhadap semuanya.
    for (int i = 0; i < jumlah; i++) {
        const char* nyata = jalurNyata(sasaran[i]);
        int jenis = sistemJenisTanpaTautan(nyata);
        if (jenis != SISTEM_JALUR_BERKAS && jenis != SISTEM_JALUR_DIREKTORI) {
            fprintf(stderr, "Jalur '%s' tidak ada.\n", sasaran[i]);
            return 66;
        }
        bool direktori = jenis == SISTEM_JALUR_DIREKTORI;
        Akar a = { .nyata = direktori ? nyata : akarProyek(nyata), .direktori = direktori };
        TAMBAH(P.akar, a);
    }
    for (int i = 0; i < jumlah; i++) {
        if (P.akar.d[i].direktori) {
            if (!telusuriDirektori(sasaran[i])) return 66;
            continue;
        }
        int nb = tambahBerkas(sasaran[i]);
        BERKAS(nb).sasaran = BERKAS(nb).proyek = true;
    }
    if (P.berkas.n == 0) {
        fprintf(stderr, "Tidak ada berkas .idk yang dapat diperiksa.\n");
        return 66;
    }
    bool sukses = true;
    for (int i = 0; i < P.berkas.n; i++) {   // tumbuh selama impor ditelusuri
        if (!muatBerkas(i)) sukses = false;
    }
    for (int i = 0; i < jumlah; i++) {
        if (P.akar.d[i].direktori) tandaiPaket(P.akar.d[i].nyata);
    }
    return sukses ? 0 : 65;
}

// ---------------------------------------------------------------------------
// Ruang nama, dan mana aplikasi mana pustaka
// ---------------------------------------------------------------------------

// Semua berkas yang dicapai dari `akar` lewat kaitan (hanya teks, atau semua).
static LarikInt jangkauan(int akar, bool hanyaTeks) {
    LarikInt hasil = { 0 };
    uint8_t* sudah = (uint8_t*)pesan((size_t)P.berkas.n);
    sudah[akar] = 1;
    TAMBAH(hasil, akar);
    for (int i = 0; i < hasil.n; i++) {
        Berkas* b = &BERKAS(hasil.d[i]);
        for (int k = 0; k < b->kaitan.n; k++) {
            int m = b->kaitan.d[k].modul;
            if (sudah[m] || (hanyaTeks && !b->kaitan.d[k].teks)) continue;
            sudah[m] = 1;
            TAMBAH(hasil, m);
        }
    }
    return hasil;
}

static void susunRuangNama(void) {
    size_t n = (size_t)P.berkas.n;
    P.anggota = (uint8_t*)pesan(n * n);
    P.seruang = (uint8_t*)pesan(n * n);
    for (int r = 0; r < P.berkas.n; r++) {
        LarikInt isi = jangkauan(r, true);
        for (int i = 0; i < isi.n; i++) ANGGOTA(r, isi.d[i]) = 1;
        for (int i = 0; i < isi.n; i++) {
            for (int j = 0; j < isi.n; j++) SERUANG(isi.d[i], isi.d[j]) = 1;
        }
    }
}

static bool selaluPustaka(const Berkas* b) {
    return b->tandaPustaka || b->standar || (b->paket && !b->sasaran);
}

static void tentukanAplikasi(void) {
    LarikInt antre = { 0 };
    for (int i = 0; i < P.berkas.n; i++) {
        Berkas* b = &BERKAS(i);
        if (b->punyaUji) b->uji = true;
        bool berjalan = b->sasaran ? b->program || b->jaga
                                   : !b->diimpor && (b->program || b->uji);
        if (!b->proyek || !berjalan || selaluPustaka(b)) continue;
        b->aplikasi = true;
        if (!b->uji) TAMBAH(antre, i);
    }
    for (int i = 0; i < antre.n; i++) {
        Berkas* b = &BERKAS(antre.d[i]);
        for (int k = 0; k < b->kaitan.n; k++) {
            Berkas* m = &BERKAS(b->kaitan.d[k].modul);
            if (m->aplikasi || !m->proyek || selaluPustaka(m)) continue;
            m->aplikasi = true;
            TAMBAH(antre, b->kaitan.d[k].modul);
        }
    }
}

// ---------------------------------------------------------------------------
// Keterjangkauan
// ---------------------------------------------------------------------------

static void ikutiSimbol(int s, int atribut, bool panggil);

// Satu pemakaian = satu langkah. Tanpa penanda langkah, `dari a impor x`
// yang berulang dan saling menunjuk ditelusuri secara eksponensial.
static void pakaiSimbol(int s, int atribut, bool panggil) {
    P.langkah++;
    ikutiSimbol(s, atribut, panggil);
}

static void lolosModul(int modul) {
    if (BERKAS(modul).lolos) return;
    BERKAS(modul).lolos = true;
    for (int s = 0; s < P.simbol.n; s++) {
        if (ANGGOTA(modul, SIMBOL(s).berkas)) pakaiSimbol(s, -1, false);
    }
}

static void ikutiAnggota(int modul, int id, int atribut, bool panggil) {
    for (int s = P.simbolPertama.d[id]; s >= 0; s = SIMBOL(s).berikut) {
        if (ANGGOTA(modul, SIMBOL(s).berkas)) ikutiSimbol(s, atribut, panggil);
    }
}

static void ikutiSimbol(int s, int atribut, bool panggil) {
    Simbol* p = &SIMBOL(s);
    if (p->langkah[atribut >= 0] == P.langkah) return;
    p->langkah[atribut >= 0] = P.langkah;
    bool pertama = !p->hidup;
    p->hidup = true;
    if (p->jenis == S_MODUL) {
        if (p->modul < 0) return;
        if (atribut < 0) lolosModul(p->modul);
        else ikutiAnggota(p->modul, atribut, -1, panggil);
        return;
    }
    if (p->jenis == S_ANGGOTA) {
        if (p->modul >= 0) ikutiAnggota(p->modul, p->anggota, atribut, panggil);
        return;
    }
    if (atribut >= 0 || !panggil) p->nilai = true;
    if (pertama) TAMBAH(P.antrean, s);
}

static void terapkan(const Pakai* p) {
    for (int s = P.simbolPertama.d[p->id]; s >= 0; s = SIMBOL(s).berikut) {
        if (SERUANG(p->berkas, SIMBOL(s).berkas)) pakaiSimbol(s, p->atribut, p->panggil);
    }
}

// Berkas yang hilang berbagi ruang nama ini dan bisa memakai apa pun di sini.
static bool ruangTerbuka(int nb) {
    for (int i = 0; i < P.berkas.n; i++) {
        if (BERKAS(i).terbuka && SERUANG(nb, i)) return true;
    }
    return false;
}

static bool diabaikan(const Simbol* s) { return memuat(&BERKAS(s->berkas).abai, s->baris); }

static bool akar(const Simbol* s) {
    const Berkas* b = &BERKAS(s->berkas);
    if (s->jenis == S_MODUL || s->jenis == S_ANGGOTA) return false;
    if (!b->proyek || s->dekorator || diabaikan(s) || ruangTerbuka(s->berkas)) return true;
    const char* nama = namaDari(s->id);
    if (s->jenis == S_FUNGSI && berawalan(nama, "uji_")) return true;
    return !b->aplikasi && nama[0] != '_';
}

static void tandaiHidup(void) {
    for (int s = 0; s < P.simbol.n; s++) {
        if (akar(&SIMBOL(s))) pakaiSimbol(s, -1, false);
        // Menghapus `x` akan mematahkan `dari m impor x`, dipakai atau tidak.
        if (SIMBOL(s).jenis == S_ANGGOTA && SIMBOL(s).modul >= 0) {
            P.langkah++;
            ikutiAnggota(SIMBOL(s).modul, SIMBOL(s).anggota, -1, true);
        }
    }
    for (int i = 0; i < P.pakai.n; i++) {
        if (P.pakai.d[i].pemilik < 0) terapkan(&P.pakai.d[i]);
    }
    while (P.antrean.n > 0) {
        const Simbol* s = &SIMBOL(P.antrean.d[--P.antrean.n]);
        if (s->awal < 0) continue;
        for (int i = s->pakaiAwal; i < s->pakaiAkhir; i++) terapkan(&P.pakai.d[i]);
    }
}

// Simbol mati yang masih disebut kode mati lain, untuk alasan di laporan.
static void tandaiDisebut(void) {
    for (int i = 0; i < P.pakai.n; i++) {
        const Pakai* p = &P.pakai.d[i];
        if (p->pemilik < 0 || SIMBOL(p->pemilik).hidup) continue;
        for (int s = P.simbolPertama.d[p->id]; s >= 0; s = SIMBOL(s).berikut) {
            if (s == p->pemilik || !SERUANG(p->berkas, SIMBOL(s).berkas)) continue;
            SIMBOL(s).disebut = true;
            if (SIMBOL(s).jenis != S_MODUL || SIMBOL(s).modul < 0 || p->atribut < 0) continue;
            for (int t = P.simbolPertama.d[p->atribut]; t >= 0; t = SIMBOL(t).berikut) {
                if (ANGGOTA(SIMBOL(s).modul, SIMBOL(t).berkas)) SIMBOL(t).disebut = true;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Laporan
// ---------------------------------------------------------------------------

static const char* alasan(const Simbol* s) {
    return s->disebut ? "hanya dipakai kode yang juga tidak terpakai" : "tidak pernah dipakai";
}

// Memuat modul ini saja sudah melakukan sesuatu (mendaftarkan rute, dsb).
static bool berefekSamping(int modul) {
    LarikInt semua = jangkauan(modul, false);
    for (int i = 0; i < semua.n; i++) {
        if (!BERKAS(semua.d[i]).standar && BERKAS(semua.d[i]).efek) return true;
    }
    return false;
}

static void laporkanImpor(const Simbol* s) {
    const char* nama = namaDari(s->id);
    if (nama[0] == '_' || s->dalamCoba || s->modul < 0 || ruangTerbuka(s->berkas)) return;
    const Berkas* m = &BERKAS(s->modul);
    if (!m->standar && (!BERKAS(s->berkas).aplikasi || berefekSamping(s->modul))) return;
    laporkan(s->berkas, s->baris, gabung("impor '%s' %s; hapus, atau beri alias berawalan '_'",
                                         nama, alasan(s)));
}

static void laporkanSimbol(const Simbol* s) {
    if (s->hidup || diabaikan(s) || !BERKAS(s->berkas).proyek) return;
    const char* nama = namaDari(s->id);
    switch (s->jenis) {
        case S_FUNGSI: case S_KELAS:
            laporkan(s->berkas, s->baris, gabung("%s '%s' %s; hapus, atau tandai '# periksa: abai'",
                     s->jenis == S_KELAS ? "kelas" : "fungsi", nama, alasan(s)));
            break;
        case S_GLOBAL:
            if (nama[0] == '_') return;
            laporkan(s->berkas, s->baris, gabung("variabel global '%s' %s; hapus, atau awali namanya dengan '_'",
                                                 nama, alasan(s)));
            break;
        case S_MODUL: case S_ANGGOTA:
            laporkanImpor(s);
            break;
    }
}

// Badan kosong, `lewati`, atau `naikkan`: parameternya hanya kontrak.
static bool badanKontrak(const Berkas* b, int i) {
    for (i++; jenisDi(b, i) == TOKEN_NEWLINE || jenisDi(b, i) == TOKEN_SEMICOLON ||
              jenisDi(b, i) == TOKEN_STRING; i++) { }
    TokenType t = jenisDi(b, i);
    return t == TOKEN_RIGHT_BRACE || t == TOKEN_LEWATI || t == TOKEN_NAIKKAN;
}

static void laporkanParameter(int nb, int lingkup, int nama) {
    const Berkas* b = &BERKAS(nb);
    const Lingkup* l = &b->lingkup.d[lingkup];
    if (memuat(&b->abai, b->tk.d[nama].baris) || badanKontrak(b, l->badan)) return;
    for (int p = 0; p < l->param.n; p++) {
        const Tk* t = &b->tk.d[l->param.d[p]];
        const char* teks = namaDari(t->id);
        if (teks[0] == '_' || memuat(&b->abai, t->baris)) continue;
        bool dipakai = false;
        for (int i = l->awal; i < l->akhir && !dipakai; i++) {
            dipakai = b->tk.d[i].id == t->id && !b->tk.d[i].deklarasi && jenisDi(b, i - 1) != TOKEN_DOT;
        }
        if (dipakai) continue;
        laporkan(nb, t->baris, gabung("parameter '%s' pada fungsi '%s' tidak pernah dipakai; "
                                      "hapus, atau awali namanya dengan '_'",
                                      teks, namaDari(b->tk.d[nama].id)));
    }
}

// Nama yang didefinisikan ulang (mis. varian per OS) harus bertanda tangan
// sama, begitu juga fungsi yang menggantikan builtin.
static bool namaBuiltin(int id) {
    const char* nama = namaDari(id);
    Value bawaan;
    return tableGet(&vm.globals, copyString(nama, (int)strlen(nama)), &bawaan);
}

static bool satuSatunya(int s) {
    if (namaBuiltin(SIMBOL(s).id)) return false;
    for (int t = P.simbolPertama.d[SIMBOL(s).id]; t >= 0; t = SIMBOL(t).berikut) {
        if (t != s && SERUANG(SIMBOL(s).berkas, SIMBOL(t).berkas)) return false;
    }
    return true;
}

static bool dalamKodeMati(int nb, int baris) {
    for (int s = 0; s < P.simbol.n; s++) {
        const Simbol* p = &SIMBOL(s);
        if (p->berkas == nb && p->awal >= 0 && !p->hidup && baris >= p->baris && baris <= p->barisAkhir) return true;
    }
    return false;
}

static void laporkanBersarang(int nb, const Bersarang* s) {
    const Berkas* b = &BERKAS(nb);
    const Tk* t = &b->tk.d[s->nama];
    const char* nama = namaDari(t->id);
    if (s->dekorator || nama[0] == '_') return;
    int awal = 0, akhir = b->tk.n;
    for (int k = 0; k < P.simbol.n; k++) {
        const Simbol* p = &SIMBOL(k);
        if (p->berkas == nb && p->awal >= 0 && p->awal < s->awal && p->akhir >= s->akhir) {
            awal = p->awal;
            akhir = p->akhir;
            break;
        }
    }
    bool dipakai = false, nilai = false, ganda = namaBuiltin(t->id);
    for (int i = awal; i < akhir; i++) {
        if (b->tk.d[i].id != t->id) continue;
        if (!membacaNama(b, i)) {
            if (i != s->nama && jenisDi(b, i - 1) != TOKEN_DOT) ganda = true;
            continue;
        }
        if (i < s->awal || i > s->akhir) dipakai = true;
        if (jenisDi(b, i + 1) != TOKEN_LEFT_PAREN) nilai = true;
    }
    if (dipakai && !nilai && !ganda && !s->kelas) laporkanParameter(nb, s->lingkup, s->nama);
    // Fungsi bersarang yang mati sudah dilaporkan linter lama sebagai lokal.
    if (dipakai || !s->kelas || memuat(&b->abai, t->baris)) return;
    laporkan(nb, t->baris, gabung("kelas lokal '%s' tidak pernah dipakai; "
                                  "hapus, atau tandai '# periksa: abai'", nama));
}

// Linter lama membaca `[{...} untuk e dalam x]` sebagai pernyataan `untuk`
// karena ada '}' di depannya, lalu melaporkan `e`. Keluaran `indk periksa`
// dibekukan, jadi salah lapor itu disaring di sini saja.
static bool variabelKomprehensi(const Temuan* t) {
    const Berkas* b = &BERKAS(t->berkas);
    for (int i = 2; i < b->tk.n; i++) {
        if (b->tk.d[i].baris == t->baris && b->tk.d[i].id >= 0 &&
            jenisDi(b, i - 1) == TOKEN_UNTUK && jenisDi(b, i - 2) == TOKEN_RIGHT_BRACE &&
            strcmp(namaDari(b->tk.d[i].id), t->lokal) == 0) return true;
    }
    return false;
}

static int bandingTemuan(const void* a, const void* b) {
    const Temuan* x = (const Temuan*)a;
    const Temuan* y = (const Temuan*)b;
    int c = strcmp(BERKAS(x->berkas).tampil, BERKAS(y->berkas).tampil);
    if (c != 0) return c;
    return x->baris != y->baris ? x->baris - y->baris : x->urutan - y->urutan;
}

static int cetakLaporan(void) {
    for (int s = 0; s < P.simbol.n; s++) {
        const Simbol* p = &SIMBOL(s);
        laporkanSimbol(p);
        if (p->jenis == S_FUNGSI && p->hidup && !p->nilai && BERKAS(p->berkas).proyek && satuSatunya(s)) {
            laporkanParameter(p->berkas, p->lingkup, p->awal + 1);
        }
    }
    for (int i = 0; i < P.berkas.n; i++) {
        for (int k = 0; BERKAS(i).proyek && k < BERKAS(i).bersarang.n; k++) {
            laporkanBersarang(i, &BERKAS(i).bersarang.d[k]);
        }
    }
    int jumlah = 0;
    if (P.temuan.n > 0) qsort(P.temuan.d, (size_t)P.temuan.n, sizeof(Temuan), bandingTemuan);
    for (int i = 0; i < P.temuan.n; i++) {
        const Temuan* t = &P.temuan.d[i];
        // Isi simbol yang sudah dilaporkan mati ikut terhapus bersamanya.
        bool definisi = berawalan(t->pesan, "fungsi '") || berawalan(t->pesan, "kelas '");
        if (!definisi && dalamKodeMati(t->berkas, t->baris)) continue;
        if (t->lokal != NULL &&
            (memuat(&BERKAS(t->berkas).abai, t->baris) || variabelKomprehensi(t))) continue;
        fprintf(stderr, "%s:%d  peringatan: %s\n", BERKAS(t->berkas).tampil, t->baris, t->pesan);
        jumlah++;
    }
    fprintf(stderr, "%d temuan\n", jumlah);
    return jumlah > 0 ? 1 : 0;
}

int periksaProduksi(int jumlah, const char* const* sasaran) {
    if (jumlah < 1) {
        fprintf(stderr, "Penggunaan: indk periksa --produksi <berkas.idk|direktori>...\n");
        return 64;
    }
    memset(&P, 0, sizeof P);
    int kode = muatSasaran(jumlah, sasaran);
    if (kode == 0) {
        susunRuangNama();
        tentukanAplikasi();
        tandaiHidup();
        tandaiDisebut();
        kode = cetakLaporan();
    }
    bebaskanSemua();
    return kode;
}
