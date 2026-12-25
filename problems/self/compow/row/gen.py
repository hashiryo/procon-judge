#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/compow/row の入力 (「n k」と f の係数 n 個) を作る。

seed 0 から 23 は本番のケース。一次係数の位数 q と、止まる次数 g、指数 k を変える。
  0: 例 (f = -x + x^2、k = 3、n = 4)
  1: n = 1
  2: n = 2、k = 0
  3: n = 2、k = p
  4: n = 3、a = -1
  5: n = 50、g = 1 (a = 1、beta != 0)、k = 10^9
  6: n = 50、g = 2 (a = -1、beta != 0)、k = 10^9
  7: n = 60、g = 1、f[3] = 0 で beta = 0
  8: n = 100、q = 4、g = 4、k = 12345
  9: n = 100、q = 7、g = 7、k = p
 10: n = 200、q = 16、g = 16、k = p - 1
 11: n = 200、q = 17、g = 17、k = p + 1
 12: n = 120、q = 119、g = 119、2g + 1 >= n で beta = 0 (Lift なし)
 13: n = 250、q = 119、g = 119、beta != 0 (Lift 1 回)
 14: n = 300、線形化できる形 (a = 3 の位数 p - 1)、k = 10^9
 15: n = 100、q = 2、g = 2、k = p
 16: n = 100、q = 2、g = 2、k = p - 1
 17: n = 100、q = 2、g = 2、k = p + 1
 18: n = 10^5、g = 1 (a = 1)、k = 10^9
 19: n = 10^5、g = 2 (a = -1)、k = 10^9
 20: n = 10^5、q = 65536 = 2^16 (g が n の半分ほど)、k = 10^9
 21: n = 10^5、線形化できる形 (a = 3)、k = 10^9
 22: n = 10^5、g = 2 (a = -1)、k = p
 23: n = 5000、q = 7、g = 7、k = 10^9 (Lift を何段も重ねる)
 24: n = 120、g = 1 (a = 1、f[3] = f[2]^2 で rho = 0)、k = 10^9

seed 1000 以上は、愚直解 (brute.hpp) と突き合わせる小さい入力。n は 20 以下で、位数 q と k を
p - 1 の約数と k = 0、1、2、3、p - 1、p、p + 1、10^9 以下から選ぶ。
p - 1 = 998244352 = 2^23 * 7 * 17 なので、位数は 1、2、4、8、7、14、17、119、(p - 1) などを振る。
"""

import random
import sys

P = 998244353
G = 3


def root_of_order(q: int) -> int:
    assert (P - 1) % q == 0
    return pow(G, (P - 1) // q, P)


def random_f(rng: random.Random, n: int, a: int, stop_at: int | None = None) -> list[int]:
    """f[0] = 0、f[1] = a の乱択。stop_at を渡すと、次数 2..stop_at を 0 にして stop_at + 1 を非零にする。"""
    f = [0] * n
    if n >= 2:
        f[1] = a
        for i in range(2, n):
            f[i] = rng.randrange(P)
    if stop_at is not None:
        for i in range(2, min(stop_at + 1, n)):
            f[i] = 0
        if stop_at + 1 < n:
            f[stop_at + 1] = rng.randrange(1, P)
    return f


def production(seed: int) -> tuple[int, int, list[int]]:
    rng = random.Random(seed * 1000003 + 17)
    if seed == 0:
        return 4, 3, [0, P - 1, 1, 0]
    if seed == 1:
        return 1, 5, [0]
    if seed == 2:
        return 2, 0, [0, rng.randrange(1, P)]
    if seed == 3:
        return 2, P, [0, rng.randrange(1, P)]
    if seed == 4:
        return 3, 1, [0, P - 1, rng.randrange(P)]

    table = {
        5: (50, 1, 10**9, None),
        6: (50, 2, 10**9, None),
        7: (60, 1, 12345, None),
        8: (100, 4, 12345, 4),
        9: (100, 7, P, 7),
        10: (200, 16, P - 1, 16),
        11: (200, 17, P + 1, 17),
        12: (120, 119, 987654321, 119),
        13: (250, 119, 987654321, 119),
        14: (300, P - 1, 10**9, None),
        15: (100, 2, P, 2),
        16: (100, 2, P - 1, 2),
        17: (100, 2, P + 1, 2),
        18: (100000, 1, 10**9, None),
        19: (100000, 2, 10**9, None),
        20: (100000, 65536, 10**9, None),
        21: (100000, P - 1, 10**9, None),
        22: (100000, 2, P, None),
        23: (5000, 7, 10**9, 7),
        24: (120, 1, 10**9, None),
    }
    n, q, k, stop_at = table[seed]
    a = root_of_order(q)
    f = random_f(rng, n, a, stop_at)
    if seed == 7:
        f[3] = 0  # a = 1、g = 1 のとき beta = f[3] なので beta = 0 になる
    if seed == 24:
        f[3] = f[2] * f[2] % P  # a = 1、g = 1 のとき rho = 1 - beta / c^2 = 0 になる
    return n, k, f


def small(seed: int) -> tuple[int, int, list[int]]:
    rng = random.Random(seed)
    n = rng.randint(1, 20)
    q = rng.choice([1, 2, 4, 8, 7, 14, 17, 119, P - 1])
    a = root_of_order(q)
    f = [0] * n
    if n >= 2:
        f[1] = a
        for i in range(2, n):
            f[i] = rng.randrange(P)
        if q <= n - 2 and rng.random() < 0.5:
            for i in range(2, q + 1):
                f[i] = 0
            f[q + 1] = rng.randrange(1, P)
        elif q == 1 and n >= 4 and rng.random() < 0.3:
            f[3] = 0  # beta = 0
    k = rng.choice([0, 1, 2, 3, rng.randrange(4, 100), P - 1, P, P + 1, rng.randrange(10**9 + 1)])
    return n, k, f


def main() -> None:
    seed = int(sys.argv[1])
    n, k, f = small(seed) if seed >= 1000 else production(seed)
    sys.stdout.write(f"{n} {k}\n{' '.join(map(str, f))}\n")


if __name__ == "__main__":
    main()
