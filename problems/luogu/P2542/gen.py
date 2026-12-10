#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""luogu-P2542 (AHOI2005) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 3 は小さな手作りの形 (例に近いグラフ、多重辺、パスの木、閉路と枝)、4 から 6 は小さい乱択、
7 と 8 は中くらいの乱択、9 から 11 は制約の上限 (n = 29999、m = 99999、q = 40000)。
1000 以上は愚直解 (brute.hpp) が解ける小さい入力で、参照実装との突き合わせに使う。

削除は、全域木に含まれない辺だけから選ぶ。全域木は残るので、どの時点でもグラフは連結である
(問題の保証)。すべての種で、削除する辺はその時点に存在する。
"""
import random
import sys


def fmt(n, edges, ops):
    lines = [f"{n} {len(edges)}"]
    lines += [f"{u + 1} {v + 1}" for u, v in edges]
    lines += [f"{op} {u + 1} {v + 1}" for op, u, v in ops]
    lines.append("-1")
    return "\n".join(lines) + "\n"


def key(u, v):
    return (u, v) if u < v else (v, u)


def random_tree(n, rng):
    return [key(v, rng.randrange(v)) for v in range(1, n)]


def add_extras(n, tree, want, rng):
    seen = set(tree)
    extras = []
    guard = 0
    while len(extras) < want and guard < want * 50 + 1000:
        guard += 1
        u = rng.randrange(n)
        v = rng.randrange(n)
        if u == v:
            continue
        k = key(u, v)
        if k in seen:
            continue
        seen.add(k)
        extras.append(k)
    return extras


def interleave(deletes, queries, rng):
    """削除とクエリを 1 本の列に混ぜる。削除の順は deletes の順。"""
    ops = [(0, u, v) for u, v in deletes] + [(1, u, v) for u, v in queries]
    rng.shuffle(ops)
    return ops


def case(seed):
    rng = random.Random(seed * 1_000_003 + 20_051_217)
    if seed == 0:
        n = 4
        edges = [(0, 1), (1, 2), (2, 0), (2, 3), (3, 0)]
        ops = [(1, 0, 3), (0, 3, 0), (1, 0, 2), (1, 1, 3)]
        return fmt(n, edges, ops)
    if seed == 1:
        n = 2
        edges = [(0, 1), (0, 1)]
        ops = [(1, 0, 1), (0, 0, 1), (1, 0, 1)]
        return fmt(n, edges, ops)
    if seed == 2:
        n = 12
        tree = [(i, i + 1) for i in range(n - 1)]
        extras = [(0, 3), (2, 5), (4, 7), (6, 9), (8, 11), (1, 10)]
        queries = [(rng.randrange(n), rng.randrange(n)) for _ in range(20)]
        return fmt(n, tree + extras, interleave(extras, queries, rng))
    if seed == 3:
        n = 12
        base = [(i, i + 1) for i in range(5)] + [(0, 5), (5, 6), (6, 7), (7, 8), (8, 9), (9, 10), (10, 11)]
        extras = [(1, 4), (2, 3), (7, 10)]
        queries = [(rng.randrange(n), rng.randrange(n)) for _ in range(15)]
        return fmt(n, base + extras, interleave(extras, queries, rng))
    if seed in (4, 5, 6):
        n = 2 + rng.randrange(9)
        tree = random_tree(n, rng) if n > 1 else []
        extras = add_extras(n, tree, rng.randrange(0, 6), rng)
        q = 2 + rng.randrange(7)
        deletes = extras[: rng.randrange(len(extras) + 1)]
        queries = [(rng.randrange(n), rng.randrange(n)) for _ in range(q)]
        return fmt(n, tree + extras, interleave(deletes, queries, rng))
    if seed in (7, 8):
        n = 1000
        tree = random_tree(n, rng) if seed == 7 else [(i, i + 1) for i in range(n - 1)]
        extras = add_extras(n, tree, 1500, rng)
        deletes = rng.sample(extras, 800)
        queries = [(rng.randrange(n), rng.randrange(n)) for _ in range(400)]
        return fmt(n, tree + extras, interleave(deletes, queries, rng))
    if seed == 9:
        n = 29999
        tree = random_tree(n, rng)
        extras = add_extras(n, tree, 70001, rng)
        deletes = rng.sample(extras, 15000)
        queries = [(rng.randrange(n), rng.randrange(n)) for _ in range(25000)]
        return fmt(n, tree + extras, interleave(deletes, queries, rng))
    if seed == 10:
        n = 29999
        tree = [(i, i + 1) for i in range(n - 1)]
        extras = add_extras(n, tree, 10000, rng)
        queries = [(rng.randrange(n), rng.randrange(n)) for _ in range(30000)]
        return fmt(n, tree + extras, interleave(extras, queries, rng))
    if seed == 11:
        n = 29999
        tree = [(i, i + 1) for i in range(n - 1)] + [(0, n - 1)]
        extras = add_extras(n, tree, 20000, rng)
        queries = [(rng.randrange(n), rng.randrange(n)) for _ in range(20000)]
        return fmt(n, tree + extras, interleave(extras, queries, rng))
    raise SystemExit(f"seed {seed} は 0 から 11 か、1000 以上にしてください")


def small_case(seed):
    rng = random.Random(seed * 1_000_003 + 99)
    n = 2 + rng.randrange(7)
    tree = random_tree(n, rng)
    extras = add_extras(n, tree, rng.randrange(0, 5), rng)
    deletes = extras[: rng.randrange(len(extras) + 1)]
    queries = [(rng.randrange(n), rng.randrange(n)) for _ in range(1 + rng.randrange(5))]
    return fmt(n, tree + extras, interleave(deletes, queries, rng))


def main():
    seed = int(sys.argv[1])
    sys.stdout.write(small_case(seed) if seed >= 1000 else case(seed))


if __name__ == "__main__":
    main()
