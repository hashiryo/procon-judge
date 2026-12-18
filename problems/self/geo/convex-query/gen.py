#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/geo/convex-query の入力を作る。

1 行目に N、続けて凸多角形の頂点 (反時計回り、狭義凸、整数、|座標| <= 10^9)、
そのあとに Q と Q 行の問い合わせを出す。問い合わせは 3 種類で、行の先頭が種類。
  1 x y    点 (x, y) の内外
  2 dx dy  方向 (dx, dy) との内積の最大
  3 x y    外の点 (x, y) から引いた接線の接点

seed 0 から 19 は本番のケース。0 は三角形、1 は軸に平行な辺を持つ正方形 (接線が辺に重なる点を入れる)、
2 は座標 ±10^9 の三角形 (外積が 8 × 10^18 に達する)、3 は細長い多角形 (1000 : 1)、4 は小さい乱択の凸包、
5 から 7 は円に近い多角形で問い合わせを増やす (N = 1000 で Q = 3000、N = 2000 で Q = 5 × 10^4)、
8 から 12 は大きい多角形 (Valtr と円、N = 2 × 10^5 と 10^5、Q = 1 から 800)、
13 と 14 は小さい多角形に問い合わせを大量に付ける (N = 3 で Q = 2 × 10^4)、
15 は Valtr の多角形で Q = 400、16 と 17 は N = 500 と 400 で問い合わせを制約いっぱい (Q = 2 × 10^5) にし、
18 は接線だけ、19 は N = 2 × 10^5 で問い合わせ 2 つ。

点は、頂点、辺の上の格子点、辺の延長線の上の点、対角線の上の点 (周上の内)、内側、外側、
外接する長方形の外を混ぜる。接線の点は、辺の延長線の上 (接線が辺に重なる) と、外接する長方形の外から選ぶ。
seed 1000 以上は、愚直解 (brute.hpp) が O(N^2 Q) で解ける小さい入力を出す (pj testdata crosscheck 用)。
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
    """反時計回りの凸包。辺の途中の点は入れない。"""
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
    """和が 0 のベクトルを角度の順に並べて繋ぐ。同じ向きのものは 1 本にまとめる。"""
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
    """[0, r] の 2 乗に入る、頂点が n 以下のランダムな狭義凸多角形 (Valtr の方法)。"""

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


def circle_poly(n: int, rx: int, ry: int, rng: random.Random | None = None, jitter: int = 0) -> list[Point]:
    """円 (楕円) の上の点を整数に丸めた狭義凸多角形。jitter を付けたら凸包を取る。"""
    pts = set()
    for i in range(n):
        t = 2 * math.pi * i / n
        x = round(rx * math.cos(t))
        y = round(ry * math.sin(t))
        if rng is not None and jitter:
            x += rng.randint(-jitter, jitter)
            y += rng.randint(-jitter, jitter)
        pts.add((x, y))
    return strict_hull(list(pts))


def fit(poly: list[Point], rng: random.Random) -> list[Point]:
    """[-10^9, 10^9] の 2 乗の中へ動かし、頂点の並びの始まりを回す。"""
    x0, x1 = min(p[0] for p in poly), max(p[0] for p in poly)
    y0, y1 = min(p[1] for p in poly), max(p[1] for p in poly)
    sx = rng.randint(-LIM - x0, LIM - x1)
    sy = rng.randint(-LIM - y0, LIM - y1)
    poly = [(x + sx, y + sy) for x, y in poly]
    k = rng.randrange(len(poly))
    return poly[k:] + poly[:k]


def in_range(p: Point) -> bool:
    return -LIM <= p[0] <= LIM and -LIM <= p[1] <= LIM


def edge_step(poly: list[Point], i: int) -> tuple[Point, Point, int]:
    n = len(poly)
    a, b = poly[i], poly[(i + 1) % n]
    dx, dy = b[0] - a[0], b[1] - a[1]
    return a, (dx, dy), math.gcd(dx, dy)


def edge_point(poly: list[Point], i: int, k: int) -> Point:
    a, (dx, dy), g = edge_step(poly, i)
    return (a[0] + dx // g * k, a[1] + dy // g * k)


def bbox(poly: list[Point]) -> tuple[int, int, int, int]:
    return min(p[0] for p in poly), max(p[0] for p in poly), min(p[1] for p in poly), max(p[1] for p in poly)


def outside_point(poly: list[Point], rng: random.Random, box: tuple[int, int, int, int]) -> Point:
    """多角形の外の点。外接する長方形の外か、辺の外側へ延ばした点 (多角形の外であることは確か)。"""
    n = len(poly)
    x0, x1, y0, y1 = box
    sides = []
    if x1 < LIM:
        sides.append(0)
    if x0 > -LIM:
        sides.append(1)
    if y1 < LIM:
        sides.append(2)
    if y0 > -LIM:
        sides.append(3)
    if sides:
        side = rng.choice(sides)
        if side == 0:
            return (rng.randint(x1 + 1, LIM), rng.randint(-LIM, LIM))
        if side == 1:
            return (rng.randint(-LIM, x0 - 1), rng.randint(-LIM, LIM))
        if side == 2:
            return (rng.randint(-LIM, LIM), rng.randint(y1 + 1, LIM))
        return (rng.randint(-LIM, LIM), rng.randint(-LIM, y0 - 1))
    # 全部の側に余白が無いときは、辺の外側へ延ばす。多角形は直線の片側にしかないので外になる。
    for _ in range(30):
        i = rng.randrange(n)
        a, b = poly[i], poly[(i + 1) % n]
        p = (a[0] * 2 - b[0], a[1] * 2 - b[1])
        if in_range(p):
            return p
    a, b = poly[0], poly[1 % n]
    p = (a[0] * 2 - b[0], a[1] * 2 - b[1])
    assert in_range(p), "outside point"
    return p


def where_queries(poly: list[Point], rng: random.Random, count: int) -> list[tuple[int, int, int]]:
    n = len(poly)
    out: list[tuple[int, int, int]] = []
    box = bbox(poly)
    x0, x1, y0, y1 = box
    tries = 0
    while len(out) < count:
        tries += 1
        kind = tries % 8
        i = rng.randrange(n)
        a, (dx, dy), g = edge_step(poly, i)
        b = poly[(i + 1) % n]
        if kind == 0:
            p = poly[i]
        elif kind == 1 and g > 1:
            p = edge_point(poly, i, rng.randint(1, g - 1))
        elif kind == 2:
            p = rng.choice([(a[0] * 2 - b[0], a[1] * 2 - b[1]), (b[0] * 2 - a[0], b[1] * 2 - a[1])])
        elif kind == 3:
            j = rng.randrange(2, n)
            s = poly[0][0] + poly[j][0], poly[0][1] + poly[j][1]
            p = (s[0] // 2, s[1] // 2)
        elif kind == 4:
            # 2 頂点の平均 (格子点になるとは限らないが、内側の点)
            j = rng.randrange(n)
            p = ((poly[i][0] + poly[j][0]) // 2, (poly[i][1] + poly[j][1]) // 2)
        elif kind == 5:
            p = (rng.randint(x0, x1), rng.randint(y0, y1))
        elif kind == 6:
            p = (rng.randint(-LIM, LIM), rng.randint(-LIM, LIM))
        else:
            p = outside_point(poly, rng, box)
        if in_range(p):
            out.append((1, p[0], p[1]))
    return out


def extreme_queries(poly: list[Point], rng: random.Random, count: int) -> list[tuple[int, int, int]]:
    n = len(poly)
    out: list[tuple[int, int, int]] = []
    while len(out) < count:
        kind = len(out) % 5
        i = rng.randrange(n)
        _, (dx, dy), g = edge_step(poly, i)
        if kind == 0:
            d = (dy // g, -dx // g)  # 辺に直交する向き (同じ値が 2 頂点以上で続く)
        elif kind == 1:
            d = rng.choice([(1, 0), (0, 1), (-1, 0), (0, -1)])
        elif kind == 2:
            d = (0, 0)
        elif kind == 3:
            d = poly[i]
        else:
            d = (rng.randint(-LIM, LIM), rng.randint(-LIM, LIM))
        if abs(d[0]) <= LIM and abs(d[1]) <= LIM:
            out.append((2, d[0], d[1]))
    return out


def tangent_queries(poly: list[Point], rng: random.Random, count: int) -> list[tuple[int, int, int]]:
    n = len(poly)
    out: list[tuple[int, int, int]] = []
    box = bbox(poly)
    while len(out) < count:
        kind = len(out) % 3
        if kind == 0:
            # 辺の延長線の上 (接線が辺に重なる)。多角形の外。
            i = rng.randrange(n)
            a = poly[i]
            b = poly[(i + 1) % n]
            t = rng.choice([2, 3, -1])
            p = (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
        else:
            p = outside_point(poly, rng, box)
        if in_range(p):
            out.append((3, p[0], p[1]))
    return out


def mixed(poly: list[Point], rng: random.Random, q: int, weights: tuple[int, int, int] = (1, 1, 1)) -> list[tuple[int, int, int]]:
    w1, w2, w3 = weights
    total = w1 + w2 + w3
    c1 = q * w1 // total
    c2 = q * w2 // total
    c3 = q - c1 - c2
    qs = where_queries(poly, rng, c1) + extreme_queries(poly, rng, c2) + tangent_queries(poly, rng, c3)
    rng.shuffle(qs)
    return qs


def verify_for_brute(poly: list[Point], qs: list[tuple[int, int, int]]) -> None:
    """crosscheck 用の小さい入力の前提 (接線の点が外、多角形が狭義凸) を確かめる。"""
    n = len(poly)
    assert n >= 3
    for i in range(n):
        assert cross(poly[i], poly[(i + 1) % n], poly[(i + 2) % n]) > 0, "strict convex"
    for typ, x, y in qs:
        if typ != 3:
            continue
        ok = True
        for i in range(n):
            a = poly[i][0] - x, poly[i][1] - y
            b = poly[(i + 1) % n][0] - x, poly[(i + 1) % n][1] - y
            if a[0] * b[1] - a[1] * b[0] < 0:
                ok = False
                break
        assert not ok, "tangent point must be outside"


def make(seed: int) -> tuple[list[Point], list[tuple[int, int, int]]]:
    rng = random.Random(seed * 1_000_003 + 41)
    if seed == 0:
        poly = [(0, 0), (10, 0), (0, 10)]
        qs = [
            (1, 0, 0), (1, 5, 0), (1, 0, 5), (1, 5, 5), (1, 3, 3), (1, 4, 4), (1, 20, 20), (1, -1, -1),
            (2, 1, 0), (2, 0, 1), (2, 1, 1), (2, 0, 0),
            (3, 30, 30), (3, -10, 5), (3, 20, -5),
        ]
    elif seed == 1:
        poly = [(0, 0), (6, 0), (6, 6), (0, 6)]
        qs = [
            (1, 0, 0), (1, 3, 0), (1, 6, 3), (1, 3, 3), (1, 0, 3), (1, 9, 3), (1, 3, 9), (1, -3, 3), (1, 12, 12),
            (2, 0, 1), (2, 1, 0), (2, 1, 1), (2, -1, 1),
            (3, 9, 3), (3, 6, 12), (3, -5, 3), (3, 3, 9), (3, 12, 12),
        ]
    elif seed == 2:
        poly = [(-LIM, -LIM), (LIM, -LIM), (-LIM, LIM)]
        qs = [
            (1, -LIM, -LIM), (1, 0, -LIM), (1, -LIM, 0), (1, 0, 0), (1, 1, -1), (1, LIM, LIM), (1, LIM, -LIM),
            (2, 1, 0), (2, 1, -1), (2, 0, -1), (2, LIM, 0),
            (3, LIM, LIM), (3, LIM, LIM - 1), (3, -LIM + 1, LIM),
        ]
    elif seed == 3:
        poly = circle_poly(12, LIM, 10**6)
        poly = fit(poly, rng)
        qs = mixed(poly, rng, 200)
    elif seed == 4:
        poly = circle_poly(64, 500, 400, rng, jitter=20)
        qs = mixed(poly, rng, 300)
    elif seed == 5:
        poly = circle_poly(1000, LIM, LIM)
        poly = fit(poly, rng)
        qs = mixed(poly, rng, 3000)
    elif seed == 6:
        poly = circle_poly(2000, LIM, LIM)
        poly = fit(poly, rng)
        qs = mixed(poly, rng, 50000)
    elif seed == 7:
        poly = circle_poly(200000, LIM, LIM)
        poly = fit(poly, rng)
        qs = mixed(poly, rng, 800)
    elif seed == 8:
        poly = fit(valtr(rng, 200000, 2 * LIM), rng)
        qs = extreme_queries(poly, rng, 1)
    elif seed == 9:
        poly = circle_poly(200000, LIM, LIM)
        poly = fit(poly, rng)
        qs = where_queries(poly, rng, 800) + mixed(poly, rng, 50)
        rng.shuffle(qs)
    elif seed == 10:
        poly = circle_poly(200000, LIM, LIM)
        poly = fit(poly, rng)
        qs = extreme_queries(poly, rng, 800)
    elif seed == 11:
        poly = circle_poly(200000, LIM, LIM)
        poly = fit(poly, rng)
        qs = tangent_queries(poly, rng, 800)
    elif seed == 12:
        poly = circle_poly(100000, LIM, 10**7)
        poly = fit(poly, rng)
        qs = mixed(poly, rng, 800)
    elif seed == 13:
        poly = [(0, 0), (100, 0), (0, 100)]
        qs = mixed(poly, rng, 20000)
    elif seed == 14:
        poly = circle_poly(5, 1000, 1000)
        poly = fit(poly, rng)
        qs = mixed(poly, rng, 1000)
    elif seed == 15:
        poly = fit(valtr(rng, 200000, 2 * LIM), rng)
        qs = mixed(poly, rng, 400)
    elif seed == 16:
        poly = circle_poly(500, LIM, LIM)
        poly = fit(poly, rng)
        qs = where_queries(poly, rng, 200000)
    elif seed == 17:
        poly = circle_poly(400, LIM, LIM)
        poly = fit(poly, rng)
        qs = extreme_queries(poly, rng, 200000)
    elif seed == 18:
        poly = circle_poly(1000, LIM, LIM)
        poly = fit(poly, rng)
        qs = tangent_queries(poly, rng, 50000)
    elif seed == 19:
        poly = circle_poly(200000, LIM, LIM)
        poly = fit(poly, rng)
        qs = [(1, poly[0][0], poly[0][1]), (3, poly[1][0] * 3 - poly[0][0] * 2, poly[1][1] * 3 - poly[0][1] * 2)]
        qs = [q for q in qs if in_range(q[1:])]
    elif seed >= 1000:
        n = rng.randint(3, 10)
        poly = circle_poly(n, rng.randint(20, 100), rng.randint(20, 100), rng, jitter=5)
        if len(poly) < 3:
            poly = [(0, 0), (50, 0), (0, 50)]
        qs = mixed(poly, rng, rng.randint(3, 20))
        verify_for_brute(poly, qs)
    else:
        raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")
    assert len(poly) >= 3
    for i in range(len(poly)):
        assert cross(poly[i], poly[(i + 1) % len(poly)], poly[(i + 2) % len(poly)]) > 0
    if seed >= 1000 or len(poly) * len(qs) <= 2_000_000:
        verify_for_brute(poly, qs)
    return poly, qs


def main() -> None:
    seed = int(sys.argv[1])
    poly, qs = make(seed)
    out = [f"{len(poly)}\n"]
    out += [f"{x} {y}\n" for x, y in poly]
    out.append(f"{len(qs)}\n")
    out += [f"{t} {a} {b}\n" for t, a, b in qs]
    sys.stdout.write("".join(out))


if __name__ == "__main__":
    main()
