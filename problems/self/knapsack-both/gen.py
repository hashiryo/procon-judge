#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/knapsack-both の入力を作る。

1 行目に「n cap」、続く n 行に「v w」を出す。0-1 ナップサックで、値は符号つき、重さは 0 以上。
seed 0 から 14 が本番のケース。n と cap を振り、Knapsack と knapsack_dp のどちらが速いかが
変わる大きさを入れる。kind = 1 は重さ 0 の品物と負の価値を混ぜたもの、kind = 2 は価値を重さに
比例させたもの (優越される組が少なく、Knapsack の表が大きくなる)。
seed 1000 以上は愚直解 (brute.hpp) と突き合わせるための小さい入力 (n <= 13、cap <= 100)。
"""
import sys

MASK64 = (1 << 64) - 1

# (n, cap, kind)
SHAPES = [
    (8, 5_000_000, 0),
    (20, 1_000_000, 2),
    (36, 10_000, 0),
    (36, 100_000, 0),
    (36, 1_000_000, 2),
    (40, 100_000, 0),
    (40, 1_000_000, 2),
    (40, 5_000_000, 2),
    (30, 50_000, 2),
    (12, 200_000, 0),
    (40, 200_000, 1),
    (40, 0, 0),
    (25, 2_000_000, 2),
    (40, 100, 2),
    (40, 10_000, 2),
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


def main() -> None:
    seed = int(sys.argv[1])
    rng = SplitMix64(seed * 1_000_003 + 17)
    if seed < len(SHAPES):
        n, cap, kind = SHAPES[seed]
        items = []
        lim_w = max(1, (2 * cap) // max(1, n)) if cap else 0
        if kind == 2:
            lim_w = max(lim_w, 100_000)
        for _ in range(n):
            if kind == 1 and rng.below(5) == 0:
                w = 0
            else:
                w = rng.below(lim_w + 1)
            if kind == 2:
                v = min(1_000_000_000, w * 200 + int(rng.below(1000 + 1)))
            else:
                v = rng.below(1_000_000_000 + 1)
            if kind == 1 and rng.below(4) == 0:
                v = -int(rng.below(1000 + 1))
            items.append((v, w))
    else:
        # 愚直解と突き合わせる小さい入力。
        n = int(seed % 13)
        cap = int(rng.below(101))
        items = []
        for _ in range(n):
            v = int(rng.below(121)) - 20
            w = int(rng.below(min(20, cap) + 1)) if cap > 0 else 0
            items.append((v, w))
    out = [f"{len(items)} {cap}"]
    out += [f"{v} {w}" for v, w in items]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
