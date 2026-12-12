#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""CSES 3355 (Sum of Four Squares) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約は t <= 1000、0 <= n <= 10^7、n の合計 <= 10^7。どの seed も合計を 10^7 以下にしてある。
seed 0 は例 (5、30、322266)。seed 1 は端 (0、1、2、3。0 も許される)。
seed 2 は平方数そのもの (3162^2 = 9998244)。seed 3 は 4^a (8b+7) の形の小さい列
(7、28、112、...)。4^a (8b+7) は 3 つの平方の和にならないので、4 つとも 0 でない分解になる。
seed 4 は 10^7 の近くの大きい素数。seed 5 は 10^7 ちょうど。seed 6 は 2 数の和が 10^7。
seed 7 は 1 を 1000 個 (t の上限)。seed 8 は 0 から 5×10^4 の乱択 200 個。
seed 9 は 4^a (8b+7) を 4 倍していった列 (7 から 7340032 まで)。seed 10 は平方数と小さい値の混在。
seed 11 は 0 を 1000 個。seed 12 は 8b+7 と 8 で割って 7 にならない値を混ぜたもの。
seed 13 は 10^4 を 1000 個 (合計ちょうど 10^7)。
seed 1000 以上は、愚直解 (brute.hpp) が解ける n <= 3000 の小さい入力 (t は 1 から 5)。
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
    r = SplitMix64(0x3355_5EED + seed)
    if seed == 0:  # 例
        return [5, 30, 322266]
    if seed == 1:  # 端: 0 も許される
        return [0, 1, 2, 3]
    if seed == 2:  # 平方数そのもの
        return [3162 * 3162]
    if seed == 3:  # 4^a (8b+7) の小さい列
        return [7 * 4**k for k in range(8)]
    if seed == 4:  # 10^7 の近くの大きい素数
        return [9999991]
    if seed == 5:  # 10^7 ちょうど
        return [10000000]
    if seed == 6:  # 2 数の和が 10^7
        return [4999999, 5000001]
    if seed == 7:  # t の上限、全部 1
        return [1] * 1000
    if seed == 8:  # 乱択 200 個 (合計は 10^7 以下)
        return [r.range(0, 50000) for _ in range(200)]
    if seed == 9:  # 4^a (8b+7) を 4 倍していった列
        return [7 * 4**k for k in range(11)]
    if seed == 10:  # 平方数と小さい値の混在
        return [3, 4, 5, 6, 25, 100, 3162 * 3162]
    if seed == 11:  # t の上限、全部 0
        return [0] * 1000
    if seed == 12:  # 8b+7 と、8 で割って 7 にならない値
        return [7, 15, 23, 31, 100, 200]
    if seed == 13:  # 10^4 を 1000 個 (合計ちょうど 10^7)
        return [10000] * 1000
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 5)
        return [r.range(0, 3000) for _ in range(t)]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    a = case(seed)
    assert len(a) <= 1000
    assert all(0 <= x <= 10000000 for x in a)
    assert sum(a) <= 10000000
    sys.stdout.write(f"{len(a)}\n" + "\n".join(map(str, a)) + "\n")


if __name__ == "__main__":
    main()
