#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/online-dc-worst の入力を作る。1 行目に n と操作の数 q、続けて q 個の操作を出す。

操作は 0 x y (辺 (x^last, y^last) を足す)、1 x y (生きている辺 (x^last, y^last) を消す)、
2 x y (x^last と y^last が連結かを問う) の 3 種類。頂点は 1 始まり。last は前の問いの答えで、
連結なら u、そうでなければ v。グラフは単純 (自己ループと重複辺が無い) にする。

seed 0 から 14 は本番のケース。
  0 は n = 1 の角。1 は小さな例。2 から 6 はつなぎ目を k 本にした道 2 本 (k = 1、2、3、8、64)。
  7 から 10 は crossfar (道 2 本、道の中の弦 (i, i + 2)、遠い端の渡る辺 far 本。far = 1、2、3、8)。
  11 は線を真ん中から順に切る形。12 は三角形の鎖。13 は線と遠い弦 (1, n) で真ん中を切っては足す形。
  14 は乱択。
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さな乱択。

ケースの形は作る側で分かっているので、問いの答えは形から決めて `known` に渡す。復号に使う last は
前の答えなので、答えを間違えると次の操作の頂点がずれて、生きていない辺を消す入力になってしまう。
乱択と小さな例だけは、連結成分のラベルを張り替える Tracker で答える。
"""
import random
import sys

MAXN = 32768
MAXQ = 100000

# 形ごとの大きさ。
SLOW_S = 4096  # つなぎ目の形の道 1 本の頂点数
CROSS_S = 4096  # crossfar の道 1 本の頂点数
LINE_LG = 15  # 線の頂点数は 2^15
TRI_LG = 12  # 三角形の数を 2^12 個
CHORD_N = 16384  # 線と遠い弦の頂点数
CHORD_CYCLES = 2000
RANDOM_N = 1000
RANDOM_Q = 10000


class Tracker:
    """連結成分のラベルを張り替えて、問いに答える。切ったときは u の側を、辺を足したときは
    小さい側を幅優先でたどる。乱択と小さな例でだけ使う。"""

    def __init__(self, n: int) -> None:
        self.adj: list[list[int]] = [[] for _ in range(n)]
        self.eu: list[int] = []
        self.ev: list[int] = []
        self.alive: list[bool] = []
        self.comp = list(range(n))
        self.size = [1] * n
        self.mark = [-1] * n
        self.cur = 0
        self.que: list[int] = []

    def visit(self, s: int) -> list[int]:
        """s の成分をたどり、頂点の列を返す。"""
        self.cur += 1
        c = self.cur
        out: list[int] = []
        que = self.que
        que.clear()
        que.append(s)
        self.mark[s] = c
        head = 0
        while head < len(que):
            x = que[head]
            head += 1
            out.append(x)
            for eid in self.adj[x]:
                if not self.alive[eid]:
                    continue
                y = self.eu[eid] ^ self.ev[eid] ^ x
                if self.mark[y] != c:
                    self.mark[y] = c
                    que.append(y)
        return out

    def link(self, u: int, v: int) -> None:
        cu, cv = self.comp[u], self.comp[v]
        if cu != cv:
            if self.size[cu] > self.size[cv]:
                u, v, cu, cv = v, u, cv, cu
            for x in self.visit(u):
                self.comp[x] = cv
            self.size[cv] += self.size[cu]
            self.size[cu] = 0
        eid = len(self.eu)
        self.eu.append(u)
        self.ev.append(v)
        self.alive.append(True)
        self.adj[u].append(eid)
        self.adj[v].append(eid)

    def cut(self, u: int, v: int) -> None:
        eid = -1
        for i in self.adj[u]:
            if self.alive[i] and (self.eu[i] ^ self.ev[i] ^ u) == v:
                eid = i
                break
        assert eid >= 0, (u, v)
        self.alive[eid] = False
        side = self.visit(u)
        if self.mark[v] == self.cur:
            return
        label = len(self.size)
        self.size.append(len(side))
        self.size[self.comp[u]] -= len(side)
        for x in side:
            self.comp[x] = label

    def connected(self, u: int, v: int) -> bool:
        return self.comp[u] == self.comp[v]


class Builder:
    """操作と、復号に使う last を持つ。track=True のときだけ Tracker で問いに答える。
    形から答えが分かるケースは track=False にし、問いは known で出す (たどる手間を省く)。"""

    def __init__(self, n: int, track: bool = True) -> None:
        self.n = n
        self.last = 0
        self.ops: list[tuple[int, int, int]] = []
        self.live: set[tuple[int, int]] = set()
        self.track = Tracker(n) if track else None

    def key(self, u: int, v: int) -> tuple[int, int]:
        return (u, v) if u <= v else (v, u)

    def link(self, u: int, v: int) -> None:
        k = self.key(u, v)
        assert 1 <= u <= self.n and 1 <= v <= self.n and u != v, (u, v)
        assert k not in self.live, (u, v)
        self.live.add(k)
        if self.track:
            self.track.link(u - 1, v - 1)
        self.ops.append((0, u ^ self.last, v ^ self.last))

    def cut(self, u: int, v: int) -> None:
        k = self.key(u, v)
        assert k in self.live, (u, v)
        self.live.remove(k)
        if self.track:
            self.track.cut(u - 1, v - 1)
        self.ops.append((1, u ^ self.last, v ^ self.last))

    def query(self, u: int, v: int) -> bool:
        ans = self.track.connected(u - 1, v - 1)
        self.ops.append((2, u ^ self.last, v ^ self.last))
        self.last = u if ans else v
        return ans

    def known(self, u: int, v: int, ans: bool) -> None:
        """形から答えが分かっている問い。生成の側の取り違えを、その場で止める。"""
        self.ops.append((2, u ^ self.last, v ^ self.last))
        self.last = u if ans else v


def case_corner() -> Builder:
    b = Builder(1, track=False)
    for _ in range(4):
        b.known(1, 1, True)
    return b


def case_small() -> Builder:
    b = Builder(8)
    b.link(1, 2), b.link(2, 3), b.link(3, 4)
    b.link(2, 4)
    b.query(1, 4)
    b.cut(2, 4)
    b.query(1, 4)
    b.cut(3, 4)
    b.query(1, 4)
    b.link(4, 5), b.link(5, 6), b.link(4, 6)
    b.query(1, 6)
    b.cut(1, 2)
    b.query(1, 6)
    b.link(1, 2)
    b.link(7, 8)
    b.query(7, 8)
    b.query(1, 8)
    for _ in range(3):
        b.cut(1, 2)
        b.query(2, 8)
        b.link(1, 2)
    return b


def case_slowcase(k: int) -> Builder:
    """つなぎ目を k 本にした道 2 本。つなぎ目の辺を切り続ける。"""
    s = SLOW_S
    b = Builder(2 * s, track=False)
    for i in range(1, s):
        b.link(i, i + 1)
    for i in range(s + 1, 2 * s):
        b.link(i, i + 1)
    joint = [(s - i, s + 1 + i) for i in range(k)]
    for u, v in joint:
        b.link(u, v)
    # つなぎ目のうち木の辺になっているのは 1 本だけなので、全部を順に切っては足す。
    # k = 1 のときは切ると非連結になり、k >= 2 なら残りのつなぎ目が渡る。
    sweeps = 3000 if k == 1 else max(300, 60000 // (3 * (k + 1)))
    for t in range(sweeps):
        for i in range(k):
            u, v = joint[(t + i) % k]
            b.cut(u, v)
            b.known(1, 2 * s, k >= 2)
            b.link(u, v)
    return b


def case_crossfar(far: int) -> Builder:
    """道 2 本を 1 本の木の辺でつなぎ、道の中に弦 (i, i + 2) を張り、遠い端どうしに渡る辺を far 本置く。"""
    s = CROSS_S
    b = Builder(2 * s, track=False)
    for i in range(1, s):
        b.link(i, i + 1)
    for i in range(s + 1, 2 * s):
        b.link(i, i + 1)
    b.link(1, s + 1)
    for i in range(1, s - 1):
        b.link(i, i + 2)
    for i in range(s + 1, 2 * s - 1):
        b.link(i, i + 2)
    crossing = [(1, s + 1)] + [(s - i, s + 1 + i) for i in range(far)]
    for e in crossing[1:]:
        b.link(*e)
    if far == 1:
        # 渡る辺が 2 本だけなので、交互に切るとどちらも必ず木の辺になる。
        e0, e1 = crossing
        for _ in range(3000):
            b.cut(*e0)
            b.known(1, 2 * s, True)
            b.link(*e0)
            b.cut(*e1)
            b.known(1, 2 * s, True)
            b.link(*e1)
    else:
        # 木の辺がどれかは実装で違うので、渡る辺を順に切っていく。木の辺に当たる回だけ
        # 代わりの辺が遠い端から見つかる。
        sweeps = max(200, 24000 // len(crossing))
        for t in range(sweeps):
            for i in range(len(crossing)):
                e = crossing[(t + i) % len(crossing)]
                b.cut(*e)
                b.known(1, 2 * s, True)
                b.link(*e)
    return b


def case_line() -> Builder:
    """線を真ん中から順に切る (Iyer、Karger、Rahul、Thorup が挙げた段つきの最悪形)。"""
    n = 1 << LINE_LG
    b = Builder(n, track=False)
    for i in range(1, n):
        b.link(i, i + 1)
    seg = [(1, n)]
    while seg:
        nxt = []
        for l, r in seg:
            if r - l < 1:
                continue
            mid = l + (r - l) // 2
            b.cut(mid, mid + 1)
            b.known(l, mid, True)
            if mid - l >= 1:
                nxt.append((l, mid))
            if r - (mid + 1) >= 1:
                nxt.append((mid + 1, r))
        seg = nxt
    return b


def case_triangle() -> Builder:
    """各頂点を三角形にして、鎖の辺を真ん中から順に切る。非木辺は側の中で打ち消える。"""
    blocks = 1 << TRI_LG
    b = Builder(3 * blocks, track=False)
    for v in range(blocks):
        a = 3 * v + 1
        b.link(a, a + 1), b.link(a + 1, a + 2), b.link(a, a + 2)
    for v in range(blocks - 1):
        b.link(3 * v + 3, 3 * v + 4)
    seg = [(0, blocks - 1)]
    while seg:
        nxt = []
        for l, r in seg:
            if r - l < 1:
                continue
            mid = l + (r - l) // 2
            b.cut(3 * mid + 3, 3 * mid + 4)
            b.known(3 * l + 1, 3 * mid + 3, True)
            if mid - l >= 1:
                nxt.append((l, mid))
            if r - (mid + 1) >= 1:
                nxt.append((mid + 1, r))
        seg = nxt
    return b


def case_chord() -> Builder:
    """線に遠い弦 (1, n) を 1 本足し、真ん中の辺と弦を交互に切っては足す。"""
    n = CHORD_N
    b = Builder(n, track=False)
    for i in range(1, n):
        b.link(i, i + 1)
    b.link(1, n)
    m = n // 2
    for _ in range(CHORD_CYCLES):
        b.cut(m, m + 1)
        b.known(1, n, True)
        b.link(m, m + 1)
        b.cut(1, n)
        b.known(1, n, True)
        b.link(1, n)
    return b


def case_random() -> Builder:
    b = Builder(RANDOM_N)
    rng = random.Random(20261216)
    live: list[tuple[int, int]] = []
    while len(b.ops) < RANDOM_Q:
        r = rng.random()
        if r < 0.35:
            u, v = rng.randrange(1, b.n + 1), rng.randrange(1, b.n + 1)
            if u == v or b.key(u, v) in b.live:
                continue
            b.link(u, v)
            live.append((u, v))
        elif r < 0.65 and live:
            j = rng.randrange(len(live))
            u, v = live[j]
            live[j] = live[-1]
            live.pop()
            b.cut(u, v)
        else:
            b.query(rng.randrange(1, b.n + 1), rng.randrange(1, b.n + 1))
    return b


def case_small_random(seed: int) -> Builder:
    rng = random.Random(seed * 7919 + 13)
    b = Builder(rng.randint(1, 10))
    live: list[tuple[int, int]] = []
    for _ in range(rng.randint(1, 80)):
        r = rng.random()
        if r < 0.4 and len(live) < 30:
            u, v = rng.randrange(1, b.n + 1), rng.randrange(1, b.n + 1)
            if u == v or b.key(u, v) in b.live:
                continue
            b.link(u, v)
            live.append((u, v))
        elif r < 0.7 and live:
            j = rng.randrange(len(live))
            u, v = live[j]
            live[j] = live[-1]
            live.pop()
            b.cut(u, v)
        else:
            b.query(rng.randrange(1, b.n + 1), rng.randrange(1, b.n + 1))
    return b


def emit(b: Builder) -> None:
    assert 1 <= b.n <= MAXN, b.n
    assert 0 < len(b.ops) <= MAXQ, len(b.ops)
    lines = [f"{b.n} {len(b.ops)}"]
    for t, x, y in b.ops:
        lines.append(f"{t} {x} {y}")
    sys.stdout.write("\n".join(lines) + "\n")


def main() -> None:
    seed = int(sys.argv[1])
    if seed == 0:
        b = case_corner()
    elif seed == 1:
        b = case_small()
    elif 2 <= seed <= 6:
        b = case_slowcase([1, 2, 3, 8, 64][seed - 2])
    elif 7 <= seed <= 10:
        b = case_crossfar([1, 2, 3, 8][seed - 7])
    elif seed == 11:
        b = case_line()
    elif seed == 12:
        b = case_triangle()
    elif seed == 13:
        b = case_chord()
    elif seed == 14:
        b = case_random()
    elif seed >= 1000:
        b = case_small_random(seed)
    else:
        raise SystemExit(f"seed {seed} は 0..14 か 1000 以上にしてください")
    emit(b)


if __name__ == "__main__":
    main()
