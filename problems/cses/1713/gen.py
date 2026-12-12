#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""CSES 1713 (Counting Divisors) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 11 は本番のケース。
seed 0 は例 (16, 17, 18)。seed 1 は端 (1, 2, 10^6, 999983)。seed 2 は 10^5 個すべて 10^6。
seed 3 は 1 から 10^6 の乱択。seed 4 はすべて 1。seed 5 は 1 から 100 の乱択。
seed 6 はすべて 720720 (約数を 240 個持つ)。seed 7 は 10^6 以下の素数だけの乱択。
seed 8 は 2 の冪と 3 の冪の繰り返し。seed 9 は 500000 から 10^6 の乱択。
seed 10 は 1 と 10^6 と素数の混在。seed 11 は 1 から 10^6 の乱択 10^5 個。
seed 1000 以上は、愚直な試し割り (brute.hpp) で解ける n <= 50、x <= 10^4 の入力。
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


def primes_upto(limit: int) -> list:
    sieve = bytearray([1]) * (limit + 1)
    sieve[0] = sieve[1] = 0
    for i in range(2, int(limit**0.5) + 1):
        if sieve[i]:
            for j in range(i * i, limit + 1, i):
                sieve[j] = 0
    return [i for i in range(2, limit + 1) if sieve[i]]


def case(seed: int) -> list:
    r = SplitMix64(0x1713_5EED + seed)
    if seed == 0:  # 例
        return [16, 17, 18]
    if seed == 1:  # 端: 1、素数、10^6
        return [1, 2, 3, 1000000, 999983]
    if seed == 2:  # すべて 10^6
        return [1000000] * 100000
    if seed == 3:  # 1 から 10^6 の乱択
        return [r.range(1, 1000000) for _ in range(100000)]
    if seed == 4:  # すべて 1
        return [1] * 100000
    if seed == 5:  # 1 から 100 の乱択
        return [r.range(1, 100) for _ in range(100000)]
    if seed == 6:  # 約数が 240 個の数
        return [720720] * 100000
    if seed == 7:  # 素数の乱択
        ps = primes_upto(1000000)
        return [ps[r.range(0, len(ps) - 1)] for _ in range(100000)]
    if seed == 8:  # 2 の冪と 3 の冪の繰り返し
        shapes = [1 << k for k in range(20)] + [3**k for k in range(13)]
        return [shapes[i % len(shapes)] for i in range(100000)]
    if seed == 9:  # 500000 から 10^6 の乱択
        return [r.range(500000, 1000000) for _ in range(100000)]
    if seed == 10:  # 1 と 10^6 と素数の混在
        ps = primes_upto(1000000)
        return [1 if i % 3 == 0 else 1000000 if i % 3 == 1 else ps[r.range(0, len(ps) - 1)]
                for i in range(100000)]
    if seed == 11:  # 1 から 10^6 の乱択
        return [r.range(1, 1000000) for _ in range(100000)]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        n = r.range(1, 50)
        return [r.range(1, 10000) for _ in range(n)]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    xs = case(seed)
    sys.stdout.write(f"{len(xs)}\n" + "".join(f"{x}\n" for x in xs))


if __name__ == "__main__":
    main()
