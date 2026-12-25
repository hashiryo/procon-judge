#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""dp-i (Coins) の入力を作る。奇数 N と、小数第 2 位までの N 個の確率を出す。

seed が 0 から count - 1 までは本番のケース。例の 3 つ、N = 1 や N = 2999 の角のケース、制約いっぱいのランダムを並べる。
確率は 0.01 から 0.99 までの 2 桁で、100 分の 1 の整数で持って出力する。
seed が 1000 以上なら、2^N 通りの表裏を全部足す愚直解 (brute.cpp) で解ける N <= 15 の入力を出す (pj testdata crosscheck 用)。
"""
import random
import sys

MAX_N = 2999

# 例。確率は 100 分の 1 の整数。
SAMPLES = [
    [30, 60, 80],
    [50],
    [42, 1, 42, 99, 42],
]

# 角のケース。(N, 確率の並び)。
FIXED = [
    (1, [1]),
    (1, [99]),
    (3, [1, 1, 1]),
    (3, [99, 99, 99]),
    (3, [1, 99, 99]),
    (MAX_N, [1] * MAX_N),
    (MAX_N, [99] * MAX_N),
    (MAX_N, [50] * MAX_N),  # 表と裏が対称なので答えは 0.5
    (MAX_N, [1, 99] * (MAX_N // 2) + [1]),
    (MAX_N, [1] * (MAX_N // 2) + [99] * (MAX_N // 2 + 1)),
    (5, [50] * 5),
]

# 本番のランダム。(N, 確率の選び方)。
PLANS = [
    (MAX_N, "uniform"),
    (MAX_N, "edges"),
    (MAX_N, "near_half"),
    (MAX_N, "small"),
    (MAX_N, "large"),
]


def draw(rng: random.Random, n: int, how: str) -> list[int]:
    if how == "uniform":
        return [rng.randint(1, 99) for _ in range(n)]
    if how == "edges":
        return [rng.choice((1, 2, 50, 98, 99)) for _ in range(n)]
    if how == "near_half":
        return [rng.choice((49, 50, 51)) for _ in range(n)]
    if how == "small":
        return [rng.randint(1, 3) for _ in range(n)]
    if how == "large":
        return [rng.randint(97, 99) for _ in range(n)]
    raise AssertionError(how)


def emit(n: int, values: list[int]) -> None:
    assert n % 2 == 1 and 1 <= n <= MAX_N and len(values) == n
    assert all(1 <= v <= 99 for v in values)
    print(n)
    print(" ".join(f"0.{v:02d}" for v in values))


def main() -> None:
    seed = int(sys.argv[1])
    if seed >= 1000:
        rng = random.Random(seed)
        n = rng.choice((1, 3, 5, 7, 9, 11, 13, 15))
        if rng.random() < 0.2:
            values = [rng.choice((1, 99)) for _ in range(n)]
        else:
            values = [rng.randint(1, 99) for _ in range(n)]
        emit(n, values)
        return
    if seed < len(SAMPLES):
        values = SAMPLES[seed]
        emit(len(values), values)
        return
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        n, values = FIXED[seed]
        emit(n, values)
        return
    n, how = PLANS[seed - len(FIXED)]
    emit(n, draw(random.Random(seed), n, how))


if __name__ == "__main__":
    main()
