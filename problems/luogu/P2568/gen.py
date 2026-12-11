#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P2568 (GCD) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 7 は本番のケース。
seed 0 は例 (n = 4)。seed 1 から 3 は端 (n = 1、2、3)。seed 4 は制約いっぱいの n = 10^7。
seed 5 は 10^7 未満の最大の素数 9999991、seed 6 は最大の平方数 3162^2 = 9998244、
seed 7 は 10^7 の近くの乱択。
seed 1000 以上は、愚直な gcd の 2 重ループ (brute.hpp) で解ける n <= 500 の入力。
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
    r = SplitMix64(0x2568_5EED + seed)
    if seed == 0:  # 例
        return 4
    if seed == 1:  # 端: 素数が無い
        return 1
    if seed == 2:  # 端: 最小の素数
        return 2
    if seed == 3:  # 端: 小さい
        return 3
    if seed == 4:  # 制約いっぱい
        return 10**7
    if seed == 5:  # 10^7 未満の最大の素数
        return 9999991
    if seed == 6:  # 最大の平方数
        return 3162**2
    if seed == 7:  # 10^7 の近くの乱択
        return r.range(5 * 10**6, 10**7)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        return r.range(1, 500)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    sys.stdout.write(f"{case(seed)}\n")


if __name__ == "__main__":
    main()
