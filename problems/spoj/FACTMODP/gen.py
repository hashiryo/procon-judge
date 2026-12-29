#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""spoj-FACTMODP の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= T <= 10^5、0 <= N <= 10^11、2 <= P <= 10^11 (素数)、各ファイルで √P の和は 320000 以下。
seed 0 は問題文の例。1 から 6 は、小さい P が多い形、P が最大で N が P / 2 の近くの形、P が 10^9 の形、2^30 の前後、N が P の前後、P が 10^7 の形。
seed 1000 以上は、愚直解が解ける小さい入力 (N <= 5 * 10^6。P は最大まで使う)。
"""

import random
import sys


def is_prime(n):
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
        if x in (1, n - 1):
            continue
        for _ in range(s - 1):
            x = x * x % n
            if x == n - 1:
                break
        else:
            return False
    return True


def prime_near(x):
    while not is_prime(x):
        x -= 1
    return x


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    out = []
    if seed >= 1000:
        for _ in range(rng.randint(1, 3)):
            p = prime_near(rng.choice([rng.randint(3, 100), rng.randint(10**5, 2 * 10**7), rng.randint(10**9, 2**30), rng.randint(2**30, 10**11)]))
            n = rng.choice([rng.randint(0, min(p - 1, 5 * 10**6)), rng.randint(max(0, p - 5 * 10**6), p - 1) if p < 10**7 else rng.randint(2 * 10**6, 5 * 10**6), p + rng.randint(0, 10)])
            out.append((n, p))
    elif seed == 0:
        out = [(1000, 9907), (1000000, 9999907), (10000000000, 99999999907)]
    elif seed == 1:
        primes = [p for p in range(2, 1000) if is_prime(p)]
        for _ in range(10000):
            p = rng.choice(primes)
            out.append((rng.randint(0, p), p))
    elif seed == 2:
        p = prime_near(10**11)
        out = [(p // 2, p)]
    elif seed == 3:
        for _ in range(10):
            p = prime_near(10**9 - rng.randint(0, 10**6))
            out.append((rng.randint(p // 4, p // 2), p))
    elif seed == 4:
        for p in (prime_near(2**30), prime_near(2**30 + 10**5), prime_near(2**30 + 2 * 10**6)):
            out += [(p // 2, p), (p - 3, p), (rng.randint(0, p - 1), p)]
    elif seed == 5:
        for p in (2, 3, 5, prime_near(10**6), prime_near(10**10)):
            out += [(n, p) for n in (0, 1, p - 2, p - 1, p, p + 1) if 0 <= n <= 10**11]
    else:
        for _ in range(100):
            p = prime_near(10**7 - rng.randint(0, 10**5))
            out.append((rng.randint(0, p), p))
    print(len(out))
    for n, p in out:
        print(n, p)


if __name__ == "__main__":
    main()
