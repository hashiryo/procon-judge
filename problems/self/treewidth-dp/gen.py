#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/treewidth-dp の入力を作る。

1 行目に n m c、続けて m 行に辺 u v (u < v、0 <= u, v < n)、続けて n 行に袋の情報
(s と s 個の頂点)、最後に n - 1 行に袋の木の辺 (親 子) を出す。袋は 0 から n - 1 の番号で、
根は袋 0 で、袋の大きさは 1 から 3。木幅は 2 以下で、袋と木の辺はそのグラフの木分解になる。

グラフと分解は同時に作る。手順は次の 4 つで、どれも木幅 2 以下のグラフと正しい木分解を作る。
  - 辺の無い頂点を足す: 新しい袋 {v} を作り、好きな既存の袋の子にする。
  - 頂点を足す: 既存の頂点 a を含む袋 X の子として袋 {v, a} を作り、辺 (v, a) を足す。
  - 辺の上に頂点を足す: 既存の辺 (a, b) を含む袋 X の子として袋 {v, a, b} を作り、辺 (v, a) と (v, b) を足す。
    もとの辺 (a, b) を残せば並列 (三角形)、消せば直列 (辺の分割) にあたる。
  - 2 つのグラフを 1 点でつなぐ: 新しい頂点の列を、既存の 1 つの頂点から生やす。
足した袋は子であるから、頂点を含む袋は袋の木の上で連結になる。新しい頂点を袋に入れるのは自分の袋だけで、
辺は自分の袋の中の頂点との間だけに引くので、どの辺も自分の袋が覆う。

seed 0 から 19 は本番のケース。
  0: 例 (三角形 0-1-2 と道 2-3-4、n = 5、c = 3)
  1: n = 0 (頂点も辺も袋も無い、c = 3)
  2: n = 1、辺 0 本 (袋は {0} の 1 個、c = 4)
  3: 辺 0 本 (n = 100000。袋 {u} を鎖につないだ形、c = 4)
  4: 木 (n = 100000。頂点 v を 0 から v - 1 の乱択に辺でつないだ再帰的な木、c = 3)
  5: 木 (星。n = 100000、中心 0、c = 4)
  6: 閉路 (偶数。n = 100000、c = 3)
  7: 閉路 (奇数。n = 99999、c = 4)
  8: 外平面 (n = 100000。多角形を境界の辺から乱択に三角形分割した極大外平面、c = 3)
  9: 外平面 (8 と同じ作り方で別の乱択、n = 100000、c = 4)
  10: 直並列の大きい乱択 (n = 100000。上の 4 つの手順を乱択に混ぜた形、c = 3)
  11: 直並列の大きい乱択 (10 と同じ作り方で別の乱択、n = 100000、c = 4)
  12: 三角形が鎖になった形 (n = 99999。49999 枚の三角形が 1 頂点ずつ共有する、c = 3)
  13: 三角形が鎖になった形 (n = 9999。4999 枚の三角形、c = 4)
  14: 格子の細い形 (2 行 50000 列のはしご、n = 100000、c = 3)
  15: 格子の細い形 (2 行 4999 列のはしご、n = 9998、c = 4)
  16: 小さい直並列の乱択 (n = 16、c = 4)
  17: 小さい直並列の乱択 (n = 12、c = 3)
  18: 木 (道。n = 100000、c = 4)
  19: 直並列の大きい乱択 (n = 100000、10 や 11 と別の種、c = 3)

seed 1000 以上は、愚直解 (すべての部分集合と色の割り当ての全探索) と突き合わせる小さい乱択。
n は 0 から 10、c は 1 から 4 で、c^n <= 100000 に収まるように選ぶ。
"""
import random
import sys


class Builder:
    """木幅 2 以下のグラフと、袋の数が頂点の数と同じ木分解を同時に作る。"""

    def __init__(self):
        self.bags = []
        self.parent = []
        self.vertex_bag = []
        self.edge_bag = {}
        self.alive = []
        self.pos = {}

    def _add_edge(self, u, v, bag):
        assert 0 <= u < len(self.bags) and 0 <= v < len(self.bags) and u != v
        if u > v:
            u, v = v, u
        key = (u, v)
        assert key not in self.pos
        self.edge_bag[key] = bag
        self.pos[key] = len(self.alive)
        self.alive.append(key)

    def remove_edge(self, key):
        idx = self.pos.pop(key)
        last = self.alive.pop()
        if idx < len(self.alive):
            self.alive[idx] = last
            self.pos[last] = idx
        del self.edge_bag[key]

    def add_vertex(self, extras=(), neighbors=(), parent=None):
        v = len(self.bags)
        if v == 0:
            assert not extras and not neighbors and parent is None
            self.bags.append([0])
            self.parent.append(-1)
            self.vertex_bag.append(0)
            return 0
        extras = tuple(extras)
        if parent is None:
            if len(extras) == 0:
                parent = 0
            elif len(extras) == 1:
                parent = self.vertex_bag[extras[0]]
            else:
                assert len(extras) == 2
                key = (min(extras), max(extras))
                parent = self.edge_bag[key]
        assert 0 <= parent < v
        pbag = self.bags[parent]
        for w in extras:
            assert 0 <= w < v and w in pbag
        bag = [v] + list(extras)
        assert len(bag) <= 3 and len(set(bag)) == len(bag)
        self.bags.append(bag)
        self.parent.append(parent)
        self.vertex_bag.append(v)
        for w in neighbors:
            assert w in extras
            self._add_edge(v, w, v)
        return v


def render(b, c):
    n = len(b.bags)
    es = sorted(b.alive)
    out = [f"{n} {len(es)} {c}"]
    out.extend(f"{u} {v}" for u, v in es)
    out.extend(f"{len(bag)} " + " ".join(map(str, bag)) for bag in b.bags)
    out.extend(f"{b.parent[u]} {u}" for u in range(1, n))
    return "\n".join(out) + "\n"


def example():
    b = Builder()
    b.add_vertex()
    b.add_vertex(extras=(0,), neighbors=(0,))
    b.add_vertex(extras=(0, 1), neighbors=(0, 1))
    b.add_vertex(extras=(2,), neighbors=(2,))
    b.add_vertex(extras=(3,), neighbors=(3,))
    return b, 3


def edgeless_chain(n):
    b = Builder()
    b.add_vertex()
    for v in range(1, n):
        b.add_vertex(parent=v - 1)
    return b


def random_tree(seed, n):
    rng = random.Random(seed)
    b = Builder()
    b.add_vertex()
    for v in range(1, n):
        a = rng.randrange(v)
        b.add_vertex(extras=(a,), neighbors=(a,))
    return b


def star(n):
    b = Builder()
    b.add_vertex()
    for _ in range(1, n):
        b.add_vertex(extras=(0,), neighbors=(0,))
    return b


def path_tree(n):
    b = Builder()
    b.add_vertex()
    for v in range(1, n):
        b.add_vertex(extras=(v - 1,), neighbors=(v - 1,))
    return b


def cycle(n):
    b = Builder()
    b.add_vertex()
    b.add_vertex(extras=(0,), neighbors=(0,))
    for i in range(2, n):
        if i == n - 1:
            b.add_vertex(extras=(i - 1, 0), neighbors=(i - 1, 0), parent=i - 1)
        else:
            b.add_vertex(extras=(i - 1, 0), neighbors=(i - 1,), parent=i - 1)
    return b


def maximal_outerplanar(seed, n):
    """多角形の境界の辺を乱択に選び、そこに頂点を足して三角形分割する (極大外平面)。"""
    rng = random.Random(seed)
    b = Builder()
    b.add_vertex()
    b.add_vertex(extras=(0,), neighbors=(0,))
    b.add_vertex(extras=(1, 0), neighbors=(1, 0), parent=1)
    boundary = [(0, 1), (1, 2), (2, 0)]
    for v in range(3, n):
        idx = rng.randrange(len(boundary))
        a, c = boundary[idx]
        boundary[idx] = boundary[-1]
        boundary.pop()
        key = (min(a, c), max(a, c))
        b.add_vertex(extras=(a, c), neighbors=(a, c), parent=b.edge_bag[key])
        boundary.append((a, v))
        boundary.append((v, c))
    return b


def ladder(k):
    """2 行 k 列のはしご。列 i の頂点を a_i (上), b_i (下) とし、a_i = 2i, b_i = 2i + 1 の順に足す。"""
    b = Builder()
    b.add_vertex()
    b.add_vertex(extras=(0,), neighbors=(0,))
    t_prev, b_prev = 0, 1
    for _ in range(1, k):
        rung = (min(t_prev, b_prev), max(t_prev, b_prev))
        t_new = b.add_vertex(extras=(t_prev, b_prev), neighbors=(t_prev,), parent=b.edge_bag[rung])
        b_new = b.add_vertex(extras=(t_new, b_prev), neighbors=(t_new, b_prev), parent=t_new)
        t_prev, b_prev = t_new, b_new
    return b


def triangle_chain(triangles):
    """1 頂点ずつ共有する三角形を鎖につなぐ。n = 1 + 2 * triangles。"""
    b = Builder()
    b.add_vertex()
    s = 0
    for _ in range(triangles):
        v = b.add_vertex(extras=(s,), neighbors=(s,))
        key = (min(v, s), max(v, s))
        w = b.add_vertex(extras=(v, s), neighbors=(v, s), parent=b.edge_bag[key])
        s = w
    return b


def random_series_parallel(seed, n):
    rng = random.Random(seed)
    b = Builder()
    b.add_vertex()
    while len(b.bags) < n:
        r = rng.random()
        if r < 0.01:
            b.add_vertex(parent=rng.randrange(len(b.bags)))
        elif r < 0.03:
            # 2 つのグラフを 1 点でつなぐ: 既存の頂点から短い道を生やす。
            cur = rng.randrange(len(b.bags))
            length = min(rng.randint(2, 6), n - len(b.bags))
            for _ in range(length):
                cur = b.add_vertex(extras=(cur,), neighbors=(cur,))
        elif r < 0.52 or not b.alive:
            a = rng.randrange(len(b.bags))
            b.add_vertex(extras=(a,), neighbors=(a,))
        else:
            key = b.alive[rng.randrange(len(b.alive))]
            a, c = key
            parent = b.edge_bag[key]
            if rng.random() < 0.45:
                b.remove_edge(key)  # 直列: 辺 (a, c) を a - v - c に分ける。
            b.add_vertex(extras=(a, c), neighbors=(a, c), parent=parent)
    return b


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    n = rng.randint(0, 10)
    c = rng.choice([1, 2, 3, 4])
    while c**n > 100000:
        c = rng.choice([1, 2, 3])
    b = Builder()
    if n > 0:
        b.add_vertex()
        while len(b.bags) < n:
            r = rng.random()
            if r < 0.06:
                b.add_vertex(parent=rng.randrange(len(b.bags)))
            elif r < 0.55 or not b.alive:
                a = rng.randrange(len(b.bags))
                b.add_vertex(extras=(a,), neighbors=(a,))
            else:
                key = b.alive[rng.randrange(len(b.alive))]
                a, cc = key
                parent = b.edge_bag[key]
                if rng.random() < 0.5:
                    b.remove_edge(key)
                b.add_vertex(extras=(a, cc), neighbors=(a, cc), parent=parent)
    return b, c


def make(seed):
    if seed == 0:
        return example()
    if seed == 1:
        return Builder(), 3
    if seed == 2:
        b = Builder()
        b.add_vertex()
        return b, 4
    if seed == 3:
        return edgeless_chain(100000), 4
    if seed == 4:
        return random_tree(4, 100000), 3
    if seed == 5:
        return star(100000), 4
    if seed == 6:
        return cycle(100000), 3
    if seed == 7:
        return cycle(99999), 4
    if seed == 8:
        return maximal_outerplanar(8, 100000), 3
    if seed == 9:
        return maximal_outerplanar(9, 100000), 4
    if seed == 10:
        return random_series_parallel(10, 100000), 3
    if seed == 11:
        return random_series_parallel(11, 100000), 4
    if seed == 12:
        return triangle_chain(49999), 3
    if seed == 13:
        return triangle_chain(4999), 4
    if seed == 14:
        return ladder(50000), 3
    if seed == 15:
        return ladder(4999), 4
    if seed == 16:
        return random_series_parallel(16, 16), 4
    if seed == 17:
        return random_series_parallel(17, 12), 3
    if seed == 18:
        return path_tree(100000), 4
    if seed == 19:
        return random_series_parallel(19, 100000), 3
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    b, c = make(seed)
    sys.stdout.write(render(b, c))


if __name__ == "__main__":
    main()
