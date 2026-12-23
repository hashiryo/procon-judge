"""abc221-g (Jumping sequence) の入力を作る。N A B と D_1, ..., D_N を出す。

(x + y, x - y) で見ると、1 回の跳びはどちらの座標も D だけ増減し、増減は別々に選べる。合計を S とすると、
(S + A + B) / 2 と (S + A - B) / 2 の両方が部分和として作れるとき (偶奇が合わなければ No) に着ける。
seed が 0 から count - 1 までは本番のケース。問題文の例 3 つ、N = 1 で着けるものと着けないもの、|A| + |B| が合計と同じもの、
偶奇が合わないもの、遠すぎるもの、全部同じ値、全部偶数で奇数の座標、1 から 1800 まで 1 つずつ、6 の倍数に 2 と 3 を混ぜたもの、
N = 2000 のランダムで、着ける点を選んだものと選ばないもの。
seed が 1000 以上なら、跳び方を全部試す愚直解 (brute.cpp) で解ける N <= 7 の入力を出す。
"""

import random
import sys

MAX_N = 2000
MAX_D = 1800
MAX_AB = 3600000


def walk(rng: random.Random, d: list[int], weights: list[int]) -> tuple[int, int]:
    """乱択の跳び方で着く点。"""
    x = y = 0
    for v, (dx, dy) in zip(d, rng.choices([(0, 1), (0, -1), (-1, 0), (1, 0)], weights=weights, k=len(d))):
        x += v * dx
        y += v * dy
    return x, y


def case(seed: int) -> tuple[int, int, list[int]]:
    rng = random.Random(seed)
    if seed >= 1000:
        top = rng.choice([2, 5, 20])
        d = [rng.randint(1, top) for _ in range(rng.randint(1, 7))]
        if rng.random() < 0.6:
            return *walk(rng, d, [1, 1, 1, 1]), d
        r = sum(d) + 1
        return rng.randint(-r, r), rng.randint(-r, r), d
    big = [rng.randint(1, MAX_D) for _ in range(MAX_N)]
    even = [2 * rng.randint(1, MAX_D // 2) for _ in range(MAX_N)]
    distinct = rng.sample(range(1, MAX_D + 1), MAX_D)
    sixes = [6 * rng.randint(1, MAX_D // 6) for _ in range(MAX_N - 2)] + [2, 3]
    plans = [
        lambda: (2, -2, [1, 2, 3]),
        lambda: (1, 0, [1, 6]),
        lambda: (-7, 3, [2, 1, 4, 3, 5]),
        lambda: (0, MAX_D, [MAX_D]),
        lambda: (1, MAX_D, [MAX_D]),
        lambda: (sum(big), 0, big),
        lambda: (0, -MAX_AB, [MAX_D] * MAX_N),
        lambda: (sum(big) // 2, sum(big) // 2 - (0 if sum(big) % 2 else 1), big),
        lambda: (MAX_AB, MAX_AB, big),
        lambda: (MAX_D, 0, [MAX_D] * (MAX_N - 1)),
        lambda: (3, 3 + 2 * (sum(even) // 4 % 2), even),
        lambda: (*walk(rng, distinct, [1, 1, 1, 1]), distinct),
        lambda: (*walk(rng, distinct, [5, 1, 1, 9]), distinct),
        lambda: (*walk(rng, sixes, [1, 2, 3, 4]), sixes),
        lambda: (1, 0, sixes) if sum(sixes) % 2 else (2, 0, sixes),
        lambda: (*walk(rng, big, [1, 1, 1, 1]), big),
        lambda: (*walk(rng, big, [1, 0, 0, 30]), big),
        lambda: (*walk(rng, big, [7, 1, 2, 1]), big),
    ]
    return plans[seed]()


def main() -> None:
    a, b, d = case(int(sys.argv[1]))
    assert 1 <= len(d) <= MAX_N and abs(a) <= MAX_AB and abs(b) <= MAX_AB and all(1 <= x <= MAX_D for x in d)
    print(len(d), a, b)
    print(*d)


main()
