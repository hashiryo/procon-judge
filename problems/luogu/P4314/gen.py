#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P4314 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に n、2 行目に A_1 .. A_n、3 行目に m、続く m 行に操作。操作は Q l r、A l r、
P l r z、C l r z (1 始まり、r を含む)。
seed 0 から 11 は本番のケース:
  0 は問題文の例。
  1 は n = 1 で、加算・代入・2 種類の問いを並べる。
  2 は n = m = 10^5 で、4 種類を乱択で混ぜる。
  3 は代入 (C) と歴史最大 (A) だけを並べる。
  4 は加算 (P) と今の最大 (Q) だけを並べる。
  5 は問い (Q と A) だけを n = m = 10^5 に並べる。
  6 は値域を負の側 (-10^9 から -1) に寄せる。
  7 は値域を 32 bit の端 (10^9 の前後) に寄せる。
  8 は区間全体への代入と加算を交互に重ねる。
  9 は小さい範囲への代入を多くする。
  10 は代入のあとに加算を重ね、歴史最大を問う。
  11 は n = 10^5、m = 10^5 で、代入と加算を半々に混ぜる。
seed 1000 以上は、n <= 20、m <= 40 の小さな入力を出す (愚直解 brute.hpp 用)。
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
        return self.next() % n

    def between(self, lo: int, hi: int) -> int:
        return lo + self.below(hi - lo + 1)


def emit(n: int, a: list[int], ops: list[str]) -> str:
    return "\n".join([str(n), " ".join(map(str, a)), str(len(ops))] + ops)


def main() -> None:
    seed = int(sys.argv[1])
    rng = SplitMix64(seed * 1000003 + 53)
    BIG = 1_000_000_000
    if seed >= 1000:
        n = rng.between(1, 20)
        m = rng.between(1, 40)
        a = [rng.between(-10, 10) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = l + rng.below(n - l + 1)
            k = rng.below(4)
            if k == 0:
                ops.append(f"Q {l} {r}")
            elif k == 1:
                ops.append(f"A {l} {r}")
            elif k == 2:
                ops.append(f"P {l} {r} {rng.between(-5, 5)}")
            else:
                ops.append(f"C {l} {r} {rng.between(-10, 10)}")
        print(emit(n, a, ops))
        return
    if seed == 0:
        print(
            "10\n-62 -83 -9 -70 79 -78 -31 40 -18 -5\n20\n"
            "A 2 7\nA 4 4\nQ 4 4\nP 2 2 -74\nP 7 9 -71\nP 7 10 -8\nA 10 10\nA 5 9\n"
            "C 1 8 10\nQ 6 6\nQ 8 10\nA 1 7\nP 9 9 96\nA 5 5\nP 8 10 -53\nP 6 6 5\n"
            "A 10 10\nA 4 4\nQ 1 5\nP 4 9 -69"
        )
        return
    if seed == 1:
        print("1\n5\n8\nQ 1 1\nA 1 1\nP 1 1 -7\nQ 1 1\nC 1 1 3\nA 1 1\nP 1 1 10\nQ 1 1")
        return
    if seed == 2:
        n = m = 100000
        a = [rng.between(-BIG, BIG) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = l + rng.below(n - l + 1)
            k = rng.below(4)
            if k == 0:
                ops.append(f"Q {l} {r}")
            elif k == 1:
                ops.append(f"A {l} {r}")
            elif k == 2:
                ops.append(f"P {l} {r} {rng.between(-BIG, BIG)}")
            else:
                ops.append(f"C {l} {r} {rng.between(-BIG, BIG)}")
        print(emit(n, a, ops))
        return
    if seed == 3:
        n = m = 100000
        a = [rng.between(-1000, 1000) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = l + rng.below(n - l + 1)
            if rng.below(2):
                ops.append(f"A {l} {r}")
            else:
                ops.append(f"C {l} {r} {rng.between(-1000, 1000)}")
        print(emit(n, a, ops))
        return
    if seed == 4:
        n = m = 100000
        a = [rng.between(-1000, 1000) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = l + rng.below(n - l + 1)
            if rng.below(2):
                ops.append(f"Q {l} {r}")
            else:
                ops.append(f"P {l} {r} {rng.between(-50, 50)}")
        print(emit(n, a, ops))
        return
    if seed == 5:
        n = m = 100000
        a = [rng.between(-BIG, BIG) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = l + rng.below(n - l + 1)
            ops.append(f"{'Q' if rng.below(2) else 'A'} {l} {r}")
        print(emit(n, a, ops))
        return
    if seed == 6:
        n = m = 100000
        a = [rng.between(-BIG, -1) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = l + rng.below(n - l + 1)
            k = rng.below(4)
            if k == 0:
                ops.append(f"Q {l} {r}")
            elif k == 1:
                ops.append(f"A {l} {r}")
            elif k == 2:
                ops.append(f"P {l} {r} {rng.between(-1000, 1000)}")
            else:
                ops.append(f"C {l} {r} {rng.between(-BIG, -1)}")
        print(emit(n, a, ops))
        return
    if seed == 7:
        n = m = 100000
        a = [rng.between(BIG - 5, BIG + 5) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = l + rng.below(n - l + 1)
            k = rng.below(4)
            if k == 0:
                ops.append(f"Q {l} {r}")
            elif k == 1:
                ops.append(f"A {l} {r}")
            elif k == 2:
                ops.append(f"P {l} {r} {rng.between(-1000, 1000)}")
            else:
                ops.append(f"C {l} {r} {rng.between(BIG - 1000, BIG + 1000)}")
        print(emit(n, a, ops))
        return
    if seed == 8:
        n = m = 100000
        a = [rng.between(-BIG, BIG) for _ in range(n)]
        ops = []
        for i in range(m):
            if i % 3 == 0:
                ops.append(f"C 1 {n} {rng.between(-BIG, BIG)}")
            elif i % 3 == 1:
                ops.append(f"P 1 {n} {rng.between(-1000, 1000)}")
            else:
                ops.append(f"A 1 {n}")
        print(emit(n, a, ops))
        return
    if seed == 9:
        n = m = 100000
        a = [rng.between(-1000, 1000) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = min(n, l + rng.below(10))
            if rng.below(3) == 0:
                ops.append(f"C {l} {r} {rng.between(-1000, 1000)}")
            else:
                ops.append(f"Q {l} {r}")
        print(emit(n, a, ops))
        return
    if seed == 10:
        n = m = 100000
        a = [rng.between(-1000, 1000) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = l + rng.below(n - l + 1)
            k = rng.below(5)
            if k == 0:
                ops.append(f"C {l} {r} {rng.between(-1000, 1000)}")
            elif k == 1:
                ops.append(f"P {l} {r} {rng.between(-100, 100)}")
            elif k == 2:
                ops.append(f"A {l} {r}")
            elif k == 3:
                ops.append(f"Q {l} {r}")
            else:
                ops.append(f"P {l} {r} {rng.between(-100, 100)}")
        print(emit(n, a, ops))
        return
    # seed 11: 代入と加算を半々。
    n = m = 100000
    a = [rng.between(-BIG, BIG) for _ in range(n)]
    ops = []
    for _ in range(m):
        l = rng.below(n) + 1
        r = l + rng.below(n - l + 1)
        k = rng.below(4)
        if k == 0:
            ops.append(f"C {l} {r} {rng.between(-BIG, BIG)}")
        elif k == 1:
            ops.append(f"P {l} {r} {rng.between(-BIG, BIG)}")
        elif k == 2:
            ops.append(f"Q {l} {r}")
        else:
            ops.append(f"A {l} {r}")
    print(emit(n, a, ops))

if __name__ == "__main__":
    main()
