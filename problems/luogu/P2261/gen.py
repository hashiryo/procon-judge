#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""P2261 (余りの和) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 ケースは 1 行の n k。
seed 0 は例 (10 5)。seed 1 から 4 は端 (1 1、n = 1、k = 1、どちらも上限)。
seed 5 は n > k、seed 6 は k > n。seed 7 は両方上限の乱択。
seed 8 は k を 10^9 に近い素数にした、商の区間がいちばん多い形。seed 9 は両方 10^9 - 1。
seed 1000 以上は、愚直に 1 つずつ足す brute.hpp で解ける、n <= 10^5 の乱択。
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


def case(seed: int) -> tuple:
    r = SplitMix64(0x2261_5EED + seed)
    if seed == 0:
        return (10, 5)
    if seed == 1:
        return (1, 1)
    if seed == 2:
        return (1, 10**9)
    if seed == 3:
        return (10**9, 1)
    if seed == 4:
        return (10**9, 10**9)
    if seed == 5:
        return (10**9, 123456789)
    if seed == 6:
        return (123456789, 10**9)
    if seed == 7:
        return (r.range(1, 10**9), r.range(1, 10**9))
    if seed == 8:
        return (10**9, 999999937)  # 10^9 未満の最大の素数
    if seed == 9:
        return (10**9 - 1, 10**9 - 1)
    if seed >= 1000:
        return (r.range(1, 100000), r.range(1, 100000))
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    n, k = case(int(sys.argv[1]))
    sys.stdout.write(f"{n} {k}\n")


if __name__ == "__main__":
    main()
