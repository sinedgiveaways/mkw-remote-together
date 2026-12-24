# github

Reading players' reports and logs: the known errors (`signatures.toml`, which the start screen names after a failed
run, `tools/prepare/lastrun.py`), a report read without GitHub, and tools for a log or a crash line. MKW Together has no
issue or discussion bot: the moderation workflows of mkw-recomp were removed (24/12/2026).

| File | Contents |
|---|---|
| `classify.py` | Reads a report without GitHub: release, GPU, empty, log, known error, and what a maintainer's reply decides (tested in `tests/tools/github/test_classify.py`) |
| `symbolize.py` | Names the function behind `MODULE.dll+0xOFFSET` (or Linux's `mkw+0xOFFSET`) in a player's crash line: reads only that DLL from the release's zip (HTTP ranges), or that file from the x86_64 AppImage (downloaded once), caches it in `scratchpad/symbolize/` and disassembles around the address with `llvm-objdump` |
| `drift.py` | What changes over a long run of a player's `mkw.log`: a table by minute (fps, worst frame, video decode, processor load from the `cpu:` line) and, with `--rank`, every periodic number of the log by its correlation with the fps: for "the fps drop after 20 minutes" (#1324) |
| `latefns.py` | The functions of the game that hold late frames, added up over many players' logs by game version (their `late:` lines, since 0.1.27): what a native version would shorten |
| `logrow.py` | One row of fixed fields from a player's `mkw.log` (version, OS, GPU, VRAM, resolution, DLSS/FSR, frame generation, views, race speed from the 5 s `game: speed` windows inside a race, the exit line's fps and the first FATAL), so the performance table, RecompLauncher's census and the start screen read the same thing | `uv run tools/github/logrow.py [--json] LOG...` |
| `sigcheck.py` | Measures `signatures.toml` against the reports fetched into `scratchpad/issues/`: per signature, the files that carry all its strings and those without an error line (FATAL, an assertion), where it would answer wrongly (#220 sent #1107's black screen to a driver crash). Run before adding or changing a signature | `uv run tools/github/sigcheck.py [ISSUE...] [--dir DIR] [--all]` |
| `ghapi.py` | GitHub's API through `gh` for these tools and the maintainers' scripts: `api`, `rest` (every page) and `graphql`, decoded as UTF-8 |
| `signatures.toml` | Known error strings and the issue that tracks each; `fixed` keeps reports on that release or later open as possible regressions; `wiki` is its section in the [wiki's Troubleshooting](https://github.com/adriadam10/mkw-recomp/wiki/Troubleshooting) page |
