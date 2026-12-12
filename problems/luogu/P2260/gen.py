#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""P2260 (2 重の余りの積の和) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 ケースは 1 行の n m。
seed 0 は例の 1 つ目 (3 4)。seed 1 は例の 2 つ目 (123456 654321)。seed 2 から 5 は端
(1 1、n = 1、m = 1、両方上限)。seed 6 は両方上限の乱択。seed 7 は n が小さい (n = 10^6、m = 10^9)。
seed 8 は n が m より大きい。seed 9 は両方 10^9 から 1 を引いた、商の区間がいちばん多い形。
seed 1000 以上は、2 重ループの brute.hpp で解ける、n, m <= 60 の乱択。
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


def case(seed: int) -> tuple:
    r = SplitMix64(0x2260_5EED + seed)
    if seed == 0:
        return (3, 4)
    if seed == 1:
        return (123456, 654321)
    if seed == 2:
        return (1, 1)
    if seed == 3:
        return (1, 10**9)
    if seed == 4:
        return (10**9, 1)
    if seed == 5:
        return (10**9, 10**9)
    if seed == 6:
        return (r.range(1, 10**9), r.range(1, 10**9))
    if seed == 7:
        return (10**6, 10**9)
    if seed == 8:
        return (987654321, 123456789)
    if seed == 9:
        return (10**9 - 1, 10**9 - 1)
    if seed >= 1000:
        return (r.range(1, 60), r.range(1, 60))
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    n, m = case(int(sys.argv[1]))
    sys.stdout.write(f"{n} {m}\n")


if __name__ == "__main__":
    main()
