#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/dynamic-interval-scheduling の入力を作る。

1 行目に n q (容量 n と操作の数 q)、続けて q 行に操作:
  1 l r   半開区間 [l, r) を挿入 (0 <= l < r <= 10^9、生きた区間の数が n 未満)
  2 l r   [l, r) を 1 つ削除 (同じ区間が挿入されて残っている)
を出す。各操作のあとの互いに重ならない区間の最大個数は、参照実装が計算する。

seed 0 から 19 は本番のケース。
  0: 例 (n = 8、挿入・削除・接する区間・重複をひととおり含む)
  1: 角 (n = 0、q = 0)
  2: 角 (n = 1、q = 1、空から 1 個挿入)
  3: 重ならない区間だけ ([2i, 2i+1) を 8000 個)
  4: 全部が重なる区間 (点 5000 を共有する 5000 個)
  5: 入れ子の区間 ([i, 16000 - i) を 8000 個)
  6: 同じ区間の重複と削除 (A, B, C を 1000 個ずつ入れてから A を全部消す)
  7: 端点が接する区間の鎖 (2 本の鎖を交互に重ね、消して入れ直す)
  8: 区間の長さが同じで位置をずらした形 (長さ 10、5000 個)
  9: 乱択 (n = 60、q = 100)
  10: 乱択 (n = 1000、q = 2000)
  11: 乱択 (n = 4000、q = 6000)
  12: 乱択 (n = 5000、q = 7000)
  13: 乱択 (n = 6000、q = 6000)
  14: 大きい乱択 (n = 10000、q = 10000)
  15: 貪欲の選ぶ区間が挿入や削除 1 回で全部変わる形 (隣り合うものが重なる 2000 個と [1, 2) の出し入れ)
  16: 座標が大きい形 (10^9 の近くの区間と 10^9 に接する区間)
  17: 容量ちょうどまで入れてから乱択の順に全部消す (n = 5000、q = 10000)
  18: 挿入と削除を交互に混ぜる乱択 (n = 5000、q = 8000、半分ほどを保つ)
  19: 狭い座標で重複が多い乱択 (0 から 30 の座標、n = 5000、q = 8000)

seed 1000 以上は、愚直解 (部分集合の全探索) と突き合わせる小さい乱択。
n は 0 から 10、q は 0 から 25、座標は 0 から 40 以下で、重複と接する区間を混ぜる。
"""
import random
import sys

CMAX = 1_000_000_000


class Builder:
    """合法な操作の列を作る。生きた区間は入れ替えで O(1) で消す。"""

    def __init__(self, n):
        self.n = n
        self.ops = []
        self.live = []
        self.pos = {}

    def ins(self, l, r):
        assert 0 <= l < r <= CMAX
        assert len(self.live) < self.n
        self.ops.append((1, l, r))
        self.pos.setdefault((l, r), []).append(len(self.live))
        self.live.append((l, r))

    def erase_index(self, i):
        assert 0 <= i < len(self.live)
        l, r = self.live[i]
        last = self.live.pop()
        plist = self.pos[(l, r)]
        plist.remove(i)
        if not plist:
            del self.pos[(l, r)]
        if i < len(self.live):
            self.live[i] = last
            lastlist = self.pos[last]
            lastlist.remove(len(self.live))
            lastlist.append(i)
        self.ops.append((2, l, r))

    def erase_value(self, l, r):
        self.erase_index(self.pos[(l, r)][-1])

    def erase_random(self, rng):
        self.erase_index(rng.randrange(len(self.live)))

    def text(self):
        assert len(self.ops) <= 20000
        out = [f"{self.n} {len(self.ops)}"]
        out += [f"{t} {l} {r}" for t, l, r in self.ops]
        return "\n".join(out) + "\n"


def rand_interval(rng, lo=0, hi=CMAX, max_len=None):
    l = rng.randint(lo, hi - 1)
    if max_len is None:
        r = rng.randint(l + 1, hi)
    else:
        r = rng.randint(l + 1, min(hi, l + max_len))
    return l, r


def mixed_insert(rng, b, lo=0, hi=CMAX, max_len=None, w_ins=0.5):
    """n 以下に保ちながら、挿入 (確率 w_ins) と削除を混ぜた操作を q 個作る。先に pref 個だけ入れる。"""
    while len(b.ops) < b.target:
        if len(b.live) == b.n:
            b.erase_random(rng)
        elif not b.live or rng.random() < w_ins:
            l, r = rand_interval(rng, lo, hi, max_len)
            b.ins(l, r)
        else:
            b.erase_random(rng)


def random_mixed(n, q, seed, pref=0, lo=0, hi=CMAX, max_len=None, w_ins=0.5):
    rng = random.Random(seed * 1_000_003 + 17)
    b = Builder(n)
    b.target = q
    while len(b.ops) < min(pref, q, n):
        l, r = rand_interval(rng, lo, hi, max_len)
        b.ins(l, r)
    mixed_insert(rng, b, lo, hi, max_len, w_ins)
    return b


def example():
    b = Builder(8)
    b.ins(1, 3)
    b.ins(3, 5)
    b.ins(1, 3)
    b.erase_value(1, 3)
    b.ins(0, 10)
    b.erase_value(1, 3)
    b.ins(5, 6)
    b.erase_value(0, 10)
    return b


def disjoint():
    b = Builder(8000)
    for i in range(8000):
        b.ins(2 * i, 2 * i + 1)
    return b


def all_overlap(seed, n):
    rng = random.Random(seed)
    b = Builder(n)
    for _ in range(n):
        l = rng.randint(0, 4999)
        r = rng.randint(5001, 10000)
        b.ins(l, r)
    return b


def nested():
    b = Builder(8000)
    for i in range(8000):
        b.ins(i, 16000 - i)
    return b


def duplicates():
    b = Builder(3000)
    for _ in range(1000):
        b.ins(0, 10)
    for _ in range(1000):
        b.ins(5, 15)
    for _ in range(1000):
        b.ins(10, 20)
    for _ in range(1000):
        b.erase_value(0, 10)
    return b


def touching_chains():
    b = Builder(6000)
    for i in range(1500):
        b.ins(2 * i, 2 * i + 2)
    for i in range(1500):
        b.ins(2 * i + 1, 2 * i + 3)
    for i in range(1500):
        b.erase_value(2 * i, 2 * i + 2)
    for i in range(1500):
        b.ins(2 * i, 2 * i + 2)
    for i in range(1500):
        b.erase_value(2 * i + 1, 2 * i + 3)
    for i in range(1500):
        b.erase_value(2 * i, 2 * i + 2)
    return b


def same_length(seed, n):
    rng = random.Random(seed)
    b = Builder(n)
    for _ in range(n):
        l = rng.randint(0, 49990)
        b.ins(l, l + 10)
    return b


def greedy_flip():
    b = Builder(4000)
    for i in range(2000):
        b.ins(2 * i, 2 * i + 3)
    for _ in range(2000):
        b.ins(1, 2)
        b.erase_value(1, 2)
    return b


def large_coords(seed, n):
    rng = random.Random(seed)
    b = Builder(n)
    lo = CMAX - 1_000_000
    for _ in range(2000):
        l = rng.randint(lo, CMAX - 1)
        r = rng.randint(l + 1, CMAX)
        b.ins(l, r)
    for k in range(n - 2000):
        # 10^9 に接する形 (右下から 10^9 まで)
        b.ins(CMAX - 2 * k - 2, CMAX - 2 * k)
    return b


def fill_and_delete(seed, n):
    rng = random.Random(seed)
    b = Builder(n)
    b.target = 2 * n
    for _ in range(n):
        l, r = rand_interval(rng)
        b.ins(l, r)
    while b.live:
        b.erase_random(rng)
    return b


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 12345)
    if rng.random() < 0.1:
        n = rng.choice([0, 1, 2, 3, 4, 5, 6, 8, 10])
    else:
        n = rng.randint(1, 10)
    q = 0 if n == 0 else rng.randint(1, 25)
    coord_hi = rng.choice([3, 6, 12, 40])
    b = Builder(n)
    for _ in range(q):
        if len(b.live) < n and (not b.live or rng.random() < 0.55):
            l = rng.randint(0, coord_hi - 1)
            r = rng.randint(l + 1, coord_hi)
            b.ins(l, r)
        else:
            b.erase_random(rng)
    return b


def build(seed):
    if seed >= 1000:
        return small_random(seed)
    if seed == 0:
        return example()
    if seed == 1:
        return Builder(0)
    if seed == 2:
        b = Builder(1)
        b.ins(0, 1)
        return b
    if seed == 3:
        return disjoint()
    if seed == 4:
        return all_overlap(4, 5000)
    if seed == 5:
        return nested()
    if seed == 6:
        return duplicates()
    if seed == 7:
        return touching_chains()
    if seed == 8:
        return same_length(8, 5000)
    if seed == 9:
        return random_mixed(60, 100, 9, pref=30)
    if seed == 10:
        return random_mixed(1000, 2000, 10, pref=500)
    if seed == 11:
        return random_mixed(4000, 6000, 11, pref=2000)
    if seed == 12:
        return random_mixed(5000, 7000, 12, pref=2500)
    if seed == 13:
        return random_mixed(6000, 6000, 13, pref=3000)
    if seed == 14:
        return random_mixed(10000, 10000, 14, pref=5000)
    if seed == 15:
        return greedy_flip()
    if seed == 16:
        return large_coords(16, 4000)
    if seed == 17:
        return fill_and_delete(17, 5000)
    if seed == 18:
        return random_mixed(5000, 8000, 18, pref=2500, w_ins=0.5)
    if seed == 19:
        return random_mixed(5000, 8000, 19, pref=2500, lo=0, hi=30)
    raise ValueError(f"unknown seed {seed}")


def main():
    seed = int(sys.argv[1])
    sys.stdout.write(build(seed).text())


if __name__ == "__main__":
    main()
