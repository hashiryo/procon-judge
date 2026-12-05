#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""abc340-g (Leaf Color) の入力を作る。N、A_1..A_N (色、1..N)、辺 N-1 行 (1-indexed、u < v)。

seed 0 から 2 は問題文の例。3 からは本番のケースで、n = 1 と 2 の角、制約いっぱい
(n = 2 * 10^5) の形と色の付け方を並べる。色の付け方は、補助木が大きくなるもの (全部同じ色、
深さの偶奇、葉と内点) と、小さくなるもの (色がほぼ 1 回ずつ、星の葉を 2 枚ずつ) を混ぜる。
木の形は problems/_shared/tree の shapes.py で作り、付け直し (relabel) も混ぜる。

seed 1000 以上は、部分集合を全部試す愚直解 (brute.cpp) が解ける小さな入力 (n <= 16) を出す。
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "_shared" / "tree"))
from shapes import Rng, edges, parents, relabel  # noqa: E402

MAXN = 200000


def depths(par: list[int]) -> list[int]:
    """p_i < i の親の列から深さを出す。"""
    dep = [0] * len(par)
    for v in range(1, len(par)):
        dep[v] = dep[par[v]] + 1
    return dep


def has_child(par: list[int]) -> list[bool]:
    hc = [False] * len(par)
    for v in range(1, len(par)):
        hc[par[v]] = True
    return hc


def colors_same(n: int, rng: Rng) -> list[int]:
    return [1] * n


def colors_random(rng: Rng, n: int, k: int) -> list[int]:
    return [1 + rng.uniform(k) for _ in range(n)]


def colors_alternate(n: int, k: int) -> list[int]:
    return [1 + i % k for i in range(n)]


def colors_depth_parity(par: list[int]) -> list[int]:
    return [1 + d % 2 for d in depths(par)]


def colors_leaves_inner(par: list[int]) -> list[int]:
    hc = has_child(par)
    return [2 if hc[v] else 1 for v in range(len(par))]


def colors_pairs(n: int, leaves: list[int]) -> list[int]:
    """葉を 2 枚ずつ同じ色にする。補助木が 1 色あたり 3 頂点ほどで小さくなる。"""
    a = [1] * n
    for i in range(0, len(leaves) - 1, 2):
        a[leaves[i]] = 2 + i // 2
        a[leaves[i + 1]] = 2 + i // 2
    if len(leaves) % 2:
        a[leaves[-1]] = 2
    return a


def colors_pairs_star(rng: Rng, n: int) -> list[int]:
    return colors_pairs(n, list(range(1, n)))


def colors_pairs_caterpillar(rng: Rng, n: int) -> list[int]:
    # shapes の caterpillar は前半が道、後半が葉。
    m = max(2, n // 2)
    return colors_pairs(n, list(range(m, n)))


def write_case(n: int, a: list[int], es: list[tuple[int, int]]) -> None:
    assert len(a) == n and len(es) == n - 1
    assert 1 <= n <= MAXN
    es = [(u, v) if u < v else (v, u) for u, v in es]  # 問題文のとおり u < v にする
    assert all(u != v for u, v in es)
    assert all(1 <= x <= n for x in a), "色は 1..N"
    # 木であること (連結で辺が n - 1 本) を確かめる。
    adj = [[] for _ in range(n)]
    for u, v in es:
        adj[u].append(v)
        adj[v].append(u)
    seen = [False] * n
    st = [0]
    seen[0] = True
    cnt = 0
    while st:
        v = st.pop()
        cnt += 1
        for u in adj[v]:
            if not seen[u]:
                seen[u] = True
                st.append(u)
    assert cnt == n, "連結でない"
    out = [str(n), " ".join(map(str, a))]
    out += [f"{u + 1} {v + 1}" for u, v in es]
    sys.stdout.write("\n".join(out) + "\n")


def case_big(seed: int, rng: Rng) -> None:
    n = MAXN
    kind = (
        "path_same",
        "path_alt2",
        "star_same",
        "binary_same",
        "binary_leaves",
        "random_same",
        "random_many",
        "star_pairs",
        "caterpillar_pairs",
        "broom_parity",
        "path_many",
        "path_alt3",
        "random_relabel",
        "k3_same",
        "random_deep2",
        "binary_ten",
        "caterpillar_same",
        "binary_relabel_many",
    )[(seed - 6) % 18]
    if kind.startswith("path"):
        par = parents("path", n, rng)
    elif kind.startswith("star"):
        par = parents("star", n, rng)
    elif kind.startswith("binary"):
        par = parents("binary", n, rng)
    elif kind.startswith("caterpillar"):
        par = parents("caterpillar", n, rng)
    elif kind.startswith("broom"):
        par = parents("broom", n, rng)
    elif kind == "k3_same":
        par = parents("k_ary", n, rng, k=3)
    else:
        par = parents("random", n, rng, deep_percent=[50, 30, 95][seed % 3])
    if kind.endswith("relabel") or kind.endswith("relabel_many"):
        par = relabel(rng, par, True)
    if kind.endswith("_same"):
        a = colors_same(n, rng)
    elif kind == "path_alt2":
        a = colors_alternate(n, 2)
    elif kind == "path_alt3":
        a = colors_alternate(n, 3)
    elif kind == "binary_leaves":
        a = colors_leaves_inner(par)
    elif kind == "broom_parity":
        a = colors_depth_parity(par)
    elif kind == "star_pairs":
        a = colors_pairs_star(rng, n)
    elif kind == "caterpillar_pairs":
        a = colors_pairs_caterpillar(rng, n)
    elif kind in ("random_many", "path_many"):
        a = colors_random(rng, n, n)
    elif kind == "binary_relabel_many":
        a = colors_random(rng, n, max(1, n // 4))
    elif kind == "binary_ten":
        a = colors_random(rng, n, 10)
    else:  # random_deep2
        a = colors_random(rng, n, 2)
    write_case(n, a, edges(par))


def case_small(seed: int, rng: Rng) -> None:
    """愚直解 (部分集合を全部試す) が解ける小さい入力。"""
    n = 1 + rng.uniform(16)
    shape = ["path", "star", "binary", "random", "broom", "caterpillar"][rng.uniform(6)]
    par = parents(shape, n, rng, deep_percent=rng.uniform(101))
    if rng.uniform(2):
        par = relabel(rng, par, True)
    mode = rng.uniform(4)
    if mode == 0:
        a = colors_random(rng, n, n)
    elif mode == 1:
        a = colors_random(rng, n, min(n, 1 + rng.uniform(3)))
    elif mode == 2:
        a = colors_same(n, rng)
    else:
        a = colors_alternate(n, 1 + rng.uniform(max(1, min(n, 4))))
    write_case(n, a, edges(par))


def main() -> None:
    seed = int(sys.argv[1])
    rng = Rng(seed)
    if seed >= 1000:
        case_small(seed, rng)
        return
    if seed == 0:
        write_case(3, [1, 2, 1], [(0, 1), (1, 2)])
        return
    if seed == 1:
        write_case(5, [2, 2, 1, 1, 1], [(1, 4), (2, 3), (0, 2), (0, 4)])
        return
    if seed == 2:
        a = [5, 3, 5, 1, 1, 4, 4, 4, 2, 5, 5, 4, 4, 2, 5]
        es = [(3, 13), (4, 10), (7, 11), (8, 9), (2, 10), (2, 14), (5, 11), (5, 6), (6, 13), (12, 13), (9, 14), (9, 13), (1, 13), (1, 15)]
        write_case(15, a, [(u - 1, v - 1) for u, v in es])
        return
    if seed == 3:
        write_case(1, [1], [])
        return
    if seed == 4:
        write_case(2, [1, 1], [(0, 1)])
        return
    if seed == 5:
        write_case(2, [1, 2], [(0, 1)])
        return
    case_big(seed, rng)


if __name__ == "__main__":
    main()
