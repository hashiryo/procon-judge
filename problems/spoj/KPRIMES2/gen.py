#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""SPOJ KPRIMES2 (Finding the Kth Prime (Hard)) の入力を作る。seed を 1 つ受け取り、
その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。
seed 0 は例 (k = 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000)。
seed 1 は端 (k = 1 と k = 5×10^7)。seed 2 は 10^5 問の乱択。
seed 3 は 10^5 問すべて k = 5×10^7。seed 4 は k = 1..10^5 の昇順。
seed 5 は k を最大の近くに寄せた 10^5 問。seed 6 はすべて k = 1。
seed 7 は小さい k (1..1000) の乱択 10^5 問。seed 8 は k を 499 おきに散らした 10^5 問。
seed 9 は 4.9×10^7 から 5×10^7 の乱択 10^5 問。
seed 1000 以上は、愚直な篩 (brute.hpp) で解ける k <= 10000、q <= 50 の入力。
"""
import sys

MASK64 = (1 << 64) - 1
KMAX = 50000000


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


def case(seed: int) -> list:
    r = SplitMix64(0x2E2_5EED + seed)
    if seed == 0:  # 例
        return [1, 10, 100, 1000, 10000, 100000, 1000000, 10000000]
    if seed == 1:  # 端
        return [1, KMAX]
    if seed == 2:  # 制約いっぱいの乱択
        return [r.range(1, KMAX) for _ in range(100000)]
    if seed == 3:  # すべて k = 最大
        return [KMAX] * 100000
    if seed == 4:  # 昇順
        return list(range(1, 100001))
    if seed == 5:  # 最大の近く
        return [KMAX - r.range(0, 1000) for _ in range(100000)]
    if seed == 6:  # すべて k = 1
        return [1] * 100000
    if seed == 7:  # 小さい k の乱択
        return [r.range(1, 1000) for _ in range(100000)]
    if seed == 8:  # 散らした k
        return [1 + i * 499 for i in range(100000)]
    if seed == 9:  # 大きい側の乱択
        return [r.range(KMAX - 1000000, KMAX) for _ in range(100000)]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        q = r.range(1, 50)
        return [r.range(1, 10000) for _ in range(q)]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ks = case(seed)
    sys.stdout.write(f"{len(ks)}\n" + "".join(f"{k}\n" for k in ks))


if __name__ == "__main__":
    main()
