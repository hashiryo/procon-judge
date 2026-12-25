#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""abc454-g (Mode in the Subtree) の入力を作る。N seed M F と q_2 ... q_M、d_1 ... d_M を出す。

制約: 2 <= N <= 2.5 * 10^6、1 <= seed < 2^31、2 <= M <= min(N, 10^5)、1 <= F <= N、1 <= q_i < i、1 <= d_i <= N。
seed が 0 から count - 1 までは本番のケース。例、角のケース、N = 2.5 * 10^6 で M = 10^5 の大きなケースを並べる。
大きなケースは、木の形 (乱択、道、星、二分木)、色の数 F (1、2、N、小さい数)、M の大きさ (2 と 10^5) を変える。
seed が 1000 以上なら、部分木の色の数を愚直に数える愚直解 (brute.cpp) で解ける N <= 35 の入力を出す
(pj testdata crosscheck 用)。M = N のときは p と c を全部明示し、M < N のときは擬似コードで残りを作らせる。
"""

import random
import sys

MAX_N = 25 * 10**5
MAX_M = 10**5
MAX_SEED = 2**31 - 1

# 例 1。(N, seed, M, F, q_2..q_M, d_1..d_M)。
SAMPLES = [
    (4, 454, 4, 2, [1, 2, 2], [1, 2, 2, 3]),
]

# 角のケース。(N, seed, M, F, q, d)。
FIXED = [
    (2, 1, 2, 1, [1], [1, 1]),  # 最小、全部同じ色
    (2, MAX_SEED, 2, 2, [1], [2, 1]),  # 最小、2 色、seed の上限
    (5, 12345, 5, 5, [1, 1, 1, 1], [1, 2, 3, 4, 5]),  # 星、全部違う色
    (5, 777, 5, 1, [1, 2, 3, 4], [1, 1, 1, 1, 1]),  # 道、同じ色
    (10, 999, 10, 10, [1, 1, 2, 2, 3, 3, 4, 4, 5], [10, 9, 8, 7, 6, 5, 4, 3, 2, 1]),  # 木、色は逆順
    (10, 1, 2, 10, [1], [1, 10]),  # M < N (残りは擬似コードで作る)
    (16, 31415926, 16, 3, [1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8], [i % 3 + 1 for i in range(16)]),  # 二分木に近い形
    (16, 27182818, 16, 16, [i // 2 for i in range(2, 17)], [1 + (i * 7) % 16 for i in range(16)]),  # 二分木、M = N
]


def parent_pattern(rng: random.Random, i: int, m: int, how: str) -> int:
    if how == "random":
        return rng.randint(1, i - 1)
    if how == "chain":
        return i - 1
    if how == "star":
        return 1
    assert how == "binary"
    return i // 2


def make_case(n: int, m: int, f: int, seed: int, how: str, color_how: str, rng: random.Random):
    assert 2 <= n <= MAX_N and 2 <= m <= min(n, MAX_M) and 1 <= f <= n and 1 <= seed <= MAX_SEED
    q: list[int] = []
    for i in range(2, m + 1):
        q.append(parent_pattern(rng, i, m, how))
    d: list[int] = []
    for i in range(1, m + 1):
        if color_how == "one":
            d.append(1)
        elif color_how == "two":
            d.append(rng.randint(1, min(f, 2)))
        elif color_how == "uniform":
            d.append(rng.randint(1, f))
        else:
            assert color_how == "distinct"
            d.append((i - 1) % n + 1)
    return (n, seed, m, f, q, d)


def large_plan(seed: int, rng: random.Random):
    # (N, M, F, 木の形, 色の出し方) の組。
    plans = [
        (MAX_N, MAX_M, MAX_N, "random", "uniform"),
        (MAX_N, MAX_M, MAX_N, "chain", "uniform"),
        (MAX_N, MAX_M, MAX_N, "star", "uniform"),
        (MAX_N, MAX_M, MAX_N, "binary", "uniform"),
        (MAX_N, MAX_M, 1, "random", "one"),
        (MAX_N, MAX_M, 2, "random", "two"),
        (MAX_N, MAX_M, 100, "chain", "uniform"),
        (MAX_N, 2, MAX_N, "random", "uniform"),
        (MAX_N, MAX_M, MAX_N, "chain", "one"),
    ]
    n, m, f, how, color_how = plans[seed % len(plans)]
    return make_case(n, m, f, rng.randint(1, MAX_SEED), how, color_how, rng)


def small_case(seed: int, rng: random.Random):
    n = rng.randint(2, 35)
    if rng.random() < 0.5:
        m = n
    else:
        m = rng.randint(2, min(n, MAX_M))
    f = rng.choice((1, 2, n, rng.randint(1, n)))
    how = rng.choice(("random", "chain", "star", "binary"))
    color_how = rng.choice(("one", "two", "uniform", "distinct"))
    return make_case(n, m, f, rng.randint(1, MAX_SEED), how, color_how, rng)


def emit(case) -> None:
    n, seed, m, f, q, d = case
    assert 2 <= n <= MAX_N and 1 <= seed <= MAX_SEED and 2 <= m <= min(n, MAX_M) and 1 <= f <= n
    assert len(q) == m - 1 and len(d) == m
    assert all(1 <= q[i] < i + 2 for i in range(m - 1))
    assert all(1 <= x <= n for x in d)
    out = [f"{n} {seed} {m} {f}", " ".join(map(str, q)), " ".join(map(str, d))]
    sys.stdout.write("\n".join(out) + "\n")


def main() -> None:
    seed = int(sys.argv[1])
    if seed >= 1000:
        emit(small_case(seed, random.Random(seed)))
        return
    if seed < len(SAMPLES):
        emit(SAMPLES[seed])
        return
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        emit(FIXED[seed])
        return
    emit(large_plan(seed - len(FIXED), random.Random(seed)))


if __name__ == "__main__":
    main()
