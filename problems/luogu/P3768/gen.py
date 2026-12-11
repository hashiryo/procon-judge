#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P3768 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

p は 5*10^8 から 1.1*10^9 までの素数 (判定済みの定数)。
seed 0 は例 (p = 998244353、n = 2000)。seed 1 から 3 は小さい端 (n = 1、2、3)。
seed 4 は n = 10^3、seed 5 は n = 5000、seed 6 は n = 10^6、seed 7 は n = 10^9、
seed 8 は n = 10^10 (最大、p は 10^9+9)、seed 9 は n = 10^10 で p が 500000003 (最小)、
seed 10 は n = 10^10 - 1、seed 11 は n = 9876543210、seed 12 は n = 999999937 (素数)、
seed 13 は n = 123456789 で p = 999999937。seed 14 は p を乱択し、n を 9*10^9 から 10^10 で乱択する。
seed 1000 以上は、2 重ループの愚直解 (brute.hpp) で解ける n <= 1000 の入力。
"""
import sys

PRIMES = [500000003, 998244353, 999999937, 1000000007, 1000000009, 1000000021, 999999893]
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
    r = SplitMix64(0x3768_5EED + seed)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        return PRIMES[r.range(0, len(PRIMES) - 1)], r.range(1, 1000)
    if seed == 0:  # 例
        return 998244353, 2000
    if seed == 1:
        return 998244353, 1
    if seed == 2:
        return 1000000007, 2
    if seed == 3:
        return 999999937, 3
    if seed == 4:
        return 1000000007, 10**3
    if seed == 5:
        return 999999937, 5000
    if seed == 6:
        return 999999937, 10**6
    if seed == 7:
        return 998244353, 10**9
    if seed == 8:
        return 1000000009, 10**10
    if seed == 9:
        return 500000003, 10**10
    if seed == 10:
        return 1000000007, 10**10 - 1
    if seed == 11:
        return 998244353, 9876543210
    if seed == 12:
        return 1000000021, 999999937
    if seed == 13:
        return 999999937, 123456789
    if seed == 14:  # 制約いっぱいの乱択
        return PRIMES[r.range(0, len(PRIMES) - 1)], r.range(9 * 10**9, 10**10)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    p, n = case(seed)
    sys.stdout.write(f"{p} {n}\n")


if __name__ == "__main__":
    main()
