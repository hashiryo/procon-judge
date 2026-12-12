#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P1932 (多倍長の四則) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。0 < A, B <= 10^10000 (桁数が 10^4 まで) の正整数を 2 行に出す。
seed 0 は例 (1, 1)。seed 1 は A < B (差が負、商が 0)。seed 2 は B = 1。seed 3 は等しい
10^4 桁。seed 4 は 10^4 桁どうしの乱択。seed 5 は A が 10^4 桁で B が 5000 桁。seed 6 は
A が 5000 桁で B が 10^4 桁。seed 7 は 9 が 9999 個並ぶ数と乱択。seed 8 は割り切れる組
(A = B × k)。seed 9 は B が 10^4 桁で、A を 9990 桁ほどにして A < B にした組。
seed 1000 以上は、十進の筆算で解く愚直解 (brute.hpp) が解ける小さい入力 (25 桁まで)。
"""
import sys

sys.set_int_max_str_digits(200000)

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


def random_number(r: SplitMix64, length: int) -> int:
    out = [r.range(1, 9)]
    for _ in range(length - 1):
        out.append(r.range(0, 9))
    return int("".join(map(str, out)))


def case(seed: int) -> tuple:
    r = SplitMix64(0x1932 + seed)
    if seed == 0:  # 例
        return 1, 1
    if seed == 1:  # A < B (差が負、商が 0)
        return 1, 10**9999
    if seed == 2:  # B = 1
        return 10**9999, 1
    if seed == 3:  # 等しい 10^4 桁
        x = random_number(r, 10000)
        return x, x
    if seed == 4:  # 10^4 桁どうしの乱択
        return random_number(r, 10000), random_number(r, 10000)
    if seed == 5:  # A が 10^4 桁、B が 5000 桁
        return random_number(r, 10000), random_number(r, 5000)
    if seed == 6:  # A が 5000 桁、B が 10^4 桁
        return random_number(r, 5000), random_number(r, 10000)
    if seed == 7:  # 9 が 9999 個並ぶ数
        return 10**9999 - 1, random_number(r, 9999)
    if seed == 8:  # 割り切れる組
        b = random_number(r, 9990)
        return b * r.range(2, 999), b
    if seed == 9:  # 10^4 桁で A < B
        b = random_number(r, 10000)
        a = random_number(r, r.range(9990, 9999))
        return a, b
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        kind = r.next() % 5
        if kind == 0:
            x = random_number(r, r.range(1, 25))
            return x, x
        if kind == 1:
            a = random_number(r, r.range(1, 25))
            b = random_number(r, r.range(1, 25))
            return min(a, b), max(a, b)  # A <= B (差が 0 か負)
        if kind == 2:
            b = random_number(r, r.range(1, 12))
            return b * r.range(2, 99), b
        if kind == 3:
            return 1, random_number(r, r.range(1, 25))
        return random_number(r, r.range(1, 25)), random_number(r, r.range(1, 25))
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    a, b = case(seed)
    sys.stdout.write(f"{a}\n{b}\n")


if __name__ == "__main__":
    main()
