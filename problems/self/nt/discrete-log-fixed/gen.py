#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/nt/discrete-log-fixed の入力を作る。

1 ケース 1 行の「p g T seed」を出す。p は 2^30 未満の素数、g はその原始根。
seed 0 から 11 は法と問いの数を振った本番のケース。
seed 1000 以上は愚直解 (brute.hpp) と突き合わせるための小さい入力 (p <= 1009、T <= 10)。
"""
import sys

# (p, g, T)
CASES = [
    (998244353, 3, 1),
    (998244353, 3, 10),
    (998244353, 3, 100),
    (998244353, 3, 500),
    (998244353, 3, 1500),
    (1000000007, 5, 1),
    (1000000007, 5, 10),
    (1000000007, 5, 30),
    (1000000007, 5, 100),
    (1000000007, 5, 300),
    (101, 2, 10),
    (998244353, 3, 5000),
]


def main() -> None:
    seed = int(sys.argv[1])
    if seed < len(CASES):
        p, g, t = CASES[seed]
        sv = seed * 1_000_003 + 37
    else:
        # 愚直解と突き合わせる小さい入力。
        ps = [(101, 2), (1009, 11)]
        p, g = ps[seed % len(ps)]
        t = 1 + (seed % 10)
        sv = seed * 1_000_003 + 41
    sys.stdout.write(f"{p} {g} {t} {sv}\n")


if __name__ == "__main__":
    main()
