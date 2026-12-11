# SPDX-License-Identifier: Apache-2.0
# EXPERIMENTAL (not part of the ARNSF build). Builds the certificate evidence harness (cert_main,
# cert_run, cert_probe + the repository's exact oracle, read-only) with MSVC for a fixed list of
# configurations, runs it, and stores raw output, build logs, /FAs listings and post-link
# disassembly of the probe functions. No fast-math option is used anywhere.
#
# Usage (PowerShell, from anywhere):  .\run_cert_msvc.ps1 [-Only name1,name2]
param([string[]]$Only = @(), [string]$VcVars = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat")
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $PSScriptRoot                       # experiments/matrix4_evidence
$repo = (Resolve-Path (Join-Path $here "..\..")).Path
$outRoot = Join-Path $here "output_B_C"
$buildRoot = Join-Path $repo "build\matrix4_cert"            # /build/ is git-ignored
# import the MSVC environment
cmd /c "`"$VcVars`" >nul && set" | ForEach-Object { if ($_ -match '^([^=]+)=(.*)$') { Set-Item -Path "env:$($Matches[1])" -Value $Matches[2] } }
$cfgs = @(
  @{ n="O2-fp-precise";                  f="/O2 /fp:precise";                              l="" ; crt="/MD"  },
  @{ n="O2-fp-strict";                   f="/O2 /fp:strict";                               l="" ; crt="/MD"  },
  @{ n="O2-fp-precise-avx2";             f="/O2 /fp:precise /arch:AVX2";                   l="" ; crt="/MD"  },
  @{ n="O2-fp-precise-contract";         f="/O2 /fp:precise /fp:contract";                 l="" ; crt="/MD"  },
  @{ n="O2-fp-precise-contract-avx2";    f="/O2 /fp:precise /fp:contract /arch:AVX2";      l="" ; crt="/MD"  },
  @{ n="O2-fp-precise-forceinline";      f="/O2 /fp:precise /DCERT_FORCE_INLINE";            l="" ; crt="/MD"  },
  @{ n="O2-fp-precise-contract-avx2-forceinline"; f="/O2 /fp:precise /fp:contract /arch:AVX2 /DCERT_FORCE_INLINE"; l="" ; crt="/MD" },
  @{ n="Od-fp-precise";                  f="/Od /Ob0 /RTC1 /fp:precise";                   l="" ; crt="/MDd" },
  @{ n="Od-fp-precise-contract-avx2";    f="/Od /Ob0 /RTC1 /fp:precise /fp:contract /arch:AVX2"; l="" ; crt="/MDd" },
  @{ n="O2-fp-precise-LTCG";             f="/O2 /fp:precise /GL";                          l="/LTCG" ; crt="/MD" },
  @{ n="O2-fp-precise-contract-avx2-LTCG"; f="/O2 /fp:precise /fp:contract /arch:AVX2 /GL"; l="/LTCG" ; crt="/MD" }
)
$srcs = @("src\cert_main.cpp","src\cert_run.cpp","src\cert_probe.cpp","..\..\tests\support\src\exact.cpp") | ForEach-Object { Join-Path $here $_ }
foreach ($c in $cfgs) {
  if ($Only.Count -gt 0 -and ($Only -notcontains $c.n)) { continue }
  $b = Join-Path $buildRoot $c.n; $o = Join-Path $outRoot $c.n
  New-Item -ItemType Directory -Force $b, $o | Out-Null
  $cl = "cl /nologo /std:c++latest /EHsc /W4 /Zi $($c.crt) $($c.f) /DME_CONFIG_NAME=`"\`"$($c.n)\`"`" /DME_FLAGS_STR=`"\`"$($c.f -replace '/','-')\`"`" " +
        "/FAs /Fa`"$b\\`" /Fo`"$b\\`" /Fd`"$b\\vc.pdb`" /Fe`"$b\cert.exe`" /I`"$here\src`" /I`"$repo\tests\support\include`" " +
        (($srcs | ForEach-Object { "`"$_`"" }) -join " ") + " /link /DEBUG /INCREMENTAL:NO /OPT:REF /OPT:NOICF $($c.l)"
  $cl | Out-File (Join-Path $o "build_command.txt") -Encoding utf8
  cmd /c "$cl > `"$o\build.txt`" 2>&1"
  if ($LASTEXITCODE -ne 0) { Write-Host "BUILD FAILED: $($c.n) (see $o\build.txt)"; continue }
  cmd /c "`"$b\cert.exe`" > `"$o\run.txt`" 2>&1"
  $rc = $LASTEXITCODE
  cmd /c "echo EXITCODE $rc >> `"$o\run.txt`""
  Copy-Item (Join-Path $b "cert_probe.asm") (Join-Path $o "cert_probe.asm") -Force
  cmd /c "dumpbin /disasm:nobytes `"$b\cert.exe`" > `"$b\cert.disasm.txt`" 2>&1"
  & python -I (Join-Path $here "scripts\extract_probes.py") (Join-Path $b "cert.disasm.txt") (Join-Path $o "probes_final_disasm.txt") (Join-Path $o "cert_probe.asm") (Join-Path $o "probes_summary.txt") | Out-Null
  Write-Host "done: $($c.n)  ($((Select-String -Path (Join-Path $o 'run.txt') -Pattern '^SUMMARY').Line))"
}
