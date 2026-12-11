# Matrix4 evidence harness (experimental)

**Experimental evidence only.** This directory is not part of the ARNSF build, is not
referenced by the root `CMakeLists.txt`, and contains **no Matrix4 implementation**. It does
not approve T2 or OB-5 and does not change any owner decision. Nothing here is a proof, and
results from one compiler and one CPU are not evidence of portability.

Question under test (Single-stored-N, open): for the values that the norm, the residual,
the final rescale and the finiteness check actually consume, does each consumer see the same
stored bit pattern per element of `N`, and how do FTZ/DAZ, contraction and the storage
strategy affect that?

## Contents

| Path | Purpose |
|---|---|
| `src/ssn_probe.cpp` | Experiments A, B, D: five storage strategies, four consumers, witness bit patterns, FTZ/DAZ modes, negative control, translation-unit context test |
| `src/fpenv_probe.cpp` | Experiment C: rounding mode, FTZ/DAZ on scalar code, contraction, `scalbn`, `ilogb` |
| `src/common.hpp`, `src/build_info.hpp.in` | Banner (compiler, flags, FP environment), MXCSR guard |
| `src/ctx.hpp`, `src/ctx_a.cpp`, `src/ctx_b.cpp` | Same expression in two translation-unit contexts |
| `scripts/run_msvc.ps1` | Configure, build and run six MSVC configurations; saves raw output |
| `scripts/analyze_asm.py` | Per-function instruction counts from MSVC `/FAs` listings |
| `scripts/summarize.py` | Condenses `output/*/ssn_probe.txt` to exceptions |
| `output/<config>/` | Raw program output, build logs, `asm_summary.txt`, `asm/ssn_probe.asm` |
| `RESULTS.md` | Findings, separated by evidence level |

## Reproduce (Windows, MSVC, x86-64)

From the repository root, in PowerShell:

    powershell -NoProfile -ExecutionPolicy Bypass -File experiments/matrix4_evidence/scripts/run_msvc.ps1
    python -I experiments/matrix4_evidence/scripts/summarize.py experiments/matrix4_evidence/output

Needs Visual Studio 2026 (generator `Visual Studio 18 2026`; pass `-Generator` for another),
CMake and Python. Build trees go to the git-ignored `build/matrix4_evidence/`. Use `-Only <name>`
to run one configuration. Single configuration by hand:

    cmake -S experiments/matrix4_evidence -B build/matrix4_evidence/x -G "Visual Studio 18 2026" -A x64 -DME_CONFIG_NAME=x "-DME_EXTRA_FLAGS=/fp:precise"
    cmake --build build/matrix4_evidence/x --config Release
    build/matrix4_evidence/x/Release/ssn_probe.exe --trials 2000 --seed 12345

No fast-math option is used anywhere. GCC and Clang are not set up by a script: they were not
available when this was written (see `RESULTS.md`, NOT TESTED). The sources use a few
MSVC/x86-64 specifics behind `ME_X64` and `_MSC_VER` guards; the non-x86 paths were never compiled.
