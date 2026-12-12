#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""CSES 1082 (Sum of Divisors) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 ケースは 1 行の n。
seed 0 は例 (5)。seed 1 は n = 1。seed 2 から 4 は上限の 10^12 と、その前後
(10^12、10^12 - 1、10^12 に近い素数)。seed 5 から 7 は 10^6、10^9、乱択。
seed 8 と 9 は 10^12 以下の乱択で、平方数や 2 の冪を混ぜた遅くなりやすい形。
seed 1000 以上は、σ の篩の brute.hpp で解ける、n <= 2×10^5 の乱択。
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
    r = SplitMix64(0x1082_5EED + seed)
    if seed == 0:
        return 5
    if seed == 1:
        return 1
    if seed == 2:
        return 10**12
    if seed == 3:
        return 10**12 - 1
    if seed == 4:
        return 999999999989  # 10^12 未満の最大の素数
    if seed == 5:
        return 10**6
    if seed == 6:
        return 10**9
    if seed == 7:
        return r.range(1, 10**12)
    if seed == 8:
        return (r.range(1, 10**6)) ** 2  # 平方数
    if seed == 9:
        return 2 ** r.range(1, 40)  # 2 の冪
    if seed >= 1000:
        return r.range(1, 200000)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    sys.stdout.write(f"{case(int(sys.argv[1]))}\n")


if __name__ == "__main__":
    main()
