#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""SPOJ PRIME1 (Prime Generator) の入力を作る。seed を 1 つ受け取り、その番号のケースを
stdout に出す。

seed 0 から 9 は本番のケース。
seed 0 は例 ((1, 10), (3, 5))。seed 1 は端 (m = 1、m = n が素数、m = n が合成数)。
seed 2 は区間の端が素数。seed 3 は幅いっぱい (10^9 - 10^5 から 10^9)。
seed 4 は 10^9 の近くの乱択 10 組 (幅 10^5)。seed 5 は全体の乱択 10 組 (幅 10^5)。
seed 6 は m = 1、n = 10^5。seed 7 は 10^9 から 10^5 おきに下がる 10 組。
seed 8 は 1 点だけの組 (2, 3, 4, 5, 6)。seed 9 は 10^9 の近くの幅 10^5 の 10 組。
seed 1000 以上は、愚直な試し割り (brute.hpp) で解ける n <= 10^5、幅 <= 2000 の入力。
"""
import sys

MASK64 = (1 << 64) - 1
LIM = 10**9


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


def base_primes(limit: int) -> list:
    sieve = bytearray([1]) * (limit + 1)
    sieve[0] = sieve[1] = 0
    for i in range(2, int(limit**0.5) + 1):
        if sieve[i]:
            for j in range(i * i, limit + 1, i):
                sieve[j] = 0
    return [i for i in range(2, limit + 1) if sieve[i]]


_BASE = base_primes(46341)


def is_prime(n: int) -> bool:
    if n < 2:
        return False
    for p in _BASE:
        if p * p > n:
            return True
        if n % p == 0:
            return n == p
    return True


def prev_prime(n: int) -> int:
    x = n
    while not is_prime(x):
        x -= 1
    return x


def case(seed: int) -> list:
    r = SplitMix64(0x9E1_5EED + seed)
    if seed == 0:  # 例
        return [(1, 10), (3, 5)]
    if seed == 1:  # 端: m = 1、m = n が素数、m = n が合成数
        return [(1, 2), (999999937, 999999937), (LIM, LIM)]
    if seed == 2:  # 区間の端が素数
        p = prev_prime(LIM - 3000)
        return [(p - 3, p + 3), (p, p + 2000), (p - 2000, p)]
    if seed == 3:  # 幅いっぱい
        return [(LIM - 100000, LIM)]
    if seed == 4:  # 10^9 の近くの乱択
        return [(lambda m: (m, m + 100000))(r.range(LIM - 1100000, LIM - 100000))
                for _ in range(10)]
    if seed == 5:  # 全体の乱択
        return [(lambda m: (m, m + 100000))(r.range(1, LIM - 100000)) for _ in range(10)]
    if seed == 6:  # m = 1 から
        return [(1, 100000)]
    if seed == 7:  # 10^5 おき
        return [(LIM - (i + 1) * 100000, LIM - i * 100000) for i in range(10)]
    if seed == 8:  # 1 点だけの組
        return [(x, x) for x in (2, 3, 4, 5, 6)]
    if seed == 9:  # 10^9 の近くの幅 10^5 の組
        return [(LIM - 100000 - i * 3, LIM - i * 3) for i in range(10)]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 3)
        qs = []
        for _ in range(t):
            m = r.range(1, 100000)
            n = min(100000, m + r.range(0, 2000))
            qs.append((m, n))
        return qs
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    qs = case(seed)
    sys.stdout.write(f"{len(qs)}\n" + "".join(f"{m} {n}\n" for m, n in qs))


if __name__ == "__main__":
    main()
