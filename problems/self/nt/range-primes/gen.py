#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""区間の素数の列挙の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 12 は本番のケース。
seed 0 は端 (0、1、2 の近く、1 点だけの組、2^64 - 1 の近く)。seed 1 は 10^6 以下の短い区間 2000 組。
seed 2 は 1 から 10^8。seed 3 は 10^9 までの幅 10^7。seed 4 は 10^9 の近くの幅 10^5 を 10 組。
seed 5 は 10^12 までの幅 10^7。seed 6 は 10^12 の近くの幅 10^6 を 5 組。seed 7 は 10^12 の近くの幅 10^5 を 10 組。
seed 8 は 10^12 の近くの幅 1000 を 1000 組。seed 9 は 10^12 の近くの幅 5 * 10^7。
seed 10 は 10^14 までの幅 10^7。seed 11 は 10^14 の近くの幅 10^5 を 10 組。seed 12 は 10^18 の近くの幅 10^5 を 10 組。
seed 1000 以上は、試し割り (brute.hpp) で解ける hi <= 10^6、幅 <= 3000 の入力。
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


def near(r: SplitMix64, top: int, width: int, count: int) -> list:
    """上の端が top から top * 0.9 までの、幅 width の区間を count 組"""
    his = [r.range(top - top // 10, top) for _ in range(count)]
    return [(hi - width + 1, hi) for hi in his]


def case(seed: int) -> list:
    r = SplitMix64(0x5E6_0A11 + seed)
    if seed == 0:
        small = [(0, 0), (0, 1), (1, 2), (2, 2), (4, 4), (0, 30), (163, 163), (164, 167), (160, 400), (0, 100000)]
        # 163^2、4001^2、28001^2 の近く (篩う素数の数の変わり目) と、30 の倍数から始まる区間
        turn = [(q * q - 50, q * q + 50) for q in (163, 167, 3989, 4001, 27997, 28001, 65537)]
        wheel = [(30 * k, 30 * k + 29) for k in (10**5, 10**9, 10**15)] + [(30 * 10**10 + i, 30 * 10**10 + i) for i in range(30)]
        top = [(MASK64 - 1000, MASK64), (MASK64 - 58, MASK64 - 58), (MASK64, MASK64), (2**63 - 300, 2**63 + 300)]
        return small + turn + wheel + top
    if seed == 1:
        return [(lambda lo: (lo, lo + r.range(0, 1000)))(r.range(0, 10**6 - 1000)) for _ in range(2000)]
    if seed == 2:
        return [(1, 10**8)]
    if seed == 3:
        return [(10**9 - 10**7, 10**9)]
    if seed == 4:
        return near(r, 10**9, 10**5, 10)
    if seed == 5:
        return [(10**12 - 10**7, 10**12)]
    if seed == 6:
        return near(r, 10**12, 10**6, 5)
    if seed == 7:
        return near(r, 10**12, 10**5, 10)
    if seed == 8:
        return near(r, 10**12, 1000, 1000)
    if seed == 9:
        return near(r, 10**12, 5 * 10**7, 1)
    if seed == 10:
        return [(10**14 - 10**7, 10**14)]
    if seed == 11:
        return near(r, 10**14, 10**5, 10)
    if seed == 12:
        return near(r, 10**18, 10**5, 10)
    if seed >= 1000:
        qs = []
        for _ in range(r.range(1, 10)):
            lo = r.range(0, 10 ** r.range(1, 6) - 1)
            qs.append((lo, lo + r.range(0, 3000)))
        return qs
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    qs = case(int(sys.argv[1]))
    sys.stdout.write(f"{len(qs)}\n" + "".join(f"{lo} {hi}\n" for lo, hi in qs))


if __name__ == "__main__":
    main()
