"""tools/tests/notest.py --range: a fix without a test on the branch is refused, the commits a merge brings in are not.

Why: the merge of upstream mkw-recomp 0.1.27 brought 441 of its commits into a pull request, and the check refused
five of them, commits of another project that this repository does not rewrite.
Usage: uv run pytest tests/tools/tests/test_notest.py
"""

import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools/tests"))
import notest  # noqa: E402


def git(repo: Path, *args: str) -> str:
    return subprocess.run(["git", *args], cwd=repo, check=True, capture_output=True, text=True).stdout.strip()


def commit(repo: Path, path: str, message: str) -> None:
    (repo / path).parent.mkdir(parents=True, exist_ok=True)
    (repo / path).write_text(message, encoding="utf-8")
    git(repo, "add", path)
    git(repo, "commit", "-q", "-m", message)


@pytest.fixture
def repo(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> Path:
    git(tmp_path, "init", "-q", "-b", "main")
    git(tmp_path, "config", "user.email", "t@example.com")
    git(tmp_path, "config", "user.name", "t")
    commit(tmp_path, "README.md", "docs: start")
    monkeypatch.setattr(notest, "ROOT", tmp_path)
    return tmp_path


def test_merged_commits_are_not_checked(repo: Path) -> None:
    base = git(repo, "rev-parse", "HEAD")
    git(repo, "checkout", "-q", "-b", "upstream")
    commit(repo, "tools/a.py", "fix: upstream's fix without a test")
    git(repo, "checkout", "-q", "main")
    git(repo, "merge", "-q", "--no-ff", "-m", "chore: merge upstream", "upstream")
    assert notest.range_refusals(f"{base}..HEAD") == []


def test_own_fix_without_test_is_refused(repo: Path) -> None:
    base = git(repo, "rev-parse", "HEAD")
    commit(repo, "tools/b.py", "fix: our fix without a test")
    refused = notest.range_refusals(f"{base}..HEAD")
    assert len(refused) == 1 and "our fix without a test" in refused[0]
