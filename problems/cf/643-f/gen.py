#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""cf-643-f (Bears and Juice) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= n <= 10^9、1 <= p <= 130、1 <= q <= 2 * 10^6。
seed 0 から 13 までが本番のケース。0 から 3 は問題文の例、残りは K = min(p, n - 1) が 0、130、q が漸化式の道の境の前後などの角の形と、制約いっぱいの形。
seed 1000 以上は、愚直解が解ける小さい入力 (n と p は 40 以下、q は 300 以下)。
"""

import random
import sys

MAX_N = 10**9
MAX_P = 130
MAX_Q = 2 * 10**6

CASES = [
    (5, 1, 3),
    (1, 100, 4),
    (3, 2, 1),
    (100, 100, 100),
    (MAX_N, MAX_P, MAX_Q),
    (131, MAX_P, MAX_Q),
    (MAX_N, 1, MAX_Q),
    (1, MAX_P, MAX_Q),
    (2, MAX_P, 1),
    (2**29, MAX_P, MAX_Q),
    (MAX_N - 1, 127, MAX_Q - 1),
    (987654321, MAX_P, 262),
    (987654321, MAX_P, 263),
    (1023, 129, MAX_Q),
]


def main():
    seed = int(sys.argv[1])
    if seed >= 1000:
        rng = random.Random(seed)
        print(rng.randint(1, 40), rng.randint(1, 40), rng.randint(1, 300))
        return
    print(*CASES[seed])


if __name__ == "__main__":
    main()
