#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/maximal-cliques の入力を作る。

1 行目に n m、続けて m 行に辺 u v (0 <= u, v < n) を出す。無向グラフで、自己ループ (u == v) は
無視され、同じ辺が複数回出ても 1 本として扱われる。

seed 0 から 19 は本番のケース。
  0: 例 (n = 5。三角形 0-1-2、辺 2-3、孤立点 4。極大クリークは {0,1,2}、{2,3}、{4} の 3 つ)
  1: n = 0 (辺も無く、極大クリークは無い)
  2: n = 1、辺 0 本 (孤立点 1 つ。{0} が 1 つ)
  3: 自己ループと多重辺 (n = 5。三角形 0-1-2 に自己ループと逆向きの辺を足し、辺 3-4 を重ねた。
      極大クリークは {0,1,2} と {3,4} の 2 つ)
  4: 空グラフ (n = 1000、辺 0 本。孤立点だけなので 1 頂点の極大クリークが 1000 個)
  5: 完全グラフ (n = 100。極大クリークは全体の 1 つ)
  6: 完全二部グラフ K_{100,100} (n = 200、辺 10000 本。極大クリークは辺 10000 個)
  7: Moon–Moser の完全 10 部グラフ (3 頂点ずつ 10 組、n = 30。極大クリークは 3^10 = 59049 個)
  8: 完全 7 部グラフ (組の大きさ 4, 3, 3, 3, 3, 3, 3、n = 22。極大クリークは 4 * 3^6 = 2916 個)
  9 から 13: 小さい乱択 (n = 8, 12, 16, 24, 40。辺の割合は 0.5, 0.25, 0.5, 0.4, 0.5)
  14 と 15: 密な乱択 (n = 100、辺の割合 0.5 と 0.6)
  16: 疎な大きい乱択 (n = 10000、辺 20000 本。平均次数 4)
  17: 退化度の小さい疎な大きいグラフ (n = 10000。頂点 i は i より小さい頂点のうち 1 から 3 個と
      辺で結ぶ。下から上への順で後ろの頂点は 3 個以下なので、退化度は 3 以下)
  18: 風車 (4999 枚の三角形が 1 つの中心を共有する。n = 9999、辺 14997 本、退化度 2。
      極大クリークは三角形 4999 個)
  19: 密な乱択 (n = 120、辺の割合 0.4)

seed 1000 以上は、愚直解 (空でない部分集合の全探索) と突き合わせる小さい乱択。
n は 0 から 16、辺の割合は 0 から 1 の乱択で、自己ループと多重辺をときどき混ぜる。
"""
import random
import sys


def example():
    return 5, [(0, 1), (1, 2), (0, 2), (2, 3)]


def loops_and_duplicates():
    return 5, [
        (0, 0), (0, 1), (1, 0), (1, 2), (2, 0), (2, 2),
        (3, 4), (4, 3), (4, 4),
    ]


def complete(n):
    return n, [(u, v) for u in range(n) for v in range(u + 1, n)]


def complete_bipartite(a, b):
    return a + b, [(u, a + v) for u in range(a) for v in range(b)]


def complete_multipartite(parts):
    groups = []
    base = 0
    for size in parts:
        groups.append(list(range(base, base + size)))
        base += size
    edges = []
    for i in range(len(groups)):
        for j in range(i + 1, len(groups)):
            for u in groups[i]:
                for v in groups[j]:
                    edges.append((u, v))
    return base, edges


def random_dense(seed, n, p):
    rng = random.Random(seed)
    edges = [(u, v) for u in range(n) for v in range(u + 1, n) if rng.random() < p]
    return n, edges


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


def random_degenerate(seed, n, d):
    """頂点 i は i より小さい頂点のうち 1 から d 個と辺で結ぶ (下から上への順で退化度 d 以下)。"""
    rng = random.Random(seed)
    edges = []
    for v in range(1, n):
        k = rng.randint(1, min(v, d))
        for u in rng.sample(range(v), k):
            edges.append((u, v))
    return n, edges


def windmill(k):
    """中心 0 と、辺で結ばれた 2 頂点 (1 + 2i, 2 + 2i) からなる三角形 k 枚。"""
    edges = []
    for i in range(k):
        a = 1 + 2 * i
        b = 2 + 2 * i
        edges += [(0, a), (0, b), (a, b)]
    return 1 + 2 * k, edges


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    n = rng.randint(0, 16)
    p = rng.choice([0.0, 0.1, 0.25, 0.5, 0.75, 1.0])
    edges = [(u, v) for u in range(n) for v in range(u + 1, n) if rng.random() < p]
    # 自己ループと多重辺をときどき混ぜる。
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
        return 1000, []
    if seed == 5:
        return complete(100)
    if seed == 6:
        return complete_bipartite(100, 100)
    if seed == 7:
        return complete_multipartite([3] * 10)
    if seed == 8:
        return complete_multipartite([4, 3, 3, 3, 3, 3, 3])
    if seed == 9:
        return random_dense(9, 8, 0.5)
    if seed == 10:
        return random_dense(10, 12, 0.25)
    if seed == 11:
        return random_dense(11, 16, 0.5)
    if seed == 12:
        return random_dense(12, 24, 0.4)
    if seed == 13:
        return random_dense(13, 40, 0.5)
    if seed == 14:
        return random_dense(14, 100, 0.5)
    if seed == 15:
        return random_dense(15, 100, 0.6)
    if seed == 16:
        return random_sparse(16, 10000, 20000)
    if seed == 17:
        return random_degenerate(17, 10000, 3)
    if seed == 18:
        return windmill(4999)
    if seed == 19:
        return random_dense(19, 120, 0.4)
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
