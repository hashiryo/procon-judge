"""abc250-e (Prefix Equality) の入力を作る。N、数列 A と B、クエリの数 Q と x y の組を出す。

seed が 0 から count - 1 までは本番のケース。例の 1 つ、角のケース、N = Q = 2 × 10^5 の入力を並べる。
値の種類が少ないケースは、先頭の集合をビットの組で持って、Yes と No が半々になるようにクエリを選ぶ。
値が全部違うケースは、塊ごとに並べ替えた列で、塊の境目だけが Yes になるようにする。
seed が 1000 以上なら、クエリごとに先頭の集合を作って比べる愚直解で解ける小さい入力を出す (pj testdata crosscheck 用)。
2000 以上なら、同じ愚直解でまだ解ける N = Q = 200 までの入力を出す。
"""

import random
import sys

MAX_NQ = 200000
MAX_V = 10**9

SAMPLES = [
    (5, [1, 2, 3, 4, 5], [1, 2, 2, 4, 3], [(1, 1), (2, 2), (2, 3), (3, 3), (4, 4), (4, 5), (5, 5)]),
]

FIXED = [
    (1, [1], [1], [(1, 1)]),
    (1, [1], [2], [(1, 1)]),
    (2, [1, 2], [2, 1], [(1, 1), (2, 2), (1, 2), (2, 1)]),
    (3, [7, 7, 7], [7, 7, 7], [(1, 1), (1, 3), (3, 2), (2, 3)]),
    (4, [1, 1, 1, 2], [1, 2, 2, 2], [(3, 1), (3, 2), (4, 2), (4, 3), (2, 3)]),
    (2, [1, MAX_V], [MAX_V, 1], [(1, 1), (2, 2), (1, 2), (2, 1)]),
    (5, [1, 2, 3, 4, 5], [5, 4, 3, 2, 1], [(5, 5), (4, 4), (3, 3), (1, 1)]),
    (3, [1, 2, 3], [1, 1, 1], [(1, 1), (1, 2), (2, 1), (3, 3)]),
]


def prefix_masks(seq: list[int], bits: dict[int, int]) -> list[int]:
    out = [0] * (len(seq) + 1)
    cur = 0
    for i, v in enumerate(seq):
        cur |= bits[v]
        out[i + 1] = cur
    return out


def balanced_queries(rng: random.Random, a: list[int], b: list[int], q: int) -> list[tuple[int, int]]:
    """値の種類が少ないときに、Yes と No が半々になるクエリを作る。"""
    n = len(a)
    values = sorted(set(a) | set(b))
    assert len(values) <= 60
    bits = {v: 1 << i for i, v in enumerate(values)}
    ma = prefix_masks(a, bits)
    mb = prefix_masks(b, bits)
    by_mask: dict[int, list[int]] = {}
    for y in range(1, n + 1):
        by_mask.setdefault(mb[y], []).append(y)
    masks = list(by_mask)
    out = []
    for _ in range(q):
        x = rng.randint(1, n)
        m = ma[x]
        if rng.random() < 0.5 and m in by_mask:
            y = rng.choice(by_mask[m])
        elif len(masks) > 1:
            others = [mm for mm in masks if mm != m]
            y = rng.choice(by_mask[rng.choice(others)])
        else:
            y = rng.randint(1, n)
        out.append((x, y))
    return out


def random_universe_case(rng: random.Random, n: int, q: int, universe: list[int]) -> tuple[list[int], list[int], list[tuple[int, int]]]:
    a = [rng.choice(universe) for _ in range(n)]
    b = [rng.choice(universe) for _ in range(n)]
    return a, b, balanced_queries(rng, a, b, q)


def block_queries(rng: random.Random, n: int, q: int, block: int) -> list[tuple[int, int]]:
    boundaries = list(range(block, n + 1, block))
    out = []
    for _ in range(q):
        if rng.random() < 0.5:
            x = rng.choice(boundaries)
            out.append((x, x))
        else:
            x = rng.randint(1, n)
            y = rng.randint(1, n)
            if x == y:
                y = y % n + 1
            out.append((x, y))
    return out


def permutation_block_case(rng: random.Random, n: int, q: int, block: int, large: bool) -> tuple[list[int], list[int], list[tuple[int, int]]]:
    vals = [MAX_V - i for i in range(n)] if large else list(range(1, n + 1))
    a = vals[:]
    rng.shuffle(a)
    b = []
    for s in range(0, n, block):
        blk = a[s:s + block]
        rng.shuffle(blk)
        b += blk
    return a, b, block_queries(rng, n, q, block)


def duplicate_block_case(rng: random.Random, n: int, q: int, block: int) -> tuple[list[int], list[int], list[tuple[int, int]]]:
    a = []
    b = []
    v = 1
    for s in range(0, n, block):
        size = min(block, n - s)
        blk = [v + k // 2 for k in range(size)]
        v += (size + 1) // 2
        a += blk
        bb = blk[:]
        rng.shuffle(bb)
        b += bb
    return a, b, block_queries(rng, n, q, block)


def plan(seed: int, rng: random.Random) -> tuple[list[int], list[int], list[tuple[int, int]]]:
    n = q = MAX_NQ
    if seed == 0:
        return permutation_block_case(rng, n, q, 1000, False)
    if seed == 1:
        return random_universe_case(rng, n, q, list(range(1, 51)))
    if seed == 2:
        return random_universe_case(rng, n, q, [777777777])
    if seed == 3:
        # a と b が同じ列。値が全部違うので、先頭の長さが等しいときだけ集合が等しい。
        a = list(range(1, n + 1))
        rng.shuffle(a)
        b = a[:]
        out = []
        for _ in range(q):
            x = rng.randint(1, n)
            if rng.random() < 0.5:
                out.append((x, x))
            else:
                y = rng.randint(1, n)
                if y == x:
                    y = y % n + 1
                out.append((x, y))
        return a, b, out
    if seed == 4:
        return random_universe_case(rng, n, q, [1, 2])
    if seed == 5:
        return duplicate_block_case(rng, n, q, 1000)
    if seed == 6:
        return permutation_block_case(rng, n, q, 500, True)
    if seed == 7:
        # 値が全部違う列を反転したもの。先頭の長さが違えば必ず No、両方 N なら Yes。
        vals = list(range(1, n + 1))
        rng.shuffle(vals)
        a = vals
        b = vals[::-1]
        out = []
        for _ in range(q):
            if rng.random() < 0.3:
                out.append((n, n))
            else:
                x = rng.randint(1, n - 1)
                y = rng.randint(x + 1, n)
                out.append((x, y))
        return a, b, out
    if seed == 8:
        return random_universe_case(rng, n, q, [1, 2, 3])
    if seed == 9:
        universe = [MAX_V - i for i in range(0, 60)]
        return random_universe_case(rng, n, q, universe)
    if seed == 10:
        a = [1] * n
        b = [1] * (n // 2) + [2] * (n - n // 2)
        return a, b, balanced_queries(rng, a, b, q)
    assert False, seed


def small_case(seed: int, rng: random.Random, limit_n: int) -> tuple[list[int], list[int], list[tuple[int, int]]]:
    n = rng.randint(1, limit_n)
    q = rng.randint(1, limit_n)
    universe = rng.choice([[1, 2], [1, 2, 3], [1, 2, 3, 4, 5], list(range(1, 51))])
    a = [rng.choice(universe) for _ in range(n)]
    b = [rng.choice(universe) for _ in range(n)]
    out = []
    for _ in range(q):
        out.append((rng.randint(1, n), rng.randint(1, n)))
    return a, b, out


def validate(a: list[int], b: list[int], qs: list[tuple[int, int]]) -> None:
    n = len(a)
    assert 1 <= n <= MAX_NQ and len(b) == n
    assert 1 <= len(qs) <= MAX_NQ
    assert all(1 <= v <= MAX_V for v in a + b)
    for x, y in qs:
        assert 1 <= x <= n and 1 <= y <= n


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 2000:
        a, b, qs = small_case(seed, rng, 200)
    elif seed >= 1000:
        a, b, qs = small_case(seed, rng, 10)
    elif seed < len(SAMPLES):
        n, a, b, qs = SAMPLES[seed]
        assert len(a) == n and len(b) == n
    else:
        idx = seed - len(SAMPLES)
        if idx < len(FIXED):
            n, a, b, qs = FIXED[idx]
            assert len(a) == n and len(b) == n
        else:
            a, b, qs = plan(idx - len(FIXED), rng)
    validate(a, b, qs)
    out = [str(len(a)), " ".join(map(str, a)), " ".join(map(str, b)), str(len(qs))]
    out += [f"{x} {y}" for x, y in qs]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
