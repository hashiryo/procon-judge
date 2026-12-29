#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-APS2 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 10^4、1 <= N <= 1234567891011。公式の 6 ファイルは T と N の上限が
(10^4, 10^4)、(10^3, 10^8)、(200, 10^9)、(40, 10^10)、(7, 10^11)、(1, 1234567891011)。
seed 0 は問題文の例。1 から 6 は公式のファイルの形、7 は小さい N と素数の 2 乗の前後。
seed 1000 以上は、愚直解が解ける小さい入力 (N <= 10^5)。
"""

import random
import sys

MAX_N = 1234567891011


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        out = [rng.randint(1, 10 ** rng.randint(1, 5)) for _ in range(rng.randint(1, 20))]
    elif seed == 0:
        out = [1, 4, 100, 1000000, 1000000000000]
    elif 1 <= seed <= 6:
        t, limit = [(10**4, 10**4), (10**3, 10**8), (200, 10**9), (40, 10**10), (7, 10**11), (1, MAX_N)][seed - 1]
        out = [limit] + [rng.randint(1, limit) for _ in range(t - 1)]
    else:
        p = 1110847
        out = [1, 2, 3, 4, 5, p * p - 1, p * p, p * p + 1, MAX_N - 1]
    print(len(out))
    for n in out:
        print(n)


if __name__ == "__main__":
    main()
