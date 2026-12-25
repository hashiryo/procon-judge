"""abc176-d (Wizard in Maze) の入力を作る。H W、始点 (C_h, C_w)、終点 (D_h, D_w)、H 行の盤面 S を出す。

seed が 0 から count - 1 までは本番のケース。例の 4 つ、角のケース、H = W = 1000 の盤面を並べる。
歩くだけで届く開けた盤面、離れた道の列でワープが要る盤面、離れ小島で斜めに飛ぶ盤面、届かない盤面を入れる。
seed が 1000 以上なら、魔法の回数で層を分けて広げる愚直解で解ける小さい盤面を出す (pj testdata crosscheck 用)。
2000 以上なら、同じ愚直解でまだ解ける 30 × 30 までの盤面を出す。
"""

import random
import sys

MAX_HW = 1000

SAMPLES = [
    (4, 4, 1, 1, 4, 4, ["..#.", "..#.", ".#..", ".#.."]),
    (4, 4, 1, 4, 4, 1, [".##.", "####", "####", ".##."]),
    (4, 4, 2, 2, 3, 3, ["....", "....", "....", "...."]),
    (4, 5, 1, 2, 2, 5, ["#.###", "####.", "#..##", "#..##"]),
]


def only_dots(h: int, w: int, cells: list[tuple[int, int]]) -> list[str]:
    g = [["#"] * w for _ in range(h)]
    for y, x in cells:
        g[y][x] = "."
    return ["".join(row) for row in g]


FIXED = [
    (1, 2, 1, 1, 1, 2, [".."]),
    (1, 3, 1, 1, 1, 3, [".#."]),
    (1, 5, 1, 1, 1, 5, [".#.#."]),
    (2, 2, 1, 1, 2, 2, ["..", ".."]),
    (3, 3, 1, 1, 3, 3, [".##", "###", "##."]),  # 5 × 5 の端どうしなので 1 回
    (5, 5, 1, 1, 5, 5, [".####", "#####", "#####", "#####", "####."]),  # 5 × 5 の外なので -1
    (10, 10, 5, 5, 7, 7, only_dots(10, 10, [(4, 4), (6, 6)])),  # 斜めに 2 マスなので 1 回
    (10, 10, 5, 5, 8, 8, only_dots(10, 10, [(4, 4), (7, 7)])),  # 斜めに 3 マスなので -1
    (1, 1000, 1, 1, 1, 1000, ["." * 1000]),
    (1000, 1, 1, 1, 1000, 1, ["."] * 1000),
]


def random_walls(rng: random.Random, h: int, w: int, p: float, sy: int, sx: int, ty: int, tx: int) -> list[str]:
    g = ["".join("#" if rng.random() < p else "." for _ in range(w)) for _ in range(h)]
    g[sy] = g[sy][:sx] + "." + g[sy][sx + 1:]
    g[ty] = g[ty][:tx] + "." + g[ty][tx + 1:]
    return g


def stripes(h: int, w: int) -> list[str]:
    """1 列おきに壁を置く。隣の道の列へは斜めに 2 マスなので、1 マスごとに魔法が要る。"""
    rows = []
    for _ in range(h):
        rows.append("".join("." if x % 2 == 0 else "#" for x in range(w)))
    return rows


def islands(h: int, w: int) -> list[str]:
    """2 マスおきに道を 1 マス置く。歩いては行けず、魔法だけで 2 マスずつ進む。"""
    rows = []
    for y in range(h):
        rows.append("".join("." if y % 2 == 0 and x % 2 == 0 else "#" for x in range(w)))
    return rows


def case_for(seed: int, rng: random.Random) -> tuple[int, int, int, int, int, int, list[str]]:
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        return FIXED[seed]
    seed -= len(FIXED)
    if seed == 0:
        return MAX_HW, MAX_HW, 1, 1, MAX_HW, MAX_HW, ["." * MAX_HW] * MAX_HW
    if seed == 1:
        # 1 列おきの壁。列 998 (0 始まり) の道へ列 0 から 499 回の魔法で着く。
        return MAX_HW, MAX_HW, 1, 1, 500, 999, stripes(MAX_HW, MAX_HW)
    if seed == 2:
        # 2 マスおきの離れ小島。斜めに 499 回の魔法で着く。
        return MAX_HW, MAX_HW, 1, 1, 999, 999, islands(MAX_HW, MAX_HW)
    if seed == 3:
        return MAX_HW, MAX_HW, 1, 1, MAX_HW, 1, stripes(MAX_HW, MAX_HW)
    if seed == 4:
        return MAX_HW, MAX_HW, 1, 1, MAX_HW, MAX_HW, random_walls(rng, MAX_HW, MAX_HW, 0.2, 0, 0, MAX_HW - 1, MAX_HW - 1)
    if seed == 5:
        return MAX_HW, MAX_HW, 1, 1, MAX_HW, MAX_HW, random_walls(rng, MAX_HW, MAX_HW, 0.4, 0, 0, MAX_HW - 1, MAX_HW - 1)
    if seed == 6:
        return MAX_HW, MAX_HW, 1, 1, MAX_HW, MAX_HW, random_walls(rng, MAX_HW, MAX_HW, 0.05, 0, 0, MAX_HW - 1, MAX_HW - 1)
    if seed == 7:
        # 壁がほとんどで、届く所と届かない所が混ざる。
        return MAX_HW, MAX_HW, 500, 500, 1, 1, random_walls(rng, MAX_HW, MAX_HW, 0.95, 499, 499, 0, 0)
    if seed == 8:
        return 1, MAX_HW, 1, 1, 1, MAX_HW, random_walls(rng, 1, MAX_HW, 0.3, 0, 0, 0, MAX_HW - 1)
    if seed == 9:
        return MAX_HW, 1, 1, 1, MAX_HW, 1, random_walls(rng, MAX_HW, 1, 0.3, 0, 0, MAX_HW - 1, 0)
    if seed == 10:
        return MAX_HW, MAX_HW, 500, 1, 500, MAX_HW, random_walls(rng, MAX_HW, MAX_HW, 0.01, 499, 0, 499, MAX_HW - 1)
    assert False, seed


def small_case(seed: int, rng: random.Random, limit: int) -> tuple[int, int, int, int, int, int, list[str]]:
    h, w = rng.randint(1, limit), rng.randint(1, limit)
    if h * w == 1:
        w = 2
    p = rng.choice([0.0, 0.2, 0.5, 0.7])
    cells = [(y, x) for y in range(h) for x in range(w)]
    sy, sx = rng.choice(cells)
    ty, tx = rng.choice(cells)
    while (sy, sx) == (ty, tx):
        ty, tx = rng.choice(cells)
    g = random_walls(rng, h, w, p, sy, sx, ty, tx)
    return h, w, sy + 1, sx + 1, ty + 1, tx + 1, g


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 2000:
        h, w, ch, cw, dh, dw, g = small_case(seed, rng, 30)
    elif seed >= 1000:
        h, w, ch, cw, dh, dw, g = small_case(seed, rng, 8)
    else:
        h, w, ch, cw, dh, dw, g = case_for(seed, rng)
    assert 1 <= h <= MAX_HW and 1 <= w <= MAX_HW
    assert 1 <= ch <= h and 1 <= dh <= h and 1 <= cw <= w and 1 <= dw <= w
    assert (ch, cw) != (dh, dw)
    assert len(g) == h and all(len(row) == w and set(row) <= {"#", "."} for row in g)
    assert g[ch - 1][cw - 1] == "." and g[dh - 1][dw - 1] == "."
    out = [f"{h} {w}", f"{ch} {cw}", f"{dh} {dw}", *g]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
