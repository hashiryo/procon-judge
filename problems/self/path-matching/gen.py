#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""ちょうど K 個の交わらない部分配列の最大和の入力を作る。seed 0..14 が本番、1000 以上は愚直解で突き合わせる小さい入力。"""
import random
import sys


def case(seed):
    rng = random.Random(seed)
    if seed == 0:
        # 例。2 個の部分配列 [1, 2) と [4, 6) で 0 + 5 = 5。
        return 6, 2, [-1, 0, -2, -1, 4, 1]
    if seed == 1:
        # 0 個。答えは 0。
        return 1, 0, [-7]
    if seed == 2:
        # 負の 1 個。
        return 1, 1, [-7]
    if seed == 3:
        # 2 要素から 1 個。大きいほうの要素を選ぶ。
        return 2, 1, [-5, -3]
    if seed == 4:
        # 2 要素から 2 個。全部を 1 個ずつに分ける。
        return 2, 2, [-5, -3]
    if seed == 5:
        # 最大の n で k = n、全部 10^9。答えは 2 * 10^14 で、和が long long に収まる上限の近く。
        n = 200000
        return n, n, [10**9] * n
    if seed == 6:
        # 最大の n で k = n / 2、全部 -10^9。1 要素ずつ選ぶのが最善。
        n = 200000
        return n, n // 2, [-10**9] * n
    if seed == 7:
        # k = 0。答えは 0。
        n = 200000
        return n, 0, [rng.randrange(-10**9, 10**9 + 1) for _ in range(n)]
    if seed == 8:
        # k = 1。最大の部分配列 (Kadane) の確認。
        n = 200000
        return n, 1, [rng.randrange(-10**9, 10**9 + 1) for _ in range(n)]
    if seed == 9:
        # 符号が交互。部分配列を分けるか合わせるかの境目がたくさん来る。
        n = 200000
        return n, n // 2, [10**9 if i % 2 == 0 else -10**9 for i in range(n)]
    if seed == 10:
        # 最大の n の乱択。
        n = 200000
        return n, n // 2, [rng.randrange(-10**9, 10**9 + 1) for _ in range(n)]
    if seed == 11:
        # 値が小さく、同じ値が多い。同点の扱いを見る。
        n = 200000
        return n, n // 3, [rng.randrange(-1000, 1001) for _ in range(n)]
    if seed == 12:
        # k = n で乱択。答えは sum(a)。
        n = 200000
        return n, n, [rng.randrange(-10**9, 10**9 + 1) for _ in range(n)]
    if seed == 13:
        # 全部負で k = 1。最大の 1 要素を選ぶ。
        n = 200000
        return n, 1, [rng.randrange(-10**9, 0) for _ in range(n)]
    if seed == 14:
        # 全部 0。どこで区切っても和は 0 で、同じ値の候補が並ぶ。
        n = 200000
        return n, n // 2, [0] * n
    # 1000 以上は愚直解が解ける小さい入力。
    n = rng.randrange(1, 61)
    k = rng.randrange(0, n + 1)
    mode = rng.randrange(5)
    if mode == 0:
        a = [rng.randrange(-9, 10) for _ in range(n)]
    elif mode == 1:
        a = [0] * n
    elif mode == 2:
        a = [rng.choice([-10**9, 0, 10**9]) for _ in range(n)]
    elif mode == 3:
        a = [7] * n
    else:
        a = [rng.randrange(-10**9, 10**9 + 1) for _ in range(n)]
    return n, k, a


def main():
    n, k, a = case(int(sys.argv[1]))
    out = [f"{n} {k}", " ".join(map(str, a))]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
