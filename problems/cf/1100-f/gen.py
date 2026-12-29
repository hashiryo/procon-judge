#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""cf-1100-f (Ivan and Burgers) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= n, q <= 5 * 10^5、0 <= c_i <= 10^6、1 <= l <= r <= n。
seed 0 から 11 までが本番のケース。0 は手で作った小さい例、1 から 3 は n = 1、全部 0、全部同じ値の角の形、残りは制約いっぱいで、
値の散り方 (一様、2 の冪だけ、上の bit の共通な値、ほとんど 0) と区間の長さ (一様、短い、長い) を変える。
seed 1000 以上は、愚直解が解ける小さい入力 (n, q <= 30、値は 64 未満)。
"""

import random
import sys

N = 5 * 10**5
V = 10**6


def ranges(rng, n, q, kind):
    out = []
    for _ in range(q):
        if kind == "short":
            l = rng.randint(1, n)
            r = min(n, l + rng.randint(0, 20))
        elif kind == "long":
            l = rng.randint(1, min(n, 10))
            r = max(l, n - rng.randint(0, 10))
        else:
            l, r = sorted((rng.randint(1, n), rng.randint(1, n)))
        out.append((l, r))
    return out


def emit(c, qs):
    print(len(c))
    print(*c)
    print(len(qs))
    print("\n".join(f"{l} {r}" for l, r in qs))


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        n, q = rng.randint(1, 30), rng.randint(1, 30)
        emit([rng.randrange(rng.choice((1, 4, 64))) for _ in range(n)], ranges(rng, n, q, "uniform"))
        return
    if seed == 0:
        emit([7, 2, 5, 1, 6], [(1, 1), (1, 3), (2, 5), (4, 4), (1, 5)])
        return
    if seed == 1:
        emit([0], [(1, 1)])
        return
    if seed == 2:
        emit([0] * 1000, ranges(rng, 1000, 1000, "uniform"))
        return
    if seed == 3:
        emit([V] * 100000, ranges(rng, 100000, 100000, "uniform"))
        return
    if seed == 4:
        c = [1 << (i % 20) for i in range(N)]
    elif seed in (5, 6, 7):
        c = [rng.randint(0, V) for _ in range(N)]
    elif seed == 8:
        c = list(range(N))
    elif seed == 9:
        c = [(1 << 19) + rng.randrange(8) for _ in range(N)]
    elif seed == 10:
        c = [rng.randint(0, V) if rng.random() < 0.001 else 0 for _ in range(N)]
    else:
        c = sorted(rng.randint(0, V) for _ in range(N))
    emit(c, ranges(rng, N, N, {6: "short", 7: "long"}.get(seed, "uniform")))


if __name__ == "__main__":
    main()
