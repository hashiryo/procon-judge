"""agc020-c (Median Sum) の入力を作る。N と A_1, ..., A_N を出す。

答えは、合計を S として、S / 2 以上で部分和として作れる最小の数。
seed が 0 から count - 1 までは本番のケース。問題文の例 2 つ、N = 1、全部同じ値、全部偶数、1 から 2000 まで 1 つずつ、
2 の冪、大きい値が少しだけのもの、小さい値に大きい値を 1 つ混ぜたもの (S / 2 の近くに作れない数が並ぶ)、N = 2000 のランダム。
seed が 1000 以上なら、部分和を全部並べる愚直解 (brute.cpp) で解ける N <= 12 の入力を出す。
"""

import random
import sys

MAX_N = 2000
MAX_A = 2000


def case(seed: int) -> list[int]:
    rng = random.Random(seed)
    if seed >= 1000:
        top = rng.choice([3, 10, 100, MAX_A])
        return [rng.randint(1, top) * rng.choice([1, 1, 1, 2]) if top <= 100 else rng.randint(1, top) for _ in range(rng.randint(1, 12))]
    fixed = [
        [1, 2, 1],
        [58],
        [1],
        [MAX_A] * MAX_N,
        [MAX_A - 1] * (MAX_N - 1),
        [2 * rng.randint(1, MAX_A // 2) for _ in range(MAX_N)],
        rng.sample(range(1, MAX_A + 1), MAX_N),
        [2**i for i in range(11)],
        [rng.randint(1500, MAX_A) for _ in range(7)],
        [1] * 100 + [MAX_A],
        [rng.randint(1, 3) for _ in range(300)] + [MAX_A] * 3,
        [6 * rng.randint(1, 333) for _ in range(MAX_N - 2)] + [2, 3],
        [rng.randint(1990, MAX_A) for _ in range(20)],
        [rng.randint(1, 10) for _ in range(MAX_N)],
    ]
    if seed < len(fixed):
        return fixed[seed]
    return [rng.randint(1, MAX_A) for _ in range(MAX_N)]


def main() -> None:
    a = case(int(sys.argv[1]))
    assert 1 <= len(a) <= MAX_N and all(1 <= x <= MAX_A for x in a)
    print(len(a))
    print(*a)


main()
