"""atcoder-kupc2016-h (WAAAAAAAAAAAAALL) の入力を作る。N と、N 個の A、N 個の B を出す。

一直線に並んだ N 個の位置 i に A_i 個の補強材があり、B_i 個以上にする。1 個を i から j へ
移すと |i - j| かかる。合計コストの最小値を出す。1 <= N <= 10^5、A_i, B_i >= 1、
A の和 <= 10^12、B の和 <= A の和。

seed が 0 から count - 1 までは本番のケース。例の 5 つ、角のケース、N = 10^5 のケース。
A と B は、一様、全部同じ (答え 0)、左に余り右に不足、左右の端だけ大きい、交互、
所々に大きな値、B を小さくしたもの (余りが多い) を混ぜる。A の和が 10^12 に届くものも入れる。
seed が 1000 以上なら、位置を持ち越す量ごとに持つ DP で解ける小さい入力を出す
(pj testdata crosscheck 用)。
"""

import random
import sys

MAX_N = 10**5
MAX_SUM = 10**12

Case = tuple[list[int], list[int]]

SAMPLES: list[Case] = [
    ([1, 5], [3, 1]),
    ([1, 2, 3, 4, 5], [3, 3, 1, 1, 1]),
    (
        [46, 3, 4, 2, 10, 2, 5, 2, 6, 7, 20, 13, 9, 49, 3, 8, 4, 3, 19, 9, 3, 5, 4, 13, 9, 5, 7],
        [10, 2, 5, 6, 2, 6, 3, 2, 2, 5, 3, 11, 13, 2, 2, 7, 7, 3, 9, 5, 13, 4, 17, 2, 2, 2, 4],
    ),
    (
        [
            3878348, 423911, 8031742, 1035156, 24256, 10344593, 19379, 3867285, 4481365,
            1475384, 1959412, 1383457, 164869, 4633165, 6674637, 9732852, 10459147, 2810788,
        ],
        [
            1236501, 770807, 4003004, 131688, 1965412, 266841, 3980782, 565060, 816313,
            192940, 541896, 250801, 217586, 3806049, 1220252, 1161079, 31168, 2008961,
        ],
    ),
    ([1, 99999999999], [1234567891, 1]),
]
# 角のケース。N = 1、全部同じ、端に寄ったもの、和が 10^12 のもの。
FIXED: list[Case] = [
    ([1], [1]),
    ([10**12], [1]),
    ([1, 1, 1], [1, 1, 1]),
    ([10**12 - 1, 1], [1, 10**12 - 1]),
    ([1, 10**12 - 1], [10**12 - 1, 1]),
    ([1, 1, 10**12 - 2], [10**12 - 2, 1, 1]),
    ([5, 5, 5, 5], [1, 1, 1, 5]),
    ([1000, 1, 1000, 1], [1, 1000, 1, 1000]),
]
# (A の作り方, B の作り方, N)。本番のケースのうち角のケースのあとに並べる。
PLANS = [
    ("uniform", "uniform_le", MAX_N),
    ("uniform", "small", MAX_N),
    ("same", "same", MAX_N),
    ("left", "right", MAX_N),
    ("right", "left", MAX_N),
    ("alternate", "alternate", MAX_N),
    ("spikes", "small", MAX_N),
    ("uniform", "uniform_le", 2000),
]
COUNT = len(SAMPLES) + len(FIXED) + len(PLANS)


def make_case(rng: random.Random, how_a: str, how_b: str, n: int) -> Case:
    big = max(1, MAX_SUM // n)
    if how_a == "uniform":
        a = [rng.randint(1, big) for _ in range(n)]
    elif how_a == "same":
        a = [big] * n
    elif how_a == "left":
        a = [big if i < n // 2 else 1 for i in range(n)]
    elif how_a == "right":
        a = [1 if i < n // 2 else big for i in range(n)]
    elif how_a == "alternate":
        a = [big if i % 2 == 0 else 1 for i in range(n)]
    else:
        assert how_a == "spikes"
        a = [1] * n
        for _ in range(max(1, n // 50)):
            a[rng.randrange(n)] = big
    if how_b == "uniform_le":
        b = [rng.randint(1, x) for x in a]
    elif how_b == "small":
        b = [rng.randint(1, 3) for _ in range(n)]
    elif how_b == "same":
        b = list(a)
    elif how_b == "right":
        b = [1 if i < n // 2 else big for i in range(n)]
    elif how_b == "left":
        b = [big if i < n // 2 else 1 for i in range(n)]
    else:
        assert how_b == "alternate"
        b = [1 if i % 2 == 0 else big for i in range(n)]
    # B の和が A の和を超えないよう、B の大きい所から 1 まで下げる。
    sum_a, sum_b = sum(a), sum(b)
    order = sorted(range(n), key=lambda i: -b[i])
    k = 0
    while sum_b > sum_a:
        i = order[k % n]
        k += 1
        if b[i] > 1:
            b[i] -= 1
            sum_b -= 1
    return a, b


def small_case(rng: random.Random) -> Case:
    """持ち越す量ごとの DP が解ける大きさ。N は 30 まで、A の和は 300 まで。"""
    n = rng.randint(1, 30)
    limit = rng.choice([2, 5, 15, 30])
    a = [rng.randint(1, limit) for _ in range(n)]
    how_b = rng.choice(["uniform_le", "small", "same", "spread"])
    if how_b == "uniform_le":
        b = [rng.randint(1, x) for x in a]
    elif how_b == "small":
        b = [rng.randint(1, 3) for _ in range(n)]
    elif how_b == "same":
        b = list(a)
    else:
        b = [rng.randint(1, limit) for _ in range(n)]
    sum_a, sum_b = sum(a), sum(b)
    while sum_b > sum_a:
        i = rng.randrange(n)
        if b[i] > 1:
            b[i] -= 1
            sum_b -= 1
    return a, b


def case_for(seed: int, rng: random.Random) -> Case:
    if seed >= 1000:
        return small_case(rng)
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    if seed < len(SAMPLES) + len(FIXED):
        return FIXED[seed - len(SAMPLES)]
    how_a, how_b, n = PLANS[seed - len(SAMPLES) - len(FIXED)]
    return make_case(rng, how_a, how_b, n)


def main() -> None:
    seed = int(sys.argv[1])
    a, b = case_for(seed, random.Random(seed))
    n = len(a)
    assert 1 <= n <= MAX_N
    assert all(x >= 1 for x in a) and all(x >= 1 for x in b)
    assert sum(a) <= MAX_SUM and sum(b) <= sum(a)
    out = [str(n), " ".join(map(str, a)), " ".join(map(str, b))]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
