"""abc331-f (Palindrome Query) の入力を作る。N、Q、長さ N の文字列 S、Q 個のクエリを出す。

seed が 0 から count - 1 までは本番のケース。例 1 つ、小さい角のケース、N = 10^6 と Q = 10^5 の近くのいろいろな文字列とクエリを出す。
クエリは「1 x c」(x 文字目を c に変える) と「2 L R」(L 文字目から R 文字目までが回文かを答える) を混ぜる。
文字列は、ランダム、1 文字だけ、2 文字の交互、前半を写した回文、Thue–Morse、Fibonacci、周期 3、a の列の 1 か所だけ b などを入れる。
クエリは一様な範囲のほか、長さ 10 以下の短い範囲、全体、1 文字、中心について対称な範囲 (回文の文字列では Yes になる) を入れる。
書き換えのあとに同じ範囲を聞く並びも入れる。
seed が 1000 以上なら、各クエリで範囲を前と後ろから直接比べる愚直解で解ける小さい入力を出す (pj testdata crosscheck 用)。
2000 以上なら、同じ愚直解でまだ解ける N = Q = 2000 までの入力を出す。
"""

import random
import sys

MAX_N = 10**6
MAX_Q = 10**5
ALPH = "abcdefghijklmnopqrstuvwxyz"

SAMPLES = [
    # 問題文の入力例 1
    """7 8
abcbacb
2 1 5
2 4 7
2 2 2
1 5 c
2 1 5
2 4 7
1 4 c
2 3 6
""",
    # 小さい角。1 文字の書き換えと、長さ 1 と 2 の範囲
    """1 4
a
2 1 1
1 1 z
2 1 1
2 1 1
""",
]

# 本番のケースのうち、例のあとに並べる小さいもの。愚直解でも解けるので crosscheck の --seeds 0:N で使える。
FIXED = [
    (2, "ab", "query"),
    (3, "a", "mixed"),
    (5, "ab", "mixed"),
    (10, "a", "query"),
    (10, "ab", "query"),
    (16, "random2", "mixed"),
]

# (N, 文字列の作り方, クエリの作り方)。N = 10^6、Q = 10^5 の近く。
PLANS = [
    (MAX_N, "random26", "mixed"),
    (MAX_N, "a", "mixed"),
    (MAX_N, "ab", "query"),
    (MAX_N, "palindrome", "sym"),
    (MAX_N, "random26", "update"),
    (MAX_N, "one_b", "query"),
    (MAX_N, "thue_morse", "query"),
    (MAX_N, "fibonacci", "mixed"),
    (MAX_N, "period3", "mixed"),
    (MAX_N, "random2", "query_short"),
    (MAX_N, "palindrome", "mixed"),
    (MAX_N - 1, "random26", "query"),
    (MAX_N, "a", "sym"),
    (MAX_N, "ab", "mixed"),
    (MAX_N, "random26", "query_full"),
    (999983, "random3", "mixed"),
    (MAX_N, "period1000", "query"),
    (MAX_N, "palindrome", "update"),
]


def make_string(rng: random.Random, n: int, how: str) -> str:
    if how == "a":
        return "a" * n
    if how == "ab":
        return ("ab" * (n // 2 + 1))[:n]
    if how == "one_b":
        return "a" * (n - 1) + "b"
    if how == "random26":
        return "".join(rng.choices(ALPH, k=n))
    if how == "random3":
        return "".join(rng.choices("abc", k=n))
    if how == "random2":
        return "".join(rng.choices("ab", k=n))
    if how == "palindrome":
        half = "".join(rng.choices(ALPH, k=n // 2))
        mid = rng.choice(ALPH) if n % 2 else ""
        return half + mid + half[::-1]
    if how == "thue_morse":
        return "".join("ab"[bin(i).count("1") % 2] for i in range(n))
    if how == "fibonacci":
        a, b = "a", "ab"
        while len(b) < n:
            a, b = b, b + a
        return b[:n]
    if how == "period3":
        unit = "".join(rng.choices("abc", k=3))
        return (unit * (n // 3 + 1))[:n]
    if how == "period1000":
        unit = "".join(rng.choices("ab", k=1000))
        return (unit * (n // 1000 + 1))[:n]
    raise AssertionError(how)


def update_query(rng: random.Random, n: int, x: int | None = None) -> str:
    if x is None:
        x = rng.randrange(n) + 1
    return f"1 {x} {rng.choice(ALPH)}"


def range_query(rng: random.Random, n: int, kind: str) -> str:
    if kind == "short":
        l = rng.randrange(n) + 1
        r = min(n, l + rng.randrange(10))
    elif kind == "full":
        l, r = 1, n
    elif kind == "one":
        l = r = rng.randrange(n) + 1
    elif kind == "sym":
        # 中心 c について対称な範囲。回文の文字列では Yes になる
        c = rng.randrange(1, (n + 1) // 2 + 1)
        d = rng.randrange(min(c, n + 1 - c)) + 1
        l, r = c - d + 1, c + d - 1
    else:
        l = rng.randrange(n) + 1
        r = rng.randrange(l, n + 1)
    return f"2 {l} {r}"


def make_queries(rng: random.Random, n: int, q: int, kind: str) -> list[str]:
    qs = []
    if kind == "update":
        # 書き換えだけだと出力が空になるので、最後に少しだけ問いを足す (合わせて Q 個)
        for i in range(q - 100):
            qs.append(update_query(rng, n))
        for i in range(100):
            qs.append(range_query(rng, n, "uniform"))
    elif kind == "query_full":
        for _ in range(q):
            qs.append(range_query(rng, n, "full" if rng.random() < 0.5 else "uniform"))
    elif kind == "query_short":
        for _ in range(q):
            qs.append(range_query(rng, n, "short"))
    elif kind == "query":
        for _ in range(q):
            mode = rng.random()
            if mode < 0.45:
                qs.append(range_query(rng, n, "uniform"))
            elif mode < 0.65:
                qs.append(range_query(rng, n, "short"))
            elif mode < 0.75:
                qs.append(range_query(rng, n, "full"))
            elif mode < 0.85:
                qs.append(range_query(rng, n, "one"))
            else:
                qs.append(update_query(rng, n))
    elif kind == "sym":
        for _ in range(q):
            if rng.random() < 0.1:
                qs.append(update_query(rng, n))
            else:
                qs.append(range_query(rng, n, "sym"))
    else:  # mixed
        for _ in range(q):
            if rng.random() < 0.3:
                qs.append(update_query(rng, n))
            else:
                qs.append(range_query(rng, n, "uniform"))
    return qs


def small_case(rng: random.Random, n: int, q: int) -> str:
    how = rng.choice(["random1", "random2", "random3", "random26", "a", "palindrome"])
    if how == "random1":
        s = "a" * n
    elif how == "random2":
        s = "".join(rng.choices("ab", k=n))
    elif how == "random3":
        s = "".join(rng.choices("abc", k=n))
    elif how == "random26":
        s = "".join(rng.choices(ALPH, k=n))
    elif how == "a":
        s = "a" * n
    else:
        half = "".join(rng.choices("abc", k=n // 2))
        s = half + (rng.choice("abc") if n % 2 else "") + half[::-1]
    qs = []
    for _ in range(q):
        mode = rng.random()
        if mode < 0.3:
            qs.append(update_query(rng, n))
        elif mode < 0.5:
            qs.append(range_query(rng, n, "short"))
        else:
            qs.append(range_query(rng, n, "uniform"))
    return f"{n} {q}\n{s}\n" + "\n".join(qs) + "\n"


def case_for(seed: int) -> str:
    rng = random.Random(seed)
    if seed >= 2000:
        n = rng.randint(300, 2000)
        return small_case(rng, n, rng.randint(300, 2000))
    if seed >= 1000:
        n = rng.randint(1, 30)
        return small_case(rng, n, rng.randint(1, 60))
    if seed < len(SAMPLES):
        return SAMPLES[seed]
    seed -= len(SAMPLES)
    if seed < len(FIXED):
        n, how, kind = FIXED[seed]
        s = make_string(rng, n, how)
        # 小さいケースは Q も小さくして、愚直解で解けるようにする
        qs = make_queries(rng, n, 100, kind)
        return f"{n} {len(qs)}\n{s}\n" + "\n".join(qs) + "\n"
    n, how, kind = PLANS[seed - len(FIXED)]
    s = make_string(rng, n, how)
    qs = make_queries(rng, n, MAX_Q, kind)
    return f"{n} {len(qs)}\n{s}\n" + "\n".join(qs) + "\n"


def main() -> None:
    seed = int(sys.argv[1])
    sys.stdout.write(case_for(seed))


if __name__ == "__main__":
    main()
