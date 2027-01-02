#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/independent-set-compare の入力を作る。

1 行目に「n m」、続く m 行に辺 u v を出す。n <= 200。
seed 0 から 18 が本番のケース。密度と形 (疎、密、道、星、格子、クリークの集まり) を振る。
seed 1000 以上は愚直解 (brute.hpp) と突き合わせるための小さい入力 (n <= 16、自己ループと多重辺を混ぜる)。
"""
import sys

MASK64 = (1 << 64) - 1
# (n, p) の乱択グラフ (p は 100 万ぶんの分子)
RANDOM = [
    (12, 500_000),
    (40, 800_000),
    (60, 500_000),
    (80, 800_000),
    (100, 20_000),
    (100, 50_000),
    (100, 100_000),
    (100, 300_000),
    (100, 400_000),
    (121, 30_000),
    (200, 20_000),
]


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


def random_graph(rng, n, pnum):
    es = []
    for i in range(n):
        for j in range(i + 1, n):
            if int(rng.below(1_000_000)) < pnum:
                es.append((i, j))
    return es


def path(n):
    return [(i, i + 1) for i in range(n - 1)]


def cycle(n):
    return [(i, (i + 1) % n) for i in range(n)]


def star(n):
    return [(0, i) for i in range(1, n)]


def grid(h, w):
    es = []
    for i in range(h):
        for j in range(w):
            v = i * w + j
            if i + 1 < h:
                es.append((v, (i + 1) * w + j))
            if j + 1 < w:
                es.append((v, v + 1))
    return es


def cliques(count, size):
    es = []
    for c in range(count):
        for i in range(size):
            for j in range(i + 1, size):
                es.append((c * size + i, c * size + j))
    return es


def main() -> None:
    seed = int(sys.argv[1])
    rng = SplitMix64(seed * 1_000_003 + 59)
    if seed >= 1000:
        n = int(rng.below(17))
        pnum = int(rng.below(1_000_001))
        es = random_graph(rng, n, pnum)
        # 自己ループと向きの逆の多重辺を混ぜる。
        if n > 0 and rng.below(2) == 0:
            u = int(rng.below(n))
            es.append((u, u))
            v = int(rng.below(n))
            w = int(rng.below(n))
            es.append((v, w))
            es.append((w, v))
    elif seed == 0:
        n, es = 6, [(0, 1), (1, 2), (2, 0), (2, 3), (3, 4)]
    elif seed == 1:
        n, es = 0, []
    elif seed == 2:
        n, es = 1, []
    elif seed < 3 + len(RANDOM):
        n, pnum = RANDOM[seed - 3]
        es = random_graph(rng, n, pnum)
    else:
        shapes = [
            (200, path(200)),
            (200, star(200)),
            (196, grid(14, 14)),
            (200, cliques(40, 5)),
            (200, cycle(200)),
        ]
        n, es = shapes[seed - 3 - len(RANDOM)]
    out = [f"{n} {len(es)}"]
    out += [f"{u} {v}" for u, v in es]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
