#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""luogu-P6329 (震波) の入力を作る。1 行目に n と m、2 行目に頂点の値、続けて n - 1 本の辺
(1 始まり)、続けて m 個の操作を出す。

問いの答えで x、y、k を xor して暗号にするので、この生成器は復号した操作の答えも計算する。使う計算は
ケースごとに変える (重心分解の表、道の Fenwick 木、星の式、k = 0 のときの値)。どれも復号した値どうしの
答えなので、提出の復号と同じ列になる。

seed 0 から 12 は本番のケース。
  0 は問題文の例 (標本の値は問題文のまま)。1 は n = 1、2 は n = 2。
  3 は道、4 は星で、どれも n = m = 10^5、値は 1 から 10^4、問いと代入を混ぜ、k は 0 から n - 1 の一様乱択。
  5 は乱択木 (深い割合 50)、6 は完全二分木、7 は深い乱択木 (95)、12 は毛虫で、3 から 4 と同じ混ぜ方。
  8 は道で値がすべて 1、k は 0、1、n - 1 から選ぶ。9 は星で値がすべて 10^4、k = n - 1 の問いだけ。
  10 は道で代入だけを並べ、最後に問いを 1 つ置く。11 は乱択木で問いだけ、k = 0 (答えは頂点の値)。
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さな入力 (n は 1 から 12、m は 1 から 40)。
"""
import random
import sys
from pathlib import Path

# 問題は problems/luogu/P6329/ にあり、problems/_shared/tree/ の生成器を読む。
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "_shared" / "tree"))
from shapes import Rng, parents, relabel  # noqa: E402

MAXN = 10**5
MAXM = 10**5
MAXV = 10**4


def centroid_records(n: int, g: list[list[int]]) -> list[list[tuple[int, int]]]:
    """重心分解。頂点ごとに (重心, 距離) を根から手前への順に積み、最後に反転して返す。"""
    dead = [False] * n
    recs: list[list[tuple[int, int]]] = [[] for _ in range(n)]
    sz = [0] * n
    p1 = [-1] * n
    p2 = [-1] * n
    dist = [0] * n
    comp: list[int] = []
    q: list[int] = []
    stk = [(0, -1)]
    while stk:
        r, pc = stk.pop()
        comp.clear()
        comp.append(r)
        p1[r] = -1
        i = 0
        while i < len(comp):
            v = comp[i]
            i += 1
            for u in g[v]:
                if not dead[u] and u != p1[v]:
                    p1[u] = v
                    comp.append(u)
        total = len(comp)
        for i in range(total - 1, -1, -1):
            v = comp[i]
            s = 1
            for u in g[v]:
                if not dead[u] and p1[u] == v:
                    s += sz[u]
            sz[v] = s
        c = r
        for u in comp:
            mx = total - sz[u]
            for v in g[u]:
                if not dead[v] and p1[v] == u and sz[v] > mx:
                    mx = sz[v]
            if mx * 2 <= total:
                c = u
                break
        q.clear()
        q.append(c)
        p2[c] = -1
        dist[c] = 0
        i = 0
        while i < len(q):
            v = q[i]
            i += 1
            recs[v].append((c, dist[v]))
            for u in g[v]:
                if not dead[u] and u != p2[v]:
                    p2[u] = v
                    dist[u] = dist[v] + 1
                    q.append(u)
        dead[c] = True
        for u in g[c]:
            if not dead[u]:
                stk.append((u, c))
    for v in range(n):
        recs[v].reverse()
    return recs


def centroid_answers(n: int, values: list[int], edges: list[tuple[int, int]], ops: list[tuple[int, int, int]]) -> list[int]:
    """重心分解と、重心ごとの距離を添字にした Fenwick 木で、問いの答えを操作の順に返す。"""
    g: list[list[int]] = [[] for _ in range(n)]
    for u, v in edges:
        g[u].append(v)
        g[v].append(u)
    recs = centroid_records(n, g)
    maxd = [0] * n
    maxg = [-1] * n
    for v in range(n):
        r = recs[v]
        for i, (c, d) in enumerate(r):
            if d > maxd[c]:
                maxd[c] = d
            if i + 1 < len(r) and r[i + 1][1] > maxg[c]:
                maxg[c] = r[i + 1][1]
    fw = [[0] * (maxd[c] + 2) for c in range(n)]
    gw = [[0] * (maxg[c] + 2) if maxg[c] >= 0 else [0] for c in range(n)]
    vals = list(values)

    def add(bit: list[int], d: int, x: int) -> None:
        i = d + 1
        ln = len(bit) - 1
        while i <= ln:
            bit[i] += x
            i += i & -i

    def pref(bit: list[int], d: int) -> int:
        if d < 0:
            return 0
        ln = len(bit) - 1
        if d > ln - 1:
            d = ln - 1
        i = d + 1
        s = 0
        while i > 0:
            s += bit[i]
            i -= i & -i
        return s

    for v in range(n):
        if vals[v]:
            r = recs[v]
            for i, (c, d) in enumerate(r):
                add(fw[c], d, vals[v])
                if i + 1 < len(r):
                    add(gw[c], r[i + 1][1], vals[v])
    ans: list[int] = []
    for t, x, y in ops:
        if t == 0:
            k = y
            r = recs[x]
            s = pref(fw[r[0][0]], k)
            prev = r[0][0]
            for i in range(1, len(r)):
                c, d = r[i]
                if k >= d:
                    kk = k - d
                    s += pref(fw[c], kk) - pref(gw[prev], kk)
                prev = c
            ans.append(s)
        else:
            delta = y - vals[x]
            vals[x] = y
            r = recs[x]
            for i, (c, d) in enumerate(r):
                add(fw[c], d, delta)
                if i + 1 < len(r):
                    add(gw[c], r[i + 1][1], delta)
    return ans


def path_answers(n: int, values: list[int], ops: list[tuple[int, int, int]]) -> list[int]:
    """道 (頂点 i と i + 1 が辺) で、値を入れた Fenwick 木から区間の和を出す。"""
    bit = [0] * (n + 1)
    vals = list(values)

    def add(i: int, x: int) -> None:
        i += 1
        while i <= n:
            bit[i] += x
            i += i & -i

    def pref(i: int) -> int:
        s = 0
        while i > 0:
            s += bit[i]
            i -= i & -i
        return s

    for i, v in enumerate(values):
        if v:
            add(i, v)
    ans: list[int] = []
    for t, x, y in ops:
        if t == 0:
            k = y
            lo = max(0, x - k)
            hi = min(n - 1, x + k)
            ans.append(pref(hi + 1) - pref(lo))
        else:
            add(x, y - vals[x])
            vals[x] = y
    return ans


def star_answers(n: int, values: list[int], ops: list[tuple[int, int, int]]) -> list[int]:
    """星 (中心は頂点 0) で、値の和だけを持つ。"""
    vals = list(values)
    total = sum(vals)
    ans: list[int] = []
    for t, x, y in ops:
        if t == 0:
            k = y
            if x == 0:
                s = vals[0] if k == 0 else total
            else:
                s = vals[x] if k == 0 else (vals[x] + vals[0] if k == 1 else total)
            ans.append(s)
        else:
            total += y - vals[x]
            vals[x] = y
    return ans


def mixed_ops(n: int, m: int, rng: random.Random, query_percent: int, k_choices=None) -> list[tuple[int, int, int]]:
    ops = []
    for _ in range(m):
        if rng.randrange(100) < query_percent:
            x = rng.randrange(n)
            k = k_choices(rng) if k_choices else rng.randrange(n)
            ops.append((0, x, k))
        else:
            ops.append((1, rng.randrange(n), rng.randint(1, MAXV)))
    return ops


def emit(n: int, values: list[int], edges: list[tuple[int, int]], ops: list[tuple[int, int, int]], answers: list[int]) -> None:
    last = 0
    ai = 0
    out = [f"{n} {len(ops)}", " ".join(map(str, values))]
    out += [f"{u + 1} {v + 1}" for u, v in edges]
    for t, x, y in ops:
        if t == 0:
            out.append(f"0 {((x + 1) ^ last)} {y ^ last}")
            last = answers[ai]
            ai += 1
        else:
            out.append(f"1 {((x + 1) ^ last)} {y ^ last}")
    sys.stdout.write("\n".join(out) + "\n")


def tree_edges(n: int, par: list[int]) -> list[tuple[int, int]]:
    return [(p, v) for v, p in enumerate(par) if p != -1]


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1000003 + 41)
    trng = Rng(seed)
    if seed >= 1000:
        n = rng.randint(1, 12)
        m = rng.randint(1, 40)
        shape = ("path", "star", "broom", "caterpillar", "binary", "k_ary", "random")[seed % 7]
        par = parents(shape, n, trng, rng.randint(2, 4), rng.choice([0, 50, 90]))
        if rng.random() < 0.5:
            par = relabel(trng, par, keep_root=True)
        values = [rng.randint(1, 10) for _ in range(n)]
        ops = mixed_ops(n, m, rng, rng.randint(20, 80))
        emit(n, values, tree_edges(n, par), ops, centroid_answers(n, values, tree_edges(n, par), ops))
        return
    if seed == 0:
        values = [1, 10, 100, 1000, 10000, 100000, 1000000, 10000000]
        edges = [(0, 1), (0, 2), (1, 3), (1, 4), (2, 5), (2, 6), (2, 7)]
        emit(8, values, edges, [(0, 2, 1)], centroid_answers(8, values, edges, [(0, 2, 1)]))
        return
    if seed == 1:
        values, edges = [7], []
        ops = [(0, 0, 0), (1, 0, 5), (0, 0, 0), (1, 0, MAXV), (0, 0, 0)]
        emit(1, values, edges, ops, [7, 5, MAXV])
        return
    if seed == 2:
        values, edges = [3, 9], [(0, 1)]
        ops = mixed_ops(2, 30, rng, 60, lambda r: r.randrange(2))
        emit(2, values, edges, ops, centroid_answers(2, values, edges, ops))
        return
    big = {
        3: "path",
        4: "star",
        5: "random",
        6: "binary",
        7: "deep",
        12: "caterpillar",
    }
    if seed in big:
        shape = big[seed]
        if shape == "path":
            par = parents("path", MAXN, trng)
        elif shape == "star":
            par = parents("star", MAXN, trng)
        elif shape == "binary":
            par = parents("binary", MAXN, trng)
        elif shape == "caterpillar":
            par = parents("caterpillar", MAXN, trng)
        elif shape == "deep":
            par = parents("random", MAXN, trng, 2, 95)
        else:
            par = parents("random", MAXN, trng, 2, 50)
        edges = tree_edges(MAXN, par)
        values = [rng.randint(1, MAXV) for _ in range(MAXN)]
        ops = mixed_ops(MAXN, MAXM, rng, 60)
        if shape == "path":
            answers = path_answers(MAXN, values, ops)
        elif shape == "star":
            answers = star_answers(MAXN, values, ops)
        else:
            answers = centroid_answers(MAXN, values, edges, ops)
        emit(MAXN, values, edges, ops, answers)
        return
    if seed == 8:
        par = parents("path", MAXN, trng)
        values = [1] * MAXN
        ops = mixed_ops(MAXN, MAXM, rng, 70, lambda r: r.choice([0, 1, MAXN - 1]))
        emit(MAXN, values, tree_edges(MAXN, par), ops, path_answers(MAXN, values, ops))
        return
    if seed == 9:
        par = parents("star", MAXN, trng)
        values = [MAXV] * MAXN
        ops = [(0, rng.randrange(MAXN), MAXN - 1) for _ in range(MAXM)]
        emit(MAXN, values, tree_edges(MAXN, par), ops, star_answers(MAXN, values, ops))
        return
    if seed == 10:
        par = parents("path", MAXN, trng)
        values = [rng.randint(1, MAXV) for _ in range(MAXN)]
        ops = [(1, rng.randrange(MAXN), rng.randint(1, MAXV)) for _ in range(MAXM - 1)]
        ops.append((0, rng.randrange(MAXN), rng.randrange(MAXN)))
        emit(MAXN, values, tree_edges(MAXN, par), ops, path_answers(MAXN, values, ops))
        return
    if seed == 11:
        par = parents("random", MAXN, trng, 2, 50)
        values = [rng.randint(1, MAXV) for _ in range(MAXN)]
        ops = [(0, rng.randrange(MAXN), 0) for _ in range(MAXM)]
        answers = [values[x] for _, x, _ in ops]
        emit(MAXN, values, tree_edges(MAXN, par), ops, answers)
        return
    raise SystemExit(f"unknown seed {seed}")


if __name__ == "__main__":
    main()
