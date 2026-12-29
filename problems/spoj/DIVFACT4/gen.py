#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-DIVFACT4 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 10^4、0 <= N <= 10^11、1 <= M <= 10^12。公式の 5 ファイルは T <= 10^4 で N <= 10^4、T <= 5 で N <= 10^8, 10^9, 10^10, 10^11。
seed 0 は問題文の例。1 から 9 は、N = 0, 1、M = 1、公式の上限の形、平方数の前後、素数と合成数の大きい M。
seed 1000 以上は、愚直解が解ける小さい入力 (N <= 3000、T <= 5)。
"""

import random
import sys

MAX_M = 10**12


def cases_of(seed, rng):
    def any_m():
        return rng.choice([rng.randint(1, MAX_M), MAX_M, 999999999989, 2**39, 1])

    if seed == 0:
        return [(10, 989), (10000, 999989), (10**10, 999999999989)]
    if seed == 1:
        return [(n, m) for n in (0, 1, 2) for m in (1, 2, MAX_M)]
    if seed == 2:
        return [(rng.randint(0, 10**4), rng.randint(1, MAX_M)) for _ in range(10**4)]
    if 3 <= seed <= 6:
        limit = 10 ** (seed + 5)
        return [(limit, any_m())] + [(rng.randint(1, limit), any_m()) for _ in range(4)]
    if seed == 7:
        k = rng.randint(3 * 10**5, 316227)
        return [(k * k - 1, any_m()), (k * k, any_m()), (k * k + 1, any_m()), (316227**2, MAX_M), (10**11, MAX_M)]
    if seed == 8:
        return [(10**11, 999999999989)]
    return [(10**11 - rng.randint(0, 10**6), m) for m in (MAX_M, 2**39, 3**25, 1, 999999999989)]


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        out = [(rng.randint(0, 3000), rng.choice([rng.randint(1, 50), rng.randint(1, MAX_M)])) for _ in range(rng.randint(1, 5))]
    else:
        out = cases_of(seed, rng)
    print(len(out))
    for n, m in out:
        print(n, m)


if __name__ == "__main__":
    main()
