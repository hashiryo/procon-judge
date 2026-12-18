#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/geo/power-diagram の入力を作る。

1 行目に N、続けて N 行の x y w (点と重み)、最後に箱の xmin ymin xmax ymax。
seed 0 から 17 が本番のケース。
  0: N = 1
  1: 2 点の重み 0 (垂直二等分線)
  2: 小さい重み付きの例 (隠れた点を含む)
  3: 小さい乱択 (重み一般)
  4: 重みがすべて 0 の Voronoi 図 (N = 30)
  5: 隠れた点が多いもの (外側の円周 10 点と内側の 30 点、重み 0。内側は箱の中でも隠れる)
  6: 同じ点 (同じ重みの重複と、重みの違う重複を混ぜる)
  7: 格子点 (7 x 7、重み 0、等距離の退化が多い)
  8: 格子点に重みを付けたもの (6 x 6、重みは 100 の倍数で同点が多い)
  9: 座標を 10^8 ずらしたもの (N = 50、箱の 1 辺 10000)
  10: 箱の外の点を多く含むもの
  11: 乱択 N = 50 (座標と重み ±10^6)
  12: 乱択 N = 200 (座標と重み ±10^4)
  13: 乱択 N = 500 (座標と重み ±10^5)
  14: 乱択 N = 1000 (座標と重み ±10^5)
  15: 乱択 N = 2000 (座標と重み ±10^6)
  16: 格子点 N = 2000 (40 x 50、重み 0、N = 2000 の退化の多いケース)
  17: 重みがすべて 0 の Voronoi 図 N = 2000 (座標 ±10^6)
  18: 乱択 N = 10^5 (座標と重み ±10^6、整数の入力の O(N log N) の版を測るための大きいケース)
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さい入力 (N <= 12、座標 ±20、箱 ±25)。
"""
from __future__ import annotations

import math
import random
import sys


def emit(cs, box):
    x0, y0, x1, y1 = box
    assert x0 < x1 and y0 < y1
    assert 1 <= len(cs) <= 100000
    for x, y, w in cs:
        assert -10**9 <= x <= 10**9 and -10**9 <= y <= 10**9 and abs(w) <= 10**9
    assert all(-10**9 <= v <= 10**9 for v in box)
    out = [str(len(cs))]
    out += [f"{x} {y} {w}" for x, y, w in cs]
    out.append(f"{x0} {y0} {x1} {y1}")
    sys.stdout.write("\n".join(out) + "\n")


def rand_points(rng, n, lim, wlim):
    return [(rng.randint(-lim, lim), rng.randint(-lim, lim), rng.randint(-wlim, wlim)) for _ in range(n)]


def make_small(rng):
    """crosscheck 用の小さい入力。"""
    n = rng.randint(1, 12)
    cs = []
    for i in range(n):
        if i > 0 and rng.random() < 0.3:
            x, y, w = cs[rng.randrange(i)]
            w = w if rng.random() < 0.5 else w + rng.randint(-10, 10)
        else:
            x, y, w = rng.randint(-20, 20), rng.randint(-20, 20), rng.choice([0, 0, rng.randint(-30, 30)])
        cs.append((x, y, w))
    x0 = rng.randint(-25, -5)
    y0 = rng.randint(-25, -5)
    x1 = rng.randint(5, 25)
    y1 = rng.randint(5, 25)
    return cs, (x0, y0, x1, y1)


def make_problem_case(seed, rng):
    if seed == 0:
        return [(0, 0, 0)], (-10, -10, 10, 10)
    if seed == 1:
        return [(-3, 0, 0), (3, 0, 0)], (-10, -10, 10, 10)
    if seed == 2:
        return [(0, 0, 0), (8, 0, 0), (0, 8, 0), (8, 8, 0), (4, 4, 30)], (-10, -10, 20, 20)
    if seed == 3:
        return rand_points(rng, 15, 50, 200), (-80, -80, 80, 80)
    if seed == 4:
        return [(x, y, 0) for x, y, _ in rand_points(rng, 30, 1000, 0)], (-1200, -1200, 1200, 1200)
    if seed == 5:
        cs = []
        for k in range(10):
            t = 2 * math.pi * k / 10
            cs.append((round(900 * math.cos(t)), round(900 * math.sin(t)), 0))
        for _ in range(30):
            t = rng.random() * 2 * math.pi
            r = rng.random() ** 0.5 * 300
            cs.append((round(r * math.cos(t)), round(r * math.sin(t)), 0))
        return cs, (-1500, -1500, 1500, 1500)
    if seed == 6:
        base = rand_points(rng, 8, 100, 100)
        cs = list(base)
        while len(cs) < 25:
            x, y, w = base[rng.randrange(len(base))]
            if rng.random() < 0.5:
                cs.append((x, y, w))
            else:
                cs.append((x, y, w + rng.randint(-200, 200)))
        rng.shuffle(cs)
        return cs, (-150, -150, 150, 150)
    if seed == 7:
        cs = [(x, y, 0) for x in range(-30, 31, 10) for y in range(-30, 31, 10)]
        return cs, (-50, -50, 50, 50)
    if seed == 8:
        cs = [(x, y, rng.randint(-5, 5) * 100) for x in range(0, 61, 10) for y in range(0, 61, 10)]
        return cs, (-30, -30, 90, 90)
    if seed == 9:
        off = 10**8
        side = 10000
        cs = [(off + rng.randint(0, side), off + rng.randint(0, side), rng.randint(-1000, 1000)) for _ in range(50)]
        return cs, (off, off, off + side, off + side)
    if seed == 10:
        cs = rand_points(rng, 30, 500, 1000)
        return cs, (-100, -100, 100, 100)
    if seed == 11:
        return rand_points(rng, 50, 10**6, 10**6), (-2 * 10**6, -2 * 10**6, 2 * 10**6, 2 * 10**6)
    if seed == 12:
        return rand_points(rng, 200, 10**4, 10**4), (-2 * 10**4, -2 * 10**4, 2 * 10**4, 2 * 10**4)
    if seed == 13:
        return rand_points(rng, 500, 10**5, 10**5), (-2 * 10**5, -2 * 10**5, 2 * 10**5, 2 * 10**5)
    if seed == 14:
        return rand_points(rng, 1000, 10**5, 10**5), (-2 * 10**5, -2 * 10**5, 2 * 10**5, 2 * 10**5)
    if seed == 15:
        return rand_points(rng, 2000, 10**6, 10**6), (-2 * 10**6, -2 * 10**6, 2 * 10**6, 2 * 10**6)
    if seed == 16:
        cs = [(x, y, 0) for x in range(0, 400, 10) for y in range(0, 500, 10)]
        return cs, (-20, -20, 410, 510)
    if seed == 17:
        return [(x, y, 0) for x, y, _ in rand_points(rng, 2000, 10**6, 0)], (-2 * 10**6, -2 * 10**6, 2 * 10**6, 2 * 10**6)
    if seed == 18:
        return rand_points(rng, 100000, 10**6, 10**6), (-2 * 10**6, -2 * 10**6, 2 * 10**6, 2 * 10**6)
    raise SystemExit(f"seed {seed} は 0 から 18、または 1000 以上にしてください")


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1_000_003 + 17)
    if seed >= 1000:
        cs, box = make_small(rng)
    else:
        cs, box = make_problem_case(seed, rng)
    emit(cs, box)


if __name__ == "__main__":
    main()
