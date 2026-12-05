#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""luogu-P5903 (【模板】树上 K 级祖先) の入力を作る。1 行目に n q s、2 行目に親の列 f_1..f_n (f_i は i の親、0 なら根)。

seed 0 から 14 は本番のケース。問題文の例、n = 2、3 の角、小さな木、制約いっぱい (n = 5 * 10^5、
q = 5 * 10^6) の道、星、乱択 (深い割合 90、0)、完全二分木、毛虫、ほうき、3 分木、番号を付け直した道
を並べる。木の形は problems/_shared/tree の shapes.py で作る。

seed 1000 以上は、親を k 回たどる愚直解 (brute.hpp) が解ける小さな入力 (n は 2 から 60、q は 300 まで) を出す。
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "_shared" / "tree"))
from shapes import Rng, parents, relabel  # noqa: E402

MAXN = 5 * 10**5
MAXQ = 5 * 10**6
MAXS = 2**32 - 1

# 問題文の例。1 始まりの親の列 (0 が根)。
SAMPLES = [[5, 5, 2, 2, 0, 3]]

SHAPES = ("path", "star", "broom", "caterpillar", "binary", "k_ary", "random")

# seed 5 から 14 の (形, n, q, k, 深い割合, 番号を付け直すか)。
BIG = [
    ("path", MAXN, MAXQ, 2, 50, False),
    ("star", MAXN, MAXQ, 2, 50, False),
    ("random", MAXN, MAXQ, 2, 90, False),
    ("random", MAXN, MAXQ, 2, 0, False),
    ("binary", MAXN, MAXQ, 2, 50, False),
    ("caterpillar", MAXN, MAXQ, 2, 50, False),
    ("broom", MAXN, MAXQ, 2, 50, False),
    ("k_ary", 200000, 2000000, 3, 50, False),
    ("path", MAXN, 1000000, 2, 50, True),
    ("random", 100000, 1000000, 2, 50, False),
]


def emit(par: list[int], q: int, s: int) -> None:
    """親の列 (0 始まり、根は -1) を、1 始まりの親の列にして出す。"""
    n = len(par)
    assert 1 <= n <= MAXN and 1 <= q <= MAXQ and 1 <= s <= MAXS
    assert sum(1 for p in par if p == -1) == 1, "根が 1 つであること"
    out = [f"{n} {q} {s}", " ".join("0" if p == -1 else str(p + 1) for p in par)]
    sys.stdout.write("\n".join(out) + "\n")


def main() -> None:
    seed = int(sys.argv[1])
    rng = Rng(seed)
    if seed >= 1000:
        # 愚直解で解ける小さな入力。形も番号も乱択で、s も乱択。
        n = rng.uniform(59) + 2
        q = rng.uniform(300) + 1
        s = rng.uniform(MAXS) + 1
        shape = SHAPES[rng.uniform(len(SHAPES))]
        par = parents(shape, n, rng, 2 + rng.uniform(2), rng.uniform(101))
        if rng.uniform(2) == 0:
            par = relabel(rng, par, keep_root=True)
        emit(par, q, s)
        return
    if seed < 4:
        # 例と角。s は 1、2^32 - 1、乱択。
        if seed == 0:
            emit([f - 1 if f else -1 for f in SAMPLES[0]], 3, 7)
        elif seed == 1:
            emit([-1, 0], 1, 1)
        elif seed == 2:
            emit([-1, 0], 1, MAXS)
        else:
            emit([-1, 0, 0], 5, 12345)
        return
    if seed == 4:
        emit(parents("random", 1000, rng, 2, 50), 10000, 987654321)
        return
    shape, n, q, k, deep, mix = BIG[seed - 5]
    par = parents(shape, n, rng, k, deep)
    if mix:
        par = relabel(rng, par, keep_root=True)
    emit(par, q, 20261205 + seed)


if __name__ == "__main__":
    main()
