#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""線形計画 (A x <= b、x >= 0 で c^T x の最大) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に N M。続く M 行に A の各行 (N 個の数)、その次の行に b (M 個)、最後の行に c (N 個)。

seed 0..13 は次のとおり。
  0: 見本。2 変数 2 制約で、最適値 25/3
  1: 実行不可能 (x + y >= 3 と x + y <= 2)
  2: 非有界 (x をいくらでも大きくできる)
  3: b に負の成分があり、実行可能 (2 段階法が要る。最適値 6)
  4: 退化 (b = 0 の行が並ぶ)
  5: 最適解が複数 (最適な面の上でどれも最適)
  6: 小数の係数
  7: 最適値が負 (1 変数、b が負)
  8: N = 120、M = 150 のランダム。c = A^T y (y >= 0) なので有界
  9: N = 100、M = 200 のランダム (c もランダム。有界とは限らない)
  10: 退化。N = M = 100 で b = 0、A は正。最適値 0
  11: Klee-Minty の立方体 (N = 12)。最適値 5^12
  12: 実行不可能 (N = 200、M = 100。a・x <= -10 と a・x >= 10 を並べる)
  13: 非有界 (N = 200、M = 150。A <= 0、b >= 0、c > 0)
seed 14..21 は尺度の大きい形と、Klee-Minty の N の大きい形。
  14: 見本の b を 10^9 倍 (A と c は小さいまま)。最適値は 25/3 * 10^9
  15: 見本の c を 10^9 倍 (A と b は小さいまま)。最適値は 25/3 * 10^9
  16: 見本の b と c を 10^9 倍。最適値は 25/3 * 10^18
  17: 見本の行ごとに係数の大きさを変える (行 0 は 10^6 倍、行 1 は 10^-1 倍。b の各行も同じ倍率)。
      実行可能領域は見本と同じなので最適値は 25/3
  18: seed 3 (b に負の成分) の b を 10^9 倍。最適値は 6 * 10^9
  19: seed 1 (実行不可能) の b を 10^9 倍。実行不可能のまま
  20: Klee-Minty の立方体 (N = 14)。最適値は 5^14
  21: seed 2 (非有界) の c を 10^9 倍。非有界のまま
seed 1000 以上は、頂点を全部列挙する愚直解 (brute.hpp) が解ける小さい入力 (N は 2 から 5、M は 2 から 7)。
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

    def between(self, lo: int, hi: int) -> int:
        return lo + self.below(hi - lo + 1)


def small_case(seed: int, r: SplitMix64) -> tuple[int, list[list], list, list]:
    """愚直解が解ける小さい LP。seed によって、実行不可能・非有界・退化・負の b・小数を混ぜる。"""
    n = r.between(2, 5)
    m = r.between(2, 7)
    kind = seed % 7
    if kind == 0:
        # 整数のランダム。実行不可能や非有界も混ざる。
        A = [[r.between(-9, 9) for _ in range(n)] for _ in range(m)]
        b = [r.between(-9, 9) for _ in range(m)]
        c = [r.between(-9, 9) for _ in range(n)]
    elif kind == 1:
        # 実行可能に作る (x0 を選んで b = A x0 + スラック)。
        A = [[r.between(-9, 9) for _ in range(n)] for _ in range(m)]
        x0 = [r.between(0, 5) for _ in range(n)]
        b = [sum(A[i][j] * x0[j] for j in range(n)) + r.between(0, 5) for i in range(m)]
        c = [r.between(-9, 9) for _ in range(n)]
    elif kind == 2:
        # 小数の係数 (1000 分の 1 刻み)。
        A = [[r.between(-1000, 1000) / 1000 for _ in range(n)] for _ in range(m)]
        b = [r.between(-1000, 1000) / 1000 for _ in range(m)]
        c = [r.between(-1000, 1000) / 1000 for _ in range(n)]
    elif kind == 3:
        # 退化。b を 0 にして、同じ行を重ねる。
        A = [[r.between(-6, 6) for _ in range(n)] for _ in range(m)]
        for i in range(1, m, 2):
            A[i] = A[i - 1][:]
        b = [0] * m
        if seed % 3 == 0:
            b[m - 1] = r.between(0, 5)
        c = [r.between(-9, 9) for _ in range(n)]
    elif kind == 4:
        # 非有界になりやすい (A <= 0、b >= 0、c >= 0)。
        A = [[r.between(-9, 0) for _ in range(n)] for _ in range(m)]
        b = [r.between(0, 9) for _ in range(m)]
        c = [r.between(0, 9) for _ in range(n)]
    elif kind == 5:
        # b に負の成分。半分は符号を反転した行を足して実行可能にする。
        A = [[r.between(-9, 9) for _ in range(n)] for _ in range(m)]
        b = [r.between(-9, -1) for _ in range(m)]
        c = [r.between(-9, 9) for _ in range(n)]
        if seed % 2 == 0 and m >= 2:
            for j in range(n):
                A[m - 1][j] = -A[0][j]
            b[m - 1] = -b[0] + r.between(0, 4)
    else:
        # 最適解が複数、または 1 変数。
        if seed % 2 == 1:
            n = 1
            A = [[r.between(-5, 5)] for _ in range(m)]
            b = [r.between(-5, 5) for _ in range(m)]
            c = [r.between(-5, 5)]
        else:
            A = [[r.between(-9, 9) for _ in range(n)] for _ in range(m)]
            b = [r.between(-9, 9) for _ in range(m)]
            c = A[0][:]  # 先頭の行を目的関数と同じ向きにして、最適な面を作る
    return n, A, b, c


def production(seed: int, r: SplitMix64) -> tuple[int, list[list], list, list]:
    if seed == 0:
        return 2, [[2, 1], [1, 2]], [5, 5], [2, 3]
    if seed == 1:
        return 2, [[-1, -1], [1, 1]], [-3, 2], [1, 1]
    if seed == 2:
        return 2, [[-1, 0]], [1], [1, 0]
    if seed == 3:
        return 2, [[-1, -1], [1, 0], [0, 1]], [-1, 3, 3], [1, 1]
    if seed == 4:
        return 3, [[1, 1, 1], [1, -2, 0], [-1, -1, 0], [0, 1, 1]], [5, 0, 0, 4], [2, 3, 1]
    if seed == 5:
        return 3, [[1, 1, 1], [1, 0, 0]], [5, 2], [1, 1, 1]
    if seed == 6:
        return 2, [[0.5, 1], [1, 0.75], [1, 0]], [2.5, 3, 4], [1.5, 2.25]
    if seed == 7:
        return 1, [[-1]], [-2], [-1]
    if seed == 8:
        n, m = 120, 150
        A = [[r.between(-100, 100) for _ in range(n)] for _ in range(m)]
        x0 = [r.between(0, 20) for _ in range(n)]
        b = [sum(A[i][j] * x0[j] for j in range(n)) + r.between(0, 100) for i in range(m)]
        # c = A^T y (y >= 0) にすると、実行可能な x で c・x = y・(A x) <= y・b なので有界。
        y = [r.between(0, 3) if r.below(2) else 0 for _ in range(m)]
        c = [sum(A[i][j] * y[i] for i in range(m)) for j in range(n)]
        return n, A, b, c
    if seed == 9:
        n, m = 100, 200
        A = [[r.between(-100, 100) for _ in range(n)] for _ in range(m)]
        x0 = [r.between(0, 20) for _ in range(n)]
        b = [sum(A[i][j] * x0[j] for j in range(n)) + r.between(0, 100) for i in range(m)]
        c = [r.between(-100, 100) for _ in range(n)]
        return n, A, b, c
    if seed == 10:
        n = m = 100
        A = [[r.between(1, 9) for _ in range(n)] for _ in range(m)]
        return n, A, [0] * m, [1] * n
    if seed == 11:
        n = 12
        A = [[2 ** (i - j) if j <= i else 0 for j in range(n)] for i in range(n)]
        b = [5 ** (i + 1) for i in range(n)]
        c = [2 ** (n - 1 - i) for i in range(n)]
        return n, A, b, c
    if seed == 12:
        n, m = 200, 100
        a = [r.between(-100, 100) for _ in range(n)]
        if all(v == 0 for v in a):
            a[0] = 1
        A = [a[:], [-v for v in a]]
        b = [-10, -10]  # a・x <= -10 と a・x >= 10 で実行不可能
        for _ in range(m - 2):
            A.append([r.between(-100, 100) for _ in range(n)])
            b.append(r.between(0, 100))
        c = [r.between(-100, 100) for _ in range(n)]
        return n, A, b, c
    if seed == 13:
        n, m = 200, 150
        A = [[r.between(-100, 0) for _ in range(n)] for _ in range(m)]
        b = [r.between(0, 100) for _ in range(m)]
        c = [r.between(1, 100) for _ in range(n)]
        return n, A, b, c
    if seed == 14:
        # 見本の b だけ 10^9 倍する (A と c は小さいまま)。最適値は 25/3 * 10^9。
        return 2, [[2, 1], [1, 2]], [5 * 10**9, 5 * 10**9], [2, 3]
    if seed == 15:
        # 見本の c だけ 10^9 倍する (A と b は小さいまま)。最適値は 25/3 * 10^9。
        return 2, [[2, 1], [1, 2]], [5, 5], [2 * 10**9, 3 * 10**9]
    if seed == 16:
        # 見本の b と c を 10^9 倍する。最適値は 25/3 * 10^18。
        return 2, [[2, 1], [1, 2]], [5 * 10**9, 5 * 10**9], [2 * 10**9, 3 * 10**9]
    if seed == 17:
        # 見本の行ごとに係数の大きさを変える (行 0 は 10^6 倍、行 1 は 10^-1 倍。b も同じ倍率)。
        # 実行可能領域は見本と同じなので最適値は 25/3。
        return 2, [[2e6, 1e6], [1e-1, 2e-1]], [5e6, 5e-1], [2, 3]
    if seed == 18:
        # seed 3 (b に負の成分があり、2 段階法が要る) の b を 10^9 倍する。最適値は 6 * 10^9。
        return 2, [[-1, -1], [1, 0], [0, 1]], [-1 * 10**9, 3 * 10**9, 3 * 10**9], [1, 1]
    if seed == 19:
        # seed 1 (実行不可能) の b を 10^9 倍する。実行不可能のまま。
        return 2, [[-1, -1], [1, 1]], [-3 * 10**9, 2 * 10**9], [1, 1]
    if seed == 20:
        # Klee-Minty の立方体 (n = 14)。最適値は 5^14。
        n = 14
        A = [[2 ** (i - j) if j <= i else 0 for j in range(n)] for i in range(n)]
        b = [5 ** (i + 1) for i in range(n)]
        c = [2 ** (n - 1 - i) for i in range(n)]
        return n, A, b, c
    if seed == 21:
        # seed 2 (非有界) の c を 10^9 倍する。非有界のまま。
        return 2, [[-1, 0]], [1], [10**9, 0]
    raise SystemExit(f"unknown seed {seed}")


def fmt(x) -> str:
    if isinstance(x, int) or x == int(x):
        return str(int(x))
    return f"{x:.10f}"


def main() -> None:
    seed = int(sys.argv[1])
    r = SplitMix64(seed * 1000003 + 12345)
    if seed >= 1000:
        n, A, b, c = small_case(seed, r)
    else:
        n, A, b, c = production(seed, r)
    assert 1 <= n <= 200, n
    assert 1 <= len(A) <= 200, len(A)
    assert len(b) == len(A) and len(c) == n, (len(A), len(b), len(c))
    for row in A:
        assert len(row) == n, (len(row), n)
    out = [f"{n} {len(A)}"]
    out += [" ".join(fmt(v) for v in row) for row in A]
    out.append(" ".join(fmt(v) for v in b))
    out.append(" ".join(fmt(v) for v in c))
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
