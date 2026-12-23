"""cf-1856-e2 (PermuTree (hard version)) の入力を作る。頂点の数 n と、頂点 2, ..., n の親 (番号は自分より小さい) を出す。

頂点ごとに、子の部分木の大きさを 2 組に分け、和の積を最大にする。子の 1 つが残りの和以上なら、それだけを片方に置けばよいので、
そうでない頂点だけが部分和の問題になる。
seed が 0 から count - 1 までは本番のケース。小さい木、パス、星、親をランダムに選ぶ木 (全部の頂点から、直前の 3 個から、
後ろ半分から)、完全 3 分木、背骨に葉を付けた木、長さ 1, 2, 3, ... のパスを根に付けたもの (大きさがどれも違う)、長さが 6 の倍数の
パスに長さ 2 と 3 を 1 本ずつ混ぜたもの、長さが同じくらいのパスを根に付けたもの (3 本、60 本、1000 本)、それを入れ子にしたもの。
seed が 1000 以上なら、番号の付け方を全部試す愚直解 (brute.cpp) で解ける n <= 7 の入力を出す。
"""

import random
import sys

MAX_N = 1000000


class Tree:
    """parent[i] は頂点 i + 1 の親。根は頂点 1 で、親は 0。"""

    def __init__(self) -> None:
        self.parent = [0]

    def add(self, p: int) -> int:
        self.parent.append(p)
        return len(self.parent)

    def chain(self, p: int, length: int) -> int:
        """p の下に、長さ length のパスを付ける。"""
        for _ in range(length):
            p = self.add(p)
        return p


def chains(lengths: list[int]) -> Tree:
    t = Tree()
    for x in lengths:
        t.chain(1, x)
    return t


def nested(n: int, k: int) -> Tree:
    """頂点の下に、大きさが同じくらいの部分木を k 個付けるのを繰り返す。"""
    t = Tree()
    stack = [(1, n - 1)]
    while stack:
        v, rest = stack.pop()
        for i in range(k):
            size = rest // k + (i < rest % k)
            if size:
                stack.append((t.add(v), size - 1))
    return t


def case(seed: int) -> Tree:
    rng = random.Random(seed)
    t = Tree()
    if seed >= 1000:
        n = rng.randint(2, 7)
        near = rng.choice([1, 2, 7])
        while len(t.parent) < n:
            i = len(t.parent)
            t.add(rng.randint(max(1, i - near + 1), i))
        return t
    if seed == 0:
        for p in [1, 1, 3, 3]:
            t.add(p)
    elif seed == 1:
        t.add(1)
    elif seed == 2:
        t.chain(1, MAX_N - 1)
    elif seed == 3:
        for _ in range(MAX_N - 1):
            t.add(1)
    elif seed in (4, 5, 6):
        while len(t.parent) < MAX_N:
            i = len(t.parent)
            t.add(rng.randint({4: 1, 5: max(1, i - 2), 6: i // 2 + 1}[seed], i))
    elif seed == 7:
        while len(t.parent) < MAX_N:
            t.add((len(t.parent) + 2) // 3)
    elif seed == 8:
        v = 1
        while len(t.parent) + 2 < MAX_N:
            t.add(v)
            v = t.add(v)
    elif seed == 9:
        lengths = list(range(1, 1413))
        rng.shuffle(lengths)
        return chains(lengths)
    elif seed == 10:
        lengths = [6 * rng.randint(1, 160) for _ in range(2050)]
        while sum(lengths) > MAX_N - 10:
            lengths.pop()
        lengths += [2, 3]
        rng.shuffle(lengths)
        return chains(lengths)
    elif seed in (11, 12, 13):
        k = {11: 3, 12: 60, 13: 1000}[seed]
        base = (MAX_N - 1) // k
        return chains([base - rng.randint(0, base // 20) for _ in range(k)])
    elif seed == 14:
        return nested(MAX_N, 7)
    else:
        return nested(MAX_N, 100)
    return t


def main() -> None:
    p = case(int(sys.argv[1])).parent[1:]
    n = len(p) + 1
    assert 2 <= n <= MAX_N and all(1 <= x < i + 2 for i, x in enumerate(p))
    print(n)
    print(*p)


main()
