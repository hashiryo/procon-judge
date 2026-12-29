#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-LUDIC2 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= N <= 10^11 (入力は N を 1 つ)。seed 0 は問題文の例 (10^11)。1 以降は小さい N と中くらいの N。
seed 1000 以上は、愚直解が解ける小さい入力 (N <= 2 * 10^4)。
"""

import random
import sys


def main():
    seed = int(sys.argv[1])
    if seed >= 1000:
        rng = random.Random(seed)
        print(rng.randint(1, rng.choice([100, 2 * 10**4])))
        return
    print([10**11, 1, 2, 10, 1000, 10**6, 20000001, 123456789, 10**9, 5 * 10**9][seed])


if __name__ == "__main__":
    main()
