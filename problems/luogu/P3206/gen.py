#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""luogu-P3206 (洛谷 P3206, [HNOI2010]) の入力を作る。1 行目に n m q、続けて m 本の道 (x y z、1 始まり)、
続けて q 個の通知 (k d、k は 1 始まり) を出す。道の両端の組は重複させず、自己ループも出さない
(n = 1 のときだけ、m = 1 の自己ループ 1 本)。どの時点でも全都市がつながるように、道は全域木を含めて作る。

seed 0 から 11 は本番のケース。
  0 は問題文の例。1 は n = 1 (自己ループ 1 本)。2 は n = 2 で道 1 本。3 は制約いっぱいの乱択。
  4 は星、5 は重みの種類が少ない形 (0、1、2 だけ)。6 は重みが増えるだけ、7 は減るだけ。
  8 は同じ道を何度も書き換える形。9 は道 1 本ずつの鎖で、鎖の道だけを書き換える形。
  10 は頂点 300 の完全グラフ。11 は制約いっぱいの乱択で、乱数の種だけを変えたもの。
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さな入力 (n は 1 から 10、m は 20 まで、q は 40 まで)。
"""
import random
import sys

MAXN = 2 * 10**4
MAXM = 5 * 10**4
MAXQ = 5 * 10**4
MAXZ = 5 * 10**7


def connected_pairs(n: int, m: int, rng: random.Random) -> list[tuple[int, int]]:
    """全域木 (鎖) を含む、両端の組が重複しない m 本の辺を返す。n = 1 のときは自己ループ 1 本。"""
    if n == 1:
        return [(0, 0)]
    pairs = [(v - 1, v) for v in range(1, n)]
    used = set(pairs)
    while len(pairs) < m:
        a, b = rng.randrange(n), rng.randrange(n)
        if a == b:
            continue
        k = (a, b) if a < b else (b, a)
        if k in used:
            continue
        used.add(k)
        pairs.append(k)
    rng.shuffle(pairs)
    return pairs


def emit(n: int, pairs: list[tuple[int, int]], zs: list[int], ops: list[tuple[int, int]]) -> None:
    out = [f"{n} {len(pairs)} {len(ops)}"]
    out += [f"{u + 1} {v + 1} {w}" for (u, v), w in zip(pairs, zs)]
    out += [f"{k + 1} {d}" for k, d in ops]
    sys.stdout.write("\n".join(out) + "\n")


def random_ops(m: int, q: int, rng: random.Random, lo: int = 0, hi: int = MAXZ) -> list[tuple[int, int]]:
    return [(rng.randrange(m), rng.randint(lo, hi)) for _ in range(q)]


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1000003 + 41)
    if seed >= 1000:
        n = rng.randint(1, 10)
        if n == 1:
            pairs = [(0, 0)]
        else:
            pairs = connected_pairs(n, rng.randint(n - 1, min(20, n * (n - 1) // 2)), rng)
        zs = [rng.randint(0, 20) for _ in pairs]
        ops = random_ops(len(pairs), rng.randint(1, 40), rng, 0, 20)
        emit(n, pairs, zs, ops)
        return
    if seed == 0:
        pairs = [(0, 1), (1, 2), (2, 3), (3, 4), (4, 0)]
        zs = [1, 2, 3, 4, 5]
        emit(5, pairs, zs, [(0, 6), (0, 1), (4, 3)])
        return
    if seed == 1:
        emit(1, [(0, 0)], [7], [(0, 3), (0, 0), (0, MAXZ)])
        return
    if seed == 2:
        emit(2, [(0, 1)], [9], [(0, 4), (0, 9), (0, 0)])
        return
    if seed == 3:
        pairs = connected_pairs(MAXN, MAXM, rng)
        zs = [rng.randint(0, MAXZ) for _ in pairs]
        emit(MAXN, pairs, zs, random_ops(MAXM, MAXQ, rng))
        return
    if seed == 4:
        n = MAXN
        pairs = [(0, v) for v in range(1, n)]
        used = set(pairs)
        while len(pairs) < MAXM:
            a, b = rng.randrange(n), rng.randrange(n)
            if a == b:
                continue
            k = (a, b) if a < b else (b, a)
            if k in used:
                continue
            used.add(k)
            pairs.append(k)
        rng.shuffle(pairs)
        zs = [rng.randint(0, MAXZ) for _ in pairs]
        emit(n, pairs, zs, random_ops(MAXM, MAXQ, rng))
        return
    if seed == 5:
        pairs = connected_pairs(MAXN, MAXM, rng)
        zs = [rng.randint(0, 2) for _ in pairs]
        emit(MAXN, pairs, zs, random_ops(MAXM, MAXQ, rng, 0, 2))
        return
    if seed == 6:
        # 重みが増えるだけの更新。
        pairs = connected_pairs(MAXN, MAXM, rng)
        zs = [rng.randint(0, MAXZ) for _ in pairs]
        cur = list(zs)
        ops = []
        for _ in range(MAXQ):
            k = rng.randrange(MAXM)
            cur[k] = rng.randint(cur[k], MAXZ)
            ops.append((k, cur[k]))
        emit(MAXN, pairs, zs, ops)
        return
    if seed == 7:
        # 重みが減るだけの更新。
        pairs = connected_pairs(MAXN, MAXM, rng)
        zs = [rng.randint(0, MAXZ) for _ in pairs]
        cur = list(zs)
        ops = []
        for _ in range(MAXQ):
            k = rng.randrange(MAXM)
            cur[k] = rng.randint(0, cur[k])
            ops.append((k, cur[k]))
        emit(MAXN, pairs, zs, ops)
        return
    if seed == 8:
        # 同じ道を何度も書き換える。
        pairs = connected_pairs(MAXN, MAXM, rng)
        zs = [rng.randint(0, MAXZ) for _ in pairs]
        ops = []
        for _ in range(MAXQ):
            ops.append((0, rng.randint(0, MAXZ)))
        emit(MAXN, pairs, zs, ops)
        return
    if seed == 9:
        # 鎖の道だけを書き換える。
        n = MAXN
        pairs = [(v - 1, v) for v in range(1, n)]
        zs = [rng.randint(0, MAXZ) for _ in pairs]
        ops = [(rng.randrange(len(pairs)), rng.randint(0, MAXZ)) for _ in range(MAXQ)]
        emit(n, pairs, zs, ops)
        return
    if seed == 10:
        # 頂点 300 の完全グラフ。
        n = 300
        pairs = [(a, b) for a in range(n) for b in range(a + 1, n)]
        zs = [rng.randint(0, MAXZ) for _ in pairs]
        emit(n, pairs, zs, random_ops(len(pairs), MAXQ, rng))
        return
    if seed == 11:
        pairs = connected_pairs(MAXN, MAXM, rng)
        zs = [rng.randint(0, MAXZ) for _ in pairs]
        emit(MAXN, pairs, zs, random_ops(MAXM, MAXQ, rng))
        return
    raise SystemExit(f"unknown seed {seed}")


if __name__ == "__main__":
    main()
