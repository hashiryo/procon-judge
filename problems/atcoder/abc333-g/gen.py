#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""abc333-g (Nearest Fraction) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 0 < r < 1 で小数点以下たかだか 18 桁、1 <= N <= 10^10。
seed 0 から 21 までが本番のケース。0 から 3 は問題文の例。残りは角 (N = 1、0/1 や 1/1 が答え、
等距離の境目、Fibonacci 数の比の近く、分子と分母が上限の値)、一様な乱選。
seed 1000 以上は、0/1 と 1 <= p <= q <= N の既約分数を全部調べる愚直解 (brute.hpp) が解ける小さい入力
(N は 120 以下)。
"""

import random
import sys

MAX_N = 10**10
SCALE = 10**18


def emit(r, n):
    print(r)
    print(n)


def frac18(num, den):
    # num/den (0 < num < den) の小数点以下 18 桁への切り捨て表記
    return "0." + f"{num * SCALE // den:018d}"


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        n = rng.randint(1, 120)
        r = rng.choice([0, 1])
        if r == 0:
            d = rng.randint(1, 18)
            val = rng.randint(1, 10**d - 1)
            emit("0." + f"{val:0{d}d}", n)
        else:
            val = rng.randint(1, SCALE - 1)
            emit("0." + f"{val:018d}", n)
        return
    if seed == 0:
        emit("0.333", 33)
    elif seed == 1:
        emit("0.45", 5)
    elif seed == 2:
        emit("0.314159265358979323", 10000)
    elif seed == 3:
        emit("0.007735339533561113", 7203576162)
    elif seed == 4:
        # N = 1、0/1 と 1/1 が等距離なら小さい 0/1
        emit("0.5", 1)
    elif seed == 5:
        # N = 1、1/1 のほうが近い
        emit("0.7", 1)
    elif seed == 6:
        # N = 2、0/1 と 1/2 が等距離なら小さい 0/1
        emit("0.25", 2)
    elif seed == 7:
        # とても小さい r で 0/1 が答え
        emit("0.000000000000000001", MAX_N)
    elif seed == 8:
        # 1 にとても近い r で 1/1 が答え
        emit("0.999999999999999999", MAX_N)
    elif seed == 9:
        # 既約分数にちょうど等しい r
        emit("0.5", MAX_N)
    elif seed == 10:
        # 1/2 と 3/5 が等距離 (N = 6 で隣り合う)、小さい 1/2
        emit("0.55", 6)
    elif seed == 11:
        # 3/8 と 2/5 が等距離 (N = 8)、小さい 3/8
        emit("0.3875", 8)
    elif seed == 12:
        # 4/5 と 1/1 が等距離 (N = 5)、小さい 4/5
        emit("0.9", 5)
    elif seed == 13:
        # 1/5 と 1/4 が等距離 (N = 5)、小さい 1/5
        emit("0.225", 5)
    elif seed == 14:
        # F_48 / F_49 の近く。連分数の項がすべて 1 で、連の数が最も多い形
        emit(frac18(4807526976, 7778742049), MAX_N)
    elif seed == 15:
        # 最初の連が長い形
        emit("0.000000012345678901", MAX_N)
    elif seed == 16:
        emit("0.123456789012345678", MAX_N)
    elif seed == 17:
        # 分母が N にちょうど等しい分数 (既約) が答えになる形
        emit("0.9999999999", MAX_N)
    elif seed == 18:
        # 既約分数にちょうど等しい r (分母が小さい)
        emit("0.375", MAX_N)
    elif seed == 19:
        # 黄金比に近い r
        emit("0.618033988749894848", MAX_N)
    elif seed == 20:
        emit("0." + f"{rng.randint(1, SCALE - 1):018d}", MAX_N)
    else:
        emit("0." + f"{rng.randint(1, SCALE - 1):018d}", MAX_N)


if __name__ == "__main__":
    main()
