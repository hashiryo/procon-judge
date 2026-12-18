#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/extremum-periodic の入力を作る。1 行目に n、続けて a_0 ... a_{n-1} を出す。

seed 0 から 23 は本番のケース。0 は n = 1、1 と 2 は n = 2、3 は n = 3 の角、4 は負の値を含む
小さい乱択、5 は平らな底を持つ形、6 は V 字、7 は単調に増えて 1 回落ちる形 (回転した整列)、
8 は全部同じ値です。9 から 17 は n が Fibonacci 数とその前後 (609、610、611、75024、75025、
75026、196417、196418、196419) の値の重なる乱択、18 から 23 は n = 2 * 10^5 の制約いっぱいの
形 (乱択、値の重なる乱択、回転した整列、V 字、全部同じ値、平らな底) です。
seed 1000 以上は、愚直解 (brute.hpp) が O(n) で全部見ても予算に収まる n <= 12 の小さな乱択です。
"""
import random
import sys

MAXV = 1_000_000_000_000_000_000


def plateau(n: int) -> list:
    q = n // 4
    a = [q - 1 - i for i in range(q)]
    a += [0] * q
    a += [i - 2 * q for i in range(2 * q, n)]
    return a


def make(seed: int) -> tuple[int, list]:
    rng = random.Random(seed * 1_000_003 + 19)
    if seed == 0:
        return 1, [7]
    if seed == 1:
        return 2, [1, 2]
    if seed == 2:
        return 2, [5, 5]
    if seed == 3:
        return 3, [1, 1, 2]
    if seed == 4:
        n = 10
        return n, [rng.randint(-2, 2) for _ in range(n)]
    if seed == 5:
        n = 100
        return n, [50 - i for i in range(30)] + [0] * 20 + [i for i in range(50)]
    if seed == 6:
        n = 1000
        return n, [abs(i - n // 2) for i in range(n)]
    if seed == 7:
        n = 1000
        return n, [(i + n // 2) % n for i in range(n)]
    if seed == 8:
        n = 64
        return n, [3] * n
    if seed in (9, 10, 11, 12, 13, 14, 15, 16, 17):
        n = [609, 610, 611, 75024, 75025, 75026, 196417, 196418, 196419][seed - 9]
        return n, [rng.randrange(4) for _ in range(n)]
    if seed == 18:
        n = 200_000
        return n, [rng.randrange(MAXV + 1) for _ in range(n)]
    if seed == 19:
        n = 200_000
        return n, [rng.randrange(4) for _ in range(n)]
    if seed == 20:
        n = 200_000
        return n, [(i + n // 2) % n for i in range(n)]
    if seed == 21:
        n = 200_000
        return n, [abs(i - n // 2) for i in range(n)]
    if seed == 22:
        n = 200_000
        return n, [42] * n
    if seed == 23:
        n = 200_000
        return n, plateau(n)
    if seed >= 1000:
        n = rng.randint(1, 12)
        return n, [rng.randrange(4) for _ in range(n)]
    raise SystemExit(f"seed {seed} は 0 から 23、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    n, a = make(seed)
    sys.stdout.write(f"{n}\n")
    sys.stdout.write(" ".join(map(str, a)) + "\n")


if __name__ == "__main__":
    main()
