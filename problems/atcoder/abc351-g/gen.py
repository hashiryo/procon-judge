"""abc351-g (Hash on Tree) の入力を作る。N Q、p_2..p_N、A_1..A_N、クエリ (v x) を Q 行。

seed が 0 から count - 1 までは本番のケース。例、角 (N が最小、A が全部 0 や法 - 1)、
制約いっぱいのランダム、遅くなりやすい形 (道、星、二分木、毛虫、房) を並べる。
seed が 1000 以上なら、各クエリのあとに根から DP をやり直す愚直解で解ける小さな入力を出す
(pj testdata crosscheck 用)。N と Q は 30 まで。
"""

import random
import sys

MOD = 998244353
MAXN = 200000
MAXQ = 200000


def parents_path(n: int) -> list[int]:
    return [i - 1 for i in range(1, n)]  # p_i = i - 1 (1-indexed)


def parents_star(n: int) -> list[int]:
    return [0] * (n - 1)  # p_i = 1


def parents_binary(n: int) -> list[int]:
    return [(i + 1) // 2 - 1 for i in range(1, n)]  # p_i = floor(i / 2)


def parents_ternary(n: int) -> list[int]:
    return [(i + 2) // 3 - 1 for i in range(1, n)]


def parents_caterpillar(n: int) -> list[int]:
    # 道の各頂点に葉を 1 枚ずつぶら下げる。前半 (約 N/2) が道、後半が葉。
    m = max(2, n // 2)
    ps = []
    for i in range(1, n):
        if i < m:
            ps.append(i - 1)
        else:
            ps.append(i - m)
    return ps


def parents_broom(n: int) -> list[int]:
    # 道の先に葉をまとめて付ける (最後の 1 頂点に多くの子)。
    m = max(2, n // 3)
    ps = []
    for i in range(1, n):
        ps.append(i - 1 if i < m else m - 1)
    return ps


def parents_random(rng: random.Random, n: int, deep: float) -> list[int]:
    # 深い形と浅い形を混ぜる。deep の割合で p_i = i - 1 にする。
    ps = []
    for i in range(1, n):
        ps.append(i - 1 if rng.random() < deep else rng.randrange(i))
    return ps


def make_queries(rng: random.Random, n: int, q: int, mode: str) -> list[tuple[int, int]]:
    qs = []
    if mode == "same":
        v = rng.randrange(1, n + 1)
        for _ in range(q):
            qs.append((v, rng.randrange(MOD)))
    elif mode == "ends":
        for _ in range(q):
            v = rng.choice([1, n])
            qs.append((v, rng.choice([0, 1, MOD - 1, rng.randrange(MOD)])))
    else:
        for i in range(q):
            if i % 5 == 0:
                v = 1 if i % 10 == 0 else n
            else:
                v = rng.randrange(1, n + 1)
            x = rng.choice([0, 1, MOD - 1, rng.randrange(MOD), rng.randrange(MOD)])
            qs.append((v, x))
    return qs


def values(rng: random.Random, n: int, mode: str) -> list[int]:
    if mode == "zero":
        return [0] * n
    if mode == "max":
        return [MOD - 1] * n
    if mode == "one":
        return [1] * n
    if mode == "small":
        return [rng.randrange(4) for _ in range(n)]
    return [rng.randrange(MOD) for _ in range(n)]


def write_case(n: int, ps: list[int], a: list[int], qs: list[tuple[int, int]]) -> None:
    assert len(ps) == n - 1 and all(0 <= p < i for i, p in enumerate(ps, 1)), "p_i は 1 <= p_i < i"
    assert all(0 <= x < MOD for x in a) and all(1 <= v <= n and 0 <= x < MOD for v, x in qs)
    out = [f"{n} {len(qs)}", " ".join(str(p + 1) for p in ps), " ".join(map(str, a))]
    out += [f"{v} {x}" for v, x in qs]
    sys.stdout.write("\n".join(out) + "\n")


# (形, 値, 問いの作り方)。seed の順に並べる。
BIG = [
    ("path", "rand", "rand"),
    ("star", "rand", "rand"),
    ("binary", "rand", "rand"),
    ("caterpillar", "rand", "rand"),
    ("random", "rand", "rand"),
    ("broom", "rand", "ends"),
    ("path", "max", "same"),
    ("star", "zero", "ends"),
    ("binary", "small", "rand"),
    ("random", "one", "rand"),
    ("ternary", "rand", "rand"),
    ("random", "zero", "same"),
]


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        # 愚直解で解ける小さな入力。形も値も問いも乱択で、0 と法 - 1 を混ぜる。
        n = rng.randint(2, 30)
        q = rng.randint(1, 30)
        shape = rng.randrange(4)
        if shape == 0:
            ps = parents_path(n)
        elif shape == 1:
            ps = parents_star(n)
        elif shape == 2:
            ps = parents_binary(n)
        else:
            ps = parents_random(rng, n, 0.5)
        a = values(rng, n, "small")
        qs = make_queries(rng, n, q, "rand")
        write_case(n, ps, a, qs)
        return

    if seed == 0:
        # 問題文の例 1。
        write_case(3, [0, 0], [3, 5, 1], [(3, 4), (2, 1)])
        return
    if seed == 1:
        write_case(2, [0], [0, MOD - 1], [(1, 0), (2, 0), (1, MOD - 1)])
        return
    if seed == 2:
        write_case(2, [0], [1, 1], [(2, 1), (1, 2), (2, 3), (1, 0), (2, MOD - 1)])
        return

    kind, vmode, qmode = BIG[(seed - 3) % len(BIG)]
    n = MAXN if seed % 3 else rng.randint(MAXN // 2, MAXN)
    if seed in (3, 4, 5, 6):
        n = MAXN
    q = MAXQ if seed % 2 else rng.randint(MAXQ // 2, MAXQ)
    if kind == "path":
        ps = parents_path(n)
    elif kind == "star":
        ps = parents_star(n)
    elif kind == "binary":
        ps = parents_binary(n)
    elif kind == "ternary":
        ps = parents_ternary(n)
    elif kind == "caterpillar":
        ps = parents_caterpillar(n)
    elif kind == "broom":
        ps = parents_broom(n)
    else:
        ps = parents_random(rng, n, [0.0, 0.3, 0.7, 0.95][seed % 4])
    a = values(rng, n, vmode)
    qs = make_queries(rng, n, q, qmode)
    write_case(n, ps, a, qs)


if __name__ == "__main__":
    main()
