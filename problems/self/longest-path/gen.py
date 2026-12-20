#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/longest-path の入力を作る。

1 行目に n m、続けて m 行に辺 u v (0 <= u, v < n) を出す。無向グラフで、自己ループ (u == v) は
無視され、同じ辺が複数回出ても 1 本として扱われる。

seed 0 から 26 は本番のケース。
  0: 例 (n = 5。三角形 0-1-2、辺 2-3、孤立点 4。最長の単純道は 0-1-2-3 の 4 頂点)
  1: n = 0 (辺も無く、答えは 0)
  2: n = 1、辺 0 本 (1 頂点の道。答えは 1)
  3: 辺 0 本 (n = 10。孤立点だけなので答えは 1)
  4: 自己ループと多重辺 (n = 8。道 0-1-2-3-4 に自己ループと向きの逆の重複辺を足し、孤立点 5..7 を
     並べた。答えは 5)
  5: 道 (n = 20。答えは 20)
  6: 輪 (n = 20。答えは 20)
  7: 木 (n = 20。頂点 v は v より小さいランダムな 1 頂点と結ぶ)
  8: 星 (n = 20。中心 0 と残り 19 頂点。答えは 3)
  9: 格子 (4 行 5 列、n = 20、辺 31 本。答えは 20)
  10: 完全グラフ K_20 (n = 20、辺 190 本。答えは 20)
  11: 完全二部グラフ K_{10,10} (n = 20、辺 100 本。答えは 20)
  12 から 23: 乱択。n = 10 と 15 と 20 のそれぞれで、辺の割合 0.1、0.3、0.5、0.8
      (12 から 15 が n = 10、16 から 19 が n = 15、20 から 23 が n = 20)
  24: ハミルトン路がある n = 20 の形 (輪 0-1-...-19-0 に弦 (i, (i+5) mod 20) を足した。答えは 20)
  25: ハミルトン路が無い n = 20 の形 (完全二部グラフ K_{8,12}。長い側が 4 頂点余るので答えは 17)
  26: 離れた 2 成分の形 (K_12 と K_8。答えは 12)

seed 1000 以上は、愚直解 (すべての単純道を試す DFS) と突き合わせる小さい乱択。
n は 0 から 12、辺の割合は 0 から 1 の乱択で、自己ループと多重辺をときどき混ぜる。
"""
import random
import sys


def example():
    return 5, [(0, 1), (1, 2), (0, 2), (2, 3)]


def loops_and_duplicates():
    return 8, [
        (0, 0), (0, 1), (1, 0), (1, 2), (2, 1), (2, 2), (2, 3), (3, 2),
        (3, 4), (4, 3), (7, 7),
    ]


def path_graph(n):
    return n, [(i, i + 1) for i in range(n - 1)]


def cycle_graph(n):
    return n, [(i, (i + 1) % n) for i in range(n)]


def random_tree(seed, n):
    rng = random.Random(seed)
    return n, [(rng.randrange(v), v) for v in range(1, n)]


def star(n):
    return n, [(0, v) for v in range(1, n)]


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


def complete(n):
    return n, [(u, v) for u in range(n) for v in range(u + 1, n)]


def complete_bipartite(a, b):
    return a + b, [(u, a + v) for u in range(a) for v in range(b)]


def two_complete(a, b):
    _, e1 = complete(a)
    _, e2 = complete(b)
    return a + b, e1 + [(u + a, v + a) for u, v in e2]


def random_dense(seed, n, p):
    rng = random.Random(seed)
    edges = [(u, v) for u in range(n) for v in range(u + 1, n) if rng.random() < p]
    return n, edges


def hamiltonian_cycle_with_chords(n):
    _, edges = cycle_graph(n)
    edges += [(i, (i + 5) % n) for i in range(n) if (i + 5) % n != (i + 1) % n and i < (i + 5) % n]
    return n, edges


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    n = rng.randint(0, 12)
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
        return 10, []
    if seed == 4:
        return loops_and_duplicates()
    if seed == 5:
        return path_graph(20)
    if seed == 6:
        return cycle_graph(20)
    if seed == 7:
        return random_tree(7, 20)
    if seed == 8:
        return star(20)
    if seed == 9:
        return grid(4, 5)
    if seed == 10:
        return complete(20)
    if seed == 11:
        return complete_bipartite(10, 10)
    if seed == 12:
        return random_dense(12, 10, 0.1)
    if seed == 13:
        return random_dense(13, 10, 0.3)
    if seed == 14:
        return random_dense(14, 10, 0.5)
    if seed == 15:
        return random_dense(15, 10, 0.8)
    if seed == 16:
        return random_dense(16, 15, 0.1)
    if seed == 17:
        return random_dense(17, 15, 0.3)
    if seed == 18:
        return random_dense(18, 15, 0.5)
    if seed == 19:
        return random_dense(19, 15, 0.8)
    if seed == 20:
        return random_dense(20, 20, 0.1)
    if seed == 21:
        return random_dense(21, 20, 0.3)
    if seed == 22:
        return random_dense(22, 20, 0.5)
    if seed == 23:
        return random_dense(23, 20, 0.8)
    if seed == 24:
        return hamiltonian_cycle_with_chords(20)
    if seed == 25:
        return complete_bipartite(8, 12)
    if seed == 26:
        return two_complete(12, 8)
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 26、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    n, edges = make(seed)
    out = [f"{n} {len(edges)}"]
    out += [f"{u} {v}" for u, v in edges]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
