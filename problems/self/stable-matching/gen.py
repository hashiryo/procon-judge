#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""安定マッチングの入力を 1 ケース作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 14 は本番のケース。小さい角 (n = 1 から 5)、乱択の順位、全員が同じ順に好む列、逆順の列、
n を 1000 まで上げたものの順に並べる。1 <= n <= 1000。

seed 1000 以上は、愚直解 (全部のマッチングを試す) で確かめられる n <= 6 の乱択にする。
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

    def perm(self, n: int) -> list:
        a = list(range(n))
        for i in range(n - 1, 0, -1):
            j = self.range(0, i)
            a[i], a[j] = a[j], a[i]
        return a


def random_case(r: SplitMix64, n: int) -> tuple:
    return ([r.perm(n) for _ in range(n)], [r.perm(n) for _ in range(n)])


def same_order(r: SplitMix64, n: int) -> tuple:
    """A も B も 0, 1, ..., n-1 の順に好む (A の 0 と B の 0 が結ばれる)。"""
    order = list(range(n))
    return ([order[:] for _ in range(n)], [order[:] for _ in range(n)])


def reverse_order(r: SplitMix64, n: int) -> tuple:
    """A は 0, 1, ... の順、B は n-1, n-2, ... の順に好む。"""
    fwd = list(range(n))
    rev = list(range(n - 1, -1, -1))
    return ([fwd[:] for _ in range(n)], [rev[:] for _ in range(n)])


def worst_case(r: SplitMix64, n: int) -> tuple:
    """A の i は i, i+1, ... の順、B の j は j, j-1, ... の順に好む (提案が最後まで続く形)。"""
    pref_a = [[(i + k) % n for k in range(n)] for i in range(n)]
    pref_b = [[(j - k) % n for k in range(n)] for j in range(n)]
    return (pref_a, pref_b)


def make_case(seed: int) -> tuple:
    r = SplitMix64(seed * 0x9E3779B97F4A7C15 + 999)
    fixed = {
        0: 1,
        1: 2,
        2: 3,
        3: 4,
        4: 5,
    }
    if seed in fixed:
        return random_case(r, fixed[seed])
    if seed == 5:
        return random_case(r, 10)
    if seed == 6:
        return same_order(r, 10)
    if seed == 7:
        return random_case(r, 50)
    if seed == 8:
        return reverse_order(r, 50)
    if seed == 9:
        return random_case(r, 200)
    if seed == 10:
        return worst_case(r, 200)
    if seed == 11:
        return random_case(r, 500)
    if seed == 12:
        return random_case(r, 1000)
    if seed == 13:
        return same_order(r, 1000)
    if seed == 14:
        return worst_case(r, 1000)
    # seed 1000 以上: 愚直解で確かめられる小さい乱択。
    n = r.range(1, 6)
    if seed % 4 == 0:
        return same_order(r, n)
    if seed % 4 == 1:
        return reverse_order(r, n)
    return random_case(r, n)


def main() -> None:
    seed = int(sys.argv[1])
    pref_a, pref_b = make_case(seed)
    n = len(pref_a)
    out = [str(n)]
    for row in pref_a:
        out.append(" ".join(map(str, row)))
    for row in pref_b:
        out.append(" ".join(map(str, row)))
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
