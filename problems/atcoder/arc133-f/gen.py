#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""arc133-f (Random Transition) の入力を作る。N K と、和が 10^9 の N+1 個の非負整数 A_0 ... A_N を出す。

seed が 0 から count - 1 までは本番のケース。例の 3 つ、N = 1 の角のケース、N = 10^5 のランダムを並べる。
seed が 1000 以上なら、K 回の遷移を 1 回ずつ掛ける愚直解 (brute.cpp) で解ける小さい N と K の入力を出す (pj testdata crosscheck 用)。
"""
import random
import sys

MAX_N = 100000
MAX_K = 10**9
TOTAL = 10**9

# 例。(N, K, A)。
SAMPLES = [
    (2, 1, [0, 1000000000, 0]),
    (4, 2, [200000000] * 5),
    (
        10,
        100,
        [
            21265166,
            263511538,
            35931763,
            26849698,
            108140810,
            134702248,
            36774526,
            147099145,
            58335759,
            4118743,
            163270604,
        ],
    ),
]

# 角のケース。(N, K, A または A の作り方)。
FIXED = [
    (1, 1, [TOTAL, 0]),
    (1, MAX_K, [0, TOTAL]),
    (1, MAX_K, [1, TOTAL - 1]),
    (1, 2, [500000000, 500000000]),
    (2, MAX_K, [TOTAL, 0, 0]),
    (2, MAX_K, [0, 0, TOTAL]),
    (2, MAX_K, [333333333, 333333333, 333333334]),
    (3, 1, [0, 0, 0, TOTAL]),
    (MAX_N, 1, "uniform"),
    (MAX_N, MAX_K, "uniform"),
    (MAX_N, MAX_K, "one_at_0"),
    (MAX_N, MAX_K, "one_at_end"),
    (MAX_N, 1, "one_at_mid"),
    (MAX_N, 999999999, "one_at_mid"),
]

# 本番のランダム。(N, K または None (乱数), A の作り方)。
PLANS = [
    (MAX_N, MAX_K, "random"),
    (MAX_N, 1, "random"),
    (MAX_N, None, "random"),
    (MAX_N, 999999999, "two_spots"),
    (MAX_N, MAX_K, "random_skewed"),
]


def build_a(rng: random.Random, n: int, how: str) -> list[int]:
    m = n + 1
    if how == "uniform":
        base = TOTAL // m
        a = [base] * m
        a[0] += TOTAL - base * m
        return a
    if how == "one_at_0":
        return [TOTAL] + [0] * n
    if how == "one_at_end":
        return [0] * n + [TOTAL]
    if how == "one_at_mid":
        a = [0] * m
        a[n // 2] = TOTAL
        return a
    if how == "two_spots":
        a = [0] * m
        i, j = rng.sample(range(m), 2)
        first = rng.randint(0, TOTAL)
        a[i] = first
        a[j] = TOTAL - first
        return a
    if how == "random":
        weights = [rng.randint(0, 1000) for _ in range(m)]
    elif how == "random_skewed":
        weights = [rng.randint(0, 10) if rng.random() < 0.7 else rng.randint(1, 10**6) for _ in range(m)]
    else:
        raise AssertionError(how)
    total = sum(weights)
    if total == 0:
        weights[rng.randrange(m)] = 1
        total = 1
    a = [w * TOTAL // total for w in weights]
    a[rng.randrange(m)] += TOTAL - sum(a)
    return a


def emit(n: int, k: int, a: list[int]) -> None:
    assert 1 <= n <= MAX_N and 1 <= k <= MAX_K and len(a) == n + 1
    assert sum(a) == TOTAL and all(x >= 0 for x in a)
    print(f"{n} {k}")
    print(" ".join(map(str, a)))


def main() -> None:
    seed = int(sys.argv[1])
    if seed >= 1000:
        rng = random.Random(seed)
        n = rng.randint(1, 12)
        k = rng.randint(1, 40)
        cuts = sorted(rng.randint(0, TOTAL) for _ in range(n))
        a = [cuts[0]] + [cuts[i + 1] - cuts[i] for i in range(n - 1)] + [TOTAL - cuts[-1]]
        if rng.random() < 0.3:
            idx = rng.randrange(n + 1)
            a = [0] * (n + 1)
            a[idx] = TOTAL
        emit(n, k, a)
        return
    if seed < len(SAMPLES):
        n, k, a = SAMPLES[seed]
        emit(n, k, a)
        return
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        n, k, a = FIXED[seed]
        emit(n, k, build_a(random.Random(seed), n, a) if isinstance(a, str) else a)
        return
    n, k, how = PLANS[seed - len(FIXED)]
    rng = random.Random(seed)
    emit(n, k if k is not None else rng.randint(2, MAX_K), build_a(rng, n, how))


if __name__ == "__main__":
    main()
