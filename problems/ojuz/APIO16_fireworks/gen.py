"""ojuz-APIO16_fireworks (Fireworks) の入力を作る。N M と、N+M-1 行の P_i C_i を出す。

点火点 (頂点 1) から導火線の木が伸び、頂点 N+1 から N+M が火薬。導火線の長さを変えると
1 あたり 1 の費用がかかる。すべての火薬が同じ時刻に爆発するようにする最小費用を出す。
N+M <= 3*10^5、1 <= C_i <= 10^9。頂点 2 から N+M の親 P_i は 1 以上 i 未満で、
火薬は葉、点火点以外の接続点は子を 1 つ以上持つ。

seed が 0 から count - 1 までは本番のケース。例の 1 つ、角のケース、N+M = 3*10^5 のケース。
木は、道、根から星、火薬を道の先にまとめたほうき、ランダムを混ぜ、長さは一様、同じ、
片方だけ長いものを混ぜる。
seed が 1000 以上なら、点火点からの距離を全部試す DP で解ける小さい入力を出す (crosscheck 用)。
"""

import random
import sys

MAX_V = 10**9
MAX_NODES = 3 * 10**5

Case = tuple[int, int, list[tuple[int, int]]]  # N, M, (parent, cost) for nodes 2..N+M

SAMPLES: list[Case] = [
    (4, 6, [(1, 5), (2, 5), (2, 8), (3, 3), (3, 2), (3, 3), (2, 9), (4, 4), (4, 3)]),
]
# 角のケース。N = 1 の火薬 1 個と 2 個、道、根から星。
FIXED: list[Case] = [
    (1, 1, [(1, 7)]),
    (1, 2, [(1, 1), (1, 2)]),
    (3, 1, [(1, 2), (2, 3), (3, 4)]),
    (1, 5, [(1, 1), (1, 2), (1, 3), (1, 4), (1, 5)]),
    (2, 2, [(1, 1), (2, 10), (2, 10)]),
]
# (木の作り方, 長さの作り方, N, M)。角のケースのあとに並べる。
PLANS = [
    ("broom", "uniform", 10**5, 2 * 10**5),
    ("path", "uniform", 10**5, 2 * 10**5),
    ("star", "uniform", 1, 300000 - 1),
    ("random", "uniform", 10**5, 2 * 10**5),
    ("broom", "same", 10**5, 2 * 10**5),
    ("path", "mixed", 10**5, 2 * 10**5),
    ("star", "mixed", 99999, 200001),
    ("broom", "uniform", 1000, 1000),
]
COUNT = len(SAMPLES) + len(FIXED) + len(PLANS)


def make_case(rng: random.Random, how: str, how_c: str, n: int, m: int) -> Case:
    # 接続点 1..N の木を作る。子のいない接続点には火薬を 1 つずつ付ける。
    half = min(max(2, n // 2), 50000)
    jparent = [0] * (n + 1)
    for i in range(2, n + 1):
        if how == "path":
            jparent[i] = i - 1
        elif how == "star":
            jparent[i] = 1
        elif how == "broom":
            jparent[i] = i - 1 if i <= half else half
        else:
            assert how == "random"
            jparent[i] = rng.randint(1, i - 1)
    children = [0] * (n + 1)
    for i in range(2, n + 1):
        children[jparent[i]] += 1
    childless = [i for i in range(1, n + 1) if children[i] == 0]
    if len(childless) > m:
        raise AssertionError("火薬が足りません")
    parents: list[int] = [0] * (n + m + 1)
    for i in range(2, n + 1):
        parents[i] = jparent[i]
    # 子のいない接続点に火薬を 1 つずつ付け、残りは接続点にランダムに付ける。
    for k, v in enumerate(childless):
        parents[n + 1 + k] = v
    for j in range(n + 1 + len(childless), n + m + 1):
        parents[j] = rng.randint(1, n)
    cost = [0] * (n + m + 1)
    c0 = rng.randint(1, MAX_V)
    for i in range(2, n + m + 1):
        if how_c == "uniform":
            cost[i] = rng.randint(1, MAX_V)
        elif how_c == "same":
            cost[i] = c0
        else:
            assert how_c == "mixed"
            cost[i] = rng.choice([1, MAX_V, MAX_V // 2, rng.randint(1, 10)])
    return n, m, [(parents[i], cost[i]) for i in range(2, n + m + 1)]


def small_case(rng: random.Random) -> Case:
    """点火点からの距離を全部試す DP で解ける大きさ。N+M <= 8、長さは 5 まで。"""
    n = rng.randint(1, 4)
    m = rng.randint(1, 8 - n)
    # 木は、道か、子のいない接続点に火薬を付けたもの。
    jparent = [0, 0] + [rng.randint(1, i - 1) if rng.random() < 0.5 else i - 1 for i in range(2, n + 1)]
    children = [0] * (n + 1)
    for i in range(2, n + 1):
        children[jparent[i]] += 1
    childless = [i for i in range(1, n + 1) if children[i] == 0]
    if len(childless) > m:
        return small_case(rng)
    parents = [0] * (n + m + 1)
    for i in range(2, n + 1):
        parents[i] = jparent[i]
    for k, v in enumerate(childless):
        parents[n + 1 + k] = v
    for j in range(n + 1 + len(childless), n + m + 1):
        parents[j] = rng.randint(1, n)
    cost = [0] * (n + m + 1)
    for i in range(2, n + m + 1):
        cost[i] = rng.randint(1, 5)
    return n, m, [(parents[i], cost[i]) for i in range(2, n + m + 1)]


def case_for(seed: int, rng: random.Random) -> Case:
    if seed >= 1000:
        return small_case(rng)
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    if seed < len(SAMPLES) + len(FIXED):
        return FIXED[seed - len(SAMPLES)]
    how, how_c, n, m = PLANS[seed - len(SAMPLES) - len(FIXED)]
    return make_case(rng, how, how_c, n, m)


def main() -> None:
    seed = int(sys.argv[1])
    n, m, rows = case_for(seed, random.Random(seed))
    assert 1 <= n and 1 <= m and n + m <= MAX_NODES
    assert len(rows) == n + m - 1
    assert all(1 <= p <= n + m and 1 <= c <= MAX_V for p, c in rows)
    for i, (p, _) in enumerate(rows, start=2):
        assert 1 <= p < i
    out = [f"{n} {m}"] + [f"{p} {c}" for p, c in rows]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
