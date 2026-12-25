"""Build a UI test program: one object per source, compiled in parallel and kept in build/test-cache between runs.

Why: nine tests (the native UI's kit, pages, shell and overlay, removed 25/12/2026, and the rasteriser) each compiled
ImGui's four .cpp files and the harness again in one serial compiler call, and each carried its own copy of the
compiler search and the Windows flags (07/12/2026: ~100 lines repeated per test). An object is reused when the
compiler and its flags are the same and every file the compiler read for it (its -MMD list) has the same bytes, so a
run after a change compiles only what it touched; the warnings a compile printed are kept with its object and
returned on a hit too.

Usage: import uibuild
       common, log = uibuild.compile_all(cxx, uibuild.CXXFLAGS, uibuild.harness(), uibuild.includes())
       mine, log2 = uibuild.compile_all(cxx, uibuild.CXXFLAGS, [test.cpp], uibuild.includes())
       exe = uibuild.link(cxx, common + mine, work / "test_name")
"""

from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[3]
CACHE = ROOT / "build/test-cache/ui"
IMGUI = ROOT / "runtime/third_party/imgui"
HARNESS = ROOT / "tests/_lib/ui"
STB = ROOT / "runtime/third_party/stb"
# Windows runners pair LLVM's clang with MSVC's STL and CRT: the STL may demand a newer Clang than the image installs
# (STL1000 on MSVC 14.52) and the CRT deprecates fopen, strcpy and getenv, warnings the build must not have.
WINDOWS = (
    ["-D_ALLOW_COMPILER_AND_STL_VERSION_MISMATCH", "-D_CRT_SECURE_NO_WARNINGS", "-D_CRT_NONSTDC_NO_DEPRECATE"]
    if os.name == "nt"
    else []
)
# -ffp-contract=off: no fused multiply-add, so the same bytes on every compiler and CPU (the golden images).
CXXFLAGS = ["-std=c++17", "-O1", "-ffp-contract=off", "-Wall", "-Wextra", *WINDOWS]
CFLAGS = ["-std=gnu11", "-O1", "-D_GNU_SOURCE", "-Wall", "-Wextra", *WINDOWS]


def includes() -> list[Path]:
    return [IMGUI, HARNESS, STB]


def harness() -> list[Path]:
    """ImGui's four .cpp files, the rasteriser and the golden check: every UI test's base."""
    imgui = [IMGUI / f for f in ("imgui.cpp", "imgui_draw.cpp", "imgui_tables.cpp", "imgui_widgets.cpp")]
    return [*imgui, HARNESS / "raster.cpp", HARNESS / "golden.cpp"]


def _split(var: str) -> list[str] | None:
    return shlex.split(os.environ[var], posix=os.name != "nt") if os.environ.get(var) else None


def find_cxx() -> list[str] | None:
    """The C++ compiler command: $CXX, clang++, g++, then zig c++ (MKW_ZIG or zig on PATH)."""
    if cxx := _split("CXX"):
        return cxx
    for name in ("clang++", "g++"):
        if shutil.which(name):
            return [name]
    zig = os.environ.get("MKW_ZIG") or shutil.which("zig")
    return [zig, "c++"] if zig else None


def find_cc() -> list[str] | None:
    """The C compiler command, the C++ one's pair: $CC, clang, gcc, then zig cc."""
    if cc := _split("CC"):
        return cc
    for name in ("clang", "gcc"):
        if shutil.which(name):
            return [name]
    zig = os.environ.get("MKW_ZIG") or shutil.which("zig")
    return [zig, "cc"] if zig else None


def env_for(compiler: list[str]) -> dict[str, str]:
    """zig keeps its caches under build/test-cache, out of the user's profile and the repo."""
    env = dict(os.environ)
    if "zig" in Path(compiler[0]).name.lower():
        env.setdefault("ZIG_GLOBAL_CACHE_DIR", str(CACHE.parent / "zig-global"))
        env.setdefault("ZIG_LOCAL_CACHE_DIR", str(CACHE.parent / "zig-local"))
    return env


_versions: dict[tuple[str, ...], bytes] = {}


def _version(compiler: list[str]) -> bytes:
    key = tuple(compiler)
    if key not in _versions:
        r = subprocess.run([*compiler, "--version"], capture_output=True, env=env_for(compiler), timeout=120)
        _versions[key] = r.stdout
    return _versions[key]


def _deps(depfile: Path) -> list[str]:
    """The files of a make rule written by -MMD (`obj: a.cpp b.h \\` lines, spaces in names escaped)."""
    text = depfile.read_text(encoding="utf-8").replace("\\\r\n", " ").replace("\\\n", " ")
    body = text.split(": ", 1)[1] if ": " in text else ""
    return [p.replace("\0", " ") for p in body.replace("\\ ", "\0").split()]


def _digest(files: list[str]) -> str | None:
    h = hashlib.sha256()
    for f in files:
        try:
            h.update(f.encode() + b"\0" + Path(f).read_bytes())
        except OSError:
            return None
    return h.hexdigest()


def _one(compiler: list[str], flags: list[str], source: Path, includes: list[Path]) -> tuple[Path, str]:
    argv = [*compiler, *flags, *(f"-I{i}" for i in includes), "-c", str(source)]
    key = hashlib.sha256(_version(compiler) + "\0".join(argv).encode()).hexdigest()[:32]
    obj, meta = CACHE / f"{source.stem}-{key}.o", CACHE / f"{source.stem}-{key}.json"
    if obj.exists() and meta.exists():
        m = json.loads(meta.read_text(encoding="utf-8"))
        if _digest(m["deps"]) == m["digest"]:
            return obj, m["log"]
    CACHE.mkdir(parents=True, exist_ok=True)
    tmp, dep = obj.with_suffix(f".{os.getpid()}.tmp"), obj.with_suffix(f".{os.getpid()}.d")
    cmd = [*argv, "-MMD", "-MF", str(dep), "-o", str(tmp)]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env_for(compiler), timeout=1200)
    assert r.returncode == 0, f"{shlex.join(cmd)}\n{r.stdout}{r.stderr}"
    deps = _deps(dep)
    dep.unlink()
    # whole or absent, object before its record: pytest-xdist's workers may compile the same object at once
    os.replace(tmp, obj)
    tmeta = meta.with_suffix(f".{os.getpid()}.json")
    tmeta.write_text(json.dumps({"deps": deps, "digest": _digest(deps), "log": r.stderr}), encoding="utf-8")
    os.replace(tmeta, meta)
    return obj, r.stderr


def compile_all(compiler: list[str], flags: list[str], sources: list[Path], includes: list[Path],
                ) -> tuple[list[Path], str]:  # fmt: skip
    """The objects of the sources (from the cache or compiled, in parallel) and every compile's warnings."""
    workers = max(1, min(len(sources), (os.cpu_count() or 2) // 2))
    with ThreadPoolExecutor(workers) as pool:
        done = list(pool.map(lambda s: _one(compiler, flags, s, includes), sources))
    return [o for o, _ in done], "".join(log for _, log in done)


def link(cxx: list[str], objects: list[Path], out: Path) -> Path:
    """The program from its objects (.exe on Windows)."""
    exe = out.with_suffix(".exe") if os.name == "nt" else out
    cmd = [*cxx, *WINDOWS, *map(str, objects), "-o", str(exe)]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env_for(cxx), timeout=600)
    assert r.returncode == 0, f"{shlex.join(cmd)}\n{r.stdout}{r.stderr}"
    return exe


def our_warnings(log: str, mine: tuple[str, ...]) -> list[str]:
    """The warnings in the test's own files (ImGui's and other folders' own warnings are not its to chase)."""
    return [ln for ln in log.splitlines() if "warning:" in ln and any(m in ln for m in mine)]
