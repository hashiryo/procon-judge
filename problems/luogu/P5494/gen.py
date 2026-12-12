#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P5494 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に n m、2 行目に a_1 .. a_n (値 1..n の最初の個数)、続く m 行に操作。
操作は 0 p x y、1 p t、2 p x q、3 p x y、4 p k のどれか (1 始まり)。多重集合の番号は
最初が 1 で、操作 0 のたびに 2 から順に増える。操作 1 で消した集合は以後に出さない。
seed 0 から 11 は本番のケース:
  0 は問題文の例。
  1 は n = 1 で、k 番目が無い問いと 1 個だけ足す操作。
  2 は n = 5 で、範囲の端 (x = 1、y = n、x = y) の切り出しと併合。
  3 は n = m = 2 * 10^5 で、5 種類を乱択で混ぜる。
  4 は n = m = 2 * 10^5 で、切り出し (操作 0) を多くする (集合が細かく分かれる)。
  5 は n = m = 2 * 10^5 で、併合 (操作 1) を多くする。
  6 は n = 1000、m = 2 * 10^5 で、個数の加算と k 番目を多くする。
  7 は n = m = 2 * 10^5、最初の個数をすべて m にする (個数が大きい)。
  8 は端の切り出しだけを並べる (x = 1、y = n、x = y)。
  9 は最初の集合への問い (操作 3) だけを並べる。
  10 は細かく切ってから各集合に問いを並べる。
  11 は無い k 番目 (集合の個数より大きい k) を多くする。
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


def build(rng: SplitMix64, n: int, m: int, kinds: str, a_max: int = 5) -> tuple[list[int], list[str]]:
    """kinds の文字から操作の種類を選んで m 個の操作を作る。消した集合は使わない。"""
    a = [rng.below(a_max + 1) for _ in range(n)]
    live = [1]
    ops = []
    next_id = 2
    for _ in range(m):
        for _try in range(50):
            k = kinds[rng.below(len(kinds))]
            p = live[rng.below(len(live))]
            if k == "0" and len(live) < 200000:
                x = rng.below(n) + 1
                y = rng.below(n) + 1
                if x > y:
                    x, y = y, x
                ops.append(f"0 {p} {x} {y}")
                live.append(next_id)
                next_id += 1
                break
            if k == "1" and len(live) >= 1:
                # 併合する相手は、p 以外の生きている集合。
                other = live[rng.below(len(live))]
                if other == p:
                    continue
                ops.append(f"1 {p} {other}")
                live.remove(other)
                break
            if k == "2":
                ops.append(f"2 {p} {rng.below(m) + 1} {rng.below(n) + 1}")
                break
            if k == "3":
                x = rng.below(n) + 1
                y = rng.below(n) + 1
                if x > y:
                    x, y = y, x
                ops.append(f"3 {p} {x} {y}")
                break
            if k == "4":
                ops.append(f"4 {p} {rng.below(m + 1) + 1}")
                break
    return a, ops


def emit(n: int, a: list[int], ops: list[str]) -> str:
    return "\n".join([f"{n} {len(ops)}", " ".join(map(str, a))] + ops)


def main() -> None:
    seed = int(sys.argv[1])
    rng = SplitMix64(seed * 1000003 + 29)
    if seed >= 1000:
        n = rng.between(1, 20)
        m = rng.between(1, 40)
        a, ops = build(rng, n, m, "01234", a_max=3)
        print(emit(n, a, ops))
        return
    if seed == 0:
        print("5 12\n0 0 0 0 0\n2 1 1 1\n2 1 1 2\n2 1 1 3\n3 1 1 3\n4 1 2\n2 1 1 4\n2 1 1 5\n0 1 2 4\n2 2 1 4\n3 2 2 4\n1 1 2\n4 1 3")
        return
    if seed == 1:
        print("1 2\n0\n4 1 1\n2 1 1 1")
        return
    if seed == 2:
        print("5 8\n1 2 3 0 0\n0 1 1 5\n0 1 2 2\n1 1 2\n3 1 1 5\n4 1 6\n4 1 7\n0 1 1 1\n3 1 1 5")
        return
    if seed == 3:
        n = m = 200000
        a, ops = build(rng, n, m, "01234", a_max=3)
        print(emit(n, a, ops))
        return
    if seed == 4:
        n = m = 200000
        a, ops = build(rng, n, m, "00034", a_max=3)
        print(emit(n, a, ops))
        return
    if seed == 5:
        n = m = 200000
        a = [rng.below(4) for _ in range(n)]
        ops = []
        live = [1]
        nxt = 2
        # 先に半分ほど細かく切り、あとで併合する。
        for _ in range(m // 2):
            p = live[rng.below(len(live))]
            x = rng.below(n) + 1
            y = rng.below(n) + 1
            if x > y:
                x, y = y, x
            ops.append(f"0 {p} {x} {y}")
            live.append(nxt)
            nxt += 1
        while len(ops) < m and len(live) > 1:
            p = live[rng.below(len(live))]
            other = live[rng.below(len(live))]
            if other == p:
                continue
            ops.append(f"1 {p} {other}")
            live.remove(other)
        while len(ops) < m:
            ops.append(f"3 {live[0]} 1 {n}")
        print(emit(n, a, ops))
        return
    if seed == 6:
        n, m = 1000, 200000
        a, ops = build(rng, n, m, "2224", a_max=5)
        print(emit(n, a, ops))
        return
    if seed == 7:
        n = m = 200000
        a = [m] * n
        _, ops = build(rng, n, m, "0324", a_max=1)
        print(emit(n, a, ops))
        return
    if seed == 8:
        n = m = 200000
        a = [rng.below(4) for _ in range(n)]
        ops = []
        live = [1]
        nxt = 2
        for i in range(m):
            p = live[rng.below(len(live))]
            r = rng.below(3)
            if r == 0:
                ops.append(f"0 {p} 1 {n}")
            elif r == 1:
                x = rng.below(n) + 1
                ops.append(f"0 {p} {x} {x}")
            else:
                ops.append(f"3 {p} 1 {n}")
                continue
            live.append(nxt)
            nxt += 1
        print(emit(n, a, ops))
        return
    if seed == 9:
        n = m = 200000
        a = [rng.below(6) for _ in range(n)]
        ops = []
        for _ in range(m):
            x = rng.below(n) + 1
            y = rng.below(n) + 1
            if x > y:
                x, y = y, x
            ops.append(f"3 1 {x} {y}")
        print(emit(n, a, ops))
        return
    if seed == 10:
        n = m = 200000
        a = [rng.below(4) for _ in range(n)]
        ops = []
        live = [1]
        nxt = 2
        # 3000 個ほどに細かく切ってから、問いを並べる。
        for _ in range(3000):
            p = live[rng.below(len(live))]
            x = rng.below(n) + 1
            y = rng.below(n) + 1
            if x > y:
                x, y = y, x
            ops.append(f"0 {p} {x} {y}")
            live.append(nxt)
            nxt += 1
        while len(ops) < m:
            p = live[rng.below(len(live))]
            r = rng.below(3)
            if r == 0:
                x = rng.below(n) + 1
                y = rng.below(n) + 1
                if x > y:
                    x, y = y, x
                ops.append(f"3 {p} {x} {y}")
            elif r == 1:
                ops.append(f"4 {p} {rng.below(1000) + 1}")
            else:
                ops.append(f"2 {p} {rng.below(5) + 1} {rng.below(n) + 1}")
        print(emit(n, a, ops))
        return
    # seed 11: 無い k 番目を多くする。
    n = m = 200000
    a = [rng.below(3) for _ in range(n)]
    ops = []
    for _ in range(m):
        r = rng.below(4)
        if r == 0:
            ops.append(f"4 1 {rng.below(4 * n) + 1}")
        elif r == 1:
            ops.append(f"2 1 {rng.below(3) + 1} {rng.below(n) + 1}")
        elif r == 2:
            x = rng.below(n) + 1
            y = rng.below(n) + 1
            if x > y:
                x, y = y, x
            ops.append(f"3 1 {x} {y}")
        else:
            ops.append(f"4 1 {rng.below(n) + 1}")
    print(emit(n, a, ops))


if __name__ == "__main__":
    main()
