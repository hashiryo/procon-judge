#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""ABC 114 D (756) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 13 は本番のケース。1 <= N <= 100 で、1 行に N を書く。
seed 0 は例 1 (9)。seed 1 は例 2 (10)。seed 2 は例 3 (100、制約いっぱい)。
seed 3 は N = 1。seed 4 は N = 2。seed 5 は N = 74 (75 個の約数を持つ最小の形の手前)。
seed 6 は N = 75。seed 7 は N = 76。seed 8 は N = 90。seed 9 は N = 99。
seed 10 は N = 97 (素数)。seed 11 は N = 50。seed 12 は N = 25。seed 13 は N = 11。
seed 1000 以上は、N! を 128 bit で作って約数 (指数の選び方) を全部列挙する愚直解 (brute.hpp) が
解ける小さい入力 (1 <= N <= 20) で、N = 20 と N = 1 も混ぜる。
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
    r = SplitMix64(0x114D + seed)
    fixed = [9, 10, 100, 1, 2, 74, 75, 76, 90, 99, 97, 50, 25, 11]
    if 0 <= seed < len(fixed):
        return fixed[seed]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        n = r.range(1, 20)
        if r.next() % 5 == 0:
            n = 20
        if r.next() % 7 == 0:
            n = 1
        return n
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    sys.stdout.write(f"{case(seed)}\n")


if __name__ == "__main__":
    main()
