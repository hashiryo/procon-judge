#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""luogu-P5787 の入力を作る。1 行目に n m k、続けて m 行に x y l r を出す。

辺 (x, y) は時刻 l 以上 r 未満の間だけ生きていて、時刻 0 から k - 1 までの各時刻で、グラフ全体が
二部グラフかを問う。頂点は 1 始まりで、自己ループ (x = y)、平行辺、l = r の辺 (どの時刻にも現れない辺)
も出す。

seed 0 から 13 は本番のケース。
  0 は問題文の例。1 は n = 1 と自己ループ。2 は辺が 1 本も無い形。3 は l = r の辺だけ。
  4 は平行辺 (同じ組に何本も引く)。5 は奇閉路を作っては壊す形 (三角形を 2 回)。6 は全部消える形。
  7 は制約いっぱいの乱択。8 は長さが真ん中ほどの区間が多い形。9 は頂点が少なくて辺が多い形
  (自己ループと平行辺が多い)。10 は道の辺がずっと生きている形。11 は星の形。12 は自己ループが
  多い形。13 は k が小さくて辺が多い形。
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さな入力 (n は 1 から 8、k は 1 から 20、
辺は 20 本まで)。
"""
import random
import sys

MAXN = 10**5
MAXK = 10**5
MAXM = 2 * 10**5


def emit(n: int, k: int, edges: list[tuple[int, int, int, int]]) -> None:
    assert 1 <= n <= MAXN
    assert 1 <= k <= MAXK
    assert 0 <= len(edges) <= MAXM
    lines = [f"{n} {len(edges)} {k}"]
    for x, y, l, r in edges:
        assert 1 <= x <= n and 1 <= y <= n
        assert 0 <= l <= r <= k
        lines.append(f"{x} {y} {l} {r}")
    print("\n".join(lines))


def random_edges(rng: random.Random, n: int, k: int, m: int) -> list[tuple[int, int, int, int]]:
    edges = []
    for _ in range(m):
        x = rng.randint(1, n)
        y = rng.randint(1, n)
        l = rng.randint(0, k)
        r = rng.randint(l, k)
        edges.append((x, y, l, r))
    return edges


def case(seed: int) -> None:
    rng = random.Random(seed)
    if seed == 0:
        # 問題文の例。
        emit(3, 3, [(1, 2, 0, 2), (2, 3, 0, 3), (1, 3, 1, 2)])
    elif seed == 1:
        # n = 1 の自己ループ。時刻 3 と 5 は空のグラフに戻る。
        emit(1, 6, [(1, 1, 0, 3), (1, 1, 2, 2), (1, 1, 4, 6)])
    elif seed == 2:
        # 辺が 1 本も無い。
        emit(5, 4, [])
    elif seed == 3:
        # l = r の辺だけ (どの時刻にも現れない)。
        emit(4, 5, [(1, 2, 1, 1), (2, 3, 2, 2), (1, 4, 0, 0), (3, 4, 5, 5)])
    elif seed == 4:
        # 平行辺。同じ組に何本も引き、一部を重ねる。
        edges = [(1, 2, 0, 5), (1, 2, 1, 4), (2, 1, 2, 5), (2, 3, 0, 5), (3, 1, 3, 5)]
        emit(3, 5, edges)
    elif seed == 5:
        # 奇閉路 (三角形) を作っては壊す。時刻 3..4 と 8..9 だけ二部でない。
        edges = [(1, 2, 0, 12), (2, 3, 0, 12), (1, 3, 3, 5), (1, 3, 8, 10)]
        emit(3, 12, edges)
    elif seed == 6:
        # 全部消す。時刻 4 からは空になって二部に戻る。
        edges = [(1, 2, 0, 4), (2, 3, 0, 4), (3, 1, 0, 4), (3, 4, 1, 4), (4, 5, 2, 4), (5, 6, 0, 3)]
        emit(6, 8, edges)
    elif seed == 7:
        # 制約いっぱいの乱択。
        emit(MAXN, MAXK, random_edges(rng, MAXN, MAXK, MAXM))
    elif seed == 8:
        # 長さが真ん中ほどの区間が多い形。どの辺も log k 個ほどの節に載る。
        edges = []
        for _ in range(MAXM):
            x = rng.randint(1, MAXN)
            y = rng.randint(1, MAXN)
            length = rng.randint(MAXK // 3, MAXK // 2)
            l = rng.randint(0, MAXK - length)
            edges.append((x, y, l, l + length))
        emit(MAXN, MAXK, edges)
    elif seed == 9:
        # 頂点が少なくて辺が多い形。自己ループと平行辺が多い。
        n = 50
        k = 10**4
        edges = []
        for _ in range(MAXM):
            x = rng.randint(1, n)
            y = x if rng.random() < 0.1 else rng.randint(1, n)
            l = rng.randint(0, k)
            r = rng.randint(l, k)
            edges.append((x, y, l, r))
        emit(n, k, edges)
    elif seed == 10:
        # 道の辺がずっと生きていて、たまに短い区間の辺が奇閉路を作る。
        n = MAXN
        k = MAXK
        edges = [(i, i + 1, 0, k) for i in range(1, n)]
        for _ in range(k // 10):
            x = rng.randint(1, n - 2)
            y = x + 2
            l = rng.randint(0, k - 1)
            edges.append((x, y, l, l + 1))
        emit(n, k, edges)
    elif seed == 11:
        # 星。中心と各頂点の辺の区間をばらばらにする。
        n = MAXN
        k = MAXK
        edges = []
        for i in range(2, n + 1):
            l = rng.randint(0, k)
            r = rng.randint(l, k)
            edges.append((1, i, l, r))
        emit(n, k, edges)
    elif seed == 12:
        # 自己ループが多い形。短い区間の自己ループをたくさん引く。
        n = 1000
        k = MAXK
        edges = []
        for _ in range(MAXM):
            x = rng.randint(1, n)
            l = rng.randint(0, k - 1)
            edges.append((x, x, l, min(k, l + 1 + rng.randint(0, 3))))
        emit(n, k, edges)
    elif seed == 13:
        # k が小さくて辺が多い形。
        n = 1000
        k = 2
        edges = []
        for _ in range(MAXM):
            x = rng.randint(1, n)
            y = rng.randint(1, n)
            l = rng.randint(0, k)
            r = rng.randint(l, k)
            edges.append((x, y, l, r))
        emit(n, k, edges)
    else:
        # 愚直解が解ける小さな乱択。
        n = rng.randint(1, 8)
        k = rng.randint(1, 20)
        m = rng.randint(0, 20)
        edges = []
        for _ in range(m):
            x = rng.randint(1, n)
            y = rng.randint(1, n)
            l = rng.randint(0, k)
            r = rng.randint(l, k)
            edges.append((x, y, l, r))
        emit(n, k, edges)


if __name__ == "__main__":
    case(int(sys.argv[1]))
