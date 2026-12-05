#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""3 次元の半順序の入力を作る。seed 0..9 が本番、1000 以上は愚直解で突き合わせる小さい入力。"""
import random
import sys


def gen_random(rng, n, q, coord):
    pts = [(rng.randrange(coord + 1), rng.randrange(coord + 1), rng.randrange(coord + 1)) for _ in range(n)]
    qs = [(rng.randrange(coord + 1), rng.randrange(coord + 1), rng.randrange(coord + 1)) for _ in range(q)]
    return pts, qs


def case(seed):
    if seed == 0:
        pts = [(0, 0, 0), (1, 2, 3), (2, 2, 2), (3, 0, 5), (3, 3, 3)]
        qs = [(0, 0, 0), (2, 2, 2), (3, 3, 3), (9, 9, 9), (1, 3, 2)]
        return pts, qs
    if seed == 1:
        return [(5, 5, 5)], [(5, 5, 5)]
    if seed == 2:
        return [(7, 7, 7)] * 50, [(7, 7, 7)] * 50
    rng = random.Random(seed)
    if seed == 3:
        return gen_random(rng, 200, 200, 50)
    if seed == 4:
        return gen_random(rng, 5000, 5000, 10**9)
    if seed == 5:
        return gen_random(rng, 200000, 200000, 10**9)
    if seed == 6:
        # 座標が狭く、同じ値が多い。
        return gen_random(rng, 200000, 200000, 100)
    if seed == 7:
        # 点の x が降順、問いの x が昇順。
        n = q = 100000
        pts = [(n - i, rng.randrange(n), rng.randrange(n)) for i in range(n)]
        qs = [(i, rng.randrange(n), rng.randrange(n)) for i in range(q)]
        return pts, qs
    if seed == 8:
        # 問いが全部 0 (答えは 0)。
        n = q = 100000
        pts = [(rng.randrange(10**9 + 1), rng.randrange(10**9 + 1), rng.randrange(10**9 + 1)) for _ in range(n)]
        return pts, [(0, 0, 0)] * q
    if seed == 9:
        # 問いが全部最大 (答えは n)。
        n = q = 100000
        pts = [(rng.randrange(10**9 + 1), rng.randrange(10**9 + 1), rng.randrange(10**9 + 1)) for _ in range(n)]
        return pts, [(10**9, 10**9, 10**9)] * q
    # 1000 以上は愚直解が解ける小さい入力。
    rng = random.Random(seed)
    n = rng.randrange(1, 61)
    q = rng.randrange(1, 61)
    return gen_random(rng, n, q, rng.choice([5, 20, 100]))


def main():
    pts, qs = case(int(sys.argv[1]))
    out = [f"{len(pts)} {len(qs)}"]
    out += [f"{x} {y} {z}" for x, y, z in pts]
    out += [f"{x} {y} {z}" for x, y, z in qs]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
