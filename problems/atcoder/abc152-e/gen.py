#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""ABC 152 E (Flatten) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 15 は本番のケース。1 <= N <= 10^4、1 <= A_i <= 10^6 で、1 行目に N、
2 行目に A_1 ... A_N を書く。
seed 0 は例 1 (3、2 3 4)。seed 1 は例 2 (5、12 を 5 個)。seed 2 は例 3 (1000000 999999 999998)。
seed 3 は N = 1、A = [1]。seed 4 は N = 1、A = [10^6]。seed 5 は N = 10^4 で全部 10^6。
seed 6 は N = 10^4 で全部 999983 (素数)。seed 7 は N = 10^4 で 90 万から 100 万の相異なる素数。
seed 8 は N = 10^4 で全部 2^19 = 524288。seed 9 は N = 10^4 の乱択。
seed 10 は N = 10^4 で全部 720720 (約数の多い数)。seed 11 は 999999 999998 999997。
seed 12 は 2 つの大きい素数 (999983 と 999979)。seed 13 は N = 10^4 で 1 から 10 の繰り返し。
seed 14 は 1 から 10 を 1 つずつ。seed 15 は N = 10^4 で 2^a 3^b 5^c の形の乱択。
seed 1000 以上は、lcm を 128 bit でそのまま作る愚直解 (brute.hpp) が解ける小さい入力
(1 <= N <= 6、1 <= A_i <= 100) で、1 と重複も混ぜる。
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


def is_prime(x: int) -> bool:
    if x < 2:
        return False
    d = 2
    while d * d <= x:
        if x % d == 0:
            return False
        d += 1
    return True


def primes_in(r: SplitMix64, lo: int, hi: int, k: int) -> list:
    out = []
    while len(out) < k:
        x = r.range(lo, hi)
        if is_prime(x):
            out.append(x)
    return out


def case(seed: int) -> list:
    r = SplitMix64(0x152E + seed)
    if seed == 0:  # 例 1
        return [2, 3, 4]
    if seed == 1:  # 例 2
        return [12] * 5
    if seed == 2:  # 例 3
        return [1000000, 999999, 999998]
    if seed == 3:  # 角 (N = 1、1)
        return [1]
    if seed == 4:  # 角 (N = 1、最大)
        return [1000000]
    if seed == 5:  # N 最大、全部同じ最大値
        return [1000000] * 10000
    if seed == 6:  # N 最大、全部大きい素数
        return [999983] * 10000
    if seed == 7:  # N 最大、90 万から 100 万の相異なる素数
        return primes_in(r, 900000, 1000000, 10000)
    if seed == 8:  # N 最大、2 の 19 乗
        return [2**19] * 10000
    if seed == 9:  # N 最大、乱択
        return [r.range(1, 1000000) for _ in range(10000)]
    if seed == 10:  # N 最大、約数の多い数
        return [720720] * 10000
    if seed == 11:  # 3 つの近い大きい数
        return [999999, 999998, 999997]
    if seed == 12:  # 2 つの大きい素数
        return [999983, 999979]
    if seed == 13:  # N 最大、1 から 10 の繰り返し
        return [i % 10 + 1 for i in range(10000)]
    if seed == 14:  # 1 から 10 を 1 つずつ
        return list(range(1, 11))
    if seed == 15:  # N 最大、2^a 3^b 5^c の形 (10^6 以下に切り詰める)
        out = []
        for _ in range(10000):
            v = 2 ** r.range(0, 19) * 3 ** r.range(0, 11) * 5 ** r.range(0, 7)
            while v > 1000000:
                v //= 2 if v % 2 == 0 else 3 if v % 3 == 0 else 5
            out.append(v)
        return out
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        n = r.range(1, 6)
        a = [r.range(1, 100) for _ in range(n)]
        if r.next() % 3 == 0:
            a[r.range(0, n - 1)] = 1
        if n >= 2 and r.next() % 4 == 0:
            i = r.range(0, n - 1)
            j = (i + r.range(1, n - 1)) % n
            a[i] = a[j]
        return a
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    a = case(seed)
    out = [str(len(a)), " ".join(map(str, a))]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
