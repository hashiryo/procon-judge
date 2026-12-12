#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/dynamic-msf の入力を作る。1 行目に n と操作の数 q、続けて q 個の操作を出す。

操作は 0 u v w (辺 (u, v, w) を足す)、1 u v (生きている辺 (u, v) のうち最後に link したものを消す)、
2 (最小全域森の重みの和を問う) の 3 種類。頂点は 1 始まりで、平行辺と自己ループも出す。同じ端点の辺が
複数生きているときは、最後に link した辺から消す (実装の決まりに合わせる)。

seed 0 から 13 は本番のケース。
  0 は小さな例。1 は n = 1 の自己ループ。2 は辺なしで問いだけ。3 は全部同じ重みの乱択。
  4 は道 (n = 5 * 10^4)、5 は星。6 は重みが増えるだけ、7 は減るだけ。8 は連結でない時点が多い疎な乱択。
  9 は制約いっぱいの乱択。10 は置き換えが多い形 (同じ組を消しては別の重みで足す)。11 は平行辺と
  自己ループが多い形。12 は道の真ん中を消しては足す形。13 は頂点が少なくて辺が多い形。
seed 1000 以上は、愚直解 (brute.hpp) が解ける小さな入力 (n は 1 から 12、辺を足す操作は 20 回まで、
操作は 60 回まで)。
"""
import random
import sys

MAXN = 10**5
MAXOP = 10**5
MAXW = 10**9


class Stream:
    """操作の列と、生きている辺の LIFO の山を持つ。"""

    def __init__(self, n: int, rng: random.Random) -> None:
        self.n = n
        self.rng = rng
        self.ops: list[tuple[int, int, int, int]] = []
        self.live: dict[tuple[int, int], list[int]] = {}
        self.nonempty: list[tuple[int, int]] = []
        self.pos: dict[tuple[int, int], int] = {}

    def __len__(self) -> int:
        return len(self.ops)

    def link(self, u: int, v: int, w: int) -> None:
        if len(self.ops) >= MAXOP:
            raise RuntimeError("too many ops")
        k = (u, v) if u <= v else (v, u)
        if k not in self.live:
            self.live[k] = []
            self.pos[k] = len(self.nonempty)
            self.nonempty.append(k)
        self.live[k].append(w)
        self.ops.append((0, u, v, w))

    def cut(self, u: int, v: int) -> None:
        if len(self.ops) >= MAXOP:
            raise RuntimeError("too many ops")
        k = (u, v) if u <= v else (v, u)
        ws = self.live[k]
        ws.pop()
        self.ops.append((1, k[0], k[1], 0))
        if not ws:
            del self.live[k]
            i = self.pos.pop(k)
            last = self.nonempty.pop()
            if i < len(self.nonempty):
                self.nonempty[i] = last
                self.pos[last] = i

    def query(self) -> None:
        if len(self.ops) >= MAXOP:
            raise RuntimeError("too many ops")
        self.ops.append((2, 0, 0, 0))

    def cut_random(self) -> None:
        k = self.nonempty[self.rng.randrange(len(self.nonempty))]
        self.cut(k[0], k[1])

    def link_random(self, wmax: int = MAXW) -> None:
        self.link(self.rng.randrange(self.n), self.rng.randrange(self.n), self.rng.randint(0, wmax))

    def link_weight(self, w: int) -> None:
        """ランダムな組を、決まった重み w で足す。"""
        self.link(self.rng.randrange(self.n), self.rng.randrange(self.n), w)

    def mixed(self, count: int, p_query: int, p_cut: int, wmax: int = MAXW) -> None:
        """count 個の操作を、問い p_query %、削除 p_cut %、残りを足す、で並べる。"""
        for _ in range(count):
            if len(self.ops) >= MAXOP:
                return
            r = self.rng.randrange(100)
            if r < p_query:
                self.query()
            elif r < p_query + p_cut and self.nonempty:
                self.cut_random()
            else:
                self.link_random(wmax)


def tree_links(s: Stream, shape: str) -> None:
    """形に合わせて、頂点 0 を根にした木の辺を link する。"""
    n = s.n
    if shape == "path":
        for v in range(1, n):
            s.link(v - 1, v, s.rng.randint(0, MAXW))
    elif shape == "star":
        for v in range(1, n):
            s.link(0, v, s.rng.randint(0, MAXW))
    elif shape == "random":
        for v in range(1, n):
            s.link(s.rng.randrange(v), v, s.rng.randint(0, MAXW))
    else:
        raise ValueError(shape)


def emit(s: Stream) -> None:
    out = [f"{s.n} {len(s.ops)}"]
    for t, u, v, w in s.ops:
        if t == 0:
            out.append(f"0 {u + 1} {v + 1} {w}")
        elif t == 1:
            out.append(f"1 {u + 1} {v + 1}")
        else:
            out.append("2")
    sys.stdout.write("\n".join(out) + "\n")


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed * 1000003 + 41)
    if seed >= 1000:
        n = rng.randint(1, 12)
        s = Stream(n, rng)
        for _ in range(rng.randint(1, 60)):
            r = rng.randrange(100)
            if r < 40:
                s.query()
            elif r < 70 and s.nonempty:
                s.cut_random()
            elif len(s.ops) < MAXOP:
                s.link(rng.randrange(n), rng.randrange(n), rng.randint(0, 20))
        emit(s)
        return
    if seed == 0:
        s = Stream(3, rng)
        s.link(0, 1, 5)
        s.link(1, 2, 3)
        s.query()
        s.cut(0, 1)
        s.query()
        s.link(0, 2, 1)
        s.query()
        s.link(0, 1, 2)
        s.cut(1, 2)
        s.query()
        emit(s)
        return
    if seed == 1:
        s = Stream(1, rng)
        s.link(0, 0, 7)
        s.query()
        s.cut(0, 0)
        s.query()
        s.link(0, 0, 3)
        s.link(0, 0, 4)
        s.query()
        s.cut(0, 0)
        s.query()
        s.cut(0, 0)
        s.query()
        emit(s)
        return
    if seed == 2:
        s = Stream(5, rng)
        for _ in range(20000):
            s.query()
        emit(s)
        return
    if seed == 3:
        s = Stream(MAXN, rng)
        for _ in range(40000):
            s.link_weight(7)
        s.mixed(60000, 50, 25, 7)
        emit(s)
        return
    if seed == 4:
        s = Stream(50000, rng)
        tree_links(s, "path")
        s.mixed(50001, 50, 25)
        emit(s)
        return
    if seed == 5:
        s = Stream(50000, rng)
        tree_links(s, "star")
        s.mixed(50001, 50, 25)
        emit(s)
        return
    if seed == 6:
        # 重みが増えるだけ。足すたびに重みを上げる。
        s = Stream(MAXN, rng)
        w = 0
        for _ in range(40000):
            w = min(MAXW, w + rng.randint(0, 1000))
            s.link_weight(w)
        for _ in range(60000):
            if len(s.ops) >= MAXOP:
                break
            r = rng.randrange(100)
            if r < 50:
                s.query()
            elif r < 75 and s.nonempty:
                s.cut_random()
            else:
                w = min(MAXW, w + rng.randint(0, 1000))
                s.link_weight(w)
        emit(s)
        return
    if seed == 7:
        # 重みが減るだけ。
        s = Stream(MAXN, rng)
        w = MAXW
        for _ in range(40000):
            w = max(0, w - rng.randint(0, 1000))
            s.link_weight(w)
        for _ in range(60000):
            if len(s.ops) >= MAXOP:
                break
            r = rng.randrange(100)
            if r < 50:
                s.query()
            elif r < 75 and s.nonempty:
                s.cut_random()
            else:
                w = max(0, w - rng.randint(0, 1000))
                s.link_weight(w)
        emit(s)
        return
    if seed == 8:
        # 疎で、削除が多く、連結でない時点が多い。
        s = Stream(MAXN, rng)
        for _ in range(20000):
            s.link_random()
        s.mixed(80000, 40, 45)
        emit(s)
        return
    if seed == 9:
        # 制約いっぱいの乱択。
        s = Stream(MAXN, rng)
        for _ in range(40000):
            s.link_random()
        s.mixed(60000, 50, 25)
        emit(s)
        return
    if seed == 10:
        # 置き換えが多い形。同じ組を消しては別の重みで足す。
        s = Stream(1000, rng)
        for _ in range(5000):
            s.link_random()
        while len(s.ops) < MAXOP:
            if not s.nonempty:
                s.link_random()
                continue
            k = s.nonempty[rng.randrange(len(s.nonempty))]
            s.cut(k[0], k[1])
            if len(s.ops) >= MAXOP:
                break
            s.link(k[0], k[1], rng.randint(0, MAXW))
            if rng.randrange(4) == 0 and len(s.ops) < MAXOP:
                s.query()
        emit(s)
        return
    if seed == 11:
        # 平行辺と自己ループが多い形。頂点は少なく、組を何度も足し引きする。
        s = Stream(30, rng)
        pairs = [(u, v) for u in range(30) for v in range(u, 30)]
        for _ in range(20000):
            u, v = pairs[rng.randrange(len(pairs))]
            s.link(u, v, rng.randint(0, 3))
        s.mixed(80000, 30, 40, 3)
        emit(s)
        return
    if seed == 12:
        # 道の真ん中を消しては足す形。
        s = Stream(50000, rng)
        tree_links(s, "path")
        while len(s.ops) < MAXOP:
            v = 25000 + rng.randint(-1000, 1000)
            k = (v - 1, v) if rng.randrange(2) == 0 else (v, v + 1)
            if k in s.live:
                s.cut(k[0], k[1])
                if len(s.ops) < MAXOP:
                    s.link(k[0], k[1], rng.randint(0, MAXW))
            if rng.randrange(2) == 0 and len(s.ops) < MAXOP:
                s.query()
        emit(s)
        return
    if seed == 13:
        # 頂点が少なくて辺が多い形。
        s = Stream(2000, rng)
        for _ in range(30000):
            s.link_random()
        s.mixed(70000, 50, 25)
        emit(s)
        return
    raise SystemExit(f"unknown seed {seed}")


if __name__ == "__main__":
    main()
