#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-HC10000 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 10^4、1 <= n <= 10^18。公式の 5 ファイルの n の上限は 10^4、10^6、10^8、10^12、10^18。
seed 0 は問題文の例。1 から 5 は公式のファイルの形、6 は 2 の冪の前後。seed 1000 以上は、愚直解が解ける小さい入力 (n <= 10^5)。
"""

import random
import sys


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        out = [rng.randint(1, 10 ** rng.randint(1, 5)) for _ in range(rng.randint(1, 20))]
    elif seed == 0:
        out = [1, 2, 3, 4, 5, 10, 100, 1000, 10**6, 10**9]
    elif 1 <= seed <= 5:
        limit = [10**4, 10**6, 10**8, 10**12, 10**18][seed - 1]
        out = [limit] + [rng.randint(1, limit) for _ in range(10**4 - 1)]
    else:
        out = [max(1, 2**k + d) for k in range(60) for d in (-2, -1, 0, 1, 2)]
    print(len(out))
    for n in out:
        print(n)


if __name__ == "__main__":
    main()
