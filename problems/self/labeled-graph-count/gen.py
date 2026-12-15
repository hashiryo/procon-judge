#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""連結なラベル付きグラフの数え上げの入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に N (1 <= N <= 10^6)。答えるのは、n = 1, ..., N の連結なラベル付き単純無向グラフの数を
mod 998244353 で出したもの。

seed 0..9 は次のとおり。
  0: 見本。N = 4
  1: N = 1
  2: N = 2
  3: N = 3
  4: N = 10
  5: N = 1000
  6: N = 100000
  7: N = 1000000 (制約いっぱい)
  8: N = 999983 (NTT の長さが 2 の冪から最も遠い、制約いっぱいの近く)
  9: N = 524288 (2 の冪)
seed 1000 以上は、O(N^2) の漸化式の愚直解が解ける小さい入力 (N <= 2000)。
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


CASES = {
    0: 4,
    1: 1,
    2: 2,
    3: 3,
    4: 10,
    5: 1000,
    6: 100000,
    7: 1000000,
    8: 999983,
    9: 524288,
}


def main() -> None:
    seed = int(sys.argv[1])
    if seed in CASES:
        n = CASES[seed]
    elif seed >= 1000:
        r = SplitMix64(seed * 1000003 + 12345)
        n = 1 + r.below(2000)
    else:
        raise SystemExit(f"unknown seed {seed}")
    assert 1 <= n <= 10**6, n
    sys.stdout.write(f"{n}\n")


if __name__ == "__main__":
    main()
