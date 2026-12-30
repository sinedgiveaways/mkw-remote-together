"""The ranges a submission's bindings leave in the snapshot's list (runtime/gfx/vk/mem/vk_usnap.c collect_add), cut from
the source and fed scripted bindings:

- each range once, in the order of its first binding, however often it is bound (MKW_USNAP_DEDUP, 27/12/2026: ~39,000
  bindings of ~3,200 regions in a four-player race submission were all sorted and merged); with 0 every binding stays.
- the table that remembers them is not cleared between submissions: a range of the submission before, or one whose place
  the list has given to another, is added again.
- nothing is lost with more ranges than the table has places: the list holds the same set as without the switch.

Usage: uv run pytest tests/runtime/gfx/vk/mem/test_vk_usnap_collect.py
"""

from __future__ import annotations

import random
import subprocess
from pathlib import Path

import pytest

import srccut

ROOT = Path(__file__).resolve().parents[5]
SOURCE = ROOT / "runtime/gfx/vk/mem/vk_usnap.c"

HARNESS = r"""
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define ALIGN 256u
#define MAX_RANGE (256u << 10)
typedef struct { uint64_t lo, hi; } Rng;
typedef struct { Rng *r; int n, cap; } RngVec;
static void *grow(void *p, int *cap, size_t size) {
    *cap = *cap ? *cap * 2 : 4;
    return realloc(p, size * (size_t)*cap);
}
static int rt_knob(const char *name, const char *def) {
    (void)name;
    return atoi(getenv("MKW_USNAP_DEDUP") ? getenv("MKW_USNAP_DEDUP") : def);
}
#define RT_KNOB_ON(m) ((m) == 1)

#include "collect.inc"

int main(void) {   // "addr size" lines; addr 0: the next submission
    RngVec v = {0};
    unsigned long long a, n;
    while (scanf("%llu %llu", &a, &n) == 2) {
        if (a) {
            collect_add(&v, a, n);
            continue;
        }
        for (int i = 0; i < v.n; i++) printf("%llu-%llu ", (unsigned long long)v.r[i].lo, (unsigned long long)v.r[i].hi);
        printf("\n");
        v.n = 0;
    }
    return 0;
}
"""


@pytest.fixture(scope="module")
def exe(tmp_path_factory: pytest.TempPathFactory) -> Path:
    cut = "#define SEEN_BITS 12\n" + srccut.function(SOURCE, "static void collect_add(")
    return srccut.build(tmp_path_factory.mktemp("collect"), HARNESS, {"collect.inc": cut})


def collect(exe: Path, *submissions: list[tuple[int, int]]) -> list[list[str]]:
    script = "".join("".join(f"{a} {n}\n" for a, n in s) + "0 0\n" for s in submissions)
    r = subprocess.run([str(exe)], input=script, capture_output=True, text=True, timeout=30)
    assert r.returncode == 0, r.stderr
    return [line.split() for line in r.stdout.splitlines()]


def test_each_range_once_in_order(exe: Path) -> None:
    a, b = (0x10010, 0x40), (0x20000, 0x100)
    assert collect(exe, [a, b, a, a, b]) == [["65536-65616", "131072-131328"]]
    assert collect(exe, [a, (0x10010, 0x80)]) == [["65536-65616", "65536-65680"]]  # another size: another range


def test_every_binding_with_the_switch_off(exe: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    monkeypatch.setenv("MKW_USNAP_DEDUP", "0")
    assert collect(exe, [(0x10000, 256)] * 3) == [["65536-65792"] * 3]


def test_nothing_remembered_from_the_submission_before(exe: Path) -> None:
    a, b = (0x10000, 256), (0x20000, 256)
    assert collect(exe, [a, b], [b, a], [a]) == [
        ["65536-65792", "131072-131328"], ["131072-131328", "65536-65792"], ["65536-65792"],
    ]


def test_the_same_set_with_more_ranges_than_the_table_holds(exe: Path) -> None:
    rnd = random.Random(1)
    binds = [((rnd.randrange(1, 9000)) * 256, rnd.choice((64, 256, 4096, 1 << 20))) for _ in range(40000)]
    got = collect(exe, binds)[0]
    want = {f"{a}-{a + min(n, 256 << 10)}" for a, n in binds}
    assert set(got) == want
    assert len(got) < len(binds)
