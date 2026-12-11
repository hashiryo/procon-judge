#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""CSES 1081 (Common Divisors) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 11 は本番のケース。
seed 0 は例 (5 個)。seed 1 は端 (n = 2 で 1 と 1)。seed 2 は n = 2 で 10^6 と 10^6。
seed 3 は 10^6 以下の乱択 2×10^5 個。seed 4 は全部 10^6。seed 5 は全部 1。
seed 6 は全部偶数。seed 7 は全部 6 の倍数。seed 8 は 100 以下の乱択。
seed 9 は降順の連番。seed 10 は 1 と 10^6 の混在。seed 11 は 999983 を 2 回と奇数の乱択。
seed 1000 以上は、愚直な 2 重ループ (brute.hpp) で解ける n <= 120 の入力。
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


def case(seed: int) -> list:
    r = SplitMix64(0x1081_5EED + seed)
    if seed == 0:  # 例
        return [3, 14, 15, 7, 9]
    if seed == 1:  # 端: n = 2、1 と 1
        return [1, 1]
    if seed == 2:  # 端: n = 2、10^6 と 10^6
        return [1000000, 1000000]
    if seed == 3:  # 10^6 以下の乱択
        return [r.range(1, 1000000) for _ in range(200000)]
    if seed == 4:  # 全部 10^6
        return [1000000] * 200000
    if seed == 5:  # 全部 1
        return [1] * 200000
    if seed == 6:  # 全部偶数
        return [2 * r.range(1, 500000) for _ in range(200000)]
    if seed == 7:  # 全部 6 の倍数
        return [6 * r.range(1, 166666) for _ in range(200000)]
    if seed == 8:  # 100 以下の乱択
        return [r.range(1, 100) for _ in range(200000)]
    if seed == 9:  # 降順の連番
        return list(range(1000000, 800000, -1))
    if seed == 10:  # 1 と 10^6 の混在
        return [1 if r.range(0, 1) else 1000000 for _ in range(200000)]
    if seed == 11:  # 同じ素数 2 個と奇数の乱択
        rest = [2 * r.range(1, 499999) + 1 for _ in range(199998)]
        return [999983, 999983] + rest
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        n = r.range(2, 120)
        return [r.range(1, 1000000) for _ in range(n)]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    a = case(seed)
    sys.stdout.write(f"{len(a)}\n" + " ".join(map(str, a)) + "\n")


if __name__ == "__main__":
    main()
