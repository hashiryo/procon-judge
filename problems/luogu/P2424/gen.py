#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P2424 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。1 <= X < Y <= 2×10^9 の 1 組を、公式の上限まで使って出す。
seed 0 は例 (2 4)、seed 1 は例 (123 321)、seed 2 は (1 2)、seed 3 は (1 2000000000) の
全域、seed 4 は (1999999999 2000000000) の幅 1、seed 5 は (10^9 2×10^9)、
seed 6 は Y <= 2×10^9 の乱択、seed 7 は Y <= 10^5、seed 8 は Y <= 10^7、
seed 9 は (1 999999937) (素数まで)。
seed 1000 以上は、愚直な篩 (brute.hpp) で解ける Y <= 10^5 の入力で、X と Y を
splitmix64 で選ぶ。
"""
import sys

MASK64 = (1 << 64) - 1
YMAX = 2 * 10**9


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

    def pair(self, lo: int, hi: int) -> list:
        x = self.range(lo, hi - 1)
        y = self.range(x + 1, hi)
        return [x, y]


def case(seed: int) -> list:
    r = SplitMix64(0x2424_5EED + seed)
    if seed == 0:  # 例
        return [2, 4]
    if seed == 1:  # 例
        return [123, 321]
    if seed == 2:  # 最小
        return [1, 2]
    if seed == 3:  # 全域
        return [1, YMAX]
    if seed == 4:  # 幅 1 で上限
        return [YMAX - 1, YMAX]
    if seed == 5:  # 半分から上限
        return [10**9, YMAX]
    if seed == 6:  # Y <= 2×10^9 の乱択
        return r.pair(1, YMAX)
    if seed == 7:  # 小さい側
        return r.pair(1, 10**5)
    if seed == 8:  # 中くらい
        return r.pair(1, 10**7)
    if seed == 9:  # 1 から素数まで
        return [1, 999999937]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        return r.pair(1, 10**5)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    x, y = case(seed)
    sys.stdout.write(f"{x} {y}\n")


if __name__ == "__main__":
    main()
