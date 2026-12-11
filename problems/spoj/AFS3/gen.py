#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""SPOJ AFS3 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。公式の 6 つの入力ファイルの T と N の上限を真似る。
seed 0 は例 (1, 2, 3, 10, 100, 10^18)、seed 1 はファイル 1 (T = 10^5、N <= 10^5)。
seed 2 から 6 はファイル 2 から 6 で、T を 40, 20, 8, 4, 2 に絞って N の上限を
10^15, 10^16, 10^17, 10^18, 2^63-1 にする。seed 5 は乱択 3 問と 10^18、seed 6 は
2^63-1 と 2^62。参照実装は凸包法 (O(N^{1/3} log N)) なので、N は公式の上限まで戻してある。
手元の M2 のアルゴリズム時間は seed 0 から 9 が 219, 179, 554, 579, 616, 831, 870,
1.7, 107, 78 ms で、いちばん重い seed 6 (2^63-1 と 2^62) でも 1 秒ほどです。
seed 7 は端 (1, 2, 3, 4, 5, 10, 99, 100, 101, 10^6, 10^12, 2^32)、seed 8 は
N <= 10^12 の乱択 (T = 100)、seed 9 は N <= 10^9 の乱択 (T = 1000)。
seed 1000 以上は、愚直な篩 (brute.hpp) で解ける N <= 10^5 の入力で、T と値を
splitmix64 で選ぶ。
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
    r = SplitMix64(0xAF53_5EED + seed)
    if seed == 0:  # 例
        return [1, 2, 3, 10, 100, 10**18]
    if seed == 1:  # ファイル 1: T = 10^5、N <= 10^5
        return r.ints(100000, 1, 10**5)
    if seed == 2:  # ファイル 2: T = 40、N <= 10^15
        return r.ints(40, 1, 10**15)
    if seed == 3:  # ファイル 3: T = 20、N <= 10^16
        return r.ints(20, 1, 10**16)
    if seed == 4:  # ファイル 4: T = 8、N <= 10^17
        return r.ints(8, 1, 10**17)
    if seed == 5:  # ファイル 5: T = 4、N <= 10^18
        return r.ints(3, 1, 10**18) + [10**18]
    if seed == 6:  # ファイル 6: T = 2、N < 2^63
        return [2**63 - 1, 2**62]
    if seed == 7:  # 端
        return [1, 2, 3, 4, 5, 10, 99, 100, 101, 10**6, 10**12, 2**32]
    if seed == 8:  # N <= 10^12 の乱択
        return r.ints(100, 1, 10**12)
    if seed == 9:  # N <= 10^9 の乱択
        return r.ints(1000, 1, 10**9)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 5)
        return r.ints(t, 1, 10**5)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ns = case(seed)
    out = [str(len(ns))]
    out.extend(str(n) for n in ns)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
