"""codechef-CZMG17 (Manufacturing Goods) の入力を作る。N と、A、B、C、N-1 個の D を出す。

工場 i は A_i 個を作る必要があり、自分で B_i 個まで C_i の費用で作れる。i 番目の工場の
注文を i+1 へ回すと 1 個あたり D_i かかる。合計費用の最小値、無理なら -1 を出す。
1 <= N <= 400、1 <= A_i, B_i <= 10^6、0 <= C_i, D_i <= 10^6。

seed が 0 から count - 1 までは本番のケース。例の 1 つ、角のケース (N = 1 の作れるときと
作れないとき、0 円、容量ちょうど、容量が足りない)、N = 400 のケース。A と B は、
一様、容量が余る、容量が足りない (-1)、右の工場だけ作れる、費用 0、D だけ高い、
C だけ高い、所々に大きな値を混ぜる。
seed が 1000 以上なら、工場の並びをそのまま流す最小費用流で確かめられる小さい入力を出す
(pj testdata crosscheck 用)。
"""

import random
import sys

MAX_N = 400
MAX_V = 10**6

Case = tuple[list[int], list[int], list[int], list[int]]  # A, B, C, D

SAMPLES: list[Case] = [
    ([2, 3, 2], [1, 2, 5], [2, 3, 1], [1, 1]),
]
# 角のケース。N = 1、容量ちょうど、容量不足、0 円。
FIXED: list[Case] = [
    ([5], [5], [7], []),
    ([5], [4], [7], []),
    ([1], [MAX_V], [0], []),
    ([3, 3], [3, 3], [5, 5], [0]),
    ([3, 3], [2, 4], [5, 1], [0]),
    ([3, 3], [2, 1], [5, 1], [0]),
    ([1, 1, 1], [1, 1, 1], [0, 0, 0], [0, 0]),
    ([1, 1, 1], [1, 1, 1], [MAX_V, MAX_V, MAX_V], [MAX_V, MAX_V]),
]
# (A の作り方, B の作り方, C の作り方, D の作り方, N)。角のケースのあとに並べる。
PLANS = [
    ("uniform", "uniform_le", "uniform", "uniform", MAX_N),
    ("uniform", "ample", "uniform", "uniform", MAX_N),
    ("uniform", "short", "uniform", "uniform", MAX_N),
    ("right", "right", "uniform", "uniform", MAX_N),
    ("uniform", "uniform_le", "zero", "uniform", MAX_N),
    ("uniform", "uniform_le", "uniform", "zero", MAX_N),
    ("uniform", "uniform_le", "uniform", "high", MAX_N),
    ("uniform", "uniform_le", "high", "uniform", MAX_N),
    ("spikes", "uniform_le", "uniform", "uniform", MAX_N),
    ("uniform", "uniform_le", "uniform", "uniform", 12),
]
COUNT = len(SAMPLES) + len(FIXED) + len(PLANS)


def make_case(rng: random.Random, how_a: str, how_b: str, how_c: str, how_d: str, n: int) -> Case:
    if how_a == "uniform":
        a = [rng.randint(1, MAX_V) for _ in range(n)]
    elif how_a == "right":
        a = [1 if i < n // 2 else MAX_V for i in range(n)]
    else:
        assert how_a == "spikes"
        a = [1] * n
        for _ in range(max(1, n // 8)):
            a[rng.randrange(n)] = rng.randint(MAX_V // 2, MAX_V)
    if how_b == "uniform_le":
        b = [rng.randint(1, min(MAX_V, x + MAX_V // 4)) for x in a]
    elif how_b == "ample":
        b = [MAX_V] * n
    elif how_b == "short":
        # 容量の和を A の和より小さくして -1 にする。
        total = sum(a)
        b = [1] * n
        left = max(0, total - 2 * n)
        for i in range(n):
            add = min(MAX_V - 1, left // (n - i))
            b[i] += add
            left -= add
    else:
        assert how_b == "right"
        b = [1 if i < n // 2 else MAX_V for i in range(n)]
    if how_c == "uniform":
        c = [rng.randint(0, MAX_V) for _ in range(n)]
    elif how_c == "zero":
        c = [0] * n
    else:
        assert how_c == "high"
        c = [MAX_V] * n
    if n == 1:
        d: list[int] = []
    elif how_d == "uniform":
        d = [rng.randint(0, MAX_V) for _ in range(n - 1)]
    elif how_d == "zero":
        d = [0] * (n - 1)
    else:
        assert how_d == "high"
        d = [MAX_V] * (n - 1)
    return a, b, c, d


def small_case(rng: random.Random) -> Case:
    """最小費用流 (愚直解) で解ける大きさ。N は 8 まで、値は 10 まで。"""
    n = rng.randint(1, 8)
    a = [rng.randint(1, 10) for _ in range(n)]
    total = sum(a)
    if rng.random() < 0.3:
        # 容量を足りなくして -1 にする。
        b = [1] * n
        left = max(0, total - n - rng.randint(1, 5))
        for i in range(n):
            add = min(9, left // (n - i))
            b[i] += add
            left -= add
    else:
        b = [rng.randint(1, 10) for _ in range(n)]
        while sum(b) < total:
            b[rng.randrange(n)] += 1
    c = [rng.randint(0, 10) for _ in range(n)]
    d = [rng.randint(0, 10) for _ in range(n - 1)]
    return a, b, c, d


def case_for(seed: int, rng: random.Random) -> Case:
    if seed >= 1000:
        return small_case(rng)
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    if seed < len(SAMPLES) + len(FIXED):
        return FIXED[seed - len(SAMPLES)]
    how_a, how_b, how_c, how_d, n = PLANS[seed - len(SAMPLES) - len(FIXED)]
    return make_case(rng, how_a, how_b, how_c, how_d, n)


def main() -> None:
    seed = int(sys.argv[1])
    a, b, c, d = case_for(seed, random.Random(seed))
    n = len(a)
    assert 1 <= n <= MAX_N
    assert all(1 <= x <= MAX_V for x in a) and all(1 <= x <= MAX_V for x in b)
    assert all(0 <= x <= MAX_V for x in c) and all(0 <= x <= MAX_V for x in d)
    assert len(c) == n and len(d) == n - 1
    out = [str(n), " ".join(map(str, a)), " ".join(map(str, b)), " ".join(map(str, c)), " ".join(map(str, d))]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
