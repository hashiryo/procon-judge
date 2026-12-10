#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P3912 (1 以上 N 以下の素数の個数) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。
seed 0 は例 (10)。seed 1 から 3 は端 (1, 2, 3)。seed 4 は 10^6、seed 5 は 10^7 (部分点の境目)。
seed 6 は上限の 10^8、seed 7 は 10^8 - 1 (遅くなりやすい形)。seed 8 は 1 から 10^8 の乱択。
seed 9 は 10^7 から 10^8 の乱択。
seed 1000 以上は、愚直な篩 (brute.hpp) で解ける 1 から 10^6 の乱択。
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
    r = SplitMix64(0x3912_5EED + seed)
    if seed == 0:
        return 10
    if seed == 1:
        return 1
    if seed == 2:
        return 2
    if seed == 3:
        return 3
    if seed == 4:
        return 10**6
    if seed == 5:
        return 10**7
    if seed == 6:
        return 10**8
    if seed == 7:
        return 10**8 - 1
    if seed == 8:
        return r.range(1, 10**8)
    if seed == 9:
        return r.range(10**7, 10**8)
    if seed >= 1000:
        return r.range(1, 10**6)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    n = case(int(sys.argv[1]))
    sys.stdout.write(f"{n}\n")


if __name__ == "__main__":
    main()
