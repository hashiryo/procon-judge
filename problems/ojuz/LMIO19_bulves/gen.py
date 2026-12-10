"""ojuz-LMIO19_bulves (Potatoes and fertilizers) の入力を作る。N と、N 行の a_i b_i を出す。

一直線に並んだ N 個の区画 i に肥料 a_i とジャガイモ b_i がある。1 単位の肥料を i から j へ
運ぶと |i - j| かかる。すべてのジャガイモに肥料をやる最小費用を出す。肥料は余ってよい。
1 <= N <= 5*10^5、0 <= a_i, b_i <= 10^6、a の和 >= b の和。

seed が 0 から count - 1 までは本番のケース。例の 2 つ、角のケース、N = 5*10^5 のケース。
a と b は、一様 (b の和は a の和以下に直す)、a = b (答え 0)、左に肥料・右にジャガイモ、
右に肥料・左にジャガイモ、全部 0 と 1、所々に大きな値、端だけ大きな値を混ぜる。
seed が 1000 以上なら、持ち越す量ごとの DP で解ける小さい入力を出す (crosscheck 用)。
"""

import random
import sys

MAX_N = 5 * 10**5
MAX_V = 10**6

Case = tuple[list[int], list[int]]

SAMPLES: list[Case] = [
    ([1, 0, 2, 0, 0, 0], [2, 0, 0, 0, 0, 1]),
    ([2, 2, 2, 0, 2, 2, 2], [0, 0, 0, 5, 0, 0, 0]),
]
# 角のケース。N = 1、a = b、端だけ、全部 0。
FIXED: list[Case] = [
    ([0], [0]),
    ([1], [1]),
    ([MAX_V], [MAX_V]),
    ([0, 0, 1], [1, 0, 0]),
    ([1, 0, 0], [0, 0, 1]),
    ([0, 0, 0], [0, 0, 0]),
    ([1, 1, 1, 1], [1, 1, 1, 1]),
    ([0, MAX_V, 0, 0], [0, 0, 0, MAX_V]),
]
# (a の作り方, b の作り方, N)。角のケースのあとに並べる。
PLANS = [
    ("uniform", "uniform_le", MAX_N),
    ("same", "same", MAX_N),
    ("left", "right", MAX_N),
    ("right", "left", MAX_N),
    ("sparse", "sparse", MAX_N),
    ("spikes", "small", MAX_N),
    ("ends", "ends", MAX_N),
    ("uniform", "uniform_le", 2000),
]
COUNT = len(SAMPLES) + len(FIXED) + len(PLANS)


def make_case(rng: random.Random, how_a: str, how_b: str, n: int) -> Case:
    if how_a == "uniform":
        a = [rng.randint(0, MAX_V) for _ in range(n)]
    elif how_a == "same":
        a = [rng.randint(0, MAX_V) for _ in range(n)]
    elif how_a == "left":
        a = [rng.randint(0, MAX_V) if i < n // 2 else 0 for i in range(n)]
    elif how_a == "right":
        a = [0 if i < n // 2 else rng.randint(0, MAX_V) for i in range(n)]
    elif how_a == "sparse":
        a = [0] * n
        for _ in range(max(1, n // 10)):
            a[rng.randrange(n)] = rng.randint(1, MAX_V)
    elif how_a == "spikes":
        a = [0] * n
        for _ in range(max(1, n // 100)):
            a[rng.randrange(n)] = MAX_V
    else:
        assert how_a == "ends"
        a = [rng.randint(0, MAX_V) if i < n // 4 or i >= 3 * n // 4 else 0 for i in range(n)]
    if how_b == "uniform_le":
        # b の和が a の和を超えないよう、大きい所から 1 ずつ下げる。
        b = [rng.randint(0, MAX_V) for _ in range(n)]
    elif how_b == "same":
        b = list(a)
    elif how_b == "right":
        b = [rng.randint(0, MAX_V) if i >= n // 2 else 0 for i in range(n)]
    elif how_b == "left":
        b = [rng.randint(0, MAX_V) if i < n // 2 else 0 for i in range(n)]
    elif how_b == "sparse":
        b = [0] * n
        for _ in range(max(1, n // 10)):
            b[rng.randrange(n)] = rng.randint(1, MAX_V)
    elif how_b == "small":
        b = [rng.randint(0, 3) for _ in range(n)]
    else:
        assert how_b == "ends"
        b = [rng.randint(0, MAX_V) if n // 4 <= i < 3 * n // 4 else 0 for i in range(n)]
    sum_a, sum_b = sum(a), sum(b)
    if sum_b > sum_a:
        # 全体を同じ比で縮めて、b の和を a の和以下にする。
        b = [x * sum_a // sum_b for x in b]
    return a, b


def small_case(rng: random.Random) -> Case:
    """持ち越す量ごとの DP が解ける大きさ。N は 30 まで、a の和は 300 まで。"""
    n = rng.randint(1, 30)
    limit = rng.choice([2, 5, 15, 30])
    a = [rng.randint(0, limit) for _ in range(n)]
    how_b = rng.choice(["uniform_le", "same", "sparse", "small"])
    if how_b == "uniform_le":
        b = [rng.randint(0, limit) for _ in range(n)]
    elif how_b == "same":
        b = list(a)
    elif how_b == "sparse":
        b = [0] * n
        for _ in range(max(1, n // 5)):
            b[rng.randrange(n)] = rng.randint(1, limit)
    else:
        b = [rng.randint(0, 2) for _ in range(n)]
    sum_a, sum_b = sum(a), sum(b)
    if sum_b > sum_a:
        b = [x * sum_a // sum_b for x in b]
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
    assert all(0 <= x <= MAX_V for x in a) and all(0 <= x <= MAX_V for x in b)
    assert sum(a) >= sum(b)
    out = [str(n)] + [f"{x} {y}" for x, y in zip(a, b)]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
