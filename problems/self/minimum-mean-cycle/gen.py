#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""最小平均閉路の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に N M。続く M 行に辺 u v w (0 <= u, v < N、-10^9 <= w <= 10^9)。u から v へ向かう有向の辺で、
自己ループと平行な辺があってよい。答えるのは、閉路の辺の重みの和 / 辺の数の最小を既約分数にしたもの。

seed 0..9 は次のとおり。
  0: 見本。N = 4、2 つの閉路がある
  1: 閉路が無い (DAG。負の重みの辺を含む)
  2: 自己ループ。負の自己ループが答え
  3: 多重辺。同じ 2 頂点の間に重みの違う辺を重ねる
  4: 負の重み。負の閉路が 1 つだけある
  5: 全部同じ重み
  6: 1 つの閉路だけ。ほかの辺は閉路へ入る木
  7: 強連結でない (2 つの閉路のうち平均の小さいほうが答え)
  8: 制約いっぱいのランダム (N = 500、M = 10^4、重みは -10^9 以上 10^9 以下)
  9: 遅くなりやすい形。500 頂点の閉路 (重みは 1 つだけ 1、ほかは 0) と、正の重みの辺 9500 本。答えは 1/500
seed 1000 以上は、全閉路を列挙する愚直解が解ける小さい入力 (N <= 7、M <= 14)。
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


# seed -> (N, [(u, v, w), ...])
CASES = {
    0: (4, [(0, 1, 2), (1, 2, 5), (2, 0, 2), (0, 2, 10)]),
    1: (6, [(0, 1, -4), (0, 2, 3), (1, 3, 2), (2, 3, -1), (3, 4, 7), (1, 4, -2), (4, 5, 0), (2, 5, 5)]),
    2: (5, [(2, 2, -3), (0, 1, 4), (1, 0, 2), (3, 4, -1), (4, 3, -1)]),
    3: (4, [(0, 1, 5), (0, 1, -1), (1, 0, 1), (1, 0, 2), (2, 3, 4), (3, 2, 4), (2, 2, 7)]),
    4: (6, [(0, 1, 3), (1, 2, -5), (2, 0, 1), (3, 0, -4), (2, 4, 2), (4, 5, -3)]),
    5: (7, [(i, (i + 1) % 7, 3) for i in range(7)] + [(0, 3, 3), (4, 6, 3), (5, 5, 3)]),
    6: (6, [(0, 1, 1), (1, 2, 2), (2, 3, 4), (3, 0, 0), (4, 0, 5), (5, 2, -2), (4, 5, 1)]),
    7: (8, [(0, 1, 1), (1, 2, 1), (2, 0, 2), (3, 4, 5), (4, 5, 5), (5, 3, 5), (6, 0, 1), (3, 6, 2), (7, 5, 3), (2, 7, 0), (1, 4, 0)]),
}


def small_case(seed: int, r: SplitMix64) -> tuple[int, list[tuple[int, int, int]]]:
    n = 1 + r.below(7)
    m = r.below(15)
    es = [(r.below(n), r.below(n), r.between(-9, 9)) for _ in range(m)]
    kind = seed % 7
    if kind == 0 and n >= 2:
        # DAG (u < v の辺だけ)。
        es = []
        for _ in range(m):
            u = r.below(n - 1)
            v = u + 1 + r.below(n - 1 - u)
            es.append((u, v, r.between(-9, 9)))
    elif kind == 1:
        # 偶数番目の辺を自己ループにする。
        for i in range(0, m, 2):
            u = r.below(n)
            es[i] = (u, u, r.between(-9, 9))
    elif kind == 2:
        # 全部同じ重み。
        es = [(u, v, 3) for (u, v, _) in es]
    elif kind == 3 and n >= 2:
        # 2 頂点の間に多重辺を重ねる。
        a, b = r.below(n), r.below(n)
        es = [(a, b, r.between(-9, 9)) for _ in range(m // 2)]
        es += [(b, a, r.between(-9, 9)) for _ in range(m - m // 2)]
    return n, es


def main() -> None:
    seed = int(sys.argv[1])
    r = SplitMix64(seed * 1000003 + 12345)
    if seed >= 1000:
        n, es = small_case(seed, r)
    elif seed in CASES:
        n, es = CASES[seed]
    elif seed == 8:
        n = 500
        es = [(r.below(500), r.below(500), r.between(-10**9, 10**9)) for _ in range(10**4)]
    elif seed == 9:
        n = 500
        es = [(i, (i + 1) % 500, 1 if i == 499 else 0) for i in range(500)]
        while len(es) < 10**4:
            es.append((r.below(500), r.below(500), r.between(1, 10**9)))
    else:
        raise SystemExit(f"unknown seed {seed}")
    assert 1 <= n <= 500, n
    assert len(es) <= 10**4, len(es)
    for u, v, w in es:
        assert 0 <= u < n and 0 <= v < n, (u, v, n)
        assert -10**9 <= w <= 10**9, w
    out = [f"{n} {len(es)}"]
    out.extend(f"{u} {v} {w}" for (u, v, w) in es)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
