#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/geo/delaunay-edges の入力を作る。

1 行目に N、続く N 行に「x y」(整数) を出す。一般位置 (同じ点なし、4 点以上が同じ円の上にない)
の点だけを使う。seed 0 から 11 が本番のケース。
seed 1000 以上は愚直解 (brute.hpp) と突き合わせるための小さい入力 (N <= 12、座標 ±30)。
"""
import sys

MASK64 = (1 << 64) - 1


class SplitMix64:
    def __init__(self, seed: int) -> None:
        self.x = seed & MASK64

    def next(self) -> int:
        self.x = (self.x + 0x9E3779B97F4A7C15) & MASK64
        z = self.x
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
        return z ^ (z >> 31)

    def below(self, n: int) -> int:
        return (self.next() * n) >> 64

    def range(self, lo: int, hi: int) -> int:
        return lo + int(self.below(hi - lo + 1))


def cocircular(a, b, c, d):
    ax, ay = a
    bx, by = b
    cx, cy = c
    dx, dy = d
    ax -= dx
    ay -= dy
    bx -= dx
    by -= dy
    cx -= dx
    cy -= dy
    det = (
        (ax * ax + ay * ay) * (bx * cy - by * cx)
        - (bx * bx + by * by) * (ax * cy - ay * cx)
        + (cx * cx + cy * cy) * (ax * by - ay * bx)
    )
    return det == 0


def collinear(a, b, c):
    return (b[0] - a[0]) * (c[1] - a[1]) == (b[1] - a[1]) * (c[0] - a[0])


def general_position(ps):
    n = len(ps)
    if len(set(ps)) != n:
        return False
    for i in range(n):
        for j in range(i + 1, n):
            for k in range(j + 1, n):
                if collinear(ps[i], ps[j], ps[k]):
                    return False
    for i in range(n):
        for j in range(i + 1, n):
            for k in range(j + 1, n):
                for l in range(k + 1, n):
                    if cocircular(ps[i], ps[j], ps[k], ps[l]):
                        return False
    return True


def random_points(rng, n, lim):
    ps = []
    seen = set()
    while len(ps) < n:
        p = (int(rng.range(-lim, lim)), int(rng.range(-lim, lim)))
        if p not in seen:
            seen.add(p)
            ps.append(p)
    return ps


def parabola_points(rng, n):
    # y = x^2 の上で x > 0 とすると、3 点は同一直線上に乗らず 4 点は同じ円に乗らない。
    xs = set()
    while len(xs) < n:
        xs.add(int(rng.range(1, 31622)))
    return [(x, x * x) for x in xs]


def main() -> None:
    seed = int(sys.argv[1])
    rng = SplitMix64(seed * 1_000_003 + 53)
    if seed >= 1000:
        n = int(rng.below(13))
        while True:
            ps = random_points(rng, n, 30)
            if general_position(ps):
                break
    elif seed == 0:
        ps = [(0, 0)]
    elif seed == 1:
        ps = [(0, 0), (3, 5)]
    elif seed == 2:
        ps = [(0, 0), (10, 0), (0, 10)]
    elif seed == 3:
        ps = [(0, 0), (10, 1), (3, 9), (7, 5)]
    elif seed == 4:
        while True:
            ps = random_points(rng, 10, 100)
            if general_position(ps):
                break
    elif seed == 5:
        ps = parabola_points(rng, 100)
    elif seed == 6:
        ps = random_points(rng, 1000, 10**9)
    elif seed == 7:
        ps = random_points(rng, 5000, 10**9)
    elif seed == 8:
        ps = random_points(rng, 20000, 10**9)
    elif seed == 9:
        ps = parabola_points(rng, 5000)
    elif seed == 10:
        ps = random_points(rng, 2000, 10**6) + [
            (x + 500_000_000, y + 500_000_000) for x, y in random_points(rng, 2000, 10**6)
        ]
    else:
        ps = parabola_points(rng, 60) + random_points(rng, 2000, 10**9)
    out = [str(len(ps))]
    out += [f"{x} {y}" for x, y in ps]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
