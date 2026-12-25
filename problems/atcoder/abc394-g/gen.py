"""abc394-g (Dense Buildings) の入力を作る。H W、H 行 W 列の F、Q、Q 行の質問 (A B Y C D Z) を出す。

seed が 0 から count - 1 までは本番のケースで、例、角のケース、制約いっぱいの街が並ぶ。
seed が 1000 以上なら、階 t を二分探索し、F >= t の区画だけを通って始点から終点へ着けるかを幅優先で
確かめる愚直解で解ける小さい街を出す (pj testdata crosscheck 用)。
2000 以上なら、同じ愚直解でまだ解ける 15 × 15 までの街を出す。
"""

import random
import sys

MAX_HW = 500
MAX_F = 10**6
MAX_Q = 2 * 10**5

# 例 1。
SAMPLES = [
    (3, 3, [12, 10, 6, 1, 1, 3, 8, 6, 7], [(1, 1, 10, 3, 1, 6), (1, 1, 6, 1, 2, 4)]),
]

# 角のケース。(H, W, F, 質問)。
FIXED = [
    (1, 2, [1, 1], [(1, 1, 1, 1, 2, 1)]),
    (1, 2, [MAX_F, MAX_F], [(1, 1, MAX_F, 1, 2, MAX_F), (1, 1, 1, 1, 2, MAX_F)]),
    (2, 2, [MAX_F] * 4, [(1, 1, 1, 2, 2, MAX_F), (2, 1, 500000, 1, 2, 500000), (1, 1, 7, 1, 1, 3)]),
    (1, 3, [MAX_F, 1, MAX_F], [(1, 1, MAX_F, 1, 3, MAX_F), (1, 1, MAX_F, 1, 3, 1)]),
    (3, 1, [1, 2, 3], [(1, 1, 1, 3, 1, 3), (2, 1, 2, 1, 1, 1)]),
    (2, 3, [1] * 6, [(1, 1, 1, 2, 3, 1), (2, 1, 1, 1, 1, 1), (1, 2, 1, 1, 3, 1)]),
    (2, 3, [1, 2, 3, 3, 2, 1], [(1, 1, 1, 2, 3, 1), (1, 2, 2, 2, 2, 2), (1, 3, 3, 1, 1, 1)]),
    (1, MAX_HW, list(range(1, MAX_HW + 1)), [(1, 1, 1, 1, MAX_HW, MAX_HW), (1, 250, 200, 1, 1, 1)]),
    (MAX_HW, 1, list(range(1, MAX_HW + 1)), [(1, 1, 1, MAX_HW, 1, MAX_HW), (250, 1, 100, 1, 1, 1)]),
]

# 本番の大きいケース。(H, W, Q, F の作り方, 質問の作り方)。
PLANS = [
    (MAX_HW, MAX_HW, MAX_Q, "rand_max", "any"),
    (MAX_HW, MAX_HW, MAX_Q, "rand_small", "any"),
    (MAX_HW, MAX_HW, MAX_Q, "all_max", "any"),
    (MAX_HW, MAX_HW, MAX_Q, "all_min", "any"),
    (MAX_HW, MAX_HW, MAX_Q, "snake", "any"),
    (MAX_HW, MAX_HW, MAX_Q, "gradient", "any"),
    (MAX_HW, MAX_HW, MAX_Q, "checker", "any"),
    (MAX_HW, MAX_HW, MAX_Q, "few", "any"),
    (MAX_HW, MAX_HW, MAX_Q, "rand_max", "same"),
    (MAX_HW, MAX_HW, MAX_Q, "one_low", "any"),
    (MAX_HW, MAX_HW, MAX_Q, "rand_max", "corner"),
    (MAX_HW, 2, 100000, "rand_max", "any"),
    (2, MAX_HW, 100000, "rand_max", "any"),
    (1, 2, MAX_Q, "all_max", "any"),
]


def floors_for(mode: str, h: int, w: int, rng: random.Random) -> list[int]:
    n = h * w
    if mode == "all_max":
        return [MAX_F] * n
    if mode == "all_min":
        return [1] * n
    if mode == "rand_max":
        return [rng.randint(1, MAX_F) for _ in range(n)]
    if mode == "rand_small":
        return [rng.randint(1, 3) for _ in range(n)]
    if mode == "few":
        return [rng.choice((1, 2, 5, 1000, MAX_F)) for _ in range(n)]
    if mode == "checker":
        return [MAX_F if (i // w + i % w) % 2 == 0 else 1 for i in range(n)]
    if mode == "snake":
        # 蛇の順に 1 ずつ下がる値。重い辺から併合すると 1 区画ずつ繋がり、再構成木が深い鎖になる。
        out = [0] * n
        k = 0
        for r in range(h):
            cols = range(w) if r % 2 == 0 else range(w - 1, -1, -1)
            for c in cols:
                out[r * w + c] = n - k
                k += 1
        return out
    if mode == "gradient":
        return [i % MAX_F + 1 for i in range(n)]
    if mode == "one_low":
        out = [MAX_F] * n
        out[(h // 2) * w + w // 2] = 1
        return out
    raise AssertionError(mode)


def make_queries(rng: random.Random, h: int, w: int, f: list[int], q: int, mode: str) -> list[tuple[int, ...]]:
    n = h * w
    qs = []
    for _ in range(q):
        kind = mode
        if mode == "corner":
            kind = "corner"
        if kind == "same":
            while True:
                i = rng.randrange(n)
                if f[i] >= 2:
                    y = rng.randint(1, f[i])
                    z = rng.randint(1, f[i])
                    if y != z:
                        qs.append((i // w + 1, i % w + 1, y, i // w + 1, i % w + 1, z))
                        break
        elif kind == "corner":
            while True:
                i = rng.choice([0, w - 1, (h - 1) * w, h * w - 1])
                j = rng.choice([0, w - 1, (h - 1) * w, h * w - 1])
                y = rng.choice([1, f[i]])
                z = rng.choice([1, f[j]])
                if i != j or y != z:
                    qs.append((i // w + 1, i % w + 1, y, j // w + 1, j % w + 1, z))
                    break
        else:
            while True:
                i = rng.randrange(n)
                j = rng.randrange(n)
                y = rng.randint(1, f[i])
                z = rng.randint(1, f[j])
                if i != j or y != z:
                    qs.append((i // w + 1, i % w + 1, y, j // w + 1, j % w + 1, z))
                    break
    return qs


def small_case(rng: random.Random, hmax: int) -> tuple[int, int, list[int], list[tuple[int, ...]]]:
    while True:
        h = rng.randint(1, hmax)
        w = rng.randint(1, hmax)
        if h * w >= 2:
            break
    n = h * w
    how = rng.choice(["small", "big", "few"])
    if how == "small":
        f = [rng.randint(1, 4) for _ in range(n)]
    elif how == "big":
        f = [rng.randint(1, MAX_F) for _ in range(n)]
    else:
        f = [rng.choice([1, 2, 1000, MAX_F]) for _ in range(n)]
    q = rng.randint(1, 5 if hmax <= 4 else 10)
    qs = []
    for _ in range(q):
        if rng.random() < 0.25 and max(f) >= 2:
            while True:
                i = rng.randrange(n)
                if f[i] >= 2:
                    y = rng.randint(1, f[i])
                    z = rng.randint(1, f[i])
                    if y != z:
                        qs.append((i // w + 1, i % w + 1, y, i // w + 1, i % w + 1, z))
                        break
        else:
            while True:
                i = rng.randrange(n)
                j = rng.randrange(n)
                y = rng.randint(1, f[i])
                z = rng.randint(1, f[j])
                if i != j or y != z:
                    qs.append((i // w + 1, i % w + 1, y, j // w + 1, j % w + 1, z))
                    break
    return h, w, f, qs


def case_for(seed: int, rng: random.Random) -> tuple[int, int, list[int], list[tuple[int, ...]]]:
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        return FIXED[seed]
    seed -= len(FIXED)
    h, w, q, floor_mode, query_mode = PLANS[seed]
    f = floors_for(floor_mode, h, w, rng)
    qs = make_queries(rng, h, w, f, q, query_mode)
    return h, w, f, qs


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 2000:
        h, w, f, qs = small_case(rng, 15)
    elif seed >= 1000:
        h, w, f, qs = small_case(rng, 4)
    else:
        h, w, f, qs = case_for(seed, rng)
    assert 1 <= h <= MAX_HW and 1 <= w <= MAX_HW and h * w >= 2
    assert len(f) == h * w and all(1 <= v <= MAX_F for v in f)
    assert 1 <= len(qs) <= MAX_Q
    for a, b, y, c, d, z in qs:
        assert 1 <= a <= h and 1 <= b <= w and 1 <= c <= h and 1 <= d <= w
        assert 1 <= y <= f[(a - 1) * w + b - 1] and 1 <= z <= f[(c - 1) * w + d - 1]
        assert (a, b, y) != (c, d, z)
    out = [f"{h} {w}"]
    for r in range(h):
        out.append(" ".join(map(str, f[r * w:(r + 1) * w])))
    out.append(str(len(qs)))
    out.extend(" ".join(map(str, q)) for q in qs)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
