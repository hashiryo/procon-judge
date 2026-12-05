#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""標準ヤング盤の個数 (フック長の公式) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 は小さい例 (検算用)、1 から 7 は cell の数が 10^6 前後の形。
seed 1000 以上は愚直解 (brute.hpp) と突き合わせる小さい形。

1 行目がブロックの数。ブロックは「k」と「行の長さ k 個 (広義単調減少)」の 2 行。
"""
import random
import sys


def random_partition(n, k, rng):
    cuts = sorted(rng.randrange(n + 1) for _ in range(k - 1))
    parts = [b - a for a, b in zip([0] + cuts, cuts + [n])]
    parts.sort(reverse=True)
    return parts


def blocks_of(seed, rng):
    if seed == 0:
        return [[], [1], [2], [1, 1], [3, 2, 1], [2, 2], [4, 3, 2, 1], [3, 3, 3], [1, 1, 1, 1, 1], [5], [6, 5, 4, 3, 2]]
    if seed == 1:
        return [[1000] * 1000]
    if seed == 2:
        return [list(range(3000, 0, -1))]
    if seed == 3:
        return [[2] * 500000]
    if seed == 4:
        return [[500000, 500000]]
    if seed == 5:
        return [random_partition(10**6, 1000, rng)]
    if seed == 6:
        return [random_partition(10000, rng.randrange(1, 301), rng) for _ in range(100)]
    if seed == 7:
        return [[10**6], [1] * 200000, [10**6 - 1, 1], [999999, 999999]]
    return [random_partition(rng.randrange(0, 21), rng.randrange(0, 8), rng) for _ in range(20)]


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1_000_003 + 246813579)
    blocks = blocks_of(seed, rng)
    out = [str(len(blocks))]
    for rows in blocks:
        out.append(str(len(rows)))
        out.append(" ".join(str(x) for x in rows))
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
