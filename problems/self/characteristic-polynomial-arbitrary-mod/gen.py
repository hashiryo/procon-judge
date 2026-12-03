#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""法 m (1 <= m <= 10^9) 上の N x N 行列の特性多項式の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 13 は本番のケース。例、角 (N = 0、N = 1、m = 1、全部 0)、小さいランダム、
制約いっぱいのランダム (法は素数と合成数)、遅くなりやすい形 (列に単元が無い、非零が少ない) の順に並べる。
seed 1000 以上は、愚直解 (Berkowitz、O(N^4)) で解ける N <= 30 の入力で、法と大きさと値を splitmix64 で選ぶ。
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


def dense(r: SplitMix64, n: int, m: int) -> list:
    return [r.ints(n, 0, m - 1) for _ in range(n)]


def sparse(r: SplitMix64, n: int, m: int, per_row: int) -> list:
    rows = []
    for _ in range(n):
        row = [0] * n
        for _ in range(per_row):
            row[r.range(0, n - 1)] = r.range(1, m - 1)
        rows.append(row)
    return rows


def upper(r: SplitMix64, n: int, m: int) -> list:
    return [[r.range(0, m - 1) if i <= j else 0 for j in range(n)] for i in range(n)]


def case(seed: int) -> tuple:
    r = SplitMix64(0xC8A2_5EED + seed)
    if seed == 0:  # 例
        return 3, 6, [[1, 2, 3], [4, 5, 0], [1, 0, 2]]
    if seed == 1:  # N = 0
        return 0, 12, []
    if seed == 2:  # N = 1
        return 1, 4, [[3]]
    if seed == 3:  # 小さいランダム、法が 2 (素数)
        return 8, 2, dense(r, 8, 2)
    if seed == 4:  # 制約いっぱい、法が素数 (yosupo の characteristic-polynomial と同じ法)
        return 500, 998244353, dense(r, 500, 998244353)
    if seed == 5:  # 制約いっぱい、法が 10^9 (合成数)
        return 500, 1000000000, dense(r, 500, 1000000000)
    if seed == 6:  # 制約いっぱい、法が 6 (小さい合成数)
        return 500, 6, dense(r, 500, 6)
    if seed == 7:  # 法が 1 (どの値も 0)
        return 500, 1, [[0] * 500 for _ in range(500)]
    if seed == 8:  # 制約いっぱい、法が 2^29 (合成数)
        return 500, 536870912, dense(r, 500, 536870912)
    if seed == 9:  # 列に単元が無い (値が全部偶数、法が 12)。互除法の道を全部の列で通る
        return 400, 12, [[2 * r.range(0, 5) for _ in range(400)] for _ in range(400)]
    if seed == 10:  # 非零が少ない (1 行に 2 個)。要を探す列が 0 の行が多く、入れ替えも起きる
        return 500, 12, sparse(r, 500, 12, 2)
    if seed == 11:  # 上三角、法が大きい素数
        return 500, 999999937, upper(r, 500, 999999937)
    if seed == 12:  # 制約いっぱい、法が 999999999 (3 で割れる合成数)
        return 500, 999999999, dense(r, 500, 999999999)
    if seed == 13:  # 中くらいの大きさ、法が 30 (2 * 3 * 5)
        return 250, 30, dense(r, 250, 30)
    raise SystemExit(f"no case: {seed}")


MODS = [1, 2, 4, 6, 8, 9, 12, 16, 30, 64, 210, 1000, 1013, 65536, 998244353, 1000000000]


def small(seed: int) -> tuple:
    r = SplitMix64(seed)
    m = MODS[r.range(0, len(MODS) - 1)]
    n = r.range(0, 30)
    return n, m, dense(r, n, m) if m > 1 else [[0] * n for _ in range(n)]


def main() -> None:
    seed = int(sys.argv[1])
    n, m, a = small(seed) if seed >= 1000 else case(seed)
    out = [f"{n} {m}"]
    out += [" ".join(map(str, row)) for row in a]
    print("\n".join(out))


if __name__ == "__main__":
    main()
