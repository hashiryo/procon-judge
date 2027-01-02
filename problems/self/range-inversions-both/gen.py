#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/range-inversions-both の入力を作る。

1 行目の「n q」、次の行に列 a、続く q 行にクエリ l r を出す。
seed 0 から 12 が本番のケース。形 (昇順、逆順、すべて同じ、重複、負、短い区間など) を振る。
seed 1000 以上は愚直解 (brute.hpp) と突き合わせるための小さい入力 (n <= 30、q <= 20)。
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

    def pick(self, lo: int, hi: int) -> int:
        return lo + int(self.below(hi - lo + 1))


def main() -> None:
    seed = int(sys.argv[1])
    rng = SplitMix64(seed * 1_000_003 + 7)
    if seed == 0:
        a = [3, 1, 2, 1]
        qs = [(0, 4), (1, 4), (2, 2)]
    elif seed == 1:
        a, qs = [5], [(0, 1)]
    elif seed == 2:
        a, qs = [2, 1], [(0, 2), (0, 1), (1, 2)]
    elif seed >= 1000:
        n = int(rng.below(31))
        a = [int(rng.below(7)) - 2 for _ in range(n)]
        q = 1 + int(rng.below(20))
        qs = []
        for _ in range(q):
            l = int(rng.below(n + 1)) if n else 0
            r = l + int(rng.below(n - l + 1))
            qs.append((l, r))
    else:
        n = q = 100_000
        if seed == 3:
            a = list(range(n))
        elif seed == 4:
            a = list(range(n, 0, -1))
        elif seed == 5:
            a = [7] * n
        elif seed == 6:
            a = [int(rng.below(50)) for _ in range(n)]
        elif seed == 7:
            a = [int(rng.pick(-10**9, 10**9)) for _ in range(n)]
        elif seed == 8:
            a = [int(rng.below(10**9)) for _ in range(n)]
            q = 1
        elif seed == 9:
            a = [int(rng.below(10**9)) for _ in range(n)]
        elif seed == 10:
            a = [(i * 7919) % 101 if i % 2 else 100 - (i * 7919) % 101 for i in range(n)]
        elif seed == 11:
            a = [int(rng.pick(-10**9, 10**9)) for _ in range(n)]
        else:
            a = [int(rng.below(10**9)) for _ in range(n)]
        qs = []
        if seed == 8:
            qs.append((0, n))
        elif seed == 9:
            for _ in range(q):
                l = int(rng.below(n))
                r = min(n, l + 1 + int(rng.below(10)))
                qs.append((l, r))
        elif seed == 12:
            for i in range(q):
                if i % 2 == 0:
                    l = int(rng.below(n + 1))
                    r = l + int(rng.below(n - l + 1))
                else:
                    l, r = 0, n
                qs.append((l, r))
        else:
            for _ in range(q):
                l = int(rng.below(n + 1))
                r = l + int(rng.below(n - l + 1))
                qs.append((l, r))
    out = [f"{len(a)} {len(qs)}", " ".join(map(str, a))]
    out += [f"{l} {r}" for l, r in qs]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
