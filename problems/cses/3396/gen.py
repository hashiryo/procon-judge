#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""CSES 3396 (Next Prime) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 11 は本番のケース。
seed 0 は例 (1, 2, 3, 42, 1337)。seed 1 は端 (1, 2, 3, 10^12 とその手前)。seed 2 は素数そのもの
(10^12 の前後の素数と小さい素数)。seed 3 は 10^12 の前後の素数の 1 つ手前。seed 4 は
10^12 の手前 2×10^5 の幅でいちばん広い素数の間隔の所 (5 問) と 10^12 付近の乱択 (15 問)。
seed 5 は 10^12 付近の乱択 20 問。seed 6 は 1 から 10^12 の乱択 20 問。seed 7 は 10 の冪。
seed 8 は 10^12 から下へ連番 20 個。seed 9 は小さい合成数。seed 10 はすべて 10^12。
seed 11 は小さい数と 10^12 付近の混在。seed 1000 以上は、愚直な試し割り (brute.hpp) で
解ける t <= 10、n <= 10^6 の入力。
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
    """Miller-Rabin の底 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37。10^12 では決定的。"""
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


def prev_prime(n: int) -> int:
    x = n - 1
    while not is_prime(x):
        x -= 1
    return x


def base_primes(limit: int) -> list:
    sieve = bytearray([1]) * (limit + 1)
    sieve[0] = sieve[1] = 0
    for i in range(2, int(limit**0.5) + 1):
        if sieve[i]:
            for j in range(i * i, limit + 1, i):
                sieve[j] = 0
    return [i for i in range(2, limit + 1) if sieve[i]]


def widest_gap(lo: int, hi: int) -> tuple:
    """[lo, hi] の素数を篩い、隣り合う素数の間隔がいちばん広い組 (a, b) を返す。"""
    base = base_primes(int(hi**0.5) + 1)
    comp = bytearray(hi - lo + 1)
    for p in base:
        start = max(p * p, (lo + p - 1) // p * p)
        for x in range(start, hi + 1, p):
            comp[x - lo] = 1
    ps = [x for x in range(lo, hi + 1) if not comp[x - lo]]
    best = (ps[0], ps[1])
    for a, b in zip(ps, ps[1:]):
        if b - a > best[1] - best[0]:
            best = (a, b)
    return best


def small_primes(limit: int) -> list:
    return base_primes(limit)


def case(seed: int) -> list:
    r = SplitMix64(0x3396_5EED + seed)
    if seed == 0:  # 例
        return [1, 2, 3, 42, 1337]
    if seed == 1:  # 端
        return [1, 2, 3, 1000000000000, 999999999999]
    if seed == 2:  # 素数そのもの
        ps = [prev_prime(10**12 + 1 - k * 1000) for k in range(5)]
        return ps + [2, 3, 5, 7, 11, 13]
    if seed == 3:  # 素数の 1 つ手前
        ps = [prev_prime(10**12 + 1 - k * 5000) for k in range(5)]
        return [p - 1 for p in ps] + [1, 2, 4, 6, 10]
    if seed == 4:  # いちばん広い素数の間隔と、10^12 付近の乱択
        a, b = widest_gap(10**12 - 200000, 10**12)
        hard = [b - 1, b - 2, a, a + 1, a + 2]  # どれも次の素数が b になる
        rest = [r.range(10**12 - 1000000, 10**12) for _ in range(15)]
        return hard + rest
    if seed == 5:  # 10^12 付近の乱択
        return [r.range(10**12 - 1000000, 10**12) for _ in range(20)]
    if seed == 6:  # 1 から 10^12 の乱択
        return [r.range(1, 10**12) for _ in range(20)]
    if seed == 7:  # 10 の冪
        return [10**k + d for k in range(1, 13) for d in (0, -1)][:20]
    if seed == 8:  # 10^12 から下へ連番
        return [10**12 - i for i in range(20)]
    if seed == 9:  # 小さい合成数
        return [4, 6, 8, 9, 10, 12, 14, 15, 16, 18, 20, 21, 22, 24, 25, 26, 27, 28, 30, 32]
    if seed == 10:  # すべて 10^12
        return [10**12] * 20
    if seed == 11:  # 小さい数と 10^12 付近の混在
        small = small_primes(100)
        return [small[r.range(0, len(small) - 1)] for _ in range(10)] + [
            r.range(10**12 - 1000000, 10**12) for _ in range(10)
        ]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 10)
        return [r.range(1, 1000000) for _ in range(t)]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ns = case(seed)
    sys.stdout.write(f"{len(ns)}\n" + "".join(f"{n}\n" for n in ns))


if __name__ == "__main__":
    main()
