#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""SPOJ SQFREE の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。T <= 100、n <= 10^14 の制約に合わせる。
seed 0 は例 (1, 1000, 10^14)。seed 1 は端 (1 から 17、10^6、10^12、10^14)。
seed 2 は 10^14 を 100 個。seed 3 は 1 から 10^14 の乱択 100 個。
seed 4 は 1 から 10^6 の乱択 100 個。seed 5 は 10^14 から下へ 100 個。
seed 6 は 10 の冪と乱択。seed 7 は平方数とその前後 (k = 10^7 の近く)。
seed 8 は 10^13 から 10^14 の乱択 100 個。seed 9 は 10^7 の平方の周りと乱択。
seed 1000 以上は、平方数で篩う愚直解 (brute.hpp) で解ける n <= 10^6 の入力
(1 から 5 問)。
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


def case(seed: int) -> list:
    r = SplitMix64(0x5F_2EE + seed)
    if seed == 0:  # 例
        return [1, 1000, 10**14]
    if seed == 1:  # 端
        return [1, 2, 3, 4, 5, 8, 9, 10, 16, 17, 10**6, 10**12, 10**14]
    if seed == 2:  # 最大を 100 個
        return [10**14] * 100
    if seed == 3:  # 1 から 10^14 の乱択
        return r.ints(100, 1, 10**14)
    if seed == 4:  # 1 から 10^6 の乱択
        return r.ints(100, 1, 10**6)
    if seed == 5:  # 10^14 から下へ
        return [10**14 - k for k in range(100)]
    if seed == 6:  # 10 の冪と乱択
        return [10**k for k in range(15)] + r.ints(85, 1, 10**14)
    if seed == 7:  # 平方数とその前後
        k = 10**7
        out = []
        for j in range(34):
            out.extend([(k - j) ** 2 - 1, (k - j) ** 2, (k - j) ** 2 + 1])
        return out[:100]
    if seed == 8:  # 10^13 から 10^14 の乱択
        return r.ints(100, 10**13, 10**14)
    if seed == 9:  # 10^7 の平方の周りと乱択
        base = 10**14
        return [base - r.range(0, 10**6) for _ in range(50)] + r.ints(50, 1, 10**7)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 5)
        return r.ints(t, 1, 10**6)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ns = case(seed)
    out = [str(len(ns))]
    out.extend(str(n) for n in ns)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
