#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""abc472-e (Odd Cycle) の入力を作る。T と、T 個のテストケース (N M と M 本の辺) を出す。

制約: 1 <= T <= 2 * 10^5、1 <= N, M <= 2 * 10^5、すべてのケースの N の和と M の和がそれぞれ 2 * 10^5 以下、
グラフは単純連結無向グラフ。
seed が 0 から count - 1 までは本番のケース。例、角のケース、制約いっぱいの大きなグラフ (道、星、閉路、
乱択の二部グラフ、乱択の非二部グラフ、小さなケースを大量に並べたもの) を置く。
seed が 1000 以上なら、単純な閉路を深さ優先で全部探す愚直解 (brute.cpp) で解ける N <= 7 の小さなグラフを出す
(pj testdata crosscheck 用)。
"""

from __future__ import annotations

import random
import sys

MAX_SUM = 2 * 10**5

# 例 1 (4 ケース)。
SAMPLES = [
    (3, [(1, 2), (2, 3), (1, 3)]),
    (7, [(1, 2), (2, 3), (3, 4), (1, 4), (4, 5), (5, 6), (6, 7)]),
    (5, [(1, 2), (2, 3), (3, 4), (4, 5), (1, 5)]),
    (9, [(1, 2), (2, 3), (3, 4), (4, 5), (1, 5), (6, 7), (7, 8), (8, 9), (6, 9), (1, 6)]),
]

# 角のケース (1 ケースの入力)。
FIXED = [
    (2, [(1, 2)]),  # 最小の二部グラフ
    (3, [(1, 2), (2, 3), (1, 3)]),  # 三角形
    (3, [(1, 2), (2, 3)]),  # 道 (二部)
    (4, [(1, 2), (2, 3), (3, 4), (4, 1)]),  # 偶長の閉路 (二部)
    (5, [(1, 2), (2, 3), (3, 4), (4, 5), (5, 1)]),  # 奇長の閉路
    (4, [(1, 2), (2, 3), (3, 1), (3, 4)]),  # 三角形に尾
    (4, [(u, v) for u in range(1, 5) for v in range(u + 1, 5)]),  # 完全グラフ K4
    (6, [(u, v) for u in range(1, 4) for v in range(4, 7)]),  # 完全二部グラフ K_{3,3}
    (5, [(1, 2), (1, 3), (1, 4), (1, 5)]),  # 星 (二部)
]


def path_edges(n: int) -> list[tuple[int, int]]:
    return [(i, i + 1) for i in range(1, n)]


def star_edges(n: int) -> list[tuple[int, int]]:
    return [(1, i) for i in range(2, n + 1)]


def cycle_edges(n: int) -> list[tuple[int, int]]:
    return path_edges(n) + [(n, 1)]


def random_tree_edges(rng: random.Random, n: int) -> list[tuple[int, int]]:
    # 頂点の番号をランダムに並べ替えてから、番号の小さい側へつなぐ木を作る。
    perm = list(range(1, n + 1))
    rng.shuffle(perm)
    edges = []
    for i in range(1, n):
        j = rng.randrange(i)
        a, b = perm[i], perm[j]
        edges.append((min(a, b), max(a, b)))
    return edges


def tree_coloring(n: int, edges: list[tuple[int, int]]) -> list[int]:
    adj = [[] for _ in range(n + 1)]
    for a, b in edges:
        adj[a].append(b)
        adj[b].append(a)
    col = [-1] * (n + 1)
    col[1] = 0
    stack = [1]
    while stack:
        u = stack.pop()
        for v in adj[u]:
            if col[v] < 0:
                col[v] = col[u] ^ 1
                stack.append(v)
    return col


def add_extra_edges(
    rng: random.Random,
    n: int,
    edges: list[tuple[int, int]],
    target_m: int,
    col: list[int] | None,
) -> list[tuple[int, int]]:
    """edges に、重複と自己ループを避けて target_m まで辺を足す。col があれば同じ色の間の辺だけを足す (二部を保つ)。"""
    have = {(min(a, b), max(a, b)) for a, b in edges}
    edges = list(edges)
    if target_m <= len(edges):
        return edges[:target_m]
    # 足せる辺が少なければ、できるだけ足してから残りは何もしない。
    tries = 0
    while len(edges) < target_m and tries < target_m * 20 + 100:
        tries += 1
        a = rng.randint(1, n)
        b = rng.randint(1, n)
        if a == b:
            continue
        if col is not None and col[a] == col[b]:
            continue
        e = (min(a, b), max(a, b))
        if e in have:
            continue
        have.add(e)
        edges.append(e)
    return edges


def odd_forced_graph(rng: random.Random, n: int, target_m: int) -> list[tuple[int, int]]:
    """乱択の木に、木の塗り分けで同じ色の 2 頂点を結ぶ辺を 1 本以上入れて、奇数長の閉路があるようにする。"""
    edges = random_tree_edges(rng, n)
    col = tree_coloring(n, edges)
    have = {(min(a, b), max(a, b)) for a, b in edges}
    # 同じ色の 2 頂点を 1 組選んで辺を足す。
    groups = [[], []]
    for v in range(1, n + 1):
        groups[col[v]].append(v)
    big = max(groups, key=len)
    if len(big) >= 2:
        u, v = rng.sample(big, 2)
        e = (min(u, v), max(u, v))
        if e not in have:
            edges.append(e)
            have.add(e)
    edges = add_extra_edges(rng, n, edges, target_m, None)
    return edges


def large_plan(seed: int, rng: random.Random) -> list[tuple[int, list[tuple[int, int]]]]:
    plans = [
        "path",  # N = 2 * 10^5 の道 (二部)
        "star",  # N = 2 * 10^5 の星 (二部)
        "odd_cycle",  # N = 199999 の奇長の閉路
        "even_cycle",  # N = 200000 の偶長の閉路 (二部)
        "random_bipartite",  # 乱択の二部グラフ (N = M = 200000)
        "random_odd",  # 乱択の非二部グラフ (N = M = 200000)
        "random_tree_odd_edge",  # 乱択の木に同じ色の辺を 1 本足したもの
        "many_pairs",  # N = 2 のケースを 10^5 個
        "many_mixed",  # 4 頂点のケースを 5 * 10^4 個 (三角形と道を混ぜる)
    ]
    how = plans[seed % len(plans)]
    if how == "path":
        return [(MAX_SUM, path_edges(MAX_SUM))]
    if how == "star":
        return [(MAX_SUM, star_edges(MAX_SUM))]
    if how == "odd_cycle":
        n = MAX_SUM - 1
        return [(n, cycle_edges(n))]
    if how == "even_cycle":
        return [(MAX_SUM, cycle_edges(MAX_SUM))]
    if how == "random_bipartite":
        n = MAX_SUM
        tree = random_tree_edges(rng, n)
        col = tree_coloring(n, tree)
        edges = add_extra_edges(rng, n, tree, MAX_SUM, col)
        return [(n, edges)]
    if how == "random_odd":
        n = MAX_SUM
        return [(n, odd_forced_graph(rng, n, MAX_SUM))]
    if how == "random_tree_odd_edge":
        n = MAX_SUM
        edges = random_tree_edges(rng, n)
        col = tree_coloring(n, edges)
        groups = [[], []]
        for v in range(1, n + 1):
            groups[col[v]].append(v)
        big = max(groups, key=len)
        u, v = rng.sample(big, 2)
        edges.append((min(u, v), max(u, v)))
        return [(n, edges)]
    if how == "many_pairs":
        return [(2, [(1, 2)]) for _ in range(MAX_SUM // 2)]
    assert how == "many_mixed"
    cases = []
    for i in range(MAX_SUM // 4):
        if i % 2 == 0:
            cases.append((4, [(1, 2), (2, 3), (3, 1), (3, 4)]))
        else:
            cases.append((4, [(1, 2), (2, 3), (3, 4)]))
    return cases


def small_cases(seed: int, rng: random.Random) -> list[tuple[int, list[tuple[int, int]]]]:
    t = rng.randint(1, 3)
    cases = []
    for _ in range(t):
        n = rng.randint(2, 7)
        edges = random_tree_edges(rng, n)
        col = tree_coloring(n, edges)
        if rng.random() < 0.5:
            # 二部を保つ辺だけを足す
            edges = add_extra_edges(rng, n, edges, rng.randint(len(edges), n * (n - 1) // 2), col)
            # add_extra_edges は同じ色の間を足さないので、足せる上限は実際には二部の辺数
        else:
            edges = add_extra_edges(rng, n, edges, rng.randint(len(edges), n * (n - 1) // 2), None)
        cases.append((n, edges))
    return cases


def emit(cases: list[tuple[int, list[tuple[int, int]]]]) -> None:
    assert 1 <= len(cases) <= 2 * 10**5
    sum_n = sum(n for n, _ in cases)
    sum_m = sum(len(es) for _, es in cases)
    assert sum_n <= MAX_SUM and sum_m <= MAX_SUM, (sum_n, sum_m)
    out = [str(len(cases))]
    for n, edges in cases:
        assert 2 <= n <= MAX_SUM and 1 <= len(edges) <= MAX_SUM
        seen = set()
        for a, b in edges:
            assert 1 <= a <= n and 1 <= b <= n and a != b
            e = (min(a, b), max(a, b))
            assert e not in seen
            seen.add(e)
        out.append(f"{n} {len(edges)}")
        out += [f"{a} {b}" for a, b in edges]
    sys.stdout.write("\n".join(out) + "\n")


def main() -> None:
    seed = int(sys.argv[1])
    if seed >= 1000:
        emit(small_cases(seed, random.Random(seed)))
        return
    if seed < len(SAMPLES):
        emit([SAMPLES[seed]])
        return
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        emit([FIXED[seed]])
        return
    emit(large_plan(seed - len(FIXED), random.Random(seed)))


if __name__ == "__main__":
    main()
