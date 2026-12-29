#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-GRIDSUM3 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 10^4、2 <= k <= 5、0 <= a <= b <= 5 * 10^8、0 <= n <= 2 * 10^9。行は k a b n の順。
seed 0 は問題文の例。1 から 3 は、制約いっぱいの形と区間の境の前後。seed 1000 以上は、愚直解が解ける小さい入力 (R <= 2)。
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
        return [(2, 1, 2, 4), (3, 1, 2, 5), (4, 1, 3, 6), (5, 1, 3, 8)]
    if seed == 1:
        return [(rng.randint(2, 5), *query(rng, 5 * 10**8, 5 * 10**8, 2 * 10**9)) for _ in range(10**4)]
    if seed == 2:
        return [(5, 0, 5 * 10**8, rng.randint(0, 2 * 10**9)) for _ in range(10**4)]
    return [(k, 0, r, min(2 * 10**9, max(0, r * c + d))) for k in (2, 3, 4, 5) for r in (1, 2, 5 * 10**8) for c in range(5) for d in (-1, 0, 1)]


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        out = [(rng.randint(2, 5), *query(rng, 10, rng.randint(0, 2), 40)) for _ in range(rng.randint(1, 5))]
    else:
        out = cases_of(seed, rng)
    print(len(out))
    for q in out:
        print(*q)


if __name__ == "__main__":
    main()
