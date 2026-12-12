#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""ABC 110 D (Factorization) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 15 は本番のケース。1 <= N <= 10^5、1 <= M <= 10^9 で、1 行に N と M を書く。
seed 0 は例 1 (2 6)。seed 1 は例 2 (3 12)。seed 2 は例 3 (100000 1000000000)。
seed 3 は N = 1、M = 1。seed 4 は N = 1、M = 10^9。seed 5 は N = 10^5、M = 1 (答え 1)。
seed 6 は M = 999999937 (大きい素数) で N = 10^5 (答え N)。seed 7 は M = 2^29。
seed 8 は M = 2^6 3^4 5^2 7 11 13 = 129729600。seed 9 は 31607 と 31627 の積。
seed 10 は M = 720720。seed 11 は M = 10^9 = 2^9 5^9。seed 12 は M = 999999999。
seed 13 と 14 は N と M の乱択。seed 15 は 9 個の相異なる素数の積 (223092870)。
seed 1000 以上は、残りの積の約数を全探索する愚直解 (brute.hpp) が解ける小さい入力
(1 <= N <= 5、1 <= M <= 120) で、M = 1 と N = 1 も混ぜる。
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


def case(seed: int) -> tuple:
    r = SplitMix64(0x110D + seed)
    if seed == 0:  # 例 1
        return 2, 6
    if seed == 1:  # 例 2
        return 3, 12
    if seed == 2:  # 例 3 (制約いっぱい)
        return 100000, 1000000000
    if seed == 3:  # 角 (N = 1、M = 1)
        return 1, 1
    if seed == 4:  # 角 (N = 1)
        return 1, 1000000000
    if seed == 5:  # 角 (M = 1、N は最大)
        return 100000, 1
    if seed == 6:  # 大きい素数 (分解がいちばん深い所まで進む)
        return 100000, 999999937
    if seed == 7:  # 2 の 29 乗 (指数が最大)
        return 100000, 2**29
    if seed == 8:  # 小さい素数の積
        return 100000, 2**6 * 3**4 * 5**2 * 7 * 11 * 13
    if seed == 9:  # 2 つの素数の積 (31607 と 31627)
        return 100000, 31607 * 31627
    if seed == 10:  # 約数の多い数
        return 77777, 720720
    if seed == 11:  # 10^9 (2^9 5^9)
        return 100000, 10**9
    if seed == 12:  # 3^4 37 333667
        return 99999, 999999999
    if seed == 13:  # 乱択
        return r.range(1, 100000), r.range(1, 10**9)
    if seed == 14:  # 乱択
        return r.range(1, 100000), r.range(1, 10**9)
    if seed == 15:  # 9 個の相異なる素数の積
        return 100000, 223092870
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        n = r.range(1, 5)
        m = r.range(1, 120)
        if r.next() % 4 == 0:
            m = 1
        if r.next() % 4 == 0:
            n = 1
        return n, m
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    n, m = case(seed)
    sys.stdout.write(f"{n} {m}\n")


if __name__ == "__main__":
    main()
