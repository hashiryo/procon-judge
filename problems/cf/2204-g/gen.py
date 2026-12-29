#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""cf-2204-g (Grid Path) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= n <= 10^8、1 <= m <= 150、2 <= mod <= 10^9。
seed 0 から 13 までが本番のケース。0 から 3 は問題文の例。残りは m = 1、漸化式の道の境の前後、
法が 2^29 (指数の和が大きい)、素数、素因数の多い合成数、3^18、2 などの形。
seed 1000 以上は、愚直解 (マス目を直接たどる) が解ける小さい入力。
"""

import random
import sys

MAX_N = 10**8
MAX_M = 150
MAX_MOD = 10**9

CASES = [
    (2, 2, 100),
    (1, 5, 777),
    (5, 3, 998244353),
    (MAX_N, MAX_M, MAX_MOD),
    (1, 1, 2),
    (MAX_N, 1, MAX_MOD),
    (MAX_N, MAX_M, 2**29),
    (MAX_N, MAX_M, 999999937),
    (MAX_N, MAX_M, 223092870),
    (4 * MAX_M + 4, MAX_M, MAX_MOD),
    (4 * MAX_M + 5, MAX_M, MAX_MOD),
    (MAX_N, 149, 2),
    (MAX_N - 1, MAX_M, MAX_MOD),
    (100000, 100, 3**18),
]

# マスの数が 24 程度までになる n の上限 (m ごと)。
SMALL_N = {1: 24, 2: 14, 3: 8, 4: 6}


def main():
    seed = int(sys.argv[1])
    if seed >= 1000:
        rng = random.Random(seed)
        m = rng.randint(1, 4)
        print(rng.randint(1, SMALL_N[m]), m, rng.choice([rng.randint(2, 1000), MAX_MOD]))
        return
    print(*CASES[seed])


if __name__ == "__main__":
    main()
