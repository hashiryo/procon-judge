#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""luogu-P10658 (BZOJ 2959) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 は問題文の例。1 は n = 1、2 は小さい乱択、3 と 4 は中くらい、5 はパス、6 は星、7 は制約の
上限 (n = 1.5e5、m = 5n) の乱択、8 はクエリが多い形、9 は値の代入が多い形。1000 以上は愚直解
(brute.hpp) が解ける小さい入力で、参照実装との突き合わせに使う。

道は自己ループも多重辺も許す (問題文の例にもある)。値は 0 から 1e4。
"""
import random
import sys


def fmt(n, a, ops):
    lines = [f"{n} {len(ops)}", " ".join(str(x) for x in a)]
    lines += [f"{p} {x + 1} {y if p == 2 else y + 1}" for p, x, y in ops]
    return "\n".join(lines) + "\n"


SAMPLE = """9 31
10 20 30 40 50 60 70 80 90
3 1 2
1 1 3
1 1 2
1 8 9
1 2 4
1 2 5
1 4 6
1 4 7
3 1 8
3 8 8
1 8 9
3 8 8
3 7 5
3 7 3
1 4 1
3 7 5
3 7 3
1 5 7
3 6 5
3 3 6
1 2 4
1 5 5
3 3 6
2 8 180
3 8 8
2 9 190
3 9 9
2 5 150
3 3 6
2 1 210
3 3 6
"""


def rnd_value(rng):
    return rng.randrange(0, 10001)


def case(seed):
    rng = random.Random(seed * 1_000_003 + 7_340_291)
    if seed == 0:
        return SAMPLE
    if seed == 1:
        ops = [(3, 0, 0), (1, 0, 0), (2, 0, 5), (3, 0, 0), (1, 0, 0), (2, 0, 0), (3, 0, 0)]
        return fmt(1, [7], ops)
    if seed == 2:
        n = 2 + rng.randrange(9)
        a = [rnd_value(rng) for _ in range(n)]
        ops = []
        for _ in range(20 + rng.randrange(20)):
            r = rng.randrange(3)
            if r == 0:
                ops.append((1, rng.randrange(n), rng.randrange(n)))
            elif r == 1:
                ops.append((2, rng.randrange(n), rnd_value(rng)))
            else:
                ops.append((3, rng.randrange(n), rng.randrange(n)))
        return fmt(n, a, ops)
    if seed in (3, 4):
        n = 1000
        a = [rnd_value(rng) for _ in range(n)]
        ops = []
        for _ in range(5000):
            r = rng.randrange(10)
            if r < 6:
                ops.append((1, rng.randrange(n), rng.randrange(n)))
            elif r < 8:
                ops.append((2, rng.randrange(n), rnd_value(rng)))
            else:
                ops.append((3, rng.randrange(n), rng.randrange(n)))
        return fmt(n, a, ops)
    if seed == 5:
        n = 50000
        a = [rnd_value(rng) for _ in range(n)]
        ops = [(1, i, i + 1) for i in range(n - 1)]
        ops += [(1, rng.randrange(n), rng.randrange(n)) for _ in range(1000)]
        ops += [(3, rng.randrange(n), rng.randrange(n)) for _ in range(200000 - 1000)]
        rng.shuffle(ops)  # クエリが道より前に来ると到達不能 (-1) にもなる
        return fmt(n, a, ops)
    if seed == 6:
        n = 150000
        a = [rnd_value(rng) for _ in range(n)]
        ops = [(1, 0, i) for i in range(1, n)]
        ops += [(3, rng.randrange(n), rng.randrange(n)) for _ in range(200000)]
        return fmt(n, a, ops)
    if seed == 7:
        n = 150000
        a = [rnd_value(rng) for _ in range(n)]
        ops = []
        for _ in range(750000):
            r = rng.randrange(10)
            if r < 4:
                ops.append((1, rng.randrange(n), rng.randrange(n)))
            elif r < 5:
                ops.append((2, rng.randrange(n), rnd_value(rng)))
            else:
                ops.append((3, rng.randrange(n), rng.randrange(n)))
        return fmt(n, a, ops)
    if seed == 8:
        n = 150000
        a = [rnd_value(rng) for _ in range(n)]
        ops = [(1, i, i + 1) for i in range(n - 1)]
        ops += [(1, rng.randrange(n), rng.randrange(n)) for _ in range(5000)]
        ops += [(3, rng.randrange(n), rng.randrange(n)) for _ in range(750000 - (n - 1) - 5000)]
        return fmt(n, a, ops)
    if seed == 9:
        n = 150000
        a = [rnd_value(rng) for _ in range(n)]
        ops = [(1, i, i + 1) for i in range(n - 1)]
        rest = 750000 - (n - 1)
        for i in range(rest):
            if i % 2 == 0:
                ops.append((2, rng.randrange(n), rnd_value(rng)))
            else:
                ops.append((3, rng.randrange(n), rng.randrange(n)))
        return fmt(n, a, ops)
    raise SystemExit(f"seed {seed} は 0 から 9 か、1000 以上にしてください")


def small_case(seed):
    rng = random.Random(seed * 1_000_003 + 991)
    n = 1 + rng.randrange(10)
    a = [rnd_value(rng) for _ in range(n)]
    ops = []
    for _ in range(1 + rng.randrange(20)):
        r = rng.randrange(3)
        if r == 0:
            ops.append((1, rng.randrange(n), rng.randrange(n)))
        elif r == 1:
            ops.append((2, rng.randrange(n), rnd_value(rng)))
        else:
            ops.append((3, rng.randrange(n), rng.randrange(n)))
    return fmt(n, a, ops)


def main():
    seed = int(sys.argv[1])
    sys.stdout.write(small_case(seed) if seed >= 1000 else case(seed))


if __name__ == "__main__":
    main()
