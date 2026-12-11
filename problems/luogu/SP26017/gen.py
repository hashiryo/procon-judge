#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 SP26017 (SPOJ GCDMAT "GCD OF MATRIX" の写し) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 11 は本番のケース。形式は T、n m、T 行の問い (i1 j1 i2 j2)。
seed 0 は例。seed 1 は端 (n = m = 1 の同じ問いを 3 回)。
seed 2 は T = 500、n = m = 5×10^4 の乱択。seed 3 は全行列 (1, 1, n, m) ばかり。
seed 4 は 1 行だけの長い長方形。seed 5 は 1 列だけ。seed 6 は 1 マスの問い。
seed 7 は m = 1 の縦長。seed 8 は 1 問だけで全行列。seed 9 は 2×2 の小さい長方形。
seed 10 は i1 = j1、i2 = j2 の正方形。seed 11 は n = 1 の横長。
seed 1000 以上は、愚直な長方形の和 (brute.hpp) で解ける n, m <= 60 の入力 (1 から 6 問)。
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


def random_rect(r: SplitMix64, n: int, m: int) -> tuple:
    i1 = r.range(1, n)
    i2 = r.range(i1, n)
    j1 = r.range(1, m)
    j2 = r.range(j1, m)
    return (i1, j1, i2, j2)


def case(seed: int) -> tuple:
    r = SplitMix64(0x26017_5EED + seed)
    if seed == 0:  # 例
        return (3, 2, [(1, 1, 2, 2), (2, 1, 3, 2)])
    if seed == 1:  # 端
        return (1, 1, [(1, 1, 1, 1)] * 3)
    if seed == 2:  # 最大の乱択
        return (50000, 50000, [random_rect(r, 50000, 50000) for _ in range(500)])
    if seed == 3:  # 全行列
        return (50000, 50000, [(1, 1, 50000, 50000)] * 500)
    if seed == 4:  # 1 行の長い長方形
        qs = []
        for _ in range(500):
            i = r.range(1, 50000)
            qs.append((i, 1, i, 50000))
        return (50000, 50000, qs)
    if seed == 5:  # 1 列の長い長方形
        qs = []
        for _ in range(500):
            j = r.range(1, 50000)
            qs.append((1, j, 50000, j))
        return (50000, 50000, qs)
    if seed == 6:  # 1 マス
        qs = []
        for _ in range(500):
            i = r.range(1, 50000)
            j = r.range(1, 50000)
            qs.append((i, j, i, j))
        return (50000, 50000, qs)
    if seed == 7:  # m = 1 の縦長
        return (50000, 1, [random_rect(r, 50000, 1) for _ in range(500)])
    if seed == 8:  # 1 問で全行列
        return (50000, 50000, [(1, 1, 50000, 50000)])
    if seed == 9:  # 2×2
        qs = []
        for _ in range(500):
            i = r.range(1, 49999)
            j = r.range(1, 49999)
            qs.append((i, j, i + 1, j + 1))
        return (50000, 50000, qs)
    if seed == 10:  # 正方形
        qs = []
        for _ in range(500):
            a = r.range(1, 50000)
            b = r.range(a, 50000)
            qs.append((a, a, b, b))
        return (50000, 50000, qs)
    if seed == 11:  # n = 1 の横長
        return (1, 50000, [random_rect(r, 1, 50000) for _ in range(500)])
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        n = r.range(1, 60)
        m = r.range(1, 60)
        t = r.range(1, 6)
        return (n, m, [random_rect(r, n, m) for _ in range(t)])
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    n, m, qs = case(seed)
    out = [str(len(qs)), f"{n} {m}"]
    out.extend(" ".join(str(x) for x in q) for q in qs)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
