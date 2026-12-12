#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""洛谷 P4556 の入力を作る。seed を 1 つ受け取り、その番号のケースを stdout に出す。

1 行目に n m、続く n - 1 行に辺 a b、続く m 行に配布 x y z (すべて 1 始まり)。
seed 0 から 11 は本番のケース:
  0 は問題文の例 (n = 5、m = 3)。
  1 は n = 1、m = 1 (道が 1 頂点だけ)。
  2 は n = 2 で、同じ頂点に 3 つの種類が同じ数だけ置かれる (同じ数なら番号の小さい種類)。
  3 は星 (頂点 1 が中心) で n = m = 5000。
  4 は頂点 1 から 2、3、... と伸びる道で n = m = 10^5 (木が深い)。
  5 は乱択の木で n = m = 10^5、種類は 10^5 まで。
  6 は乱択の木で n = m = 10^5、種類は 1 から 3 だけ (同じ数が並ぶ)。
  7 は道の両端 (1 と n) の配布だけで n = m = 10^5。
  8 は n = 1 で配布が 10^5 回 (1 頂点に種類が集まる)。
  9 は乱択の木で n = 5 * 10^4、m = 10^5 (配布が頂点より多い)。
  10 は乱択の木で n = m = 10^5、種類は 1 だけ。
  11 は深さ 3 の完全 3 分木に近い形で n = m = 10^5。
seed 1000 以上は、n <= 25、m <= 30 の小さな入力を出す (愚直解 brute.hpp 用)。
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


def random_tree(rng: SplitMix64, n: int, scramble: bool = True) -> list[tuple[int, int]]:
    """各頂点 i (2 以上) の親を 1..i-1 から選ぶ。番号を入れ替えて形を崩す。"""
    par = [0, 0] + [rng.below(i - 1) + 1 for i in range(2, n + 1)]
    perm = list(range(n + 1))
    if scramble:
        for i in range(n, 1, -1):
            j = rng.below(i) + 1
            perm[i], perm[j] = perm[j], perm[i]
    return [(perm[i], perm[par[i]]) for i in range(2, n + 1)]


def path_tree(rng: SplitMix64, n: int, scramble: bool = True) -> list[tuple[int, int]]:
    perm = list(range(n + 1))
    if scramble:
        for i in range(n, 1, -1):
            j = rng.below(i) + 1
            perm[i], perm[j] = perm[j], perm[i]
    return [(perm[i], perm[i + 1]) for i in range(1, n)]


def emit(n: int, edges: list[tuple[int, int]], qs: list[tuple[int, int, int]]) -> str:
    out = [f"{n} {len(qs)}"]
    out += [f"{a} {b}" for a, b in edges]
    out += [f"{x} {y} {z}" for x, y, z in qs]
    return "\n".join(out)


def random_qs(rng: SplitMix64, n: int, m: int, zmax: int) -> list[tuple[int, int, int]]:
    return [(rng.below(n) + 1, rng.below(n) + 1, rng.below(zmax) + 1) for _ in range(m)]


def main() -> None:
    seed = int(sys.argv[1])
    rng = SplitMix64(seed * 1000003 + 17)
    if seed >= 1000:
        n = rng.between(1, 25)
        m = rng.between(1, 30)
        edges = random_tree(rng, n) if n > 1 else []
        qs = [(rng.below(n) + 1, rng.below(n) + 1, rng.between(1, 4)) for _ in range(m)]
        print(emit(n, edges, qs))
        return
    if seed == 0:
        print("5 3\n1 2\n3 1\n3 4\n5 3\n2 3 3\n1 5 2\n3 3 3")
        return
    if seed == 1:
        print("1 1\n1 1 1")
        return
    if seed == 2:
        print("2 3\n1 2\n1 2 1\n2 2 2\n2 1 3")
        return
    if seed == 3:
        n, m = 5000, 5000
        edges = [(1, i) for i in range(2, n + 1)]
        qs = random_qs(rng, n, m, 5000)
        print(emit(n, edges, qs))
        return
    if seed == 4:
        n, m = 100000, 100000
        edges = path_tree(rng, n)
        qs = random_qs(rng, n, m, 100000)
        print(emit(n, edges, qs))
        return
    if seed == 5:
        n, m = 100000, 100000
        edges = random_tree(rng, n)
        qs = random_qs(rng, n, m, 100000)
        print(emit(n, edges, qs))
        return
    if seed == 6:
        n, m = 100000, 100000
        edges = random_tree(rng, n)
        qs = random_qs(rng, n, m, 3)
        print(emit(n, edges, qs))
        return
    if seed == 7:
        n, m = 100000, 100000
        edges = path_tree(rng, n, scramble=False)
        qs = [(1, n, rng.below(100000) + 1) for _ in range(m)]
        print(emit(n, edges, qs))
        return
    if seed == 8:
        n, m = 1, 100000
        qs = [(1, 1, rng.below(100000) + 1) for _ in range(m)]
        print(emit(n, [], qs))
        return
    if seed == 9:
        n, m = 50000, 100000
        edges = random_tree(rng, n)
        qs = random_qs(rng, n, m, 50000)
        print(emit(n, edges, qs))
        return
    if seed == 10:
        n, m = 100000, 100000
        edges = random_tree(rng, n)
        qs = random_qs(rng, n, m, 1)
        print(emit(n, edges, qs))
        return
    # seed 11: 完全 3 分木に近い形。
    n, m = 100000, 100000
    edges = [(i // 3 + 1, i) for i in range(2, n + 1)]
    qs = random_qs(rng, n, m, 1000)
    print(emit(n, edges, qs))


if __name__ == "__main__":
    main()
