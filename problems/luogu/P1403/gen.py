#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P1403 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 は例 (3)。seed 1 から 9 は端と上限 (1、2、10、1000、5000、123456、999999、10^6、
500000) で、公式の 20% が n <= 5000 という範囲を真似る。
seed 1000 以上は、愚直な O(n) でも解ける n <= 1000 の乱択。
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
    r = SplitMix64(0x1403_5EED + seed)
    if seed == 0:
        return 3
    if seed == 1:
        return 1
    if seed == 2:
        return 2
    if seed == 3:
        return 10
    if seed == 4:
        return 1000
    if seed == 5:
        return 5000
    if seed == 6:
        return 123456
    if seed == 7:
        return 500000
    if seed == 8:
        return 999999
    if seed == 9:
        return 1000000
    if seed >= 1000:
        return r.range(1, 1000)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    sys.stdout.write(f"{case(seed)}\n")


if __name__ == "__main__":
    main()
