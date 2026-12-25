"""arc017-d (ARCたんクッキー) の入力を作る。N、初期の製造数 a、日数 M と、毎日の t_i l_i r_i を出す。

seed が 0 から count - 1 までは本番のケース。例の 2 つ、角のケース、N = M = 10^5 の盤面を並べる。
大きいケースは、すべての製造数が [1, 10^9] に収まることを確かめられる形で作る。値が真ん中の 4.5e8 から 5.5e8 に収まれば、
1 回の更新の |t| を 4000 以下にしておけば、更新が 10^5 回あっても絶対値の合計は 4e8 以下になり、範囲から出ない。
境界の 1 と 10^9 を使うケースと大きい |t| のケースは、中くらいの大きさにして、値を 1 つずつ追いながら作る。
seed が 1000 以上なら、列を直接書き換える愚直解で解ける小さい入力を出す (pj testdata crosscheck 用)。
2000 以上なら、同じ愚直解でまだ解ける N = 150、M = 300 までの入力を出す。
"""

import math
import random
import sys

MAX_N = 100000
MAX_M = 100000
MAX_A = 10**9

SAMPLES = [
    (4, [6, 3, 38, 49], [(0, 1, 3), (-2, 3, 3), (0, 1, 3), (9, 2, 2), (0, 1, 2), (6, 3, 3), (0, 3, 4)]),
    (3, [1, 3, 17], [(16, 1, 1), (8, 2, 2), (0, 1, 2), (0, 2, 2), (6, 2, 2), (0, 1, 3)]),
]

FIXED = [
    (1, [MAX_A], [(0, 1, 1), (-999999999, 1, 1), (0, 1, 1)]),
    (1, [1], [(999999999, 1, 1), (0, 1, 1)]),
    (1, [5], [(0, 1, 1)]),
    (3, [1, 1, 1], [(0, 1, 3), (5, 2, 2), (0, 1, 3), (0, 2, 2)]),
    (4, [MAX_A] * 4, [(0, 1, 4), (-999999999, 1, 4), (0, 1, 4), (0, 2, 3)]),
    (5, [7] * 5, [(-6, 1, 5), (0, 1, 5), (0, 3, 3)]),
    (2, [6, 10], [(0, 1, 2), (4, 1, 1), (0, 1, 2)]),
    (3, [6, 10, 15], [(0, 1, 3), (0, 1, 2), (0, 2, 3), (0, 1, 1)]),
    (6, [2, 4, 6, 8, 10, 12], [(0, 1, 6), (1, 2, 5), (0, 2, 5), (-1, 2, 5), (0, 1, 6)]),
]

# 真ん中の値から始めて、|t| <= 4000 の更新を 10^5 回まで加える形。範囲 [1, 10^9] から出ない。
SAFE_LO, SAFE_HI, SAFE_T = 450000000, 550000000, 4000


def build_safe(rng: random.Random, n: int, m: int, kind: str) -> tuple[list[int], list[tuple[int, int, int]]]:
    if kind == "same":
        a = [500000000] * n
    elif kind == "alt":
        a = [SAFE_LO if i % 2 == 0 else SAFE_HI for i in range(n)]
    else:
        a = [rng.randint(SAFE_LO, SAFE_HI) for _ in range(n)]
    ops: list[tuple[int, int, int]] = []
    for i in range(m):
        if kind == "query":
            is_query = True
        elif kind == "point":
            is_query = rng.random() < 0.5
        elif kind == "full":
            is_query = rng.random() < 0.5
        elif kind == "short":
            is_query = rng.random() < 0.5
        else:
            is_query = rng.random() < 0.5
        if kind == "full":
            l, r = 1, n
        elif kind == "point" and not is_query:
            l = r = rng.randint(1, n)
        elif kind == "short":
            length = rng.randint(1, min(8, n))
            l = rng.randint(1, n - length + 1)
            r = l + length - 1
        else:
            l = rng.randint(1, n)
            r = rng.randint(1, n)
            if l > r:
                l, r = r, l
        if kind == "query":
            ops.append((0, l, r))
            continue
        if is_query:
            if kind == "full":
                r = l
            ops.append((0, l, r))
        else:
            t = rng.randint(1, SAFE_T)
            if kind == "full":
                t = SAFE_T if i % 2 == 0 else -SAFE_T
            elif rng.random() < 0.5:
                t = -t
            ops.append((t, l, r))
    if not any(t == 0 for t, _, _ in ops):
        ops[-1] = (0, ops[-1][1], ops[-1][2])
    return a, ops


def fibonacci_case(rng: random.Random, n: int, m: int) -> tuple[list[int], list[tuple[int, int, int]]]:
    """隣どうしの差をフィボナッチ数にして、ユークリッドの互除法の回数を増やす。全部クエリにする。"""
    fibs = [1, 1]
    while len(fibs) < 40:
        fibs.append(fibs[-1] + fibs[-2])
    diffs = []
    for i in range(n - 1):
        f = fibs[1 + i % (len(fibs) - 1)]
        diffs.append(f if i % 2 == 0 else -f)
    vals = [0]
    for d in diffs:
        vals.append(vals[-1] + d)
    lo, hi = min(vals), max(vals)
    shift = 1 - lo
    if hi + shift > MAX_A:
        shift = (MAX_A - hi)
    a = [v + shift for v in vals]
    assert 1 <= min(a) and max(a) <= MAX_A
    ops = []
    for _ in range(m):
        l = rng.randint(1, n)
        r = rng.randint(1, n)
        if l > r:
            l, r = r, l
        ops.append((0, l, r))
    return a, ops


def interval_case(rng: random.Random, n: int, m: int) -> tuple[list[int], list[tuple[int, int, int]]]:
    a = [1 if i % 2 == 0 else MAX_A for i in range(n)]
    ops = []
    for _ in range(m):
        l = rng.randint(1, n)
        r = rng.randint(1, n)
        if l > r:
            l, r = r, l
        if rng.random() < 0.3:
            l = r = rng.randint(1, n)
        ops.append((0, l, r))
    return a, ops


def tracked_ops(
    rng: random.Random, a: list[int], m: int, mode: str
) -> tuple[list[int], list[tuple[int, int, int]]]:
    """値を 1 つずつ更新しながら、[1, 10^9] から出ない範囲で |t| を選ぶ。中くらいの大きさ用。"""
    cur = a[:]
    n = len(cur)
    ops: list[tuple[int, int, int]] = []
    for _ in range(m):
        l = rng.randint(1, n)
        r = rng.randint(1, n)
        if l > r:
            l, r = r, l
        if mode == "boundary" and rng.random() < 0.5:
            l = rng.choice([1, n])
            r = l
        is_query = rng.random() < 0.45
        if not is_query:
            lo = min(cur[l - 1:r])
            hi = max(cur[l - 1:r])
            low = max(1 - lo, -(MAX_A - 1))
            high = min(MAX_A - hi, MAX_A - 1)
            if low < 0 < high:
                if mode == "large":
                    t = rng.choice([low, high])
                else:
                    t = rng.randint(low, high)
                if t == 0:
                    t = rng.choice([low, high])
                if t == 0:
                    is_query = True
                else:
                    for j in range(l - 1, r):
                        cur[j] += t
                    ops.append((t, l, r))
            elif low < high:
                t = rng.randint(low, high)
                if t == 0:
                    t = low if low != 0 else high
                for j in range(l - 1, r):
                    cur[j] += t
                ops.append((t, l, r))
            else:
                is_query = True
        if is_query:
            if mode == "boundary" and rng.random() < 0.5:
                l = rng.randint(1, n)
                r = rng.randint(1, n)
                if l > r:
                    l, r = r, l
            ops.append((0, l, r))
    if not any(t == 0 for t, _, _ in ops):
        ops[-1] = (0, ops[-1][1], ops[-1][2])
    return a, ops


def main_case(seed: int, rng: random.Random) -> tuple[list[int], list[tuple[int, int, int]]]:
    if seed == 0:
        return build_safe(rng, MAX_N, MAX_M, "mixed")
    if seed == 1:
        return build_safe(rng, MAX_N, MAX_M, "query")
    if seed == 2:
        return build_safe(rng, MAX_N, MAX_M, "point")
    if seed == 3:
        return build_safe(rng, MAX_N, MAX_M, "full")
    if seed == 4:
        return fibonacci_case(rng, MAX_N, MAX_M)
    if seed == 5:
        return interval_case(rng, MAX_N, MAX_M)
    if seed == 6:
        return build_safe(rng, MAX_N, MAX_M, "short")
    if seed == 7:
        return build_safe(rng, MAX_N, MAX_M, "same")
    if seed == 8:
        n = 2000
        a = [rng.choice([1, 2, MAX_A - 1, MAX_A, 500000000]) for _ in range(n)]
        return tracked_ops(rng, a, 3000, "boundary")
    if seed == 9:
        n = 5000
        a = [rng.randint(1, MAX_A) for _ in range(n)]
        return tracked_ops(rng, a, 3000, "large")
    if seed == 10:
        n = 2000
        a = [rng.randint(1, MAX_A) for _ in range(n)]
        return tracked_ops(rng, a, 3000, "mixed")
    assert False, seed


def small_case(seed: int, rng: random.Random, limit_n: int, limit_m: int, limit_v: int) -> tuple[list[int], list[tuple[int, int, int]]]:
    n = rng.randint(1, limit_n)
    m = rng.randint(1, limit_m)
    a = [rng.randint(1, limit_v) for _ in range(n)]
    return tracked_ops(rng, a, m, "mixed")


def validate(a: list[int], ops: list[tuple[int, int, int]]) -> None:
    n = len(a)
    cur = a[:]
    assert 1 <= n <= MAX_N
    assert 1 <= len(ops) <= MAX_M
    assert all(1 <= v <= MAX_A for v in a)
    assert any(t == 0 for t, _, _ in ops)
    check_bounds = n * len(ops) <= 2_000_000
    for t, l, r in ops:
        assert 1 <= l <= r <= n
        assert -MAX_A < t < MAX_A
        if t != 0 and check_bounds:
            for i in range(l - 1, r):
                cur[i] += t
            assert all(1 <= v <= MAX_A for v in cur[l - 1:r]), (t, l, r)


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 2000:
        a, ops = small_case(seed, rng, 150, 300, 1000)
    elif seed >= 1000:
        a, ops = small_case(seed, rng, 10, 30, 30)
    elif seed < len(SAMPLES):
        n, a, ops = SAMPLES[seed]
        assert len(a) == n
    else:
        idx = seed - len(SAMPLES)
        if idx < len(FIXED):
            n, a, ops = FIXED[idx]
            assert len(a) == n
        else:
            a, ops = main_case(idx - len(FIXED), rng)
    validate(a, ops)
    out = [str(len(a)), " ".join(map(str, a)), str(len(ops))]
    out += [f"{t} {l} {r}" for t, l, r in ops]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
