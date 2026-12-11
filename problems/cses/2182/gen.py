#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""CSES 2182 (Divisor Analysis) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 11 は本番のケース。
seed 0 は例 (2^2 * 3^1)。seed 1 は 1 個 (2^1)。seed 2 は 1 個で指数が最大 (2^(10^9))。
seed 3 は x が最大 (999983^(10^9))。seed 4 は 10^6 以下のすべての素数 (78498 個) で k = 1。
seed 5 は同じ素数で k = 2 (すべて偶数なので約数の個数が奇数)。seed 6 は同じ素数で k が乱択。
seed 7 は約数の個数が 2(10^9+6) の倍数になる形 (k = 3 と 500000002)。
seed 8 は 1000 個の素数で k = 10^9。seed 9 は 2 と 999983。seed 10 は 2^1 3^2 5^3。
seed 11 は 10^6 以下のすべての素数で k = 2^29 (偶数)。
seed 1000 以上は、約数を全部作る愚直解 (brute.hpp) で解ける小さい入力。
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
    comp = bytearray(limit + 1)
    ps = []
    for i in range(2, limit + 1):
        if not comp[i]:
            ps.append(i)
            if i * i <= limit:
                comp[i * i : limit + 1 : i] = b"\x01" * (((limit - i * i) // i) + 1)
    return ps


def case(seed: int) -> list:
    r = SplitMix64(0x2182_5EED + seed)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力 (N <= 10^18 に抑える)
        ps = primes_upto(1000)
        pairs = []
        prod = 1
        n = r.range(1, 4)
        used = set()
        for _ in range(n):
            for _try in range(200):
                i = r.range(0, len(ps) - 1)
                if i in used:
                    continue
                x = ps[i]
                k = r.range(1, 6)
                if prod * x**k > 10**18:
                    k = 1
                    if prod * x > 10**18:
                        continue
                used.add(i)
                pairs.append((x, k))
                prod *= x**k
                break
        return pairs or [(2, 1)]
    if seed == 0:  # 例
        return [(2, 2), (3, 1)]
    if seed == 1:
        return [(2, 1)]
    if seed == 2:
        return [(2, 10**9)]
    if seed == 3:
        return [(999983, 10**9)]
    ps = primes_upto(10**6)
    if seed == 4:
        return [(x, 1) for x in ps]
    if seed == 5:
        return [(x, 2) for x in ps]
    if seed == 6:
        return [(x, r.range(1, 10**9)) for x in ps]
    if seed == 7:  # 約数の個数が 2(10^9+6) になる
        return [(2, 3), (3, 500000002)]
    if seed == 8:
        return [(x, 10**9) for x in ps[:1000]]
    if seed == 9:
        return [(2, 1), (999983, 1)]
    if seed == 10:
        return [(2, 1), (3, 2), (5, 3)]
    if seed == 11:
        return [(x, 2**29) for x in ps]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    pairs = case(seed)
    out = [str(len(pairs))]
    out += [f"{x} {k}" for x, k in pairs]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
