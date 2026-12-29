#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-PAIRDIV2 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 100、1 <= N, a, b <= 10^18、N の素因数は 10^5 以下。
seed 0 は問題文の例。1 から 7 は、約数の多い N、素数の冪、N = 1、a や b が小さい形、大きい素数の積。
seed 1000 以上は、愚直解が解ける小さい入力 (N <= 2000、a, b <= 200)。
"""

import random
import sys

MAX = 10**18
HCN = 897612484786617600
PRIMES = [p for p in range(2, 100000) if all(p % q for q in range(2, int(p**0.5) + 1))]


def smooth(rng, limit, pool):
    n = 1
    while True:
        p = rng.choice(pool)
        if n * p > limit:
            return n
        n *= p


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        out = [(rng.randint(1, 2000), rng.randint(1, 200), rng.randint(1, 200)) for _ in range(rng.randint(1, 5))]
    elif seed == 0:
        out = [(1, 1, 1), (2, 2, 2), (10, 10, 10), (100, 100, 100), (1, 10000, 100000)]
    elif seed == 1:
        out = [(rng.randint(1, 10**5), rng.randint(1, MAX), rng.randint(1, MAX)) for _ in range(100)]
    elif seed == 2:
        out = [(HCN, MAX - i, MAX - 2 * i) for i in range(100)]
    elif seed == 3:
        out = [(n, rng.randint(1, MAX), rng.randint(1, MAX)) for n in (614889782588491410, 2**59, 3**37, 99991**3, 1) for _ in range(5)]
    elif seed == 4:
        out = [(smooth(rng, MAX, PRIMES[:30]), rng.randint(1, MAX), rng.randint(1, MAX)) for _ in range(100)]
    elif seed == 5:
        out = [(smooth(rng, MAX, PRIMES[-500:]), rng.randint(1, MAX), rng.randint(1, MAX)) for _ in range(100)]
    elif seed == 6:
        out = [(smooth(rng, MAX, PRIMES), rng.choice([1, 2, rng.randint(1, 1000), MAX]), rng.choice([1, 2, rng.randint(1, 1000), MAX])) for _ in range(100)]
    else:
        out = [(HCN, rng.randint(MAX // 2, MAX), rng.randint(MAX // 2, MAX)) for _ in range(100)]
    print(len(out))
    for n, a, b in out:
        print(n, a, b)


if __name__ == "__main__":
    main()
