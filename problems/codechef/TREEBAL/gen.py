"""codechef-TREEBAL (Tree Balancing) の入力を作る。T と、各ケースの木の辺を出す。

頂点 1 を根とする木で、辺 i の費用を C_i から X_i へ変えると D_i |X_i - C_i| かかる。
根からすべての葉への費用の和を等しくする最小費用と、変えたあとの辺の費用を出す
(答えの辺の費用は 1 つに決まらない)。1 <= T, N <= 2*10^5、N の和 <= 2*10^5、C_i, D_i <= 10^6。

seed が 0 から count - 1 までは本番のケース。例の 1 つ、角のケース、N = 2*10^5 のケース。
木は、道、星、ランダム、二分木を混ぜ、C と D は一様、同じ、D = 1、C だけ大きい、
D だけ大きいものを混ぜる。
seed が 1000 以上なら、根からの距離を全部試す木の DP で確かめられる小さい入力を出す
(比較は checker に両方の出力を通して行う)。
"""

import random
import sys

MAX_N = 2 * 10**5
MAX_V = 10**6

Case = list[tuple[int, int, int, int]]  # (u, v, C, D)

SAMPLES: list[Case] = [
    [(1, 2, 5, 4), (1, 3, 15, 15), (2, 4, 3, 2), (2, 5, 5, 1)],
]
# 角のケース。N = 1、N = 2、道、星、D = 1、C = 1。
FIXED: list[Case] = [
    [],
    [(1, 2, 7, 3)],
    [(1, 2, 1, 1), (2, 3, 1, 1)],
    [(1, 2, 1, 1), (1, 3, 100, 2), (1, 4, 50, 3)],
    [(1, 2, MAX_V, 1), (1, 3, MAX_V, 1)],
    [(1, 2, 1, MAX_V), (1, 3, MAX_V, MAX_V)],
]
# (木の作り方, C の作り方, D の作り方, N)。角のケースのあとに並べる。
PLANS = [
    ("broom", "uniform", "uniform", MAX_N),
    ("star", "uniform", "uniform", MAX_N),
    ("random", "uniform", "uniform", MAX_N),
    ("binary", "uniform", "uniform", MAX_N),
    ("path", "same", "one", 20000),
    ("star", "same", "uniform", MAX_N),
    ("random", "high", "low", MAX_N),
    ("binary", "low", "high", MAX_N),
    ("path", "uniform", "uniform", 1000),
]
COUNT = len(SAMPLES) + len(FIXED) + len(PLANS)


def make_tree(rng: random.Random, how: str, n: int) -> list[tuple[int, int]]:
    if how == "path":
        return [(i, i + 1) for i in range(1, n)]
    if how == "star":
        return [(1, i + 1) for i in range(1, n)]
    if how == "binary":
        return [(i // 2, i) for i in range(2, n + 1)]
    if how == "broom":
        # 深さ 20000 の道の先に、残りを星でぶら下げる。提出の再帰の深さを抑えるため。
        depth = min(n, 20000)
        edges = [(i, i + 1) for i in range(1, depth)]
        edges.extend((depth, i) for i in range(depth + 1, n + 1))
        return edges
    assert how == "random"
    return [(rng.randint(1, i - 1), i) for i in range(2, n + 1)]


def make_case(rng: random.Random, how_tree: str, how_c: str, how_d: str, n: int) -> Case:
    pairs = make_tree(rng, how_tree, n)
    c0, d0 = rng.randint(1, MAX_V), rng.randint(1, MAX_V)
    edges: Case = []
    for u, v in pairs:
        if how_c == "uniform":
            c = rng.randint(1, MAX_V)
        elif how_c == "same":
            c = c0
        elif how_c == "high":
            c = MAX_V
        else:
            assert how_c == "low"
            c = rng.randint(1, 10)
        if how_d == "uniform":
            d = rng.randint(1, MAX_V)
        elif how_d == "one":
            d = 1
        elif how_d == "high":
            d = MAX_V
        else:
            assert how_d == "low"
            d = rng.randint(1, 10)
        edges.append((u, v, c, d))
    return edges


def small_case(rng: random.Random) -> Case:
    """根からの距離を全部試す DP で確かめられる大きさ。N は 6 まで、C は 5 まで。"""
    n = rng.randint(1, 6)
    how = rng.choice(["path", "star", "binary", "random"])
    if n == 1:
        return []
    pairs = make_tree(rng, how, n)
    return [(u, v, rng.randint(1, 5), rng.randint(1, 3)) for u, v in pairs]


def case_for(seed: int, rng: random.Random) -> list[Case]:
    if seed >= 1000:
        return [small_case(rng)]
    if seed < len(SAMPLES):
        return [SAMPLES[seed]]
    if seed < len(SAMPLES) + len(FIXED):
        return [FIXED[seed - len(SAMPLES)]]
    how_tree, how_c, how_d, n = PLANS[seed - len(SAMPLES) - len(FIXED)]
    return [make_case(rng, how_tree, how_c, how_d, n)]


def main() -> None:
    seed = int(sys.argv[1])
    cases = case_for(seed, random.Random(seed))
    total_n = sum(len(e) + 1 for e in cases)
    assert 1 <= len(cases) and total_n <= MAX_N
    for edges in cases:
        n = len(edges) + 1
        assert 1 <= n <= MAX_N
        for u, v, c, d in edges:
            assert 1 <= u <= n and 1 <= v <= n and u != v
            assert 1 <= c <= MAX_V and 1 <= d <= MAX_V
    out = [str(len(cases))]
    for edges in cases:
        out.append(str(len(edges) + 1))
        out.extend(f"{u} {v} {c} {d}" for u, v, c, d in edges)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
