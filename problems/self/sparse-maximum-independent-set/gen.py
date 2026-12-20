#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/sparse-maximum-independent-set の入力を作る。

1 行目に n m、続けて m 行に辺 u v (0 <= u, v < n) を出す。無向グラフで、自己ループ (u == v) は
無視され、同じ辺が複数回出ても 1 本として扱われる。

seed 0 から 19 は本番のケース。
  0: 例 (n = 6。三角形 0-1-2、辺 2-3、辺 3-4、孤立点 5。最大独立集合の大きさは 3)
  1: n = 0 (辺も無く、独立集合は空だけ)
  2: n = 1、辺 0 本 (1 頂点だけ。最大独立集合の大きさは 1)
  3: 自己ループと多重辺 (n = 6。道 0-1-2-3-4-5 に自己ループと逆向きの辺を足した)
  4: 孤立点が多い形 (n = 100000。最初の 300 頂点に辺 200 本、残りは孤立点)
  5: 道 (n = 100000、辺 99999 本)
  6: 輪 (n = 100000、辺 100000 本)
  7: 木 (n = 100000。頂点 v は v より小さいランダムな 1 頂点と結ぶ)
  8: 格子 (14 行 14 列、n = 196、辺 364 本)
  9: 星 (n = 100000。中心 0 と残り 99999 頂点)
  10: 完全二部グラフ K_{2,40000} (n = 40002、辺 80000 本)
  11: 小さい乱択 (n = 12、辺 18 本、自己ループと多重辺を混ぜる)
  12: 小さい乱択 (n = 24、辺 30 本、自己ループと多重辺を混ぜる)
  13: 疎な乱択 (n = 100、辺 200 本。平均次数 4)
  14: 疎な乱択 (n = 1000、辺 1500 本。平均次数 3)
  15: 疎な乱択 (n = 10000、辺 14600 本。平均次数 2.92)
  16: 疎な乱択 (n = 100000、辺 137000 本。平均次数 2.74)
  17: 次数 3 以下の乱択 (n = 1000、辺 1180 本。すべての頂点の次数が 3 以下)
  18: 成分がたくさんある形 (n = 100000。50 頂点のランダムな 3-regular な成分 2000 個)
  19: 還元が効きにくい形 (n = 130 のランダムな 3-regular なグラフ)

seed 1000 以上は、愚直解 (すべての部分集合の探索) と突き合わせる小さい乱択。
n は 0 から 24、辺の割合は 0 から 1 の乱択で、自己ループと多重辺をときどき混ぜる。
"""
import random
import sys


def example():
    return 6, [(0, 1), (1, 2), (2, 0), (2, 3), (3, 4)]


def loops_and_duplicates():
    return 6, [
        (0, 0), (0, 1), (1, 0), (1, 2), (2, 2), (2, 3),
        (3, 4), (4, 3), (4, 5), (5, 5),
    ]


def path(n):
    return n, [(i, i + 1) for i in range(n - 1)]


def cycle(n):
    return n, [(i, (i + 1) % n) for i in range(n)]


def grid(h, w):
    edges = []
    for i in range(h):
        for j in range(w):
            v = i * w + j
            if i + 1 < h:
                edges.append((v, (i + 1) * w + j))
            if j + 1 < w:
                edges.append((v, v + 1))
    return h * w, edges


def star(n):
    return n, [(0, v) for v in range(1, n)]


def complete_bipartite(a, b):
    return a + b, [(i, a + j) for i in range(a) for j in range(b)]


def random_tree(seed, n):
    rng = random.Random(seed)
    return n, [(rng.randrange(v), v) for v in range(1, n)]


def isolated_many(seed, n, k, m):
    """最初の k 頂点の間に m 本の辺を置き、残りは孤立点にする。"""
    rng = random.Random(seed)
    picked = set()
    while len(picked) < m:
        u = rng.randrange(k)
        v = rng.randrange(k)
        if u == v:
            continue
        if u > v:
            u, v = v, u
        picked.add((u, v))
    return n, sorted(picked)


def random_sparse(seed, n, m):
    rng = random.Random(seed)
    picked = set()
    while len(picked) < m:
        u = rng.randrange(n)
        v = rng.randrange(n)
        if u == v:
            continue
        if u > v:
            u, v = v, u
        picked.add((u, v))
    return n, sorted(picked)


def with_loops_and_duplicates(seed, n, edges):
    """自己ループと多重辺をときどき混ぜる (最大独立集合の大きさは変わらない)。"""
    rng = random.Random(seed * 1_000_003 + 77)
    out = list(edges)
    if n > 0:
        u = rng.randrange(n)
        out.append((u, rng.randrange(n)))
        v = rng.randrange(n)
        out.append((v, v))
    if edges:
        u, v = edges[rng.randrange(len(edges))]
        out.append((v, u))
        out.append((u, v))
    return out


def random_subcubic(seed, n, m):
    """すべての頂点の次数が 3 以下の乱択。次数が 3 未満の頂点を 2 つ選んで辺を引くことを m 本できるまで繰り返す。"""
    rng = random.Random(seed)
    deg = [0] * n
    adj = [set() for _ in range(n)]
    edges = []
    attempts = 0
    while len(edges) < m and attempts < 300 * n:
        attempts += 1
        u = rng.randrange(n)
        v = rng.randrange(n)
        if u == v or deg[u] >= 3 or deg[v] >= 3 or v in adj[u]:
            continue
        adj[u].add(v)
        adj[v].add(u)
        deg[u] += 1
        deg[v] += 1
        edges.append((min(u, v), max(u, v)))
    return n, sorted(edges)


def random_regular_3(seed, n):
    """ランダムな 3-regular なグラフ。stub を対にして、自己ループか多重辺が出たら作り直す。"""
    rng = random.Random(seed)
    while True:
        stubs = [v for _ in range(3) for v in range(n)]
        rng.shuffle(stubs)
        edges = set()
        ok = True
        for i in range(len(stubs) // 2):
            u = stubs[2 * i]
            v = stubs[2 * i + 1]
            if u == v:
                ok = False
                break
            if u > v:
                u, v = v, u
            if (u, v) in edges:
                ok = False
                break
            edges.add((u, v))
        if ok:
            return n, sorted(edges)


def many_components_regular(seed, n, k):
    """k 頂点のランダムな 3-regular な成分を n // k 個並べる。"""
    base = []
    for i in range(8):
        _, es = random_regular_3(seed * 1000 + i, k)
        base.append(es)
    rng = random.Random(seed)
    edges = []
    for c in range(n // k):
        es = base[rng.randrange(len(base))]
        perm = list(range(k))
        rng.shuffle(perm)
        off = c * k
        edges += [(off + perm[u], off + perm[v]) for u, v in es]
    return n, edges


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    n = rng.randint(0, 24)
    p = rng.choice([0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.75, 1.0])
    edges = [(u, v) for u in range(n) for v in range(u + 1, n) if rng.random() < p]
    if n > 0 and rng.random() < 0.3:
        u = rng.randrange(n)
        edges.append((u, rng.randrange(n)))
    if edges and rng.random() < 0.3:
        u, v = edges[rng.randrange(len(edges))]
        edges.append((v, u))
    return n, edges


def make(seed):
    if seed == 0:
        return example()
    if seed == 1:
        return 0, []
    if seed == 2:
        return 1, []
    if seed == 3:
        return loops_and_duplicates()
    if seed == 4:
        return isolated_many(4, 100000, 300, 200)
    if seed == 5:
        return path(100000)
    if seed == 6:
        return cycle(100000)
    if seed == 7:
        return random_tree(7, 100000)
    if seed == 8:
        return grid(14, 14)
    if seed == 9:
        return star(100000)
    if seed == 10:
        return complete_bipartite(2, 40000)
    if seed == 11:
        n, es = random_sparse(11, 12, 18)
        return n, with_loops_and_duplicates(11, n, es)
    if seed == 12:
        n, es = random_sparse(12, 24, 30)
        return n, with_loops_and_duplicates(12, n, es)
    if seed == 13:
        return random_sparse(13, 100, 200)
    if seed == 14:
        return random_sparse(14, 1000, 1500)
    if seed == 15:
        return random_sparse(15, 10000, 14600)
    if seed == 16:
        return random_sparse(16, 100000, 137000)
    if seed == 17:
        return random_subcubic(17, 1000, 1180)
    if seed == 18:
        return many_components_regular(18, 100000, 50)
    if seed == 19:
        return random_regular_3(19, 130)
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    n, edges = make(seed)
    out = [f"{n} {len(edges)}"]
    out += [f"{u} {v}" for u, v in edges]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
