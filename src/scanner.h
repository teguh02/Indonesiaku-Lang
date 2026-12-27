// SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
// SPDX-License-Identifier: MIT
// Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
// https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
// Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

#ifndef indonesiaku_scanner_h
#define indonesiaku_scanner_h

typedef enum {
    // Single-character tokens.
    TOKEN_LEFT_PAREN, TOKEN_RIGHT_PAREN,
    TOKEN_LEFT_BRACE, TOKEN_RIGHT_BRACE,
    TOKEN_LEFT_BRACKET, TOKEN_RIGHT_BRACKET,
    TOKEN_COMMA, TOKEN_DOT, TOKEN_MINUS, TOKEN_PLUS,
    TOKEN_AT,
    TOKEN_COLON,      // dicadangkan: irisan a[1:3] & literal kamus (Fase 1)
    TOKEN_SEMICOLON, TOKEN_NEWLINE, TOKEN_SLASH, TOKEN_STAR,
    TOKEN_KOMENTAR,
    TOKEN_PERCENT, TOKEN_POWER,

    // One or two character tokens.
    TOKEN_BANG, TOKEN_BANG_EQUAL,
    TOKEN_EQUAL, TOKEN_EQUAL_EQUAL,
    TOKEN_GREATER, TOKEN_GREATER_EQUAL,
    TOKEN_LESS, TOKEN_LESS_EQUAL,
    TOKEN_SLASH_SLASH,  // Pembagian bulat
    TOKEN_SLASH_SLASH_EQUAL,
    TOKEN_PLUS_EQUAL, TOKEN_MINUS_EQUAL,
    TOKEN_PANAH,      // '->' anotasi tipe kembali (di-parse lalu dibuang)
    TOKEN_STAR_EQUAL, TOKEN_SLASH_EQUAL,
    TOKEN_PERCENT_EQUAL, TOKEN_POWER_EQUAL,

    // Bitwise operators: & | ^ ~ << >> and their compound forms.
    TOKEN_AMPERSAND, TOKEN_PIPE, TOKEN_CARET, TOKEN_TILDE,
    TOKEN_LESS_LESS, TOKEN_GREATER_GREATER,
    TOKEN_AMPERSAND_EQUAL, TOKEN_PIPE_EQUAL, TOKEN_CARET_EQUAL,
    TOKEN_LESS_LESS_EQUAL, TOKEN_GREATER_GREATER_EQUAL,

    // Literals.
    TOKEN_IDENTIFIER, TOKEN_STRING, TOKEN_NUMBER,

    // Keywords dalam Bahasa Indonesia
    TOKEN_DAN, TOKEN_KELAS, TOKEN_SELAIN, TOKEN_SALAH,
    TOKEN_UNTUK, TOKEN_FUNGSI, TOKEN_JIKA, TOKEN_KOSONG,
    TOKEN_ATAU, TOKEN_KEMBALIKAN, TOKEN_SUPER,
    TOKEN_DIRI, TOKEN_BENAR, TOKEN_VARIABEL, TOKEN_SELAGI,
    TOKEN_JIKA_LAIN, TOKEN_DALAM, TOKEN_HENTIKAN, TOKEN_LANJUT,
    TOKEN_BUANG,      // buang (del): hapus variabel/element/atribut
    TOKEN_LEWATI, TOKEN_IMPOR, TOKEN_DARI, TOKEN_SEBAGAI, TOKEN_PASTIKAN,
    TOKEN_HASILKAN, TOKEN_COCOKKAN, TOKEN_KASUS,
    TOKEN_FSTRING,
    TOKEN_DENGAN, TOKEN_COBA, TOKEN_KECUALI, TOKEN_AKHIRNYA,
    TOKEN_GLOBAL, TOKEN_NONLOKAL,
    TOKEN_NAIKKAN, TOKEN_TIDAK, TOKEN_ADALAH, TOKEN_BUKAN,

    TOKEN_ERROR, TOKEN_EOF
} TokenType;

typedef struct {
    TokenType type;
    const char* start;
    int length;
    int line;
} Token;

// Opaque snapshot of the scanner position, for bounded lookahead.
typedef struct {
    const char* start;
    const char* current;
    int line;
    int groupingDepth;
    // Must be saved too: f-strings re-point the scanner at a temporary
    // buffer, and restoring without this leaves `source` dangling at memory
    // that the caller frees right after.
    const char* source;
    const char* sourceEnd;
} ScannerState;

void initScanner(const char* source);
Token scanToken();
ScannerState saveScanner();
void restoreScanner(ScannerState state);
// Re-point the scanner at a NUL-terminated buffer, keeping the reported line
// number (used to compile f-string expressions without losing their line).
void initScannerAt(const char* source, int line);

// Start of the buffer currently being scanned. Error reporting uses it to
// find the beginning of a line; NULL before the first initScanner call.
const char* scannerSourceStart(void);
const char* scannerSourceEnd(void);

int scannerGroupingDepth(void);

// Opt-in: when enabled, scanToken() returns TOKEN_KOMENTAR for each `#`
// comment instead of skipping it. OFF by default -- the compiler must never
// see comment tokens (prescanFunctionBody/skipBalancedBraces count raw
// braces and would have to filter them). Only the formatter turns this on,
// and turns it off again straight after.
void scannerKeepComments(bool enabled);

#endif
