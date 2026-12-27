<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# Contoh Program - Bahasa Pemrograman Indonesiaku v0.1

## 🟢 File yang Fully Supported di v0.1

Berikut adalah file-file yang teruji dan bekerja sempurna di v0.1:

### Dasar (Basic)
- ✅ `hello.idk` - Hello World program
- ✅ `variabel.idk` - Variable declarations dan operations
- ✅ `fungsi.idk` - Function definitions dan calls

### Advanced (v0.1 stable)
- ✅ `complex_arithmetic.idk` - Complex arithmetic operations
- ✅ `function_composition.idk` - Function composition patterns
- ✅ `recursion_deep.idk` - Recursion examples
- ✅ `state_management.idk` - State tracking dengan variables

### OOP Simulation (Function-based patterns)
- ✅ `oop_test_02_simulasi.idk` - OOP patterns using functions
- ✅ `oop_test_03_closure.idk` - Closure patterns
- ✅ `oop_test_04_inheritance.idk` - Inheritance simulation
- ✅ `oop_test_05_polymorphism.idk` - Polymorphism simulation

---

## 🟡 File untuk v0.2+ (Experimental / Under Development)

File-file di bawah memerlukan fitur yang masih dalam pengembangan:

### Scheduled untuk v0.2
- ⏳ `fibonacci.idk` - Advanced recursion patterns
- ⏳ `percabangan.idk` - Complex conditional flows
- ⏳ `perulangan_selagi.idk` - Loop optimization
- ⏳ `control_flow_complex.idk` - Nested conditionals
- ⏳ `loop_nested.idk` - Nested loops (optimization needed)
- ⏳ `mutual_recursion.idk` - Mutual recursion support
- ⏳ `pattern_generation.idk` - Advanced patterns
- ⏳ `performance_stress.idk` - Performance testing

### Scheduled untuk v0.3+ (OOP native)
- ⏳ `oop_test_01_basic.idk` - Native class support

---

## 📝 Catatan

### Mengapa beberapa file belum fully working?

Beberapa fitur masih dalam tahap optimasi VM:
- Stack management di complex conditionals
- Mutual recursion handling
- Nested loop variable scoping

Fitur-fitur ini akan disempurnakan di release v0.2.

### Cara Testing

```bash
# Run single file
./indk examples/hello.idk

# Run test suite
powershell -ExecutionPolicy Bypass -File tests/test_all.ps1
```

---

**Version**: 0.1.3  
**Last Updated**: October 29, 2025
