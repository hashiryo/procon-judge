#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/k-path の入力を作る。

1 行目に n m k、続けて m 行に辺 u v (0 <= u, v < n) を出す。無向グラフで、自己ループ (u == v) は
無視され、同じ辺が複数回出ても 1 本として扱われる。頂点がちょうど k 個の単純道 (辺が k - 1 本) が
あるかを問う。

seed 0 から 22 は本番の 23 ケース。
  0: 例 (n = 5、k = 3。道 0-1-2-3 と孤立点 4。3 頂点の道 0-1-2 がある)
  1: n = 0、k = 1 (k > n なので空の列)
  2: n = 1、k = 1 (1 頂点の道がある)
  3: k = 1 (n = 5、三角形。k = 1 なら 1 頂点の道がある)
  4: k > n (n = 3、k = 5、三角形。空の列)
  5: 辺 0 本 (n = 10、k = 3。空の列)
  6: 自己ループと多重辺 (n = 6、k = 4。道 0-1-2-3 に自己ループと逆向きの重複辺を足し、辺 4-5 の
     成分と孤立点を並べた。答えは 1)
  7: 自己ループだけ (n = 4、k = 2。実の辺が無いので空の列)
  8: 道がちょうど k 頂点 (n = 1000、k = 6。頂点 0..5 の道と孤立点。答えは 1)
  9: 道が k - 1 頂点しか無い (n = 1000、k = 6。頂点 0..4 の道と孤立点。答えは 0)
  10: 輪 (n = 10000、k = 6。答えは 1)
  11: 木で深さ k - 1 (n = 10000、k = 6。道 0-1-2-3-4-5 の各頂点に残りを葉として付けた。答えは 1)
  12: 木で深さ k - 2 以下 (n = 10000、k = 6。根の子 3333 個にそれぞれ葉を 2 個ずつ付けた木で、
      最長の道は 5 頂点。答えは 0)
  13: 格子 (100 行 100 列、n = 10000、辺 19800 本、k = 6。答えは 1)
  14: 星 (n = 5000、k = 4。最長の道は 3 頂点。答えは 0)
  15: 完全グラフ K_200 (n = 200、辺 19900 本、k = 6。答えは 1)
  16: 完全二部グラフ K_{100,200} (n = 300、辺 20000 本、k = 6。答えは 1)
  17: 大きい乱択で yes が多い密度 (n = 10000、辺 20000 本、k = 6。答えは 1)
  18: 大きい乱択で no が多い疎な密度 (n = 10000、辺 800 本、k = 6。最長の道は 5 頂点。答えは 0)
  19: k = 6 がぎりぎり見つかる形 (n = 10000。道 0-1-2-3-4-5 の頂点 2 に残りを葉として付けた木。
      6 頂点の道は 0-1-2-3-4-5 の 1 本だけで、乱択の塗りが一度当たる確率が 6! / 6^6 になる。答えは 1)
  20: k = 6 がそうでない形 (完全二部グラフ K_{2,9998}、n = 10000、辺 19996 本。最長の道は 5 頂点。答えは 0)
  21: k が違う同じグラフ (20 と同じ K_{2,9998} で k = 5。5 頂点の道がある。答えは 1)
  22: 大きさ 5 のクリーク 2000 個の集まり (n = 10000、辺 20000 本、k = 6。各成分が 5 頂点なので
      6 頂点の道は無い。答えは 0)

seed 1000 以上は、愚直解 (すべての単純道を試す DFS) と突き合わせる小さい乱択。
n は 0 から 12、k は 1 から 6、辺の割合は 0 から 1 の乱択で、自己ループと多重辺をときどき混ぜる。
"""
import random
import sys


def example():
    return 5, 3, [(0, 1), (1, 2), (2, 3)]


def triangle_with_k1():
    return 5, 1, [(0, 1), (1, 2), (0, 2)]


def loops_and_duplicates():
    return 6, 4, [
        (0, 0), (0, 1), (1, 0), (1, 2), (2, 1), (2, 2), (2, 3), (3, 2),
        (3, 3), (4, 4), (4, 5), (5, 5),
    ]


def only_loops():
    return 4, 2, [(0, 0), (1, 1), (1, 1), (2, 2), (3, 3)]


def path_graph(n):
    return [(i, i + 1) for i in range(n - 1)]


def cycle_graph(n):
    return [(i, (i + 1) % n) for i in range(n)]


def star(n):
    return [(0, v) for v in range(1, n)]


def complete(n):
    return [(u, v) for u in range(n) for v in range(u + 1, n)]


def complete_bipartite(a, b):
    return [(u, a + v) for u in range(a) for v in range(b)]


def grid(h, w):
    edges = []
    for i in range(h):
        for j in range(w):
            v = i * w + j
            if i + 1 < h:
                edges.append((v, (i + 1) * w + j))
            if j + 1 < w:
                edges.append((v, v + 1))
    return edges


def deep_tree(n, depth):
    """道 0-1-...-depth を作り、残りの頂点を道の頂点に葉として均等に付ける。"""
    edges = path_graph(depth + 1)
    rest = n - (depth + 1)
    for i in range(rest):
        edges.append((i % (depth + 1), depth + 1 + i))
    return edges


def depth2_tree(n):
    """根 0、子を並べ、残りを子に 2 個ずつ葉として付ける (最長の道は 5 頂点)。"""
    root_children = (n - 1) // 3
    edges = []
    leaves = n - 1 - root_children
    child = 1
    leaf = 1 + root_children
    for i in range(root_children):
        edges.append((0, child + i))
    for j in range(leaves):
        edges.append((1 + j // 2, leaf + j))
    return edges


def single_path_tree(n, depth, attach):
    """道 0-1-...-depth を作り、残りの頂点をすべて頂点 attach に葉として付ける。"""
    return path_graph(depth + 1) + [(attach, depth + 1 + i) for i in range(n - (depth + 1))]


def complete_bipartite_two(t):
    return complete_bipartite(2, t)


def disjoint_cliques(parts, size):
    edges = []
    for p in range(parts):
        base = p * size
        for u in range(size):
            for v in range(u + 1, size):
                edges.append((base + u, base + v))
    return edges


def random_simple(seed, n, m):
    rng = random.Random(seed)
    edges = set()
    while len(edges) < m:
        u = rng.randrange(n)
        v = rng.randrange(n)
        if u == v:
            continue
        if u > v:
            u, v = v, u
        edges.add((u, v))
    return sorted(edges)


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 7)
    n = rng.randint(0, 12)
    k = rng.randint(1, 6)
    p = rng.choice([0.0, 0.1, 0.25, 0.5, 0.75, 1.0])
    edges = [(u, v) for u in range(n) for v in range(u + 1, n) if rng.random() < p]
    if n > 0 and rng.random() < 0.3:
        edges.append((rng.randrange(n), rng.randrange(n)))
    if edges and rng.random() < 0.3:
        u, v = edges[rng.randrange(len(edges))]
        edges.append((v, u))
    return n, k, edges


def make(seed):
    if seed == 0:
        return example()
    if seed == 1:
        return 0, 1, []
    if seed == 2:
        return 1, 1, []
    if seed == 3:
        return triangle_with_k1()
    if seed == 4:
        return 3, 5, [(0, 1), (1, 2), (0, 2)]
    if seed == 5:
        return 10, 3, []
    if seed == 6:
        return loops_and_duplicates()
    if seed == 7:
        return only_loops()
    if seed == 8:
        return 1000, 6, path_graph(6)
    if seed == 9:
        return 1000, 6, path_graph(5)
    if seed == 10:
        return 10000, 6, cycle_graph(10000)
    if seed == 11:
        return 10000, 6, deep_tree(10000, 5)
    if seed == 12:
        return 10000, 6, depth2_tree(10000)
    if seed == 13:
        return 10000, 6, grid(100, 100)
    if seed == 14:
        return 5000, 4, star(5000)
    if seed == 15:
        return 200, 6, complete(200)
    if seed == 16:
        return 300, 6, complete_bipartite(100, 200)
    if seed == 17:
        return 10000, 6, random_simple(17, 10000, 20000)
    if seed == 18:
        return 10000, 6, random_simple(18, 10000, 800)
    if seed == 19:
        return 10000, 6, single_path_tree(10000, 5, 2)
    if seed == 20:
        return 10000, 6, complete_bipartite_two(9998)
    if seed == 21:
        return 10000, 5, complete_bipartite_two(9998)
    if seed == 22:
        return 10000, 6, disjoint_cliques(2000, 5)
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 22、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    n, k, edges = make(seed)
    out = [f"{n} {len(edges)} {k}"]
    out += [f"{u} {v}" for u, v in edges]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
