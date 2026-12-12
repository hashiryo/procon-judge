#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""SPOJ TDPRIMES (Printing some primes) の入力を作る。seed を 1 つ受け取り、その番号の
ケースを stdout に出す。ハーネスは上限 n を読み、n 未満の素数を 100 個おきに出す。

seed 0 から 9 は本番のケース。
seed 0 は本番の n = 10^8。seed 1 は n = 1 (素数なし)。seed 2 は n = 3 ([2])。
seed 3 は n = 4 (素数は 2 と 3 で、1 個目だけ)。seed 4 は n = 547 (100 個目の直前まで)。
seed 5 は n = 548 (101 個目の 547 を含む)。seed 6 は n = 10^5。
seed 7 は n = 99999989 (10^8 未満の最大の素数ちょうど)。seed 8 は n = 99999990。
seed 9 は n = 99999999 (10^8 未満の最大)。seed 1000 以上は、愚直な篩 (brute.hpp) で
解ける n <= 10^6 の入力。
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


def case(seed: int) -> int:
    r = SplitMix64(0x7D2_5EED + seed)
    if seed == 0:
        return 10**8
    if seed == 1:
        return 1
    if seed == 2:
        return 3
    if seed == 3:
        return 4
    if seed == 4:
        return 547
    if seed == 5:
        return 548
    if seed == 6:
        return 100000
    if seed == 7:
        return 99999989
    if seed == 8:
        return 99999990
    if seed == 9:
        return 99999999
    if seed >= 1000:
        return r.range(1, 1000000)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    sys.stdout.write(f"{case(seed)}\n")


if __name__ == "__main__":
    main()
