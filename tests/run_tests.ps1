# tests/run_tests.ps1 — 編譯並執行 LKAEngine 單元測試（本機 zig cc TDD 迴圈）
# 用法：pwsh tests/run_tests.ps1   （由 repo 根目錄執行）
[Console]::OutputEncoding = [Text.Encoding]::UTF8
$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent
Set-Location $root
New-Item -ItemType Directory -Force -Path build | Out-Null

function Find-Zig {
    $zig = Get-Command zig -ErrorAction SilentlyContinue
    if ($zig) { return $zig.Source }
    $candidates = @("$env:LOCALAPPDATA\Microsoft\WinGet\Links\zig.exe")
    $pkgDir = "$env:LOCALAPPDATA\Microsoft\WinGet\Packages"
    if (Test-Path $pkgDir) {
        $candidates += (Get-ChildItem $pkgDir -Recurse -Filter zig.exe -ErrorAction SilentlyContinue |
            Select-Object -First 3 | ForEach-Object FullName)
    }
    foreach ($c in $candidates) { if ($c -and (Test-Path $c)) { return $c } }
    throw "zig not found. Install with: winget install zig.zig"
}

$zig = Find-Zig
Write-Host "zig: $zig"

& $zig cc -std=c11 -Wall -Wextra -Werror -Icore core/LKAEngine.c tests/test_lka_engine.c -o build/test_lka_engine.exe
if ($LASTEXITCODE -ne 0) { Write-Host "COMPILE FAILED (exit $LASTEXITCODE)"; exit $LASTEXITCODE }

& (Resolve-Path build/test_lka_engine.exe)
exit $LASTEXITCODE
