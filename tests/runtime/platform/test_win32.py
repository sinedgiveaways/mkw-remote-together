"""The Windows platform (runtime/platform/win32.c) imports no function that Wine and Proton leave out: such a function
is looked up at run time (GetProcAddress gives NULL there) and the code does without it.

Why: Wine's loader fills an import it does not export with a stub that raises 0x80000100 when called.
GetThreadSelectedCpuSets, linked as an import, ended the game at the replay thread's first placement under
RecompLauncher on Linux (#73, 30/12/2026: "unhandled exception (0x80000100) ... thread "vk replay""). Checked on
Wine master's and Proton 8.0 to 10.0's kernel32 and kernelbase specs (29/12/2026), where it and
GetProcessDefaultCpuSets are commented-out stubs. Compiled with llvm-mingw when $SRCCUT_CC or the CI's
build/win/llvm-mingw is a clang that targets Windows; else only the source is read.

Usage: uv run pytest tests/runtime/platform/test_win32.py
"""

import os
import re
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[3]
SOURCE = ROOT / "runtime/platform/win32.c"

# Exported by Windows 10, not by Wine or Proton (their kernel32.spec / kernelbase.spec)
NOT_IN_WINE = ("GetThreadSelectedCpuSets", "GetProcessDefaultCpuSets")


def test_the_missing_functions_are_looked_up_not_called() -> None:
    src = SOURCE.read_text(encoding="utf-8")
    for name in NOT_IN_WINE:
        calls = [m for m in re.finditer(rf"\b{name}\s*\(", src)]
        assert not calls, f"{name} called directly at offset {calls[0].start()}: look it up with GetProcAddress"
    assert 'GetProcAddress(k, "GetThreadSelectedCpuSets")' in src


def clang() -> str | None:
    for cc in (os.environ.get("SRCCUT_CC"), str(ROOT / "build/win/llvm-mingw/bin/clang"), shutil.which("clang")):
        if cc and (Path(cc).exists() or shutil.which(cc)):
            return cc
    return None


def test_the_object_imports_none_of_them(tmp_path: Path) -> None:
    cc = clang()
    if not cc:
        pytest.skip("no clang")
    inc = sorted({p.parent for p in (ROOT / "runtime").rglob("*.h")})
    obj = tmp_path / "win32.o"
    cmd = [cc, "--target=x86_64-w64-windows-gnu", "-std=gnu11", "-c", "-O1", "-w", *(f"-I{d}" for d in inc), str(SOURCE),
           "-o", str(obj)]  # fmt: skip
    if subprocess.run(cmd, capture_output=True).returncode:
        pytest.skip("this clang does not build for Windows (no mingw headers)")
    nm = Path(cc).with_name("llvm-nm")
    nm = str(nm) if nm.exists() else shutil.which("llvm-nm")
    if not nm:
        pytest.skip("no llvm-nm")
    syms = subprocess.run([nm, "-u", str(obj)], capture_output=True, text=True, check=True).stdout
    for name in NOT_IN_WINE:
        assert f"__imp_{name}" not in syms, f"{name} is an import: Wine's stub raises 0x80000100 when it is called"
