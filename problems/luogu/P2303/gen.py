#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P2303 ([SDOI2012] Longge の問題) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 13 は本番のケース (1 行に n を 1 つ)。
seed 0 は例 (6)。seed 1 は n = 1。seed 2 は n = 2。seed 3 は 2^32 - 1。
seed 4 は 2^31 - 1 (メルセンヌ素数)。seed 5 は 2^32 未満の最大の素数 4294967291。
seed 6 は約数の多い 207567360。seed 7 は 2^31。seed 8 は 2 (2^31 - 1) = 4294967294。
seed 9 は 2205403200。seed 10 は 999999937。seed 11 は 2^30。seed 12 は 3^20。
seed 13 は 2^32 のすぐ下の乱択 (奇数)。
seed 1000 以上は、愚直な gcd の 1 重ループ (brute.hpp) で解ける n <= 10^5 の乱択。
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


FIXED = [6, 1, 2, 4294967295, 2147483647, 4294967291, 207567360, 2147483648, 4294967294,
         2205403200, 999999937, 1073741824, 3486784401]


def case(seed: int) -> int:
    r = SplitMix64(0x2303_5EED + seed)
    if seed < len(FIXED):
        return FIXED[seed]
    if seed == 13:  # 2^32 のすぐ下の奇数
        return 2 * r.range(2000000000, 2147483647) + 1
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        return r.range(1, 100000)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    sys.stdout.write(f"{case(seed)}\n")


if __name__ == "__main__":
    main()
