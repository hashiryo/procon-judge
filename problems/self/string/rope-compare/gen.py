#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""永続の列の木のコピー＆ペーストと部分列の比較の入力を、seed を 1 つ受け取って stdout に出す。

列の長さだけを覚えておいて、位置が範囲に収まるクエリを作る。文字は英小文字で、初期の文字列の長さは 1 以上 M 以下。
seed 0 は小さいケース、seed 1 から 11 は本番の大きさのケース、seed 1000 以上は愚直解と突き合わせる小さいケース。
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

    def range(self, lo: int, hi: int) -> int:
        return lo + self.below(hi - lo + 1)


def make_string(rng: SplitMix64, n: int, alphabet: str) -> str:
    return "".join(alphabet[rng.below(len(alphabet))] for _ in range(n))


def build_ops(seed: int, m: int, s: str, q: int, copy_percent: int, kind: str) -> list[str]:
    """長さだけを追いながら、範囲の収まるクエリを Q 個作る。kind で長さの選び方を変える。"""
    rng = SplitMix64(seed * 1_000_003 + 7)
    n = len(s)
    ops = []
    for _ in range(q):
        if rng.below(100) < copy_percent:
            a = rng.below(n + 1)
            if kind == "short":
                b = min(n, a + rng.below(65))
            elif kind == "front":
                b = min(n, a + rng.range(1, max(1, n // 8)))
            else:
                b = rng.range(a, n)
            c = rng.below(n + 1)
            ops.append(f"0 {a} {b} {c}")
            n = min(m, n + (b - a))
        else:
            if kind == "near":  # 近い位置の 2 つの部分列 (lcp が長くなりやすい)
                a = rng.below(n + 1)
                c = min(n, a + rng.below(4))
                b = rng.range(a, n)
                d = rng.range(c, n)
            elif kind == "half":  # 同じ列の前半と後半
                a, b = 0, n
                c, d = n // 2, n
            else:  # 一様
                a = rng.below(n + 1)
                b = rng.range(a, n)
                c = rng.below(n + 1)
                d = rng.range(c, n)
            ops.append(f"1 {a} {b} {c} {d}")
    return ops


# seed -> (M, 初期の文字列の長さ, Q, アルファベット, コピーの割合, 長さの選び方, 初期列の作り方)
CASES = {
    1: (100000, 100000, 100000, "abcdefghijklmnopqrstuvwxyz", 50, "uniform", "random"),
    2: (100000, 100000, 100000, "a", 50, "uniform", "random"),
    3: (100000, 100000, 100000, "ab", 50, "near", "random"),
    4: (100000, 100000, 100000, "abcd", 60, "short", "random"),
    5: (2, 1, 1000, "ab", 50, "uniform", "random"),
    6: (1, 1, 1000, "ab", 50, "uniform", "random"),
    7: (100000, 1000, 100000, "abc", 60, "front", "random"),
    8: (100000, 100000, 100000, "abcd", 30, "near", "random"),
    9: (100000, 100000, 100000, "abcdefghijklmnopqrstuvwxyz", 10, "uniform", "random"),
    10: (100000, 100000, 100000, "abc", 90, "short", "random"),
    11: (100000, 100000, 100000, "ab", 50, "half", "random"),
}


def main() -> None:
    seed = int(sys.argv[1])
    rng = SplitMix64(seed * 1_000_003 + 1)
    if seed == 0:
        m, n0, q = 60, 40, 300
        alphabet = "abc"
        init = make_string(rng, n0, alphabet)
        ops = build_ops(seed, m, init, q, 50, "uniform")
    elif seed in CASES:
        m, n0, q, alphabet, cp, kind, how = CASES[seed]
        init = make_string(rng, n0, alphabet)
        ops = build_ops(seed, m, init, q, cp, kind)
    elif seed >= 1000:
        m = rng.range(1, 40)
        n0 = rng.range(1, m)
        q = rng.range(1, 60)
        alphabet = "abcd"[: rng.range(1, 4)]
        init = make_string(rng, n0, alphabet)
        ops = build_ops(seed, m, init, q, rng.range(0, 100), "uniform")
    else:
        raise SystemExit(f"seed {seed} は 0 から {max(CASES)} か、1000 以上にしてください")
    out = [str(m), init, str(len(ops))]
    out.extend(ops)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
