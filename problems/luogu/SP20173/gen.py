#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 SP20173 (SPOJ DIVCNT2 の写し) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 8 は本番のケース。公式の 6 ファイルごとの T と N の上限を真似る。
seed 0 は例 (1, 2, 3, 10, 100)、seed 1 は N <= 10^4 で T = 10^4、seed 2 から 6 は
T を 800, 200, 40, 10, 1 に絞って N の上限を 10^8, 10^9, 10^10, 10^11, 10^12 に上げる。
seed 7 は端 (1, 2, 3, 4, 9, 16, 10^6 の前後、10^12 未満の最大の素数、10^12-1、10^12)。
seed 8 は N <= 10^7 の乱択。
seed 1000 以上は、愚直な篩 (brute.hpp) で解ける N <= 2*10^4 の入力で、T と値を splitmix64 で選ぶ。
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
    r = SplitMix64(0x20173_5EED + seed)
    if seed == 0:  # 例
        return [1, 2, 3, 10, 100]
    if seed == 1:  # 公式 #1: 1 <= N <= 10^4 (T は全体の上限 10^4)
        return r.ints(10000, 1, 10000)
    if seed == 2:  # #2: T <= 800, N <= 10^8
        return r.ints(800, 1, 10**8)
    if seed == 3:  # #3: T <= 200, N <= 10^9
        return r.ints(200, 1, 10**9)
    if seed == 4:  # #4: T <= 40, N <= 10^10
        return r.ints(40, 1, 10**10)
    if seed == 5:  # #5: T <= 10, N <= 10^11
        return r.ints(10, 1, 10**11)
    if seed == 6:  # #6: T = 1, N <= 10^12
        return [10**12]
    if seed == 7:  # 端
        return [1, 2, 3, 4, 9, 16, 999983, 1000000, 1000001, 999999999989, 10**12 - 1, 10**12]
    if seed == 8:  # 乱択
        return r.ints(200, 1, 10**7)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 10)
        return r.ints(t, 1, 20000)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ns = case(seed)
    out = [str(len(ns))]
    out.extend(str(n) for n in ns)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
