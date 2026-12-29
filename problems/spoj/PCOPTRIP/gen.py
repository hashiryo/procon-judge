#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-PCOPTRIP の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 500、1 <= N <= 10^5、N の和は 10^5 以下。
seed 0 は問題文の例。1 から 6 は、T = 500、N 1 つの最大、N の和が最大の形。
seed 1000 以上は、愚直解が解ける小さい入力 (N <= 60)。
"""

import random
import sys

MAX_SUM = 10**5


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        out = [rng.randint(1, 60) for _ in range(rng.randint(1, 10))]
    elif seed == 0:
        out = [1, 2, 3, 10, 100]
    elif seed == 1:
        out = [MAX_SUM // 500] * 500
    elif seed == 2:
        out = [MAX_SUM]
    elif seed == 3:
        out = [MAX_SUM // 2, MAX_SUM - MAX_SUM // 2]
    elif seed == 4:
        out = [MAX_SUM - 1, 1]
    elif seed == 5:
        cuts = sorted(rng.sample(range(1, MAX_SUM), 499))
        out = [b - a for a, b in zip([0, *cuts], [*cuts, MAX_SUM])]
    else:
        out = [30030, 46189, 2310, 21461]
    print(len(out))
    for n in out:
        print(n)


if __name__ == "__main__":
    main()
