#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P4777 (EXCRT) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。1 <= n <= 10^5、1 <= a_i <= 10^12、0 <= b_i <= 10^12、
法の最小公倍数が 10^18 以下で、解が必ずある形にする。解があることは、先に x を決めて
b_i = x mod a_i とすることで保証する。
seed 0 は例 (11 6、25 9、33 17)。seed 1 は角 (法が 1、b = 0、法が互いに素でない組、
b が法より大きい組、x = 0)。seed 2 は法の最小公倍数が 10^18 に近い組。seed 3 は
n = 10^5 で法がすべて 10^12。seed 4 は n = 10^5 で法が 2 の冪 (lcm は 2^40 まで)。
seed 5 は n = 10^5 で法が小さい素数の冪。seed 6 は n = 10^5 で法が 1 と滑らかな数の
混ざり。seed 7 は 10^12 に近い法と 10^6 の法 (lcm が 10^18 に近い)。seed 8 は大きい
共通因数を持つ法の組。seed 9 は乱択の混ざり。
seed 1000 以上は、最小公倍数まで試す愚直解 (brute.hpp) が解ける小さい入力
(n <= 5、法 <= 12、lcm <= 20 万ほど) で、解が無い組も混ぜる。
"""
import math
import sys

MASK64 = (1 << 64) - 1
LIMIT = 10**12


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

    def pick(self, xs: list) -> int:
        return xs[self.next() * len(xs) >> 64]


def consistent(r: SplitMix64, a: list) -> list:
    """解が必ずある組。x を決めて b_i = x mod a_i にする。"""
    lcm = 1
    for m in a:
        lcm = lcm // math.gcd(lcm, m) * m
    x = r.range(0, lcm - 1)
    return [(m, x % m) for m in a]


def case(seed: int) -> list:
    r = SplitMix64(0x4777 + seed)
    if seed == 0:  # 例
        return [(11, 6), (25, 9), (33, 17)]
    if seed == 1:  # 角 (x = 0 の組)
        return [
            (1, 0),
            (1, LIMIT),
            (LIMIT, 0),
            (LIMIT, LIMIT),
            (6, 0),
            (10, 0),
            (4, 0),
            (12, 0),
            (18, 0),
            (8, 0),
            (2, 0),
            (9, 0),
        ]
    if seed == 2:  # lcm が 10^18 に近い組、b が法より大きい組を混ぜる
        a = [999999999989, 999999]
        assert math.gcd(*a) == 1
        lcm = a[0] * a[1]
        x = r.range(0, lcm - 1)
        return [(a[0], x % a[0]), (a[1], x % a[1] + a[1])]
    if seed == 3:  # n = 10^5、法がすべて 10^12
        x = r.range(0, LIMIT - 1)
        return [(LIMIT, x)] * 100000
    if seed == 4:  # n = 10^5、法が 2 の冪
        x = r.range(0, (1 << 40) - 1)
        a = [1 << r.range(0, 40) for _ in range(100000)]
        return [(m, x % m) for m in a]
    if seed == 5:  # n = 10^5、法が小さい素数の冪
        pool = [1, 2, 3, 4, 5, 7, 8, 9, 11, 13, 25, 27, 32, 49, 121, 125, 169, 243]
        x = r.range(0, 10**15)
        a = [r.pick(pool) for _ in range(100000)]
        return [(m, x % m) for m in a]
    if seed == 6:  # n = 10^5、法が 1 と滑らかな数の混ざり
        pool = [1, 1, 6, 10, 12, 15, 30, 36, 60, 210, 360, 2310, 5040, 30030, 510510]
        x = r.range(0, 10**14)
        a = [r.pick(pool) for _ in range(100000)]
        return [(m, x % m) for m in a]
    if seed == 7:  # 10^12 に近い法、x が lcm の近く
        a = [999999999989, 999999]
        lcm = a[0] * a[1]
        x = lcm - r.range(1, 1000)
        return [(m, x % m) for m in a]
    if seed == 8:  # 大きい共通因数を持つ法
        a = [(1 << 20) * 3**12, (1 << 19) * 3**12, (1 << 20) * 3**11, (1 << 18) * 3**12]
        return consistent(r, a)
    if seed == 9:  # 乱択の混ざり
        a = []
        for _ in range(r.range(1, 100)):
            a.append(r.pick([1, 2, 6, 30, 210, 2310, 30030, 510510, 9699690, 223092870]))
        return consistent(r, a)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        n = r.range(1, 5)
        a = [r.range(1, 12) for _ in range(n)]
        if r.next() & 1:
            # 解が無いかもしれない組 (法と余りを別々に選ぶ)
            b = [r.range(0, 15) for _ in range(n)]
            return list(zip(a, b))
        lcm = 1
        for m in a:
            lcm = lcm // math.gcd(lcm, m) * m
        x = r.range(0, min(lcm, 5000) - 1)
        return [(m, x % m) for m in a]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    qs = case(seed)
    out = [str(len(qs))]
    out.extend(f"{a} {b}" for a, b in qs)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
