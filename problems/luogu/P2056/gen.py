#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""luogu-P2056 (洛谷 P2056、ZJOI2007) の入力を作る。1 行目に n、続けて n - 1 本の辺 (1 始まり)、続けて Q、
続けて Q 個の操作を出す。操作は "C i" (部屋 i の明かりを切り替える) か "G" (明かりの消えている 2 部屋の
距離の最大の問い)。最初はどの部屋の明かりも消えている。

seed 0 から 13 は本番のケース。
  0 は問題文の例 (n = 8)。
  1 は n = 1 (G、C 1、G、C 1、G で 0、-1、0)、2 は n = 2。
  3 は道 (n = 10^5、Q = 5 * 10^5)、4 は星、5 は乱択木 (深い割合 50) で、どれも切り替え 30%・問い 70%。
  6 は完全二分木、7 は深い乱択木 (95%)、8 は毛虫で、n = 10^5、Q = 10^5。
  9 は道で、明かりを全部消してから全部戻す (有効な頂点が 0 個と 1 個になる時点を必ず通る)。
  10 は星で、明かりを全部消してから 1 個ずつ点けて、また消す。
  11 はほうき (道の先に葉をまとめて付ける) で、道の端と葉の切り替えを混ぜる (遅くなりやすい形)。
  12 は道の番号を付け替え、辺の順と向きを混ぜたもの。
  13 は深い乱択木で、切り替えを 1 つの葉に 80% 集める。
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さな入力 (n は 1 から 12、Q は 1 から 40)。
"""
import random
import sys
from pathlib import Path

# 問題は problems/luogu/P2056/ にあり、problems/_shared/tree/ の生成器を読む。
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "_shared" / "tree"))
from shapes import Rng, parents, relabel  # noqa: E402

MAXN = 10**5
MAXQ = 5 * 10**5


def ops_random(n: int, q: int, rng: random.Random, query_percent: int = 70) -> list[int | None]:
    """切り替えと問いを混ぜる。None は G、整数は C の頂点 (0 始まり)。"""
    ops = []
    for _ in range(q):
        if rng.randrange(100) < query_percent:
            ops.append(None)
        else:
            ops.append(rng.randrange(n))
    return ops


def ops_all_off_on(n: int) -> list[int | None]:
    """G、明かりを全部消す (C を 1 つずつ、G 付き)、明かりを全部点ける (C を 1 つずつ、G 付き)。"""
    ops: list[int | None] = [None]
    for i in range(n):
        ops += [i, None]
    for i in range(n):
        ops += [i, None]
    return ops


def ops_concentrated(n: int, q: int, rng: random.Random, target: int, percent: int) -> list[int | None]:
    """percent の割合で target を切り替え、残りは乱択。問いは半分。"""
    ops = []
    for _ in range(q):
        if rng.randrange(2):
            ops.append(None)
        elif rng.randrange(100) < percent:
            ops.append(target)
        else:
            ops.append(rng.randrange(n))
    return ops


def emit(n: int, par: list[int], ops: list[int | None], rng: random.Random | None = None) -> None:
    """親の列 (0 始まり、根は 0) と操作の列を、1 始まりに直して出す。rng を渡すと辺の順と向きを混ぜる。"""
    es = [(p, v) for v, p in enumerate(par) if p != -1]
    if rng is not None:
        rng.shuffle(es)
        es = [(v, u) if rng.random() < 0.5 else (u, v) for u, v in es]
    out = [str(n)]
    out += [f"{u + 1} {v + 1}" for u, v in es]
    out.append(str(len(ops)))
    out += ["G" if o is None else f"C {o + 1}" for o in ops]
    sys.stdout.write("\n".join(out) + "\n")


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1000003 + 7)
    trng = Rng(seed)
    if seed >= 1000:
        n = rng.randint(1, 12)
        q = rng.randint(1, 40)
        par = [-1] + [rng.randrange(i) if rng.randrange(2) else i - 1 for i in range(1, n)]
        if rng.randrange(4) == 0:
            ops = ops_all_off_on(n)[:q]
            while len(ops) < q:
                ops.append(rng.randrange(n) if rng.randrange(3) else None)
        else:
            ops = ops_random(n, q, rng, rng.choice([0, 30, 70, 100]))
        emit(n, par, ops)
        return
    if seed == 0:
        es = [(1, 2), (2, 3), (3, 4), (3, 5), (3, 6), (6, 7), (6, 8)]
        ops: list[int | None] = [None, 0, None, 1, None, 0, None]
        out = ["8"] + [f"{u} {v}" for u, v in es] + [str(len(ops))]
        out += ["G" if o is None else f"C {o + 1}" for o in ops]
        sys.stdout.write("\n".join(out) + "\n")
        return
    if seed == 1:
        emit(1, [-1], [None, 0, None, 0, None])
        return
    if seed == 2:
        emit(2, [-1, 0], ops_random(2, 8, rng, 50))
        return
    n = MAXN
    if seed == 3:
        emit(n, parents("path", n, trng), ops_random(n, MAXQ, rng))
    elif seed == 4:
        emit(n, parents("star", n, trng), ops_random(n, MAXQ, rng))
    elif seed == 5:
        emit(n, parents("random", n, trng, deep_percent=50), ops_random(n, MAXQ, rng))
    elif seed == 6:
        emit(n, parents("binary", n, trng), ops_random(n, 10**5, rng))
    elif seed == 7:
        emit(n, parents("random", n, trng, deep_percent=95), ops_random(n, 10**5, rng))
    elif seed == 8:
        emit(n, parents("caterpillar", n, trng), ops_random(n, 10**5, rng))
    elif seed == 9:
        emit(n, parents("path", n, trng), ops_all_off_on(n))
    elif seed == 10:
        emit(n, parents("star", n, trng), ops_all_off_on(n))
    elif seed == 11:
        emit(n, parents("broom", n, trng), ops_concentrated(n, 10**5, rng, 0, 50))
    elif seed == 12:
        emit(n, relabel(trng, parents("path", n, trng)), ops_random(n, 10**5, rng), rng)
    elif seed == 13:
        emit(n, parents("random", n, trng, deep_percent=95), ops_concentrated(n, 10**5, rng, n - 1, 80))
    else:
        raise SystemExit(f"seed {seed} は使いません")


if __name__ == "__main__":
    main()
