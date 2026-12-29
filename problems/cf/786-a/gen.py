#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""cf-786-a (Berzerk) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 2 <= n <= 7000。Rick と Morty の手の集合はそれぞれ大きさ 1 以上 n - 1 以下で、1..n - 1 の相異なる整数。
入力は n、Rick の手の数と手の列、Morty の手の数と手の列の 3 行。
seed 0 から 13 までが本番のケース。小さい形、手が 1 つの長い道、Loop の残る形、制約いっぱいの形。
seed 1000 以上は、愚直解 (勝敗の表が変わらなくなるまで全部の局面を見る) が解ける小さい入力 (n <= 12)。
"""

import random
import sys

MAX_N = 7000


def emit(n, rick, morty):
    assert 2 <= n <= MAX_N, n
    for ms in (rick, morty):
        assert 1 <= len(ms) <= n - 1, (n, len(ms))
        assert len(set(ms)) == len(ms) and all(1 <= s <= n - 1 for s in ms)
    print(n)
    print(len(rick), *rick)
    print(len(morty), *morty)


def build(seed, rng):
    if seed == 0:  # 最小: n = 2、手は {1} だけ
        return 2, [1], [1]
    if seed == 1:  # 小さい: n = 4、両方 {1, 2}
        return 4, [1, 2], [1, 2]
    if seed == 2:  # 小さい: n = 3、手が違う
        return 3, [1], [2]
    if seed == 3:  # 制約いっぱい: n = 7000、両方とも全ての手 (辺 2 * 6999^2 ~ 10^8 本)
        return MAX_N, list(range(1, MAX_N)), list(range(1, MAX_N))
    if seed == 4:  # n = 7000、手が 1 つずつ {1} (1 直線の長い道)
        return MAX_N, [1], [1]
    if seed == 5:  # n = 7000、乱択の半分の手 (両方 3500 個)
        return MAX_N, rng.sample(range(1, MAX_N), 3500), rng.sample(range(1, MAX_N), 3500)
    if seed == 6:  # n = 7000、Rick は全ての手、Morty は 1 つ
        return MAX_N, list(range(1, MAX_N)), [1]
    if seed == 7:  # n = 7000、Rick は 1 つ、Morty はほぼ全ての手 (6998 個)
        return MAX_N, [MAX_N - 1], rng.sample(range(1, MAX_N), MAX_N - 2)
    if seed == 8:  # n = 7000、両方とも偶数の手 (奇数の位置の局面は Loop のまま)
        evens = list(range(2, MAX_N, 2))
        return MAX_N, evens, evens
    if seed == 9:  # n = 6999 (奇数)、両方とも {2} (全局面を通る長い道)
        return MAX_N - 1, [2], [2]
    if seed == 10:  # n = 7000、Rick は {6999} (1 つ戻る)、Morty は {1}
        return MAX_N, [MAX_N - 1], [1]
    if seed == 11:  # n = 7000、乱択で小さい手の数 (1..100)
        return MAX_N, rng.sample(range(1, MAX_N), rng.randint(1, 100)), rng.sample(range(1, MAX_N), rng.randint(1, 100))
    if seed == 12:  # n = 7000、規則的な手の集合 (3 の倍数と奇数の一部)
        return MAX_N, [x for x in range(1, MAX_N) if x % 3 == 0 and x <= 3000], [x for x in range(1, MAX_N) if x % 2 == 1 and x <= 999]
    # 13: n = 7000、両方とも 5000 個の乱択の手
    return MAX_N, rng.sample(range(1, MAX_N), 5000), rng.sample(range(1, MAX_N), 5000)


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1000003 + 17)
    if seed >= 1000:
        n = rng.randint(2, 12)
        k1, k2 = rng.randint(1, n - 1), rng.randint(1, n - 1)
        emit(n, rng.sample(range(1, n), k1), rng.sample(range(1, n), k2))
        return
    emit(*build(seed, rng))


if __name__ == "__main__":
    main()
