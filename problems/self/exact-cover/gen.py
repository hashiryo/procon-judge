#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/exact-cover の入力を作る。

1 行目に primary secondary R、続けて R 行、行 i が覆う列の数と列の番号を出す。
列は [0, primary) が主の列 (ちょうど 1 回覆う)、[primary, primary + secondary) が従の列 (高々 1 回覆う)。

seed 0 から 19 は本番のケース。
  0: 例 (主 3 列、従 1 列、4 行。被覆は 1 つ)
  1: 主 0 列、従 0 列、行 0 本 (空の被覆が 1 つ)
  2: 主 0 列、従 4 列、空の行と従の列だけを覆う行 (空の被覆が 1 つ)
  3: 主 5 列、行 0 本 (被覆は 0)
  4: 主 2 列、従 2 列、空の行と従の列だけを覆う行を含む小さい形
  5: 主 1 列、同じ行 4 本 (4 つの被覆)
  6: 主 1 列、従 3 列、従の列だけを覆う行を含む形
  7 から 9: 小さい乱択 (主 6 列と従 3 列、主 10 列と従 5 列、主 12 列)。重複行と空の行を混ぜる
  10: 数独 (解が 1 つ)
  11: 数独 (解が 6 つ)
  12: ペントミノ 12 枚で 3 x 20 を敷き詰める (主 60 マス + 12 枚、被覆は 8 つ)
  13: N クイーン N = 10 (主 20 列、従 38 列、被覆は 724 つ)
  14: N クイーン N = 12 (主 24 列、従 46 列、被覆は 14200 つ)
  15: 8 x 8 の対角の角を 2 つ取った盤を 1 x 2 のドミノで覆う (被覆は 0。置き方は 108 通りで、
      探索が大きくなる遅い形)
  16: 矛盾する数独 (同じ行に同じ数字が 2 つ与えられた。被覆は 0)
  17: 同じ行の重なり (同じ行を何本も入れ、他の行と重なる行も混ぜる。被覆は 27)
  18: 制約いっぱい (主 400 列、従 100 列、行 2000 本。4 列ずつの 100 組を覆う行 100 本に、
      従の列 0 を共有する邪魔な行 1900 本を足したもの。被覆は 1)
  19: 乱択の 3 つ組 (主 25 列、行 146 本。被覆は 0 で、探索が大きくなる遅い形)

seed 1000 以上は、愚直解 (行の部分集合の全探索) と突き合わせる小さい乱択。
行は 18 本以下で、主 0 から 4 列、従 0 から 2 列。空の行、重複行、従の列だけを覆う行を混ぜる。
"""
import random
import sys

# 12 枚のペントミノ (自由な向き。5 マスずつの座標)。
PENTOMINOES = {
    "F": [(0, 1), (0, 2), (1, 0), (1, 1), (2, 1)],
    "I": [(0, 0), (1, 0), (2, 0), (3, 0), (4, 0)],
    "L": [(0, 0), (1, 0), (2, 0), (3, 0), (3, 1)],
    "P": [(0, 0), (0, 1), (1, 0), (1, 1), (2, 0)],
    "N": [(0, 0), (1, 0), (2, 0), (2, 1), (3, 1)],
    "T": [(0, 0), (0, 1), (0, 2), (1, 1), (2, 1)],
    "U": [(0, 0), (0, 2), (1, 0), (1, 1), (1, 2)],
    "V": [(0, 0), (1, 0), (2, 0), (2, 1), (2, 2)],
    "W": [(0, 0), (1, 0), (1, 1), (2, 1), (2, 2)],
    "X": [(0, 1), (1, 0), (1, 1), (1, 2), (2, 1)],
    "Y": [(0, 1), (1, 0), (1, 1), (2, 1), (3, 1)],
    "Z": [(0, 0), (0, 1), (1, 1), (2, 1), (2, 2)],
}

SUDOKU_UNIQUE = "000000010400000000020000000000050407008000300001090000300400200050100000000806000"
# SUDOKU_UNIQUE の別の盤から与える数字を 4 つ (56、58、60、62 番のマス) 消したもの。解は 6 つ。
SUDOKU_SIX = "530070000600195000098000060800060003400803001700020006060000080000419005000080079"


def norm(cells):
    mr = min(r for r, c in cells)
    mc = min(c for r, c in cells)
    return tuple(sorted((r - mr, c - mc) for r, c in cells))


def orientations(cells):
    out = set()
    for flip in (False, True):
        pts = [(r, -c if flip else c) for r, c in cells]
        for _ in range(4):
            out.add(norm(pts))
            pts = [(c, -r) for r, c in pts]
    return sorted(out)


def pentomino(h, w):
    cells = [(r, c) for r in range(h) for c in range(w)]
    idx = {p: i for i, p in enumerate(cells)}
    rows = []
    for pi, name in enumerate(sorted(PENTOMINOES)):
        for ori in orientations(PENTOMINOES[name]):
            mh = max(r for r, c in ori)
            mw = max(c for r, c in ori)
            for dr in range(h - mh):
                for dc in range(w - mw):
                    row = [idx[(dr + r, dc + c)] for r, c in ori] + [len(cells) + pi]
                    rows.append(sorted(row))
    return len(cells) + len(PENTOMINOES), 0, rows


def queens(n):
    """主の列 = 行 n 列 + 列 n 列、従の列 = 2 つの斜め (各 2n - 1 列)。"""
    rows = []
    prim = 2 * n
    sec = 2 * (2 * n - 1)
    for i in range(n):
        for j in range(n):
            rows.append([i, n + j, prim + (i - j + n - 1), prim + (2 * n - 1) + (i + j)])
    return prim, sec, rows


def sudoku(puzzle):
    givens = {}
    for i, ch in enumerate(puzzle):
        if ch not in ".0":
            givens[(i // 9, i % 9)] = int(ch)
    rows = []
    for r in range(9):
        for c in range(9):
            for d in range(1, 10):
                if (r, c) in givens and givens[(r, c)] != d:
                    continue
                b = (r // 3) * 3 + c // 3
                rows.append([
                    r * 9 + c,
                    81 + r * 9 + (d - 1),
                    162 + c * 9 + (d - 1),
                    243 + b * 9 + (d - 1),
                ])
    return 324, 0, rows


def domino_no_cover(h, w, holes):
    cells = [(r, c) for r in range(h) for c in range(w) if (r, c) not in holes]
    idx = {p: i for i, p in enumerate(cells)}
    rows = []
    for r, c in cells:
        for dr, dc in ((0, 1), (1, 0)):
            q = (r + dr, c + dc)
            if q in idx:
                rows.append(sorted([idx[(r, c)], idx[q]]))
    return len(cells), 0, rows


def duplicates():
    rows = []
    for _ in range(3):
        rows.append([0, 1, 2])
    for _ in range(3):
        rows.append([3, 4, 5])
    for _ in range(2):
        rows.append([6, 7])
    rows.append([6, 7, 9])  # 主の列 6, 7 を覆う別の行 (番号が違うので別の被覆になる)
    rows.append([0, 1, 2, 4])  # 前の行と重なる行
    rows.append([4, 5, 6])  # 前の行と重なる行
    rows.append([2, 8])  # 主の列 2 と従の列 8 (0,1 が残って被覆にならない)
    return 8, 2, rows


def planted_max():
    rng = random.Random(20261218)
    prim, sec = 400, 100
    rows = []
    # 4 列ずつの 100 組。行 i は組 i の 4 列と従の列 i + 1 を覆う (最後の行は従の列を覆わない)。
    for i in range(100):
        row = [4 * i, 4 * i + 1, 4 * i + 2, 4 * i + 3]
        if i + 1 < sec:
            row.append(prim + i + 1)
        rows.append(row)
    # 邪魔な行 1900 本は従の列 0 を共有するので、多くても 1 本しか選べない。
    # どれを選んでも、触った組の残りの主の列を覆う行が無くなり、被覆にならない。
    for _ in range(1900):
        k = rng.randint(2, 4)
        cols = sorted(rng.sample(range(prim), k))
        rows.append(cols + [prim])
    rng.shuffle(rows)
    return prim, sec, rows


def random_instance(rng, prim, sec, r, lo, hi, dup=0.0, empty=0.0, sec_only=0.0):
    rows = []
    for i in range(r):
        x = rng.random()
        if x < empty:
            rows.append([])
            continue
        if x < empty + dup and rows:
            rows.append(list(rows[rng.randrange(len(rows))]))
            continue
        k = rng.randint(lo, hi)
        cols = sorted(rng.sample(range(prim + sec), min(k, prim + sec)))
        if sec and rng.random() < sec_only:
            cols = [c for c in cols if c >= prim] or [prim + rng.randrange(sec)]
        rows.append(cols)
    return prim, sec, rows


def no_cover_random():
    rng = random.Random(20261219)
    prim, rows = 25, []
    for _ in range(146):
        rows.append(sorted(rng.sample(range(prim), 3)))
    return prim, 0, rows


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    prim = rng.randint(0, 4)
    sec = rng.randint(0, 2)
    cols = prim + sec
    if rng.random() < 0.1:
        r = rng.randint(10, 18)
    else:
        r = rng.randint(0, 9)
    p = rng.uniform(0.2, 0.7)
    rows = []
    for i in range(r):
        x = rng.random()
        if x < 0.12:
            rows.append([])
            continue
        if x < 0.22 and rows:
            rows.append(list(rows[rng.randrange(len(rows))]))
            continue
        if x < 0.32 and sec > 0:
            rows.append([prim + rng.randrange(sec)])
            continue
        cols_pick = sorted(c for c in range(cols) if rng.random() < p)
        if prim and not any(c < prim for c in cols_pick) and rng.random() < 0.7:
            cols_pick = sorted(set(cols_pick + [rng.randrange(prim)]))
        rows.append(cols_pick)
    return prim, sec, rows


def make(seed):
    if seed == 0:
        return 3, 1, [[0, 1], [1, 2], [0, 2, 3], [2, 3]]
    if seed == 1:
        return 0, 0, []
    if seed == 2:
        return 0, 4, [[], [0], [1, 2], [], [3]]
    if seed == 3:
        return 5, 0, []
    if seed == 4:
        return 2, 2, [[], [0], [3], [0, 1, 2], [0, 1, 2], [0], [1, 2]]
    if seed == 5:
        return 1, 0, [[0], [0], [0], [0]]
    if seed == 6:
        return 1, 3, [[0, 1], [2], [2, 3], [0, 2]]
    if seed == 7:
        return random_instance(random.Random(7), 6, 3, 25, 1, 4, dup=0.1, empty=0.08, sec_only=0.1)
    if seed == 8:
        return random_instance(random.Random(8), 10, 5, 50, 2, 4, dup=0.06, empty=0.04, sec_only=0.08)
    if seed == 9:
        return random_instance(random.Random(9), 12, 0, 60, 3, 3)
    if seed == 10:
        return sudoku(SUDOKU_UNIQUE)
    if seed == 11:
        return sudoku(SUDOKU_SIX)
    if seed == 12:
        return pentomino(3, 20)
    if seed == 13:
        return queens(10)
    if seed == 14:
        return queens(12)
    if seed == 15:
        return domino_no_cover(8, 8, {(0, 0), (7, 7)})
    if seed == 16:
        # 同じ行 (行 0) の 2 マスに 5 が与えられた数独。解は 0。
        bad = "55" + SUDOKU_UNIQUE[2:]
        return sudoku(bad)
    if seed == 17:
        return duplicates()
    if seed == 18:
        return planted_max()
    if seed == 19:
        return no_cover_random()
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    prim, sec, rows = make(seed)
    out = [f"{prim} {sec} {len(rows)}"]
    for row in rows:
        out.append(" ".join([str(len(row))] + [str(c) for c in row]))
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
