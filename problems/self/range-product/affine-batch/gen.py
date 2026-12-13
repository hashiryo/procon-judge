#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""1 次関数の合成の区間の積の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に N Q。続く N 行に 1 次関数 f_i(x) = a_i x + b_i の a_i b_i。続く Q 行に区間 l r (0 <= l < r <= N)。
答えるのは f_l∘f_{l+1}∘...∘f_{r-1}。合成は (f∘g)(x) = f(g(x)) で、可換でない。
a_i、b_i は 998244353 未満。seed 1000 以上は愚直解と突き合わせる小さい入力。
乱数は Python の random の版による違いを避けるため splitmix64 で作る。
"""
import sys

MASK64 = (1 << 64) - 1
MOD = 998244353


class SplitMix64:
    def __init__(self, seed: int) -> None:
        self.x = seed & MASK64

    def next(self) -> int:
        self.x = (self.x + 0x9E3779B97F4A7C15) & MASK64
        z = self.x
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
        return z ^ (z >> 31)

    def below(self, n: int) -> int:
        return (self.next() * n) >> 64


# seed -> (種類, N, Q)
CASES = {
    0: ("sample", 5, 8),
    1: ("n1", 1, 1),
    2: ("small", 40, 100),
    3: ("block", 64, 300),
    4: ("small", 1000, 2000),
    5: ("random", 500000, 500000),
    6: ("random", 500000, 1000),
    7: ("short", 500000, 500000),
    8: ("aligned", 500000, 500000),
    9: ("random", 262144, 500000),
}


def main() -> None:
    seed = int(sys.argv[1])
    r = SplitMix64(seed * 1000003 + 12345)
    if seed >= 1000:
        kind, n, q = "small", 1 + r.below(60), 1 + r.below(120)
    else:
        kind, n, q = CASES[seed]

    def value() -> str:
        # 0、1、法 - 1 のような角を混ぜる。
        x = r.below(16)
        if x == 0:
            return "0"
        if x == 1:
            return "1"
        if x == 2:
            return str(MOD - 1)
        return str(r.below(MOD))

    def interval() -> tuple[int, int]:
        if kind == "sample":
            return SAMPLE[r.below(len(SAMPLE))]
        if kind == "short":
            k = 1 + r.below(16)
            lo = r.below(n - k + 1)
            return lo, lo + k
        if kind == "aligned":
            # 塊の境目 (8 と 16 の倍数) に寄せた長い区間。
            lo = r.below(n // 16) * 16
            if r.below(4) == 0:
                lo += 15
            hi = lo + 1 + r.below(n - lo)
            hi -= hi % 16
            if hi <= lo:
                hi = min(n, lo + 16)
            return lo, hi
        if kind == "block":
            # 小さい列で、境目の周りを細かく。
            lo = r.below(n)
            hi = min(n, lo + 1 + r.below(20))
            if r.below(2):
                lo, hi = (lo // 8) * 8, min(n, (lo // 8) * 8 + 8 * (1 + r.below(4)))
            if lo >= hi:
                hi = lo + 1
            return lo, hi
        lo = r.below(n)
        hi = r.below(n) + 1
        if lo > hi:
            lo, hi = hi, lo
        if lo == hi:
            hi = min(n, lo + 1)
        return lo, hi

    if kind == "sample":
        q = len(SAMPLE)
    out = [f"{n} {q}"]
    out.extend(f"{value()} {value()}" for _ in range(n))
    for _ in range(q):
        lo, hi = (0, 1) if kind == "n1" else interval()
        assert 0 <= lo < hi <= n, (lo, hi, n)
        out.append(f"{lo} {hi}")
    sys.stdout.write("\n".join(out) + "\n")


# 見本の区間 (n = 5)。長さ 1、全体、塊の境目の手前と向こう側を入れておく。
SAMPLE = [(0, 1), (4, 5), (0, 5), (1, 4), (0, 2), (3, 5), (2, 3), (1, 2)]


if __name__ == "__main__":
    main()
