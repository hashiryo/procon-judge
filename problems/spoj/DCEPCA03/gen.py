#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""SPOJ DCEPCA03 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。T <= 50、N <= 10^4 の制約に合わせる。
seed 0 は例 (3, 10)。seed 1 は端 (1 から 10)。seed 2 は 10000 を 50 個。
seed 3 は 1 から 10^4 の乱択 50 個。seed 4 は 9000 から 10^4 の乱択 50 個。
seed 5 は平方数と 2 の冪の近く ([9999, 10000, 8192, 6561, 5000] と乱択)。
seed 6 は 1 から 100 の乱択 50 個。seed 7 は 1 から 50 を 1 回ずつ。
seed 8 は 2 から 100 の偶数 50 個。seed 9 は 5000 から 10^4 の乱択 50 個。
seed 1000 以上は、素因数分解で φ を 1 つずつ出す愚直解 (brute.hpp) で解ける
N <= 300 の入力 (1 から 5 問)。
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
    r = SplitMix64(0xDCE_903 + seed)
    if seed == 0:  # 例
        return [3, 10]
    if seed == 1:  # 端
        return list(range(1, 11))
    if seed == 2:  # 最大を 50 個
        return [10000] * 50
    if seed == 3:  # 1 から 10^4 の乱択
        return r.ints(50, 1, 10000)
    if seed == 4:  # 9000 から 10^4 の乱択
        return r.ints(50, 9000, 10000)
    if seed == 5:  # 平方数と 2 の冪の近く
        return [9999, 10000, 8192, 6561, 5000] + r.ints(45, 1, 10000)
    if seed == 6:  # 1 から 100 の乱択
        return r.ints(50, 1, 100)
    if seed == 7:  # 1 から 50
        return list(range(1, 51))
    if seed == 8:  # 偶数
        return [2 * k for k in range(1, 51)]
    if seed == 9:  # 5000 から 10^4 の乱択
        return r.ints(50, 5000, 10000)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 5)
        return r.ints(t, 1, 300)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ns = case(seed)
    out = [str(len(ns))]
    out.extend(str(n) for n in ns)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
