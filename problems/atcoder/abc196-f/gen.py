"""abc196-f (Substring 2) の入力を作る。S と T の 2 行を出す。

seed が 0 から count - 1 までは本番のケース。例の 3 つ、角のケース、|S| = 10^6 の大きなケースを並べる。
大きなケースは、|T| を 1 から 10^6 まで振り、ずらしの数が 1 個のものから 10^6 個のものまで、
文字の分布 (乱数、全部同じ、交互、1 が少ない、1 が多い) を変える。
seed が 1000 以上なら、T を S の各位置にずらして 1 文字ずつ比べる愚直解で解ける小さい文字列を出す (pj testdata crosscheck 用)。
2000 以上なら、同じ愚直解でまだ解ける 800 文字までの文字列を出す。
"""

import random
import sys

MAX_N = 10**6

# 例の 3 つ。
SAMPLES = [
    ("0001", "101"),
    ("0101010", "1010101"),
    ("10101000010011011110", "0010011111"),
]

# 角のケース。
FIXED = [
    ("0", "0"),
    ("0", "1"),
    ("1", "0"),
    ("1", "1"),
    ("0" * 10, "0" * 10),
    ("1" * 10, "1" * 10),
    ("0" * 10, "1" * 10),
    ("0" * 10, "1"),
    ("1" * 10, "0"),
    ("0" * 100 + "1" + "0" * 100, "1"),  # 真ん中だけ一致する
    ("01" * 10, "01" * 5),  # 位相が揃って全部一致する
    ("01" * 10, "10" * 5),  # 位相がずれて全部違う
    ("101" + "0" * 50, "101"),  # 先頭だけ一致する
    ("0" * 50 + "101", "101"),  # 末尾だけ一致する
    ("0011" * 25, "0011"),
    ("0011" * 25, "1100"),
]

# 本番の大きいケース。(|S|, |T|, S の作り方, T の作り方)。
PLANS = [
    (MAX_N, MAX_N, "rand", "rand"),  # ずらしは 1 通り
    (MAX_N, MAX_N - 1, "rand", "rand"),
    (MAX_N, 900000, "rand", "rand"),
    (MAX_N, 500000, "rand", "rand"),
    (MAX_N, 500000, "same0", "same0"),
    (MAX_N, 500000, "same1", "same1"),
    (MAX_N, 500000, "alt0", "alt1"),  # どこでずらしても全文字が違う
    (MAX_N, 500000, "alt0", "alt0"),  # 位相の合う位置で全部一致する
    (MAX_N, 500000, "sparse", "sparse"),  # 1 が 0.1 %
    (MAX_N, 500000, "dense", "dense"),  # 1 が 99.9 %
    (MAX_N, 200000, "rand", "rand"),
    (MAX_N, 100000, "rand", "rand"),
    (MAX_N, 1000, "rand", "rand"),
    (MAX_N, 60, "rand", "rand"),
    (MAX_N, 59, "rand", "rand"),  # 短いほうが 60 未満
    (MAX_N, 10, "rand", "rand"),
    (MAX_N, 2, "rand", "rand"),
    (MAX_N, 1, "rand", "rand"),  # ずらしは 10^6 通り
    (MAX_N - 1, 500000, "rand", "rand"),
]


def make_bits(rng: random.Random, n: int, mode: str) -> str:
    if mode == "rand":
        return "".join(rng.choices("01", k=n))
    if mode == "same0":
        return "0" * n
    if mode == "same1":
        return "1" * n
    if mode == "alt0":
        return "01" * (n // 2) + ("0" if n % 2 else "")
    if mode == "alt1":
        return "10" * (n // 2) + ("1" if n % 2 else "")
    if mode == "sparse":
        return "".join("1" if rng.random() < 0.001 else "0" for _ in range(n))
    if mode == "dense":
        return "".join("0" if rng.random() < 0.001 else "1" for _ in range(n))
    raise AssertionError(mode)


def small_case(seed: int, rng: random.Random) -> tuple[str, str]:
    n = rng.randint(1, 800 if seed >= 2000 else 60)
    m = rng.randint(1, n)
    mode = rng.randrange(4)
    if mode == 0:
        s = "".join(rng.choices("01", k=n))
        t = "".join(rng.choices("01", k=m))
    elif mode == 1:  # 1 が少ない
        s = "".join("1" if rng.random() < 0.2 else "0" for _ in range(n))
        t = "".join("1" if rng.random() < 0.2 else "0" for _ in range(m))
    elif mode == 2:  # 1 が多い
        s = "".join("0" if rng.random() < 0.2 else "1" for _ in range(n))
        t = "".join("0" if rng.random() < 0.2 else "1" for _ in range(m))
    else:  # 交互
        s = "01" * (n // 2) + ("0" if n % 2 else "")
        t = "10" * (m // 2) + ("1" if m % 2 else "")
    return s, t


def case_for(seed: int, rng: random.Random) -> tuple[str, str]:
    if seed >= 1000:
        return small_case(seed, rng)
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        return FIXED[seed]
    n, m, mode_s, mode_t = PLANS[seed - len(FIXED)]
    return make_bits(rng, n, mode_s), make_bits(rng, m, mode_t)


def main() -> None:
    seed = int(sys.argv[1])
    s, t = case_for(seed, random.Random(seed))
    assert 1 <= len(t) <= len(s) <= MAX_N and set(s) <= {"0", "1"} and set(t) <= {"0", "1"}
    sys.stdout.write(s + "\n" + t + "\n")


if __name__ == "__main__":
    main()
