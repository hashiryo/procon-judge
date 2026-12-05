#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""abc482-g (Degree Harmony 2) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 10、2 <= N <= 500、1 <= M <= N(N-1)/2、1 <= A_i <= N-1、Σ A_i <= 500、
すべてのテストケースの (Σ A_i)^3 の総和 <= 500^3、M の総和 <= 2 * 10^5。
seed 0 から 15 までが本番のケース。例、角、乱択、上限が多い形、辺が疎な形、制約いっぱいの形を混ぜる。
seed 1000 以上は、愚直解 (辺の部分集合を全部試す) が解ける小さい入力 (辺 14 本まで)。
"""

import random
import sys

MAX_M = 2 * 10**5
MAX_SUMA_CUBED = 500**3


def complete_edges(n):
    return [(u, v) for u in range(n) for v in range(u + 1, n)]


def path_edges(n):
    return [(i, i + 1) for i in range(n - 1)]


def cycle_edges(n):
    return path_edges(n) + [(n - 1, 0)]


def star_edges(n, center=0):
    return [(min(center, v), max(center, v)) for v in range(n) if v != center]


def random_edges(rng, n, m):
    all_edges = complete_edges(n) if m > n * (n - 1) // 4 else None
    if all_edges is not None:
        return rng.sample(all_edges, m)
    seen, out = set(), []
    while len(out) < m:
        u = rng.randrange(n)
        v = rng.randrange(n)
        if u == v:
            continue
        e = (min(u, v), max(u, v))
        if e in seen:
            continue
        seen.add(e)
        out.append(e)
    return out


def bipartite_edges(n):
    h = n // 2
    return [(u, v) for u in range(h) for v in range(h, n)]


def caps_const(n, k):
    return [min(k, n - 1)] * n


def caps_random(rng, n, total):
    """total (n <= total <= n (n-1)) を、各 1 以上 n-1 以下の n 個に乱択で分ける。"""
    caps = [1] * n
    rest = total - n
    while rest > 0:
        v = rng.randrange(n)
        if caps[v] < n - 1:
            caps[v] += 1
            rest -= 1
    return caps


def caps_concentrated(rng, n, total, hubs):
    """total を、hubs 個の頂点に多めに、残りを 1 にする。"""
    caps = [1] * n
    rest = total - n
    order = list(range(n))
    rng.shuffle(order)
    while rest > 0:
        v = order[rng.randrange(hubs)]
        if caps[v] < n - 1:
            caps[v] += 1
            rest -= 1
    return caps


def solve_max_edges(n, caps, edges):
    """制約の確認用に、答えの上限 (ΣA/2 と辺数) を返す。"""
    return min(len(edges), sum(caps) // 2)


def make_case(rng, n, caps, edges):
    edges = sorted({(min(u, v), max(u, v)) for u, v in edges})
    assert 2 <= n <= 500, n
    assert 1 <= len(edges) <= n * (n - 1) // 2, (n, len(edges))
    assert len(caps) == n
    for x in caps:
        assert 1 <= x <= n - 1, (x, n)
    assert sum(caps) <= 500, sum(caps)
    return (n, caps, edges)


def build(seed, rng):
    if seed == 0:  # 問題文の例
        return [
            (4, [2, 2, 1, 1], [(0, 1), (0, 2), (0, 3), (1, 2)]),
            (6, [3, 3, 1, 1, 1, 1], [(0, 1), (0, 2), (0, 4), (1, 2), (1, 4), (2, 3), (4, 5)]),
            (10, [1, 2, 2, 1, 1, 1, 1, 1, 1, 1],
             [(0, 1), (0, 4), (0, 7), (1, 2), (1, 3), (2, 3), (4, 5), (4, 6), (5, 6), (7, 8), (7, 9), (8, 9)]),
        ]
    if seed == 1:  # 最小 (N = 2、辺が 1 本)
        return [(2, [1, 1], [(0, 1)])]
    if seed == 2:  # 同じ 2 頂点で上限が足りない形 (N = 2 は辺 1 本だけ) の角
        return [(3, [1, 1, 1], [(0, 1), (1, 2), (0, 2)]),
                (3, [2, 1, 1], [(0, 1), (1, 2), (0, 2)]),
                (2, [1, 1], [(0, 1)])]
    if seed == 3:  # パス、上限 1 (最大マッチング)
        return [(20, caps_const(20, 1), path_edges(20))]
    if seed == 4:  # 星、中心の上限だけ大きい
        return [(50, [20] + [1] * 49, star_edges(50))]
    if seed == 5:  # 完全グラフ、上限 1 (最大マッチング)
        return [(30, caps_const(30, 1), complete_edges(30))]
    if seed == 6:  # 完全 2 部、上限 2
        return [(60, caps_const(60, 2), bipartite_edges(60))]
    if seed == 7:  # 制約いっぱい: N = 500 の完全グラフ、上限 1
        n = 500
        return [(n, caps_const(n, 1), complete_edges(n))]
    if seed == 8:  # 制約いっぱい: N = 500 の完全グラフ、上限は乱択で和 500
        n = 500
        return [(n, caps_random(rng, n, 500), complete_edges(n))]
    if seed == 9:  # 制約いっぱい: 上限を 3 頂点に集める
        n = 500
        return [(n, caps_concentrated(rng, n, 500, 3), complete_edges(n))]
    if seed == 10:  # T = 10、乱択の中くらい
        out = []
        for _ in range(10):
            n = rng.randrange(5, 40)
            total = rng.randrange(n, min(60, n * (n - 1)) + 1)
            edges = random_edges(rng, n, rng.randrange(1, n * (n - 1) // 2 + 1))
            out.append(make_case(rng, n, caps_random(rng, n, total), edges))
        return out
    if seed == 11:  # 制約いっぱい: N = 500 のパス、上限 1
        n = 500
        return [(n, caps_const(n, 1), path_edges(n))]
    if seed == 12:  # 上限が全部 N - 1 で、全部の辺が選べる (ΣA <= 500 なので N は小さくする)
        n = 20
        return [(n, caps_const(n, n - 1), complete_edges(n))]
    if seed == 13:  # 制約いっぱい: N = 500、辺は乱択で 2 * 10^5 本は超えるので 12 万本、上限 1
        n = 500
        return [(n, caps_const(n, 1), random_edges(rng, n, 100000))]
    if seed == 14:  # 2 部の形で上限 1、頂点が多い
        n = 400
        return [(n, caps_const(n, 1), bipartite_edges(n))]
    if seed == 15:  # 上限が小さい頂点と大きい頂点の混ざり、辺は 2 部と乱択
        n = 300
        caps = caps_random(rng, n, 300)
        edges = bipartite_edges(n)
        edges += random_edges(rng, n, 30000)
        return [make_case(rng, n, caps, edges)]
    # 小さい乱択 (愚直解で解ける大きさ)
    out = []
    t = 1 + rng.randrange(3)
    for _ in range(t):
        n = rng.randrange(2, 8)
        max_m = min(14, n * (n - 1) // 2)
        m = rng.randrange(1, max_m + 1)
        caps = [rng.randrange(1, min(3, n - 1) + 1) for _ in range(n)]
        # ΣA は 8 以下に抑える (小さい入力を保つ)
        if sum(caps) > 8:
            caps = [1] * n
        out.append(make_case(rng, n, caps, random_edges(rng, n, m)))
    return out


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1000003 + 17)
    cases = build(seed, rng)
    total_m = sum(len(e) for _, _, e in cases)
    total_cube = sum(sum(a) ** 3 for _, a, _ in cases)
    assert 1 <= len(cases) <= 10, len(cases)
    assert total_m <= MAX_M, total_m
    assert total_cube <= MAX_SUMA_CUBED, total_cube
    lines = [str(len(cases))]
    for n, caps, edges in cases:
        lines.append(f"{n} {len(edges)}")
        lines.append(" ".join(map(str, caps)))
        for u, v in edges:
            lines.append(f"{u + 1} {v + 1}")
    sys.stdout.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
