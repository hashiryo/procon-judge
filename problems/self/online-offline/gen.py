#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""目標値つきの区間分割の入力を作る。seed 0..13 が本番、1000 以上は愚直解で突き合わせる小さい入力。"""
import random
import sys


def random_array(rng, n, hi):
    return [rng.randrange(hi + 1) for _ in range(n)]


def case(seed):
    n = 0
    target = 0
    if seed == 0:
        return 5, 3, [1, 2, 3, 4, 5]
    if seed == 1:
        return 1, 0, [0]
    if seed == 2:
        return 1, 200000, [1000]
    if seed == 3:
        return 2, 1000, [1000, 0]
    if seed == 4:
        return 10, 0, [0] * 10
    if seed == 5:
        return 10, 1000, [1000] * 10
    rng = random.Random(seed)
    if seed == 6:
        return 200000, 1000, random_array(rng, 200000, 1000)
    if seed == 7:
        return 200000, 200000, random_array(rng, 200000, 1000)
    if seed == 8:
        return 200000, 200000, [0] * 200000
    if seed == 9:
        return 200000, 500, [0 if i % 2 == 0 else 1000 for i in range(200000)]
    if seed == 10:
        return 1000, 0, random_array(rng, 1000, 1000)
    if seed == 11:
        # 値が狭く、同点が多い。
        return 200000, 0, random_array(rng, 200000, 3)
    if seed == 12:
        return 200000, 199999, random_array(rng, 200000, 1000)
    if seed == 13:
        return 50000, 500, [i % 1001 for i in range(50000)]
    # 1000 以上は愚直解が解ける小さい入力。
    n = rng.randrange(1, 61)
    target = rng.randrange(21)
    return n, target, random_array(rng, n, 10)


def main():
    n, target, a = case(int(sys.argv[1]))
    out = [f"{n} {target}", " ".join(map(str, a))]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
