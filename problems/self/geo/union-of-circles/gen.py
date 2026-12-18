"""self-geo-union-of-circles の入力を作る。

N と N 個の円 (中心 x y、半径 r) を出し、和集合の面積を答える。
座標と半径は整数で書く (seed 14 と 15 は 1/64 の倍数を小数 6 桁で書く)。
seed が 0 から count - 1 までが本番 (1 円、2 円の重なり・包含・接する・離れる、同じ円、格子、鎖、
ランダム、座標を 10^9 にずらした半径 0.5 から 3 の円 60 個の群れ、10^8 離れた 2 つの群れ)。
seed が 1000 以上なら、N <= 12 の小さい入力を出す (pj testdata crosscheck で brute.cpp と突き合わせる)。
"""

import random
import sys

LIM = 10**4

PLANS = []


def plan(parts):
    PLANS.append(parts)
    return parts


SINGLE = [(0, 0, 10)]
TWO = [(0, 0, 10), (6, 0, 10)]
SAME = [(0, 0, 10), (0, 0, 10)]
INSIDE = [(0, 0, 100), (10, 0, 5)]
TOUCH_OUT = [(0, 0, 10), (20, 0, 10)]
TOUCH_IN = [(0, 0, 10), (10, 0, 20)]
FAR = [(0, 0, 10), (100, 0, 10)]
GRID = [(i * 30, j * 30, 25) for i in range(20) for j in range(20)]
LINE = [(i * 15, 0, 10) for i in range(1000)]


def random_circles(rng, n, lim, rmin, rmax):
    return [(rng.randint(-lim, lim), rng.randint(-lim, lim), rng.randint(rmin, rmax)) for _ in range(n)]


def frac6(k):
    """k / 64 を小数 6 桁で書く。"""
    sign = "-" if k < 0 else ""
    k = abs(k)
    q, r = divmod(k, 64)
    return f"{sign}{q}.{r * 15625:06d}"


def dense(rng, n, ox, oy, span=256, rmin=32, rmax=192):
    """中心 (ox/64, oy/64) のまわり ±span/64 に、半径 rmin/64 から rmax/64 の円を n 個置く。"""
    return [(frac6(ox + rng.randint(-span, span)), frac6(oy + rng.randint(-span, span)), frac6(rng.randint(rmin, rmax))) for _ in range(n)]


# 座標を 10^9 にずらした、半径 0.5 から 3 の円 60 個の群れ。
BIGC = dense(random.Random(14), 60, 10**9 * 64, 10**9 * 64)
# 10^8 離れた 2 つの群れ (おのおの 40 個)。同じ乱数列から作る。
_CLUSTER_RNG = random.Random(3)
CLUSTERS = dense(_CLUSTER_RNG, 40, 0, 0) + dense(_CLUSTER_RNG, 40, 10**8 * 64, 0)


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        cs = random_circles(rng, rng.randint(1, 12), 30, 1, 40)
    else:
        plans = [
            SINGLE,
            TWO,
            SAME,
            INSIDE,
            TOUCH_OUT,
            TOUCH_IN,
            FAR,
            GRID,
            LINE,
            random_circles(rng, 20, 100, 10, 80),
            random_circles(rng, 1000, LIM, 100, 2000),
            random_circles(rng, 1000, 100, 1, 60),
            random_circles(rng, 50, 5000, 1000, 4000),
            [(10, 10, 10)] * 200,
            BIGC,
            CLUSTERS,
        ]
        cs = plans[seed % len(plans)]
    sys.stdout.write(str(len(cs)) + "\n" + "\n".join(f"{x} {y} {r}" for x, y, r in cs) + "\n")


main()
