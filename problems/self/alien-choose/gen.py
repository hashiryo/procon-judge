#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""ちょうど K 個を距離 3 以上で選ぶ問題の入力を作る。seed 0..9 が本番、1000 以上は愚直解で突き合わせる小さい入力。"""
import random
import sys


def case(seed):
    rng = random.Random(seed)
    if seed == 0:
        # 例。ちょうど 3 個を距離 3 以上で選ぶと {0, 3} か {0, 4} か {1, 4} の 2 個までしか選べない。
        return 5, 2, [5, 1, 4, 2, 3]
    if seed == 1:
        # 0 個。答えは 0。
        return 1, 0, [7]
    if seed == 2:
        # 選べない K。
        return 5, 3, [1, 2, 3, 4, 5]
    if seed == 3:
        # 全部 0 で、選べる最大の個数。
        n = 200000
        return n, (n + 2) // 3, [0] * n
    if seed == 4:
        # 小さい乱択。
        n = 1000
        k = (n + 2) // 3
        return n, k, [rng.randrange(10**9 + 1) for _ in range(n)]
    if seed == 5:
        # 大きい乱択。
        n = 200000
        k = (n + 2) // 3
        return n, k, [rng.randrange(10**9 + 1) for _ in range(n)]
    if seed == 6:
        # 大きい乱択で、真ん中の個数。
        n = 200000
        k = n // 6
        return n, k, [rng.randrange(10**9 + 1) for _ in range(n)]
    if seed == 7:
        # 全部 10^9。答えは K * 10^9。
        n = 200000
        k = (n + 2) // 3
        return n, k, [10**9] * n
    if seed == 8:
        # 0 と 10^9 の交互。選ぶ位置が偏る。
        n = 200000
        k = (n + 2) // 3
        return n, k, [10**9 if i % 2 else 0 for i in range(n)]
    if seed == 9:
        # 減っていく列で、選べる最大の個数。
        n = 200000
        k = (n + 2) // 3
        return n, k, [10**9 - i * 5000 for i in range(n)]
    # 1000 以上は愚直解が解ける小さい入力。
    n = rng.randrange(1, 61)
    mk = (n + 2) // 3
    k = rng.randrange(0, n + 1)
    if k > mk and rng.randrange(2):
        k = rng.randrange(0, mk + 1)
    mode = rng.randrange(4)
    if mode == 0:
        a = [rng.randrange(10) for _ in range(n)]
    elif mode == 1:
        a = [0] * n
    elif mode == 2:
        a = [rng.choice([0, 1, 10**9]) for _ in range(n)]
    else:
        a = [rng.randrange(10**9 + 1) for _ in range(n)]
    return n, k, a


def main():
    n, k, a = case(int(sys.argv[1]))
    out = [f"{n} {k}", " ".join(map(str, a))]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
