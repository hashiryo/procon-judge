#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 SP19985 (SPOJ GCDEX2 "GCD Extreme (hard)" の写し) の入力を作る。
seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。公式の 7 つの入力ファイルの T と N の上限を真似る。
seed 0 は例 (1, 4, 100, 10^6, 10^11)。seed 1 はファイル 0 (T = 10^4、N <= 10^4)、
seed 2 はファイル 1 (T = 10^3、N <= 10^7)、seed 3 はファイル 2 (T = 200、N <= 10^8)、
seed 4 はファイル 3 (T = 40、N <= 10^9)、seed 5 はファイル 4 (T = 10、N <= 10^10)、
seed 6 はファイル 5 (T = 2、N <= 10^11)、seed 7 はファイル 6 (T = 1、N = 235711131719)。
seed 8 は端 (1 から 10、99 から 101、10 の冪、2 の冪、235711131719)。
seed 9 は 1 から 10^11 の乱択 4 個 (大きい値を 1 ケースに 1 つだけにする公式の形に合わせる)。
参照実装は Φ を 2×10^7 まで篩うので、重い seed 7 でも手元の M2 で 2 秒ほどです。
seed 1000 以上は、gcd の 2 重ループ (brute.hpp) で解ける N <= 60 の入力 (1 から 5 問)。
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


NMAX = 235711131719


def case(seed: int) -> list:
    r = SplitMix64(0x19985_5EED + seed)
    if seed == 0:  # 例
        return [1, 4, 100, 10**6, 10**11]
    if seed == 1:  # ファイル 0: T = 10^4、N <= 10^4
        return r.ints(10000, 1, 10**4)
    if seed == 2:  # ファイル 1: T = 10^3、N <= 10^7
        return r.ints(1000, 1, 10**7)
    if seed == 3:  # ファイル 2: T = 200、N <= 10^8
        return r.ints(200, 1, 10**8)
    if seed == 4:  # ファイル 3: T = 40、N <= 10^9
        return r.ints(40, 1, 10**9)
    if seed == 5:  # ファイル 4: T = 10、N <= 10^10
        return r.ints(10, 1, 10**10)
    if seed == 6:  # ファイル 5: T = 2、N <= 10^11
        return r.ints(2, 1, 10**11)
    if seed == 7:  # ファイル 6: T = 1、N = 235711131719
        return [NMAX]
    if seed == 8:  # 端
        return [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 99, 100, 101,
                10**3, 1024, 10**6, 10**9, 10**10, NMAX]
    if seed == 9:  # 大きい乱択 4 個
        return r.ints(4, 1, 10**11)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 5)
        return r.ints(t, 1, 60)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ns = case(seed)
    out = [str(len(ns))]
    out.extend(str(n) for n in ns)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
