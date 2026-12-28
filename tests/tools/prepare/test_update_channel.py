"""tools/prepare/update.py's test channel: which release a build is offered (pick), the version a test build's
program reports (release_version), and that the key never shows.

Why: a wrong pick would put a player on an older build, or offer the same build again at every start; a wrong version
would set the update up beside under another name than its program's (prepare.py --next --port). Ported from Orbitals
Together's tests/test_update_channel.py, with MKW Together's two-number versions (0.10).
Usage: uv run pytest tests/tools/prepare/test_update_channel.py
"""

import io
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools/prepare"))
import update  # noqa: E402


def final(tag, day):
    return {"tag_name": tag, "published_at": f"2026-12-{day:02d}T10:00:00Z"}


def tbuild(sha, day):
    return {"tag_name": f"{update.TEST_PREFIX}{sha}", "published_at": f"2026-12-{day:02d}T10:00:00Z"}


def name(rel):
    return rel["tag_name"] if rel else None


def test_final_release_gets_a_newer_test_build():
    assert name(update.pick("0.10", final("v0.10", 22), [tbuild("aaaaaaa", 23)])) == update.TEST_PREFIX + "aaaaaaa"


def test_final_release_does_not_get_an_older_test_build():
    assert name(update.pick("0.10", final("v0.10", 22), [tbuild("aaaaaaa", 21)])) is None


def test_test_build_is_not_offered_itself():
    assert name(update.pick("0.10-7-gaaaaaaa", final("v0.10", 22), [tbuild("aaaaaaa", 23)])) is None


def test_test_build_gets_the_next_test_build():
    tests = [tbuild("bbbbbbb", 24), tbuild("aaaaaaa", 23)]
    assert name(update.pick("0.10-7-gaaaaaaa", final("v0.10", 22), tests)) == update.TEST_PREFIX + "bbbbbbb"


def test_test_build_does_not_go_back_to_an_older_one():
    tests = sorted([tbuild("bbbbbbb", 23), tbuild("aaaaaaa", 24)], key=lambda t: t["published_at"], reverse=True)
    assert name(update.pick("0.10-7-gaaaaaaa", final("v0.10", 22), tests)) is None


def test_test_build_gets_a_newer_final_release():
    assert name(update.pick("0.10-7-gaaaaaaa", final("v0.11", 25), [tbuild("aaaaaaa", 23)])) == "v0.11"


def test_the_one_published_last_wins():
    assert name(update.pick("0.10", final("v0.11", 25), [tbuild("bbbbbbb", 26)])) == update.TEST_PREFIX + "bbbbbbb"
    assert name(update.pick("0.10", final("v0.11", 27), [tbuild("bbbbbbb", 26)])) == "v0.11"


def test_no_test_builds_is_the_final_channel():
    assert name(update.pick("0.9", final("v0.10", 22), [])) == "v0.10"
    assert name(update.pick("0.10", final("v0.10", 22), [])) is None


def test_versions_a_launcher_sets_up_beside():
    body = "Test build 0.10-42-gabcdef1, branch feat/x, commit abcdef1234, run https://example"
    assert update.release_version({"tag_name": update.TEST_PREFIX + "abcdef1", "body": body}) == "0.10-42-gabcdef1"
    assert update.release_version({"tag_name": "v0.11", "body": "notes"}) == "0.11"


def test_key_comes_from_stdin_and_is_not_printed(monkeypatch, capsys):
    monkeypatch.setattr(sys, "stdin", io.StringIO("github_pat_SECRET\n"))
    assert update.read_key() == "github_pat_SECRET"
    assert "SECRET" not in capsys.readouterr().out


def test_only_this_games_test_builds_count():
    # Together-analysis holds the three games' test builds: another game's, or the old unprefixed names, are not ours
    assert update.TEST_REPO == "sinedgiveaways/Together-analysis" and update.TEST_PREFIX == "mkw-test-"
    for other in ("orbitals-test-aaaaaaa", "tennis-test-aaaaaaa", "test-aaaaaaa"):
        assert not other.startswith(update.TEST_PREFIX)
    assert update.same_commit(update.TEST_PREFIX + "abcdef1", "abcdef1234")
    assert update.release_version({"tag_name": "tennis-test-abcdef1", "body": "Test build 9.9-1-gabcdef1, x"}) == (
        "tennis-test-abcdef1"
    )   # not read as one of ours
