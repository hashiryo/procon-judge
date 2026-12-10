#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P3935 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

公式の 100 テスト点の範囲を真似る。seed 0 は例 (2 4)、seed 1 から 6 は小さい端
(l = r、r-l < 50、10^3 まで)、seed 7 から 11 は 10^4、10^7、10^9、10^12、10^13、
seed 12 から 16 は 2×10^13、1.6×10^14 などの上限側、seed 17 から 19 は乱択。
seed 1000 以上は、愚直な O(r) でも解ける r <= 1000 の入力で、l と r を splitmix64 で選ぶ。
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


def case(seed: int) -> tuple:
    r = SplitMix64(0x3935_5EED + seed)
    if seed == 0:  # 例
        return 2, 4
    if seed == 1:  # l = r = 1
        return 1, 1
    if seed == 2:  # l = r = 10
        return 10, 10
    if seed == 3:  # 10 まで
        return 1, 10
    if seed == 4:  # 50 まで
        return 3, 50
    if seed == 5:  # 100 まで、r-l < 50
        return 60, 100
    if seed == 6:  # 500 まで
        return 1, 500
    if seed == 7:  # 10^3 まで
        return 123, 1000
    if seed == 8:  # 5×10^3 まで、r-l < 100
        return 4900, 5000
    if seed == 9:  # 10^4 まで
        return 1, 10000
    if seed == 10:  # 10^7 まで
        return 5000000, 10000000
    if seed == 11:  # 10^9 まで
        return 1, 10**9
    if seed == 12:  # 10^9 まで、両端が大きい
        return 987654321, 10**9
    if seed == 13:  # 10^12 まで
        return 1, 10**12
    if seed == 14:  # 10^12 まで、両端が大きい
        return 10**12 - 10**9, 10**12
    if seed == 15:  # 10^13 まで
        return 1, 10**13
    if seed == 16:  # 2×10^13 まで、r-l < 10^13
        return 15 * 10**12, 2 * 10**13
    if seed == 17:  # l <= 10^13、r <= 10^14、r-l > 9×10^13
        return 10**13, 11 * 10**13
    if seed == 18:  # r <= 1.6×10^14、r-l が 10^14
        return 6 * 10**13, 16 * 10**13
    if seed == 19:  # 乱択
        l = r.range(1, 159999999999999)
        return l, r.range(l, 160000000000000)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        l = r.range(1, 1000)
        return l, r.range(l, 1000)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    l, r = case(seed)
    sys.stdout.write(f"{l} {r}\n")


if __name__ == "__main__":
    main()
