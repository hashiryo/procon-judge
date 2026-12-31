#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""1 点代入と区間最大公約数の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に N Q、2 行目に a_0 ... a_{N-1}、続く Q 行が「0 p x」(a_p = x) か「1 l r」(gcd(a_l, ..., a_{r-1}) を出す、l < r)。
値は 0 以上 10^18 以下の整数。kind が "random" のケースは一様な乱数で、最大公約数がすぐ 1 になる。
kind が "common" のケースはすべての値が大きい素数 D の倍数で、どの区間の最大公約数も D 以上に残る。
seed 1000 以上は愚直解と突き合わせる小さい入力。
乱数は Python の random の版による違いを避けるため splitmix64 で作る。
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

    def below(self, n: int) -> int:
        return (self.next() * n) >> 64


# seed -> (N, Q, 値の作り方, 取得の割合 (%), 区間の長さの上限 (0 なら制限なし))
CASES = {
    0: (8, 12, "random", 50, 0),
    1: (500000, 500000, "random", 50, 0),
    2: (500000, 500000, "random", 50, 32),
    3: (500000, 500000, "random", 90, 0),
    4: (500000, 500000, "random", 10, 0),
    5: (500000, 500000, "common", 50, 0),
    6: (500000, 500000, "common", 50, 32),
    7: (1 << 19, 500000, "random", 50, 0),
    8: (499999, 500000, "random", 50, 0),
    9: (1, 10, "common", 50, 0),
}
COMMON = 999999937  # common のケースの共通の約数 (大きい素数)


def main() -> None:
    seed = int(sys.argv[1])
    r = SplitMix64(seed * 1000003 + 12345)
    if seed >= 1000:
        n, q = 1 + r.below(40), 1 + r.below(60)
        kind = "common" if r.below(2) else "random"
        get_pct, short = 50, 0
        v = [10, 10**9, 10**18][r.below(3)]
        mul = [2, 3, 6, 12, 30][r.below(5)]
    else:
        n, q, kind, get_pct, short = CASES[seed]
        v, mul = 10**18, COMMON

    def val() -> int:
        if kind == "common":
            return mul * r.below(v // mul + 1)
        return r.below(v + 1)

    a = [val() for _ in range(n)]
    out = [f"{n} {q}", " ".join(map(str, a))]
    for _ in range(q):
        if r.below(100) < get_pct:
            if short:
                k = 1 + r.below(min(short, n))
                lo = r.below(n - k + 1)
                out.append(f"1 {lo} {lo + k}")
            else:
                lo, hi = r.below(n + 1), r.below(n + 1)
                if lo > hi:
                    lo, hi = hi, lo
                if lo == hi:
                    if hi < n:
                        hi = lo + 1
                    else:
                        lo = hi - 1
                out.append(f"1 {lo} {hi}")
        else:
            p = r.below(n)
            out.append(f"0 {p} {val()}")
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
