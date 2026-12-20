#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/feedback-vertex-set の入力を作る。

1 行目に n m k、続けて m 行に辺の端点 u v を出す。頂点は 0 <= v < n。
自己ループは無視し、多重辺は 1 本として扱う (ここの生成する本番のケースは自己ループを出さず、辺も重複させない)。

seed 0 から 19 は本番のケース。
  0: 例 (n = 5。閉路 0-1-2-3-0 と辺 1-4、k = 1。1 を除くと森になる)
  1: 角: n = 0、辺 0 本、k = 0 (空の集合が FVS)
  2: 角: n = 5、辺 0 本、k = 0 (空の集合が FVS)
  3: 角: 木 (n = 10、辺 9 本、k = 0。森なので空の集合が FVS)
  4: 角: 森 (n = 10。道と星の 2 成分、辺 8 本、k = 0)
  5: 角: k = 0 でサイクルがある形 (三角形、n = 3、辺 3 本、k = 0。答えは無い)
  6: 閉路 1 本 (C_8、n = 8、辺 8 本、k = 1)
  7: 閉路 2 本の答えなし (4 と 5 の長さの 2 つの閉路、n = 9、辺 9 本、k = 1。最小は 2)
  8: 閉路 2 本の答えあり (7 と同じで k = 2)
  9: 完全グラフ K_5 (n = 5、辺 10 本、k = 3。最小は n - 2 = 3)
  10: 格子 5 x 5 の答えなし (n = 25、辺 40 本、k = 5。最小は 6)
  11: 格子 5 x 5 の答えあり (10 と同じで k = 6)
  12: 車輪 (輪の長さ 40、n = 41、辺 80 本、k = 2。中心と輪の 1 頂点を除くと森になる)
  13: 乱択のスパース (n = 50、辺 70 本、k = 6。seed 101 の乱択、最小は 6)
  14: 乱択の少し密な形の答えなし (n = 30、辺 80 本、k = 9。seed 108 の乱択、最小は 10)
  15: 乱択の少し密な形の答えあり (14 と同じで k = 10)
  16: 次数 2 の頂点の鎖が長い形 (3 本の長さ 3000 の道が 2 頂点を結ぶ。n = 8999、辺 9000 本、k = 1。
      鎖の縮約が効く)
  17: 疎な大きい乱択の答えなし (n = 100000。10 頂点のブロック 10000 個、各ブロックに 20 本の乱択の辺。
      辺 200000 本、k = 10。seed 5 の乱択)
  18: 疎な大きい乱択の答えあり (n = 100000。12500 頂点のランダムな木 8 個と、その各成分に 1 つずつ仕込んだ
      頂点 (各成分の先頭) が木の全頂点と結ぶ辺。辺 199976 本、k = 8。seed 5 の乱択)
  19: 当てる頂点を仕込んだ形 (n = 20000。先頭の 10 頂点を仕込み、残りを 2 頂点ずつ組にして、各組の辺と、
      組の 2 頂点から仕込んだ頂点 1 つへの辺で三角形を作る。辺 29985 本、k = 10。seed 21 の乱択)

seed 1000 以上は、愚直解 (頂点の部分集合の全探索) と突き合わせる小さい乱択。
n は 0 から 14、k は 0 から min(n + 2, 9) で、辺は 0 から 30 本ほど (自己ループと多重辺をときどき含む)。
"""
import random
import sys


def example():
    edges = [(0, 1), (1, 2), (2, 3), (3, 0), (1, 4)]
    return 5, edges, 1


def tree_case():
    edges = [(0, 1), (1, 2), (2, 3), (2, 4), (4, 5), (5, 6), (6, 7), (6, 8), (8, 9)]
    return 10, edges, 0


def forest_case():
    edges = [(0, 1), (1, 2), (2, 3), (4, 5), (4, 6), (4, 7), (4, 8), (4, 9)]
    return 10, edges, 0


def one_cycle():
    n = 8
    return n, [(i, (i + 1) % n) for i in range(n)], 1


def two_cycles():
    edges = [(0, 1), (1, 2), (2, 3), (3, 0), (4, 5), (5, 6), (6, 7), (7, 8), (8, 4)]
    return 9, edges, None


def complete(n):
    return n, [(i, j) for i in range(n) for j in range(i + 1, n)]


def grid(h, w):
    n = h * w
    edges = []
    for i in range(h):
        for j in range(w):
            v = i * w + j
            if j + 1 < w:
                edges.append((v, v + 1))
            if i + 1 < h:
                edges.append((v, v + w))
    return n, edges


def wheel(rim):
    edges = [(i, (i + 1) % rim) for i in range(rim)]
    edges += [(rim, i) for i in range(rim)]
    return rim + 1, edges


def random_graph(n, m, seed):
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
    return n, sorted(edges)


def long_theta(paths, length):
    # 0 と 1 を length 本の道で結ぶ。各道の内部頂点は length - 1 個。
    edges = []
    nxt = 2
    for _ in range(paths):
        prev = 0
        for _ in range(length - 1):
            edges.append((prev, nxt))
            prev = nxt
            nxt += 1
        edges.append((prev, 1))
    return nxt, edges


def random_blocks(n, block_size, per_block, seed):
    rng = random.Random(seed)
    edges = set()
    blocks = n // block_size
    for b in range(blocks):
        lo = b * block_size
        verts = list(range(lo, lo + block_size))
        cnt = 0
        while cnt < per_block:
            u, v = rng.sample(verts, 2)
            if u > v:
                u, v = v, u
            if (u, v) in edges:
                continue
            edges.add((u, v))
            cnt += 1
    return n, sorted(edges)


def hub_tree_components(n, parts, seed):
    # 各成分は、先頭の頂点 (仕込んだ頂点) と、残りの頂点のランダムな木からなる。仕込んだ頂点は木の全頂点と結ぶ。
    rng = random.Random(seed)
    edges = []
    size = n // parts
    off = 0
    for gi in range(parts):
        s = size if gi < parts - 1 else n - off
        hub = off
        vs = list(range(off + 1, off + s))
        off += s
        for idx in range(1, len(vs)):
            v = vs[idx]
            p = vs[rng.randrange(idx)]
            edges.append((min(p, v), max(p, v)))
        for v in vs:
            edges.append((hub, v))
    return n, edges


def planted_triangles(n, hubs, seed):
    rng = random.Random(seed)
    pairs = (n - hubs) // 2
    edges = []
    for i in range(pairs):
        a = hubs + 2 * i
        b = a + 1
        h = rng.randrange(hubs)
        edges.append((a, b))
        edges.append((h, a))
        edges.append((h, b))
    return hubs + 2 * pairs, edges


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    n = rng.randint(0, 14)
    m = 0 if n == 0 else rng.randint(0, 30)
    edges = []
    for i in range(m):
        if i > 0 and rng.random() < 0.15:
            u, v = edges[rng.randrange(len(edges))]
        else:
            u = rng.randrange(n)
            v = rng.randrange(n)
        edges.append((u, v))
    k = rng.randint(0, min(n + 2, 9))
    return n, edges, k


def make(seed):
    if seed == 0:
        return example()
    if seed == 1:
        return 0, [], 0
    if seed == 2:
        return 5, [], 0
    if seed == 3:
        return tree_case()
    if seed == 4:
        return forest_case()
    if seed == 5:
        return 3, [(0, 1), (1, 2), (2, 0)], 0
    if seed == 6:
        return one_cycle()
    if seed == 7:
        n, e, _ = two_cycles()
        return n, e, 1
    if seed == 8:
        n, e, _ = two_cycles()
        return n, e, 2
    if seed == 9:
        return complete(5) + (3,)
    if seed == 10:
        return grid(5, 5) + (5,)
    if seed == 11:
        return grid(5, 5) + (6,)
    if seed == 12:
        return wheel(40) + (2,)
    if seed == 13:
        return random_graph(50, 70, 101) + (6,)
    if seed == 14:
        return random_graph(30, 80, 108) + (9,)
    if seed == 15:
        return random_graph(30, 80, 108) + (10,)
    if seed == 16:
        return long_theta(3, 3000) + (1,)
    if seed == 17:
        return random_blocks(100000, 10, 20, 5) + (10,)
    if seed == 18:
        return hub_tree_components(100000, 8, 5) + (8,)
    if seed == 19:
        return planted_triangles(20000, 10, 21) + (10,)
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
