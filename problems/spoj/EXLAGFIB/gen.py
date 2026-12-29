#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-EXLAGFIB の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 100、0 <= n <= 10^9、10^5 <= k <= 10^8、1 <= j < k、1 <= b, c <= 10^9。
seed 0 は問題文の例。1 から 7 は、項の数が最大の形、j = k - 1、j が k を割る形、n が k の前後、k が最大の形。
seed 1000 以上は、愚直解が解ける小さい入力 (n <= 3000、k <= 50。制約の k の下限は破るが、解き方は同じ)。
"""

import random
import sys

MAX_N = 10**9
MIN_K = 10**5
MAX_K = 10**8


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)

    def bc():
        return rng.randint(1, MAX_N), rng.randint(1, MAX_N)

    if seed >= 1000:
        out = []
        for _ in range(rng.randint(1, 10)):
            k = rng.randint(2, 50)
            out.append((rng.randint(0, 3000), rng.randint(1, k - 1), k, *bc()))
    elif seed == 0:
        out = [(10**6, 1, 10**5, 1, 1), (10**9, 1, 10**8, 1, 1)]
    elif seed == 1:
        out = [(MAX_N, 1, MIN_K, *bc()) for _ in range(100)]
    elif seed == 2:
        out = [(MAX_N - i, MIN_K - 1, MIN_K, *bc()) for i in range(100)]
    elif seed == 3:
        out = []
        for _ in range(100):
            k = rng.randint(MIN_K, MAX_K)
            out.append((rng.randint(0, MAX_N), rng.randint(1, k - 1), k, *bc()))
    elif seed == 4:
        out = [(MAX_N - rng.randint(0, 10), j, MIN_K, *bc()) for j in (2, 4, 5, 8, 10, 100, 1000, 10000, 20000, 50000) for _ in range(10)]
    elif seed == 5:
        out = []
        for _ in range(25):
            k = rng.randint(MIN_K, MAX_K)
            for n in (k - 2, k - 1, k, k + 1):
                out.append((n, rng.randint(1, k - 1), k, *bc()))
    elif seed == 6:
        out = [(MAX_N, rng.randint(1, MAX_K - 1), MAX_K, *bc()) for _ in range(100)]
    else:
        out = [(MAX_N, 1, MIN_K, 1, MAX_N) for _ in range(100)]
    print(len(out))
    for q in out:
        print(*q)


if __name__ == "__main__":
    main()
