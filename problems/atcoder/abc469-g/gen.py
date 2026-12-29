#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""abc469-g (K-nacci Operations) の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

制約: 2 <= K <= 100、S_i は 'a' と 'b' の空でない列で長さの和は 2 * 10^5 以下、1 <= N <= 10^18、T は英小文字で長さ 1 以上 2 * 10^5 以下。
seed 0 から 13 までが本番のケース。0 から 2 は問題文の例、残りは角の形と制約いっぱいの形。
|T| が回転量の法になるので、素因数の指数の和が大きい 2^17、素因数が多い 180180、素数の 199999、1 と 2 を混ぜる。
seed 1000 以上は、愚直解 (添字の置換を順に合成する) が解ける小さい入力 (N は 200 以下、|T| は 8 以下)。
"""

import random
import sys

MAX_TOTAL = 2 * 10**5
MAX_N = 10**18
MAX_T = 2 * 10**5


def emit(strings, n, t):
    print(len(strings))
    print("\n".join(strings))
    print(n)
    print(t)


def word(rng, length, letters="ab"):
    return "".join(rng.choice(letters) for _ in range(length))


def split_total(rng, k, total):
    cuts = sorted(rng.sample(range(1, total), k - 1))
    return [b - a for a, b in zip([0, *cuts], [*cuts, total])]


def strings_of(rng, k, total, letters="ab"):
    return [word(rng, length, letters) for length in split_total(rng, k, total)]


def text(rng, length):
    return "".join(rng.choice("abcdefghijklmnopqrstuvwxyz") for _ in range(length))


def main():
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 1000:
        k = rng.randint(2, 5)
        strings = [word(rng, rng.randint(1, 3)) for _ in range(k)]
        emit(strings, rng.randint(1, 200), "".join(rng.choice("abc") for _ in range(rng.randint(1, 8))))
        return
    if seed == 0:
        emit(["a", "aa", "b"], 5, "abc")
    elif seed == 1:
        emit(["a", "ba"], 6, "fibonacci")
    elif seed == 2:
        emit(["aba", "a", "bb", "ba", "aab"], MAX_N, "abcba")
    elif seed == 3:
        emit(strings_of(rng, 2, 50), MAX_N, "z")
    elif seed == 4:
        emit(strings_of(rng, 100, MAX_TOTAL), 1, text(rng, MAX_T))
    elif seed == 5:
        emit(strings_of(rng, 100, MAX_TOTAL), 101, text(rng, MAX_T))
    elif seed == 6:
        emit(["a", "b"], MAX_N, text(rng, MAX_T))
    elif seed == 7:
        emit(strings_of(rng, 100, MAX_TOTAL), MAX_N, text(rng, MAX_T))
    elif seed == 8:
        emit(strings_of(rng, 100, MAX_TOTAL), MAX_N - 1, text(rng, 2**17))
    elif seed == 9:
        emit(strings_of(rng, 100, MAX_TOTAL), MAX_N - 2, text(rng, 199999))
    elif seed == 10:
        emit(strings_of(rng, 100, MAX_TOTAL), MAX_N - 3, text(rng, 180180))
    elif seed == 11:
        emit(["b" * length for length in split_total(rng, 100, MAX_TOTAL)], MAX_N, text(rng, MAX_T))
    elif seed == 12:
        emit(["a" * length for length in split_total(rng, 100, MAX_TOTAL)], MAX_N, text(rng, 2))
    else:
        emit(strings_of(rng, 100, MAX_TOTAL), 2 * 100 + 199 * 101 + 1, text(rng, 2**17))


if __name__ == "__main__":
    main()
