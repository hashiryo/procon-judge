#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/max-weight-clique の入力を作る。

1 行目に n m、続けて m 行に辺 u v、最後の 1 行に n 個の重み w_0 ... w_{n-1} を出す。
無向グラフで、自己ループ (u == v) は無視され、同じ辺が複数回出ても 1 本として扱われる。

seed 0 から 23 は本番のケース。
  0: 例 (n = 5。三角形 0-1-2、辺 2-3、孤立点 4。重み 1, 2, 3, 4, 5。重みの和が最大のクリークは
     {2, 3} で 7)
  1: n = 0 (辺も重みも無い。答えは 0)
  2: n = 1、辺 0 本、重み 5 (答えは 5)
  3: 辺 0 本 (n = 8。孤立点だけなので、いちばん重い 1 頂点の重み 100 が答え)
  4: 重みが全部 0 (n = 10、辺の割合 0.4。和は 0)
  5: 自己ループと多重辺 (n = 6。三角形 0-1-2 に自己ループと逆向きの辺を足し、辺 3-4 を重ねた。
     重み 5, 6, 7, 10, 9, 0。{3, 4} の 19 が答え)
  6: 完全グラフ (n = 60。重みは 0 と (i * 131 + 37) % 1000 で、正の重みの頂点をすべて含むのが答え)
  7: 星 (n = 41。中心 0 の重み 10、葉の重み (i * 7) % 50。重い葉 49 との辺が答えで 59)
  8: 木 (n = 60。頂点 v は v より小さいランダムな 1 頂点と結ぶ。重みは 0 から 1000)
  9: 閉路 (n = 60。重みは 0 から 10^9)
  10: 格子 (7 行 8 列、n = 56、辺 97 本。重みは 0 から 1000)
  11: 小さい乱択 (n = 12、辺の割合 0.4、重み 0 から 100)
  12: 小さい乱択 (n = 16、辺の割合 0.6、重みは 0 か 0 から 10^9)
  13: 乱択 (n = 15、辺の割合 0.8、重み 1 から 1000)
  14: 乱択 (n = 30、辺の割合 0.3、重み 0 から 1000)
  15: 乱択 (n = 30、辺の割合 0.8、重み 1 から 1000)
  16: 乱択 (n = 45、辺の割合 0.5、重み 1 から 1000)
  17: 乱択 (n = 60、辺の割合 0.1、重み 0 から 1000)
  18: 乱択 (n = 60、辺の割合 0.3、重み 1 から 1000)
  19: 乱択 (n = 60、辺の割合 0.5、重み 1 から 1000)
  20: 乱択 (n = 60、辺の割合 0.8、重み 1 から 1000)
  21: 重みが一様な乱択 (n = 60、辺の割合 0.5、重みは全部 7。重みなしの最大クリークの大きさの 7 倍)
  22: 1 頂点だけ重い形 (n = 16。0..14 の完全グラフに重み 6 ずつで和 90、孤立点 15 が
      重み 100。答えは 100)
  23: 重みの大きい独立集合が重いクリークより得になる形 (n = 18。0..7 は辺の無い独立集合で重み
      100 ずつ (和 800)。8..17 は重み 50 ずつの完全グラフ (和 500)。間の辺は無い。最大重みクリークは
      8..17 で 500、最大重み独立集合なら 0..7 と 8 の 1 頂点で 850 になる)

seed 1000 以上は、愚直解 (すべての部分集合の全探索) と突き合わせる小さい乱択。
n は 0 から 16、辺の割合は 0 から 1 の乱択で、自己ループと多重辺、重みの形 (全部 0、同じ重み、
小さい重み、大きい重み) をときどき混ぜる。
"""
import random
import sys


def example():
    return 5, [(0, 1), (1, 2), (0, 2), (2, 3)], [1, 2, 3, 4, 5]


def loops_and_duplicates():
    return 6, [
        (0, 0), (0, 1), (1, 0), (1, 2), (2, 0), (2, 2),
        (3, 4), (4, 3), (4, 4),
    ], [5, 6, 7, 10, 9, 0]


def complete(n):
    return n, [(u, v) for u in range(n) for v in range(u + 1, n)]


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


def random_dense(seed, n, p):
    rng = random.Random(seed)
    edges = [(u, v) for u in range(n) for v in range(u + 1, n) if rng.random() < p]
    return n, edges


def random_tree(seed, n):
    rng = random.Random(seed)
    return n, [(rng.randrange(v), v) for v in range(1, n)]


def random_weights(seed, n, lo, hi, zero_p=0.0):
    rng = random.Random(seed)
    if zero_p > 0.0:
        return [0 if rng.random() < zero_p else rng.randrange(lo, hi + 1) for _ in range(n)]
    return [rng.randrange(lo, hi + 1) for _ in range(n)]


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
    kind = rng.choice([0, 1, 2, 3])
    if kind == 0:
        weights = [0] * n
    elif kind == 1:
        weights = [rng.choice([0, 1, 7]) for _ in range(n)]
    elif kind == 2:
        weights = [rng.randrange(0, 10**9 + 1) for _ in range(n)]
    else:
        weights = [rng.randrange(0, 1001) for _ in range(n)]
    return n, edges, weights


def make(seed):
    if seed == 0:
        return example()
    if seed == 1:
        return 0, [], []
    if seed == 2:
        return 1, [], [5]
    if seed == 3:
        return 8, [], [3, 100, 7, 0, 7, 50, 50, 1]
    if seed == 4:
        n, edges = random_dense(4, 10, 0.4)
        return n, edges, [0] * n
    if seed == 5:
        return loops_and_duplicates()
    if seed == 6:
        n, edges = complete(60)
        return n, edges, [0 if i % 7 == 0 else (i * 131 + 37) % 1000 for i in range(n)]
    if seed == 7:
        n, edges = star(41)
        return n, edges, [10] + [(i * 7) % 50 for i in range(1, n)]
    if seed == 8:
        n, edges = random_tree(8, 60)
        return n, edges, random_weights(108, n, 0, 1000)
    if seed == 9:
        n, edges = cycle(60)
        return n, edges, random_weights(109, n, 0, 10**9)
    if seed == 10:
        n, edges = grid(7, 8)
        return n, edges, random_weights(110, n, 0, 1000)
    if seed == 11:
        n, edges = random_dense(111, 12, 0.4)
        return n, edges, random_weights(211, n, 0, 100)
    if seed == 12:
        n, edges = random_dense(112, 16, 0.6)
        return n, edges, random_weights(212, n, 0, 10**9, zero_p=0.25)
    if seed == 13:
        n, edges = random_dense(13, 15, 0.8)
        return n, edges, random_weights(113, n, 1, 1000)
    if seed == 14:
        n, edges = random_dense(14, 30, 0.3)
        return n, edges, random_weights(114, n, 0, 1000)
    if seed == 15:
        n, edges = random_dense(15, 30, 0.8)
        return n, edges, random_weights(115, n, 1, 1000)
    if seed == 16:
        n, edges = random_dense(16, 45, 0.5)
        return n, edges, random_weights(116, n, 1, 1000)
    if seed == 17:
        n, edges = random_dense(17, 60, 0.1)
        return n, edges, random_weights(117, n, 0, 1000, zero_p=0.1)
    if seed == 18:
        n, edges = random_dense(18, 60, 0.3)
        return n, edges, random_weights(118, n, 1, 1000)
    if seed == 19:
        n, edges = random_dense(19, 60, 0.5)
        return n, edges, random_weights(119, n, 1, 1000)
    if seed == 20:
        n, edges = random_dense(20, 60, 0.8)
        return n, edges, random_weights(120, n, 1, 1000)
    if seed == 21:
        n, edges = random_dense(21, 60, 0.5)
        return n, edges, [7] * n
    if seed == 22:
        n, edges = complete(15)
        return 16, edges, [6] * 15 + [100]
    if seed == 23:
        edges = [(u, v) for u in range(8, 18) for v in range(u + 1, 18)]
        return 18, edges, [100] * 8 + [50] * 10
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 23、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    n, edges, weights = make(seed)
    out = [f"{n} {len(edges)}"]
    out += [f"{u} {v}" for u, v in edges]
    out.append(" ".join(str(x) for x in weights))
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
