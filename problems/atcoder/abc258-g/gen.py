"""abc258-g (Triangle) の入力を作る。N と N 行の隣接行列 A (長さ N の 0/1 文字列) を出す。

seed が 0 から count - 1 までは本番のケースで、例、角のケース、制約いっぱいのグラフが並ぶ。
seed が 1000 以上なら、i < j < k の 3 重のループで三角形を数える愚直解で解ける小さいグラフを出す
(pj testdata crosscheck 用)。2000 以上なら、同じ愚直解でまだ解ける 80 頂点までのグラフを出す。
"""

import random
import sys

MAX_N = 3000

# 例 1 と 2。
SAMPLES = [
    (4, ["0011", "0011", "1101", "1110"]),
    (10, ["0000000000"] * 10),
]


def complete_rows(n: int) -> list[str]:
    return ["1" * i + "0" + "1" * (n - 1 - i) for i in range(n)]


def bipartite_rows(n: int, left: int) -> list[str]:
    return ["0" * left + "1" * (n - left) if i < left else "1" * left + "0" * (n - left) for i in range(n)]


def band_rows(n: int, width: int) -> list[str]:
    rows = []
    for i in range(n):
        lo = max(0, i - width)
        hi = min(n, i + width + 1)
        rows.append("0" * lo + "1" * (i - lo) + "0" + "1" * (hi - i - 1) + "0" * (n - hi))
    return rows


def complement_cycle_rows(n: int) -> list[str]:
    rows = []
    for i in range(n):
        row = ["1"] * n
        row[i] = "0"
        row[(i + 1) % n] = "0"
        row[(i - 1) % n] = "0"
        rows.append("".join(row))
    return rows


def random_rows(rng: random.Random, n: int, p: float) -> list[str]:
    g = [bytearray(b"0" * n) for _ in range(n)]
    for i in range(n):
        ri = g[i]
        for j in range(i + 1, n):
            if rng.random() < p:
                ri[j] = 49
                g[j][i] = 49
    return [bytes(r).decode() for r in g]


def two_cliques_rows(rng: random.Random, n: int, p: float, cross: float) -> list[str]:
    half = n // 2
    g = [bytearray(b"0" * n) for _ in range(n)]
    for i in range(n):
        ri = g[i]
        for j in range(i + 1, n):
            same = (i < half) == (j < half)
            if rng.random() < (p if same else cross):
                ri[j] = 49
                g[j][i] = 49
    return [bytes(r).decode() for r in g]


# 角のケース。(N, 行列の行)。
FIXED = [
    (3, ["011", "101", "110"]),
    (3, ["000", "000", "000"]),
    (3, ["010", "100", "000"]),
    (4, ["0101", "1010", "0101", "1010"]),
    (4, ["0100", "1010", "0101", "0010"]),
    (MAX_N, complete_rows(MAX_N)),
    (MAX_N, ["0" * MAX_N] * MAX_N),
    (MAX_N, bipartite_rows(MAX_N, MAX_N // 2)),
    (MAX_N, band_rows(MAX_N, 3)),
    # 完全グラフから辺 (1, 2) を 1 本だけ抜いたもの。
    (
        MAX_N,
        [
            ("00" + "1" * (MAX_N - 2)) if i < 2 else ("1" * i + "0" + "1" * (MAX_N - 1 - i)) for i in range(MAX_N)
        ],
    ),
]

# 本番の大きいケース。(N, 作り方)。
PLANS = [
    (MAX_N, ("random", 0.5)),
    (MAX_N, ("random", 0.1)),
    (MAX_N, ("random", 0.9)),
    (MAX_N, ("random", 0.01)),
    (MAX_N, ("random", 0.3)),
    (MAX_N, ("random", 0.7)),
    (MAX_N, ("two_cliques", 0.5, 0.001)),
    (MAX_N, ("complement_cycle",)),
    (MAX_N, ("band", 20)),
    (2000, ("random", 0.5)),
    (500, ("random", 0.5)),
]


def case_for(seed: int, rng: random.Random) -> tuple[int, list[str]]:
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        return FIXED[seed]
    seed -= len(FIXED)
    n, how = PLANS[seed]
    kind = how[0]
    if kind == "random":
        return n, random_rows(rng, n, how[1])
    if kind == "two_cliques":
        return n, two_cliques_rows(rng, n, how[1], how[2])
    if kind == "complement_cycle":
        return n, complement_cycle_rows(n)
    if kind == "band":
        return n, band_rows(n, how[1])
    raise AssertionError(kind)


def small_case(rng: random.Random, nmax: int) -> tuple[int, list[str]]:
    n = rng.randint(3, nmax)
    p = rng.choice([0.0, 0.05, 0.1, 0.3, 0.5, 0.7, 0.9, 1.0])
    return n, random_rows(rng, n, p)


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 2000:
        n, rows = small_case(rng, 80)
    elif seed >= 1000:
        n, rows = small_case(rng, 30)
    else:
        n, rows = case_for(seed, rng)
    assert 3 <= n <= MAX_N and len(rows) == n
    for i, row in enumerate(rows):
        assert len(row) == n and row[i] == "0" and set(row) <= {"0", "1"}
    if n <= 100:
        for i in range(n):
            for j in range(i + 1, n):
                assert rows[i][j] == rows[j][i]
    sys.stdout.write("\n".join([str(n), *rows]) + "\n")


if __name__ == "__main__":
    main()
