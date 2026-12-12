#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P4718 (【模板】Pollard-Rho) の入力を作る。seed を 1 つ受け取り、その番号のケースを
stdout に出す。1 ケースは 1 行の T と T 行の n。

seed 0 は例 (2、13、134、8897、1234567654321、10^12)。
seed 1 は 1 に近い数 (2 から 40 と、その近くの素数・合成数)。
seed 2 は 2 の冪、3 の冪、5 の冪、10 の冪。
seed 3 は大きい素数の平方。
seed 4 は大きい半素数 (両方の因数が 10^9 の近く)。
seed 5 は Carmichael 数 (フェルマー判定をすり抜ける数)。
seed 6 は強い擬素数 (底 2 などの Miller-Rabin をすり抜ける数)。
seed 7 は 10^17 から 10^18 の乱択 350 個。
seed 8 は 5×10^8 から 10^9 の素数の積 (rho がいちばん時間を使う形) を 350 個。
seed 9 は 10^18 の近くの素数を 350 個 (素数判定だけが走る形)。
seed 10 は 2^k と 3^k に大きい素数を掛けた数。
seed 11 は小さい因数と 10^12 の近くの素数の積 (不釣り合いな半素数)。
seed 1000 以上は、試し割りの brute.hpp で解ける n <= 10^9 の 1 から 3 問。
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


def is_prime(n: int) -> bool:
    if n < 2:
        return False
    for p in (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37):
        if n % p == 0:
            return n == p
    d, s = n - 1, 0
    while d % 2 == 0:
        d //= 2
        s += 1
    for a in (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37):
        x = pow(a, d, n)
        if x == 1 or x == n - 1:
            continue
        for _ in range(s - 1):
            x = x * x % n
            if x == n - 1:
                break
        else:
            return False
    return True


def next_prime(n: int) -> int:
    if n <= 2:
        return 2
    if n % 2 == 0:
        n += 1
    while not is_prime(n):
        n += 2
    return n


def prev_prime(n: int) -> int:
    if n <= 2:
        return 2
    if n % 2 == 0:
        n -= 1
    while not is_prime(n):
        n -= 2
    return n


CARMICHAEL = [
    561, 1105, 1729, 2465, 2821, 6601, 8911, 10585, 15841, 29341, 41041, 46657,
    52633, 62745, 63973, 75361, 101101, 115921, 126217, 162401, 172081, 188461,
    252601, 278545, 294409, 314821, 334153, 340561, 399001, 410041, 449065,
    488881, 512461, 825265, 321197185, 5394826801, 232250619601, 9746347772161,
]
STRONG_PSEUDOPRIME = [
    2047, 3277, 4033, 4681, 8321, 15841, 29341, 42799, 49141, 52633, 65281,
    74665, 80581, 85489, 88357, 90751, 252601, 253241, 256999, 271951, 280601,
    314821, 357761, 390937, 458989, 476971, 486737,
    3215031751, 3825123056546413051,
]


def case(seed: int) -> list:
    r = SplitMix64(0x4718_5EED + seed)
    if seed == 0:  # 例
        return [2, 13, 134, 8897, 1234567654321, 10**12]
    if seed == 1:  # 1 に近い数
        ns = list(range(2, 41))
        ns += [49, 64, 81, 97, 121, 127, 128, 129, 131, 169, 243, 256, 257]
        return ns
    if seed == 2:  # 2 の冪、3 の冪、5 の冪、10 の冪
        ns = [2**k for k in range(1, 60)]
        ns += [3**k for k in range(1, 38)]
        ns += [5**k for k in range(1, 26)]
        ns += [10**k for k in range(1, 19)]
        return [n for n in ns if n <= 10**18]
    if seed == 3:  # 大きい素数の平方
        ns = []
        for p in (999999937, 999999893, 999999883, 999999797, 999999761, 999999757,
                  982451653, 961748941, 715827883, 500000003, 32416190071):
            if p * p <= 10**18:
                ns.append(p * p)
        return ns
    if seed == 4:  # 大きい半素数
        ps = [999999937, 999999893, 999999883, 999999797, 999999761, 999999757,
              999999739, 999999733, 999999731, 999999719]
        ns = []
        for i in range(len(ps)):
            for j in range(i + 1, len(ps)):
                if len(ns) < 30 and ps[i] * ps[j] <= 10**18:
                    ns.append(ps[i] * ps[j])
        return ns
    if seed == 5:  # Carmichael 数
        return [n for n in CARMICHAEL if n <= 10**18]
    if seed == 6:  # 強い擬素数
        return [n for n in STRONG_PSEUDOPRIME if n <= 10**18]
    if seed == 7:  # 10^17 から 10^18 の乱択
        return [r.range(10**17, 10**18) for _ in range(350)]
    if seed == 8:  # 5×10^8 から 10^9 の素数の積
        ps = []
        while len(ps) < 700:
            p = next_prime(r.range(5 * 10**8, 10**9 - 1000))
            if not ps or ps[-1] != p:
                ps.append(p)
        return [ps[2 * i] * ps[2 * i + 1] for i in range(350)]
    if seed == 9:  # 10^18 の近くの素数
        return [prev_prime(r.range(10**18 - 10**9, 10**18)) for _ in range(350)]
    if seed == 10:  # 2^k と 3^k に大きい素数を掛けた数
        ns = []
        for k in range(1, 41):
            p = next_prime((10**18 >> k) + r.range(0, 1000))
            if k <= 40 and p * (1 << k) <= 10**18:
                ns.append(p * (1 << k))
        for k in range(1, 26):
            t = 3**k
            p = next_prime(10**18 // t - 1000)
            if p * t <= 10**18:
                ns.append(p * t)
        return ns
    if seed == 11:  # 不釣り合いな半素数
        ns = []
        for _ in range(350):
            p = next_prime(r.range(10**3, 10**6))
            q = prev_prime(r.range(10**12, 10**18 // p))
            ns.append(p * q)
        return ns
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        t = r.range(1, 3)
        return [r.range(2, 10**9) for _ in range(t)]
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    ns = case(seed)
    out = [str(len(ns))]
    out.extend(str(n) for n in ns)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
