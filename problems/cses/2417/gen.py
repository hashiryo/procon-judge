#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""CSES 2417 (Counting Coprime Pairs) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。
seed 0 は例 (8 個)。seed 1 は端 (n = 1)。seed 2 は n = 10^5 で全部 1 (答えは C(n, 2))。
seed 3 は n = 10^5 で 10^6 以下の乱択。seed 4 は全部偶数 (答え 0)。
seed 5 は全部同じ値 999983 (答え 0)。seed 6 は 1 から 10 の値だけ。
seed 7 は 1 から 1000 の乱択 (重複が多い)。seed 8 は 1 と乱択の混在。
seed 9 は 1 と 2 が半分ずつ (遅くなりやすい形)。
seed 1000 以上は、愚直な gcd の 2 重ループ (brute.hpp) で解ける n <= 120 の入力。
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

    def values(self, n: int, lo: int, hi: int) -> list:
        return [self.range(lo, hi) for _ in range(n)]


def case(seed: int) -> list:
    r = SplitMix64(0x2417_5EED + seed)
    if seed == 0:  # 例
        return [5, 4, 20, 1, 16, 17, 5, 15]
    if seed == 1:  # 端: 1 個だけ
        return [1]
    if seed == 2:  # 全部 1
        return [1] * 10**5
    if seed == 3:  # 10^6 以下の乱択
        return r.values(10**5, 1, 10**6)
    if seed == 4:  # 全部偶数
        return [2 * r.range(1, 5 * 10**5) for _ in range(10**5)]
    if seed == 5:  # 全部同じ値
        return [999983] * 10**5
    if seed == 6:  # 1 から 10 の値だけ
        return r.values(10**5, 1, 10)
    if seed == 7:  # 1 から 1000 の乱択
        return r.values(10**5, 1, 1000)
    if seed == 8:  # 1 と乱択の混在
        vals = []
        for _ in range(10**5):
            vals.append(1 if r.range(0, 1) else r.range(1, 10**6))
        return vals
    if seed == 9:  # 1 と 2 が半分ずつ
        return [1 if i & 1 else 2 for i in range(10**5)]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        n = r.range(1, 120)
        return r.values(n, 1, 10**6)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    a = case(seed)
    sys.stdout.write(f"{len(a)}\n" + " ".join(map(str, a)) + "\n")


if __name__ == "__main__":
    main()
