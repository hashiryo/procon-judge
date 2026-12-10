"""atcoder-dwango2016qual-e (花火) の入力を作る。N L と、N 行の t_i P_i を出す。

ニワンゴくんは時刻 0 に座標 0 から出発し、位置 0 から L の間を、時刻とともに減らないように
歩く (引き返さない、止まってよい)。時刻 t_i に位置 P_i で打ち上がる花火を見るときの
|f(t_i) - P_i| の和を最小にする。f は実数の値でよいが、最適値は整数になる。
1 <= N <= 10^5、1 <= L <= 10^5、1 <= t_i <= 10^5 で、t は広義単調増加、同じ t の中では
P も広義単調増加。

seed が 0 から count - 1 までは本番のケース。例の 3 つ、角のケース、N = 10^5 のケース。
時刻は、1 から N まで詰めたもの (1 秒ずつしか動けない) と、10^5 までに散らしたもの、
全部同じ時刻のもの。P は、ランダム、その時刻までに居られる範囲、ゆっくり動く列、
同じ値だらけ、0 から L へ増える列、L から 0 へ減る列 (時刻は増えるので歩ける) を混ぜる。
seed が 1000 以上なら、位置を 0 から L まで 1 つずつ持つ DP で解ける小さい入力を出す
(pj testdata crosscheck 用)。
"""

import random
import sys

MAX_N = 10**5
MAX_T = 10**5
MAX_L = 10**5

Case = tuple[int, list[tuple[int, int]]]

SAMPLES: list[Case] = [
    (10, [(1, 2), (1, 4), (3, 8), (4, 7), (5, 1)]),
    (10, [(1, 4), (1, 4), (2, 1), (3, 9)]),
    (20, [(2, 15), (3, 4), (3, 14), (4, 11), (6, 0), (7, 7), (8, 8), (8, 8), (8, 12), (9, 10)]),
]
# 角のケース。N = 1、いちばん近い位置と遠い位置、同じ時刻に複数、L = 1。
FIXED: list[Case] = [
    (1, [(1, 0)]),
    (1, [(1, 1)]),
    (MAX_L, [(1, 0)]),
    (MAX_L, [(1, MAX_L)]),
    (MAX_L, [(MAX_T, MAX_L)]),
    (1, [(1, 0), (1, 1)]),
    (10, [(1, 0), (1, 5), (1, 10)]),
    (10, [(MAX_T, 0), (MAX_T, 10)]),
    (10, [(1, 5), (2, 5), (3, 5), (4, 5)]),
    (MAX_L, [(MAX_T, 0), (MAX_T, MAX_L)]),
]
# (時刻の出し方, P の出し方, N, L)。本番のケースのうち角のケースのあとに並べる。
PLANS = [
    ("dense", "random", MAX_N, MAX_L),
    ("dense", "reachable", MAX_N, MAX_L),
    ("dense", "walk", MAX_N, MAX_L),
    ("dense", "same", MAX_N, MAX_L),
    ("dense", "increasing", MAX_N, MAX_L),
    ("dense", "decreasing", MAX_N, MAX_L),
    ("sparse", "random", MAX_N, MAX_L),
    ("sparse", "random", MAX_N, 1),
    ("sparse", "same", MAX_N, MAX_L),
    ("onetime", "sorted_random", MAX_N, MAX_L),
    ("onetime", "increasing", MAX_N, MAX_L),
    ("dense", "reachable", 2000, 2000),
]
COUNT = len(SAMPLES) + len(FIXED) + len(PLANS)


def times(rng: random.Random, how: str, n: int, l: int) -> list[int]:
    if how == "dense":
        return [i + 1 for i in range(n)]
    if how == "sparse":
        return sorted(rng.randint(1, MAX_T) for _ in range(n))
    assert how == "onetime"
    return [MAX_T] * n


def positions(rng: random.Random, how: str, ts: list[int], l: int) -> list[int]:
    if how == "random":
        return [rng.randint(0, l) for _ in ts]
    if how == "reachable":
        # その時刻までに居られる範囲。最初の花火の時刻までの分だけ動ける。
        return [rng.randint(max(0, min(t, l) - 2 * l // 3), min(t, l)) for t in ts]
    if how == "walk":
        out, p = [], 0
        for t in ts:
            p = max(0, min(l, p + rng.randint(-2, 2) * l // 100))
            out.append(p)
        return out
    if how == "same":
        return [l // 2] * len(ts)
    if how == "increasing":
        return [i * l // max(1, len(ts) - 1) for i in range(len(ts))]
    if how == "decreasing":
        n = len(ts)
        return [(n - 1 - i) * l // max(1, n - 1) for i in range(n)]
    assert how == "sorted_random"
    return sorted(rng.randint(0, l) for _ in ts)


def small_case(rng: random.Random) -> Case:
    """位置を 0 から L まで持つ DP が解ける大きさ。t は 300 まで、L は 300 まで。"""
    l = rng.choice([1, rng.randint(2, 20), rng.randint(20, 300)])
    t_max = rng.choice([1, rng.randint(2, 20), rng.randint(20, 300)])
    n = rng.randint(1, min(100, 3 * t_max))
    how_t = rng.choice(["dense", "same", "random"])
    if how_t == "dense":
        ts = sorted(rng.randint(1, t_max) for _ in range(n))
    elif how_t == "same":
        ts = [rng.randint(1, t_max)] * n
    else:
        ts = sorted(rng.randint(1, t_max) for _ in range(n))
    how_p = rng.choice(["random", "sorted", "same", "walk", "edge"])
    ps: list[int] = []
    p = rng.randint(0, l)
    for _ in ts:
        if how_p == "random":
            p = rng.randint(0, l)
        elif how_p == "sorted":
            p = min(l, p + rng.randint(0, 3))
        elif how_p == "same":
            pass
        elif how_p == "walk":
            p = max(0, min(l, p + rng.randint(-2, 2)))
        else:
            p = rng.choice([0, l, l // 2])
        ps.append(p)
    # 同じ時刻の中の P を広義単調増加に直す。
    out: list[tuple[int, int]] = []
    i = 0
    while i < n:
        j = i
        while j + 1 < n and ts[j + 1] == ts[i]:
            j += 1
        seg = sorted(ps[i : j + 1])
        out.extend((ts[i], x) for x in seg)
        i = j + 1
    return l, out


def case_for(seed: int, rng: random.Random) -> Case:
    if seed >= 1000:
        return small_case(rng)
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    if seed < len(SAMPLES) + len(FIXED):
        return FIXED[seed - len(SAMPLES)]
    how_t, how_p, n, l = PLANS[seed - len(SAMPLES) - len(FIXED)]
    ts = times(rng, how_t, n, l)
    ps = positions(rng, how_p, ts, l)
    out: list[tuple[int, int]] = []
    i = 0
    while i < n:
        j = i
        while j + 1 < n and ts[j + 1] == ts[i]:
            j += 1
        seg = sorted(ps[i : j + 1])
        out.extend((ts[i], x) for x in seg)
        i = j + 1
    if how_t == "sparse":
        out.sort()
    return l, out


def main() -> None:
    seed = int(sys.argv[1])
    l, rows = case_for(seed, random.Random(seed))
    assert 1 <= len(rows) <= MAX_N
    assert 1 <= l <= MAX_L
    assert all(1 <= t <= MAX_T and 0 <= p <= l for t, p in rows)
    assert all(rows[i][0] <= rows[i + 1][0] for i in range(len(rows) - 1))
    assert all(
        rows[i][0] < rows[i + 1][0] or rows[i][1] <= rows[i + 1][1]
        for i in range(len(rows) - 1)
    )
    out = [f"{len(rows)} {l}"] + [f"{t} {p}" for t, p in rows]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
