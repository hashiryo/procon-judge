#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P2257 (YY的GCD) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 9 は本番のケース。
seed 0 は例 (10 10、100 100)。seed 1 は端 (1 1、1 と 10^7、2 と 10^7、10^7 と 1、2 2)。
seed 2 は T = 10^4 で全部 (10^7, 10^7)。seed 3 は T = 10^4 で全部乱択。
seed 4 は T = 10^4 で 10^6 から 10^7 の乱択。seed 5 は T = 10^4 で 1000 以下の小さい値。
seed 6 は T = 10^4 で N = M の乱択。seed 7 は M = 10^7 に固定。seed 8 は N = 10^7 に固定。
seed 9 は T = 10^4 で全部 (9999991, 9999991) (遅くなりやすい形)。
seed 1000 以上は、愚直な gcd の 2 重ループ (brute.hpp) で解ける N, M <= 60 の入力。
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


def case(seed: int) -> list:
    r = SplitMix64(0x2257_5EED + seed)
    if seed == 0:  # 例
        return [(10, 10), (100, 100)]
    if seed == 1:  # 端
        return [(1, 1), (1, 10**7), (2, 10**7), (10**7, 1), (2, 2)]
    if seed == 2:  # T = 10^4、全部最大
        return [(10**7, 10**7)] * 10**4
    if seed == 3:  # T = 10^4、全部乱択
        return [(r.range(1, 10**7), r.range(1, 10**7)) for _ in range(10**4)]
    if seed == 4:  # T = 10^4、大きい値の乱択
        return [(r.range(10**6, 10**7), r.range(10**6, 10**7)) for _ in range(10**4)]
    if seed == 5:  # T = 10^4、小さい値
        return [(r.range(1, 1000), r.range(1, 1000)) for _ in range(10**4)]
    if seed == 6:  # T = 10^4、N = M
        qs = []
        for _ in range(10**4):
            n = r.range(1, 10**7)
            qs.append((n, n))
        return qs
    if seed == 7:  # M = 10^7 に固定
        return [(r.range(1, 10**7), 10**7) for _ in range(10**4)]
    if seed == 8:  # N = 10^7 に固定
        return [(10**7, r.range(1, 10**7)) for _ in range(10**4)]
    if seed == 9:  # 全部 9999991
        return [(9999991, 9999991)] * 10**4
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 3)
        return [(r.range(1, 60), r.range(1, 60)) for _ in range(t)]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    qs = case(seed)
    out = [str(len(qs))]
    out.extend(f"{n} {m}" for n, m in qs)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
