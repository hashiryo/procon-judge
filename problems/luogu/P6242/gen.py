#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P6242 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に n m、2 行目に A_1 .. A_n、続く m 行に操作。操作は 1 l r k (加算)、2 l r v (chmin)、
3 l r (和)、4 l r (最大)、5 l r (歴史最大)。
seed 0 から 11 は本番のケース:
  0 は問題文の例。
  1 は n = 1 で、加算と chmin と 3 種類の問いを並べる。
  2 は n = m = 5 * 10^5 で、5 種類を乱択で混ぜる。
  3 は加算だけを n = m = 5 * 10^5 回。
  4 は chmin だけを n = m = 5 * 10^5 回 (値は大きい方から徐々に下げる)。
  5 は最初に少し書き換えてから、問い (和・最大・歴史最大) だけを並べる。
  6 は値と加算を端 (|A| = 5 * 10^8、|k| = 2000) に寄せる。
  7 は区間全体への加算と chmin を交互に重ねる。
  8 は n = 5 * 10^5 で問いが多く、書き換えは少ない。
  9 は n = 10^5 で、区間全体の chmin を下がる向きに重ねる。
  10 は小さい範囲への加算と chmin を混ぜ、歴史最大を問う。
  11 は n = 5000、m = 5 * 10^5 で、小さい列に多くの操作を並べる。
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
    return "\n".join([f"{n} {len(ops)}", " ".join(map(str, a))] + ops)


def main() -> None:
    seed = int(sys.argv[1])
    rng = SplitMix64(seed * 1000003 + 41)
    V = 500_000_000
    if seed >= 1000:
        n = rng.between(1, 20)
        m = rng.between(1, 40)
        a = [rng.between(-10, 10) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = rng.below(n) + 1
            if l > r:
                l, r = r, l
            k = rng.below(5)
            if k == 0:
                ops.append(f"1 {l} {r} {rng.between(-5, 5)}")
            elif k == 1:
                ops.append(f"2 {l} {r} {rng.between(-10, 10)}")
            else:
                ops.append(f"{k + 1} {l} {r}")
        print(emit(n, a, ops))
        return
    if seed == 0:
        print("5 6\n1 2 3 4 5\n3 2 5\n1 1 3 3\n4 2 4\n2 3 4 1\n5 1 5\n3 1 4")
        return
    if seed == 1:
        print("1 6\n-3\n1 1 1 5\n4 1 1\n2 1 1 1\n5 1 1\n1 1 1 -10\n3 1 1")
        return
    if seed == 2:
        n = m = 500000
        a = [rng.between(-V, V) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = rng.below(n) + 1
            if l > r:
                l, r = r, l
            k = rng.below(5)
            if k == 0:
                ops.append(f"1 {l} {r} {rng.between(-2000, 2000)}")
            elif k == 1:
                ops.append(f"2 {l} {r} {rng.between(-V, V)}")
            else:
                ops.append(f"{k + 1} {l} {r}")
        print(emit(n, a, ops))
        return
    if seed == 3:
        n = m = 500000
        a = [rng.between(-V, V) for _ in range(n)]
        ops = []
        for _ in range(m):
            if rng.below(3) == 0:
                l = rng.below(n) + 1
                r = rng.below(n) + 1
                if l > r:
                    l, r = r, l
                ops.append(f"3 {l} {r}")
            else:
                l = rng.below(n) + 1
                r = rng.below(n) + 1
                if l > r:
                    l, r = r, l
                ops.append(f"1 {l} {r} {rng.between(-2000, 2000)}")
        print(emit(n, a, ops))
        return
    if seed == 4:
        n = m = 500000
        a = [rng.between(-V, V) for _ in range(n)]
        ops = []
        for i in range(m):
            l = rng.below(n) + 1
            r = rng.below(n) + 1
            if l > r:
                l, r = r, l
            v = V - (V // m) * i
            ops.append(f"2 {l} {r} {v}")
        print(emit(n, a, ops))
        return
    if seed == 5:
        n = 500000
        a = [rng.between(-1000, 1000) for _ in range(n)]
        ops = []
        for _ in range(1000):
            l = rng.below(n) + 1
            r = rng.below(n) + 1
            if l > r:
                l, r = r, l
            if rng.below(2):
                ops.append(f"1 {l} {r} {rng.between(-100, 100)}")
            else:
                ops.append(f"2 {l} {r} {rng.between(-1000, 1000)}")
        while len(ops) < 500000:
            l = rng.below(n) + 1
            r = rng.below(n) + 1
            if l > r:
                l, r = r, l
            ops.append(f"{rng.between(3, 5)} {l} {r}")
        print(emit(n, a, ops))
        return
    if seed == 6:
        n = m = 500000
        a = [rng.between(V - 5, V) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = rng.below(n) + 1
            if l > r:
                l, r = r, l
            k = rng.below(5)
            if k == 0:
                ops.append(f"1 {l} {r} {rng.between(-2000, 2000)}")
            elif k == 1:
                ops.append(f"2 {l} {r} {rng.between(V - 2000, V)}")
            else:
                ops.append(f"{k + 1} {l} {r}")
        print(emit(n, a, ops))
        return
    if seed == 7:
        n = m = 500000
        a = [rng.between(-V, V) for _ in range(n)]
        ops = []
        for i in range(m):
            if i % 3 == 0:
                ops.append(f"2 1 {n} {V - (V // m) * i}")
            elif i % 3 == 1:
                ops.append(f"1 1 {n} {rng.between(-2000, 2000)}")
            else:
                ops.append(f"5 1 {n}")
        print(emit(n, a, ops))
        return
    if seed == 8:
        n = 500000
        a = [rng.between(-V, V) for _ in range(n)]
        ops = []
        for _ in range(500):
            l = rng.below(n) + 1
            r = rng.below(n) + 1
            if l > r:
                l, r = r, l
            ops.append(f"1 {l} {r} {rng.between(-2000, 2000)}")
        while len(ops) < 500000:
            l = rng.below(n) + 1
            r = rng.below(n) + 1
            if l > r:
                l, r = r, l
            ops.append(f"{rng.between(3, 5)} {l} {r}")
        print(emit(n, a, ops))
        return
    if seed == 9:
        n = m = 100000
        a = [rng.between(-V, V) for _ in range(n)]
        ops = []
        for i in range(m):
            ops.append(f"2 1 {n} {V - (V // m) * i}")
        print(emit(n, a, ops))
        return
    if seed == 10:
        n = m = 500000
        a = [rng.between(-10, 10) for _ in range(n)]
        ops = []
        for _ in range(m):
            l = rng.below(n) + 1
            r = min(n, l + rng.below(20))
            k = rng.below(4)
            if k == 0:
                ops.append(f"1 {l} {r} {rng.between(-5, 5)}")
            elif k == 1:
                ops.append(f"2 {l} {r} {rng.between(-10, 10)}")
            else:
                ops.append(f"{rng.between(4, 5)} {l} {r}")
        print(emit(n, a, ops))
        return
    # seed 11: 小さい列に多くの操作。
    n, m = 5000, 500000
    a = [rng.between(-100, 100) for _ in range(n)]
    ops = []
    for _ in range(m):
        l = rng.below(n) + 1
        r = rng.below(n) + 1
        if l > r:
            l, r = r, l
        k = rng.below(5)
        if k == 0:
            ops.append(f"1 {l} {r} {rng.between(-2000, 2000)}")
        elif k == 1:
            ops.append(f"2 {l} {r} {rng.between(-100, 100)}")
        else:
            ops.append(f"{k + 1} {l} {r}")
    print(emit(n, a, ops))


if __name__ == "__main__":
    main()
