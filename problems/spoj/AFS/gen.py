#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""SPOJ AFS の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 8 は本番のケース。公式の上限 T <= 100、1 < N < 10^6 を使い切る。
seed 0 は例 (3, 4, 5)、seed 1 は T = 100 で N <= 10^6 の乱択、seed 2 は T = 100 で
N <= 1000、seed 3 は T = 100 で N >= 5×10^5、seed 4 は T = 100 ですべて N = 999999、
seed 5 は端と約数の多い数、seed 6 は T = 1 で N = 999999、seed 7 は 2 の冪と平方数、
seed 8 は N <= 10^6 の乱択を T = 1 から 100 まで混ぜる。
seed 1000 以上は、愚直な O(N) の和 (brute.hpp) で解ける N <= 10^5 の入力で、
T と値を splitmix64 で選ぶ。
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

    def ints(self, n: int, lo: int, hi: int) -> list:
        return [self.range(lo, hi) for _ in range(n)]


def case(seed: int) -> list:
    r = SplitMix64(0xAF5_5EED + seed)
    if seed == 0:  # 例
        return [3, 4, 5]
    if seed == 1:  # T の上限、N の上限
        return r.ints(100, 2, 10**6 - 1)
    if seed == 2:  # 小さい N
        return r.ints(100, 2, 1000)
    if seed == 3:  # 大きい N
        return r.ints(100, 500000, 10**6 - 1)
    if seed == 4:  # 最大の N を並べる
        return [10**6 - 1] * 100
    if seed == 5:  # 端、素数、約数の多い数
        return [2, 3, 4, 5, 6, 8, 9, 16, 720720, 831600, 942480, 997920, 999983, 999999]
    if seed == 6:  # T = 1 で最大
        return [10**6 - 1]
    if seed == 7:  # 2 の冪、平方数、立方数
        return [2**k for k in range(1, 20)] + [k * k for k in range(2, 30)] + [k**3 for k in range(2, 15)]
    if seed == 8:  # T も値も混ぜる
        t = r.range(1, 100)
        return r.ints(t, 2, 10**6 - 1)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 5)
        return r.ints(t, 2, 10**5)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ns = case(seed)
    out = [str(len(ns))]
    out.extend(str(n) for n in ns)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
