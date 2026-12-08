$ErrorActionPreference = 'Stop'

# Locate Clang++ with wasm32 support (Visual Studio LLVM or PATH)
$clangCandidates = @(
    'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\x64\bin\clang++.exe',
    'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\Llvm\x64\bin\clang++.exe',
    'C:\Program Files\LLVM\bin\clang++.exe'
)
$clang = $clangCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $clang) {
    $cmd = Get-Command clang++ -ErrorAction SilentlyContinue
    if ($cmd) { $clang = $cmd.Source }
}
if (-not $clang) {
    throw "Could not find clang++ with wasm32 target. Install LLVM or Visual Studio Clang tools."
}

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$sources = @(
    (Join-Path $root 'src\main.cpp'),
    (Join-Path $root 'src\menu.cpp'),
    (Join-Path $root 'src\selector.cpp'),
    (Join-Path $root 'src\gameplay.cpp'),
    (Join-Path $root 'src\editor.cpp')
)
$outWasm = Join-Path $root 'game.wasm'

Write-Host "Building game.wasm with $clang ..."
& $clang `
    '--target=wasm32' `
    '-mexec-model=reactor' `
    '-O2' `
    '-std=c++17' `
    '-nostdlib' `
    '-fno-exceptions' `
    '-fno-rtti' `
    '-fno-builtin' `
    '-Wall' `
    '-Wextra' `
    '-Wno-unused-parameter' `
    '-Wl,--no-entry' `
    '-Wl,--export-dynamic' `
    '-Wl,--allow-undefined' `
    '-Wl,--initial-memory=16777216' `
    '-Wl,--max-memory=67108864' `
    $sources `
    '-o' $outWasm

if ($LASTEXITCODE -ne 0) {
    throw "WASM build failed with exit code $LASTEXITCODE"
}
$size = (Get-Item $outWasm).Length
Write-Host "Built $outWasm ($([math]::Round($size / 1KB, 1)) KB)"
