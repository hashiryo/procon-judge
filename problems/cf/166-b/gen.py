#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""cf/166-b (Polygons) の入力を作る。

1 行目に n、続けて多角形 A の頂点 (狭義凸、時計回り)、そのあとに m と多角形 B の頂点 (単純、時計回り)。
B が A の内部に厳密に入るなら YES、そうでなければ NO。

seed 0 から 17 は本番のケース。0 から 3 は小さい三角形と正方形 (B が内側、外側、辺の上の点を含む)、
4 と 5 は座標 ±10^9 の三角形、6 は Valtr の多角形に内側の B、7 から 9 と 14、15 は
N = 10^5 の多角形に M = 2 × 10^4 の B (内側、外側の頂点を混ぜた形、A の頂点をそのまま使う形)、
10 から 13 は小さい乱択の A と、星形の B (内側、またぐ、頂点を共有する、外側)、
16 は軸に平行な辺を持つ四角形、17 は細長い多角形の内側に非凸の B を置く。
seed 1000 以上は、愚直解 (brute.cpp) が O(NM) で解ける小さい入力を出す (pj testdata crosscheck 用)。
"""
from __future__ import annotations

import functools
import math
import random
import sys

LIM = 10**9

Point = tuple[int, int]


def cross(o: Point, a: Point, b: Point) -> int:
    return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])


def strict_hull(pts: list[Point]) -> list[Point]:
    pts = sorted(set(pts))
    if len(pts) < 3:
        return pts
    lower: list[Point] = []
    upper: list[Point] = []
    for p in pts:
        while len(lower) >= 2 and cross(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(p)
    for p in reversed(pts):
        while len(upper) >= 2 and cross(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(p)
    return lower[:-1] + upper[:-1]


def by_angle(u: Point, v: Point) -> int:
    hu = 0 if u[1] > 0 or (u[1] == 0 and u[0] > 0) else 1
    hv = 0 if v[1] > 0 or (v[1] == 0 and v[0] > 0) else 1
    if hu != hv:
        return hu - hv
    c = u[0] * v[1] - u[1] * v[0]
    return -1 if c > 0 else 1 if c < 0 else 0


def from_vectors(vecs: list[Point]) -> list[Point]:
    vecs = sorted(vecs, key=functools.cmp_to_key(by_angle))
    merged: list[Point] = []
    for v in vecs:
        if merged and by_angle(merged[-1], v) == 0:
            merged[-1] = (merged[-1][0] + v[0], merged[-1][1] + v[1])
        else:
            merged.append(v)
    out, x, y = [], 0, 0
    for dx, dy in merged:
        out.append((x, y))
        x, y = x + dx, y + dy
    assert (x, y) == (0, 0)
    return out


def valtr(rng: random.Random, n: int, r: int) -> list[Point]:
    def components() -> list[int]:
        vals = sorted(rng.sample(range(r + 1), n))
        lo, hi = vals[0], vals[-1]
        a = b = lo
        out = []
        for v in vals[1:-1]:
            if rng.random() < 0.5:
                out.append(v - a)
                a = v
            else:
                out.append(b - v)
                b = v
        return out + [hi - a, b - hi]

    xs, ys = components(), components()
    rng.shuffle(ys)
    return from_vectors(list(zip(xs, ys)))


def circle_poly(n: int, rx: int, ry: int) -> list[Point]:
    pts = set()
    for i in range(n):
        t = 2 * math.pi * i / n
        pts.add((round(rx * math.cos(t)), round(ry * math.sin(t))))
    return strict_hull(list(pts))


def fit(poly: list[Point], rng: random.Random, scale: int = 1) -> list[Point]:
    poly = [(x * scale, y * scale) for x, y in poly]
    x0, x1 = min(p[0] for p in poly), max(p[0] for p in poly)
    y0, y1 = min(p[1] for p in poly), max(p[1] for p in poly)
    assert x1 - x0 <= 2 * LIM and y1 - y0 <= 2 * LIM
    sx = rng.randint(-LIM - x0, LIM - x1)
    sy = rng.randint(-LIM - y0, LIM - y1)
    poly = [(x + sx, y + sy) for x, y in poly]
    k = rng.randrange(len(poly))
    return poly[k:] + poly[:k]


def centroid(poly: list[Point]) -> Point:
    return (sum(p[0] for p in poly) // len(poly), sum(p[1] for p in poly) // len(poly))


def shrink(poly: list[Point], m: int) -> list[Point]:
    """中心へ 1/2 に縮めた、A の頂点の抜き出し。頂点は A の内側 (凸包の内側) に厳密に入る。"""
    n = len(poly)
    c = centroid(poly)
    step = max(1, n // m)
    picked = poly[::step][:m]
    out = []
    for x, y in picked:
        out.append((c[0] + (x - c[0]) // 2, c[1] + (y - c[1]) // 2))
    return out


def star(center: Point, rmin: int, rmax: int, m: int, rng: random.Random) -> list[Point]:
    """中心のまわりに角度の順で並べた点。中心から見て星形なので単純な多角形になる。"""
    angles = sorted(rng.uniform(0, 2 * math.pi) for _ in range(m))
    pts = set()
    for t in angles:
        r = rng.randint(rmin, rmax)
        pts.add((center[0] + round(r * math.cos(t)), center[1] + round(r * math.sin(t))))
    return sorted(pts, key=functools.cmp_to_key(by_angle_around(center)))


def by_angle_around(center: Point):
    def cmp(a: Point, b: Point) -> int:
        return by_angle((a[0] - center[0], a[1] - center[1]), (b[0] - center[0], b[1] - center[1]))

    return cmp


def in_range(p: Point) -> bool:
    return -LIM <= p[0] <= LIM and -LIM <= p[1] <= LIM


def clockwise(poly: list[Point]) -> list[Point]:
    """反時計回りの並びを時計回りにする (元の問題の向き)。"""
    return list(reversed(poly))


def is_simple(poly: list[Point]) -> bool:
    """小さい多角形が単純か (隣り合う辺どうしの交わりだけを見る)。"""
    n = len(poly)
    if len(set(poly)) != n:
        return False
    for i in range(n):
        a, b = poly[i], poly[(i + 1) % n]
        for j in range(i + 2, n):
            if i == 0 and j == n - 1:
                continue
            c, d = poly[j], poly[(j + 1) % n]
            if segments_intersect(a, b, c, d):
                return False
    return True


def segments_intersect(a: Point, b: Point, c: Point, d: Point) -> bool:
    def orient(p: Point, q: Point, r: Point) -> int:
        v = cross(p, q, r)
        return (v > 0) - (v < 0)

    o1, o2, o3, o4 = orient(a, b, c), orient(a, b, d), orient(c, d, a), orient(c, d, b)
    if o1 != o2 and o3 != o4:
        return True
    return False


def make(seed: int) -> tuple[list[Point], list[Point]]:
    rng = random.Random(seed * 1_000_003 + 71)
    if seed == 0:
        a = [(0, 0), (10, 0), (0, 10)]
        b = [(1, 1), (2, 1), (1, 2)]
    elif seed == 1:
        a = [(0, 0), (10, 0), (0, 10)]
        b = [(5, 5), (2, 2), (2, 1)]  # (5, 5) は辺の上
    elif seed == 2:
        a = [(0, 0), (10, 0), (10, 10), (0, 10)]
        b = [(12, 2), (14, 2), (12, 4)]
    elif seed == 3:
        a = [(0, 0), (10, 0), (10, 10), (0, 10)]
        b = [(2, 2), (4, 2), (3, 4)]
    elif seed in (4, 5):
        a = [(-LIM, -LIM), (LIM, -LIM), (-LIM, LIM)]
        if seed == 4:
            b = [(-LIM + 10, -LIM + 10), (-LIM + 20, -LIM + 10), (-LIM + 10, -LIM + 20)]
        else:
            b = [(0, 0), (10, 10), (10, 20)]  # (0, 0) は斜辺の上
    elif seed == 6:
        a = fit(valtr(rng, 1000, 2 * LIM), rng)
        b = shrink(a, 500)
    elif seed == 7:
        a = fit(circle_poly(100000, LIM, LIM), rng)
        b = shrink(a, 20000)
    elif seed == 8:
        a = fit(circle_poly(100000, LIM, LIM), rng)
        b = shrink(a, 20000)
        # 1 つの頂点だけ外へ動かす (ほかは内側)
        b[0] = (b[0][0] * 2, b[0][1] * 2)
    elif seed == 9:
        a = fit(circle_poly(100000, LIM, 10**7), rng)
        b = shrink(a, 5000)
    elif seed == 10:
        a = fit(circle_poly(8, 500, 400), rng)
        c = centroid(a)
        b = star(c, 10, 80, 6, rng)
    elif seed == 11:
        a = fit(circle_poly(8, 500, 400), rng)
        c = centroid(a)
        b = star(c, 10, 600, 6, rng)  # 一部の頂点が外に出る
    elif seed == 12:
        a = [(0, 0), (100, 0), (0, 100)]
        b = [(0, 0), (1, 1), (2, 0)]  # 頂点を共有する
    elif seed == 13:
        a = [(0, 0), (100, 0), (0, 100)]
        b = [(200, 200), (220, 200), (200, 220)]
    elif seed == 14:
        a = fit(valtr(rng, 100000, 2 * LIM), rng)
        b = shrink(a, 20000)
    elif seed == 15:
        a = fit(circle_poly(100000, LIM, LIM), rng)
        step = max(1, len(a) // 20000)
        b = a[::step][:20000]  # A の頂点をそのまま使う (周上の点) → NO
    elif seed == 16:
        a = [(-LIM, -LIM), (LIM, -LIM), (LIM, LIM), (-LIM, LIM)]
        c = (0, 0)
        b = [(c[0] + (x - c[0]) // 2, c[1] + (y - c[1]) // 2) for x, y in a]
        # B の辺の上に共線の頂点を足す
        b = [b[0], ((b[0][0] + b[1][0]) // 2, (b[0][1] + b[1][1]) // 2)] + b[1:]
    elif seed == 17:
        a = fit(circle_poly(50, LIM, 10**8), rng)
        c = centroid(a)
        b = star(c, 1000, 10**7, 32, rng)
    elif seed >= 1000:
        n = rng.randint(3, 10)
        a = strict_hull([(rng.randint(-100, 100), rng.randint(-100, 100)) for _ in range(n)])
        if len(a) < 3:
            a = [(0, 0), (100, 0), (0, 100)]
        c = centroid(a)
        kind = rng.randrange(4)
        if kind == 0:
            b = shrink(a, rng.randint(3, 8))
        elif kind == 1:
            b = shrink(a, rng.randint(3, 8))
            b[0] = (b[0][0] * 3, b[0][1] * 3)
        elif kind == 2:
            b = star(c, 1, 30, rng.randint(3, 7), rng)
        else:
            b = [(rng.randint(-150, 150), rng.randint(-150, 150)) for _ in range(rng.randint(3, 6))]
        if len(b) < 3 or not is_simple(b):
            b = shrink(a, 4)
            if not is_simple(b):
                b = [(0, 0), (5, 0), (0, 5)]
    else:
        raise SystemExit(f"seed {seed} は 0 から 17、または 1000 以上にしてください")
    assert len(a) >= 3 and len(set(a)) == len(a)
    for i in range(len(a)):
        assert cross(a[i], a[(i + 1) % len(a)], a[(i + 2) % len(a)]) > 0, "A は反時計回りの狭義凸"
    assert len(b) >= 3 and len(set(b)) == len(b)
    assert all(in_range(p) for p in a) and all(in_range(p) for p in b)
    assert len(a) <= 100000 and len(b) <= 20000
    return clockwise(a), clockwise(b)


def main() -> None:
    seed = int(sys.argv[1])
    a, b = make(seed)
    out = [f"{len(a)}\n"]
    out += [f"{x} {y}\n" for x, y in a]
    out.append(f"{len(b)}\n")
    out += [f"{x} {y}\n" for x, y in b]
    sys.stdout.write("".join(out))


if __name__ == "__main__":
    main()
