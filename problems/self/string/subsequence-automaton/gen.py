#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""部分列オートマトンの入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 は小さい例 (検算用)、1 から 7 は n = 10^6 のブロックと中くらいのブロックの列。
seed 1000 以上は愚直解 (brute.hpp) と突き合わせる小さい入力。

1 行目がブロックの数。ブロックは「n q」「文字列」「q 個の (i, c)」の 3 行。
"""
import random
import sys

ALPHA = "abcdefghijklmnopqrstuvwxyz"


def random_string(n, sigma, rng):
    return "".join(ALPHA[rng.randrange(sigma)] for _ in range(n))


def cyclic_string(n):
    return "".join(ALPHA[i % 26] for i in range(n))


def run_string(n, rng):
    # 各文字が n / 26 文字ずつ続く形。次に出るまでの距離が長くなる。
    out = []
    for c in range(26):
        out.append(ALPHA[c] * (n // 26))
    s = "".join(out)
    while len(s) < n:
        s += ALPHA[rng.randrange(26)]
    return s


def queries_uniform(n, q, rng):
    return [(rng.randrange(n + 1), rng.randrange(26)) for _ in range(q)]


def blocks_of(seed, rng):
    big = 10**6
    if seed == 0:
        return [
            ("a", [(0, 0), (1, 0), (0, 1), (1, 25)]),
            ("ab", [(0, 0), (0, 1), (0, 2), (1, 0), (1, 1), (2, 0), (2, 1)]),
            ("banana", [(0, 0), (0, 1), (1, 1), (2, 0), (3, 2), (5, 0), (6, 0)]),
            (cyclic_string(40), [(i * 7 % 41, i % 26) for i in range(50)]),
            (random_string(30, 3, rng), queries_uniform(30, 40, rng)),
        ]
    if seed == 1:
        return [(random_string(big, 26, rng), queries_uniform(big, 500000, rng))]
    if seed == 2:
        return [(random_string(big, 2, rng), queries_uniform(big, 500000, rng))]
    if seed == 3:
        return [(cyclic_string(big), queries_uniform(big, 500000, rng))]
    if seed == 4:
        # 前の半分は 'a' だけ。'a' 以外の問いは遠くまで探すことになる。
        s = "a" * (big // 2) + random_string(big - big // 2, 26, rng)
        return [(s, [(rng.randrange(big // 2), rng.randrange(26)) for _ in range(30000)])]
    if seed == 5:
        out = []
        for _ in range(20):
            n = 50000
            sigma = rng.randrange(1, 27)
            out.append((random_string(n, sigma, rng), queries_uniform(n, 20000, rng)))
        return out
    if seed == 6:
        # 端: 長さ 1 と 2、i = n、文字列に出ない文字だけの問い。
        return [
            ("z", [(0, 0), (0, 25), (1, 25), (1, 0)]),
            ("az", [(0, 1), (1, 1), (2, 1), (0, 25)]),
            ("aa", [(0, 0), (1, 0), (2, 0), (1, 1)]),
            (random_string(10, 2, rng), [(10, 0), (10, 1), (9, 1), (9, 0), (5, 25)]),
        ]
    if seed == 7:
        s = run_string(big, rng)
        qs = queries_uniform(big, 100000, rng)
        return [(s, qs)]
    out = []
    for _ in range(rng.randrange(5, 15)):
        n = rng.randrange(1, 61)
        sigma = rng.randrange(1, 27)
        s = random_string(n, sigma, rng)
        out.append((s, queries_uniform(n, rng.randrange(1, 101), rng)))
    return out


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1_000_003 + 987654321)
    blocks = blocks_of(seed, rng)
    out = [str(len(blocks))]
    for s, qs in blocks:
        out.append(f"{len(s)} {len(qs)}")
        out.append(s)
        out.append(" ".join(f"{i} {c}" for i, c in qs))
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
