#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 SP5971 (SPOJ LCMSUM "LCM Sum" の写し) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 11 は本番のケース。
seed 0 は例 (1, 2, 5)。seed 1 は端 (1, 2, 3, 999983, 10^6, 720720, 524288, 999999)。
seed 2 は 10^6 を 3×10^5 個。seed 3 は 10^6 以下の乱択 3×10^5 個。
seed 4 は 100 以下の乱択 3×10^5 個。seed 5 は 9×10^5 から 10^6 の乱択 3×10^5 個。
seed 6 は 1 から 1000 の繰り返し。seed 7 は素数 999983 を 3×10^5 個。
seed 8 は偶数の乱択。seed 9 は奇数の乱択。seed 10 は 2 の冪の繰り返し。
seed 11 は約数の多い数を繰り返す。
seed 1000 以上は、愚直な lcm の和 (brute.hpp) で解ける T <= 10、n <= 2000 の入力。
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


# 10^6 以下の、約数が多い数。
COMPOSITE = [720720, 831600, 942480, 997920, 982800, 524288, 786432, 995328, 983040, 997920]


def case(seed: int) -> list:
    r = SplitMix64(0x5971_5EED + seed)
    if seed == 0:  # 例
        return [1, 2, 5]
    if seed == 1:  # 端
        return [1, 2, 3, 999983, 1000000, 720720, 524288, 999999]
    if seed == 2:  # 最大を繰り返す
        return [1000000] * 300000
    if seed == 3:  # 10^6 以下の乱択
        return [r.range(1, 1000000) for _ in range(300000)]
    if seed == 4:  # 100 以下の乱択
        return [r.range(1, 100) for _ in range(300000)]
    if seed == 5:  # 9×10^5 から 10^6 の乱択
        return [r.range(900000, 1000000) for _ in range(300000)]
    if seed == 6:  # 1 から 1000 の繰り返し
        return [i % 1000 + 1 for i in range(300000)]
    if seed == 7:  # 素数を繰り返す
        return [999983] * 300000
    if seed == 8:  # 偶数
        return [2 * r.range(1, 500000) for _ in range(300000)]
    if seed == 9:  # 奇数
        return [2 * r.range(0, 499999) + 1 for _ in range(300000)]
    if seed == 10:  # 2 の冪
        pw = [1 << k for k in range(0, 20)]
        return [pw[i % len(pw)] for i in range(300000)]
    if seed == 11:  # 約数の多い数
        return [COMPOSITE[i % len(COMPOSITE)] for i in range(300000)]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 10)
        return [r.range(1, 2000) for _ in range(t)]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ns = case(seed)
    out = [str(len(ns))]
    out.extend(str(n) for n in ns)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
