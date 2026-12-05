#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""辺を足して連結になる最初の時刻の入力を作る。seed 0..9 が本番、1000 以上は愚直解で突き合わせる小さい入力。"""
import random
import sys


def gen_random(rng, n, m, q):
    edges = [(rng.randrange(n), rng.randrange(n)) for _ in range(m)]
    qs = [(rng.randrange(n), rng.randrange(n)) for _ in range(q)]
    return n, edges, qs


def case(seed):
    rng = random.Random(seed)
    if seed == 0:
        return 4, [(0, 1), (2, 3), (1, 2), (0, 3)], [(0, 1), (0, 3), (1, 3), (2, 2)]
    if seed == 1:
        return 1, [], [(0, 0)]
    if seed == 2:
        return 6, [(0, 1), (1, 2)], [(0, 2), (0, 5), (3, 4), (2, 2)]
    if seed == 3:
        return gen_random(rng, 100, 100, 100)
    if seed == 4:
        return gen_random(rng, 200000, 200000, 200000)
    if seed == 5:
        # 道の辺をばらばらの順に足す。両端の連結は遅い。
        n = 200000
        edges = [(i, i + 1) for i in range(n - 1)] + [(n - 1, n - 1)]
        rng.shuffle(edges)
        return n, edges, [(rng.randrange(n), rng.randrange(n)) for _ in range(200000)]
    if seed == 6:
        # 自己ループと重複だらけ。
        edges = [(0, 0) if i % 3 == 0 else (0, 1) for i in range(200000)]
        return 1000, edges, [(rng.randrange(1000), rng.randrange(1000)) for _ in range(200000)]
    if seed == 7:
        # 星。
        n = 100000
        edges = [(0, i) for i in range(1, n)]
        rng.shuffle(edges)
        return n, edges, [(rng.randrange(n), rng.randrange(n)) for _ in range(100000)]
    if seed == 8:
        # 2 つの成分が最後まで混ざらない。成分をまたぐ問いは -1。
        half = 100000
        n = 2 * half
        edges = [(rng.randrange(half), rng.randrange(half)) for _ in range(100000)]
        edges += [(half + rng.randrange(half), half + rng.randrange(half)) for _ in range(100000)]
        qs = [(rng.randrange(half), half + rng.randrange(half)) for _ in range(100000)]
        return n, edges, qs
    if seed == 9:
        # 道をばらばらの順に足し、問いは全部両端。
        n = 200000
        edges = [(i, i + 1) for i in range(n - 1)]
        rng.shuffle(edges)
        return n, edges, [(0, n - 1)] * 200000
    # 1000 以上は愚直解が解ける小さい入力。
    n = rng.randrange(1, 51)
    m = rng.randrange(0, 61)
    q = rng.randrange(1, 61)
    return gen_random(rng, n, m, q)


def main():
    n, edges, qs = case(int(sys.argv[1]))
    out = [f"{n} {len(edges)} {len(qs)}"]
    out += [f"{u} {v}" for u, v in edges]
    out += [f"{u} {v}" for u, v in qs]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
