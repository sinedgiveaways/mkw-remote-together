"""The census of tile slots by the images that name them (runtime/gfx/vk/tex/vk_sparse.c vk_sparse_slot_bytes), cut from
the real source: a slot two images share counts once, one only an idle image names is what the idle share of the memory
log's line counts, and an image the list does not have adds nothing.

Usage: uv run pytest tests/runtime/gfx/vk/tex/test_vk_sparse_cold.py
"""

from __future__ import annotations

from pathlib import Path

import srccut

ROOT = Path(__file__).resolve().parents[5]
SOURCE = ROOT / "runtime/gfx/vk/tex/vk_sparse.c"

HARNESS = r"""
#include <stdint.h>
#include <stdio.h>
typedef uint64_t VkImage;
typedef struct { uint32_t mark; } Slot;
typedef struct SparseImg { VkImage img; uint32_t layers, nblk; uint64_t slot_size; Slot **bound; struct SparseImg *next; } SparseImg;
static int sp_lock;
#define plat_mutex_lock(m) (++*(m))
#define plat_mutex_unlock(m) (--*(m))
static Slot a, b, c, d;
static Slot *of1[] = {&a, &b, NULL, &b}, *of2[] = {&b, &c, &d, NULL};   // b: twice in image 1, and in image 2
static SparseImg i2 = {2, 1, 4, 65536, of2, NULL}, i1 = {1, 2, 2, 65536, of1, &i2};
static SparseImg *images = &i1;
#include "cut.c"
int main(void) {
    const VkImage both[] = {1, 2}, other[] = {9};
    int all = (int)(vk_sparse_slot_bytes(both, 2) >> 16), hot = (int)(vk_sparse_slot_bytes(both, 1) >> 16);
    printf("all %d hot %d again %d other %d none %d lock %d\n", all, hot, (int)(vk_sparse_slot_bytes(both, 2) >> 16),
           (int)vk_sparse_slot_bytes(other, 1), (int)vk_sparse_slot_bytes(both, 0), sp_lock);
    return 0;
}
"""


def test_a_shared_slot_counts_once_and_the_idle_image_s_own_apart(tmp_path: Path) -> None:
    cut = srccut.function(SOURCE, "uint64_t vk_sparse_slot_bytes(")
    r = srccut.run(srccut.build(tmp_path, HARNESS, {"cut.c": cut}))
    assert r.stdout == "all 4 hot 2 again 4 other 0 none 0 lock 0\n"
