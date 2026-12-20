#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/d-hitting-set の入力を作る。

1 行目に n m k、続けて m 行に辺の大きさ s と s 個の頂点 v_1 ... v_s を出す。頂点は 0 <= v < n。
辺の中の重複する頂点は 1 つとして扱われ、大きさ 0 の辺があれば答えは無い。

seed 0 から 19 は本番のケース。
  0: 例 (n = 5。辺 {0,1}, {1,2}, {2,3,4}、k = 2。{1,2} が当てる)
  1: n = 0、辺 0 本、k = 0 (空の集合が当てる)
  2: n = 5、辺 0 本、k = 0 (空の集合が当てる)
  3: k = 0 で辺がある形 (n = 4、辺 {0,1}、k = 0。答えは無い)
  4: 空の辺 (n = 3、辺 {0,1}, {}, {1,2}、k = 3。答えは無い)
  5: 大きさ 1 の辺と辺の中の重複 (n = 12。{2}, {5}, {2,5}, {2,5,8}, {9,9}, {9,9,4}、k = 3。{2,5,9} が当てる)
  6: d = 2 の答えなし (4 つの三角形、n = 12、辺 12 本、k = 7。最小の被覆は 8)
  7: d = 2 の答えあり (6 と同じで k = 8)
  8: d = 2 の乱択 (n = 40、確率 0.12 の無向辺、k = 12)
  9: d = 3 の乱択 (n = 20、3 つ組 40 本、k = 10)
  10: d = 4 の乱択 (n = 16、4 つ組 30 本、k = 7)
  11: d = 3 の答えなし (K_5 の完全 3-uniform 3 成分、n = 15、辺 30 本、k = 8。最小は 9)
  12: d = 3 の答えあり (11 と同じで k = 9)
  13: 重複する辺と部分集合の辺が多い形 (n = 30。3 つ組 6 本に、それぞれ 25 本の複製と 20 本の上位集合 (大きさ 4 と 5)
      を足した 270 本、k = 3。{27,28,29} が当てる)
  14: すべての頂点が入った大きい辺 (n = 5。辺 0 から 4 までの 5 要素の辺と {0,1}, {1,2,3}, {3,4}、k = 2。
      {1,3} が当てる)
  15: 完全 3-uniform の小さい形 (n = 8、辺 56 本、k = 5。最小は 6 なので答えは無い)
  16: 疎な大きい乱択 d = 3 の答えなし (n = 100000、3 つ組 200000 本、k = 12)
  17: 疎な大きい乱択 d = 3 の答えあり (n = 100000、3 つ組 200000 本。当てる 9 頂点 (99991 から 99999) を
      仕込み、各辺はそのうち 1 つと乱択の 2 頂点からなる。k = 9)
  18: 疎な大きい乱択 d = 2 の答えなし (n = 100000。輪 100000 本と乱択の置換の辺 100000 本、k = 20)
  19: 疎な大きい乱択 d = 2 の答えあり (n = 100000。当てる 15 頂点 (99985 から 99999) を仕込み、残り 99985 頂点が
      それぞれそのうち 2 頂点と結ぶ 199970 本、k = 15)

seed 1000 以上は、愚直解 (頂点の部分集合の全探索) と突き合わせる小さい乱択。
n は 0 から 14、k は 0 から min(n + 2, 9) の乱択で、辺は大きさ 0 から 5、辺の中の重複をときどき含む。
"""
import itertools
import random
import sys


def disjoint_triangles(t):
    edges = []
    for i in range(t):
        a, b, c = 3 * i, 3 * i + 1, 3 * i + 2
        edges += [(a, b), (b, c), (c, a)]
    return 3 * t, edges


def random_graph(n, p, seed):
    rng = random.Random(seed)
    edges = [(u, v) for u in range(n) for v in range(u + 1, n) if rng.random() < p]
    return n, edges


def random_uniform(n, m, size, seed):
    rng = random.Random(seed)
    edges = []
    for _ in range(m):
        e = []
        while len(e) < size:
            v = rng.randrange(n)
            if v not in e:
                e.append(v)
        edges.append(tuple(e))
    return n, edges


def complete_uniform(n, size, offset=0):
    edges = [tuple(v + offset for v in c) for c in itertools.combinations(range(n), size)]
    return edges


def disjoint_complete_3_uniform(parts, size, part_size):
    edges = []
    n = parts * part_size
    for p in range(parts):
        edges += complete_uniform(part_size, size, p * part_size)
    return n, edges


def reduction_heavy():
    rng = random.Random(13)
    n = 30
    bases = [
        [0, 5, 27],
        [1, 6, 27],
        [2, 7, 28],
        [3, 8, 29],
        [4, 9, 28],
        [5, 10, 29],
    ]
    edges = []
    for b in bases:
        for _ in range(25):
            edges.append(tuple(b))
        others = [v for v in range(26) if v not in b]
        for _ in range(10):
            extra = rng.sample(others, 2)
            edges.append(tuple(sorted(b + extra)))
        for _ in range(10):
            extra = rng.choice(others)
            edges.append(tuple(sorted(b + [extra])))
    rng.shuffle(edges)
    return n, edges, 3


def all_vertices_edge():
    n = 5
    edges = [
        (0, 1, 2, 3, 4),
        (0, 1),
        (1, 2, 3),
        (3, 4),
    ]
    return n, edges, 2


def sparse_big_d3_no():
    n = 100000
    m = 200000
    rng = random.Random(16)
    edges = []
    for _ in range(m):
        a = rng.randrange(n)
        b = rng.randrange(n)
        while b == a:
            b = rng.randrange(n)
        c = rng.randrange(n)
        while c == a or c == b:
            c = rng.randrange(n)
        edges.append((a, b, c))
    return n, edges, 12


def sparse_big_d3_planted():
    n = 100000
    m = 200000
    hubs = 9
    lo = n - hubs
    rng = random.Random(17)
    edges = []
    for _ in range(m):
        h = lo + rng.randrange(hubs)
        a = rng.randrange(lo)
        b = rng.randrange(lo)
        while b == a:
            b = rng.randrange(lo)
        edges.append((a, b, h))
    return n, edges, hubs


def cycle_plus_permutation(n, seed):
    rng = random.Random(seed)
    edges = [(i, (i + 1) % n) for i in range(n)]
    perm = list(range(n))
    rng.shuffle(perm)
    edges += [(i, perm[i]) for i in range(n)]
    return n, edges


def planted_hubs_d2(n, hubs, seed):
    rng = random.Random(seed)
    lo = n - hubs
    edges = []
    for v in range(lo):
        a = rng.randrange(hubs)
        b = rng.randrange(hubs)
        while b == a:
            b = rng.randrange(hubs)
        edges.append((v, lo + a))
        edges.append((v, lo + b))
    return n, edges


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    n = rng.randint(0, 14)
    m = rng.randint(0, 12)
    edges = []
    for _ in range(m):
        s = rng.choice([0, 1, 1, 2, 2, 2, 3, 3, 4, 5])
        if n == 0:
            edges.append(())
            continue
        e = [rng.randrange(n) for _ in range(s)]
        if rng.random() < 0.25:
            e.sort()
        edges.append(tuple(e))
    k = rng.randint(0, min(n + 2, 9))
    return n, edges, k


def make(seed):
    if seed == 0:
        return 5, [(0, 1), (1, 2), (2, 3, 4)], 2
    if seed == 1:
        return 0, [], 0
    if seed == 2:
        return 5, [], 0
    if seed == 3:
        return 4, [(0, 1)], 0
    if seed == 4:
        return 3, [(0, 1), (), (1, 2)], 3
    if seed == 5:
        return 12, [(2,), (5,), (2, 5), (2, 5, 8), (9, 9), (9, 9, 4)], 3
    if seed == 6:
        return disjoint_triangles(4) + (7,)
    if seed == 7:
        return disjoint_triangles(4) + (8,)
    if seed == 8:
        return random_graph(40, 0.12, 8) + (12,)
    if seed == 9:
        return random_uniform(20, 40, 3, 9) + (10,)
    if seed == 10:
        return random_uniform(16, 30, 4, 10) + (7,)
    if seed == 11:
        return disjoint_complete_3_uniform(3, 3, 5) + (8,)
    if seed == 12:
        return disjoint_complete_3_uniform(3, 3, 5) + (9,)
    if seed == 13:
        return reduction_heavy()
    if seed == 14:
        return all_vertices_edge()
    if seed == 15:
        return 8, complete_uniform(8, 3), 5
    if seed == 16:
        return sparse_big_d3_no()
    if seed == 17:
        return sparse_big_d3_planted()
    if seed == 18:
        return cycle_plus_permutation(100000, 18) + (20,)
    if seed == 19:
        return planted_hubs_d2(100000, 15, 19) + (15,)
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    n, edges, k = make(seed)
    out = [f"{n} {len(edges)} {k}"]
    for e in edges:
        if e:
            out.append(f"{len(e)} " + " ".join(map(str, e)))
        else:
            out.append("0")
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
