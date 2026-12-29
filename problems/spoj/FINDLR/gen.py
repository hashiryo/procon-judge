#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-FINDLR (Find Linear Recurrence) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 4000、1 <= K <= 50、1 <= M < 2^31、2K 項は長さ K の整数係数の漸化式を満たす (法 M)。
seed 0 は問題文の例。1 から 11 は角の形と制約いっぱいの形 (M = 1、小さい M、2^30、2^31 - 1、素因数の多い M、
零因子だらけの列、全部 0 や定数や等比の列、3^19、大きい素数の 2 乗、K = 1)。
seed 1000 以上は、愚直解 (係数を全部試す) が解ける小さい入力 (K <= 3、M <= 12、T <= 5)。
"""

import random
import sys

MAX_T = 4000
MAX_K = 50
MAX_M = 2**31 - 1

SAMPLE = """6
1 16
4 8
1 10
4 8
2 64
13 21 34 55
2 27
13 21 7 1
3 1000000007
32 16 8 4 2 1
2 64
13 21 34 56"""


def sequence(rng, k, m, coeffs=None, init=None):
    c = coeffs if coeffs is not None else [rng.randrange(m) for _ in range(k)]
    a = init if init is not None else [rng.randrange(m) for _ in range(k)]
    a = [x % m for x in a]
    for n in range(k, 2 * k):
        a.append(sum(c[i] * a[n - 1 - i] for i in range(k)) % m)
    return (k, m, a)


def degenerate(rng, k, m):
    kind = rng.randrange(5)
    if kind == 0:
        return sequence(rng, k, m, init=[0] * k)
    if kind == 1:
        v = rng.randrange(m)
        return sequence(rng, k, m, coeffs=[1] + [0] * (k - 1), init=[v] * k)
    if kind == 2:
        r = rng.choice([2, 3, 6, 10, rng.randrange(m)])
        v = rng.randrange(1, 10)
        return sequence(rng, k, m, coeffs=[r % m] + [0] * (k - 1), init=[v * pow(r, i, m) for i in range(k)])
    if kind == 3:
        j = rng.randrange(1, k + 1)
        return sequence(rng, k, m, coeffs=[rng.randrange(m) for _ in range(j)] + [0] * (k - j))
    s = rng.choice([2, 3, 5]) ** rng.randint(1, 20)
    return sequence(rng, k, m, coeffs=[rng.randrange(m) * s for _ in range(k)], init=[rng.randrange(100) * s for _ in range(k)])


def cases_of(seed, rng):
    if seed == 1:
        return [sequence(rng, rng.choice([1, MAX_K]), 1) for _ in range(10)]
    if seed == 2:
        return [sequence(rng, rng.randint(1, 5), rng.randint(2, 10)) for _ in range(MAX_T)]
    if seed == 3:
        return [sequence(rng, MAX_K, 2**30) for _ in range(MAX_T)]
    if seed == 4:
        return [sequence(rng, MAX_K, MAX_M) for _ in range(MAX_T)]
    if seed == 5:
        return [sequence(rng, MAX_K, 223092870) for _ in range(MAX_T)]
    if seed == 6:
        return [sequence(rng, rng.randint(1, MAX_K), rng.randint(1, MAX_M)) for _ in range(MAX_T)]
    if seed == 7:
        out = []
        for _ in range(MAX_T // 2):
            shift = rng.randint(10, 29)
            out.append(sequence(rng, MAX_K, 2**30, coeffs=[rng.randrange(2**29) * 2 for _ in range(MAX_K)], init=[rng.randrange(2**30) >> shift << shift for _ in range(MAX_K)]))
        return out
    if seed == 8:
        return [degenerate(rng, rng.randint(1, MAX_K), rng.choice([2**30, 2**31 - 2, 6**11, rng.randint(1, MAX_M)])) for _ in range(MAX_T)]
    if seed == 9:
        return [sequence(rng, MAX_K, 3**19) for _ in range(MAX_T)]
    if seed == 10:
        return [sequence(rng, MAX_K, 46337**2) for _ in range(MAX_T)]
    return [sequence(rng, 1, rng.randint(1, MAX_M)) for _ in range(MAX_T)]


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed == 0:
        print(SAMPLE)
        return
    if seed >= 1000:
        out = [sequence(rng, rng.randint(1, 3), rng.randint(1, 12)) if rng.random() < 0.7 else degenerate(rng, rng.randint(1, 3), rng.randint(1, 12)) for _ in range(rng.randint(1, 5))]
    else:
        out = cases_of(seed, rng)
    print(len(out))
    for k, m, a in out:
        print(k, m)
        print(*a)


if __name__ == "__main__":
    main()
