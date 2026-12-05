"""木の形の生成器。C++ の shapes.hpp と同じ形と、同じ乱数 (splitmix64) を持つ。

形は道 (path)、星 (star)、ほうき (broom)、毛虫 (caterpillar)、完全二分木 (binary)、完全 k 分木 (k_ary)、乱択 (random) の 7 つ。
親の列は根が 0 で親が子より小さい (p_i < i) で、0-indexed で返す。
relabel で番号を一様乱択に付け直せて、keep_root なら根を 0 に保つ。
edges の flip で辺の向きを (子, 親) に変えられる。
同じ種から C++ の shapes.hpp と同じ木が出る。

gen.py からは、問題が problems/<グループ>/<名前>/gen.py の 2 段のときに次のように読む。

    import sys
    from pathlib import Path
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "_shared" / "tree"))
    from shapes import Rng, parents, relabel, edges
"""

MASK = (1 << 64) - 1


class Rng:
    """splitmix64。C++ の Rng と同じ列を出す。"""

    __slots__ = ("state",)

    def __init__(self, seed: int) -> None:
        self.state = seed & MASK

    def next(self) -> int:
        self.state = (self.state + 0x9E3779B97F4A7C15) & MASK
        z = self.state
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK
        return z ^ (z >> 31)

    def uniform(self, n: int) -> int:
        """[0, n) の一様乱数。n は 1 以上。"""
        return self.next() % n


SHAPES = ("path", "star", "broom", "caterpillar", "binary", "k_ary", "random")


def parents_path(n: int) -> list[int]:
    """道。i の親は i - 1。"""
    return [-1] + [i - 1 for i in range(1, n)]


def parents_star(n: int) -> list[int]:
    """星。根 0 に全部がぶら下がる。"""
    return [-1] + [0] * (n - 1)


def parents_broom(n: int) -> list[int]:
    """ほうき。道を n / 3 ほど進んでから、残りを道の終点にまとめて付ける。"""
    m = max(2, n // 3)
    return [-1] + [i - 1 if i < m else m - 1 for i in range(1, n)]


def parents_caterpillar(n: int) -> list[int]:
    """毛虫。道の各頂点に葉を 1 枚ずつぶら下げる。前半が道、後半が葉。"""
    m = max(2, n // 2)
    return [-1] + [i - 1 if i < m else i - m for i in range(1, n)]


def parents_binary(n: int) -> list[int]:
    """完全二分木。i の親は (i - 1) / 2。"""
    return [-1] + [(i - 1) // 2 for i in range(1, n)]


def parents_k_ary(n: int, k: int) -> list[int]:
    """完全 k 分木。i の親は (i - 1) / k。k = 1 は道になる。"""
    return [-1] + [(i - 1) // k for i in range(1, n)]


def parents_random(rng: Rng, n: int, deep_percent: int) -> list[int]:
    """乱択。deep_percent の割合で親を i - 1 にして深い形にし、残りは [0, i) から一様に選ぶ。"""
    par = [-1]
    for i in range(1, n):
        r = rng.uniform(100)
        if r < deep_percent:
            par.append(i - 1)
        else:
            par.append(rng.uniform(i))
    return par


def parents(shape: str, n: int, rng: Rng, k: int = 2, deep_percent: int = 50) -> list[int]:
    """形を選んで親の列を作る。k は k_ary だけ、deep_percent は random だけで使う。"""
    if shape == "path":
        return parents_path(n)
    if shape == "star":
        return parents_star(n)
    if shape == "broom":
        return parents_broom(n)
    if shape == "caterpillar":
        return parents_caterpillar(n)
    if shape == "binary":
        return parents_binary(n)
    if shape == "k_ary":
        return parents_k_ary(n, k)
    if shape == "random":
        return parents_random(rng, n, deep_percent)
    raise ValueError(f"知らない形です: {shape!r} (使える形は {', '.join(SHAPES)})")


def relabel(rng: Rng, par: list[int], keep_root: bool = True) -> list[int]:
    """番号を一様乱択に付け直す。keep_root なら根の番号を 0 に保ち、ほかの番号だけを混ぜる。

    付け直したあとは親が子より小さいとは限らない。
    keep_root は根が 0 の親の列 (形の出力) に使う。
    """
    n = len(par)
    perm = list(range(n))
    # Fisher-Yates。keep_root のときは 1 以降だけを混ぜる。
    for i in range(n - 1, 0 if keep_root else -1, -1):
        j = 1 + rng.uniform(i) if keep_root else rng.uniform(i + 1)
        perm[i], perm[j] = perm[j], perm[i]
    res = [-1] * n
    for v in range(n):
        p = par[v]
        res[perm[v]] = -1 if p == -1 else perm[p]
    return res


def edges(par: list[int], flip: bool = False) -> list[tuple[int, int]]:
    """辺の列。flip なら (子, 親)、そうでなければ (親, 子) の向き。並びは子の番号の昇順。"""
    es = []
    for v, p in enumerate(par):
        if p == -1:
            continue
        es.append((v, p) if flip else (p, v))
    return es
