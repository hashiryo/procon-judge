"""codechef-CCDSAP (CCDSAP Exam) の入力を作る。T と、各ケースの N と 0/1 の文字列 S を出す。

N 個の席に受験者が座っていて、隣り合わないようにする。1 回の操作で 1 人を隣の空席へ
動かせる。必要な操作の最小値、無理なら "impossible" を出す。1 <= T <= 10^4、1 <= N <= 2*10^5、
N の和 <= 2*10^5、受験者は 1 人以上。

seed が 0 から count - 1 までは本番のケース。例の 4 つ、角のケース (N = 1、2 人並ぶ、
3 人並ぶ、全部 1、1 人だけ)、N = 2*10^5 のケース。S は、交互、長い塊、ばらばら、
端に寄ったもの、境目の近くだけ空いているものを混ぜる。T = 10^4 で N の和が 2*10^5 の
ケースも入れる。
seed が 1000 以上なら、席と何番目の受験者を状態にする DP で解ける小さい入力を出す
(pj testdata crosscheck 用)。
"""

import random
import sys

MAX_N = 2 * 10**5
MAX_T = 10**4

Case = list[str]  # 各テストケースの S

SAMPLES: list[Case] = [
    ["011"],
    ["10111"],
    ["1"],
    ["000111"],
]
# 角のケース。N = 1、隣り合う人数、全部 1、1 人だけ。
FIXED: list[Case] = [
    ["1"],
    ["11"],
    ["111"],
    ["101"],
    ["10101"],
    ["111000"],
    ["1" + "0" * (MAX_N - 1)],
    ["10" * (MAX_N // 2)],
    ["1" * MAX_N],
    ["1" * (MAX_N // 2) + "0" * (MAX_N // 2)],
    ["0" * (MAX_N - 1) + "1"],
]
# (S の作り方, N)。本番のケースのうち角のケースのあとに並べる。
PLANS = [
    ("alternate", MAX_N),
    ("runs", MAX_N),
    ("random_half", MAX_N),
    ("random_sparse", MAX_N),
    ("left", MAX_N),
    ("right", MAX_N),
    ("middle", MAX_N),
    ("many", 20),
]
COUNT = len(SAMPLES) + len(FIXED) + len(PLANS)


def make_s(rng: random.Random, how: str, n: int) -> str:
    if how == "alternate":
        return ("10" * (n // 2 + 1))[:n]
    if how == "runs":
        out: list[str] = []
        while len(out) < n:
            out.extend("1" * rng.randint(1, 6))
            out.extend("0" * rng.randint(1, 3))
        return "".join(out)[:n]
    if how == "random_half":
        k = rng.randint(1, (n + 1) // 2)
        pos = sorted(rng.sample(range(n), k))
        s = ["0"] * n
        for p in pos:
            s[p] = "1"
        return "".join(s)
    if how == "random_sparse":
        k = rng.randint(1, max(1, n // 20))
        pos = sorted(rng.sample(range(n), k))
        s = ["0"] * n
        for p in pos:
            s[p] = "1"
        return "".join(s)
    if how == "left":
        k = (n + 1) // 2
        return "1" * k + "0" * (n - k)
    if how == "right":
        k = (n + 1) // 2
        return "0" * (n - k) + "1" * k
    assert how == "middle"
    k = (n + 1) // 2
    left = (n - k) // 2
    return "0" * left + "1" * k + "0" * (n - k - left)


def small_case(rng: random.Random) -> Case:
    """席と受験者の番号を状態にする DP が解ける大きさ。N の和は 200 まで。"""
    t = rng.randint(1, 5)
    cases = []
    for _ in range(t):
        n = rng.randint(1, 60)
        how = rng.choice(["alternate", "runs", "random_half", "random_sparse", "left", "right"])
        s = make_s(rng, how, n)
        if "1" not in s:
            s = "1" + s[1:]
        cases.append(s)
    return cases


def case_for(seed: int, rng: random.Random) -> Case:
    if seed >= 1000:
        return small_case(rng)
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    if seed < len(SAMPLES) + len(FIXED):
        return FIXED[seed - len(SAMPLES)]
    how, n = PLANS[seed - len(SAMPLES) - len(FIXED)]
    if how == "many":
        # T = 10^4 で N の和が 2*10^5 になるように、N = 20 を並べる。
        return [make_s(rng, "random_half", n) for _ in range(MAX_T)]
    return [make_s(rng, how, n)]


def main() -> None:
    seed = int(sys.argv[1])
    cases = case_for(seed, random.Random(seed))
    assert 1 <= len(cases) <= MAX_T
    assert all(1 <= len(s) <= MAX_N for s in cases)
    assert sum(len(s) for s in cases) <= MAX_N
    assert all("1" in s for s in cases)
    out = [str(len(cases))]
    for s in cases:
        out.append(str(len(s)))
        out.append(s)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
