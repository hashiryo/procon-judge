#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""Prüfer 列の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 は小さい例 (検算用)、1 から 7 は n = 10^6 の形と中くらいのブロックの列。
seed 1000 以上は愚直解 (brute.hpp) と突き合わせる小さい入力で、形と大きさを乱択する。

1 行目がブロックの数。ブロックは "e n" (符号化。続けて n-1 組の辺) か "d n" (復号。続けて n-2 個の値)。
"""
import random
import sys


def tree_path(n):
    return [(v, v + 1) for v in range(n - 1)]


def tree_star(n, c=0):
    return [(c, v) for v in range(n) if v != c]


def tree_binary(n):
    return [((v - 1) // 2, v) for v in range(1, n)]


def tree_caterpillar(n):
    spine = max(1, n // 2)
    e = [(v, v + 1) for v in range(spine - 1)]
    e += [((v - spine) % spine, v) for v in range(spine, n)]
    return e


def tree_random(n, rng, shuffle_labels=True):
    par = [rng.randrange(v) for v in range(1, n)]
    e = [(par[v - 1], v) for v in range(1, n)]
    if shuffle_labels:
        lab = list(range(n))
        rng.shuffle(lab)
        e = [(lab[a], lab[b]) for a, b in e]
    e = [(b, a) if rng.randrange(2) else (a, b) for a, b in e]
    rng.shuffle(e)
    return e


def code_random(n, rng):
    return [rng.randrange(n) for _ in range(n - 2)]


def code_star(n, c=0):
    return [c] * (n - 2)


def code_path(n):
    return list(range(n - 2, 0, -1))


def code_zigzag(n, rng):
    return [rng.choice((0, n - 1, rng.randrange(n))) for _ in range(n - 2)]


def medium_blocks(rng):
    n = 100000
    blocks = [
        ("e", n, tree_path(n)),
        ("e", n, tree_star(n, n - 1)),
        ("e", n, tree_random(n, rng)),
        ("e", n, tree_binary(n)),
        ("e", n, tree_caterpillar(n)),
        ("d", n, code_random(n, rng)),
        ("d", n, code_path(n)),
        ("d", n, code_star(n)),
        ("d", n, code_zigzag(n, rng)),
        ("e", n, tree_random(n, rng)),
    ]
    return blocks


def small_blocks(rng):
    blocks = []
    for _ in range(rng.randrange(20, 60)):
        n = rng.randrange(1, 31)
        if n <= 2 or rng.randrange(2) == 0:
            kind = rng.randrange(6)
            if n == 1:
                e = []
            elif kind == 0:
                e = tree_path(n)
            elif kind == 1:
                e = tree_star(n, rng.randrange(n))
            elif kind == 2:
                e = tree_binary(n)
            elif kind == 3:
                e = tree_caterpillar(n)
            else:
                e = tree_random(n, rng)
            blocks.append(("e", n, e))
        else:
            kind = rng.randrange(4)
            if kind == 0:
                c = code_random(n, rng)
            elif kind == 1:
                c = code_star(n, rng.randrange(n))
            elif kind == 2:
                c = code_path(n)
            else:
                c = code_zigzag(n, rng)
            blocks.append(("d", n, c))
    return blocks


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1_000_003 + 12345)
    big = 10**6
    if seed == 0:
        blocks = [
            ("e", 1, []),
            ("e", 2, [(0, 1)]),
            ("e", 3, tree_path(3)),
            ("e", 4, tree_star(4, 0)),
            ("e", 5, tree_caterpillar(5)),
            ("e", 6, [(5, 3), (3, 1), (1, 0), (0, 2), (2, 4)]),
            ("d", 2, []),
            ("d", 3, [0]),
            ("d", 4, [0, 0]),
            ("d", 5, [1, 1, 1]),
            ("d", 6, [2, 3, 0, 4]),
            ("d", 7, [0, 0, 0, 0, 0]),
        ]
    elif seed == 1:
        blocks = [("e", big, tree_path(big))]
    elif seed == 2:
        blocks = [("e", big, tree_star(big, 0))]
    elif seed == 3:
        blocks = [("e", big, tree_random(big, rng))]
    elif seed == 4:
        blocks = [("e", big, tree_binary(big))]
    elif seed == 5:
        blocks = [("d", big, code_random(big, rng))]
    elif seed == 6:
        blocks = [("d", big, code_star(big, 0))]
    elif seed == 7:
        blocks = medium_blocks(rng)
    else:
        blocks = small_blocks(rng)

    out = [str(len(blocks))]
    for kind, n, data in blocks:
        out.append(f"{kind} {n}")
        out.append(" ".join(str(x) for pair in data for x in (pair if kind == "e" else (pair,))))
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
