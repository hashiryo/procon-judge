#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""cf-342-e (Xenia and Tree) の入力を作る。1 行目に n と m、続けて n - 1 本の辺 (1 始まり)、続けて m 個の操作
(t v、1 始まり) を出す。

seed 0 から 13 は本番のケース。
  0 は問題文の例。1 は n = 2 (問題文の下限)。2 は n = 1 で、問題文の 2 <= n の外だが角の確認に置く。
  3 は道、4 は星、5 は乱択木 (深い割合 50)、6 は深い乱択木 (95)、7 は完全二分木、8 は毛虫、9 はほうきで、
    どれも n = m = 10^5、塗ると問いを混ぜる。
  10 は n = 10^5 で塗るだけ (頂点 1 以外の全部を 1 回ずつ塗る)。11 は問いだけで、赤いはじめの 1 頂点だけ。
  12 は道の番号を付け直し、辺の順と向きを混ぜたもの。13 は深さの浅い乱択木。
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さな入力 (n は 2 から 40、m は 1 から 60)。
"""
import random
import sys
from pathlib import Path

# 問題は problems/cf/342-e/ にあり、problems/_shared/tree/ の生成器を読む。
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "_shared" / "tree"))
from shapes import Rng, parents, relabel  # noqa: E402

MAXN = 10**5
MAXM = 10**5


def emit(n: int, par: list[int], ops: list[tuple[int, int]], rng: random.Random | None = None) -> None:
    """親の列 (0 始まり、根は 0) と操作の列を、1 始まりに直して出す。rng を渡すと辺の順と向きを混ぜる。"""
    es = [(p, v) for v, p in enumerate(par) if p != -1]
    if rng is not None:
        rng.shuffle(es)
        es = [(u, v) if rng.random() < 0.5 else (v, u) for u, v in es]
    out = [f"{n} {len(ops)}"]
    out += [f"{u + 1} {v + 1}" for u, v in es]
    out += [f"{t} {v + 1}" for t, v in ops]
    sys.stdout.write("\n".join(out) + "\n")


def mixed_ops(n: int, m: int, rng: random.Random, paint_percent: int) -> list[tuple[int, int]]:
    """塗る (1) と問い (2) を混ぜる。塗るのはまだ青い頂点だけにする (問題文の前提)。"""
    blue = list(range(1, n))
    ops = []
    for _ in range(m):
        if blue and rng.randrange(100) < paint_percent:
            i = rng.randrange(len(blue))
            v = blue[i]
            blue[i] = blue[-1]
            blue.pop()
            ops.append((1, v))
        else:
            ops.append((2, rng.randrange(n)))
    return ops


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1000003 + 29)
    trng = Rng(seed)
    if seed >= 1000:
        n = rng.randint(2, 40)
        m = rng.randint(1, 60)
        shape = ("path", "star", "broom", "caterpillar", "binary", "k_ary", "random")[seed % 7]
        par = parents(shape, n, trng, rng.randint(2, 4), rng.choice([0, 50, 90]))
        if rng.random() < 0.5:
            par = relabel(trng, par, keep_root=True)
        emit(n, par, mixed_ops(n, m, rng, rng.randint(10, 60)), rng)
        return
    if seed == 0:
        sys.stdout.write(
            "5 4\n1 2\n2 3\n2 4\n4 5\n2 1\n2 5\n1 2\n2 5\n"
        )
        return
    if seed == 1:
        emit(2, [-1, 0], [(2, 0), (2, 1), (1, 1), (2, 0), (2, 1)])
        return
    if seed == 2:
        emit(1, [-1], [(2, 0), (2, 0), (2, 0)])
        return
    if seed == 10:
        par = parents("random", MAXN, trng, 2, 50)
        ops = [(1, v) for v in range(1, MAXN)]
        rng.shuffle(ops)
        emit(MAXN, par, ops)
        return
    if seed == 11:
        par = parents("path", MAXN, trng)
        emit(MAXN, par, [(2, rng.randrange(MAXN)) for _ in range(MAXM)])
        return
    if seed == 12:
        par = relabel(trng, parents("path", MAXN, trng), keep_root=True)
        emit(MAXN, par, mixed_ops(MAXN, MAXM, rng, 30), rng)
        return
    plans = {
        3: ("path", 2, 50, 30),
        4: ("star", 2, 50, 30),
        5: ("random", 2, 50, 30),
        6: ("random", 2, 95, 30),
        7: ("binary", 2, 50, 30),
        8: ("caterpillar", 2, 50, 30),
        9: ("broom", 2, 50, 30),
        13: ("random", 2, 0, 70),
    }
    if seed in plans:
        shape, k, deep, paint = plans[seed]
        par = parents(shape, MAXN, trng, k, deep)
        emit(MAXN, par, mixed_ops(MAXN, MAXM, rng, paint))
        return
    raise SystemExit(f"unknown seed {seed}")


if __name__ == "__main__":
    main()
