#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""部分分数分解の入力 (1 ケース 1 行の「n T seed」) を作る。

n = 2^0 から 2^13 までと、2 の冪でない 2 つ。T は n^2 T が 2^23 くらい (大きい n は 1 回) になるように
決める。1000 以上の seed は愚直解 (brute.hpp) と突き合わせるための小さい入力。
"""
import sys

SHAPES = [
    (0, 50),
    (1, 4096),
    (2, 3000),
    (4, 2000),
    (8, 1000),
    (16, 512),
    (32, 256),
    (64, 128),
    (128, 64),
    (256, 32),
    (512, 16),
    (1024, 8),
    (2048, 4),
    (4096, 2),
    (8192, 1),
    (1000, 8),
    (3000, 2),
]


def main() -> None:
    seed = int(sys.argv[1])
    if seed < len(SHAPES):
        n, t = SHAPES[seed]
    else:  # 1000 以上: 小さい入力
        n, t = seed % 13, 30
    sys.stdout.write(f"{n} {t} {seed * 1_000_003 + 29}\n")


if __name__ == "__main__":
    main()
