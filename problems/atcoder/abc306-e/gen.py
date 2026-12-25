#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""abc306-e (Best Performances) の入力を作る。N K Q と Q 行の更新 X Y を出す。

seed が 0 から count - 1 までは本番のケース。例、角のケース、N = Q = 5 * 10^5 の大きなケースを並べる。
大きなケースは、K の大きさ (1、N、中間)、値の分布 (一様、0 と 10^9 の両端、小さい値、全部同じ)、
更新する位置 (一様、同じ位置、順に巡回) を変える。
seed が 1000 以上なら、更新のたびに並べ替えて上位 K 個を足す愚直解 (brute.cpp) で解ける小さい入力を出す
(pj testdata crosscheck 用)。
"""

import random
import sys

MAX_N = 5 * 10**5
MAX_Q = 5 * 10**5
MAX_Y = 10**9

# 例 1。
SAMPLES = [
    (
        4,
        2,
        [
            (1, 5),
            (2, 1),
            (3, 3),
            (4, 2),
            (2, 10),
            (1, 0),
            (4, 0),
            (3, 1),
            (2, 0),
            (3, 0),
        ],
    ),
]

# 角のケース。(N, K, 更新の列)。
FIXED = [
    (1, 1, [(1, 0), (1, MAX_Y), (1, 0)]),  # N = K = 1
    (2, 1, [(1, MAX_Y), (2, MAX_Y), (1, 0), (2, 0)]),  # K = 1 で最大値を追う
    (2, 2, [(1, MAX_Y), (2, MAX_Y), (1, 0)]),  # K = N で全部の和
    (3, 3, [(1, 5), (2, 0), (3, MAX_Y), (1, 0)]),  # K = N
    (5, 2, [(3, y) for y in (0, MAX_Y, 5, 5, 0, MAX_Y, 1)]),  # 同じ位置ばかりで重複する値
    (6, 3, [(i % 6 + 1, MAX_Y if i % 2 else 0) for i in range(30)]),  # 全要素を 0 と MAX_Y で入れ替える
    (4, 2, [(i % 4 + 1, i) for i in range(20)]),  # 値を昇順に足していく
    (8, 5, [(7, MAX_Y)] * 20),  # 同じ値に何度も更新する
    (5, 1, [(1, 0)]),  # 1 回だけの更新 (K = 1)
]


def large_plan(seed: int, rng: random.Random) -> tuple[int, int, list[tuple[int, int]]]:
    # (N, K, 生成方法)。Q はすべて MAX_Q。
    plans = [
        (MAX_N, MAX_N // 2, "uniform"),
        (MAX_N, 1, "uniform"),
        (MAX_N, MAX_N, "uniform"),
        (MAX_N, 200000, "small"),
        (MAX_N, 250000, "same_index"),
        (MAX_N, 123456, "edges"),
        (MAX_N, 100000, "cycle_x"),
        (MAX_N, 300000, "constant"),
    ]
    n, k, how = plans[seed % len(plans)]
    qs: list[tuple[int, int]] = []
    if how == "uniform":
        for _ in range(MAX_Q):
            qs.append((rng.randint(1, n), rng.randint(0, MAX_Y)))
    elif how == "small":
        for _ in range(MAX_Q):
            qs.append((rng.randint(1, n), rng.randint(0, 5)))
    elif how == "same_index":
        x = rng.randint(1, n)
        for i in range(MAX_Q):
            qs.append((x, MAX_Y if i % 3 == 0 else rng.randint(0, 10)))
    elif how == "edges":
        for _ in range(MAX_Q):
            qs.append((rng.randint(1, n), rng.choice((0, MAX_Y))))
    elif how == "cycle_x":
        for i in range(MAX_Q):
            qs.append((i % n + 1, rng.randint(0, MAX_Y)))
    else:
        assert how == "constant"
        v = rng.randint(0, MAX_Y)
        for _ in range(MAX_Q):
            qs.append((rng.randint(1, n), v))
    return n, k, qs


def small_case(rng: random.Random) -> tuple[int, int, list[tuple[int, int]]]:
    n = rng.randint(1, 8)
    k = rng.randint(1, n)
    qn = rng.randint(1, 25)
    qs: list[tuple[int, int]] = []
    vals = (0, 1, 2, 5, 10, MAX_Y)
    for _ in range(qn):
        x = rng.randint(1, n)
        y = rng.choice(vals) if rng.random() < 0.7 else rng.randint(0, 20)
        qs.append((x, y))
    return n, k, qs


def emit(n: int, k: int, qs: list[tuple[int, int]]) -> None:
    assert 1 <= k <= n <= MAX_N and 1 <= len(qs) <= MAX_Q
    out = [f"{n} {k} {len(qs)}"]
    out += [f"{x} {y}" for x, y in qs]
    sys.stdout.write("\n".join(out) + "\n")


def main() -> None:
    seed = int(sys.argv[1])
    if seed >= 1000:
        emit(*small_case(random.Random(seed)))
        return
    if seed < len(SAMPLES):
        emit(*SAMPLES[seed])
        return
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        emit(*FIXED[seed])
        return
    emit(*large_plan(seed - len(FIXED), random.Random(seed)))


if __name__ == "__main__":
    main()
