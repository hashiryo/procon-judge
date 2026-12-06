#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""パスへの代入と最後の値の入力を作る。

1 行目に n q、続けて n - 1 本の辺を u v (1 始まり)、次の行に各頂点の初期値、続けて q 行の u v x。
seed 0 から 13 が本番のケース。頂点 1 つと 2 つの角、道、星、ほうき、毛虫、完全二分木、完全 3 分木、
乱択 (深い割合 90 と 0)、番号を付け直して辺の順と向きを混ぜた道、u = v の操作ばかりの道、
どの操作も木全体を覆う道。seed 1000 以上は、愚直解 (brute.hpp) と突き合わせる小さな入力。
"""

import random
import sys
from pathlib import Path

# 問題は problems/self/path-assign/ にあり、problems/_shared/tree/ の生成器を読む。
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "_shared" / "tree"))
from shapes import Rng, parents, relabel  # noqa: E402

MAXN = 200000
MAXQ = 200000
MAXV = 10**9


def make_ops(n, q, rng, kind):
    """操作の列。(u, v, x) の 0 始まり。"""
    ops = []
    for _ in range(q):
        if kind == "same":
            u = rng.randrange(n)
            ops.append((u, u, rng.randrange(MAXV + 1)))
        elif kind == "whole":
            ops.append((0, n - 1, rng.randrange(MAXV + 1)))
        else:
            u = rng.randrange(n)
            v = rng.randrange(n)
            if rng.randrange(20) == 0:
                v = u
            ops.append((u, v, rng.randrange(MAXV + 1)))
    return ops


def emit(par, ops, init, rng=None):
    """親の列 (0 始まり、根は -1) と操作を、1 始まりの入力にして出す。rng を渡すと辺の順と向きを混ぜる。"""
    n = len(par)
    assert n >= 1 and par[0] == -1 and all(par[v] >= 0 for v in range(1, n)), "根 0 の木であること"
    es = [(p, v) for v, p in enumerate(par) if p != -1]
    if rng is not None:
        rng.shuffle(es)
        es = [(u, v) if rng.random() < 0.5 else (v, u) for u, v in es]
    out = [f"{n} {len(ops)}"]
    out += [f"{u + 1} {v + 1}" for u, v in es]
    out.append(" ".join(str(x) for x in init))
    out += [f"{u + 1} {v + 1} {x}" for u, v, x in ops]
    sys.stdout.write("\n".join(out) + "\n")


# 問題の見本。道 1-2-3-4-5。
SAMPLE_PAR = [-1, 0, 1, 2, 3]
SAMPLE_INIT = [7, 6, 5, 4, 3]
SAMPLE_OPS = [(0, 4, 1), (1, 2, 9), (2, 3, 2), (0, 0, 5)]

# seed 3 から 13 の (形, k, 深い割合, 操作の種類, 頂点の数)。
BIG = [
    ("path", 2, 50, "random", MAXN),
    ("star", 2, 50, "random", MAXN),
    ("broom", 2, 50, "random", MAXN),
    ("caterpillar", 2, 50, "random", MAXN),
    ("binary", 2, 50, "random", MAXN),
    ("k_ary", 3, 50, "random", MAXN),
    ("random", 2, 90, "random", MAXN),
    ("random", 2, 0, "random", MAXN),
    ("path", 2, 50, "random", 1000),
    ("path", 2, 50, "same", MAXN),
    ("path", 2, 50, "whole", MAXN),
]


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        # 愚直解で解ける小さな入力。形も番号も乱択で、辺の順と向きも混ぜる。
        trng = Rng(seed)
        n = rng.randint(1, 12)
        q = rng.randint(0, 16)
        shape = rng.choice(["path", "star", "broom", "caterpillar", "binary", "k_ary", "random"])
        par = parents(shape, n, trng, rng.randint(2, 4), rng.choice([0, 50, 90, 100]))
        if rng.random() < 0.5:
            par = relabel(trng, par, keep_root=True)
        init = [rng.choice([0, 1, MAXV, rng.randrange(MAXV + 1)]) for _ in range(n)]
        ops = make_ops(n, q, rng, rng.choice(["random", "random", "same", "whole"]))
        emit(par, ops, init, rng)
        return
    if seed == 0:
        emit(SAMPLE_PAR, SAMPLE_OPS, SAMPLE_INIT)
        return
    if seed == 1:
        these = make_ops(1, 3, rng, "same")
        emit([-1], [(0, 0, 4)] + these, [9])
        return
    if seed == 2:
        emit([-1, 0], make_ops(2, 3, rng, "random"), [rng.randrange(MAXV + 1), rng.randrange(MAXV + 1)])
        return
    shape, k, deep, kind, n = BIG[seed - 3]
    trng = Rng(seed)
    par = parents(shape, n, trng, k, deep)
    if seed == 11:
        # 番号を付け直して、辺の順と向きも混ぜる。
        par = relabel(trng, par, keep_root=True)
    init = [rng.randrange(MAXV + 1) for _ in range(n)]
    ops = make_ops(n, MAXQ, rng, kind)
    emit(par, ops, init, rng if seed == 11 else None)


if __name__ == "__main__":
    main()
