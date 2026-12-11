#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P2522 ([HAOI2011] Problem b) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。
seed 0 は例 (2 問)、seed 1 は端 (1 点の範囲、k が範囲より大きい、k が上限、最大の範囲と k = 1)。
seed 2 は 1 問で最大の範囲。seed 3 は 5×10^4 問で k = 1、範囲は乱択。seed 4 は 5×10^4 問で全部乱択。
seed 5 は k も 5×10^4 までの乱択。seed 6 は同じ問いの繰り返し (遅くなりやすい形)。
seed 7 は a = c = 1。seed 8 は上限を 5×10^4 に固定。seed 9 は k を 1 から 3 に絞る。
seed 1000 以上は、愚直な gcd の 2 重ループ (brute.hpp) で解ける、範囲が 60 以下の小さい入力。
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


def random_query(r: SplitMix64, lim: int, kmax: int) -> tuple:
    a = r.range(1, lim)
    b = r.range(a, lim)
    c = r.range(1, lim)
    d = r.range(c, lim)
    k = r.range(1, kmax)
    return (a, b, c, d, k)


def case(seed: int) -> list:
    r = SplitMix64(0x2522_5EED + seed)
    if seed == 0:  # 例
        return [(2, 5, 1, 5, 1), (1, 5, 1, 5, 2)]
    if seed == 1:  # 端
        return [
            (1, 1, 1, 1, 1),  # 1 点、k = 1
            (1, 1, 1, 1, 2),  # k が範囲より大きい
            (50000, 50000, 50000, 50000, 50000),  # 1 点、k が上限
            (1, 50000, 1, 50000, 50000),  # k が上限、答え 1
            (2, 2, 3, 3, 1),  # 1 点どうし
            (1, 50000, 1, 50000, 1),  # 最大の範囲、k = 1
        ]
    if seed == 2:  # 1 問で最大
        return [(1, 50000, 1, 50000, 1)]
    if seed == 3:  # 5×10^4 問、k = 1
        return [random_query(r, 50000, 1) for _ in range(50000)]
    if seed == 4:  # 5×10^4 問、全部乱択
        return [random_query(r, 50000, 50000) for _ in range(50000)]
    if seed == 5:  # 5×10^4 問、大きい k が多い
        return [random_query(r, 20000, 50000) for _ in range(50000)]
    if seed == 6:  # 同じ問いの繰り返し
        return [(1, 50000, 1, 50000, 1)] * 50000
    if seed == 7:  # a = c = 1
        qs = []
        for _ in range(50000):
            b = r.range(1, 50000)
            d = r.range(1, 50000)
            qs.append((1, b, 1, d, r.range(1, 3)))
        return qs
    if seed == 8:  # 上限を 5×10^4 に固定
        qs = []
        for _ in range(50000):
            a = r.range(1, 50000)
            c = r.range(1, 50000)
            qs.append((a, 50000, c, 50000, r.range(1, 10)))
        return qs
    if seed == 9:  # k を 1 から 3 に絞る
        qs = []
        for _ in range(50000):
            a = r.range(1, 20000)
            b = r.range(a, 50000)
            c = r.range(1, 20000)
            d = r.range(c, 50000)
            qs.append((a, b, c, d, r.range(1, 3)))
        return qs
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 4)
        return [random_query(r, 60, 60) for _ in range(t)]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    qs = case(seed)
    out = [str(len(qs))]
    out.extend(" ".join(str(x) for x in q) for q in qs)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
