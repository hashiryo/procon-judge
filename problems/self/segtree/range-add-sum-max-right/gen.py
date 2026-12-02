#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""区間加算と「和が k 以下に収まる最大の r」の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に N Q、2 行目に a_0 ... a_{N-1}、続く Q 行が「0 l r x」(a_l, ..., a_{r-1} に x を足す) か
「1 l k」(a_l + ... + a_{r-1} <= k となる最大の r を出す)。どちらも l <= r <= N、足す値は 0 以上 10^6 以下。
初めの値は 0 以上 10^9 以下なので、和は i64 に収まり、述語は r について単調になる。k は、答えが l になりやすい
小さい値、桁で散らした値、答えが N になりやすい大きい値、0 を混ぜる。seed 1000 以上は愚直解と突き合わせる小さい入力。
乱数は Python の random の版による違いを避けるため splitmix64 で作る。
"""
import sys

MASK64 = (1 << 64) - 1


class SplitMix64:
    def __init__(self, seed: int) -> None:
        self.x = seed & MASK64

    def next(self) -> int:
        self.x = (self.x + 0x9E3779B97F4A7C15) & MASK64
        z = self.x
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
        return z ^ (z >> 31)

    def below(self, n: int) -> int:
        return (self.next() * n) >> 64


# seed -> (N, Q, 取得の割合 (%), 区間の長さの上限 (0 なら制限なし), 全体を取るか)
CASES = {
    0: (8, 12, 50, 0, False),
    1: (500000, 500000, 50, 0, False),
    2: (500000, 500000, 90, 0, False),
    3: (500000, 500000, 10, 0, False),
    4: (500000, 500000, 50, 32, False),
    5: (1 << 19, 500000, 50, 0, False),
    6: (499999, 500000, 50, 0, False),
    7: (500000, 500000, 50, 0, True),
    8: (200000, 500000, 50, 0, False),
    9: (1, 10, 50, 0, False),
}


def main() -> None:
    seed = int(sys.argv[1])
    r = SplitMix64(seed * 1000003 + 13579)
    if seed >= 1000:
        n = 1 + r.below(40)
        q = 1 + r.below(60)
        get_pct, short, whole = 50, 0, False
    else:
        n, q, get_pct, short, whole = CASES[seed]
    a = [r.below(10**9 + 1) for _ in range(n)]
    out = [f"{n} {q}", " ".join(map(str, a))]

    def interval() -> tuple[int, int]:
        if whole:
            return 0, n
        if short:
            k = 1 + r.below(min(short, n))
            lo = r.below(n - k + 1)
            return lo, lo + k
        lo = r.below(n + 1)
        hi = r.below(n + 1)
        if lo > hi:
            lo, hi = hi, lo
        if lo == hi:
            hi = lo + 1 if lo < n else hi
            lo = hi - 1
        return lo, hi

    for _ in range(q):
        lo, hi = interval()
        if r.below(100) < get_pct:
            l = lo
            m = r.below(100)
            if m < 25:
                k = r.below(2 * 10**9)  # 答えは l のすぐ近く
            elif m < 45:
                k = 10 ** r.below(16)  # 1 から 10^15 まで桁で散らす (近くから遠くまで)
            elif m < 60:
                k = 10**15 + r.below(10**15)  # 全体でも収まることが多い (答えは N)
            else:
                k = 0
            out.append(f"1 {l} {k}")
        else:
            out.append(f"0 {lo} {hi} {r.below(10**6 + 1)}")
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
