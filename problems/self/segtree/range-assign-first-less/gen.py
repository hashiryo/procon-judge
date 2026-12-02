#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""区間代入と「x 未満になる最初の位置」の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に N Q、2 行目に a_0 ... a_{N-1}、続く Q 行が「0 l r x」(a_l, ..., a_{r-1} を x にする) か
「1 l x」(最小の i >= l で a_i < x。無ければ N)。どちらも l < r <= N、配列の値は絶対値 10^9 以下で、
問いの x は絶対値 10^9 + 1 以下。x は、答えが l ちょうどになる形 (どの値より大きい 10^9 + 1) と、N になる形
(どの値より小さい -10^9 - 1) と、値の範囲の下端ちかく (答えが遠くか N) と、乱数の 4 種類を混ぜる。
seed 1000 以上は愚直解と突き合わせる小さい入力。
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


# seed -> (N, Q, 値の絶対値の上限 V, 取得の割合 (%), 区間の長さの上限 (0 なら制限なし), 全体を取るか)
CASES = {
    0: (8, 12, 10, 50, 0, False),
    1: (500000, 500000, 10**9, 50, 0, False),
    2: (500000, 500000, 10**9, 90, 0, False),
    3: (500000, 500000, 10**9, 10, 0, False),
    4: (500000, 500000, 10**9, 50, 32, False),
    5: (1 << 19, 500000, 10**9, 50, 0, False),
    6: (499999, 500000, 10**9, 50, 0, False),
    7: (500000, 500000, 10**9, 50, 0, True),
    8: (200000, 500000, 10**9, 50, 0, False),
    9: (1, 10, 10, 50, 0, False),
}


def main() -> None:
    seed = int(sys.argv[1])
    r = SplitMix64(seed * 1000003 + 24680)
    if seed >= 1000:
        n = 1 + r.below(40)
        q = 1 + r.below(60)
        v, get_pct, short, whole = 10, 50, 0, False
    else:
        n, q, v, get_pct, short, whole = CASES[seed]

    def val() -> int:
        return r.below(2 * v + 1) - v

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

    a = [val() for _ in range(n)]
    out = [f"{n} {q}", " ".join(map(str, a))]
    for _ in range(q):
        lo, hi = interval()
        if r.below(100) < get_pct:
            l = r.below(n)
            m = r.below(100)
            if m < 20:
                x = v + 1  # どの値よりも大きいので、答えは l ちょうど
            elif m < 40:
                x = -(v + 1)  # どの値よりも小さいので、答えは N
            elif m < 60:
                x = -v + r.below(v // 100 + 1)  # 下端の 1 % 以内。答えは遠くか N
            else:
                x = val()
            out.append(f"1 {l} {x}")
        else:
            out.append(f"0 {lo} {hi} {val()}")
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
