#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""ABC 169 D (Div Game) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 15 は本番のケース。1 <= N <= 10^12 で、1 行に N を書く。
seed 0 は例 1 (24)。seed 1 は例 2 (1)。seed 2 は例 3 (64)。seed 3 は例 4 (1000000007)。
seed 4 は例 5 (997764507000)。seed 5 は制約いっぱいの 10^12 = 2^12 5^12。
seed 6 は 999999999989 (10^12 に近い素数)。seed 7 は 2^39 (指数がいちばん大きい)。
seed 8 は 3^25。seed 9 は 999983^2 (素数の 2 乗)。seed 10 は 914457600 = 2^10 3^6 5^2 7^2。
seed 11 は 999999999999 = 3^3 7 11 13 37 101 9901。seed 12 は 2 から 31 までの素数の積。
seed 13 は 735134400 = 2^6 3^3 5^2 7 11 13 17 (約数の多い数)。
seed 14 は 999999999998 = 2 2969 168406871。seed 15 は 2^20 3^9。
seed 1000 以上は、素数ごとに指数の分け方を全探索する愚直解 (brute.hpp) が解ける小さい入力
(1 <= N <= 100000) で、1、2 の冪、3 の冪、2 と 3 の積も混ぜる。
"""
import sys

MASK64 = (1 << 64) - 1


class SplitMix64:
    def __init__(self, seed: int) -> None:
        self.x = seed & MASK64

    def next(self) -> int:
        self.x = (self.x + 0x9E3779B97F4A7C15) & MASK64
        z = self.x
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
        return z ^ (z >> 31)

    def range(self, lo: int, hi: int) -> int:
        return lo + (self.next() * (hi - lo + 1) >> 64)


def case(seed: int) -> int:
    r = SplitMix64(0x169D + seed)
    fixed = [
        24,
        1,
        64,
        1000000007,
        997764507000,
        10**12,
        999999999989,
        2**39,
        3**25,
        999983**2,
        914457600,
        999999999999,
        200560490130,
        735134400,
        999999999998,
        2**20 * 3**9,
    ]
    if 0 <= seed < len(fixed):
        return fixed[seed]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        n = r.range(1, 100000)
        if r.next() % 6 == 0:
            n = 1
        if r.next() % 5 == 0:
            n = 2 ** r.range(1, 16)
        if r.next() % 7 == 0:
            n = 3 ** r.range(1, 10)
        return n
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    sys.stdout.write(f"{case(seed)}\n")


if __name__ == "__main__":
    main()
