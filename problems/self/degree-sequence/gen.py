#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""次数列の判定と構成の入力を 1 ケース作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 21 は本番のケース。小さい角 (n = 1、2、3、4)、判定がぎりぎりの列、乱択のグラフの次数列 (作れる)、
乱択の列 (作れるとは限らない)、大きい n の疎なグラフの次数列、作れない大きい列の順に並べる。
制約は 1 <= n <= 2 * 10^5、0 <= d_i <= n - 1、d の和 <= 8 * 10^5。頂点は 0 始まりで、出力の辺は 0 から n - 1。

seed 1000 以上は、愚直解 (小さい n で全部のグラフを列挙する) で判定できる n <= 8 の乱択にする。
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

    def shuffle(self, a: list) -> None:
        for i in range(len(a) - 1, 0, -1):
            j = self.range(0, i)
            a[i], a[j] = a[j], a[i]


def random_graph_degrees(r: SplitMix64, n: int, m: int) -> list:
    """n 頂点の単純グラフ (辺が m 本) の次数列。作れる列が要るときに使う。"""
    if n == 1:
        return [0]
    m = min(m, n * (n - 1) // 2)
    seen = set()
    deg = [0] * n
    while len(seen) < m:
        u = r.range(0, n - 1)
        v = r.range(0, n - 1)
        if u == v:
            continue
        key = (min(u, v), max(u, v))
        if key in seen:
            continue
        seen.add(key)
        deg[u] += 1
        deg[v] += 1
    return deg


def random_degrees(r: SplitMix64, n: int, hi: int) -> list:
    """各値を 0 から hi の乱択にした列。作れるとは限らない。"""
    return [r.range(0, min(hi, n - 1)) for _ in range(n)]


def make_case(seed: int) -> list:
    r = SplitMix64(seed * 0x9E3779B97F4A7C15 + 12345)
    if seed == 0:
        return [0]
    if seed == 1:
        return [1, 1]
    if seed == 2:
        return [0, 1]
    if seed == 3:
        return [2, 2, 2]
    if seed == 4:
        return [3, 3, 3, 3]
    if seed == 5:
        return [4, 3, 2, 2, 1]
    if seed == 6:
        return [5, 5, 5, 5, 5, 1]
    if seed == 7:
        return [5, 5, 4, 3, 2, 1]
    if seed == 8:
        return random_degrees(r, 10, 4)
    if seed == 9:
        return random_graph_degrees(r, 10, 15)
    if seed == 10:
        return random_graph_degrees(r, 50, 100)
    if seed == 11:
        return random_degrees(r, 50, 20)
    if seed == 12:
        return random_graph_degrees(r, 300, 2000)
    if seed == 13:
        return random_degrees(r, 300, 30)
    if seed == 14:
        return random_graph_degrees(r, 1000, 50000)
    if seed == 15:
        return random_degrees(r, 1000, 40)
    if seed == 16:
        return random_graph_degrees(r, 2000, 200000)
    if seed == 17:
        # 中央の不等式で落ちる列: 半分の頂点を大きい次数にして、残りを 0 にする。
        n = 2000
        d = [0] * n
        for i in range(n // 2):
            d[i] = 1999
        return d
    if seed == 18:
        return [0] * 200000
    if seed == 19:
        return random_graph_degrees(r, 200000, 200000)
    if seed == 20:
        return random_graph_degrees(r, 200000, 400000)
    if seed == 21:
        # 和が奇数になる大きい列 (作れない)。
        d = random_graph_degrees(r, 200000, 200000)
        for i in range(len(d)):
            if d[i] + 1 < len(d):
                d[i] += 1
                break
        return d
    # seed 1000 以上: 愚直解で判定できる小さい乱択。
    n = r.range(1, 8)
    if seed % 3 == 0:
        return random_graph_degrees(r, n, r.range(0, n * (n - 1) // 2))
    return random_degrees(r, n, n - 1)


def main() -> None:
    seed = int(sys.argv[1])
    d = make_case(seed)
    n = len(d)
    out = [str(n)] + [str(x) for x in d]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
