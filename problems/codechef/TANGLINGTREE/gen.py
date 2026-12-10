"""codechef-TANGLINGTREE (Tangling Tree) の入力を作る。T と、各ケースの N、W、N-1 本の辺を出す。

木の頂点 i に重み W_i があり、辺 j には制限 R_j がある。A_u + A_v <= R_j を満たす
非負整数の列 A のうち、sum A_i W_i の最大値を出す。1 <= T <= 10^5、3 <= N <= 10^5、
W_i, R_j <= 10^9、N の和 <= 10^5、N × max W × max R <= 10^18。

提出の PiecewiseLinearConvex は頂点の値と傾きを int で持つので、答えが int に収まる範囲
(根から葉までの R の和と W の和が 2^31 未満) のケースにする。
seed が 0 から count - 1 までは本番のケース。例の 3 つ、角のケース、N = 10^5 のケース。
木は、道、星、ランダム、二分木を混ぜ、R は 1、小さい値、大きい値、W は一様、同じ、
片端だけ大きいものを混ぜる。
seed が 1000 以上なら、頂点の値を全部試す木の DP で解ける小さい入力を出す (crosscheck 用)。
"""

import random
import sys

MAX_N = 10**5
MAX_T = 10**5
MAX_V = 10**9
# 根から葉までの R の和と W の和を、int に収めるための上限。
SUM_LIMIT = 2 * 10**9

Case = tuple[list[int], list[tuple[int, int, int]]]  # W, (u, v, R) 1-indexed

SAMPLES: list[Case] = [
    (
        [6, 9, 4],
        [(1, 2, 2), (2, 3, 1)],
    ),
    (
        [1, 2, 2, 6, 100, 100],
        [(1, 2, 9), (2, 3, 17), (2, 4, 3), (3, 5, 1), (3, 6, 4)],
    ),
    (
        [120734269, 1000000000, 1],
        [(1, 2, 300000000), (2, 3, 300000000)],
    ),
]
# 角のケース。N = 3 の道、星、W が同じ、R = 1。
FIXED: list[Case] = [
    ([1, 1, 1], [(1, 2, 1), (2, 3, 1)]),
    ([10**9, 5 * 10**8, 5 * 10**8], [(1, 2, 1), (2, 3, 1)]),
    ([1, 1, 1], [(1, 2, 10**9), (1, 3, 10**9)]),
    ([5, 1, 5], [(1, 2, 4), (1, 3, 6)]),
    ([1, 2, 3, 4], [(1, 2, 1), (2, 3, 1), (3, 4, 1)]),
    ([4, 3, 2, 1], [(1, 2, 1), (1, 3, 1), (1, 4, 1)]),
]
# (木の作り方, R の作り方, W の作り方, N)。角のケースのあとに並べる。
PLANS = [
    ("path", "small", "uniform", MAX_N),
    ("star", "wide", "uniform", MAX_N),
    ("random", "small", "uniform", MAX_N),
    ("binary", "small", "uniform", MAX_N),
    ("path", "small", "same", MAX_N),
    ("star", "wide", "same", MAX_N),
    ("random", "small", "spike", MAX_N),
    ("path", "small", "uniform", 1000),
]
COUNT = len(SAMPLES) + len(FIXED) + len(PLANS)


def make_tree(rng: random.Random, how: str, n: int) -> list[tuple[int, int]]:
    if how == "path":
        return [(i, i + 1) for i in range(1, n)]
    if how == "star":
        return [(1, i + 1) for i in range(1, n)]
    if how == "binary":
        return [(i // 2, i) for i in range(2, n + 1)]
    assert how == "random"
    return [(rng.randint(1, i - 1), i) for i in range(2, n + 1)]


def make_case(rng: random.Random, how_tree: str, how_r: str, how_w: str, n: int) -> Case:
    edges = make_tree(rng, how_tree, n)
    if how_r == "small":
        r = [rng.randint(1, 10000) for _ in edges]
    else:
        assert how_r == "wide"
        r = [rng.randint(1, 10**9) for _ in edges]
    # W の和と、根から葉までの R の和を int に収める。N × max W × max R <= 10^18 も守る。
    wcap = min(SUM_LIMIT // n, 10**18 // (n * max(1, max(r))))
    wcap = max(1, wcap)
    if how_w == "uniform":
        w = [rng.randint(1, wcap) for _ in range(n)]
    elif how_w == "same":
        w = [wcap] * n
    else:
        assert how_w == "spike"
        w = [1] * n
        w[rng.randrange(n)] = wcap
    return w, [(u, v, x) for (u, v), x in zip(edges, r)]


def small_case(rng: random.Random) -> Case:
    """頂点の値を 0 から max R まで試す木の DP で解ける大きさ。N は 10 まで。"""
    n = rng.randint(3, 10)
    how = rng.choice(["path", "star", "binary", "random"])
    edges = make_tree(rng, how, n)
    rmax = rng.choice([1, 2, 5, 10])
    r = [rng.randint(1, rmax) for _ in edges]
    w = [rng.randint(1, 10) for _ in range(n)]
    r = [x for x in r]
    perm = list(range(1, n + 1))
    rng.shuffle(perm)
    # 頂点の番号を混ぜて、入力の形 (親が小さいとは限らない) を確かめる。
    edges = [(perm[u - 1], perm[v - 1]) for u, v in edges]
    return w, [(u, v, x) for (u, v), x in zip(edges, r)]


def case_for(seed: int, rng: random.Random) -> list[Case]:
    if seed >= 1000:
        return [small_case(rng)]
    if seed < len(SAMPLES):
        return [SAMPLES[seed]]
    if seed < len(SAMPLES) + len(FIXED):
        return [FIXED[seed - len(SAMPLES)]]
    how_tree, how_r, how_w, n = PLANS[seed - len(SAMPLES) - len(FIXED)]
    return [make_case(rng, how_tree, how_r, how_w, n)]


def main() -> None:
    seed = int(sys.argv[1])
    cases = case_for(seed, random.Random(seed))
    assert 1 <= len(cases) <= MAX_T
    total_n = sum(len(w) for w, _ in cases)
    assert total_n <= MAX_N
    for w, edges in cases:
        n = len(w)
        assert 3 <= n <= MAX_N and len(edges) == n - 1
        assert all(1 <= x <= MAX_V for x in w)
        for u, v, x in edges:
            assert 1 <= u <= n and 1 <= v <= n and u != v
            assert 1 <= x <= MAX_V
    out = [str(len(cases))]
    for w, edges in cases:
        out.append(str(len(w)))
        out.append(" ".join(map(str, w)))
        out.extend(f"{u} {v} {x}" for u, v, x in edges)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
