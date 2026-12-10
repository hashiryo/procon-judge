#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 SP26073 (SPOJ DIVCNT1 の写し) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 8 は本番のケース。公式の 6 ファイルごとの T と N の上限を真似る。
seed 0 は例 (1, 2, 3, 10, 100)、seed 1 は N <= 10^5 で T = 10^5、seed 2 から 6 は
T を 120, 60, 25, 10, 5 に絞って N の上限を 10^15, 10^16, 10^17, 10^18, 2^63-1 に上げる。
seed 6 には 2^63-1、2^62、平方数、2^63 未満の最大の素数を入れる。seed 7 は端 (1, 2, 3)、
seed 8 は N <= 10^12 の乱択。
seed 1000 以上は、愚直な O(N) の和 (brute.hpp) で解ける N <= 10^6 の入力で、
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
    r = SplitMix64(0x26073_5EED + seed)
    if seed == 0:  # 例
        return [1, 2, 3, 10, 100]
    if seed == 1:  # 公式 #1: 1 <= N <= 10^5 (T は全体の上限 10^5)
        return r.ints(100000, 1, 100000)
    if seed == 2:  # #2: T <= 120, N <= 10^15
        return r.ints(120, 1, 10**15)
    if seed == 3:  # #3: T <= 60, N <= 10^16
        return r.ints(60, 1, 10**16)
    if seed == 4:  # #4: T <= 25, N <= 10^17
        return r.ints(25, 1, 10**17)
    if seed == 5:  # #5: T <= 10, N <= 10^18
        a = r.ints(9, 1, 10**18)
        return a + [10**18]
    if seed == 6:  # #6: T <= 5, N < 2^63
        return [2**63 - 1, 2**62, 3037000499**2, 9223372036854775783, 10**18]
    if seed == 7:  # 端
        return [1, 2, 3]
    if seed == 8:  # 乱択
        return r.ints(1000, 1, 10**12)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 20)
        return r.ints(t, 1, 10**6)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ns = case(seed)
    out = [str(len(ns))]
    out.extend(str(n) for n in ns)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
