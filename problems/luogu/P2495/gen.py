#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""luogu-P2495 ([SDOI2011] 消耗战) の入力を作る。n、n-1 行の u v w、m、クエリ (k と k 個の頂点)。

root は 1 で、各クエリはキーの頂点を 1 から切り離すのに切る辺の重みの和の最小を問う。
制約は n <= 2.5 * 10^5、m <= 5 * 10^5、sum k <= 5 * 10^5、k < n、h_i != 1、w <= 10^5。

seed 0 は問題文の例。1 からは本番のケースで、n = 2 と 3 の角、制約いっぱいの形とクエリを並べる。
木の形は problems/_shared/tree の shapes.py で作り、キーは、全体、葉、道の 1 本おき、乱択、
近い 2 頂点などを混ぜる (補助木が大きくなる形と小さくなる形)。

seed 1000 以上は、切る辺を全部試す愚直解 (brute.cpp) が解ける小さな入力 (n <= 11) を出す。
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "_shared" / "tree"))
from shapes import Rng, edges, parents, relabel  # noqa: E402

MAXN = 250000
MAXW = 100000


def shuffled(rng: Rng, xs: list[int]) -> list[int]:
    ys = list(xs)
    for i in range(len(ys) - 1, 0, -1):
        j = rng.uniform(i + 1)
        ys[i], ys[j] = ys[j], ys[i]
    return ys


def weights(rng: Rng, n: int, mode: str) -> list[int]:
    """子の頂点 (1..n-1) に載せる辺の重み。添字 0 は使わない。"""
    w = [0] * n
    for v in range(1, n):
        if mode == "one":
            w[v] = 1
        elif mode == "max":
            w[v] = MAXW
        else:
            w[v] = 1 + rng.uniform(MAXW)
    return w


def leaves(par: list[int]) -> list[int]:
    hc = [False] * len(par)
    for v in range(1, len(par)):
        hc[par[v]] = True
    return [v for v in range(len(par)) if not hc[v]]


def queries_all(rng: Rng, n: int, m: int) -> list[list[int]]:
    """毎回、1 以外の全部 (k = n - 1)。"""
    return [list(range(1, n)) for _ in range(m)]


def queries_leaves(rng: Rng, par: list[int], m: int) -> list[list[int]]:
    lv = leaves(par)
    m = max(1, min(m, 500000 // max(1, len(lv))))  # sum k を 5 * 10^5 以下に
    return [list(lv) for _ in range(m)]


def queries_random(rng: Rng, n: int, m: int, k: int) -> list[list[int]]:
    out = []
    for _ in range(m):
        if k >= n - 1:
            out.append(list(range(1, n)))
            continue
        vs = list(range(1, n))
        pick = set()
        while len(pick) < k:
            pick.add(vs[rng.uniform(len(vs))])
        out.append(list(pick))
    return out


def queries_single(rng: Rng, n: int, m: int) -> list[list[int]]:
    return [[1 + rng.uniform(n - 1)] for _ in range(m)]


def queries_pairs(rng: Rng, par: list[int], m: int) -> list[list[int]]:
    """近い 2 頂点 (深さ 2 以上の頂点と、その親。補助木が小さい)。"""
    deep = [v for v in range(1, len(par)) if par[v] != 0]
    if not deep:
        deep = list(range(1, len(par)))
    out = []
    for _ in range(m):
        v = deep[rng.uniform(len(deep))]
        out.append([v, par[v]] if par[v] != 0 else [v])
    return out


def queries_alternate(rng: Rng, n: int, m: int) -> list[list[int]]:
    """道の 1 本おき (補助木が n - 1 個)。"""
    return [list(range(1, n, 2)) for _ in range(m)]


def write_case(n: int, par: list[int], w: list[int], qs: list[list[int]]) -> None:
    assert 2 <= n <= MAXN
    assert len(par) == n and par[0] == -1 and all(0 <= par[v] < n for v in range(1, n))
    # 根を 0 にした木であること (親をたどると根に着く)。閉路が無いことを 1 回の走査で見る。
    state = [2] + [0] * (n - 1)  # 0 は未処理、1 は処理中、2 は根に着くと分かった
    for v in range(1, n):
        x, path = v, []
        while state[x] == 0:
            state[x] = 1
            path.append(x)
            x = par[x]
        assert state[x] == 2, "親をたどると閉じる"
        for y in path:
            state[y] = 2
    assert all(1 <= w[v] <= MAXW for v in range(1, n))
    assert 1 <= len(qs) <= 500000
    total = 0
    for q in qs:
        assert 1 <= len(q) < n
        assert len(set(q)) == len(q), "同じクエリに同じ頂点"
        assert all(1 <= v < n for v in q), "キーは 2..n"
        total += len(q)
    assert total <= 500000, "sum k"
    es = edges(par)
    out = [str(n)]
    out += [f"{u + 1} {v + 1} {w[v]}" for u, v in es]
    out.append(str(len(qs)))
    out += [f"{len(q)} " + " ".join(str(v + 1) for v in q) for q in qs]
    sys.stdout.write("\n".join(out) + "\n")


def case_big(seed: int, rng: Rng) -> None:
    n = MAXN
    kind = (
        "path_all",
        "star_single",
        "binary_random",
        "random_random",
        "path_one_all",
        "star_max_all",
        "caterpillar_leaves",
        "broom_random",
        "binary_leaves",
        "path_alternate",
        "random_relabel",
        "path_pairs",
        "caterpillar_pairs",
        "random_single",
        "binary_all",
        "k3_leaves",
    )[(seed - 3) % 16]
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
    elif kind == "k3_leaves":
        par = parents("k_ary", n, rng, k=3)
    else:
        par = parents("random", n, rng, deep_percent=50)
    if kind.endswith("relabel"):
        par = relabel(rng, par, True)
    wmode = "one" if "one" in kind else ("max" if "max" in kind else "rand")
    w = weights(rng, n, wmode)
    if kind.endswith("_all"):
        qs = queries_all(rng, n, 1)
    elif kind.endswith("single"):
        qs = queries_single(rng, n, 500000)
    elif kind.endswith("leaves"):
        qs = queries_leaves(rng, par, 100)
    elif kind.endswith("alternate"):
        qs = queries_alternate(rng, n, 1)
    elif kind.endswith("pairs"):
        qs = queries_pairs(rng, par, 1000)
    elif kind.endswith("random"):
        qs = queries_random(rng, n, 100, n // 50 if "binary" in kind else n // 500)
    else:  # path の all など
        qs = queries_random(rng, n, 1000, 500)
    write_case(n, par, w, qs)


def case_small(seed: int, rng: Rng) -> None:
    """愚直解 (切る辺を全部試す) が解ける小さな入力。"""
    n = 2 + rng.uniform(9)  # 2..11
    shape = ["path", "star", "binary", "random", "caterpillar", "broom"][rng.uniform(6)]
    par = parents(shape, n, rng, deep_percent=rng.uniform(101))
    if rng.uniform(2):
        par = relabel(rng, par, True)
    w = weights(rng, n, ["one", "max", "rand"][rng.uniform(3)])
    m = 1 + rng.uniform(5)
    mode = rng.uniform(3)
    if mode == 0:
        qs = queries_random(rng, n, m, 1 + rng.uniform(n - 1))
    elif mode == 1:
        qs = queries_single(rng, n, m)
    else:
        qs = []
        for _ in range(m):
            vs = shuffled(rng, list(range(1, n)))
            qs.append(vs[: 1 + rng.uniform(min(n - 1, 4))])
    write_case(n, par, w, qs)


def main() -> None:
    seed = int(sys.argv[1])
    rng = Rng(seed)
    if seed >= 1000:
        case_small(seed, rng)
        return
    if seed == 0:
        # 問題文の例。辺は無向なので、根 1 から幅優先で親を決める。
        es = [(1, 5, 13), (1, 9, 6), (2, 1, 19), (2, 4, 8), (2, 3, 91), (5, 6, 8), (7, 5, 4), (7, 8, 31), (10, 7, 9)]
        n = 10
        adj = [[] for _ in range(n)]
        for u, v, c in es:
            adj[u - 1].append((v - 1, c))
            adj[v - 1].append((u - 1, c))
        par = [-1] * n
        w = [0] * n
        st, seen = [0], [False] * n
        seen[0] = True
        while st:
            x = st.pop()
            for y, c in adj[x]:
                if not seen[y]:
                    seen[y] = True
                    par[y] = x
                    w[y] = c
                    st.append(y)
        write_case(n, par, w, [[9, 5], [4, 6, 7, 2], [8, 3, 5]])
        return
    if seed == 1:
        write_case(2, [-1, 0], [0, 7], [[1]])
        return
    if seed == 2:
        write_case(3, [-1, 0, 1], [0, 5, 3], [[1, 2], [2], [1]])
        return
    case_big(seed, rng)


if __name__ == "__main__":
    main()
