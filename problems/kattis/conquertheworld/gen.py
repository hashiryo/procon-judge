"""kattis-conquertheworld (Conquer The World) の入力を作る。n、n-1 本の辺、n 行の x_i y_i を出す。

n 個の国が木でつながり、辺 j を通るのに 1 個の軍あたり c_j かかる。国 i に x_i 個の軍がいて、
y_i 個以上を最終的に置く。合計の軍は y の和以上で 10^6 以下。最小費用を出す。
1 <= n <= 250000、1 <= c_j <= 10^6、x_i, y_i >= 0。

seed が 0 から count - 1 までは本番のケース。例の 2 つ、角のケース、n = 250000 のケース。
木は道、星、ランダム、二分木を混ぜ、軍は端に寄ったもの、一様、要求と供給を同じにしたもの
(答え 0)、所々に固めたものを混ぜる。
seed が 1000 以上なら、部分木と外の間を流れる軍の量ごとの DP で解ける小さい入力を出す
(crosscheck 用)。
"""

import random
import sys

MAX_N = 250000
MAX_C = 10**6
MAX_ARMIES = 10**6

Case = tuple[list[tuple[int, int, int]], list[int], list[int]]

SAMPLES: list[Case] = [
    (
        [(1, 2, 5), (3, 1, 5)],
        [2, 5, 1],
        [1, 0, 3],
    ),
    (
        [(1, 2, 2), (1, 3, 5), (1, 4, 1), (2, 5, 5), (2, 6, 1)],
        [0, 1, 2, 2, 0, 0],
        [0, 0, 1, 1, 1, 1],
    ),
]
# 角のケース。n = 1、動かさない、1 本の辺で渡す。
FIXED: list[Case] = [
    ([], [0], [0]),
    ([], [5], [3]),
    ([(1, 2, 1)], [1, 0], [0, 1]),
    ([(1, 2, MAX_C)], [1, 0], [0, 1]),
    ([(1, 2, 1)], [3, 3], [3, 3]),
    ([(1, 2, 1), (2, 3, 1)], [0, 0, 4], [2, 0, 0]),
    ([(1, 2, 1), (1, 3, 1), (1, 4, 1)], [9, 0, 0, 0], [0, 3, 3, 3]),
]
# (木の作り方, x の作り方, y の作り方, n, c の作り方)。角のケースのあとに並べる。
PLANS = [
    ("broom", "spread", "spread", MAX_N, "uniform"),
    ("star", "one", "leaves", MAX_N, "uniform"),
    ("random", "spread", "spread", MAX_N, "uniform"),
    ("binary", "spread", "spread", MAX_N, "uniform"),
    ("path", "same", "same", 20000, "uniform"),
    ("star", "spread", "spread", MAX_N, "max"),
    ("path", "one", "one", 20000, "uniform"),
    ("path", "spread", "spread", 2000, "uniform"),
]
COUNT = len(SAMPLES) + len(FIXED) + len(PLANS)


def make_tree(rng: random.Random, how: str, n: int) -> list[tuple[int, int, int]]:
    if how == "path":
        return [(i, i + 1, 0) for i in range(1, n)]
    if how == "star":
        return [(1, i + 1, 0) for i in range(1, n)]
    if how == "binary":
        return [(i // 2, i, 0) for i in range(2, n + 1)]
    if how == "broom":
        # 深さ 20000 の道の先に、残りを星でぶら下げる。提出の再帰の深さを抑えるため。
        depth = min(n, 20000)
        edges = [(i, i + 1, 0) for i in range(1, depth)]
        edges.extend((depth, i, 0) for i in range(depth + 1, n + 1))
        return edges
    assert how == "random"
    return [(rng.randint(1, i - 1), i, 0) for i in range(2, n + 1)]


def make_case(rng: random.Random, how_tree: str, how_x: str, how_y: str, n: int, how_c: str) -> Case:
    edges = make_tree(rng, how_tree, n)
    if how_c == "uniform":
        edges = [(u, v, rng.randint(1, MAX_C)) for u, v, _ in edges]
    else:
        edges = [(u, v, MAX_C) for u, v, _ in edges]
    total = rng.randint(max(1, n // 2), MAX_ARMIES)
    if how_x == "same":
        # 全体で total 個を一様に配る。
        x = [total // n] * n
        for _ in range(total - sum(x)):
            x[rng.randrange(n)] += 1
        y = list(x)
        return edges, x, y
    if how_x == "one":
        x = [0] * n
        x[rng.randrange(n)] = total
    elif how_x == "spread":
        x = [0] * n
        for _ in range(total):
            x[rng.randrange(n)] += 1
    else:
        raise AssertionError(how_x)
    if how_y == "leaves":
        children = {v for _, v, _ in edges}
        leaves = [i for i in range(n) if i + 1 not in children]
        if not leaves:
            leaves = [n - 1]
        y = [0] * n
        for _ in range(total // 2):
            y[rng.choice(leaves)] += 1
        return edges, x, y
    if how_y == "same":
        y = list(x)
        return edges, x, y
    if how_y == "one":
        y = [0] * n
        y[rng.randrange(n)] = total // 2
        return edges, x, y
    assert how_y == "spread"
    want = total // 2
    y = [0] * n
    for _ in range(want):
        y[rng.randrange(n)] += 1
    return edges, x, y


def small_case(rng: random.Random) -> Case:
    """部分木と外の間を流れる量ごとの DP で解ける大きさ。n <= 15、軍の合計は 40 まで。"""
    n = rng.randint(1, 15)
    how = rng.choice(["path", "star", "binary", "random"])
    edges = make_tree(rng, how, n)
    edges = [(u, v, rng.randint(1, 10)) for u, v, _ in edges]
    total = rng.randint(0, 40)
    x = [0] * n
    for _ in range(total):
        x[rng.randrange(n)] += 1
    if rng.random() < 0.3:
        y = list(x)
    else:
        y = [0] * n
        for _ in range(rng.randint(0, total)):
            y[rng.randrange(n)] += 1
    return edges, x, y


def case_for(seed: int, rng: random.Random) -> Case:
    if seed >= 1000:
        return small_case(rng)
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    if seed < len(SAMPLES) + len(FIXED):
        return FIXED[seed - len(SAMPLES)]
    how_tree, how_x, how_y, n, how_c = PLANS[seed - len(SAMPLES) - len(FIXED)]
    return make_case(rng, how_tree, how_x, how_y, n, how_c)


def main() -> None:
    seed = int(sys.argv[1])
    edges, x, y = case_for(seed, random.Random(seed))
    n = len(x)
    assert 1 <= n <= MAX_N and len(y) == n and len(edges) == n - 1
    assert all(1 <= c <= MAX_C for _, _, c in edges)
    assert all(v >= 0 for v in x) and all(v >= 0 for v in y)
    assert sum(x) <= MAX_ARMIES and sum(x) >= sum(y)
    out = [str(n)]
    out.extend(f"{u} {v} {c}" for u, v, c in edges)
    out.extend(f"{u} {v}" for u, v in zip(x, y))
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
