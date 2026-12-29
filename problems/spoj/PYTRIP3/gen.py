#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-PYTRIP3 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= N <= 1234567891011 (入力は N を 1 つ)。seed 0 から 3 は問題文の例。4 から 11 は角の大きさ。
seed 1000 以上は、愚直解が解ける小さい入力 (N <= 10^6)。
"""

import random
import sys

MAX_N = 1234567891011


def main():
    seed = int(sys.argv[1])
    if seed >= 1000:
        rng = random.Random(seed)
        print(rng.randint(1, 10 ** rng.randint(1, 6)))
        return
    print([5, 15, 10000, 10**12, 1, 25, 10**6 + 3, 10**9, 10**11, MAX_N, MAX_N - 1, 1110847**2][seed])


if __name__ == "__main__":
    main()
