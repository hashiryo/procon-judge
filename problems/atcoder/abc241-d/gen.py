"""abc241-d (Sequence Query) の入力を作る。Q と Q 行のクエリ (1 x、2 x k、3 x k) を出す。

seed が 0 から count - 1 までは本番のケース。例、角のケース、Q = 2 * 10^5 の大きなケースを並べる。
大きなケースは、種類と値の分布を変えて、追加と質問の割合、重複の多さ、値の大きさ、順序を振る。
seed が 1000 以上なら、クエリごとに数列を走査して数える愚直解で解ける小さいケースを出す (pj testdata crosscheck 用)。
2000 以上なら、同じ愚直解でまだ解ける 3000 クエリまでのケースを出す。
"""

import random
import sys

MAX_Q = 2 * 10**5
MAX_X = 10**18
MAX_K = 5

# 例 1。
SAMPLES = [
    [(1, 20), (1, 10), (1, 30), (1, 20), (3, 15, 1), (3, 15, 2), (3, 15, 3), (3, 15, 4), (2, 100, 5), (1, 1), (2, 100, 5)],
]

# 角のケース。Q は小さい。
FIXED = [
    [(1, 1)],  # 追加だけなので出力は 0 行
    [(2, 1, 1), (3, 1, 1), (2, MAX_X, 5), (3, MAX_X, 5)],  # 空の数列
    [(1, 1), (2, 1, 1), (2, 1, 2), (3, 1, 1), (3, 1, 2)],  # 要素が 1 個
    [(1, MAX_X), (1, 1), (2, 1, 1), (3, 1, 1), (3, 1, 2), (2, MAX_X, 2), (2, MAX_X, 3), (3, MAX_X, 1)],  # 値の端
    [(1, 7)] * 7 + [(2, 7, k) for k in range(1, 6)] + [(3, 7, k) for k in range(1, 6)] + [(2, 6, 1), (3, 8, 1)],  # 同じ値の重複
    [(1, 5)] * 5 + [(2, 5, 5), (3, 5, 5), (2, 4, 1), (3, 6, 1)],  # ちょうど 5 個
    [(1, i) for i in range(1, 11)] + [(2, i, k) for i in range(1, 12) for k in (1, 5)] + [(3, i, k) for i in range(1, 12) for k in (1, 5)],
    [(1, MAX_X - i) for i in range(5)] + [(2, MAX_X, k) for k in range(1, 6)] + [(3, 1, k) for k in range(1, 6)],
    [q for i in range(1, 21) for q in ((1, i * 100), (2, i * 100 - 1, 1), (3, i * 50 + 25, 5))],  # 追加と質問を交互に
]

# 本番の大きいケースの作り方。名前で分ける。
PLANS = [
    "mix_max",  # 一様な乱数
    "mix_small",  # 値が 1 から 10。重複が多い
    "mix_range",  # 値が 1 から Q。重複がそこそこある
    "inserts_then_queries",  # 前半が追加、後半が質問
    "queries_then_inserts",  # 前半が質問 (ほぼ -1)、後半が追加
    "sorted_inserts",  # 昇順の追加と質問を交互に
    "all_same_max",  # MAX_X だけを追加して、MAX_X のまわりの質問
    "two_values",  # 1 と MAX_X だけを追加
    "many_queries",  # 追加が少なく質問が多い
    "many_inserts",  # 追加が多く質問が少ない
    "alternating",  # 追加、2 の質問、3 の質問の繰り返し
    "queries_k5",  # 質問はすべて k = 5、x は端
    "clustered",  # 値が両端の 1000 個ずつに固まる
    "zigzag",  # 1 と MAX_X を交互に追加し、端で質問する
]


def query(rng: random.Random, t: int, x: int) -> tuple[int, ...]:
    if t == 1:
        return (1, x)
    return (t, x, rng.randint(1, MAX_K))


def make_plan(name: str, rng: random.Random) -> list[tuple[int, ...]]:
    qs: list[tuple[int, ...]] = []
    if name == "mix_max":
        for _ in range(MAX_Q):
            t = rng.randrange(3)
            qs.append(query(rng, 1 if t == 0 else (2 if t == 1 else 3), rng.randint(1, MAX_X)))
    elif name == "mix_small":
        for _ in range(MAX_Q):
            t = rng.randrange(3)
            qs.append(query(rng, 1 if t == 0 else (2 if t == 1 else 3), rng.randint(1, 10)))
    elif name == "mix_range":
        for _ in range(MAX_Q):
            t = rng.randrange(3)
            qs.append(query(rng, 1 if t == 0 else (2 if t == 1 else 3), rng.randint(1, MAX_Q)))
    elif name == "inserts_then_queries":
        for _ in range(MAX_Q // 2):
            qs.append((1, rng.randint(1, MAX_X)))
        for _ in range(MAX_Q - MAX_Q // 2):
            qs.append(query(rng, rng.choice((2, 3)), rng.randint(1, MAX_X)))
    elif name == "queries_then_inserts":
        for _ in range(MAX_Q // 2):
            qs.append(query(rng, rng.choice((2, 3)), rng.randint(1, MAX_X)))
        for _ in range(MAX_Q - MAX_Q // 2):
            qs.append((1, rng.randint(1, MAX_X)))
    elif name == "sorted_inserts":
        x = 1
        for i in range(MAX_Q):
            if i % 2 == 0:
                qs.append((1, x))
                x += rng.randint(1, 10**13)
                if x > MAX_X:
                    x = MAX_X
            else:
                qs.append(query(rng, rng.choice((2, 3)), rng.randint(1, MAX_X)))
    elif name == "all_same_max":
        for _ in range(MAX_Q // 2):
            qs.append((1, MAX_X))
        for _ in range(MAX_Q - MAX_Q // 2):
            t = rng.choice((2, 3))
            qs.append((t, MAX_X if t == 2 else 1, rng.randint(1, MAX_K)))
    elif name == "two_values":
        for _ in range(MAX_Q):
            t = rng.randrange(3)
            if t == 0:
                qs.append((1, rng.choice((1, MAX_X))))
            else:
                qs.append(query(rng, t, rng.randint(1, MAX_X)))
    elif name == "many_queries":
        for _ in range(1000):
            qs.append((1, rng.randint(1, MAX_X)))
        for _ in range(MAX_Q - 1000):
            qs.append(query(rng, rng.choice((2, 3)), rng.randint(1, MAX_X)))
    elif name == "many_inserts":
        for _ in range(MAX_Q - 1000):
            qs.append((1, rng.randint(1, MAX_X)))
        for _ in range(1000):
            qs.append(query(rng, rng.choice((2, 3)), rng.randint(1, MAX_X)))
    elif name == "alternating":
        for i in range(MAX_Q // 3):
            qs.append((1, rng.randint(1, MAX_X)))
            qs.append((2, rng.randint(1, MAX_X), rng.randint(1, MAX_K)))
            qs.append((3, rng.randint(1, MAX_X), rng.randint(1, MAX_K)))
        while len(qs) < MAX_Q:
            qs.append((1, rng.randint(1, MAX_X)))
    elif name == "queries_k5":
        for _ in range(MAX_Q // 2):
            qs.append((1, rng.randint(1, MAX_X)))
        for i in range(MAX_Q - MAX_Q // 2):
            if i % 2 == 0:
                qs.append((2, MAX_X, MAX_K))
            else:
                qs.append((3, 1, MAX_K))
    elif name == "clustered":
        for _ in range(MAX_Q):
            t = rng.randrange(3)
            if rng.random() < 0.5:
                x = rng.randint(1, 1000)
            else:
                x = rng.randint(MAX_X - 1000, MAX_X)
            qs.append(query(rng, 1 if t == 0 else (2 if t == 1 else 3), x))
    elif name == "zigzag":
        for i in range(MAX_Q):
            if i % 2 == 0:
                qs.append((1, 1 if (i // 2) % 2 == 0 else MAX_X))
            elif i % 4 == 1:
                qs.append((2, 1 if rng.random() < 0.5 else MAX_X, rng.randint(1, MAX_K)))
            else:
                qs.append((3, 1 if rng.random() < 0.5 else MAX_X, rng.randint(1, MAX_K)))
    else:
        raise AssertionError(name)
    return qs


def small_case(seed: int, rng: random.Random) -> list[tuple[int, ...]]:
    if seed >= 2000:
        qn, hi = rng.randint(1, 3000), 500
    else:
        qn, hi = rng.randint(1, 300), 15
    qs = []
    for _ in range(qn):
        t = rng.randrange(3)
        qs.append(query(rng, 1 if t == 0 else (2 if t == 1 else 3), rng.randint(1, hi)))
    return qs


def case_for(seed: int, rng: random.Random) -> list[tuple[int, ...]]:
    if seed >= 1000:
        return small_case(seed, rng)
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        return FIXED[seed]
    return make_plan(PLANS[seed - len(FIXED)], rng)


def main() -> None:
    seed = int(sys.argv[1])
    qs = case_for(seed, random.Random(seed))
    assert 1 <= len(qs) <= MAX_Q
    lines = [str(len(qs))]
    for q in qs:
        assert q[0] in (1, 2, 3) and 1 <= q[1] <= MAX_X
        if q[0] == 1:
            assert len(q) == 2
            lines.append(f"1 {q[1]}")
        else:
            assert len(q) == 3 and 1 <= q[2] <= MAX_K
            lines.append(f"{q[0]} {q[1]} {q[2]}")
    sys.stdout.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
