"""RecompLauncher's copy check (tools/build/recomplauncher.json, written into each package by release.py): the game
input lists Mario Kart World's title ID so the launcher refuses another game's copy and shows the verified badge
(its Launcher Support box, "Checks the Player's Copy", 10/12/2026), and the Open Mods Folder button opens the mods
folder of the game folder the runtime reads under the launcher ({data}, plugin.c's cfg_game_dir()/mods). The launcher takes a copy whose ID starts with a
listed one and reads it from exefs/main.npdm or the [title ID] in a .nup's name, so the listed prefix must cover the
base game and its update (whose ID ends in 800). nup_build_id takes one build only: set, it would refuse two of
1.0.0, 1.8.0 and 1.9.0.

The Internet LAN's own files (inet/ of the game folder: the player's key and the players blocked) are listed with the
saves, as the launcher's guide asks of an online identity, so backups and a move keep them.

Usage: uv run pytest tests/tools/build/test_recomplauncher.py
"""

import json
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools/build"))
sys.path.insert(0, str(ROOT / "tools/prepare"))
import release  # noqa: E402
from finddumps import TITLE  # noqa: E402


def game_check(windows: bool) -> dict:
    manifest = json.loads(release.launcher_manifest("0.0.0", windows=windows))
    game = next(i for i in manifest["inputs"] if i["id"] == "game")
    return game["check"]


def taken(check: dict, copy_id: str) -> bool:
    # RecompLauncher's wrong_copy_id (src-tauri/src/profile.rs): case and dashes aside, a prefix match
    return any(copy_id.upper().startswith(i.replace("-", "").upper()) for i in check["ids"])


@pytest.mark.parametrize("windows", [True, False])
def test_base_and_update_taken(windows):
    check = game_check(windows)
    assert taken(check, f"{TITLE:016X}")
    assert taken(check, f"{TITLE | 0x800:016X}")


@pytest.mark.parametrize("windows", [True, False])
def test_other_games_refused(windows):
    check = game_check(windows)
    assert not taken(check, "0100F2C0115B6000")
    assert not taken(check, f"{TITLE + 0x1000:016X}")


@pytest.mark.parametrize("windows", [True, False])
def test_no_single_build(windows):
    assert "nup_build_id" not in game_check(windows)


@pytest.mark.parametrize("windows", [True, False])
def test_mods_folder_button(windows):
    # the runtime reads mods from <game folder>/mods, and the launcher's game folder is {data}: the folder beside the
    # executable is not the one it reads, so the button must open {data}/mods
    manifest = json.loads(release.launcher_manifest("0.0.0", windows=windows))
    assert manifest["folders"]["mods"] == [{"path": "{data}/mods"}]
    button = next(a for a in manifest["actions"] if a["id"] == "mods")
    assert button["open"] == "mods" and button["label"] == "Open Mods Folder"


def test_windows_package_starts_mkw_together():
    # MKW Together's zip holds mkw-together.exe, not mkw.exe, and its releases are in its own repository: the
    # manifest still named upstream's program and repository (24/12/2026)
    manifest = json.loads(release.launcher_manifest("0.0.0", windows=True))
    assert manifest["start"]["program"] == ["mkw-together.exe"]
    assert manifest["repo"] == "sinedgiveaways/mkw-remote-together"


@pytest.mark.parametrize("windows", [True, False])
def test_the_internet_lan_files_are_kept_with_the_saves(windows: bool) -> None:
    manifest = json.loads(release.launcher_manifest("0.0.0", windows=windows))
    assert manifest["saves"][0] == "{data}/profile"  # the first entry keeps its place (the guide's "Moving to {data}")
    assert "{data}/inet" in manifest["saves"]
