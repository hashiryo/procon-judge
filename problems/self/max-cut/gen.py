#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/max-cut の入力を作る。

1 行目に n m、続けて m 行に辺 u v (0 <= u, v < n) を出す。無向グラフで、自己ループ (u == v) は
無視され、同じ辺が複数回出ても 1 本として扱われる。

seed 0 から 20 は本番のケース。
  0: 例 (n = 5。三角形 0-1-2、辺 2-3、孤立点 4。最大カットは 3)
  1: n = 0 (辺も無く、最大カットは 0)
  2: n = 1、辺 0 本 (最大カットは 0)
  3: 辺 0 本 (n = 12。孤立点だけなので最大カットは 0)
  4: 自己ループと多重辺 (n = 8。四角形 0-1-2-3-0 と対角線 0-2 に自己ループと向きの逆の重複辺を
     足し、孤立点 4..7 を並べた。最大カットは 4)
  5: 木 (n = 36。頂点 v は v より小さいランダムな 1 頂点と結ぶ。二部グラフなので最大カットは 35)
  6: 奇数長の閉路 (n = 35。最大カットは 34)
  7: 格子 (6 行 6 列、n = 36、辺 60 本。二部グラフなので最大カットは 60)
  8: 完全グラフ (n = 36、偶数のとき。最大カットは 18 * 18 = 324)
  9: 完全グラフ (n = 35、奇数のとき。最大カットは 17 * 18 = 306)
  10: 完全二部グラフ K_{18,18} (n = 36、辺 324 本。最大カットは 324)
  11: 星 (n = 36。中心 0 と残り 35 頂点。最大カットは 35)
  12: 乱択 (n = 10、辺の割合 0.1)
  13: 乱択 (n = 36、辺の割合 0.1)
  14: 乱択 (n = 10、辺の割合 0.3)
  15: 乱択 (n = 36、辺の割合 0.3)
  16: 乱択 (n = 10、辺の割合 0.5)
  17: 乱択 (n = 30、辺の割合 0.5。分枝限定が苦手な形)
  18: 乱択 (n = 36、辺の割合 0.5)
  19: 乱択 (n = 10、辺の割合 0.8)
  20: 乱択 (n = 36、辺の割合 0.8)

seed 1000 以上は、愚直解 (2^n の全探索) と突き合わせる小さい乱択。
n は 0 から 16、辺の割合は 0 から 1 の乱択で、自己ループと多重辺をときどき混ぜる。
"""
import random
import sys


def example():
    return 5, [(0, 1), (1, 2), (0, 2), (2, 3)]


def loops_and_duplicates():
    return 8, [
        (0, 0), (0, 1), (1, 0), (1, 2), (1, 1), (2, 1), (2, 3), (2, 2),
        (3, 0), (3, 2), (3, 3), (0, 2), (2, 0),
    ]


def complete(n):
    return n, [(u, v) for u in range(n) for v in range(u + 1, n)]


def complete_bipartite(a, b):
    return a + b, [(u, a + v) for u in range(a) for v in range(b)]


def star(n):
    return n, [(0, v) for v in range(1, n)]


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


def random_tree(seed, n):
    rng = random.Random(seed)
    return n, [(rng.randrange(v), v) for v in range(1, n)]


def random_dense(seed, n, p):
    rng = random.Random(seed)
    edges = [(u, v) for u in range(n) for v in range(u + 1, n) if rng.random() < p]
    return n, edges


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    n = rng.randint(0, 16)
    p = rng.choice([0.0, 0.1, 0.25, 0.5, 0.75, 1.0])
    edges = [(u, v) for u in range(n) for v in range(u + 1, n) if rng.random() < p]
    limit = n * (n - 1) // 2
    # 自己ループと多重辺をときどき混ぜる (辺の本数は n(n-1)/2 を超えない)。
    if n > 0 and rng.random() < 0.3 and len(edges) < limit:
        edges.append((rng.randrange(n), rng.randrange(n)))
    if edges and rng.random() < 0.3 and len(edges) < limit:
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
        return 12, []
    if seed == 4:
        return loops_and_duplicates()
    if seed == 5:
        return random_tree(5, 36)
    if seed == 6:
        return cycle(35)
    if seed == 7:
        return grid(6, 6)
    if seed == 8:
        return complete(36)
    if seed == 9:
        return complete(35)
    if seed == 10:
        return complete_bipartite(18, 18)
    if seed == 11:
        return star(36)
    if seed == 12:
        return random_dense(12, 10, 0.1)
    if seed == 13:
        return random_dense(13, 36, 0.1)
    if seed == 14:
        return random_dense(14, 10, 0.3)
    if seed == 15:
        return random_dense(15, 36, 0.3)
    if seed == 16:
        return random_dense(16, 10, 0.5)
    if seed == 17:
        return random_dense(17, 30, 0.5)
    if seed == 18:
        return random_dense(18, 36, 0.5)
    if seed == 19:
        return random_dense(19, 10, 0.8)
    if seed == 20:
        return random_dense(20, 36, 0.8)
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 20、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    n, edges = make(seed)
    out = [f"{n} {len(edges)}"]
    out += [f"{u} {v}" for u, v in edges]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
