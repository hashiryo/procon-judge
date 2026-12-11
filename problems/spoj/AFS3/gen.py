#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""SPOJ AFS3 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。公式の 6 つの入力ファイルの T と N の上限を真似る。
seed 0 は例 (1, 2, 3, 10, 100, 10^18)、seed 1 はファイル 1 (T = 10^5、N <= 10^5)。
seed 2 から 6 はファイル 2 から 6 で、T を 40, 20, 6, 2, 1 に絞って N の上限を
10^15, 10^16, 10^17, 10^18, 2^61 にする。seed 5 は乱択 1 問と 10^18、seed 6 は 2^61。
seed 6 を 2^63-1 や 2^62 にすると、参照実装 (O(√N)) が手元の M2 で 6.3 秒と 4.5 秒に
なり、arm の CI (このループは手元の約 2.1 倍遅い) で 10 秒に届くおそれがある。
2^63-1 の値は NeoLibrary の sigma_sum の確かめで見ている。
seed 7 は端 (1, 2, 3, 4, 5, 10, 99, 100, 101, 10^6, 10^12, 2^32)、seed 8 は
N <= 10^12 の乱択 (T = 100)、seed 9 は N <= 10^9 の乱択 (T = 1000)。
seed 1000 以上は、愚直な篩 (brute.hpp) で解ける N <= 10^5 の入力で、T と値を
splitmix64 で選ぶ。
参照実装が 1 ケース 4 秒ほどで走る大きさにしてある (手元の M2。CI の x64 で 1.5 倍、
arm で 2.1 倍ほど遅いので、10 秒の制限に余裕が残る)。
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
    if seed == 4:  # ファイル 4: T = 6、N <= 10^17
        return r.ints(6, 1, 10**17)
    if seed == 5:  # ファイル 5: T = 2、N <= 10^18
        return r.ints(1, 1, 10**18) + [10**18]
    if seed == 6:  # ファイル 6: T = 1、N = 2^61
        return [2**61]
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
