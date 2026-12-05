#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""ちょうど K 個選んで比を最大にする問題の入力を作る。seed 0..9 が本番、1000 以上は愚直解で突き合わせる小さい入力。"""
import random
import sys


def case(seed):
    rng = random.Random(seed)
    if seed == 0:
        return 5, 2, [(10, 3), (5, 2), (8, 5), (1, 1), (7, 4)]
    if seed == 1:
        return 1, 1, [(7, 3)]
    if seed == 2:
        n = 200000
        return n, n // 2, [(0, rng.randrange(1, 10**9 + 1)) for _ in range(n)]
    if seed == 3:
        n = 1000
        return n, n, [(rng.randrange(10**9 + 1), rng.randrange(1, 10**9 + 1)) for _ in range(n)]
    if seed == 4:
        n = 2000
        return n, n // 2, [(rng.randrange(10**9 + 1), rng.randrange(1, 10**9 + 1)) for _ in range(n)]
    if seed == 5:
        n = 200000
        return n, n // 2, [(rng.randrange(10**9 + 1), rng.randrange(1, 10**9 + 1)) for _ in range(n)]
    if seed == 6:
        n = 200000
        return n, n // 2, [(10**9, 1) for _ in range(n)]
    if seed == 7:
        n = 200000
        return n, n // 2, [(rng.randrange(10**9 + 1), 1) for _ in range(n)]
    if seed == 8:
        # どの k 個を選んでも比が 1 になる。
        n = 200000
        return n, n // 2, [(i + 1, i + 1) for i in range(n)]
    if seed == 9:
        n = 200000
        return n, 1, [(rng.randrange(10**9 + 1), rng.randrange(1, 10**9 + 1)) for _ in range(n)]
    # 1000 以上は愚直解が解ける小さい入力。
    n = rng.randrange(1, 15)
    k = rng.randrange(1, n + 1)
    mode = rng.randrange(4)
    if mode == 0:
        vc = [(rng.randrange(11), rng.randrange(1, 11)) for _ in range(n)]
    elif mode == 1:
        vc = [(0, rng.randrange(1, 11)) for _ in range(n)]
    elif mode == 2:
        vc = [(rng.randrange(10**9 + 1), rng.randrange(1, 10**9 + 1)) for _ in range(n)]
    else:
        x = rng.randrange(1, 10**9 + 1)
        vc = [(x, x) for _ in range(n)]
    return n, k, vc


def main():
    n, k, vc = case(int(sys.argv[1]))
    out = [f"{n} {k}"]
    out += [f"{v} {c}" for v, c in vc]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
