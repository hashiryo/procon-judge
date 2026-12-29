#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""abc209-e (Shiritori) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 1 <= N <= 2 * 10^5、s_i は英小文字と英大文字のみからなる長さ 3 以上 8 以下の文字列。
seed 0 から 2 は問題文の例。3 から 15 は角の形と制約いっぱいの形。
seed 1000 以上は、愚直解 (勝敗の表が変わらなくなるまで全部の局面を見る) が解ける小さい入力。
"""

import random
import string
import sys

ALPHA = string.ascii_lowercase + string.ascii_uppercase
MAX_N = 2 * 10**5


def emit(words):
    assert 1 <= len(words) <= MAX_N, len(words)
    for w in words:
        assert 3 <= len(w) <= 8 and all(c in ALPHA for c in w), w
    print(len(words))
    print("\n".join(words))


def random_word(rng, lo=3, hi=8, alpha=ALPHA):
    return "".join(rng.choice(alpha) for _ in range(rng.randint(lo, hi)))


def de_bruijn_digits(k, n):
    """k 文字のアルファベットの長さ n の語を全部 1 回ずつ含む巡回列を、文字の番号の列で返す (長さ k^n)。"""
    a = [0] * (k * n)
    seq = []

    def db(t, p):
        if t > n:
            if n % p == 0:
                seq.extend(a[1 : p + 1])
        else:
            a[t] = a[t - p]
            db(t + 1, p)
            for j in range(a[t - p] + 1, k):
                a[t] = j
                db(t + 1, t)

    db(1, 1)
    return seq


def build(seed, rng):
    if seed == 0:  # 問題文の例 1
        return ["abcd", "bcda", "ada"]
    if seed == 1:  # 問題文の例 2
        return ["ABC"]
    if seed == 2:  # 問題文の例 3
        return ["eaaaabaa", "eaaaacaa", "daaaaaaa", "eaaaadaa", "daaaafaa"]
    if seed == 3:  # 最小: N = 1、長さ 3、先頭と末尾が同じ (自己ループ)
        return ["aaa"]
    if seed == 4:  # 長さ 4 の連鎖と、大文字と小文字の区別、重複する単語
        return ["abcd", "bcde", "BCde", "bcde"]
    if seed == 5:  # 制約いっぱい: 52^3 の 3 文字を全部通る長い道 (140607 語) と、同じ辺を重ねて 2 * 10^5 語
        seq = de_bruijn_digits(len(ALPHA), 3)
        l = len(seq)
        words = ["".join(ALPHA[seq[(i + j) % l]] for j in range(4)) for i in range(l - 1)]
        while len(words) < MAX_N:
            words.append(words[len(words) % (l - 1)])
        return words
    if seed == 6:  # 52^3 の 3 文字が 1 つの輪 (全て Draw)
        seq = de_bruijn_digits(len(ALPHA), 3)
        l = len(seq)
        return ["".join(ALPHA[seq[(i + j) % l]] for j in range(4)) for i in range(l)]
    if seed == 7:  # 制約いっぱい: 乱択の単語 (長さ 3..8)
        return [random_word(rng) for _ in range(MAX_N)]
    if seed == 8:  # 小さいアルファベットで重複の多い形 (頂点 8 個に 2 * 10^5 本の辺)
        return [random_word(rng, 3, 5, "ab") for _ in range(MAX_N)]
    if seed == 9:  # 同じ単語 1 つの繰り返し (自己ループ 2 * 10^5 本)
        return ["abc"] * MAX_N
    if seed == 10:  # 1 つの頂点から 2 * 10^5 本の辺が出る形 (終局の頂点は 52^2 個)
        return ["aaa" + rng.choice(ALPHA) + rng.choice(ALPHA) + "Z" for _ in range(MAX_N)]
    if seed == 11:  # 制約いっぱい: 長さ 3 の単語だけ (全部自己ループ)
        return [random_word(rng, 3, 3) for _ in range(MAX_N)]
    if seed == 12:  # 3 文字の頂点 140607 個すべてから 1 つの終局の頂点 zzz へ 1 本ずつ
        zzz = (25 * 52 + 25) * 52 + 25
        words = []
        for c in range(52 * 52 * 52):
            if c == zzz:
                continue
            a, b, d = c // (52 * 52), c // 52 % 52, c % 52
            words.append(ALPHA[a] + ALPHA[b] + ALPHA[d] + "zzz")
        return words
    if seed == 13:  # 同じ単語を 2 本ずつ重ねる (同じ両端の辺の重複)
        half = [random_word(rng, 3, 8) for _ in range(MAX_N // 2)]
        return half + half
    if seed == 14:  # 大文字だけの長い道 (26^3 = 17576 頂点)
        alpha = string.ascii_uppercase
        seq = de_bruijn_digits(len(alpha), 3)
        l = len(seq)
        return ["".join(alpha[seq[(i + j) % l]] for j in range(4)) for i in range(l - 1)]
    # 15: 制約いっぱい: 長さ 8 の乱択の単語
    return ["".join(rng.choice(ALPHA) for _ in range(8)) for _ in range(MAX_N)]


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1000003 + 17)
    if seed >= 1000:
        n = rng.randint(1, 8)
        emit([random_word(rng, 3, 4, "abc") for _ in range(n)])
        return
    emit(build(seed, rng))


if __name__ == "__main__":
    main()
