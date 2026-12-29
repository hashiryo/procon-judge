#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""abc227-g (Divisors of Binomial Coefficient) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= N <= 10^12、0 <= K <= min(10^6, N)。
seed 0 から 2 は問題文の例。3 から 15 は角の形と制約いっぱいの形。seed 1000 以上は、愚直解が解ける小さい入力。
"""

import random
import sys

MAX_N = 10**12
MAX_K = 10**6


def emit(n, k):
    assert 1 <= n <= MAX_N and 0 <= k <= min(MAX_K, n), (n, k)
    print(n, k)


def build(seed, rng):
    fixed = {
        0: (5, 2),
        1: (103, 3),
        2: (10**12, 10**6),
        3: (1, 0),
        4: (MAX_N, 0),
        5: (MAX_K, MAX_K),
        6: (MAX_N, 1),
        7: (MAX_N - 1, MAX_K),
        8: (2 * MAX_K, MAX_K),
        9: (999999999989, MAX_K),
        10: (999999999989, 2),
        11: (1000003 * 999983, MAX_K),
    }
    if seed in fixed:
        return fixed[seed]
    if seed >= 1000:
        n = rng.randint(1, 60)
        return n, rng.randint(0, n)
    if seed == 12:
        return MAX_N - rng.randrange(1000), MAX_K - rng.randrange(1000)
    if seed == 13:
        n = rng.randint(10**6, 10**7)
        return n, rng.randint(0, min(n, MAX_K))
    n = rng.randint(10**11, MAX_N)
    return n, rng.randint(1, MAX_K)


def main():
    seed = int(sys.argv[1])
    emit(*build(seed, random.Random(seed)))


if __name__ == "__main__":
    main()
