"""signatures.toml (the known errors the start screen names, tools/prepare/lastrun.py) is read as UTF-8 whatever the machine's code page.
Why: Path.read_text() used the locale's encoding, so a run by hand on Windows (code page 1252) turned the "…" of a
signature into "â€¦".
The CI runs on Linux in UTF-8 and never saw it. The loaders run in a child process under a legacy code page; the
driver's text is ASCII (escaped), as a C locale on Linux cannot decode a non-ASCII `-c` argument.

Usage: uv run pytest tests/tools/github/test_classify_toml_utf8.py
"""

import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
LEGACY = {"PYTHONUTF8": "0", "PYTHONCOERCECLOCALE": "0", "LC_ALL": "C", "LANG": "C"}
DRIVER = r"""
import sys
sys.path.insert(0, sys.argv[1] + "/tools/github")
import classify
sigs = [s.what for s in classify.load_signatures()]
ell, mojibake = chr(0x2026), chr(0xE2) + chr(0x20AC)
print(any(ell in w for w in sigs), any(mojibake in w for w in sigs))
"""


def test_signatures_are_read_as_utf8_on_a_legacy_code_page() -> None:
    done = subprocess.run(
        [sys.executable, "-c", DRIVER, str(ROOT)], env={**os.environ, **LEGACY},
        capture_output=True, encoding="utf-8", errors="replace", timeout=60, check=False,
    )  # fmt: skip
    assert done.returncode == 0, done.stderr[-600:]
    assert done.stdout.split() == ["True", "False"]
