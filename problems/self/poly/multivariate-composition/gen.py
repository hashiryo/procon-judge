#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/poly/multivariate-composition の入力を作る。k m、n_1, ..., n_k、f、g を出す。

seed 0 から 15 は本番のケース。
  0: 例 (x, y の 2 未満の項で (1 + x + y)^2)
  1: 1 変数で N = 16384
  2: 256 x 256
  3: 16^4
  4: 2^16 (大きさ 2 の変数が 16 個)
  5: 40^3
  6: 4^8
  7: 2 x 2 x 16384
  8: 128 x 512
  9: 3^10
  10: 100 x 650
  11: 8 x 8192
  12: 大きさ 1 の変数を混ぜた 1 x 1024 x 1 x 64
  13: f が 5 次で、g の定数項が 0 でない 32 x 2048
  14: g が 1 次の項だけの 16^4
  15: 大きさを乱数で選び、N が 65536 以下
seed 1000 以上は、愚直解と突き合わせる小さい入力。
"""

import random
import sys

P = 998244353


def shape(seed: int, rng: random.Random) -> list[int]:
    if seed >= 1000:
        while True:
            dim = [rng.choice([1, 2, 2, 3, 4, 5, 7, 40]) for _ in range(rng.randint(1, 5))]
            n = 1
            for d in dim:
                n *= d
            if n <= 200:
                return dim
    if seed == 15:
        dim, n = [], 1
        while True:
            d = rng.choice([2, 3, 5, 9, 17, 34])
            if n * d > 65536:
                return dim
            dim.append(d)
            n *= d
    return [
        [2, 2],
        [16384],
        [256, 256],
        [16] * 4,
        [2] * 16,
        [40] * 3,
        [4] * 8,
        [2, 2, 16384],
        [128, 512],
        [3] * 10,
        [100, 650],
        [8, 8192],
        [1, 1024, 1, 64],
        [32, 2048],
        [16] * 4,
    ][seed]


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    dim = shape(seed, rng)
    n = 1
    for d in dim:
        n *= d
    g = [rng.randrange(P) for _ in range(n)]
    f = [rng.randrange(P) for _ in range(min(n, 65536))]
    if seed == 0:
        f, g = [0, 0, 1], [1, 1, 1, 0]
    if seed == 13:
        f = f[:6]
    if seed == 14:
        g = [0] * n
        step = 1
        for d in dim:
            g[step] = rng.randrange(1, P)
            step *= d
    if seed >= 1000:
        f = [rng.randrange(P) for _ in range(rng.randint(1, 40))]
        if rng.random() < 0.5:
            g[0] = 0
    print(len(dim), len(f))
    print(*dim)
    print(*f)
    print(*g)


if __name__ == "__main__":
    main()
