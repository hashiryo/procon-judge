#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""1 点代入と「x 未満になる最初の位置」の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に N Q、2 行目に a_0 ... a_{N-1}、続く Q 行が「0 p x」(a_p = x) か「1 l x」(最小の i >= l で a_i < x。無ければ N)。
値は絶対値 V 以下の整数で、V は 10^9 か 10。問いの x は絶対値 V + 1 以下で、答えが l ちょうどになる形 (a_l + 1) と、
N になる形 (どの値より小さい -V - 1) と、a_p (p は l 以上) と、乱数の 4 種類を混ぜる。seed 1000 以上は愚直解と
突き合わせる小さい入力。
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


# seed -> (N, Q, 値の絶対値の上限 V, 取得の割合 (%), 初めの並び)
CASES = {
    0: (8, 12, 10, 50, "random"),
    1: (500000, 500000, 10**9, 50, "random"),
    2: (500000, 500000, 10**9, 90, "random"),
    3: (500000, 500000, 10**9, 10, "random"),
    4: (500000, 500000, 10, 50, "random"),
    5: (500000, 500000, 10**9, 50, "descending"),
    6: (1 << 19, 500000, 10**9, 50, "random"),
    7: (499999, 500000, 10**9, 50, "random"),
    8: (1, 10, 10, 50, "random"),
    9: (500000, 500000, 10**9, 50, "ascending"),
}


def main() -> None:
    seed = int(sys.argv[1])
    r = SplitMix64(seed * 1000003 + 77777)
    if seed >= 1000:
        n = 1 + r.below(40)
        q = 1 + r.below(60)
        v = [10, 10**9][r.below(2)]
        get_pct, init = 50, "random"
    else:
        n, q, v, get_pct, init = CASES[seed]

    def val() -> int:
        return r.below(2 * v + 1) - v

    if init == "descending":
        a = [v - i * (2 * v // n) for i in range(n)]
    elif init == "ascending":
        a = [-v + i * (2 * v // n) for i in range(n)]
    else:
        a = [val() for _ in range(n)]
    out = [f"{n} {q}", " ".join(map(str, a))]
    for _ in range(q):
        if r.below(100) < get_pct:
            l = r.below(n)
            m = r.below(100)
            if m < 20:
                x = a[l] + 1  # 答えは l ちょうど
            elif m < 40:
                x = -(v + 1)  # どの値よりも小さいので、答えは N
            elif m < 60:
                p = l + r.below(n - l)
                x = a[p]  # a_p より小さい最初の位置 (p 以前)
            else:
                x = val()
            out.append(f"1 {l} {x}")
        else:
            p = r.below(n)
            x = val()
            a[p] = x
            out.append(f"0 {p} {x}")
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
