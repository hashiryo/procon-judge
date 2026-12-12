#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""luogu-P3206 (洛谷 P3206, [HNOI2010]) の入力を作る。1 行目に n m q、続けて m 本の道 (x y z、1 始まり)、
続けて q 個の通知 (k d、k は 1 始まり) を出す。道の両端の組は重複してよく (平行辺)、自己ループは出さない
(n = 1 のときだけ、m = 1 の自己ループ 1 本)。どの時点でも全都市がつながるように、道は全域木を含めて作る。
問題文 (Hydro の写し) は 1 <= x_i, y_i <= n としか書いておらず、平行辺を禁じていない。自己ループは
明記が無いので、n = 1 で必ずそうなる場合のほかは入れない。

seed 0 から 14 は本番のケース。
  0 は問題文の例。1 は n = 1 (自己ループ 1 本)。2 は n = 2 で道 1 本。3 は制約いっぱいの乱択。
  4 は星、5 は重みの種類が少ない形 (0、1、2 だけ)。6 は重みが増えるだけ、7 は減るだけ。
  8 は同じ道を何度も書き換える形。9 は道 1 本ずつの鎖で、鎖の道だけを書き換える形。
  10 は頂点 300 の完全グラフ。11 は制約いっぱいの乱択で、乱数の種だけを変えたもの。
  12 は同じ端点の組の道を何本も持つ形。13 は鎖の道の平行辺の片方だけを何度も書き換える形。
  14 は平行辺の重みを入れ替える形。
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さな入力 (n は 1 から 10、m は 20 まで、q は 40 まで) で、
平行辺も混ぜる。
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


def parallel_pairs(n: int, m: int, rng: random.Random, pool: int) -> list[tuple[int, int]]:
    """全域木 (鎖) を含む m 本の辺を返す。両端の組は重複してよい。
    鎖の辺に加えて、鎖に無い組を pool 種類だけ選び、残りの辺はその中から重複させて埋める。"""
    chain = [(v - 1, v) for v in range(1, n)]
    extra: list[tuple[int, int]] = []
    used = set(chain)
    while len(extra) < pool and len(chain) + len(extra) < m:
        a, b = rng.randrange(n), rng.randrange(n)
        if a == b:
            continue
        k = (a, b) if a < b else (b, a)
        if k in used:
            continue
        used.add(k)
        extra.append(k)
    pairs = chain + extra
    while len(pairs) < m:
        pairs.append(rng.choice(extra) if extra else rng.choice(chain))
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
            total = n * (n - 1) // 2
            pool = rng.randint(0, min(10, total - (n - 1)))
            pairs = parallel_pairs(n, rng.randint(n - 1, 20), rng, pool)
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
    if seed == 12:
        # 同じ端点の組の道を何本も持つ形。
        pairs = parallel_pairs(MAXN, MAXM, rng, MAXM // 4)
        zs = [rng.randint(0, MAXZ) for _ in pairs]
        emit(MAXN, pairs, zs, random_ops(MAXM, MAXQ, rng))
        return
    if seed == 13:
        # 鎖の道の平行辺の片方だけを何度も書き換える形。最初の n - 1 本が鎖で、次の n - 1 本がその平行辺。
        n = MAXN
        chain = [(v - 1, v) for v in range(1, n)]
        pairs = chain + chain
        while len(pairs) < MAXM:
            pairs.append(rng.choice(chain))
        zs = [rng.randint(0, MAXZ) for _ in pairs]
        ops = [(rng.randrange(n - 1, 2 * (n - 1)), rng.randint(0, MAXZ)) for _ in range(MAXQ)]
        emit(n, pairs, zs, ops)
        return
    if seed == 14:
        # 平行辺の重みを入れ替える形。同じ組の 2 本の重みを、通知 2 個で入れ替える。
        n = 2000
        chain = [(v - 1, v) for v in range(1, n)]
        groups: list[tuple[int, int]] = []
        used = set(chain)
        while len(groups) < 1000:
            a, b = rng.randrange(n), rng.randrange(n)
            if a == b:
                continue
            k = (a, b) if a < b else (b, a)
            if k in used:
                continue
            used.add(k)
            groups.append(k)
        pairs = list(chain)
        members: list[tuple[int, int]] = []
        for k in groups:
            start = len(pairs)
            pairs.extend([k, k, k, k, k])
            members.append((start, start + 1))
        while len(pairs) < MAXM:
            pairs.append(rng.choice(groups))
        zs = [rng.randint(0, MAXZ) for _ in pairs]
        cur = list(zs)
        ops = []
        for _ in range(MAXQ // 2):
            i, j = members[rng.randrange(len(members))]
            wi, wj = cur[i], cur[j]
            cur[i] = wj
            cur[j] = wi
            ops.append((i, wj))
            ops.append((j, wi))
        emit(n, pairs, zs, ops)
        return
    raise SystemExit(f"unknown seed {seed}")


if __name__ == "__main__":
    main()
