# SPDX-License-Identifier: Apache-2.0
# Builds and runs the experimental evidence harness with MSVC (Visual Studio generator),
# for a fixed list of configurations, and stores raw output and assembly summaries.
# Experimental harness only; it does not build any ARNSF target.
#
# Usage (PowerShell):  .\scripts\run_msvc.ps1 [-Only name1,name2]
param(
  [string]$Generator = "Visual Studio 18 2026",
  [string]$BuildRoot = "",
  [string[]]$Only = @()
)
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $PSScriptRoot
$repo = Resolve-Path (Join-Path $here "..\..")
if ($BuildRoot -eq "") { $BuildRoot = Join-Path $repo "build\matrix4_evidence" }   # /build/ is git-ignored
$outRoot = Join-Path $here "output"

# name, CMake config, extra compile flags, extra link flags. No fast-math flag appears anywhere.
$configs = @(
  @{ n = "msvc-O2-fp-precise";             c = "Release"; f = "/fp:precise";                       l = "" },
  @{ n = "msvc-O2-fp-strict";              c = "Release"; f = "/fp:strict";                        l = "" },
  @{ n = "msvc-O2-fp-precise-avx2";        c = "Release"; f = "/fp:precise;/arch:AVX2";            l = "" },
  @{ n = "msvc-O2-fp-precise-contract-avx2"; c = "Release"; f = "/fp:precise;/fp:contract;/arch:AVX2"; l = "" },
  @{ n = "msvc-Od-fp-precise";             c = "Debug";   f = "/fp:precise";                       l = "" },
  @{ n = "msvc-O2-fp-precise-LTCG";        c = "Release"; f = "/fp:precise;/GL";                   l = "/LTCG" }
)
foreach ($cfg in $configs) {
  if ($Only.Count -gt 0 -and ($Only -notcontains $cfg.n)) { continue }
  $bdir = Join-Path $BuildRoot $cfg.n
  $odir = Join-Path $outRoot $cfg.n
  New-Item -ItemType Directory -Force $odir | Out-Null
  & cmake -S $here -B $bdir -G $Generator -A x64 "-DME_CONFIG_NAME=$($cfg.n)" "-DME_EXTRA_FLAGS=$($cfg.f)" "-DME_EXTRA_LINK_FLAGS=$($cfg.l)" 2>&1 | Out-File (Join-Path $odir "configure.txt") -Encoding utf8
  & cmake --build $bdir --config $cfg.c 2>&1 | Out-File (Join-Path $odir "build.txt") -Encoding utf8
  if ($LASTEXITCODE -ne 0) { Write-Host "BUILD FAILED: $($cfg.n)"; continue }
  foreach ($exe in @("ssn_probe", "fpenv_probe")) {
    $p = Join-Path $bdir "$($cfg.c)\$exe.exe"
    & $p 2>&1 | Out-File (Join-Path $odir "$exe.txt") -Encoding utf8
    Add-Content (Join-Path $odir "$exe.txt") "EXITCODE $LASTEXITCODE"
  }
  $asm = Join-Path $bdir "asm"
  & python -I (Join-Path $here "scripts\analyze_asm.py") $asm (Join-Path $odir "asm_summary.txt") | Out-Null
  New-Item -ItemType Directory -Force (Join-Path $odir "asm") | Out-Null
  Copy-Item (Join-Path $asm "ssn_probe.asm") (Join-Path $odir "asm\ssn_probe.asm") -Force
  Write-Host "done: $($cfg.n)"
}
