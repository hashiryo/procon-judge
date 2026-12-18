#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/geo/convex-hull-3d の入力を作る。1 行目に n、続けて n 行の x y z を出す。

seed 0 から 19 は本番のケース。
  0: 点 1 個
  1: 点 3 個 (同一平面、空を返す)
  2: 四面体
  3: 同一平面の 5 点 (空を返す)
  4: 同一直線の 6 点 (空を返す)
  5: 同じ点 30 個 (空を返す)
  6: 四面体の 4 頂点を繰り返した 40 点 (重複)
  7: 小さい乱択 ([-2, 2]^3、25 点。同一平面と同一直線と重複が多い)
  8: 小さい乱択 ([-5, 5]^3、60 点)
  9: 立方体の格子点 5x5x5 (125 点。面の中と辺の上の点が多い)
  10: 立方体の格子点 4x4x4 に頂点の重複を足す (76 点)
  11: {-10^9, 0, 10^9}^3 の 27 点 (座標の上限、面と辺の上の点がある)
  12: 乱択 200 点 (座標 ±10^9)
  13: 乱択 2000 点 (座標 ±10^9)
  14: ±10^9 の四面体と、その中の 200 点
  15: 薄い板の形 (x, y は ±10^9、z は -1 から 1) の 400 点
  16: 球面の近くの整数点 10^5 点 (半径 40、厚さ 3。凸包の頂点が多い)
  17: 立方体の中の一様な点 2*10^5 点 (座標 ±10^9)
  18: 同一直線上の 21 点と、直線の外の 3 点 (辺の上の点が多い)
  19: 大きな球面の近くの整数点 2000 点 (半径 10^6、厚さ 1)
seed 1000 以上は、愚直解 (brute.hpp) が O(n^4) で解ける小さい乱択 (n <= 12)。
"""
from __future__ import annotations

import random
import sys

LIM = 10**9


def sphere_shell(rng: random.Random, n: int, r: int, h: int) -> list[tuple[int, int, int]]:
    """半径 r の球面から厚さ h の内側までの格子点を混ぜ、先頭の n 点を返す。"""
    lo, hi = (r - h) ** 2, (r + h) ** 2
    pts = []
    for x in range(-r - h, r + h + 1):
        for y in range(-r - h, r + h + 1):
            s = x * x + y * y
            if s > hi:
                continue
            for z in range(-r - h, r + h + 1):
                q = s + z * z
                if lo <= q <= hi:
                    pts.append((x, y, z))
    rng.shuffle(pts)
    return pts[:n]


def sphere_directions(rng: random.Random, n: int, r: int, h: int) -> list[tuple[int, int, int]]:
    """半径 r の球面の近くに丸めた整数点を n 個作る (重複可)。"""
    out = []
    while len(out) < n:
        dx, dy, dz = rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, 1)
        l2 = dx * dx + dy * dy + dz * dz
        if l2 == 0:
            continue
        l = l2**0.5
        scale = r + rng.uniform(-h, h)
        out.append((round(scale * dx / l), round(scale * dy / l), round(scale * dz / l)))
    return out


def make(seed: int) -> list[tuple[int, int, int]]:
    rng = random.Random(seed * 1_000_003 + 101)
    if seed == 0:
        return [(7, -3, 2)]
    if seed == 1:
        return [(0, 0, 0), (2, 0, 0), (0, 2, 1)]
    if seed == 2:
        return [(0, 0, 0), (3, 0, 0), (0, 3, 0), (0, 0, 3)]
    if seed == 3:
        return [(0, 0, 0), (4, 0, 0), (4, 4, 0), (0, 4, 0), (2, 2, 0)]
    if seed == 4:
        return [(2 * t, 3 * t, -t) for t in range(-2, 4)]
    if seed == 5:
        return [(5, 6, 7)] * 30
    if seed == 6:
        t = [(0, 0, 0), (2, 0, 0), (0, 2, 0), (0, 0, 2)]
        return [t[i % 4] for i in range(40)]
    if seed == 7:
        return [(rng.randint(-2, 2), rng.randint(-2, 2), rng.randint(-2, 2)) for _ in range(25)]
    if seed == 8:
        return [(rng.randint(-5, 5), rng.randint(-5, 5), rng.randint(-5, 5)) for _ in range(60)]
    if seed == 9:
        return [(x, y, z) for x in range(5) for y in range(5) for z in range(5)]
    if seed == 10:
        grid = [(x, y, z) for x in range(-3, 4, 2) for y in range(-3, 4, 2) for z in range(-3, 4, 2)]
        corners = [(-3, -3, -3), (-3, -3, 3), (-3, 3, -3), (-3, 3, 3), (3, -3, -3), (3, -3, 3), (3, 3, -3), (3, 3, 3)]
        out = grid + [corners[i % 8] for i in range(12)]
        rng.shuffle(out)
        return out
    if seed == 11:
        return [(x, y, z) for x in (-LIM, 0, LIM) for y in (-LIM, 0, LIM) for z in (-LIM, 0, LIM)]
    if seed == 12:
        return [(rng.randint(-LIM, LIM), rng.randint(-LIM, LIM), rng.randint(-LIM, LIM)) for _ in range(200)]
    if seed == 13:
        return [(rng.randint(-LIM, LIM), rng.randint(-LIM, LIM), rng.randint(-LIM, LIM)) for _ in range(2000)]
    if seed == 14:
        out = [(0, 0, 0), (LIM, 0, 0), (0, LIM, 0), (0, 0, LIM)]
        for _ in range(200):
            # 4 頂点の凸結合の係数を正にして、四面体の内側の整数点を作る
            a, b, c, d = [rng.randint(0, 1000) for _ in range(4)]
            tot = a + b + c + d + rng.randint(1, 50)
            out.append(((b * LIM) // tot, (c * LIM) // tot, (d * LIM) // tot))
        return out
    if seed == 15:
        pts = []
        for _ in range(400):
            pts.append((rng.randint(-LIM, LIM), rng.randint(-LIM, LIM), rng.randint(-1, 1)))
        return pts
    if seed == 16:
        return sphere_shell(rng, 100000, 40, 3)
    if seed == 17:
        return [(rng.randint(-LIM, LIM), rng.randint(-LIM, LIM), rng.randint(-LIM, LIM)) for _ in range(200000)]
    if seed == 18:
        pts = [(t * 50000000, t * 50000000, t * 50000000) for t in range(-10, 11)]
        pts += [(1, 0, 0), (0, 1, 0), (0, 0, 1)]
        return pts
    if seed == 19:
        return sphere_directions(rng, 2000, 1000000, 1)
    if seed >= 1000:
        n = rng.randint(1, 12)
        kind = rng.randrange(6)
        if kind == 0:
            return [(rng.randint(-2, 2), rng.randint(-2, 2), rng.randint(-2, 2)) for _ in range(n)]
        if kind == 1:
            return [(rng.randint(-4, 4), rng.randint(-4, 4), rng.randint(-4, 4)) for _ in range(n)]
        if kind == 2:
            a, b, c = rng.randint(-2, 2), rng.randint(-2, 2), rng.randint(-3, 3)
            out = []
            for _ in range(n):
                x, y = rng.randint(-3, 3), rng.randint(-3, 3)
                out.append((x, y, a * x + b * y + c))
            return out
        if kind == 3:
            dx, dy, dz = rng.randint(1, 3), rng.randint(-3, 3), rng.randint(-3, 3)
            t0 = rng.randint(-3, 3)
            return [(dx * (t0 + i), dy * (t0 + i), dz * (t0 + i)) for i in range(n)]
        if kind == 4:
            m = min(n, 10)
            return [(rng.randint(-LIM, LIM), rng.randint(-LIM, LIM), rng.randint(-LIM, LIM)) for _ in range(m)]
        out = []
        for i in range(n):
            if i % 3 == 0:
                out.append((rng.randint(-2, 2), rng.randint(-2, 2), 0))
            elif i % 3 == 1 and out:
                out.append(out[rng.randrange(len(out))])
            else:
                out.append((rng.randint(-3, 3), rng.randint(-3, 3), rng.randint(-2, 2)))
        return out
    raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    pts = make(seed)
    out = [f"{len(pts)}\n"]
    out += [f"{x} {y} {z}\n" for x, y, z in pts]
    sys.stdout.write("".join(out))


if __name__ == "__main__":
    main()
