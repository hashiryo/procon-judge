#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/shortest-common-supersequence の入力を作る。

1 行目に k、続けて k 行に文字列 s_i を出す。文字列は英小文字だけ、空白なし、長さ 1 以上。

seed 0 から 19 は本番のケース。制約は 1 <= k <= 5、1 <= |s_i| <= 30、∏(|s_i| + 1) <= 10^6。
  0: 例 ({"abc", "bca", "cab"}。答えは 5、"abcab" など)
  1: 角、k = 1 で長さ 1 ({"q"}。答えは 1)
  2: 角、k = 1 で長さ 30 (26 文字の乱択。答えは 30)
  3: 角、すべて長さ 1 ({"a", "b", "c", "a", "d"}。答えは 4)
  4: 角、同じ文字列が 5 本 (すべて "abracadabra"。答えは 11)
  5: 角、ほかの文字列の部分列になっている文字列 ({"ace", "abcde", "bd"}。答えは 5)
  6: アルファベットが重ならない列 (4 本、長さ 10 ずつ。それぞれ {a,b}、{c,d}、{e,f}、{g,h} の乱択。答えは 40)
  7: すべて同じ文字の列 (5 本、長さ 10 ずつですべて 'a'。答えは 10)
  8: 2 本で LCS が長い形 (長さ 30 ずつ。26 文字の順列を先頭に共有する。LCS は 26、答えは 34)
  9: 2 本で LCS が短い形 (長さ 30 ずつ、26 文字の独立な乱択。LCS は 8、答えは 52)
  10: 3 本 (長さ 30 ずつ、26 文字の乱択。状態は 31^3 = 29791、答えは 71)
  11: 4 本 (長さ 18 ずつ、26 文字の乱択。状態は 19^4 = 130321、答えは 54)
  12: 5 本 (長さ 10 ずつ、26 文字の乱択。状態は 11^5 = 161051、答えは 37)
  13: 2 文字に絞った乱択 4 本 (長さ 14 ずつ、{a,b}。状態は 15^4 = 50625、答えは 21)
  14: 2 文字に絞った乱択 5 本 (長さ 12 ずつ、{a,b}。状態は 13^5 = 371293、答えは 18)
  15: 26 文字の乱択で状態が最大の形 4 本 (長さ 30 ずつ。状態は 31^4 = 923521、答えは 87)
  16: 4 文字に絞った乱択で状態が最大の形 5 本 (長さ 14 ずつ、{a,b,c,d}。状態は 15^5 = 759375、答えは 28)
  17: 4 文字に絞った乱択で状態が最大の形 4 本 (長さ 30 ずつ、{a,b,c,d}。状態は 31^4 = 923521、答えは 54)
  18: 長さがばらばら (短い 1 本と長い 1 本。長い 30 文字の 2 文字を逆順にした長さ 2 の文字列で、LCS は 1、答えは 31)
  19: 長さがばらばら (短い 1 本と長い 3 本、長さ 2 と 28 ずつ、26 文字の乱択。状態は 3 * 29^3 = 73167、答えは 67)

seed 1000 以上は、愚直解 (brute.hpp、入力に出てくる文字だけを並べた文字列を長さ 1 から順にすべて試す)
と突き合わせる小さい乱択。k は 1 から 3、各文字列の長さは 1 から 3、文字は {a,b} か {a,b,c} の乱択。
"""
import random
import sys

ALPHA = "abcdefghijklmnopqrstuvwxyz"


def strings_over(rng, lengths, alphabet):
    return ["".join(rng.choice(alphabet) for _ in range(L)) for L in lengths]


def example():
    return ["abc", "bca", "cab"]


def lcs_long(seed):
    rng = random.Random(seed)
    perm = list(ALPHA)
    rng.shuffle(perm)
    head = "".join(perm)
    return [head + strings_over(rng, [4], ALPHA)[0], head + strings_over(rng, [4], ALPHA)[0]]


def lcs_len(a, b):
    dp = [0] * (len(b) + 1)
    for ca in a:
        prev = 0
        for j, cb in enumerate(b):
            cur = dp[j + 1]
            dp[j + 1] = prev + 1 if ca == cb else max(dp[j + 1], dp[j])
            prev = cur
    return dp[-1]


def uneven_two(seed):
    rng = random.Random(seed)
    long_s = "".join(rng.choice(ALPHA) for _ in range(30))
    # 長い文字列の 2 文字を逆順に並べた短い文字列 (LCS が 1 になる組を選ぶ。答えは 31)。
    for i in range(30):
        for j in range(i + 1, 30):
            short = long_s[j] + long_s[i]
            if lcs_len(short, long_s) == 1:
                return [short, long_s]
    raise AssertionError


def make(seed):
    if seed == 0:
        return example()
    if seed == 1:
        return ["q"]
    if seed == 2:
        return strings_over(random.Random(2 * 1_000_003 + 2), [30], ALPHA)
    if seed == 3:
        return ["a", "b", "c", "a", "d"]
    if seed == 4:
        return ["abracadabra"] * 5
    if seed == 5:
        return ["ace", "abcde", "bd"]
    if seed == 6:
        return [
            strings_over(random.Random(6 * 1_000_003 + i), [10], ab)[0]
            for i, ab in enumerate(("ab", "cd", "ef", "gh"))
        ]
    if seed == 7:
        return ["a" * 10] * 5
    if seed == 8:
        return lcs_long(8 * 1_000_003 + 8)
    if seed == 9:
        return strings_over(random.Random(9 * 1_000_003 + 9), [30, 30], ALPHA)
    if seed == 10:
        return strings_over(random.Random(10 * 1_000_003 + 10), [30, 30, 30], ALPHA)
    if seed == 11:
        return strings_over(random.Random(11 * 1_000_003 + 11), [18, 18, 18, 18], ALPHA)
    if seed == 12:
        return strings_over(random.Random(12 * 1_000_003 + 12), [10] * 5, ALPHA)
    if seed == 13:
        return strings_over(random.Random(13 * 1_000_003 + 13), [14] * 4, "ab")
    if seed == 14:
        return strings_over(random.Random(14 * 1_000_003 + 14), [12] * 5, "ab")
    if seed == 15:
        return strings_over(random.Random(15 * 1_000_003 + 15), [30] * 4, ALPHA)
    if seed == 16:
        return strings_over(random.Random(16 * 1_000_003 + 16), [14] * 5, "abcd")
    if seed == 17:
        return strings_over(random.Random(17 * 1_000_003 + 17), [30] * 4, "abcd")
    if seed == 18:
        return uneven_two(18 * 1_000_003 + 18)
    if seed == 19:
        return strings_over(random.Random(19 * 1_000_003 + 19), [2, 28, 28, 28], ALPHA)
    if seed >= 1000:
        rng = random.Random(seed * 1_000_003 + 1000)
        k = rng.randint(1, 3)
        alphabet = "ab" if rng.random() < 0.5 else "abc"
        lengths = [rng.randint(1, 3) for _ in range(k)]
        return strings_over(rng, lengths, alphabet)
    raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    ss = make(seed)
    sys.stdout.write("\n".join([str(len(ss)), *ss]) + "\n")


if __name__ == "__main__":
    main()
