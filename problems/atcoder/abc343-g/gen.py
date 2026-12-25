"""abc343-g (Compress Strings) の入力を作る。N と N 本の文字列を出す。

seed が 0 から count - 1 までは本番のケース。例の 3 つ、角のケース、N = 20 の大きなケースを並べる。
大きなケースは、文字の種類、文字列の長さの偏り、重なりやすさ、ほかの文字列に含まれる文字列の有無を変える。
seed が 1000 以上なら、残った文字列の順列を全部試す愚直解で解ける小さい文字列を出す (pj testdata crosscheck 用)。
2000 以上なら、同じ愚直解でまだ解ける長さ 25 までの文字列を出す。
"""

import random
import sys

MAX_N = 20
MAX_SUM = 2 * 10**5
LETTERS = "abcdefghijklmnopqrstuvwxyz"

# 例の 3 つ。
SAMPLES = [
    ["snuke", "kensho", "uk"],
    ["abc", "abc", "arc"],
    ["cmcmrcc", "rmrrrmr", "mrccm", "mmcr", "rmmrmrcc", "ccmcrcmcm"],
]

# 角のケース。N は 6 以下。
FIXED = [
    ["a"],
    ["abc"],
    ["a"] * 6,  # 全部同じ文字列
    ["abc", "b", "bc", "abcd"],  # ほかに含まれる文字列が多い
    ["ab"] * 3 + ["bc"] * 3,
    ["a" * 50, "a" * 49 + "b"],  # 重なりがとても長い
    ["ab", "ba", "aba", "bab"],
    ["abc", "cde", "efg", "bcd"],
    ["aaaa", "aaab", "aaba", "abaa", "baaa"],
    ["xyz"] * 3 + ["yz", "z"],
    ["ab", "cd", "ef", "gh", "ij", "kl"],  # 重なりが 0
    ["ba", "ab", "a", "b", "aba", "bab"],
]

# 本番の大きなケースの名前。
PLANS = [
    "random_ab",  # 長さ 10000 の乱数 20 本 (a, b)
    "random_abc",  # 長さ 10000 の乱数 20 本 (a, b, c)
    "random_26",  # 長さ 10000 の乱数 20 本 (英小文字)
    "long_plus_singles",  # 長さ 199981 の 1 本と、長いほうに出てこない 1 文字 19 本
    "all_single",  # 1 文字ずつ違う 20 本
    "rotations",  # 同じ文字列の巡回シフト 20 本
    "one_b_each",  # 長さ 10000 の 'a' の列の 1 か所だけ 'b' の位置が違う 20 本
    "skewed_a",  # 長さ 10000 から 1 ずつ短い 'a' の列に違う文字を 1 つ足した 20 本
    "contained_chain",  # 1 本の長い文字列と、その部分文字列 19 本
    "duplicates",  # 10 本の乱数と、その写し 10 本
    "pair_alpha2",  # 長さ 5000 の乱数 20 本 (a, b)
    "long_and_medium",  # 長さ 150000 の 1 本と、長さ 2000 の乱数 19 本
]


def make_plan(name: str, rng: random.Random) -> list[str]:
    if name == "random_ab":
        return ["".join(rng.choices("ab", k=10000)) for _ in range(MAX_N)]
    if name == "random_abc":
        return ["".join(rng.choices("abc", k=10000)) for _ in range(MAX_N)]
    if name == "random_26":
        return ["".join(rng.choices(LETTERS, k=10000)) for _ in range(MAX_N)]
    if name == "long_plus_singles":
        long_word = "".join(rng.choices("ab", k=MAX_SUM - 19))
        return [long_word] + [LETTERS[i] for i in range(2, 2 + 19)]
    if name == "all_single":
        return [LETTERS[i] for i in range(MAX_N)]
    if name == "rotations":
        base = "".join(rng.choices("ab", k=10000))
        return [base[i:] + base[:i] for i in range(MAX_N)]
    if name == "one_b_each":
        out = []
        for i in range(MAX_N):
            pos = i * 500
            out.append("a" * pos + "b" + "a" * (9999 - pos))
        return out
    if name == "skewed_a":
        return ["a" * (10000 - i - 1) + LETTERS[i] for i in range(MAX_N)]
    if name == "contained_chain":
        base = "".join(rng.choices("ab", k=10000))
        out = [base]
        for _ in range(MAX_N - 1):
            start = rng.randint(0, 5000)
            out.append(base[start : start + 5000])
        return out
    if name == "duplicates":
        base = ["".join(rng.choices("ab", k=10000)) for _ in range(MAX_N // 2)]
        return base + base
    if name == "pair_alpha2":
        return ["".join(rng.choices("ab", k=5000)) for _ in range(MAX_N)]
    if name == "long_and_medium":
        long_word = "".join(rng.choices("ab", k=150000))
        return [long_word] + ["".join(rng.choices("ab", k=2000)) for _ in range(MAX_N - 1)]
    raise AssertionError(name)


def small_case(seed: int, rng: random.Random) -> list[str]:
    n = rng.randint(1, 5)
    alpha = rng.randint(1, 3)
    max_len = 25 if seed >= 2000 else 6
    letters = LETTERS[:alpha]
    out = []
    for _ in range(n):
        length = rng.randint(1, max_len)
        out.append("".join(rng.choices(letters, k=length)))
    return out


def case_for(seed: int, rng: random.Random) -> list[str]:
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
    words = case_for(seed, random.Random(seed))
    assert 1 <= len(words) <= MAX_N
    assert all(1 <= len(w) and set(w) <= set(LETTERS) for w in words)
    assert sum(len(w) for w in words) <= MAX_SUM
    sys.stdout.write(f"{len(words)}\n" + "\n".join(words) + "\n")


if __name__ == "__main__":
    main()
