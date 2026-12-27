<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# 🚀 Cara Compile Installer Windows

Panduan cepat untuk compile installer Windows Bahasa Pemrograman Indonesiaku menggunakan Inno Setup.

---

## ⚡ 3 Langkah Cepat

### Langkah 1: Buka Inno Setup Compiler
- Cari di Start Menu: "Inno Setup"
- Klik: "Inno Setup Compiler"

### Langkah 2: Buka Script
- File → Open
- Pilih: `Indonesiaku/compiler/indonesiaku_installer.iss`

### Langkah 3: Compile!
- Klik tombol **Compile** (ikon Play hijau)
- Atau tekan: **Ctrl+F9**
- Tunggu selesai...

---

## ✅ Output

Setelah selesai, file installer akan ada di:
```
Indonesiaku/dist/Indonesiaku-Setup-v0.1.0.exe
```

---

## 🧪 Test Installer

1. Double-click `Indonesiaku-Setup-v0.1.0.exe`
2. Follow wizard: Next → Next → Next → Install → Finish
3. Buka **Terminal PowerShell BARU**
4. Ketik: `indonesiaku --version`
5. Selesai! ✅

---

## 📚 Dokumentasi Lengkap

Untuk panduan detail, baca:
- `compiler/README.md` - Quick reference
- `compiler/SETUP_WINDOWS_INSTALLER.md` - Complete guide
- `compiler/setup_prompt.txt` - Original notes

---

**Selamat! Installer Windows untuk Bahasa Pemrograman Indonesiaku siap didistribusikan!** 🎉
