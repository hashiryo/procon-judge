#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/min-dominating-set の入力を作る。

1 行目に n M、続けて M 行に辺の両端の番号 u v を出す。辺は無向で、自己ループ (u == v) と
多重辺があってよい (自己ループは無視し、多重辺は 1 本と同じに扱う)。

seed 0 から 19 は本番のケース。
  0: 例 (4 頂点の道 0-1-2-3。答えは 2)
  1: 頂点 0 個 (答えは 0)
  2: 頂点 1 個、辺 0 本 (答えは 1)
  3: 頂点 2 個、辺 0 本 (答えは 2)
  4: 頂点 5 個、辺 0 本 (答えは 5)
  5: 自己ループと多重辺 (6 頂点の輪に自己ループと多重辺を足した形。答えは 2)
  6: 孤立点が多い形 (6 頂点の道と孤立点 4 個。答えは 6)
  7: 完全グラフ K_60 (答えは 1)
  8: 星 (頂点 0 が中心。答えは 1)
  9: 道 (60 頂点。答えは 20)
  10: 輪 (60 頂点。答えは 20)
  11: 格子 (8 x 8。答えは 16)
  12: 完全二部グラフ K_{30,30} (答えは 2)
  13: 木 (63 頂点の完全二分木。答えは 18)
  14: 小さい乱択 (10 頂点、辺の確率 0.3)
  15: 乱択 (30 頂点、辺の確率 0.1)
  16: 疎な乱択 (70 頂点、辺の確率 0.04。分枝限定が苦手な種)
  17: 疎な乱択 (80 頂点、辺の確率 0.04。分枝限定が苦手な種)
  18: 疎な乱択 (100 頂点、辺の確率 0.02。分枝限定が苦手な種)
  19: 大きい形 (500 頂点、K_5 が 100 個。答えは 100)

seed 1000 以上は、愚直解 (頂点の部分集合の全探索) と突き合わせる小さい乱択。
頂点は 0 から 10 個 (たまに 16 個) で、自己ループと多重辺を混ぜる。
"""
import random
import sys


def path(n):
    return n, [(i, i + 1) for i in range(n - 1)]


def cycle(n):
    return n, [(i, (i + 1) % n) for i in range(n)]


def grid(side):
    edges = []
    for r in range(side):
        for c in range(side):
            v = r * side + c
            if c + 1 < side:
                edges.append((v, v + 1))
            if r + 1 < side:
                edges.append((v, v + side))
    return side * side, edges


def complete(n):
    return n, [(i, j) for i in range(n) for j in range(i + 1, n)]


def star(n):
    return n, [(0, i) for i in range(1, n)]


def complete_bipartite(a, b):
    return a + b, [(i, a + j) for i in range(a) for j in range(b)]


def complete_binary_tree(n):
    edges = []
    for v in range(n):
        for ch in (2 * v + 1, 2 * v + 2):
            if ch < n:
                edges.append((v, ch))
    return n, edges


def random_graph(rng, n, p, loops=0.0, multi=0.0):
    edges = []
    for u in range(n):
        if loops and rng.random() < loops:
            edges.append((u, u))
        for v in range(u + 1, n):
            if rng.random() < p:
                edges.append((u, v))
                if multi and rng.random() < multi:
                    edges.append((u, v))
    rng.shuffle(edges)
    return edges


def make(seed):
    if seed == 0:
        return path(4)
    if seed == 1:
        return 0, []
    if seed == 2:
        return 1, []
    if seed == 3:
        return 2, []
    if seed == 4:
        return 5, []
    if seed == 5:
        n, es = cycle(6)
        es = es + [(0, 1), (0, 1), (1, 2), (3, 4), (5, 0), (0, 0), (2, 2), (5, 5), (1, 2)]
        random.Random(5).shuffle(es)
        return n, es
    if seed == 6:
        n, es = path(6)
        es = es + [(0, 1), (9, 9), (8, 8)]  # 頂点 6 から 9 は孤立
        return 10, es
    if seed == 7:
        return complete(60)
    if seed == 8:
        return star(60)
    if seed == 9:
        return path(60)
    if seed == 10:
        return cycle(60)
    if seed == 11:
        return grid(8)
    if seed == 12:
        return complete_bipartite(30, 30)
    if seed == 13:
        return complete_binary_tree(63)
    if seed == 14:
        return 10, random_graph(random.Random(14), 10, 0.3, loops=0.05, multi=0.1)
    if seed == 15:
        return 30, random_graph(random.Random(15), 30, 0.1)
    if seed == 16:
        return 70, random_graph(random.Random(1), 70, 0.04)
    if seed == 17:
        return 80, random_graph(random.Random(1), 80, 0.04)
    if seed == 18:
        return 100, random_graph(random.Random(2), 100, 0.02)
    if seed == 19:
        edges = []
        for b in range(100):
            base = 5 * b
            for i in range(5):
                for j in range(i + 1, 5):
                    edges.append((base + i, base + j))
        return 500, edges
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    n = rng.randint(0, 10)
    if rng.random() < 0.05:
        n = 16
    p = rng.uniform(0.0, 0.5)
    loops = 0.1 if rng.random() < 0.3 else 0.0
    multi = 0.2 if rng.random() < 0.3 else 0.0
    return n, random_graph(rng, n, p, loops=loops, multi=multi)


def main() -> None:
    seed = int(sys.argv[1])
    n, edges = make(seed)
    out = [f"{n} {len(edges)}"]
    for u, v in edges:
        out.append(f"{u} {v}")
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
