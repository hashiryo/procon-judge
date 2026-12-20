#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/vertex-cover-k の入力を作る。

1 行目に n m k、続けて m 行に辺 u v (0 <= u, v < n) を出す。無向グラフで、自己ループ (u == v) は
無視され、同じ辺が複数回出ても 1 本として扱われる。

seed 0 から 19 は本番のケース。
  0: 例 (n = 4。三角形 0-1-2 と辺 2-3、k = 2。答えはある: {0, 2})
  1: n = 0、辺 0 本、k = 0 (空の被覆)
  2: n = 1、辺 0 本、k = 0 (空の被覆)
  3: n = 5、辺 0 本、k = 0 (空の被覆)
  4: k = 0 で辺がある形 (例と同じグラフ、k = 0。答えは無い)
  5: 自己ループと多重辺 (n = 6。四角形 0-1-2-3-0 と辺 4-5 に自己ループと逆の向きの辺を足した。k = 3)
  6: 4 つの三角形 (k = 7。答えは 8 なので 1 つ足りない)
  7: 4 つの三角形 (k = 8。答えは 8)
  8: 星 (n = 100000。中心 0 と残り 99999 頂点。k = 1)
  9: 完全グラフ K_21 (n = 21、辺 210 本。k = 20)
  10: 完全二部グラフ K_{20,20} (n = 40、辺 400 本。k = 20)
  11: 道 (n = 41、辺 40 本。k = 20)
  12: 輪 (n = 40、辺 40 本。k = 20)
  13: 木 (n = 100。背骨 10 頂点の道に、背骨の各頂点から 9 本ずつ葉を出した形。辺 99 本。k = 10)
  14: 格子 (6 行 6 列、n = 36、辺 60 本。k = 18)
  15: 次数 1 が多い形 (n = 100000。中心 20 個の星で、葉が 1 つずつ 4999 本。辺 99980 本。k = 20)
  16: 次数が k より大きい頂点が多い形 (完全グラフ K_50。50 頂点すべての次数が 49 > k = 20。答えは無い)
  17: 疎な大きい乱択 (n = 100000。輪 100000 本と乱択の置換の辺 100000 本を重ねた 4-正則ほどの形。辺 200000 本。k = 20。答えは無い)
  18: 疎な大きい乱択 (n = 100000。20 個の頂点 (0 から 19) を中心にし、残り 99980 頂点がそれぞれ中心 2 個と
      結ぶ形。辺 199960 本。k = 20。中心 20 個が被覆になる)
  19: kernel が根で切れない形 (n = 260。輪 260 本と乱択の完全マッチング 130 本。辺 390 本。k = 20。
      辺の数 390 は k^2 = 400 以下なので根の kernel では切れず、1 本選んだあとに切れる)

seed 1000 以上は、愚直解 (頂点の部分集合の全探索) と突き合わせる小さい乱択。
n は 0 から 14、k は 0 から min(n, 8) の乱択で、自己ループと多重辺をときどき混ぜる。
"""
import random
import sys


def complete(n):
    return n, [(u, v) for u in range(n) for v in range(u + 1, n)]


def complete_bipartite(a, b):
    return a + b, [(u, a + v) for u in range(a) for v in range(b)]


def star(n):
    return n, [(0, v) for v in range(1, n)]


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


def loops_and_duplicates():
    return 6, [
        (0, 0), (0, 1), (1, 0), (1, 0), (1, 2), (2, 1), (2, 3), (3, 2),
        (3, 0), (0, 3), (2, 2), (4, 4), (4, 5), (5, 4), (4, 4),
    ]


def disjoint_triangles(t):
    edges = []
    for i in range(t):
        a, b, c = 3 * i, 3 * i + 1, 3 * i + 2
        edges += [(a, b), (b, c), (c, a)]
    return 3 * t, edges


def caterpillar(backbone, leaves):
    edges = [(i, i + 1) for i in range(backbone - 1)]
    nxt = backbone
    for i in range(backbone):
        for _ in range(leaves):
            edges.append((i, nxt))
            nxt += 1
    return nxt, edges


def star_forest(centers, leaves):
    edges = []
    nxt = centers
    for c in range(centers):
        for _ in range(leaves):
            edges.append((c, nxt))
            nxt += 1
    return nxt, edges


def cycle_plus_permutation(n, seed):
    rng = random.Random(seed)
    edges = [(i, (i + 1) % n) for i in range(n)]
    perm = list(range(n))
    rng.shuffle(perm)
    edges += [(i, perm[i]) for i in range(n)]
    return n, edges


def planted_hubs(n, hubs, seed):
    rng = random.Random(seed)
    edges = []
    for v in range(hubs, n):
        a, b = rng.sample(range(hubs), 2)
        edges.append((a, v))
        edges.append((b, v))
    return n, edges


def cycle_plus_matching(n, seed):
    rng = random.Random(seed)
    edges = [(i, (i + 1) % n) for i in range(n)]
    verts = list(range(n))
    rng.shuffle(verts)
    for i in range(0, n, 2):
        edges.append((verts[i], verts[i + 1]))
    return n, edges


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    n = rng.randint(0, 14)
    p = rng.choice([0.0, 0.1, 0.25, 0.4, 0.6, 0.8, 1.0])
    edges = [(u, v) for u in range(n) for v in range(u + 1, n) if rng.random() < p]
    if n > 0 and rng.random() < 0.3:
        edges.append((rng.randrange(n), rng.randrange(n)))
    if edges and rng.random() < 0.3:
        u, v = edges[rng.randrange(len(edges))]
        edges.append((v, u))
    k = rng.randint(0, min(n, 8))
    return n, edges, k


def make(seed):
    if seed == 0:
        return 4, [(0, 1), (1, 2), (2, 0), (2, 3)], 2
    if seed == 1:
        return 0, [], 0
    if seed == 2:
        return 1, [], 0
    if seed == 3:
        return 5, [], 0
    if seed == 4:
        return 4, [(0, 1), (1, 2), (2, 0), (2, 3)], 0
    if seed == 5:
        return loops_and_duplicates() + (3,)
    if seed == 6:
        return disjoint_triangles(4) + (7,)
    if seed == 7:
        return disjoint_triangles(4) + (8,)
    if seed == 8:
        return star(100000) + (1,)
    if seed == 9:
        return complete(21) + (20,)
    if seed == 10:
        return complete_bipartite(20, 20) + (20,)
    if seed == 11:
        return path(41) + (20,)
    if seed == 12:
        return cycle(40) + (20,)
    if seed == 13:
        return caterpillar(10, 9) + (10,)
    if seed == 14:
        return grid(6, 6) + (18,)
    if seed == 15:
        return star_forest(20, 4999) + (20,)
    if seed == 16:
        return complete(50) + (20,)
    if seed == 17:
        return cycle_plus_permutation(100000, 17) + (20,)
    if seed == 18:
        return planted_hubs(100000, 20, 18) + (20,)
    if seed == 19:
        return cycle_plus_matching(260, 19) + (20,)
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    n, edges, k = make(seed)
    out = [f"{n} {len(edges)} {k}"]
    out += [f"{u} {v}" for u, v in edges]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
