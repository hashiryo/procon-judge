#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/nt/factorial-size の入力を作る。

1 行目に T、2 行目に T 個の n を出す。n! mod 998244353 を、n の大きさと問いの数ごとに測る。
seed 0 から 11 は本番のケース (n <= 5 * 10^6)。seed 1000 以上は突き合わせ用の小さい入力 (n <= 1000)。
"""
import sys

MASK64 = (1 << 64) - 1
MOD = 998244353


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
    rng = SplitMix64(seed * 1_000_003 + 19)
    if seed == 0:
        ns = [10]
    elif seed == 1:
        ns = [0]
    elif seed == 2:
        ns = [1000]
    elif seed == 3:
        ns = [100_000]
    elif seed == 4:
        ns = [1_000_000]
    elif seed == 5:
        ns = [5_000_000]
    elif seed == 6:
        ns = [0, 1, 2, 10, 100]
    elif seed == 7:
        ns = [100_000, 500_000, 1_000_000, 2_000_000, 5_000_000]
    elif seed == 8:
        ns = [int(rng.below(1_000_001)) for _ in range(10)]
    elif seed == 9:
        ns = [int(rng.below(100_001)) for _ in range(100)]
    elif seed == 10:
        ns = [int(rng.below(500_001)) for _ in range(20)]
    elif seed == 11:
        ns = [5_000_000, 1, 5_000_000, 0]
    else:
        ns = [int(rng.below(1001)) for _ in range(1 + seed % 5)]
    for n in ns:
        assert 0 <= n < MOD and n <= 5_000_000 if seed < 1000 else n <= 1000
    sys.stdout.write(f"{len(ns)}\n")
    sys.stdout.write(" ".join(map(str, ns)) + "\n")


if __name__ == "__main__":
    main()
