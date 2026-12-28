<!--
SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
SPDX-License-Identifier: MIT
Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.
-->

# tzdata vendor provenance

The version, source, and hash lines are written by `tools/perbarui_zona.py`;
do not edit them by hand.

Version: 2026e
Derived by: `tools/perbarui_zona.py`
Derived from: system package tzdata 2026e-0ubuntu0.24.04.1, /usr/share/zoneinfo
Source `tzdata.zi` SHA256: `1b598d104e369d380860f6b1efcddc500978b509c810e3035f534a03a78473b7`
Package URL: `pkg:generic/tzdata@2026e`
License statement: "This database is in the public domain."

Generated file:
- `zona_data.idk` SHA256: `b28a12619d47ad55e39aa9946e80c345812819f1131318289ec24bea77aecbdc`

This is processed data, not a copy of an upstream file, so there is no archive
to compare it with. The IANA release archive was not downloaded and its hash is
therefore not recorded. `tzdata.zi` identifies the input: it comes from the same
system package as the TZif files that were converted. The license statement is
quoted from that package's `/usr/share/doc/tzdata/copyright`. Home page of the
database: https://www.iana.org/time-zones

To check the data itself, run `python3 tools/perbarui_zona.py --periksa` on a
system with the same tzdata version.

The labelled lines above are parsed by `tools/rantai_pasok.py` (hash check and
SBOM).
