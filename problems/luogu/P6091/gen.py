#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P6091 (【模板】原根) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に
出す。1 ケースは 1 行の T と T 行の (n, d)。n は 2 から 10^6 までで、原始根の個数 c と
出力する整数の合計が 10^5 を超えないことを gen.py の中で確かめる。

seed 0 は例。seed 1 は原始根の無い n (2^k と、2 つ以上の奇素数の積)。
seed 2 は小さい素数。seed 3 は p^k、seed 4 は 2p^k。
seed 5 は原始根が多い n (65537 など)。seed 6 は n と d の乱択 10 組。
seed 7 は中くらいの個数の原始根を持つ素数。seed 8 は 10^6 の近くの n。
seed 9 は d が c より大きい組 (2 行目が空になる)。seed 10 は形の違う n を 10 組。
seed 11 は原始根が 10^4 個以上ある n。
seed 1000 以上は、1 から n - 1 まで全部試す brute.hpp で解ける n <= 2000 の 1 から 3 組。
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


def factor(n: int) -> list:
    f = []
    for d in range(2, int(n**0.5) + 1):
        if n % d:
            continue
        e = 0
        while n % d == 0:
            n //= d
            e += 1
        f.append((d, e))
    if n > 1:
        f.append((n, 1))
    return f


def phi(n: int) -> int:
    if n == 1:
        return 1
    r = 1
    for p, e in factor(n):
        r *= p - 1
        r *= p ** (e - 1)
    return r


def roots_count(n: int) -> int:
    """n が原始根を持つならその個数、持たなければ 0。"""
    if n == 2 or n == 4:
        return 1
    f = factor(n)
    if len(f) == 1 and f[0][0] != 2:
        pk, p = n, f[0][0]
    elif len(f) == 2 and f[0] == (2, 1):
        pk, p = n // 2, f[1][0]
    else:
        return 0
    phi_n = pk // p * (p - 1)
    return phi(phi_n) if phi_n > 1 else 1


def check(qs: list) -> list:
    assert 1 <= len(qs) <= 10
    total = 0
    for n, d in qs:
        assert 2 <= n <= 10**6 and 1 <= d <= 200
        c = roots_count(n)
        total += 1 + c // d
    assert total <= 10**5, f"出力 {total} 個は上限を超えます"
    return qs


def case(seed: int) -> list:
    r = SplitMix64(0x6091_5EED + seed)
    if seed == 0:  # 例
        return [(2, 1), (4, 1), (25, 2), (36, 1), (9, 6), (18, 1)]
    if seed == 1:  # 原始根の無い n
        ns = [2**k for k in range(3, 20)]
        ns += [12, 24, 36, 40, 48, 60, 72, 75, 100, 144, 200, 288, 360, 720, 1000,
               4096, 10000, 100000, 720720, 999999, 10**6]
        return check([(n, 1 + r.next() % 200) for n in ns[:10]])
    if seed == 2:  # 小さい素数
        ps = [p for p in range(3, 100) if is_prime(p)]
        return check([(p, 1) for p in ps[:10]])
    if seed == 3:  # p^k
        qs = []
        for p, kmax in ((3, 12), (5, 8), (7, 7), (11, 5), (13, 5), (17, 3), (19, 3), (23, 3), (997, 2), (991, 2), (983, 2)):
            for k in range(1, kmax + 1):
                if p**k <= 10**6:
                    qs.append((p**k, 1 + r.next() % 200))
        return check(qs[:10])
    if seed == 4:  # 2p^k
        qs = []
        for p, kmax in ((3, 11), (5, 7), (7, 6), (11, 5), (13, 4), (17, 3), (491, 2), (997, 1), (991, 1)):
            for k in range(1, kmax + 1):
                if 2 * p**k <= 10**6:
                    qs.append((2 * p**k, 1 + r.next() % 200))
        return check(qs[:10])
    if seed == 5:  # 原始根が多い n
        return check([(65537, 1), (65537, 200), (2, 200), (4, 100), (9, 4), (3, 1)])
    if seed == 6:  # n と d の乱択。c が 10^5 を超える n は制約に反するので引き直す。
        qs = []
        while len(qs) < 10:
            n = r.range(2, 10**6)
            if roots_count(n) <= 10**5:
                qs.append((n, r.range(1, 200)))
        return check(qs)
    if seed == 7:  # 中くらいの個数の原始根を持つ素数と 2p^k
        qs = []
        n = 1000
        while len(qs) < 10:
            p = next_prime(n)
            n = p + 2
            c = roots_count(p)
            if 1000 <= c <= 30000:
                qs.append((p, (1, 7, 200)[r.next() % 3]))
        return check(qs)
    if seed == 8:  # 10^6 の近くの n
        return check([(10**6, 1), (999999, 200), (524288, 1), (482162, 64), (156250, 16),
                      (1994, 2), (117649, 4), (14641, 4), (31250, 8), (33614, 2)])
    if seed == 9:  # d が c より大きい
        return check([(3, 200), (9, 200), (6, 200), (25, 200), (65537, 200), (2, 1),
                      (18, 200), (54, 200), (2 * 3**10, 200), (4, 200)])
    if seed == 10:  # 形の違う n を 10 組
        return check([(8, 1), (25, 1), (36, 2), (65537, 3), (2, 200), (4, 1),
                      (999999, 1), (531441, 4), (156250, 2), (117649, 2)])
    if seed == 11:  # 原始根が 10^4 個以上ある n
        qs = []
        for n, d in ((65537, 1), (3**11, 4), (2 * 3**10, 64), (65537, 64)):
            c = roots_count(n)
            if 10**4 <= c <= 10**5:
                qs.append((n, d))
        return check(qs)
    if seed >= 1000:  # 愚直解と突き合わせる小さい入力
        qs = []
        for _ in range(r.range(1, 3)):
            qs.append((r.range(2, 2000), r.range(1, 200)))
        return check(qs)
    raise SystemExit(f"seed {seed} は使いません")


def main() -> None:
    seed = int(sys.argv[1])
    qs = case(seed)
    out = [str(len(qs))]
    out.extend(f"{n} {d}" for n, d in qs)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
