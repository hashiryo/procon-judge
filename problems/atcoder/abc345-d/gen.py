#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""ABC 345 D (Tiling) の入力を作る。

N H W と、続けて N 行にタイルの大きさ A_i B_i を出す。

seed 0 から 19 は本番のケース。
  0 から 3: 問題文の入力例 1 から 4 (Yes、No、No、No)。
  4 から 13: 角のケース (1 x 1 の盤、はみ出すタイル、回転で合う 10 x 1、10 x 10 の 1 枚、
      1 x 10 に 1 x 1 を 7 枚、3 x 3 に 2 x 2 を 2 枚と 1 x 1、4 x 4 に 4 x 4 と使わない 1 x 1、
      2 x 2 を 1 x 2 で 2 枚、3 x 3 を 1 x 3 で 3 枚、2 x 3 を 2 x 2 と 1 x 2)。
  14 と 15: 小さい乱択。
  16: 制約いっぱい (10 x 10、N = 7)。10 x 10 を 4 つの長方形に分けた 4 枚に、
      使わない乱択のタイル 3 枚を足したもの (Yes)。
  17: 制約いっぱい (10 x 10、N = 7)。4 x 4 を 4 枚と 3 x 4 を 3 枚 (No)。
  18: 遅くなりやすい形。6 x 7 の盤に 1 x 2 のタイルを 7 枚 (同じタイルが 7 枚。No。
      参照実装で 17 ms ほど、探索の節が 66 万ほどになる)。
  19: 遅くなりやすい形。10 x 10 の盤に (10, 4)、(1, 3)、(2, 1)、(5, 1)、(9, 5)、(3, 1)、(3, 1) (No)。

seed 1000 以上は、愚直解 (置き方の部分集合の全探索) と突き合わせる小さい乱択。
置き方の行が 18 以下になるように、盤は 3 x 3 以下、N は 3 以下にし、
半分は長方形の分割で必ず敷き詰められる形 (Yes)、半分は乱択のタイル (多くは No) を作る。
"""
import random
import sys


def split_tiling(h, w, k, rng):
    """h x w の盤を、縦か横の切り口だけで k 個の長方形に分ける。"""
    rects = [(h, w)]
    while len(rects) < k:
        cand = [i for i, (a, b) in enumerate(rects) if a * b > 1]
        if not cand:
            break
        i = rng.choice(cand)
        a, b = rects.pop(i)
        if a > 1 and (b == 1 or rng.random() < 0.5):
            c = rng.randint(1, a - 1)
            rects += [(c, b), (a - c, b)]
        else:
            c = rng.randint(1, b - 1)
            rects += [(a, c), (a, b - c)]
    return rects


def placements(h, w, tiles):
    """31 行の exact cover にしたときの行の数。"""
    total = 0
    for a, b in tiles:
        if a <= h and b <= w:
            total += (h - a + 1) * (w - b + 1)
        if a != b and b <= h and a <= w:
            total += (h - b + 1) * (w - a + 1)
    return total


def small_case(seed):
    rng = random.Random(seed * 1_000_003 + 345)
    for _ in range(200):
        h = rng.randint(1, 3)
        w = rng.randint(1, 3)
        if rng.random() < 0.5:
            k = rng.randint(1, min(3, h * w))
            tiles = split_tiling(h, w, k, rng)[:3]
            while len(tiles) < rng.randint(k, 3):
                tiles.append((rng.randint(1, 3), rng.randint(1, 3)))
        else:
            n = rng.randint(1, 3)
            tiles = [(rng.randint(1, 3), rng.randint(1, 3)) for _ in range(n)]
        if placements(h, w, tiles) <= 18:
            return tiles, h, w
    raise AssertionError("小さいケースが作れなかった")


def make(seed):
    if seed == 0:
        return [(1, 1), (3, 3), (4, 4), (2, 3), (2, 5)], 5, 5
    if seed == 1:
        return [(2, 3)], 1, 1
    if seed == 2:
        return [(1, 1)], 2, 2
    if seed == 3:
        return [(1, 1), (2, 2), (2, 2), (2, 2), (2, 2)], 3, 3
    if seed == 4:
        return [(1, 1)], 1, 1
    if seed == 5:
        return [(10, 10)], 1, 1
    if seed == 6:
        return [(10, 1)], 1, 10
    if seed == 7:
        return [(10, 10)], 10, 10
    if seed == 8:
        return [(1, 1)] * 7, 1, 10
    if seed == 9:
        return [(2, 2), (2, 2), (1, 1)], 3, 3
    if seed == 10:
        return [(4, 4), (1, 1)], 4, 4
    if seed == 11:
        return [(1, 2), (1, 2)], 2, 2
    if seed == 12:
        return [(1, 3), (1, 3), (1, 3)], 3, 3
    if seed == 13:
        return [(2, 2), (1, 2)], 2, 3
    if seed >= 1000:
        tiles, h, w = small_case(seed)
        return tiles, h, w
    rng = random.Random(seed * 1_000_003 + 34)
    if seed == 14:
        h, w = 3, 4
        return [(2, 3), (2, 2), (1, 1), (1, 1)], h, w
    if seed == 15:
        h, w = 4, 5
        tiles = [(rng.randint(1, 4), rng.randint(1, 4)) for _ in range(5)]
        return tiles, h, w
    if seed == 16:
        rng = random.Random(20261216)
        tiles = split_tiling(10, 10, 4, rng)
        tiles += [(rng.randint(1, 10), rng.randint(1, 10)) for _ in range(3)]
        rng.shuffle(tiles)
        return tiles, 10, 10
    if seed == 17:
        return [(4, 4)] * 4 + [(3, 4)] * 3, 10, 10
    if seed == 18:
        return [(1, 2)] * 7, 6, 7
    if seed == 19:
        return [(10, 4), (1, 3), (2, 1), (5, 1), (9, 5), (3, 1), (3, 1)], 10, 10
    raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    tiles, h, w = make(seed)
    out = [f"{len(tiles)} {h} {w}"] + [f"{a} {b}" for a, b in tiles]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
