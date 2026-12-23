#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/subset-sum の入力を作る。n q、a_1, ..., a_n、問い x_1, ..., x_q を出す。

seed 0 から 15 は本番のケース。
  0: 例 (3, 5, 6 に、0 から 14 まで全部を聞く)
  1: n = 1
  2: n = 10^6 で、値は 1 か 2
  3: n = 10^6 で、値は 1 から 40
  4: n = 10000 で、値は 5000 以下
  5: 1 から 7000 まで 1 つずつ (混ぜた順)
  6: 5 と同じ値を、小さい順に並べたもの
  7: n = 100 で、値は 5e5 以下
  8: n = 30 で、値は 1.6e6 以下
  9: n = 1000 で、値は 5e4 以下
  10: 6 の倍数に、6 で割って 2 余る数と 3 余る数を 1 つずつ混ぜたもの
  11: 全部同じ値
  12: 半分が 10 以下、半分が 9000 以上
  13: 2 の冪と、小さい値
  14: n = 300 で、値は 80000 の近く
  15: n = 2000 で、値は 2000 以下 (AGC 020 C の大きさ)
seed 1000 以上は、愚直解と突き合わせる n <= 12 の入力。
"""

import random
import sys

MAX_S = 25000000


def values(seed: int, rng: random.Random) -> list[int]:
    if seed >= 1000:
        top = rng.choice([3, 8, 30, 200])
        k = rng.choice([1, 1, 2, 3])
        return [k * rng.randint(1, top) for _ in range(rng.randint(1, 12))]
    plans = [
        lambda: [3, 5, 6],
        lambda: [7],
        lambda: rng.choices([1, 2], k=1000000),
        lambda: rng.choices(range(1, 41), k=1000000),
        lambda: rng.choices(range(1, 5001), k=9900),
        lambda: rng.sample(range(1, 7001), 7000),
        lambda: list(range(1, 7001)),
        lambda: [rng.randint(1, 500000) for _ in range(95)],
        lambda: [rng.randint(1, 1600000) for _ in range(28)],
        lambda: [rng.randint(1, 50000) for _ in range(960)],
        lambda: [6 * rng.randint(1, 800) for _ in range(5000)] + [6 * 1000 + 2, 6 * 1100 + 3] + [6 * rng.randint(1, 800) for _ in range(4000)],
        lambda: [5000] * 5000,
        lambda: rng.sample([rng.randint(1, 10) for _ in range(2500)] + [rng.randint(9000, 10000) for _ in range(2500)], 5000),
        lambda: rng.sample([2**i for i in range(23)] + [rng.randint(1, 100) for _ in range(100)], 123),
        lambda: [rng.randint(80000, 80300) for _ in range(300)],
        lambda: rng.choices(range(1, 2001), k=2000),
    ]
    return plans[seed]()


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    a = values(seed, rng)
    s = sum(a)
    assert s <= MAX_S and min(a) >= 1 and len(a) <= 1000000
    if s <= 99:
        xs = list(range(s + 1))
    else:
        # 選び方の長さの合計が大きくなりすぎないよう、n が大きいときは問いを減らす。
        q = 5 if len(a) >= 100000 else 100
        xs = [0, s, s // 2, s // 2 + 1] + [rng.randint(0, s) for _ in range(q)]
        xs = xs[:q]
    print(len(a), len(xs))
    print(*a)
    print(*xs)


main()
