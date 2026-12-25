#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""abc472-f (Centroid of a Slice) の入力を作る。N Q、N 頂点の座標、Q 行の質問を出す。

制約: 4 <= N <= 3 * 10^4、1 <= Q <= 2 * 10^5、|x_i|, |y_i| <= 5 * 10^5、
頂点は反時計回りの凸多角形 (すべての内角が 180 度未満)、質問の 2 頂点は周上で隣り合わない。
seed が 0 から count - 1 までは本番のケース。例 2 つ、角のケース、制約いっぱいの凸多角形
(円の中の原始ベクトルを角度順に並べて作る) と大きな質問を置く。
seed が 1000 以上なら、部分多角形の頂点を直接たどって靴ひも公式で重心を求める愚直解 (brute.cpp) で
解ける小さな入力を出す (pj testdata crosscheck 用)。
"""

from __future__ import annotations

import math
import random
import sys
from math import gcd

MAX_N = 3 * 10**4
MAX_Q = 2 * 10**5
LIM = 5 * 10**5

# 例 1 と例 2。
SAMPLES = [
    (
        [(4, 1), (1, 3), (-3, 2), (-1, -2), (2, -1)],
        [(2, 4), (5, 3), (1, 4), (4, 2)],
    ),
    (
        [
            (480451, 142016),
            (404696, 274257),
            (7097, 390813),
            (-134582, 195390),
            (-167108, 143104),
            (-359470, -180367),
            (-406293, -273476),
            (74335, -494832),
            (486873, -391664),
            (493159, -292349),
        ],
        [(5, 8), (8, 6), (5, 2), (5, 1), (10, 3), (1, 7), (3, 5), (2, 5), (4, 9), (1, 8)],
    ),
]

# 角のケース。(頂点、質問の列)。
FIXED = [
    # 最大の座標の正方形。対角線で切ると三角形になる。
    (
        [(-500000, -500000), (500000, -500000), (500000, 500000), (-500000, 500000)],
        [(1, 3), (3, 1), (2, 4)],
    ),
    # 細長い四角形。
    ([(0, 0), (500000, 1), (500000, 2), (0, 1)], [(1, 3), (3, 1), (2, 4), (4, 2)]),
    # 原点から遠い小さな正方形。
    (
        [(499990, 499990), (500000, 499990), (500000, 500000), (499990, 500000)],
        [(1, 3), (2, 4), (4, 2)],
    ),
    # 負の側に寄せた 5 角形 (例 1 の形を平行移動したもの)。
    (
        [
            (-499986, -499994),
            (-499989, -499992),
            (-499993, -499993),
            (-499991, -499997),
            (-499988, -499996),
        ],
        [(2, 4), (5, 3), (1, 4)],
    ),
    # 小さな 6 角形。
    ([(0, 0), (1, 0), (2, 1), (2, 2), (1, 3), (0, 2)], [(1, 4), (4, 1), (2, 5), (1, 3)]),
]

# 大きなケース。(半径, 縮尺, 平行移動, 質問の作り方, 質問の数)。頂点は円の中の原始ベクトルから作る。
PLANS = [
    (125, 1, (0, 0), "random", MAX_Q),  # N = 29824
    (125, 1, (104491, 104491), "wrap", MAX_Q),  # 最大の座標が 500000 に届く
    (125, 1, (-104491, -104491), "short", MAX_Q),  # 最小の座標が -500000 に届く
    (100, 2, (0, 0), "opposite", MAX_Q),  # 座標を 2 倍に引き伸ばした楕円形 (N = 19088)
    (60, 1, (0, 0), "random", MAX_Q),  # 中くらいの大きさ (N = 6880)
    (125, 1, (0, 0), "single", 1),  # 質問が 1 つだけ
    (45, 1, (0, 0), "wrap", MAX_Q),  # 小さめ (N = 3856)
    ("extreme_square", 0, (0, 0), "repeat", MAX_Q),  # 4 頂点に同じ質問を大量に並べる
    ("thin", 0, (0, 0), "alternate", MAX_Q),  # 細長い四角形に同じ質問を大量に並べる
]

_prim_cache: dict[int, list[tuple[int, int]]] = {}


def primitive_polygon(radius: int) -> list[tuple[int, int]]:
    """円 x^2 + y^2 <= radius^2 の中の原始的な格子ベクトルを角度順に並べ、累積和で凸多角形の頂点を作る。"""
    if radius in _prim_cache:
        return list(_prim_cache[radius])
    vecs = []
    r2 = radius * radius
    for dx in range(-radius, radius + 1):
        for dy in range(-radius, radius + 1):
            if dx == 0 and dy == 0:
                continue
            if dx * dx + dy * dy > r2:
                continue
            if gcd(abs(dx), abs(dy)) != 1:
                continue
            vecs.append((dx, dy))
    vecs.sort(key=lambda v: math.atan2(v[1], v[0]))
    x = y = 0
    pts = []
    for dx, dy in vecs:
        pts.append((x, y))
        x += dx
        y += dy
    assert (x, y) == (0, 0)
    _prim_cache[radius] = pts
    return list(pts)


def transform(ps: list[tuple[int, int]], scale: int, translate: tuple[int, int]) -> list[tuple[int, int]]:
    xs = [p[0] for p in ps]
    ys = [p[1] for p in ps]
    ox = (min(xs) + max(xs)) // 2
    oy = (min(ys) + max(ys)) // 2
    tx, ty = translate
    return [((x - ox) * scale + tx, (y - oy) * scale + ty) for x, y in ps]


def cross(a: tuple[int, int], b: tuple[int, int], c: tuple[int, int]) -> int:
    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])


def is_strictly_convex_ccw(ps: list[tuple[int, int]]) -> bool:
    n = len(ps)
    for i in range(n):
        if cross(ps[i], ps[(i + 1) % n], ps[(i + 2) % n]) <= 0:
            return False
    return True


def convex_hull(pts: list[tuple[int, int]]) -> list[tuple[int, int]]:
    pts = sorted(set(pts))
    if len(pts) <= 1:
        return pts
    lo: list[tuple[int, int]] = []
    for p in pts:
        while len(lo) >= 2 and cross(lo[-2], lo[-1], p) <= 0:
            lo.pop()
        lo.append(p)
    hi: list[tuple[int, int]] = []
    for p in reversed(pts):
        while len(hi) >= 2 and cross(hi[-2], hi[-1], p) <= 0:
            hi.pop()
        hi.append(p)
    return lo[:-1] + hi[:-1]


def make_queries(rng: random.Random, n: int, q: int, mode: str) -> list[tuple[int, int]]:
    out: list[tuple[int, int]] = []
    if mode == "single":
        return [(1, n // 2 + 1)]
    if mode == "repeat":
        pairs = [(1, 3), (3, 1), (2, 4), (4, 2)] if n == 4 else [(1, n // 2 + 1), (n // 2 + 1, 1)]
        return [pairs[i % len(pairs)] for i in range(q)]
    if mode == "alternate":
        pairs = [(1, 3), (3, 1)]
        return [pairs[i % 2] for i in range(q)]
    if mode == "delta2":
        for _ in range(q):
            u = rng.randrange(n)
            v = (u + 2) % n
            out.append((u + 1, v + 1))
        return out
    if mode == "short":
        ds = [d for d in (2, 3, n - 2, n - 3) if 2 <= d <= n - 2]
    elif mode == "opposite":
        ds = [d for d in (n // 2 - 1, n // 2, n // 2 + 1) if 2 <= d <= n - 2]
    else:
        ds = []
    if mode == "wrap":
        for _ in range(q):
            d = rng.randint(2, n - 2)
            u = rng.randrange(n - d, n) if n - d < n else rng.randrange(n)
            v = (u + d) % n
            out.append((u + 1, v + 1))
        return out
    for _ in range(q):
        u = rng.randrange(n)
        d = rng.choice(ds) if ds else rng.randint(2, n - 2)
        v = (u + d) % n
        out.append((u + 1, v + 1))
    return out


def emit(ps: list[tuple[int, int]], qs: list[tuple[int, int]]) -> None:
    n, q = len(ps), len(qs)
    assert 4 <= n <= MAX_N and 1 <= q <= MAX_Q, (n, q)
    for x, y in ps:
        assert -LIM <= x <= LIM and -LIM <= y <= LIM, (x, y)
    assert is_strictly_convex_ccw(ps), "not a strictly convex CCW polygon"
    for u, v in qs:
        assert 1 <= u <= n and 1 <= v <= n and u != v, (u, v)
        d = (v - u) % n
        assert 2 <= d <= n - 2, (n, u, v, d)
    out = [f"{n} {q}"]
    out += [f"{x} {y}" for x, y in ps]
    out += [f"{u} {v}" for u, v in qs]
    sys.stdout.write("\n".join(out) + "\n")


def production_case(seed: int, rng: random.Random) -> tuple[list[tuple[int, int]], list[tuple[int, int]]]:
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        return FIXED[seed]
    radius, scale, translate, mode, q = PLANS[seed - len(FIXED)]
    if radius == "extreme_square":
        ps, qs = FIXED[0]
        return ps, make_queries(rng, len(ps), q, mode)
    if radius == "thin":
        ps, qs = FIXED[1]
        return ps, make_queries(rng, len(ps), q, mode)
    ps = transform(primitive_polygon(radius), scale, translate)
    return ps, make_queries(rng, len(ps), q, mode)


def small_case(rng: random.Random) -> tuple[list[tuple[int, int]], list[tuple[int, int]]]:
    while True:
        pts = [(rng.randint(-12, 12), rng.randint(-12, 12)) for _ in range(rng.randint(6, 24))]
        h = convex_hull(pts)
        if 4 <= len(h) <= 9:
            break
    n = len(h)
    q = rng.randint(1, 6)
    qs = []
    for _ in range(q):
        u = rng.randrange(n)
        d = rng.randint(2, n - 2)
        qs.append((u + 1, (u + d) % n + 1))
    return h, qs


def main() -> None:
    seed = int(sys.argv[1])
    if seed >= 1000:
        ps, qs = small_case(random.Random(seed))
    else:
        ps, qs = production_case(seed, random.Random(seed))
    emit(ps, qs)


if __name__ == "__main__":
    main()
