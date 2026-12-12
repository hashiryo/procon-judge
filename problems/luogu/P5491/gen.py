#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P5491 (【模板】二次剩余) の入力を作る。seed を 1 つ受け取り、その番号のケースを
stdout に出す。1 ケースは 1 行の T と T 行の (N, p)。p はすべて奇素数で、gen.py の中で
素数であることを確かめる。

seed 0 は例 (5 と 4 と 0 を p = 1000000009 と 19260817 で)。
seed 1 は N = 0 と、N が p の倍数になる問い。
seed 2 は解が無い問い。
seed 3 は p ≡ 3 (mod 4) と p ≡ 1 (mod 4) の両方。
seed 4 は p ≡ 5 (mod 8) と p ≡ 1 (mod 8) の両方。
seed 5 は p - 1 の 2 の指数が大きい p (65537、998244353 など)。
seed 6 は 10^9 の近くの p で、N を 0 から 10^9 + 9 まで乱択した 10^4 問。
seed 7 は N が p 以上の問い (p は小さい)。
seed 8 は N = x^2、x^2 - 1、x^2 + 1 の形。
seed 9 は解が無い問いだけの 10^4 問。
seed 10 は小さい p (3、5、7) の N を全部並べる。
seed 11 は p = 1000000009 で T = 10^4 の上限。
seed 1000 以上は、x を 0 から順に試す brute.hpp で解ける p <= 30000 の 1 から 4 問。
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
        if x == 1 or x == n - 1:
            continue
        for _ in range(s - 1):
            x = x * x % n
            if x == n - 1:
                break
        else:
            return False
    return True


def primes_below(limit: int) -> list:
    sieve = bytearray([1]) * limit
    sieve[0:2] = b"\0\0"
    for i in range(2, int(limit**0.5) + 1):
        if sieve[i]:
            sieve[i * i : limit : i] = bytearray(len(range(i * i, limit, i)))
    return [i for i in range(limit) if sieve[i]]


def is_residue(n: int, p: int) -> bool:
    n %= p
    return n == 0 or pow(n, (p - 1) // 2, p) == 1


def nonresidue(p: int) -> int:
    for n in range(2, p):
        if not is_residue(n, p):
            return n
    raise SystemExit(f"p = {p} に非剰余がありません")


PMAX = 10**9 + 9
BIG_PRIMES = [1000000007, 1000000009, 998244353, 999999937, 19260817]


def check(qs: list) -> list:
    assert 1 <= len(qs) <= 10**4
    for n, p in qs:
        assert 0 <= n <= PMAX and 0 <= p <= PMAX and is_prime(p) and p >= 3
    return qs


def case(seed: int) -> list:
    r = SplitMix64(0x5491_5EED + seed)
    if seed == 0:  # 例
        return [(5, 1000000009), (4, 1000000009), (0, 19260817)]
    if seed == 1:  # N = 0 と p の倍数
        qs = [(0, p) for p in (3, 5, 7, 13, 17, 65537, 1000000007, 1000000009, 19260817)]
        for p in (3, 5, 7, 13, 17, 101, 1009, 10007):
            for k in (1, 2, 3):
                if k * p <= PMAX:
                    qs.append((k * p, p))
        return check(qs)
    if seed == 2:  # 解が無い問い
        return check([(nonresidue(p), p) for p in (3, 5, 7, 11, 13, 17, 19, 23, 29, *BIG_PRIMES)])
    if seed == 3:  # p ≡ 3 と p ≡ 1 (mod 4)
        qs = []
        for p in (3, 7, 11, 19, 23, 31, 43, 47, 59, 67, 71, 79, 83, 103, 107, 127, 131, 139, 151, 163):
            qs.append(((r.next() % p) ** 2 % p, p))
            qs.append((nonresidue(p), p))
        for p in (5, 13, 17, 29, 37, 41, 53, 61, 73, 89, 97, 101, 109, 113, 137, 149, 157, 173, 181, 193):
            qs.append(((r.next() % p) ** 2 % p, p))
            qs.append((nonresidue(p), p))
        return check(qs)
    if seed == 4:  # p ≡ 5 と p ≡ 1 (mod 8)
        qs = []
        for p in (5, 13, 29, 37, 53, 61, 101, 109, 149, 157, 173, 181, 197, 269, 277, 293):
            for _ in range(3):
                qs.append(((r.next() % p) ** 2 % p, p))
            qs.append((nonresidue(p), p))
        for p in (17, 41, 73, 89, 97, 113, 137, 193, 233, 241, 257, 281, 313, 337, 353, 401):
            for _ in range(3):
                qs.append(((r.next() % p) ** 2 % p, p))
            qs.append((nonresidue(p), p))
        return check(qs)
    if seed == 5:  # 2 の指数が大きい p
        qs = []
        for p in (65537, 998244353, 19260817, 1000000009):
            for _ in range(25):
                qs.append(((r.next() % p) ** 2 % p, p))
            qs.append((nonresidue(p), p))
        return check(qs)
    if seed == 6:  # 10^9 の近くの p と、N の乱択 10^4 問
        qs = []
        for _ in range(10**4):
            p = BIG_PRIMES[r.next() % len(BIG_PRIMES)]
            qs.append((r.range(0, PMAX), p))
        return check(qs)
    if seed == 7:  # N が p 以上
        ps = primes_below(1000)[1:]  # 2 は奇素数でない
        qs = []
        for _ in range(2000):
            p = ps[r.next() % len(ps)]
            qs.append((r.range(p, PMAX), p))
        return check(qs)
    if seed == 8:  # x^2、x^2 - 1、x^2 + 1
        qs = []
        for p in (3, 7, 17, 65537, 1000000007, 1000000009, 998244353):
            for _ in range(100):
                x = r.range(0, p - 1)
                sq = x * x % p
                qs.append((sq, p))
                if sq > 0:
                    qs.append((sq - 1, p))
                qs.append((sq + 1 if sq + 1 < p else 0, p))
        return check(qs)
    if seed == 9:  # 解が無い問いだけの 10^4 問
        qs = []
        for p in (1000000007, 1000000009):
            for _ in range(5000):
                n = r.range(2, p - 1)
                while is_residue(n, p):
                    n = r.range(2, p - 1)
                qs.append((n, p))
        return check(qs)
    if seed == 10:  # 小さい p の N を全部
        qs = []
        for p in (3, 5, 7):
            for n in range(0, 2 * p + 1):
                qs.append((n, p))
        return check(qs)
    if seed == 11:  # p = 1000000009 で T = 10^4
        return check([(r.range(0, PMAX), 1000000009) for _ in range(10**4)])
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        ps = primes_below(30000)[1:]  # 2 は奇素数でない
        t = r.range(1, 4)
        qs = []
        for _ in range(t):
            p = ps[r.next() % len(ps)]
            qs.append((r.range(0, 2 * p), p))
        return check(qs)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    qs = case(seed)
    out = [str(len(qs))]
    out.extend(f"{n} {p}" for n, p in qs)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
