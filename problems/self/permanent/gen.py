#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/permanent の入力を作る。1 行目に行列の数 K、続けて行列ごとに n と n 行 n 列の値を出す。

seed 0 から 15 は本番のケース。0 は例 (2 次、[[1, 2], [3, 4]])、1 は n = 0 と n = 1 の角
(0 次の答えは 1、1 次は p - 1)、2 は 0 だけの行がある 2 次と置換行列の 2 次、3 は 0 と 1 だけの
8 次、4 は 10 次の置換行列、5 はすべて p - 1 の 6 次と 7 次、6 は 0 だけの行がある 5 次と 0 だけの列が
ある 5 次、7 は 5 次の乱択、8 は 3、4、5 次の乱択、9 から 12 は 10、15、18、20 次の密な乱択、
13 は 20 次の 2 個、14 は 20、20、10、10 次の 4 個 (K と和の上限いっぱい)、15 は 20 次の 3 個
(すべて p - 1、0 と 1 だけ、乱択。和の上限いっぱいで、値が 0 でなく行の和が 0 にならない形) です。
seed 1000 以上は、愚直解 (brute.hpp) が順列の全探索で解ける n <= 8 の小さな乱択です。
"""
import random
import sys

P = 998244353
MAX_K = 4
MAX_N = 20
MAX_SUM_N = 60


def dense(rng: random.Random, n: int) -> list:
    return [[rng.randrange(P) for _ in range(n)] for _ in range(n)]


def binary(rng: random.Random, n: int) -> list:
    return [[rng.randrange(2) for _ in range(n)] for _ in range(n)]


def permutation_matrix(rng: random.Random, n: int) -> list:
    p = list(range(n))
    rng.shuffle(p)
    a = [[0] * n for _ in range(n)]
    for i in range(n):
        a[i][p[i]] = 1
    return a


def make(seed: int) -> list:
    rng = random.Random(seed * 1_000_003 + 23)
    if seed == 0:
        return [[[1, 2], [3, 4]]]
    if seed == 1:
        return [[], [[P - 1]]]
    if seed == 2:
        return [[[0, 0], [3, 4]], [[0, 1], [1, 0]]]
    if seed == 3:
        return [binary(rng, 8)]
    if seed == 4:
        return [permutation_matrix(rng, 10)]
    if seed == 5:
        return [[[P - 1] * n for _ in range(n)] for n in (6, 7)]
    if seed == 6:
        a = dense(rng, 5)
        a[2] = [0] * 5
        b = dense(rng, 5)
        for i in range(5):
            b[i][3] = 0
        return [a, b]
    if seed == 7:
        return [dense(rng, 5)]
    if seed == 8:
        return [dense(rng, n) for n in (3, 4, 5)]
    if seed == 9:
        return [dense(rng, 10)]
    if seed == 10:
        return [dense(rng, 15)]
    if seed == 11:
        return [dense(rng, 18)]
    if seed == 12:
        return [dense(rng, 20)]
    if seed == 13:
        return [dense(rng, 20), dense(rng, 20)]
    if seed == 14:
        return [dense(rng, 20), dense(rng, 20), dense(rng, 10), dense(rng, 10)]
    if seed == 15:
        a = [[P - 1] * 20 for _ in range(20)]
        b = binary(rng, 20)
        c = dense(rng, 20)
        return [a, b, c]
    if seed >= 1000:
        k = 1 if rng.random() < 0.75 else 2
        out = []
        for _ in range(k):
            n = rng.randint(0, 8)
            out.append(binary(rng, n) if rng.random() < 0.3 else dense(rng, n))
        return out
    raise SystemExit(f"seed {seed} は 0 から 15、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    mats = make(seed)
    out = [str(len(mats))]
    for a in mats:
        n = len(a)
        out.append(str(n))
        for row in a:
            out.append(" ".join(map(str, row)))
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
