#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/dynamic-bipartite の入力を作る。1 行目に n と操作の数 q、続けて q 個の操作を出す。

操作は 0 u v (辺 (u, v) を足す)、1 u v (生きている辺 (u, v) のうち最後に link したものを消す)、
2 (その時点でグラフ全体が二部グラフかを問う) の 3 種類。頂点は 1 始まりで、自己ループと平行辺も出す。
同じ端点の辺が複数生きているときは、最後に link した辺から消す (実装の決まりに合わせる)。

seed 0 から 13 は本番のケース。
  0 は小さな例。1 は n = 1 の自己ループ。2 は辺なしで問いだけ。3 は自己ループが多い乱択。
  4 は平行辺 (同じ組に何本も引く)。5 は奇閉路を作っては壊す形。6 はたくさん足してから全部消す形。
  7 は制約いっぱいの乱択。8 は寿命が真ん中ほどの辺が多い形。9 は寿命が短い辺が多い形。
  10 は頂点が少なくて辺が多い形。11 は同じ組を消しては足す置き換えが多い形。12 は星の辺がずっと
  生きている形。13 は道の辺がずっと生きている形。
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さな入力 (n は 1 から 8、辺を足す操作は 20 回まで、
操作は 60 回まで)。
"""
import random
import sys
from collections import deque

MAXN = 10**5
MAXQ = 2 * 10**5
MAXLINK = 10**5


class Stream:
    """操作の列と、生きている辺の LIFO の山を持つ。"""

    def __init__(self, n: int, rng: random.Random) -> None:
        self.n = n
        self.rng = rng
        self.ops: list[tuple[int, int, int]] = []
        self.live: dict[tuple[int, int], list[int]] = {}
        self.nonempty: list[tuple[int, int]] = []
        self.pos: dict[tuple[int, int], int] = {}

    def __len__(self) -> int:
        return len(self.ops)

    def link(self, u: int, v: int) -> None:
        if len(self.ops) >= MAXQ:
            raise RuntimeError("too many ops")
        k = (u, v) if u <= v else (v, u)
        if k not in self.live:
            self.live[k] = []
            self.pos[k] = len(self.nonempty)
            self.nonempty.append(k)
        self.live[k].append(len(self.ops))
        self.ops.append((0, u, v))

    def cut(self, u: int, v: int) -> None:
        if len(self.ops) >= MAXQ:
            raise RuntimeError("too many ops")
        k = (u, v) if u <= v else (v, u)
        ws = self.live[k]
        ws.pop()
        self.ops.append((1, k[0], k[1]))
        if not ws:
            del self.live[k]
            i = self.pos.pop(k)
            last = self.nonempty.pop()
            if i < len(self.nonempty):
                self.nonempty[i] = last
                self.pos[last] = i

    def query(self) -> None:
        if len(self.ops) >= MAXQ:
            raise RuntimeError("too many ops")
        self.ops.append((2, 0, 0))

    def cut_random(self) -> None:
        k = self.nonempty[self.rng.randrange(len(self.nonempty))]
        self.cut(k[0], k[1])

    def link_random(self) -> None:
        self.link(self.rng.randrange(1, self.n + 1), self.rng.randrange(1, self.n + 1))


def emit(n: int, ops: list[tuple[int, int, int]]) -> None:
    assert 1 <= n <= MAXN
    assert 0 <= len(ops) <= MAXQ
    assert sum(1 for t, _, _ in ops if t == 0) <= MAXLINK
    lines = [f"{n} {len(ops)}"]
    for t, a, b in ops:
        if t == 0:
            assert 1 <= a <= n and 1 <= b <= n
            lines.append(f"0 {a} {b}")
        elif t == 1:
            assert 1 <= a <= n and 1 <= b <= n
            lines.append(f"1 {a} {b}")
        else:
            lines.append("2")
    print("\n".join(lines))


def random_case(seed: int) -> None:
    rng = random.Random(seed)
    if seed == 0:
        s = Stream(4, rng)
        s.link(1, 2)
        s.link(2, 3)
        s.query()  # 二部
        s.link(1, 3)
        s.query()  # 三角形で二部でない
        s.cut(1, 3)
        s.query()  # 二部
        s.cut(2, 3)
        s.query()  # 道だけ
        s.cut(1, 2)
        s.query()  # 辺なし
        emit(s.n, s.ops)
    elif seed == 1:
        s = Stream(1, rng)
        for _ in range(3):
            s.link(1, 1)
            s.query()
            s.cut(1, 1)
            s.query()
        emit(s.n, s.ops)
    elif seed == 2:
        s = Stream(5, rng)
        for _ in range(10):
            s.query()
        emit(s.n, s.ops)
    elif seed == 3:
        # 自己ループが多い乱択。
        s = Stream(1000, rng)
        while len(s) < MAXQ:
            r = rng.random()
            if r < 0.45:
                x = rng.randrange(1, s.n + 1)
                s.link(x, x)
            elif r < 0.75 and s.nonempty:
                s.cut_random()
            else:
                s.query()
        emit(s.n, s.ops)
    elif seed == 4:
        # 平行辺。同じ組に何本も引く。
        s = Stream(3, rng)
        for _ in range(5):
            s.link(1, 2)
        s.link(2, 3)
        s.query()
        for _ in range(4):
            s.cut(1, 2)
        s.query()
        s.link(1, 2)
        s.link(3, 1)
        s.query()
        emit(s.n, s.ops)
    elif seed == 5:
        # 奇閉路を作っては壊す。
        s = Stream(4, rng)
        s.link(1, 2)
        s.link(2, 3)
        s.link(3, 4)
        s.link(4, 1)
        for _ in range(6):
            s.query()
            s.link(1, 3)
            s.query()
            s.cut(1, 3)
            s.query()
        emit(s.n, s.ops)
    elif seed == 6:
        # たくさん足してから全部消す。
        s = Stream(MAXN, rng)
        for _ in range(1000):
            s.link_random()
        s.query()
        while s.nonempty:
            s.cut_random()
            if rng.random() < 0.02:
                s.query()
        for _ in range(100):
            s.query()
        emit(s.n, s.ops)
    elif seed == 7:
        # 制約いっぱいの乱択。
        s = Stream(MAXN, rng)
        links = 0
        while len(s) < MAXQ:
            r = rng.random()
            if r < 0.5 and links < MAXLINK:
                s.link_random()
                links += 1
            elif r < 0.8 and s.nonempty:
                s.cut_random()
            else:
                s.query()
        emit(s.n, s.ops)
    elif seed == 8:
        # 寿命が真ん中ほどの辺が多い形。足してしばらくたってから消す。
        s = Stream(MAXN, rng)
        links = 0
        pending = deque()  # (消す時刻, u, v)
        target = MAXQ // 2
        while len(s) < MAXQ:
            if links < MAXLINK and (len(s) < target or not s.nonempty):
                u, v = rng.randrange(1, s.n + 1), rng.randrange(1, s.n + 1)
                s.link(u, v)
                links += 1
                pending.append((len(s) + rng.randint(MAXQ // 4, MAXQ // 2), u, v))
            elif pending and s.nonempty and (rng.random() < 0.7 or len(s) >= target):
                # 生きている組を 1 つ選んで消す。
                s.cut_random()
            else:
                s.query()
            # 期限が来たものを消す (LIFO なので、その組の最後の 1 本を消す)。
            while pending and pending[0][0] <= len(s):
                _, u, v = pending.popleft()
                k = (u, v) if u <= v else (v, u)
                if k in s.live:
                    s.cut(u, v)
        emit(s.n, s.ops)
    elif seed == 9:
        # 寿命が短い辺が多い形。
        s = Stream(MAXN, rng)
        links = 0
        live_short: list[tuple[int, int]] = []
        while len(s) < MAXQ:
            r = rng.random()
            if r < 0.45 and links < MAXLINK:
                u, v = rng.randrange(1, s.n + 1), rng.randrange(1, s.n + 1)
                s.link(u, v)
                links += 1
                live_short.append((u, v))
                if rng.random() < 0.3:
                    s.query()
            elif live_short:
                u, v = live_short.pop(rng.randrange(len(live_short)))
                k = (u, v) if u <= v else (v, u)
                if k in s.live:
                    s.cut(u, v)
                if rng.random() < 0.3:
                    s.query()
            else:
                s.query()
        emit(s.n, s.ops)
    elif seed == 10:
        # 頂点が少なくて辺が多い形。自己ループと平行辺が多い。
        s = Stream(50, rng)
        links = 0
        while len(s) < MAXQ:
            r = rng.random()
            if r < 0.55 and links < MAXLINK:
                x = rng.randrange(1, s.n + 1)
                y = x if rng.random() < 0.1 else rng.randrange(1, s.n + 1)
                s.link(x, y)
                links += 1
            elif r < 0.85 and s.nonempty:
                s.cut_random()
            else:
                s.query()
        emit(s.n, s.ops)
    elif seed == 11:
        # 同じ組を消しては足す置き換えが多い形。辺の寿命は短い。
        s = Stream(1000, rng)
        links = 0
        while len(s) < MAXQ:
            u, v = rng.randrange(1, s.n + 1), rng.randrange(1, s.n + 1)
            if links < MAXLINK:
                s.link(u, v)
                links += 1
            s.query()
            s.cut(u, v)
            if rng.random() < 0.5:
                s.query()
        emit(s.n, s.ops)
    elif seed == 12:
        # 星の辺がずっと生きていて、たまに短い辺が奇閉路を作る。
        s = Stream(MAXN, rng)
        links = 0
        for i in range(2, s.n + 1):
            s.link(1, i)
            links += 1
        while len(s) < MAXQ:
            s.query()
            if rng.random() < 0.1 and links < MAXLINK:
                x = rng.randrange(2, s.n + 1)
                s.link(x, x + 1 if x < s.n else x)
                links += 1
                s.query()
                s.cut(x, x + 1 if x < s.n else x)
        emit(s.n, s.ops)
    elif seed == 13:
        # 道の辺がずっと生きている。
        s = Stream(MAXN, rng)
        for i in range(1, s.n):
            s.link(i, i + 1)
        while len(s) < MAXQ:
            s.query()
        emit(s.n, s.ops)
    else:
        # 愚直解が解ける小さな乱択。
        n = rng.randint(1, 8)
        s = Stream(n, rng)
        links = 0
        for _ in range(rng.randint(1, 60)):
            r = rng.random()
            if r < 0.4 and links < 20:
                s.link_random()
                links += 1
            elif r < 0.7 and s.nonempty:
                s.cut_random()
            else:
                s.query()
        emit(s.n, s.ops)


if __name__ == "__main__":
    random_case(int(sys.argv[1]))
