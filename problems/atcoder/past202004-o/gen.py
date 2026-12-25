"""past202004-o (Variable Spanning Trees) の入力を作る。N M と M 本の辺 (A B C) を出す。

seed が 0 から count - 1 までは本番のケースで、例、角のケース、制約いっぱいのグラフが並ぶ。
seed が 1000 以上なら、辺ごとにその辺を強制して最小全域木を作り直す愚直解で解ける小さいグラフを出す
(pj testdata crosscheck 用)。2000 以上なら、同じ愚直解でまだ解ける 20 頂点までのグラフを出す。
"""

import itertools
import random
import sys

MAX_N = 10**5
MAX_M = 10**5
MAX_C = 10**9

# 例 1〜3。(N, 辺 (A, B, C) の列)。
SAMPLES = [
    (3, [(1, 2, 2), (2, 3, 5), (3, 1, 3)]),
    (5, [(1, 2, 8), (2, 3, 9), (2, 4, 7), (3, 1, 5), (3, 4, 6), (4, 1, 8), (3, 5, 1)]),
    (
        8,
        [
            (1, 2, 314159265),
            (2, 3, 358979323),
            (3, 4, 846264338),
            (1, 3, 327950288),
            (1, 4, 419716939),
            (2, 4, 937510582),
            (1, 5, 97494459),
            (1, 6, 230781640),
            (1, 7, 628620899),
            (1, 8, 862803482),
        ],
    ),
]

# 角のケース。(N, 辺 (A, B, C) の列)。
FIXED = [
    (2, [(1, 2, 1)]),
    (2, [(1, 2, MAX_C)]),
    (3, [(1, 2, MAX_C), (2, 3, MAX_C), (1, 3, MAX_C)]),
    (3, [(1, 2, 5), (2, 3, 7)]),
    (4, [(1, 2, 1), (1, 3, 2), (1, 4, 3)]),
    (4, [(1, 2, 1), (2, 3, 2), (3, 4, 3), (1, 4, 10)]),
    (3, [(1, 2, 1), (2, 3, 1), (1, 3, 1)]),
    (4, [(1, 2, 1), (2, 3, 2), (3, 4, 3), (1, 3, 4), (2, 4, 5), (1, 4, 6)]),
    (6, [(1, 2, 1), (2, 3, 1), (3, 4, 1), (4, 5, 1), (5, 6, 1), (6, 1, 1)]),
    (5, [(1, 2, MAX_C), (2, 3, 1), (3, 4, MAX_C), (4, 5, 1), (1, 5, MAX_C), (2, 4, 1), (1, 3, MAX_C)]),
]

# 本番の大きいケース。(N, M, グラフの作り方)。
PLANS = [
    (MAX_N, 100000, "random"),
    (MAX_N, 100000, "random_small"),
    (MAX_N, 100000, "random_few"),
    (MAX_N, 100000, "random_equal"),
    (MAX_N, 99999, "path"),
    (MAX_N, 100000, "path_extra"),
    (MAX_N, 99999, "star"),
    (MAX_N, 100000, "star_extra"),
    (MAX_N, 100000, "tree_extra"),
    (448, 100000, "dense"),
    (448, 100000, "dense_few"),
    (448, 100000, "dense_equal"),
    (1000, 100000, "random"),
]


def random_tree(rng: random.Random, n: int) -> list[tuple[int, int]]:
    return [(rng.randint(1, v - 1), v) for v in range(2, n + 1)]


def add_random_edges(rng: random.Random, n: int, edges: list[tuple[int, int]], total: int) -> None:
    seen = {(min(a, b), max(a, b)) for a, b in edges}
    while len(edges) < total:
        a = rng.randint(1, n)
        b = rng.randint(1, n)
        if a == b:
            continue
        if a > b:
            a, b = b, a
        if (a, b) in seen:
            continue
        seen.add((a, b))
        edges.append((a, b))


def dense_edges(rng: random.Random, n: int, m: int) -> list[tuple[int, int]]:
    all_pairs = list(itertools.combinations(range(1, n + 1), 2))
    rng.shuffle(all_pairs)
    return all_pairs[:m]


def make_case(n: int, m: int, kind: str, rng: random.Random) -> tuple[int, list[tuple[int, int, int]]]:
    if kind in ("path", "path_extra"):
        edges = [(i, i + 1) for i in range(1, n)]
        if kind == "path_extra":
            edges.append((1, n))
    elif kind in ("star", "star_extra"):
        edges = [(1, i) for i in range(2, n + 1)]
        if kind == "star_extra":
            edges.append((2, 3))
    elif kind in ("dense", "dense_few", "dense_equal"):
        edges = dense_edges(rng, n, m)
    else:
        edges = random_tree(rng, n)
        rng.shuffle(edges)
        add_random_edges(rng, n, edges, m)
    if kind in ("random_equal", "dense_equal"):
        weights = [MAX_C] * len(edges)
    elif kind in ("random_few", "dense_few"):
        weights = [rng.randint(1, 3) for _ in edges]
    elif kind == "random_small":
        weights = [rng.randint(1, 1000) for _ in edges]
    else:
        weights = [rng.randint(1, MAX_C) for _ in edges]
    return n, [(a, b, w) for (a, b), w in zip(edges, weights)]


def small_case(rng: random.Random, nmax: int) -> tuple[int, list[tuple[int, int, int]]]:
    n = rng.randint(2, nmax)
    max_m = min(n * (n - 1) // 2, 30)
    m = rng.randint(n - 1, max_m)
    full = list(itertools.combinations(range(1, n + 1), 2))
    rng.shuffle(full)
    # 全域木を 1 本作り、残りの枠を連続した辺で埋める。
    edges = []
    tree = []
    parent = list(range(n + 1))

    def root(x: int) -> int:
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x

    for a, b in full:
        if len(tree) == n - 1:
            break
        if root(a) != root(b):
            parent[root(a)] = root(b)
            tree.append((a, b))
    used = set(tree)
    rest = [e for e in full if e not in used]
    edges = tree + rest[: m - (n - 1)]
    how = rng.choice(["small", "big", "few"])
    if how == "small":
        weights = [rng.randint(1, 5) for _ in edges]
    elif how == "big":
        weights = [rng.randint(1, MAX_C) for _ in edges]
    else:
        weights = [rng.choice([1, 2, MAX_C]) for _ in edges]
    rng.shuffle(edges)
    return n, [(a, b, w) for (a, b), w in zip(edges, weights)]


def case_for(seed: int, rng: random.Random) -> tuple[int, list[tuple[int, int, int]]]:
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        return FIXED[seed]
    seed -= len(FIXED)
    n, m, kind = PLANS[seed]
    return make_case(n, m, kind, rng)


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 2000:
        n, edges = small_case(rng, 20)
    elif seed >= 1000:
        n, edges = small_case(rng, 8)
    else:
        n, edges = case_for(seed, rng)
    assert 2 <= n <= MAX_N
    assert n - 1 <= len(edges) <= min(MAX_M, n * (n - 1) // 2)
    seen = set()
    for a, b, c in edges:
        assert 1 <= a <= n and 1 <= b <= n and a != b and 1 <= c <= MAX_C
        key = (min(a, b), max(a, b))
        assert key not in seen
        seen.add(key)
    out = [f"{n} {len(edges)}"]
    out.extend(f"{a} {b} {c}" for a, b, c in edges)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
