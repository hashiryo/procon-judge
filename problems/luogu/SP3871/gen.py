#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 SP3871 (SPOJ GCDEX "GCD Extreme" の写し) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 11 は本番のケース。
seed 0 は例 (10, 100, 200000)。seed 1 は端 (N = 2, 3, 4, 5, 999999, 10^6)。
seed 2 は 10^6 を 2×10^4 個。seed 3 は 10^6 以下の乱択 2×10^4 個。
seed 4 は 100 以下の乱択 2×10^4 個。seed 5 は 9×10^5 から 10^6 の乱択 2×10^4 個。
seed 6 は N = 2, 3, ..., 20001 を 1 回ずつ。seed 7 は 2 と 10^6 の交互。
seed 8 は 1000 以下の乱択 2×10^4 個。seed 9 は 1 問だけで 10^6。
seed 10 は 2×10^5 以下の乱択 2×10^4 個。seed 11 は 2 の冪を小さい順に繰り返す。
seed 1000 以上は、愚直な gcd の 2 重ループ (brute.hpp) で解ける N <= 80 の入力 (1 から 20 問)。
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
    r = SplitMix64(0x3871_5EED + seed)
    if seed == 0:  # 例
        return [10, 100, 200000]
    if seed == 1:  # 端
        return [2, 3, 4, 5, 999999, 1000000]
    if seed == 2:  # 最大を繰り返す
        return [1000000] * 20000
    if seed == 3:  # 10^6 以下の乱択
        return [r.range(2, 1000000) for _ in range(20000)]
    if seed == 4:  # 100 以下の乱択
        return [r.range(2, 100) for _ in range(20000)]
    if seed == 5:  # 9×10^5 から 10^6 の乱択
        return [r.range(900000, 1000000) for _ in range(20000)]
    if seed == 6:  # 小さい順に 1 回ずつ
        return list(range(2, 20002))
    if seed == 7:  # 2 と 10^6 の交互
        return [2 if i & 1 else 1000000 for i in range(20000)]
    if seed == 8:  # 1000 以下の乱択
        return [r.range(2, 1000) for _ in range(20000)]
    if seed == 9:  # 1 問だけ最大
        return [1000000]
    if seed == 10:  # 2×10^5 以下の乱択
        return [r.range(2, 200000) for _ in range(20000)]
    if seed == 11:  # 2 の冪を繰り返す
        pw = [1 << k for k in range(1, 20)]
        return [pw[i % len(pw)] for i in range(20000)]
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 20)
        return [r.range(2, 80) for _ in range(t)]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ns = case(seed)
    out = [str(n) for n in ns]
    out.append("0")
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
