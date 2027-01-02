#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/nt/binomial-prime-mod の入力を作る。

1 行目に T、続く T 行に「n r」を出す (素数 999983 を法とする二項係数)。
seed 0 から 11 は問いの数と n の大きさを振った本番のケース。
seed 1000 以上は愚直解 (brute.hpp) と突き合わせるための小さい入力 (n <= 60、T <= 5)。
"""
import sys

P = 999983
MASK64 = (1 << 64) - 1
EDGE = [(0, 0), (P - 1, 0), (P - 1, P - 1), (P - 1, 499991), (1, 1), (100, 50)]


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
    rng = SplitMix64(seed * 1_000_003 + 23)
    if seed >= 1000:
        t = 1 + seed % 5
        qs = []
        for _ in range(t):
            n = int(rng.below(61))
            r = int(rng.below(n + 1))
            qs.append((n, r))
    elif seed == 5:
        qs = list(EDGE)
    elif seed < 5:
        t = [1, 10, 100, 1000, 10000][seed]
        qs = []
        for _ in range(t):
            n = int(rng.below(P))
            qs.append((n, int(rng.below(n + 1))))
    else:
        t = {6: 100, 7: 1000, 8: 10000, 9: 10000, 10: 100, 11: 1}[seed]
        qs = []
        for _ in range(t):
            if seed in (7, 9, 11):
                n = P - 1 - int(rng.below(1000))
            elif seed == 10:
                n = int(rng.below(100))
            else:
                n = int(rng.below(P))
            qs.append((n, int(rng.below(n + 1))))
    out = [str(len(qs))]
    out += [f"{n} {r}" for n, r in qs]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
