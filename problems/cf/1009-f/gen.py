#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""cf-1009-f (Dominant Indices) の入力を作る。1 行目に n、続けて n - 1 本の辺を u v (1 始まり) でこの順に出す。

seed 0 から 14 は本番のケース。問題文の例 3 つ、n = 1 と 2、n = 10^6 の道、星、ほうき、毛虫、完全二分木、
完全 3 分木、乱択 (深い割合 90、50、0)、番号を付け直して辺の順と向きを混ぜた道を並べる。
seed 1000 以上は、各部分木で深さを数える愚直解 (brute.hpp) と突き合わせる小さな入力 (n は 2 から 30)。
"""

import random
import sys
from pathlib import Path

# 問題は problems/cf/1009-f/ にあり、problems/_shared/tree/ の生成器を読む。
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "_shared" / "tree"))
from shapes import Rng, parents, relabel  # noqa: E402

MAXN = 10**6


def emit(par: list[int], rng: random.Random | None = None) -> None:
    """親の列 (0 始まり、根は 0) を、1 始まりの辺の列にして出す。rng を渡すと辺の順と向きを混ぜる。"""
    n = len(par)
    assert n >= 1 and par[0] == -1 and all(par[v] >= 0 for v in range(1, n)), "根 0 の木であること"
    es = [(p, v) for v, p in enumerate(par) if p != -1]
    if rng is not None:
        rng.shuffle(es)
        es = [(u, v) if rng.random() < 0.5 else (v, u) for u, v in es]
    out = [str(n)]
    out += [f"{u + 1} {v + 1}" for u, v in es]
    sys.stdout.write("\n".join(out) + "\n")


# 問題文の例 3 つ。親の列 (0 始まり)。
SAMPLES = [
    [-1, 0, 1, 2],  # 1-2-3-4
    [-1, 0, 0, 0],  # 1-2, 1-3, 1-4
    [-1, 0, 1, 1],  # 1-2, 2-3, 2-4
]

# seed 5 から 14 の (形, k, 深い割合)。
BIG = [
    ("path", 2, 50),
    ("star", 2, 50),
    ("broom", 2, 50),
    ("caterpillar", 2, 50),
    ("binary", 2, 50),
    ("k_ary", 3, 50),
    ("random", 2, 90),
    ("random", 2, 50),
    ("random", 2, 0),
    ("path", 2, 50),
]

SHAPES = ("path", "star", "broom", "caterpillar", "binary", "k_ary", "random")


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        # 愚直解で解ける小さな入力。形も番号も乱択で、辺の順と向きも混ぜる。
        trng = Rng(seed)
        n = rng.randint(2, 30)
        shape = SHAPES[rng.randrange(len(SHAPES))]
        k = rng.randint(2, 4)
        deep = rng.choice([0, 30, 50, 70, 90, 100])
        par = parents(shape, n, trng, k, deep)
        if rng.random() < 0.5:
            par = relabel(trng, par, keep_root=True)
        emit(par, rng)
        return
    if seed < 3:
        emit(SAMPLES[seed])
        return
    if seed == 3:
        emit([-1])
        return
    if seed == 4:
        emit([-1, 0])
        return
    shape, k, deep = BIG[seed - 5]
    trng = Rng(seed)
    par = parents(shape, MAXN, trng, k, deep)
    if seed == 14:
        # 番号を付け直して、辺の順と向きも混ぜる。
        par = relabel(trng, par, keep_root=True)
        emit(par, rng)
        return
    emit(par)


if __name__ == "__main__":
    main()
