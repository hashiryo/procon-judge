#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""疎な有向グラフの全点対最短路の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

seed 0 から 21 は本番のケース。例、角 (n = 1、n = 2)、小さい乱択、乱択の G(n, m) (n は 1024、2048、
4096、平均の出次数は 1.5、2、4、8)、格子 (64 x 64 の双方向)、道に戻り辺を足したもの、星 (1 頂点の
出次数が n - 1)、全部の重み 0 の乱択の順に並べる。重みは 0 以上 10^9 以下の整数。

seed 1000 以上は、愚直解 (Floyd-Warshall、O(n^3)) で解ける n <= 30 の乱択で、頂点の数、辺の本数、
重みの範囲、自己ループと多重辺の有無を splitmix64 で選ぶ。
"""
import sys

MASK64 = (1 << 64) - 1
WMAX = 10**9


class SplitMix64:
    def __init__(self, seed: int) -> None:
        self.x = seed & MASK64

    def next(self) -> int:
        self.x = (self.x + 0x9E3779B97F4A7C15) & MASK64
        z = self.x
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
        return z ^ (z >> 31)

    def range(self, lo: int, hi: int) -> int:
        return lo + (self.next() * (hi - lo + 1) >> 64)


def random_graph(r: SplitMix64, n: int, m: int) -> list:
    """重複のない m 本の弧を、自己ループを混ぜて選ぶ。"""
    seen = set()
    out = []
    while len(out) < m:
        u = r.range(0, n - 1)
        v = r.range(0, n - 1)
        if (u, v) in seen:
            continue
        seen.add((u, v))
        out.append((u, v, r.range(0, WMAX)))
    return out


def grid(r: SplitMix64, h: int, w: int) -> list:
    """h x w の格子。隣り合うマスの間に、向きごとに重みを乱択した辺を張る。"""
    out = []
    for i in range(h):
        for j in range(w):
            v = i * w + j
            if i + 1 < h:
                u = (i + 1) * w + j
                out.append((v, u, r.range(0, WMAX)))
                out.append((u, v, r.range(0, WMAX)))
            if j + 1 < w:
                u = i * w + j + 1
                out.append((v, u, r.range(0, WMAX)))
                out.append((u, v, r.range(0, WMAX)))
    return out


def path_with_back_edges(r: SplitMix64, n: int, extra: int) -> list:
    """0 -> 1 -> ... -> n-1 の道に、後ろへ戻る辺を extra 本足す。最短路の木が深くなる。"""
    out = [(i, i + 1, r.range(0, WMAX)) for i in range(n - 1)]
    for _ in range(extra):
        u = r.range(1, n - 1)
        v = r.range(0, u - 1)
        out.append((u, v, r.range(0, WMAX)))
    return out


def star(r: SplitMix64, n: int) -> list:
    """頂点 0 が中心の星。0 から全頂点へと、全頂点から 0 へ辺を張る (出次数が n - 1 の頂点を作る)。"""
    out = []
    for v in range(1, n):
        out.append((0, v, r.range(0, WMAX)))
        out.append((v, 0, r.range(0, WMAX)))
    return out


def case(seed: int) -> tuple:
    r = SplitMix64(0xA95B_1EED + seed)
    if seed == 0:  # 例。0 -> 2 -> 1 -> 3 が 6、0 -> 1 -> 3 が 8
        return 4, [(0, 1, 5), (0, 2, 2), (2, 1, 1), (1, 3, 3), (2, 3, 9)]
    if seed == 1:  # 自己ループと多重辺。0 -> 1 は 3 のほうが小さい。頂点 6 は届かない
        return 8, [(0, 1, 5), (0, 1, 3), (1, 1, 0), (2, 2, 7), (1, 2, 2), (2, 0, 1), (3, 4, 0),
                   (4, 3, 0), (5, 5, 1), (0, 7, 4), (7, 0, 6)]
    if seed == 2:  # n = 1
        return 1, []
    if seed == 3:  # n = 2。0 -> 1 が 0 の辺と、1 -> 0 の辺
        return 2, [(0, 1, 0), (1, 0, 10**9)]
    if seed == 4:  # 小さい乱択 (自己ループ混じり)
        return 30, random_graph(r, 30, 45)
    if seed == 5:  # 小さい乱択、重みの小さい乱択 (同点が多い)
        n = 40
        return n, [(u, v, r.range(0, 3)) for (u, v, _) in random_graph(r, n, 70)]
    if seed == 6:  # 乱択 1024、出次数 1.5
        return 1024, random_graph(r, 1024, 1536)
    if seed == 7:  # 乱択 1024、出次数 2
        return 1024, random_graph(r, 1024, 2048)
    if seed == 8:  # 乱択 1024、出次数 4
        return 1024, random_graph(r, 1024, 4096)
    if seed == 9:  # 乱択 1024、出次数 8
        return 1024, random_graph(r, 1024, 8192)
    if seed == 10:  # 乱択 2048、出次数 1.5
        return 2048, random_graph(r, 2048, 3072)
    if seed == 11:  # 乱択 2048、出次数 2
        return 2048, random_graph(r, 2048, 4096)
    if seed == 12:  # 乱択 2048、出次数 4
        return 2048, random_graph(r, 2048, 8192)
    if seed == 13:  # 乱択 2048、出次数 8
        return 2048, random_graph(r, 2048, 16384)
    if seed == 14:  # 乱択 4096、出次数 1.5
        return 4096, random_graph(r, 4096, 6144)
    if seed == 15:  # 乱択 4096、出次数 2
        return 4096, random_graph(r, 4096, 8192)
    if seed == 16:  # 乱択 4096、出次数 4
        return 4096, random_graph(r, 4096, 16384)
    if seed == 17:  # 乱択 4096、出次数 8
        return 4096, random_graph(r, 4096, 32768)
    if seed == 18:  # 格子 64 x 64 の双方向
        return 4096, grid(r, 64, 64)
    if seed == 19:  # 道に戻り辺を 4096 本
        return 4096, path_with_back_edges(r, 4096, 4096)
    if seed == 20:  # 星 (中心 0 の出次数が 4095)
        return 4096, star(r, 4096)
    if seed == 21:  # 乱択 1024、出次数 2、全部の重み 0
        return 1024, [(u, v, 0) for (u, v, _) in random_graph(r, 1024, 2048)]
    raise SystemExit(f"no case: {seed}")


def small(seed: int) -> tuple:
    """愚直解で解ける小さい乱択。自己ループと多重辺を混ぜる。"""
    r = SplitMix64(seed)
    n = r.range(1, 30)
    m = r.range(0, 3 * n)
    wmax = [0, 1, 2, 10, 10**9][r.range(0, 4)]
    edges = []
    for _ in range(m):
        u = r.range(0, n - 1)
        v = r.range(0, n - 1)
        edges.append((u, v, r.range(0, wmax)))
    for _ in range(r.range(0, 3)):  # 多重辺
        u = r.range(0, n - 1)
        v = r.range(0, n - 1)
        edges.append((u, v, r.range(0, wmax)))
        edges.append((u, v, r.range(0, wmax)))
    return n, edges


def main() -> None:
    seed = int(sys.argv[1])
    n, edges = small(seed) if seed >= 1000 else case(seed)
    out = [f"{n} {len(edges)}"]
    out += [f"{u} {v} {w}" for (u, v, w) in edges]
    print("\n".join(out))


if __name__ == "__main__":
    main()
