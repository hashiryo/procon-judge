#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""ojuz/BOI20_joker の入力を作る。1 行目に n, m, q、続けて m 本の辺 (u, v)、q 個の問い (l, r) を出す。

辺は 1 始まりの頂点番号で、u != v、同じ 2 頂点の組に辺は高々 1 本。問いは 1 <= l <= r <= m で、
辺 l から r までを除いた残りに奇閉路があるかを聞く。制約は n, m, q <= 2 * 10^5。

seed 0 から 13 は本番のケース。
  0 は問題文の例。1 は三角形と尾。2 は道 (木) で、答えはすべて NO。3 は偶閉路で、答えはすべて NO。
  4 は三角形 2 つが頂点を共有する形。5 は辺が 1 本だけの形。6 は星と葉どうしの辺で、最後の 1 本を
  除いたときだけ奇閉路が残る形。7 は小さな乱択で、l = r の問いが多い形。
  8 は制約いっぱいの疎な乱択。9 は制約いっぱいで、道の途中から後ろに三角形を並べた形。
  10 は制約いっぱいの二部グラフ (K の辺を 2 * 10^5 本まで) で、答えはすべて NO。
  11 は制約いっぱいで、最初の 3 本が三角形の形。12 は頂点が少なくて辺が多い形。
  13 は制約いっぱいで、問いを両端と l = r に寄せた形。
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さな入力 (n は 2 から 8、辺は 10 本まで、問いは 12 個まで)。
"""
import random
import sys

MAXN = 2 * 10**5
MAXM = 2 * 10**5
MAXQ = 2 * 10**5


def emit(n: int, edges: list[tuple[int, int]], queries: list[tuple[int, int]]) -> None:
    m = len(edges)
    q = len(queries)
    assert 1 <= n <= MAXN
    assert 1 <= m <= MAXM
    assert 1 <= q <= MAXQ
    seen = set()
    for u, v in edges:
        assert 1 <= u <= n and 1 <= v <= n and u != v
        a, b = (u, v) if u < v else (v, u)
        assert (a, b) not in seen
        seen.add((a, b))
    for l, r in queries:
        assert 1 <= l <= r <= m
    lines = [f"{n} {m} {q}"]
    lines += [f"{u} {v}" for u, v in edges]
    lines += [f"{l} {r}" for l, r in queries]
    print("\n".join(lines))


def random_edges(n: int, m: int, rng: random.Random, forbid: set[tuple[int, int]] = set()) -> list[tuple[int, int]]:
    """相異なる辺を m 本。組の数が少なければ全列挙から標本を取り、多ければ組を引いて重複を捨てる。"""
    pairs = n * (n - 1) // 2 - len(forbid)
    assert m <= pairs
    if pairs <= 2_000_000:
        all_pairs = [(u, v) for u in range(1, n + 1) for v in range(u + 1, n + 1) if (u, v) not in forbid]
        return rng.sample(all_pairs, m)
    seen: set[tuple[int, int]] = set()
    while len(seen) < m:
        u = rng.randrange(1, n + 1)
        v = rng.randrange(1, n + 1)
        if u == v:
            continue
        if u > v:
            u, v = v, u
        if (u, v) in forbid:
            continue
        seen.add((u, v))
    lst = list(seen)
    rng.shuffle(lst)
    return lst


def random_queries(m: int, q: int, rng: random.Random) -> list[tuple[int, int]]:
    qs = []
    for _ in range(q):
        l = rng.randint(1, m)
        r = rng.randint(1, m)
        if l > r:
            l, r = r, l
        qs.append((l, r))
    return qs


def build(seed: int) -> None:
    rng = random.Random(seed)
    if seed == 0:
        # 問題文の例。
        n = 6
        edges = [(1, 3), (1, 5), (1, 6), (2, 5), (2, 6), (3, 4), (3, 5), (5, 6)]
        queries = [(4, 8), (4, 7)]
        emit(n, edges, queries)
    elif seed == 1:
        # 三角形と尾。
        n = 5
        edges = [(1, 2), (2, 3), (1, 3), (3, 4), (4, 5)]
        queries = [(3, 3), (1, 3), (2, 2), (3, 5), (1, 5), (1, 1)]
        emit(n, edges, queries)
    elif seed == 2:
        # 道 (木)。答えはすべて NO。
        n = 8
        edges = [(i, i + 1) for i in range(1, n)]
        queries = [(1, 7), (1, 1), (7, 7), (4, 7), (3, 5), (2, 6)]
        emit(n, edges, queries)
    elif seed == 3:
        # 偶閉路。答えはすべて NO。
        n = 6
        edges = [(i, i % 6 + 1) for i in range(1, 7)]
        queries = [(1, 6), (2, 5), (1, 1), (3, 6), (6, 6), (2, 4)]
        emit(n, edges, queries)
    elif seed == 4:
        # 三角形 2 つが頂点 3 を共有する。
        n = 5
        edges = [(1, 2), (2, 3), (1, 3), (3, 4), (4, 5), (3, 5)]
        queries = [(3, 3), (1, 3), (6, 6), (4, 6), (1, 6), (2, 4)]
        emit(n, edges, queries)
    elif seed == 5:
        # 辺が 1 本だけ。
        n = 2
        edges = [(1, 2)]
        queries = [(1, 1), (1, 1)]
        emit(n, edges, queries)
    elif seed == 6:
        # 星と、葉どうしの辺 1 本。最後の辺だけが奇閉路を作る。
        n = 6
        edges = [(1, 2), (1, 3), (1, 4), (1, 5), (1, 6), (2, 3)]
        queries = [(6, 6), (1, 6), (1, 5), (5, 5), (2, 2), (1, 1)]
        emit(n, edges, queries)
    elif seed == 7:
        # 小さな乱択。l = r の問いが多い。
        n = 10
        m = 20
        edges = random_edges(n, m, rng)
        queries = []
        for _ in range(30):
            if rng.random() < 0.7:
                x = rng.randint(1, m)
                queries.append((x, x))
            else:
                queries += random_queries(m, 1, rng)
        emit(n, edges, queries)
    elif seed == 8:
        # 制約いっぱいの疎な乱択。
        n = MAXN
        m = MAXM
        q = MAXQ
        edges = random_edges(n, m, rng)
        queries = random_queries(m, q, rng)
        emit(n, edges, queries)
    elif seed == 9:
        # 道の途中から後ろに三角形を並べる。最後の三角形を除くまで奇閉路が残る。
        n = MAXN
        path = 199_000
        edges = [(i, i + 1) for i in range(1, path + 1)]
        for i in range(150_000, 150_999):
            edges.append((i, i + 2))
        queries = random_queries(len(edges), MAXQ, rng)
        emit(n, edges, queries)
    elif seed == 10:
        # 二部グラフ (K_{450,445} の辺を 2 * 10^5 本まで)。答えはすべて NO。
        a, b = 450, 445
        n = a + b
        edges = []
        for i in range(1, a + 1):
            for j in range(1, b + 1):
                edges.append((i, a + j))
                if len(edges) == MAXM:
                    break
            if len(edges) == MAXM:
                break
        queries = random_queries(len(edges), MAXQ, rng)
        emit(n, edges, queries)
    elif seed == 11:
        # 最初の 3 本が三角形。l が 4 以上だと、どの r でも奇閉路が残る。
        n = 1000
        m = MAXM
        head = {(1, 2), (1, 3), (2, 3)}
        edges = [(1, 2), (2, 3), (1, 3)] + random_edges(n, m - 3, rng, forbid=head)
        queries = random_queries(m, MAXQ, rng)
        emit(n, edges, queries)
    elif seed == 12:
        # 頂点が少なくて辺が多い形。
        n = 700
        m = MAXM
        edges = random_edges(n, m, rng)
        queries = random_queries(m, MAXQ, rng)
        emit(n, edges, queries)
    elif seed == 13:
        # 問いを両端と l = r に寄せる。
        n = MAXN
        m = MAXM
        edges = random_edges(n, m, rng)
        queries = [(1, m), (1, 1), (m, m), (1, m // 2), (m // 2, m), (m // 2, m // 2)]
        for _ in range(MAXQ - len(queries)):
            x = rng.randint(1, m)
            queries.append((x, x))
        emit(n, edges, queries)
    else:
        # 愚直解が解ける小さな乱択。
        n = rng.randint(2, 8)
        m = rng.randint(1, min(10, n * (n - 1) // 2))
        edges = random_edges(n, m, rng)
        q = rng.randint(1, 12)
        queries = random_queries(m, q, rng)
        emit(n, edges, queries)


if __name__ == "__main__":
    build(int(sys.argv[1]))
