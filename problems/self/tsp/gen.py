#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/tsp の入力を作る。1 行目に n と辺の数 m、続けて m 個の辺 (u v w) を 0 始まりで出す。

seed 0 から 13 は本番のケース。0 は n = 1 の角 (自己ループつき)、1 は辺の無い n = 2、
2 は n = 2 の両向きの辺、3 は三角形のリング、4 は AOJ DPL_2_A の例、5 は重み 0 の完全グラフ、
6 から 10 は n = 8、12、16、18、20 の密な乱択、11 は n = 20 で辺が半分の乱択、
12 は n = 20 で 0 へ入る辺を全部抜いた巡回の無い入力、13 は n = 20 のリング (巡回が一意) です。
seed 1000 以上は、愚直解 (brute.hpp) が順列の全探索で解ける n <= 9 の小さな乱択です。
"""
import random
import sys

MAXW = 1_000_000


def complete(rng: random.Random, n: int, lo: int = 0, hi: int = MAXW) -> list:
    return [(i, j, rng.randint(lo, hi)) for i in range(n) for j in range(n) if i != j]


def sparse(rng: random.Random, n: int, pct: int) -> list:
    return [(i, j, rng.randint(0, MAXW)) for i in range(n) for j in range(n)
            if i != j and rng.randrange(100) < pct]


def ring(n: int, w: int = 1) -> list:
    return [(i, (i + 1) % n, w) for i in range(n)]


def make(seed: int) -> tuple[int, list]:
    rng = random.Random(seed * 1_000_003 + 17)
    if seed == 0:
        return 1, [(0, 0, 5)]
    if seed == 1:
        return 2, []
    if seed == 2:
        return 2, [(0, 1, 5), (1, 0, 7)]
    if seed == 3:
        return 3, [(0, 1, 2), (1, 2, 3), (2, 0, 4)]
    if seed == 4:
        return 4, [(0, 1, 2), (1, 2, 3), (1, 3, 9), (2, 0, 1), (2, 3, 6), (3, 2, 4)]
    if seed == 5:
        return 6, complete(rng, 6, 0, 0)
    if seed == 6:
        return 8, complete(rng, 8)
    if seed == 7:
        return 12, complete(rng, 12)
    if seed == 8:
        return 16, complete(rng, 16)
    if seed == 9:
        return 18, complete(rng, 18)
    if seed == 10:
        return 20, complete(rng, 20)
    if seed == 11:
        return 20, sparse(rng, 20, 50)
    if seed == 12:
        # 0 へ入る辺を全部抜く。どの巡回も 0 へ戻れないので、巡回は無い。
        return 20, [e for e in complete(rng, 20) if e[1] != 0]
    if seed == 13:
        return 20, ring(20)
    if seed >= 1000:
        n = rng.randint(1, 9)
        return n, sparse(rng, n, rng.randint(0, 100))
    raise SystemExit(f"seed {seed} は 0 から 13、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    n, edges = make(seed)
    out = [f"{n} {len(edges)}"]
    out += [f"{u} {v} {w}" for u, v, w in edges]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
