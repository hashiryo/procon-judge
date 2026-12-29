#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-GRIDSUM1 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 100、0 <= a <= b <= 500、0 <= n <= 2000。seed 0 は問題文の例。1 から 4 は、R = b - a が大きい形と区間の境の形。
seed 1000 以上は、愚直解が解ける小さい入力 (R <= 5)。
"""

import random
import sys


def query(rng, max_b, max_r, max_n):
    r = rng.randint(0, max_r)
    a = rng.randint(0, max_b - r)
    n = rng.choice([4 * a + rng.randint(0, 4 * r), rng.randint(0, max_n), 4 * a + r * rng.randint(0, 4), max(0, 4 * a - 1), 4 * (a + r) + 1])
    return (a, a + r, min(n, max_n))


def cases_of(seed, rng):
    if seed == 0:
        return [(1, 2, 5)]
    if seed == 1:
        return [query(rng, 500, 100, 2000) for _ in range(100)]
    if seed == 2:
        return [(0, 500, n) for n in (0, 500, 999, 1000, 2000)]
    if seed == 3:
        return [query(rng, 500, rng.choice([0, 1, 2, 3]), 2000) for _ in range(100)]
    return [query(rng, 500, 60, 2000) for _ in range(100)]


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        out = [query(rng, 20, rng.randint(0, 5), 80) for _ in range(rng.randint(1, 5))]
    else:
        out = cases_of(seed, rng)
    print(len(out))
    for q in out:
        print(*q)


if __name__ == "__main__":
    main()
