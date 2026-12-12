#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""SPOJ GCD2 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。0 <= A <= 40000、A <= B < 10^250 の制約に合わせる。
seed 0 は例 ((2, 6), (10, 11))。seed 1 は端 (A = 0 と B = 0、A = 0 で 250 桁の B、
A = B、10^249、B が 9 の 250 桁など)。seed 2 は A = 40000 で B = 10^249 を 100 組。
seed 3 は A と B を 250 桁で乱択。seed 4 は B = A × 10^k。seed 5 は B が 9 の 250 桁。
seed 6 は A = 0 で B を乱択。seed 7 は B の桁数を 1 から 250 で乱択。
seed 8 は B = A。seed 9 は A を 39900 から 40000 で乱択し、B を 250 桁で乱択。
seed 1000 以上は、9 桁ずつの筆算で余りを出す愚直解 (brute.hpp) で解ける
小さい入力 (A <= 300、B <= 10^30 と、たまに 250 桁)。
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


def random_digits(r: SplitMix64, length: int) -> str:
    """先頭が 0 でない length 桁の十進を作る。length 0 は '0'。"""
    if length <= 0:
        return "0"
    out = [str(r.range(1, 9))]
    for _ in range(length - 1):
        out.append(str(r.range(0, 9)))
    return "".join(out)


def big_with_length(r: SplitMix64, length: int, at_least: int) -> str:
    s = random_digits(r, length)
    if int(s) < at_least:
        s = str(at_least)
    return s


def case(seed: int) -> list:
    r = SplitMix64(0x6CD_2 + seed)
    if seed == 0:  # 例
        return [(2, "6"), (10, "11")]
    if seed == 1:  # 端
        return [
            (0, "0"),
            (0, "1" + "0" * 249),
            (1, "1"),
            (1, "9" * 250),
            (40000, "40000"),
            (39999, "39999"),
            (40000, "1" + "0" * 249),
            (2, str(2**250)),
            (3, "9" * 250),
            (0, "9" * 250),
        ]
    if seed == 2:  # A = 40000 と 10^249
        return [(40000, "1" + "0" * 249)] * 100
    if seed == 3:  # 250 桁の乱択
        out = []
        for _ in range(100):
            a = r.range(0, 40000)
            out.append((a, big_with_length(r, 250, a)))
        return out
    if seed == 4:  # B = A × 10^k
        out = []
        for _ in range(100):
            a = r.range(1, 40000)
            k = r.range(0, 240)
            out.append((a, str(a) + "0" * k))
        return out
    if seed == 5:  # B が 9 の 250 桁
        return [(r.range(0, 40000), "9" * 250) for _ in range(100)]
    if seed == 6:  # A = 0
        out = []
        for _ in range(100):
            length = r.range(1, 250)
            out.append((0, random_digits(r, length)))
        return out
    if seed == 7:  # B の桁数が 1 から 250
        out = []
        for _ in range(100):
            a = r.range(0, 40000)
            length = r.range(1, 250)
            out.append((a, big_with_length(r, length, a)))
        return out
    if seed == 8:  # B = A
        return [(a, str(a)) for a in r.ints(100, 0, 40000)]
    if seed == 9:  # A を 39900 から 40000 で乱択
        out = []
        for _ in range(100):
            a = r.range(39900, 40000)
            out.append((a, big_with_length(r, 250, a)))
        return out
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        out = []
        for _ in range(r.range(1, 5)):
            a = r.range(0, 300)
            if r.range(0, 4) == 0:
                b = big_with_length(r, 250, a)
            else:
                b = str(r.range(a, 10**30))
            out.append((a, b))
        return out
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    qs = case(seed)
    out = [str(len(qs))]
    out.extend(f"{a} {b}" for a, b in qs)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
