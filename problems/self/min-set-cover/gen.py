#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/min-set-cover の入力を作る。

1 行目に m R、続けて R 行、集合 i が覆う要素の数と要素の番号を出す。
要素は 0 から m - 1 の番号で、同じ集合の中に同じ要素は出さない。

seed 0 から 19 は本番のケース。
  0: 例 (要素 4 個、集合 5 個。答えは 2)
  1: 要素 0 個、集合 0 個 (答えは 0)
  2: 要素 0 個、空の集合 3 本 (答えは 0)
  3: 要素 1 個、集合 1 本 (答えは 1)
  4: 覆えない要素がある形 (要素 8 個のうち 1 つをどの集合も覆わない。答えは -1)
  5: 要素 6 個、集合 0 本 (答えは -1)
  6: 同じ集合の重複 (要素 10 個、同じ集合を何本ずつも入れた形)
  7: ほかの集合に含まれる集合が多い形 (要素 30 個、大きな集合 3 本とその部分集合 100 本)
  8: 1 つの集合でしか覆えない要素が多い形 (要素 40 個、20 本の対と、その部分集合 20 本)
  9: 小さい乱択 (要素 10 個、集合 20 本)
  10: 乱択 (要素 25 個、集合 50 本)
  11: 乱択 (要素 40 個、集合 80 本)
  12: 乱択 (要素 60 個、集合 120 本、集合の大きさ 3 から 6。分枝限定が苦手な種)
  13: 敷き詰め (8 x 8 の盤を 2 x 2 の正方形 49 本で覆う。答えは 16)
  14: 輪 (要素 44 個を辺 44 本で覆う。答えは 22)
  15: 木 (63 頂点の完全二分木の辺 62 本で頂点を覆う。答えは 42)
  16: 完全グラフ (12 頂点の全部の辺 66 本で頂点を覆う。答えは 6)
  17: 乱択 (要素 100 個、集合 150 本。12 本の集合で分けた要素 (大きさ 8 か 9) に、大きさ 4 から 10 の乱択の集合を混ぜた形)
  18: 乱択 (要素 65 個、集合 130 本、集合の大きさ 2 から 5。分枝限定が苦手な種)
  19: 制約いっぱい (要素 400 個、集合 2000 本。全要素を覆う 1 本と、大きさ 1 から 6 の乱択の集合 1999 本。ほかの集合はすべてその 1 本に含まれる。答えは 1)

seed 1000 以上は、愚直解 (集合の部分集合の全探索) と突き合わせる小さい乱択。
要素は 0 から 6 個、集合は 16 本以下で、空の集合、重複する集合、ほかの集合に含まれる集合、
覆えない要素がある形を混ぜる。
"""
import random
import sys


def random_sets(rng, m, r, lo, hi):
    rows = []
    for _ in range(r):
        k = min(rng.randint(lo, hi), m)
        rows.append(sorted(rng.sample(range(m), k)))
    return rows


def planted(rng, m, r, pc, lo, hi):
    """要素を pc 本の集合に分け、その pc 本と乱択の集合 (大きさ lo から hi) を混ぜた入力。"""
    rows = []
    for i in range(pc):
        rows.append(list(range(i, m, pc)))
    for _ in range(r - pc):
        k = min(rng.randint(lo, hi), m)
        rows.append(sorted(rng.sample(range(m), k)))
    rng.shuffle(rows)
    return rows


def grid_tiles(side, tile):
    rows = []
    for r in range(side - tile + 1):
        for c in range(side - tile + 1):
            rows.append(sorted((r + dr) * side + c + dc for dr in range(tile) for dc in range(tile)))
    return side * side, rows


def cycle_edges(n):
    return n, [sorted([i, (i + 1) % n]) for i in range(n)]


def complete_binary_tree_edges(n):
    rows = []
    for v in range(n):
        for ch in (2 * v + 1, 2 * v + 2):
            if ch < n:
                rows.append(sorted([v, ch]))
    return n, rows


def complete_graph_edges(n):
    rows = []
    for i in range(n):
        for j in range(i + 1, n):
            rows.append([i, j])
    return n, rows


def make(seed):
    if seed == 0:
        return 4, [[0, 1], [1, 2], [2, 3], [0, 3], [0, 1, 2]]
    if seed == 1:
        return 0, []
    if seed == 2:
        return 0, [[], [], []]
    if seed == 3:
        return 1, [[0]]
    if seed == 4:
        return 8, [[0, 1, 2], [2, 3, 4], [4, 5, 6], [0, 3, 5], [1, 4, 6], [0, 1], [3, 4], [5, 6], [], [0, 1, 2]]
    if seed == 5:
        return 6, []
    if seed == 6:
        rows = []
        for _ in range(3):
            rows += [[0, 1, 2], [3, 4], [5, 6, 7], [8, 9], [0, 3, 5], [2, 4, 6]]
        return 10, rows
    if seed == 7:
        rng = random.Random(7)
        rows = [list(range(0, 10)), list(range(10, 20)), list(range(20, 30))]
        for _ in range(100):
            b = rng.randrange(3)
            block = list(range(10 * b, 10 * b + 10))
            k = rng.randint(1, 9)
            rows.append(sorted(rng.sample(block, k)))
        return 30, rows
    if seed == 8:
        rng = random.Random(8)
        rows = [[i, i + 20] for i in range(20)]
        for _ in range(20):
            i = rng.randrange(20)
            if rng.random() < 0.5:
                rows.append([i])
            elif rng.random() < 0.5:
                rows.append([i + 20])
            else:
                rows.append([i, i + 20])
        return 40, rows
    if seed == 9:
        return 10, random_sets(random.Random(9), 10, 20, 1, 4)
    if seed == 10:
        return 25, random_sets(random.Random(10), 25, 50, 2, 5)
    if seed == 11:
        return 40, random_sets(random.Random(11), 40, 80, 2, 5)
    if seed == 12:
        return 60, random_sets(random.Random(1), 60, 120, 3, 6)
    if seed == 13:
        return grid_tiles(8, 2)
    if seed == 14:
        return cycle_edges(44)
    if seed == 15:
        return complete_binary_tree_edges(63)
    if seed == 16:
        return complete_graph_edges(12)
    if seed == 17:
        return 100, planted(random.Random(2), 100, 150, 12, 4, 10)
    if seed == 18:
        return 65, random_sets(random.Random(1), 65, 130, 2, 5)
    if seed == 19:
        rng = random.Random(19)
        rows = [list(range(400))]
        for _ in range(1999):
            k = rng.randint(1, 6)
            rows.append(sorted(rng.sample(range(400), k)))
        rng.shuffle(rows)
        return 400, rows
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    m = rng.randint(0, 6)
    r = rng.randint(0, 14) if rng.random() < 0.85 else 16
    rows = []
    for _ in range(r):
        x = rng.random()
        if m == 0:
            rows.append([])
        elif x < 0.1:
            rows.append([])
        elif x < 0.2 and rows:
            rows.append(list(rows[rng.randrange(len(rows))]))
        elif x < 0.3 and rows:
            src = rows[rng.randrange(len(rows))]
            rows.append(sorted(c for c in src if rng.random() < 0.5))
        else:
            k = rng.randint(1, m)
            rows.append(sorted(rng.sample(range(m), k)))
    if m > 0 and rng.random() < 0.12:
        e = rng.randrange(m)
        rows = [[c for c in row if c != e] for row in rows]
    return m, rows


def main() -> None:
    seed = int(sys.argv[1])
    m, rows = make(seed)
    out = [f"{m} {len(rows)}"]
    for row in rows:
        out.append(" ".join([str(len(row))] + [str(e) for e in row]))
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
