#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 SP34096 (SPOJ DIVCNTK の写し) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 7 は本番のケース。公式の 5 ファイルごとの T と n の上限を真似る。
seed 0 は例 ((1,3), (2,3), (3,3), (10,3), (100,3))、seed 1 は n <= 10^4 で T = 10^4、
seed 2 から 5 は T を 300, 75, 15, 5 に絞って n の上限を 10^7, 10^8, 10^9, 10^10 に上げる。
k は 1 から 10^10 の乱択に、2 や 3 のような小さい値を混ぜる。
seed 6 は端 (n = 1、k = 1、k = 10^10、n = 10^10 の組み合わせ)、seed 7 は n <= 10^6 の乱択。
seed 1000 以上は、愚直な篩 (brute.hpp) で解ける n <= 2*10^4 の入力で、k は小さい値と 10^10 の近くを混ぜる。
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

    def ints(self, n: int, lo: int, hi: int) -> list:
        return [self.range(lo, hi) for _ in range(n)]


def pairs(r: SplitMix64, t: int, n_hi: int) -> list:
    out = []
    for i in range(t):
        n = r.range(1, n_hi)
        k = (2, 3, 10)[i % 3] if i % 7 == 0 else r.range(1, 10**10)
        out.append((n, k))
    return out


def case(seed: int) -> list:
    r = SplitMix64(0x34096_5EED + seed)
    if seed == 0:  # 例
        return [(1, 3), (2, 3), (3, 3), (10, 3), (100, 3)]
    if seed == 1:  # 公式 #1: 1 <= n <= 10^4 (T は全体の上限 10^4)
        return pairs(r, 10000, 10**4)
    if seed == 2:  # #2: T <= 300, n <= 10^7
        return pairs(r, 300, 10**7)
    if seed == 3:  # #3: T <= 75, n <= 10^8
        return pairs(r, 75, 10**8)
    if seed == 4:  # #4: T <= 15, n <= 10^9
        return pairs(r, 15, 10**9)
    if seed == 5:  # #5: T <= 5, n <= 10^10
        return pairs(r, 5, 10**10)
    if seed == 6:  # 端
        return [(1, 1), (1, 10**10), (10**10, 1), (10**10, 10**10), (10**10, 2), (2, 10**10)]
    if seed == 7:  # 乱択
        return pairs(r, 200, 10**6)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 10)
        out = []
        for i in range(t):
            n = r.range(1, 20000)
            k = (1, 2, 3, 7, 10**10, 10**10 - 1)[r.next() % 6]
            if k >= 7 and k < 10**10:
                k = r.range(1, 10**10)
            out.append((n, k))
        return out
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    qs = case(seed)
    out = [str(len(qs))]
    out.extend(f"{n} {k}" for n, k in qs)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
