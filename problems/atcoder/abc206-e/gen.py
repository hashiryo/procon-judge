#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""ABC 206 E (Divide Both) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 13 は本番のケース。1 <= L <= R <= 10^6 で、1 行に L と R を書く。
seed 0 は例 1 (3 7)。seed 1 は例 2 (4 10)。seed 2 は例 3 (1 1000000、制約いっぱい)。
seed 3 は L = R = 1。seed 4 は L = R = 2。seed 5 は 1 2。seed 6 は 1 3。
seed 7 は 999983 から 1000000 の幅 18。seed 8 は 500000 から 1000000。
seed 9 は 999999 から 1000000 の幅 2。seed 10 は 2 から 1000000。
seed 11 は 123456 から 654321。seed 12 は 1 から 999999。seed 13 は 1000 から 1000000。
seed 1000 以上は、範囲の組を全部 2 重ループで見る愚直解 (brute.hpp) が解ける小さい入力
(1 <= L <= 150、幅 0 から 40) で、幅 0 と L = 1 も混ぜる。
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
    r = SplitMix64(0x206E + seed)
    fixed = [
        (3, 7),
        (4, 10),
        (1, 1000000),
        (1, 1),
        (2, 2),
        (1, 2),
        (1, 3),
        (999983, 1000000),
        (500000, 1000000),
        (999999, 1000000),
        (2, 1000000),
        (123456, 654321),
        (1, 999999),
        (1000, 1000000),
    ]
    if 0 <= seed < len(fixed):
        return fixed[seed]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        l = r.range(1, 150)
        width = r.range(0, 40)
        if r.next() % 5 == 0:
            l = 1
        if r.next() % 6 == 0:
            width = 0
        return l, l + width
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    l, r = case(seed)
    sys.stdout.write(f"{l} {r}\n")


if __name__ == "__main__":
    main()
