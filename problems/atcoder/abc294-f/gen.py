#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""abc294-f (Sugar Water 2) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= N, M <= 5 * 10^4、1 <= K <= N * M、1 <= A_i, B_i, C_j, D_j <= 10^5。
seed 0 から 18 までが本番のケース。0 から 2 は問題文の例。3 からは角 (最小、全部同じ濃度、端の値)、
制約いっぱいの乱択、K = 1 と K = N * M、値の幅が小さい形 (同点が多い)、等差数列の形、
分母が上限に近い分数になる形、N と M が片方だけ大きい形。
seed 1000 以上は、N * M 組の濃度を全部作る愚直解 (brute.hpp) が解ける小さい入力 (N, M は 8 以下、値は 20 以下)。
"""

import random
import sys

MAX_V = 10**5
MAX_N = 5 * 10**4


def emit(ab, cd, k):
    print(len(ab), len(cd), k)
    lines = [f"{a} {b}" for a, b in ab]
    lines += [f"{c} {d}" for c, d in cd]
    print("\n".join(lines))


def rand_list(rng, cnt, lo=1, hi=MAX_V):
    return [(rng.randint(lo, hi), rng.randint(lo, hi)) for _ in range(cnt)]


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        n = rng.randint(1, 8)
        m = rng.randint(1, 8)
        ab = rand_list(rng, n, 1, 20)
        cd = rand_list(rng, m, 1, 20)
        emit(ab, cd, rng.randint(1, n * m))
        return
    if seed == 0:
        emit([(1, 2), (4, 1), (1, 4)], [(1, 4)], 1)
    elif seed == 1:
        emit([(6, 4), (10, 1)], [(5, 8), (9, 6)], 2)
    elif seed == 2:
        emit([(5, 4), (1, 6), (7, 4), (9, 8)], [(2, 2), (5, 6), (6, 7), (5, 3), (8, 1)], 10)
    elif seed == 3:
        emit([(1, 1)], [(1, 1)], 1)
    elif seed == 4:
        # すべての組が同じ濃度 (50%)
        emit([(1, 1), (2, 2), (3, 3)], [(4, 4), (5, 5)], 3)
    elif seed == 5:
        # 端の値: うすい砂糖水と濃い砂糖水
        emit([(1, MAX_V)] * 10, [(MAX_V, 1)] * 10, 50)
    elif seed == 6:
        # 制約いっぱいの一様な乱択
        n = m = MAX_N
        emit(rand_list(rng, n), rand_list(rng, m), rng.randint(1, n * m))
    elif seed == 7:
        # 制約いっぱい、K = 1 (いちばん濃い組)
        n = m = MAX_N
        emit(rand_list(rng, n), rand_list(rng, m), 1)
    elif seed == 8:
        # 制約いっぱい、K = N * M (いちばんうすい組)
        n = m = MAX_N
        emit(rand_list(rng, n), rand_list(rng, m), n * m)
    elif seed == 9:
        # 値の幅が小さい (同点が多い)
        n = m = MAX_N
        emit(rand_list(rng, n, 1, 3), rand_list(rng, m, 1, 3), rng.randint(1, n * m))
    elif seed == 10:
        # 濃度が等差数列に並ぶ形: A_i = i、B_i = 100000 - i。混ぜた濃度は (i + j) / 200000 に比例する
        n = m = MAX_N
        ab = [(i, MAX_V - i) for i in range(1, n + 1)]
        cd = [(j, MAX_V - j) for j in range(1, m + 1)]
        emit(ab, cd, n * m // 2)
    elif seed == 11:
        # 砂糖も水も大きい値 (分母が上限 4 * 10^5 に近い)
        n = m = MAX_N
        emit(rand_list(rng, n, 50000, MAX_V), rand_list(rng, m, 50000, MAX_V), rng.randint(1, n * m))
    elif seed == 12:
        # 濃い砂糖水とうすい砂糖水を半々に混ぜた列
        n = m = MAX_N
        ab = [(MAX_V, 1) if i % 2 else (1, MAX_V) for i in range(n)]
        cd = [(MAX_V, 1) if j % 2 else (1, MAX_V) for j in range(m)]
        emit(ab, cd, n * m // 2)
    elif seed == 13:
        # N = 1、M = 5 * 10^4
        emit(rand_list(rng, 1), rand_list(rng, MAX_N), rng.randint(1, MAX_N))
    elif seed == 14:
        # N = 5 * 10^4、M = 1
        emit(rand_list(rng, MAX_N), rand_list(rng, 1), rng.randint(1, MAX_N))
    elif seed == 15:
        # 値が端に偏る (1、2、99999、100000)
        vals = [1, 2, MAX_V - 1, MAX_V]
        n = m = MAX_N
        ab = [(rng.choice(vals), rng.choice(vals)) for _ in range(n)]
        cd = [(rng.choice(vals), rng.choice(vals)) for _ in range(m)]
        emit(ab, cd, rng.randint(1, n * m))
    elif seed == 16:
        # 全部同じ濃度 (50%)、制約いっぱい
        n = m = MAX_N
        emit([(MAX_V, MAX_V)] * n, [(MAX_V, MAX_V)] * m, n * m // 2)
    elif seed == 17:
        # 既約分数にした分母が上限の 4 * 10^5 に近い 199997 / 399997 になる形
        n = m = MAX_N
        emit([(99999, 100000)] * n, [(99998, 100000)] * m, n * m // 2)
    else:
        # 値の範囲が中くらいの一様な乱択
        n = m = MAX_N
        emit(rand_list(rng, n, 1, 50000), rand_list(rng, m, 1, 50000), rng.randint(1, n * m))


if __name__ == "__main__":
    main()
