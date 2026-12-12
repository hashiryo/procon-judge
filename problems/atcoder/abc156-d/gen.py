#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""ABC 156 D (Bouquet) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 13 は本番のケース。2 <= n <= 10^9、1 <= a < b <= min(n, 2*10^5) で、
1 行に n、a、b を書く。
seed 0 は例 1 (4 1 3)。seed 1 は例 2 (1000000000 141421 173205)。
seed 2 は n = 2、a = 1、b = 2 の角 (答え 0)。seed 3 は b が上限 2*10^5。
seed 4 は a = 1、b = 2 (2 項だけ除く)。seed 5 は n = 3、a = 1、b = 2。
seed 6 は a = 100000、b = 200000。seed 7 は n = 2*10^5、a = 1、b = 2*10^5 (n が小さい上限)。
seed 8 は a と b が隣り合う大きい値。seed 9 は a = 99999、b = 100000。
seed 10 は a = 1、b = 2*10^5。seed 11 は a = 2、b = 2*10^5。
seed 12 は n = 999999999 で a と b が上限の近く。seed 13 は a、b が隣り合う。
seed 1000 以上は、パスカルの三角形で C(n, k) を全部作る愚直解 (brute.hpp) が解ける
小さい入力 (2 <= n <= 20) で、a = 1 と b = n の角も混ぜる。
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
    r = SplitMix64(0x156D + seed)
    if seed == 0:  # 例 1
        return 4, 1, 3
    if seed == 1:  # 例 2
        return 1000000000, 141421, 173205
    if seed == 2:  # 角 (答え 0)
        return 2, 1, 2
    if seed == 3:  # b が上限
        return 1000000000, 199999, 200000
    if seed == 4:  # a = 1、b = 2
        return 1000000000, 1, 2
    if seed == 5:  # 小さい n
        return 3, 1, 2
    if seed == 6:
        return 1000000000, 100000, 200000
    if seed == 7:  # n が小さい上限
        return 200000, 1, 200000
    if seed == 8:  # 隣り合う大きい値
        return 1000000000, 141421, 141422
    if seed == 9:
        return 1000000000, 99999, 100000
    if seed == 10:
        return 1000000000, 1, 200000
    if seed == 11:
        return 1000000000, 2, 200000
    if seed == 12:
        return 999999999, 199998, 199999
    if seed == 13:
        return 1000000000, 173204, 173205
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        n = r.range(2, 20)
        a = r.range(1, n - 1)
        b = r.range(a + 1, n)
        if r.next() % 4 == 0:
            a = 1
        if r.next() % 5 == 0:
            b = n
        return n, a, b
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    n, a, b = case(seed)
    sys.stdout.write(f"{n} {a} {b}\n")


if __name__ == "__main__":
    main()
