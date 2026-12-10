#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P4195 (拡張 BSGS のテンプレート) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

入力は「a p b」の行を並べ、最後に 0 0 0 を置く。各問いは a^x ≡ b (mod p) の最小の非負の x。

seed 0 は例 ((5, 58, 33) と (2, 4, 3))。seed 1 は端 (p = 1、b = 1、a = 1、a ≡ 0 mod p など)。
seed 2 は p = 2^29 で a が奇数 (互いに素) の 20 問、seed 3 は同じ p で a が偶数 (gcd > 1) の 20 問。
seed 4 は素数 999999937 で解がある乱択、seed 5 は同じ素数で乱択の b (ほとんど解が無い)。
seed 6 は p <= 10^4 の 5000 問、seed 7 は p = 2^20 と 6^8 で a が p と約数を共有する形。
seed 8 は a = p や a ≡ 0 (mod p) の形。seed 9 は Σ sqrt(p) <= 5*10^6 の上限に近い 150 問で、
p は 9*10^8 から 10^9 の素数。seed 10 は p <= 10^3 の素数で 2000 問。
seed 11 は p = 2^k 3^m の合成数で、a が p と約数を共有する形と解が無い形を混ぜる。
seed 1000 以上は、愚直解 (brute.hpp) で解ける p <= 5000 の 3 から 9 問。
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


def value_mod(a: int, p: int, l: int) -> int:
    """a^l mod p を、問題の制約 (1 <= b <= 10^9) に収まる b にする。"""
    if p == 1:
        return 1
    v = pow(a % p, l, p)
    return v if v else p


def case(seed: int) -> list:
    r = SplitMix64(0x4195_5EED + seed)
    if seed == 0:
        return [(5, 58, 33), (2, 4, 3)]
    if seed == 1:
        return [
            (1, 2, 1),
            (1, 2, 2),
            (2, 1, 5),
            (3, 2, 1),
            (2, 3, 2),
            (4, 2, 2),
            (3, 10, 10),
            (10, 10, 10),
        ]
    if seed == 2:
        p = 1 << 29
        return [(a, p, value_mod(a, p, r.range(0, 100000)))
                for a in (r.range(1, LIM - 1) | 1 for _ in range(20))]
    if seed == 3:
        p = 1 << 29
        qs = []
        for _ in range(20):
            a = min(r.range(1, LIM // 2) * 2, LIM)
            if r.range(0, 1):
                qs.append((a, p, value_mod(a, p, r.range(0, 100000))))
            else:
                qs.append((a, p, r.range(1, LIM)))
        return qs
    if seed == 4:
        p = 999999937
        qs = []
        for _ in range(30):
            a = r.range(1, LIM)
            qs.append((a, p, value_mod(a, p, r.range(0, p - 1))))
        return qs
    if seed == 5:
        p = 999999937
        return [(r.range(1, LIM), p, r.range(1, LIM)) for _ in range(30)]
    if seed == 6:
        qs = []
        for _ in range(5000):
            p = r.range(1, 10**4)
            a = r.range(1, LIM)
            if r.range(0, 1):
                qs.append((a, p, value_mod(a, p, r.range(0, 2 * p))))
            else:
                qs.append((a, p, r.range(1, LIM)))
        return qs
    if seed == 7:
        qs = []
        for p in (1 << 20, 6**8, 3**12):
            for _ in range(10):
                a = r.range(1, p)
                qs.append((a, p, value_mod(a, p, r.range(0, 2 * p))))
        return qs
    if seed == 8:
        return [
            (LIM, LIM, LIM),
            (LIM, LIM, 1),
            (LIM, LIM, LIM - 1),
            (6, 12, 12),
            (6, 12, 6),
            (12, 12, 6),
            (1000000000, 999999999, 1),
        ]
    if seed == 9:
        qs = []
        for _ in range(150):
            p = random_prime(r, 9 * 10**8, LIM)
            a = r.range(1, LIM)
            if r.range(0, 1):
                qs.append((a, p, value_mod(a, p, r.range(0, p - 1))))
            else:
                qs.append((a, p, r.range(1, LIM)))
        return qs
    if seed == 10:
        qs = []
        for _ in range(2000):
            p = random_prime(r, 1, 1000)
            qs.append((r.range(1, LIM), p, r.range(1, LIM)))
        return qs
    if seed == 11:
        qs = []
        for _ in range(60):
            p = 0
            for _ in range(8):
                cand = (1 << r.range(0, 29)) * 3 ** r.range(0, 18)
                if 2 <= cand <= LIM:
                    p = cand
                    break
            if p == 0:
                p = r.range(2, LIM)
            a = r.range(1, LIM)
            if r.range(0, 1):
                qs.append((a, p, value_mod(a, p, r.range(0, 2 * p))))
            else:
                qs.append((a, p, r.range(1, LIM)))
        return qs
    if seed >= 1000:
        qs = []
        for _ in range(r.range(3, 9)):
            p = r.range(1, 5000)
            a = r.range(1, LIM)
            if r.range(0, 1):
                qs.append((a, p, value_mod(a, p, r.range(0, 2 * p))))
            else:
                qs.append((a, p, r.range(1, LIM)))
        return qs
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    qs = case(int(sys.argv[1]))
    out = [f"{a} {p} {b}" for a, p, b in qs]
    out.append("0 0 0")
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
