"""typical90 041 (Piles in AtCoder Farm) の入力を作る。N と N 点の座標 (X_i, Y_i) を出す。

seed が 0 から count - 1 までは本番のケースで、例、角のケース、制約いっぱいの点が並ぶ。
seed が 1000 以上なら、凸包の外接長方形の中の格子点を 1 つずつ数える愚直解で解ける小さい座標の点を出す
(pj testdata crosscheck 用)。2000 以上なら、同じ愚直解でまだ解ける 60 × 60 までの点を出す。
"""

import random
import sys

MAX_N = 10**5
MAX_XY = 10**9

# 例 1〜5。(N, 点 (X, Y) の列)。
SAMPLES = [
    (3, [(1, 4), (6, 1), (5, 8)]),
    (3, [(2, 2), (2, 3), (3, 2)]),
    (3, [(2, 39), (39, 35), (17, 5)]),
    (
        10,
        [(72, 7), (54, 25), (97, 48), (37, 47), (34, 54), (4, 16), (62, 1), (59, 22), (99, 73), (34, 75)],
    ),
    (
        30,
        [
            (878317816, 654163251),
            (686185971, 65193664),
            (421988001, 893301255),
            (337790787, 848308131),
            (116633641, 453711858),
            (147679897, 275450390),
            (871549713, 368160131),
            (945135251, 515070794),
            (113677189, 553747963),
            (648722370, 798825746),
            (334960984, 163211483),
            (477414168, 849868430),
            (46724716, 593116536),
            (424597820, 84043071),
            (456749260, 981436379),
            (167906984, 546584517),
            (187306934, 201207913),
            (535850448, 43428774),
            (602081737, 111568378),
            (607467836, 80430906),
            (965538187, 537789555),
            (69199019, 485172741),
            (267885487, 934316143),
            (883812229, 276272851),
            (507976072, 19708905),
            (951100460, 639017801),
            (43859603, 556279043),
            (300658736, 79240016),
            (231304846, 220059094),
            (854667690, 399502355),
        ],
    ),
]

# 角のケース。(N, 点 (X, Y) の列)。
FIXED = [
    (3, [(0, 0), (1, 0), (2, 0)]),
    (3, [(0, 0), (0, 500000000), (0, 1000000000)]),
    (3, [(0, 0), (2, 2), (4, 4)]),
    (3, [(0, 0), (1, 0), (0, 1)]),
    (3, [(0, 0), (MAX_XY, 0), (0, MAX_XY)]),
    (4, [(0, 0), (2, 0), (2, 2), (0, 2)]),
    (5, [(0, 0), (1, 0), (2, 0), (2, 2), (0, 2)]),
    (4, [(0, 0), (4, 0), (0, 4), (1, 1)]),
    (8, [(0, 0), (0, 1), (0, 2), (0, 3), (1, 0), (2, 0), (3, 0), (1, 1)]),
    (4, [(0, 0), (100, 0), (100, 100), (50, 50)]),
    (5, [(0, 0), (0, 100000000), (0, 200000000), (0, 300000000), (0, MAX_XY)]),
    (4, [(0, 0), (MAX_XY, 0), (MAX_XY, MAX_XY), (0, MAX_XY)]),
    (4, [(0, 0), (MAX_XY, 0), (MAX_XY, 1), (1, 1)]),
]

# 本番の大きいケース。作り方は make_points の kind で分ける。
PLANS = [
    ("random", 100000, MAX_XY),
    ("random", 100000, 1000),
    ("clustered", 100000),
    ("grid", 250, 400),
    ("parabola", 31623),
    ("rect_boundary", 100000),
    ("three_corners", 100000),
    ("diag_step", 100000, 2),
    ("near_collinear", 100000),
    ("double_parabola", 22000),
]


def distinct_random(rng: random.Random, count: int, xmax: int, ymax: int) -> list[tuple[int, int]]:
    pts: set[tuple[int, int]] = set()
    while len(pts) < count:
        pts.add((rng.randint(0, xmax), rng.randint(0, ymax)))
    return list(pts)


def make_points(kind: str, args: tuple, rng: random.Random) -> list[tuple[int, int]]:
    if kind == "random":
        count, bound = args
        return distinct_random(rng, count, bound, bound)
    if kind == "clustered":
        (count,) = args
        centers = [(rng.randint(0, MAX_XY), rng.randint(0, MAX_XY)) for _ in range(10)]
        pts: set[tuple[int, int]] = set()
        while len(pts) < count:
            cx, cy = rng.choice(centers)
            x = min(max(cx + rng.randint(-5000, 5000), 0), MAX_XY)
            y = min(max(cy + rng.randint(-5000, 5000), 0), MAX_XY)
            pts.add((x, y))
        return list(pts)
    if kind == "grid":
        rows, cols = args
        return [(i, j) for i in range(rows) for j in range(cols)]
    if kind == "parabola":
        (count,) = args
        return [(x, x * x) for x in range(count)]
    if kind == "double_parabola":
        (half,) = args
        return [(x, x * x) for x in range(half + 1)] + [(x, MAX_XY - x * x) for x in range(half + 1)]
    if kind == "rect_boundary":
        (count,) = args
        pts = set()
        while len(pts) < count:
            t = rng.randint(0, MAX_XY)
            edge = rng.randrange(4)
            if edge == 0:
                pts.add((t, 0))
            elif edge == 1:
                pts.add((t, MAX_XY))
            elif edge == 2:
                pts.add((0, t))
            else:
                pts.add((MAX_XY, t))
        return list(pts)
    if kind == "three_corners":
        (count,) = args
        pts = {(0, 0), (MAX_XY, 0), (0, MAX_XY)}
        while len(pts) < count:
            x = rng.randint(1, MAX_XY - 1)
            y = rng.randint(1, MAX_XY - 1 - x)
            pts.add((x, y))
        return list(pts)
    if kind == "diag_step":
        count, step = args
        return [(step * i, step * i) for i in range(count)]
    if kind == "near_collinear":
        (count,) = args
        return [(i, (i * 7) % 3) for i in range(count)]
    raise AssertionError(kind)


def small_case(rng: random.Random, limit: int) -> tuple[int, list[tuple[int, int]]]:
    n = rng.randint(3, 12 if limit <= 20 else 30)
    how = rng.choice(["small", "line", "same_x", "same_y", "edge"])
    if how == "small":
        pts = distinct_random(rng, n, limit, limit)
    elif how == "edge":
        values = sorted({0, 1, 2, limit - 1, limit, *(rng.randint(0, limit) for _ in range(6))})
        pts = set()
        while len(pts) < n:
            pts.add((rng.choice(values), rng.choice(values)))
        pts = list(pts)
    elif how == "line":
        dx = rng.randint(1, 4)
        dy = rng.randint(0, 4)
        if dx == 0 and dy == 0:
            dx = 1
        x0, y0 = rng.randint(0, limit // 2), rng.randint(0, limit // 2)
        pts = []
        k = 0
        while len(pts) < n:
            x, y = x0 + dx * k, y0 + dy * k
            if x <= MAX_XY and y <= MAX_XY:
                pts.append((x, y))
            k += 1
        pts = list(dict.fromkeys(pts))
        if len(pts) < 3:
            pts = distinct_random(rng, n, limit, limit)
    elif how == "same_x":
        x = rng.randint(0, limit)
        ys = rng.sample(range(limit + 1), n) if limit + 1 >= n else None
        pts = [(x, y) for y in ys] if ys is not None else distinct_random(rng, n, limit, limit)
    elif how == "same_y":
        y = rng.randint(0, limit)
        xs = rng.sample(range(limit + 1), n) if limit + 1 >= n else None
        pts = [(x, y) for x in xs] if xs is not None else distinct_random(rng, n, limit, limit)
    else:
        pts = distinct_random(rng, n, MAX_XY, MAX_XY)
    rng.shuffle(pts)
    return len(pts), pts


def case_for(seed: int, rng: random.Random) -> tuple[int, list[tuple[int, int]]]:
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        return FIXED[seed]
    seed -= len(FIXED)
    kind = PLANS[seed][0]
    args = PLANS[seed][1:]
    pts = make_points(kind, args, rng)
    return len(pts), pts


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 2000:
        n, pts = small_case(rng, 60)
    elif seed >= 1000:
        n, pts = small_case(rng, 20)
    else:
        n, pts = case_for(seed, rng)
    assert 3 <= n <= MAX_N and len(pts) == n
    assert len(set(pts)) == n
    for x, y in pts:
        assert 0 <= x <= MAX_XY and 0 <= y <= MAX_XY
    out = [str(n)]
    out.extend(f"{x} {y}" for x, y in pts)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
