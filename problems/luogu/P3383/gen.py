#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P3383 (k 番目の素数、n = 10^8、q <= 10^6) の入力を作る。seed を 1 つ受け取り、
その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。
seed 0 は例 (n = 100、k = 1..5)。seed 1 は端 (n = 10^8 で k = 1 と k = π(n) = 5761455)。
seed 2 は n = 10^8、q = 10^6 の乱択。seed 3 は q = 10^6 で全部 k = π(n)。
seed 4 は q = 10^6 で k = 1..10^6 の昇順。seed 5 は k を π(n) の近くに寄せた 10^6 問。
seed 6 は n = 2、k = 1。seed 7 は n = 3、k = 1, 2。seed 8 は π(n) 付近の乱択 10^6 問。
seed 9 は小さい k の繰り返し 10^6 問。
seed 1000 以上は、愚直な篩 (brute.hpp) で解ける n <= 10^6、q <= 100 の入力。
"""
import sys

MASK64 = (1 << 64) - 1
PI_1E8 = 5761455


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


def case(seed: int) -> tuple:
    r = SplitMix64(0x3383_5EED + seed)
    if seed == 0:  # 例
        return 100, [1, 2, 3, 4, 5]
    if seed == 1:  # 端: k = 1 と π(10^8)
        return 10**8, [1, PI_1E8]
    if seed == 2:  # 制約いっぱいの乱択
        return 10**8, [r.range(1, PI_1E8) for _ in range(1000000)]
    if seed == 3:  # 全部 k = π(n)
        return 10**8, [PI_1E8] * 1000000
    if seed == 4:  # k = 1..10^6 の昇順
        return 10**8, list(range(1, 1000001))
    if seed == 5:  # π(n) の近くに寄せた問い
        return 10**8, [PI_1E8 - r.range(0, 1000) for _ in range(1000000)]
    if seed == 6:  # 最小の n
        return 2, [1]
    if seed == 7:  # n = 3
        return 3, [1, 2]
    if seed == 8:  # π(n) 付近の乱択
        return 10**8, [r.range(PI_1E8 - 10000, PI_1E8) for _ in range(1000000)]
    if seed == 9:  # 小さい k の繰り返し
        return 10**8, [1 + i % 1000 for i in range(1000000)]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        n = r.range(2, 1000000)
        pi = len(primes_upto(n))
        q = r.range(1, 100)
        return n, [r.range(1, pi) for _ in range(q)]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    n, ks = case(seed)
    sys.stdout.write(f"{n} {len(ks)}\n" + "".join(f"{k}\n" for k in ks))


if __name__ == "__main__":
    main()
