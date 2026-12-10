#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P3846 (BSGS のテンプレート、p は素数) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 11 は本番のケース。
seed 0 は例 (5 2 3 で 3)。seed 1 は最小の p (3 2 2 で 1)。seed 2 は n = 1 で答え 0。
seed 3 から 5 は最大の p = 2^31 - 1 で、n = b (答え 1)、b = p - 1 (答え 1)、
b = 2 で n = p - 1 (解が無い。2 の位数は 31 で p - 1 = -1 を作らない) を並べる。
seed 6 は最大の p で解がある乱択。seed 7 は 2^31 の手前の素数で、解が無い形が多い乱択。
seed 8 と 9 は素数 999999937 と 998244353 の乱択。seed 10 は位数の小さい b = 2 と n = 2^30。
seed 11 は小さい素数の乱択で、解がある形と無い形を混ぜる。
seed 1000 以上は、愚直解 (brute.hpp) で解ける p <= 10^4 の乱択。
"""
import sys

MASK64 = (1 << 64) - 1
P_MAX = (1 << 31) - 1  # 2^31 - 1 は素数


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


def is_prime(n: int) -> bool:
    if n < 2:
        return False
    for p in (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37):
        if n % p == 0:
            return n == p
    d, s = n - 1, 0
    while d % 2 == 0:
        d //= 2
        s += 1
    for a in (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37):
        x = pow(a, d, n)
        if x in (1, n - 1):
            continue
        for _ in range(s - 1):
            x = x * x % n
            if x == n - 1:
                break
        else:
            return False
    return True


def random_prime(r: SplitMix64, lo: int, hi: int) -> int:
    lo = max(lo, 3)
    if lo % 2 == 0:
        lo += 1
    if hi % 2 == 0:
        hi -= 1
    while True:
        p = r.range(lo, hi) | 1
        if is_prime(p):
            return p


def prev_prime(n: int) -> int:
    if n % 2 == 0:
        n -= 1
    while not is_prime(n):
        n -= 2
    return n


def case(seed: int) -> tuple:
    r = SplitMix64(0x3846_5EED + seed)
    if seed == 0:
        return 5, 2, 3
    if seed == 1:
        return 3, 2, 2
    if seed == 2:
        p = random_prime(r, 3, 10**6)
        return p, r.range(2, p - 1), 1
    if seed == 3:
        return P_MAX, 2, 2
    if seed == 4:
        return P_MAX, P_MAX - 1, P_MAX - 1
    if seed == 5:
        return P_MAX, 2, P_MAX - 1
    if seed == 6:
        p = P_MAX
        b = r.range(2, p - 1)
        l = r.range(1, p - 1)
        return p, b, pow(b, l, p)
    if seed == 7:
        p = prev_prime(P_MAX - 2)
        return p, r.range(2, p - 1), r.range(1, p - 1)
    if seed == 8:
        p = 999999937
        b = r.range(2, p - 1)
        l = r.range(1, p - 1)
        return p, b, pow(b, l, p)
    if seed == 9:
        p = 998244353
        return p, r.range(2, p - 1), r.range(1, p - 1)
    if seed == 10:
        return P_MAX, 2, 1 << 30
    if seed == 11:
        p = random_prime(r, 3, 1000)
        b = r.range(2, p - 1)
        if r.range(0, 1):
            return p, b, pow(b, r.range(0, p - 1), p)
        return p, b, r.range(1, p - 1)
    if seed >= 1000:
        p = random_prime(r, 3, 10**4)
        b = r.range(2, p - 1)
        if r.range(0, 1):
            return p, b, pow(b, r.range(0, p - 1), p)
        return p, b, r.range(1, p - 1)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    p, b, n = case(int(sys.argv[1]))
    sys.stdout.write(f"{p} {b} {n}\n")


if __name__ == "__main__":
    main()
