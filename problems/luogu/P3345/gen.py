#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""luogu-P3345 (洛谷 P3345、ZJOI2015) の入力を作る。1 行目に n と Q、続けて n - 1 本の辺
(1 始まり、重み 1 <= c <= 10^3)、続けて Q 個の操作 (u e、1 始まり) を出す。e は兵力の増減で、どの時点でも
兵力が 0 以上になるように作る。

seed 0 から 13 は本番のケース。
  0 は問題文の例 (n = 10、例の辺と操作)。
  1 は n = 1、2 は n = 2 (問題文の下限の次の大きさ)。
  3 は道 (重み 1)、4 は道 (重み 10^3) で、どれも n = Q = 10^5。4 は兵力を道の片端に集め、供給所の探索が
    点分木を深く降りる形にする。
  5 は次数 20 以下の乱択木、6 は完全二分木、7 は深い乱択木 (95%)、8 は毛虫、9 は 19 分木 (次数 20 以下) で、
    どれも n = Q = 10^5。
  10 は星 (n = 21、次数 20 以下)。
  11 は道の番号を付け替え、辺の順と向きを混ぜたもの (n = Q = 10^5)。
  12 は深い乱択木で兵力を 1 つの葉に集める (n = Q = 10^5)。
  13 は乱択木で操作をすべて 1 頂点に集める (n = Q = 10^5)。
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さな入力 (n は 1 から 12、Q は 1 から 40、e は -10 から 10)。
"""
import random
import sys
from pathlib import Path

# 問題は problems/luogu/P3345/ にあり、problems/_shared/tree/ の生成器を読む。
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "_shared" / "tree"))
from shapes import Rng, parents, relabel  # noqa: E402

MAXN = 10**5
MAXQ = 10**5
MAXW = 10**3
MAXE = 10**3


def parents_capped(rng: random.Random, n: int, cap: int, deep_percent: int = 0) -> list[int]:
    """次数の上限 cap の乱択木。deep_percent の割合で i - 1 に付けて深い形にする。

    親は「子の数が cap 未満の頂点」から一様に選ぶ。どの頂点も次数が cap + 1 を超えない。
    """
    par = [-1]
    child = [0] * n
    idx = [0] + [-1] * (n - 1)  # avail の中の位置
    avail = [0]

    def take(p: int) -> None:
        ci = idx[p]
        child[p] += 1
        if child[p] >= cap:
            last = avail[-1]
            avail[ci] = last
            idx[last] = ci
            avail.pop()
            idx[p] = -1

    for i in range(1, n):
        if deep_percent and rng.randrange(100) < deep_percent and child[i - 1] < cap:
            p = i - 1
        else:
            p = avail[rng.randrange(len(avail))]
        par.append(p)
        take(p)
        idx[i] = len(avail)
        avail.append(i)
    return par


def ops_random(n: int, q: int, rng: random.Random, e_hi: int = MAXE) -> list[tuple[int, int]]:
    """兵力の増減を一様に混ぜる。減らして負になるところは、0 までで止める。"""
    d = [0] * n
    ops = []
    for _ in range(q):
        u = rng.randrange(n)
        e = rng.randint(-e_hi, e_hi)
        if d[u] + e < 0:
            e = -min(d[u], e_hi)
        d[u] += e
        ops.append((u, e))
    return ops


def ops_concentrated(n: int, q: int, rng: random.Random, target: int, percent: int, e_hi: int = MAXE) -> list[tuple[int, int]]:
    """percent の割合で target の兵力を増やし、残りは乱択で増減する。"""
    d = [0] * n
    ops = []
    for _ in range(q):
        if rng.randrange(100) < percent:
            u = target
            e = rng.randint(0, e_hi)
        else:
            u = rng.randrange(n)
            e = rng.randint(-e_hi, e_hi)
            if d[u] + e < 0:
                e = -min(d[u], e_hi)
        d[u] += e
        ops.append((u, e))
    return ops


def emit(n: int, par: list[int], wpar: list[int], ops: list[tuple[int, int]], rng: random.Random | None = None) -> None:
    """親の列 (0 始まり、根は 0) と、辺ごとの重みと操作の列を、1 始まりに直して出す。
    rng を渡すと辺の順と向きを混ぜる。"""
    es = [(p, v, wpar[v]) for v, p in enumerate(par) if p != -1]
    if rng is not None:
        rng.shuffle(es)
        es = [(v, u, w) if rng.random() < 0.5 else (u, v, w) for u, v, w in es]
    out = [f"{n} {len(ops)}"]
    out += [f"{u + 1} {v + 1} {w}" for u, v, w in es]
    out += [f"{u + 1} {e}" for u, e in ops]
    sys.stdout.write("\n".join(out) + "\n")


def random_weights(rng: random.Random, n: int) -> list[int]:
    return [0] + [rng.randint(1, MAXW) for _ in range(1, n)]


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1000003 + 31)
    trng = Rng(seed)
    if seed >= 1000:
        n = rng.randint(1, 12)
        q = rng.randint(1, 40)
        par = parents_capped(rng, n, 19)
        emit(n, par, [0] + [rng.randint(1, 10) for _ in range(1, n)], ops_random(n, q, rng, e_hi=10))
        return
    if seed == 0:
        edges = [(1, 2, 1), (2, 3, 1), (2, 4, 1), (1, 5, 1), (2, 6, 1), (2, 7, 1), (5, 8, 1), (7, 9, 1), (1, 10, 1)]
        ops = [(3, 1), (2, 1), (8, 1), (3, 1), (4, 1)]
        out = ["10 5"] + [f"{u} {v} {w}" for u, v, w in edges] + [f"{u} {e}" for u, e in ops]
        sys.stdout.write("\n".join(out) + "\n")
        return
    if seed == 1:
        n, q = 1, 5
        emit(n, [-1], [0], [(0, rng.randint(0, MAXE)) for _ in range(q)])
        return
    if seed == 2:
        n, q = 2, 6
        emit(n, parents_capped(rng, n, 19), random_weights(rng, n), ops_random(n, q, rng))
        return
    n, q = MAXN, MAXQ
    if seed == 3:
        emit(n, parents("path", n, trng), [0] + [1] * (n - 1), ops_random(n, q, rng))
    elif seed == 4:
        emit(n, parents("path", n, trng), [0] + [MAXW] * (n - 1), ops_concentrated(n, q, rng, 0, 80))
    elif seed == 5:
        emit(n, parents_capped(rng, n, 19), random_weights(rng, n), ops_random(n, q, rng))
    elif seed == 6:
        emit(n, parents("binary", n, trng), random_weights(rng, n), ops_random(n, q, rng))
    elif seed == 7:
        emit(n, parents_capped(rng, n, 19, deep_percent=95), random_weights(rng, n), ops_random(n, q, rng))
    elif seed == 8:
        emit(n, parents("caterpillar", n, trng), random_weights(rng, n), ops_random(n, q, rng))
    elif seed == 9:
        emit(n, parents("k_ary", n, trng, k=19), random_weights(rng, n), ops_random(n, q, rng))
    elif seed == 10:
        emit(21, parents("star", 21, trng), random_weights(rng, 21), ops_random(21, q, rng))
    elif seed == 11:
        emit(n, relabel(trng, parents("path", n, trng)), random_weights(rng, n), ops_random(n, q, rng), rng)
    elif seed == 12:
        emit(n, parents_capped(rng, n, 19, deep_percent=95), random_weights(rng, n), ops_concentrated(n, q, rng, n - 1, 80))
    elif seed == 13:
        emit(n, parents_capped(rng, n, 19), random_weights(rng, n), ops_concentrated(n, q, rng, n // 2, 100))
    else:
        raise SystemExit(f"seed {seed} は使いません")


if __name__ == "__main__":
    main()
