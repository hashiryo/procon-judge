#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""SPOJ SUMPRIM2 (Sum of primes (reverse mode)) の入力 S を作る。seed を 1 つ受け取り、その番号の S を stdout に出す。

S は「2 から小さい順に素数を足して、P で止めたときの和」なので、先に P を決めて S を出す。

seed 0 から 16 は本番のケース。大きい P は、10^6 から 10^12 までの素数の和の定数
(ANCHOR、下の表) から、その上にある素数の分を区間篩で引いて作る。
seed 0 は例 (S = 77、P = 19)、seed 1 は例 (S = 24739512092254535、P = 999999937)。
seed 2 から 4 は小さい端 (P = 2、3、7)。
seed 5 は P = 10^6 以下の最大の素数、seed 6 は 10^7 以下、seed 14 は 10^8 以下、
seed 9 は 10^10 以下、seed 10 は 10^11 以下、seed 12 は 10^12 以下。
seed 7、8、11、13、15 は 10^8、10^9、10^11、10^12、10^6 の少し下の素数。
seed 16 は 10^12 の 10^5 から 2*10^6 だけ下の乱択。
seed 1000 以上は、愚直な篩と累積和 (brute.hpp) で解ける P <= 200000 の入力で、
P を splitmix64 で選ぶ。
"""
import sys

# 10^k 以下の素数の和 (Σ_{p <= 10^k} p)。2 つの独立な Lucy の DP の実装で一致を確かめた。
ANCHOR = {
    6: 37550402023,
    7: 3203324994356,
    8: 279209790387276,
    9: 24739512092254535,
    10: 2220822432581729238,
    11: 201467077743744681014,
    12: 18435588552550705911377,
}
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


def base_primes(limit: int) -> list:
    """limit 以下の素数。"""
    comp = bytearray(limit + 1)
    ps = []
    for i in range(2, limit + 1):
        if not comp[i]:
            ps.append(i)
            if i * i <= limit:
                step = i
                start = i * i
                comp[start : limit + 1 : step] = b"\x01" * (((limit - start) // step) + 1)
    return ps


def primes_in(lo: int, hi: int, base: list) -> list:
    """[lo, hi] の素数を昇順に返す。基底の素数が hi の平方根より大きいこと。"""
    if lo < 2:
        lo = 2
    if lo > hi:
        return []
    size = hi - lo + 1
    mark = bytearray(size)
    for p in base:
        if p * p > hi:
            break
        start = max(p * p, (lo + p - 1) // p * p)
        if start > hi:
            continue
        step = p
        mark[start - lo : size : step] = b"\x01" * (((hi - start) // step) + 1)
    return [lo + i for i in range(size) if not mark[i]]


def from_anchor(k: int, offset: int, base: list) -> int:
    """P = 10^k - offset 以下の最大の素数にして、S = Σ_{p <= P} p を返す。"""
    top = 10**k
    lo = top - offset
    ps = primes_in(lo - 100000, top, base)
    p = max(x for x in ps if x <= lo)
    return ANCHOR[k] - sum(x for x in ps if x > p)


def small_case(r: SplitMix64) -> int:
    """P <= 200000 を選び、S = Σ_{p <= P} p を篩で出す。"""
    base = base_primes(1000)
    p = max(x for x in primes_in(2, 200000, base) if x <= r.range(2, 200000))
    return sum(x for x in primes_in(2, p, base))


def case(seed: int) -> int:
    r = SplitMix64(0x5C0DE_5EED + seed)
    if seed == 0:  # 例 1
        return 77
    if seed == 1:  # 例 2
        return 24739512092254535
    if seed == 2:
        return 2
    if seed == 3:
        return 5
    if seed == 4:
        return 17
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        return small_case(r)
    base = base_primes(10**6)
    if seed == 5:  # P = 10^6 以下の最大の素数
        return from_anchor(6, 0, base)
    if seed == 6:  # P = 10^7 以下
        return from_anchor(7, 0, base)
    if seed == 7:  # 10^8 の少し下
        return from_anchor(8, 12345, base)
    if seed == 8:  # 10^9 の少し下
        return from_anchor(9, 777777, base)
    if seed == 9:  # P = 10^10 以下
        return from_anchor(10, 0, base)
    if seed == 10:  # P = 10^11 以下
        return from_anchor(11, 0, base)
    if seed == 11:  # 10^11 の少し下
        return from_anchor(11, 1000000, base)
    if seed == 12:  # P = 10^12 以下 (最大)
        return from_anchor(12, 0, base)
    if seed == 13:  # 10^12 の少し下
        return from_anchor(12, 999999, base)
    if seed == 14:  # P = 10^8 以下
        return from_anchor(8, 0, base)
    if seed == 15:  # 10^6 の少し下
        return from_anchor(6, 1000, base)
    if seed == 16:  # 10^12 のすぐ下の乱択
        return from_anchor(12, r.range(100000, 2000000), base)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    sys.stdout.write(f"{case(seed)}\n")


if __name__ == "__main__":
    main()
