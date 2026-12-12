#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P2152 (SuperGCD) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。0 < a, b <= 10^10000 の正整数を 2 行に出す。
seed 0 は例 (12, 54)。seed 1 は 1 と 10^9999 (a = 1 の端)。seed 2 は 10^9999 どうし
(等しい 10^4 桁)。seed 3 は 10^4 桁の乱択。seed 4 は片方が他方の 2 倍。seed 5 は連続する
2 数。seed 6 はフィボナッチの隣り合う 2 数で、Euclid の段数が最大になる形。seed 7 は
大きい共通因数 2^1000 3^500 を持つ組。seed 8 は桁数が 10^4 と 5000 の組。seed 9 は
10 の冪の境目と乱択の長さ。
seed 1000 以上は、十進の文字列の上で 2 進 gcd を取る愚直解 (brute.hpp) が解ける
小さい入力 (30 桁まで、0 と 1 を含む)。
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
    """先頭が 0 でない length 桁の整数。"""
    out = [r.range(1, 9)]
    for _ in range(length - 1):
        out.append(r.range(0, 9))
    return int("".join(map(str, out)))


def fibonacci(n: int) -> int:
    a, b = 0, 1
    for _ in range(n):
        a, b = b, a + b
    return a


def case(seed: int) -> tuple:
    r = SplitMix64(0x2152 + seed)
    if seed == 0:  # 例
        return 12, 54
    if seed == 1:  # 端 (a = 1)
        return 1, 10**9999
    if seed == 2:  # 等しい 10^4 桁
        x = 10**9999
        return x, x
    if seed == 3:  # 10^4 桁の乱択
        return random_number(r, 10000), random_number(r, 10000)
    if seed == 4:  # 片方が他方の 2 倍 (gcd が 9999 桁になる)
        x = random_number(r, 9999)
        return x, 2 * x
    if seed == 5:  # 連続する 2 数
        x = random_number(r, 10000)
        return x, x - 1
    if seed == 6:  # フィボナッチの隣り合う 2 数 (Euclid の段数が最大)
        return fibonacci(47850), fibonacci(47849)
    if seed == 7:  # 大きい共通因数
        g = (1 << 1000) * 3**500
        return g * random_number(r, 9000), g * random_number(r, 9000)
    if seed == 8:  # 桁数が 10^4 と 5000
        return random_number(r, 10000), random_number(r, 5000)
    if seed == 9:  # 10 の冪の境目と乱択の長さ
        x = 10**9999
        return x, x - 1
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        kind = r.next() % 6
        if kind == 0:
            return 0, random_number(r, r.range(1, 30))
        if kind == 1:
            return random_number(r, r.range(1, 30)), 0
        if kind == 2:
            return 0, 0
        if kind == 3:
            x = random_number(r, r.range(1, 30))
            return x, x
        if kind == 4:
            x = random_number(r, r.range(1, 15))
            return x, x * r.range(2, 9)
        return random_number(r, r.range(1, 30)), random_number(r, r.range(1, 30))
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    a, b = case(seed)
    sys.stdout.write(f"{a}\n{b}\n")


if __name__ == "__main__":
    main()
