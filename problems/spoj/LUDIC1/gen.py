#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-LUDIC1 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 1000、1 <= N <= 10^9。seed 0 は問題文の例。1 は小さい N、2 は一様な N、3 は最大の近く。
seed 1000 以上は、愚直解が解ける小さい入力 (N <= 2 * 10^4)。
"""

import random
import sys


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        out = [rng.randint(1, rng.choice([100, 2 * 10**4])) for _ in range(rng.randint(1, 20))]
    elif seed == 0:
        out = [1, 2, 3, 4, 5, 10, 100, 1000, 1000000, 1000000000]
    elif seed == 1:
        out = [rng.randint(1, 10**5) for _ in range(1000)]
    elif seed == 2:
        out = [rng.randint(1, 10**9) for _ in range(1000)]
    else:
        out = [10**9 - i for i in range(1000)]
    print(len(out))
    for n in out:
        print(n)


if __name__ == "__main__":
    main()
