# SPDX-FileCopyrightText: 2025-2026 Teguh Rijanandi dan kontributor Indonesiaku
# SPDX-License-Identifier: MIT
# Isi berkas ini DILINDUNGI HAK CIPTA, tercatat di DJKI No. 001708421 (EC002026265280):
# https://pdki-indonesia.dgip.go.id/link/45433030323032363236353238307c636f70797269676874
# Anda boleh mengubah dan berkontribusi menurut LICENSE (MIT); pemberitahuan ini wajib dipertahankan.

# Generator proyek `indk buat` (Fase 14, DX-01), padanan tests/test_buat.sh
# untuk Windows. Logika ujinya ada di tests/buat_cli.idk; di sini ditambah
# server aplikasi hasil generator lewat HTTP dan junction bernama sama.
$ErrorActionPreference = "Stop"
$repo = Split-Path -Parent $PSScriptRoot
$bin = Join-Path $repo "indk.exe"
if (-not (Test-Path $bin)) {
    Write-Host "indk.exe belum dibangun." -ForegroundColor Red
    exit 1
}
$t = Join-Path ([System.IO.Path]::GetTempPath()) ("indk-buat-" + [guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path "$t\cli", "$t\server", "$t\luar" | Out-Null
$server = $null
$gagal = 0
function Compare-Hasil($nama, $harap, $dapat) {
    if ("$harap" -eq "$dapat") { Write-Host "ok   $nama" }
    else { Write-Host "GAGAL ${nama}: harap '$harap', dapat '$dapat'"; $script:gagal++ }
}
try {
    Push-Location $repo
    & $bin "tests/buat_cli.idk" "$t\cli"
    if ($LASTEXITCODE -ne 0) { $gagal++ }

    # Junction ke direktori lain: tidak boleh ditulisi lewat junction itu.
    New-Item -ItemType Junction -Path "$t\server\tautan" -Target "$t\luar" | Out-Null
    $p = Start-Process $bin -ArgumentList "buat", "pustaka", "tautan", "--di", "`"$t\server`"" `
        -NoNewWindow -Wait -PassThru -RedirectStandardError "$t\galat" -RedirectStandardOutput "$t\keluar"
    Compare-Hasil "junction tidak diikuti" "1 0" "$($p.ExitCode) $(@(Get-ChildItem "$t\luar").Count)"

    & $bin buat aplikasi toko --di "$t\server" | Out-Null
    $toko = "$t\server\toko"
    $port = Get-Random -Minimum 20000 -Maximum 40000
    [System.IO.File]::WriteAllText("$toko\.env", "APP_PORT=1`r`nAPP_BASIS_DATA=uji.db`r`n")
    $env:APP_PORT = "$port"      # lingkungan menang atas .env
    $server = Start-Process $bin -ArgumentList "utama.idk" -WorkingDirectory $toko -NoNewWindow -PassThru `
        -RedirectStandardOutput "$t\server.log" -RedirectStandardError "$t\server.err"
    Remove-Item Env:APP_PORT
    $u = "http://127.0.0.1:$port"
    for ($i = 0; $i -lt 50; $i++) {
        try { Invoke-RestMethod "$u/ready" -TimeoutSec 2 | Out-Null; break } catch { Start-Sleep -Milliseconds 100 }
    }
    $r = Invoke-RestMethod "$u/catatan" -Method Post -ContentType "application/json" -Body '{"isi":"kopi"}' -TimeoutSec 5
    Compare-Hasil "server: POST" "1 kopi" "$($r.id) $($r.isi)"
    $r = Invoke-RestMethod "$u/catatan/1" -TimeoutSec 5
    Compare-Hasil "server: GET" "1 kopi" "$($r.id) $($r.isi)"
    $kode = 200
    try { Invoke-RestMethod "$u/catatan/9" -TimeoutSec 5 | Out-Null } catch { $kode = [int]$_.Exception.Response.StatusCode }
    Compare-Hasil "server: 404" 404 $kode
    Compare-Hasil "server: APP_BASIS_DATA dari .env dipakai" $true (Test-Path "$toko\uji.db")
} finally {
    if ($server -and -not $server.HasExited) { $server.Kill(); $server.WaitForExit() }
    Pop-Location
    # Junction dilepas dulu supaya Remove-Item tidak menembus ke targetnya.
    if (Test-Path "$t\server\tautan") { [System.IO.Directory]::Delete("$t\server\tautan") }
    Remove-Item -Recurse -Force $t -ErrorAction SilentlyContinue
}
if ($gagal -gt 0) { exit 1 }
Write-Host "BUAT: server lulus"
exit 0
