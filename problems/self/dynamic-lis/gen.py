#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""self/dynamic-lis の入力を作る。

1 行目に n q (容量 n と操作の数 q)、続けて q 行に操作:
  1 i x   rank i に x を挿入 (0 <= i <= 現在の長さ、現在の長さ < n)
  2 i     rank i の要素を消す (0 <= i < 現在の長さ)
  3 i x   rank i の要素を x に置き換える (0 <= i < 現在の長さ)
を出す。値は -10^9 以上 10^9 以下。

seed 0 から 19 は本番のケース。
  0: 例 (n = 8、小さな挿入・削除・置換)
  1: 角、n = 0 で q = 0
  2: 角、n = 1 で q = 1 (長さ 0 の列に 1 個挿入)
  3: 角、空の列からランダムに挿入してちょうど容量 n に届く
  4: 単調増加の列 (n = 4000 を埋めてから、先頭を消して末尾に足す)
  5: 単調減少の列 (降順に埋めてから乱択の置換・挿入・削除)
  6: 全部同じ値 (n = 4000 を同じ値で埋めてから乱択)
  7: 置換だけで LIS が大きく変わる形 (値の並びを交互に切り替える)
  8: 挿入と削除が交互の乱択 (長さ n/2 ほどを保つ)
  9: 小さい乱択 (n = 100、q = 1000)
  10: 乱択 (n = 1000、q = 4000)
  11: 乱択 (n = 5000、q = 8000)
  12: 大きい乱択 (n = 8000、q = 8000)
  13: ほぼ整列した列 (隣をときどき入れ替え、乱択の編集を混ぜる。q = 6001)
  14: 小さい値の集合 (値が -5 から 4 の 10 通り、重複が多い)
  15: 大きい LIS の列の真ん中を繰り返し消して入れ直す形
  16: 先頭の置換・削除と挿入を繰り返す形 (後ろのブロックまで変化が伝わる)
  17: 周期的な値の列 (i mod 50) と乱択の編集
  18: 小さい乱択 (n = 200、q = 4000)
  19: 大きい乱択 (n = 10000、q = 10000)

seed 1000 以上は、愚直解 (O(len^2) の DP を毎回) と突き合わせる小さい乱択。
n は 0 から 8、q は 1 から 30、操作は挿入・削除・置換を混ぜ、値は -3 から 3。
"""
import random
import sys

VMAX = 1000000000


class Builder:
    def __init__(self, n):
        self.n = n
        self.length = 0
        self.ops = []

    def ins(self, pos, x):
        assert 0 <= pos <= self.length and self.length < self.n
        assert -VMAX <= x <= VMAX
        self.ops.append((1, pos, x))
        self.length += 1

    def era(self, pos):
        assert 0 <= pos < self.length
        self.ops.append((2, pos, 0))
        self.length -= 1

    def rep(self, pos, x):
        assert 0 <= pos < self.length
        assert -VMAX <= x <= VMAX
        self.ops.append((3, pos, x))

    def append(self, x):
        self.ins(self.length, x)


def example():
    b = Builder(8)
    b.append(5)
    b.ins(0, 2)
    b.ins(2, 4)
    b.rep(1, 3)
    b.append(6)
    b.era(2)
    b.ins(1, 1)
    b.rep(3, 0)
    b.era(0)
    return b


def random_value(rng):
    return rng.randint(-VMAX, VMAX)


def random_ops(n, q, seed, vlo=-VMAX, vhi=VMAX, prefill=0, mix=(0.45, 0.25, 0.30)):
    """長さを n 以下に保ちながら、挿入・削除・置換を混ぜた操作の列。"""
    rng = random.Random(seed)
    b = Builder(n)
    if prefill > 0:
        b.ins(0, rng.randint(vlo, vhi))
    # prefill 個まで半分ずつ埋める
    target_prefill = min(n, prefill)
    while b.length < target_prefill:
        r = rng.random()
        if b.length < 8 or r < 0.8:
            b.ins(rng.randint(0, b.length), rng.randint(vlo, vhi))
        else:
            b.rep(rng.randint(0, b.length - 1), rng.randint(vlo, vhi))
    while len(b.ops) < q:
        can_ins = b.length < n
        can_del = b.length > 0
        r = rng.random()
        if can_ins and (not can_del or r < mix[0]):
            b.ins(rng.randint(0, b.length), rng.randint(vlo, vhi))
        elif can_del and (r < mix[0] + mix[1] or not can_ins):
            b.era(rng.randint(0, b.length - 1))
        elif can_del:
            b.rep(rng.randint(0, b.length - 1), rng.randint(vlo, vhi))
        else:
            break
    return b


def exact_capacity():
    rng = random.Random(3003)
    n = 3000
    b = Builder(n)
    while b.length < n:
        b.ins(rng.randint(0, b.length), random_value(rng))
    return b


def increasing():
    n = 4000
    q = 6000
    b = Builder(n)
    for i in range(n):
        b.append(i * 3)
    nxt = 3 * n
    for k in range((q - n) // 2):
        b.era(0)
        b.append(nxt)
        nxt += 3
    return b


def decreasing():
    n = 4000
    q = 6000
    rng = random.Random(5005)
    b = Builder(n)
    for i in range(n):
        b.append(-i * 3)
    while len(b.ops) < q:
        r = rng.random()
        if r < 0.5:
            b.rep(rng.randint(0, b.length - 1), -random_value(rng) // 3)
        else:
            p = rng.randint(0, b.length - 1)
            b.era(p)
            b.ins(p, -rng.randint(0, n * 3))
    return b


def equal_values():
    n = 4000
    q = 6000
    rng = random.Random(6006)
    b = Builder(n)
    for i in range(n):
        b.append(7)
    while len(b.ops) < q:
        r = rng.random()
        if r < 0.3 and b.length < n:
            b.ins(rng.randint(0, b.length), 7)
        elif r < 0.6:
            b.era(rng.randint(0, b.length - 1))
        else:
            b.rep(rng.randint(0, b.length - 1), 7)
    return b


def replace_toggles():
    n = 3000
    q = 6000
    rng = random.Random(7007)
    b = Builder(n)
    # 前半は交互に大きな値と小さな値 (LIS が中くらい)、後半の置換で単調増加に近づけたり崩したり
    for i in range(n):
        if i % 2 == 0:
            b.append(i * 2)
        else:
            b.append(-i)
    while len(b.ops) < q:
        i = rng.randint(0, n - 1)
        if rng.random() < 0.5:
            x = i * 2
        else:
            x = -i * 2 - 1
        b.rep(i, x)
    return b


def alternating_insert_delete():
    n = 3000
    q = 8000
    rng = random.Random(8008)
    b = Builder(n)
    target = n // 2
    while b.length < target:
        b.ins(rng.randint(0, b.length), random_value(rng))
    ins_turn = rng.random() < 0.5
    while len(b.ops) < q:
        if b.length < n and (ins_turn or b.length == 0):
            b.ins(rng.randint(0, b.length), random_value(rng))
        else:
            b.era(rng.randint(0, b.length - 1))
        ins_turn = not ins_turn
    return b


def almost_sorted():
    n = 4000
    q = 6000
    rng = random.Random(13013)
    b = Builder(n)
    vals = list(range(n))
    for i in range(0, n - 1, 2):
        if rng.random() < 0.15:
            vals[i], vals[i + 1] = vals[i + 1], vals[i]
    for v in vals:
        b.append(v)
    while len(b.ops) < q:
        r = rng.random()
        if r < 0.4:
            i = rng.randint(0, n - 1)
            j = min(n - 1, max(0, i + rng.randint(-3, 3)))
            b.rep(i, j)
        elif r < 0.7:
            i = rng.randint(0, n - 1)
            b.rep(i, rng.randint(-50, n + 50))
        else:
            p = rng.randint(0, n - 1)
            x = rng.randint(-50, n + 50)
            b.era(p)
            b.ins(p, x)
    return b


def adversarial_middle():
    n = 4000
    q = 8000
    rng = random.Random(15015)
    b = Builder(n)
    for i in range(n):
        b.append(i * 8)
    mid = n // 2
    # 真ん中を消して、近くの値で入れ直すのを繰り返す
    while len(b.ops) < q:
        pos = mid + rng.randint(-5, 5)
        cur = b.length
        # pos の要素の近くの値を推定できないので、前後の位置から繋がる値を選ぶ。
        # ここでは単純に、消す前の長さと近傍の値をずらした値を使う。
        b.era(pos)
        x = pos * 8 + rng.randint(-3, 3)
        b.ins(pos, x)
    return b


def adversarial_front():
    n = 4000
    q = 6000
    rng = random.Random(16016)
    b = Builder(n)
    for i in range(n):
        b.append(i)
    while len(b.ops) < q:
        r = rng.random()
        if r < 0.5:
            b.rep(0, rng.randint(-100, 100))
        else:
            b.era(0)
            b.ins(0, rng.randint(-100, 100))
    return b


def periodic():
    n = 4000
    q = 6000
    rng = random.Random(17017)
    b = Builder(n)
    for i in range(n):
        b.append(i % 50)
    while len(b.ops) < q:
        r = rng.random()
        if r < 0.4:
            b.rep(rng.randint(0, b.length - 1), rng.randint(0, 49))
        elif r < 0.7:
            p = rng.randint(0, b.length - 1)
            b.era(p)
        elif b.length < n:
            p = rng.randint(0, b.length)
            b.ins(p, rng.randint(0, 49))
        else:
            b.rep(rng.randint(0, b.length - 1), rng.randint(0, 49))
    return b


def small_random(seed):
    rng = random.Random(seed * 1_000_003 + 1000)
    n = rng.randint(0, 8)
    q = rng.randint(1, 30)
    b = Builder(n)
    while len(b.ops) < q:
        can_ins = b.length < n
        can_del = b.length > 0
        r = rng.random()
        if can_ins and (not can_del or r < 0.45):
            b.ins(rng.randint(0, b.length), rng.randint(-3, 3))
        elif can_del and (r < 0.75 or not can_ins):
            b.era(rng.randint(0, b.length - 1))
        elif can_del:
            b.rep(rng.randint(0, b.length - 1), rng.randint(-3, 3))
        else:
            break
    return b


def make(seed):
    if seed == 0:
        return example()
    if seed == 1:
        return Builder(0)
    if seed == 2:
        b = Builder(1)
        b.ins(0, 42)
        return b
    if seed == 3:
        return exact_capacity()
    if seed == 4:
        return increasing()
    if seed == 5:
        return decreasing()
    if seed == 6:
        return equal_values()
    if seed == 7:
        return replace_toggles()
    if seed == 8:
        return alternating_insert_delete()
    if seed == 9:
        return random_ops(100, 1000, 9009, prefill=60)
    if seed == 10:
        return random_ops(1000, 4000, 10010, prefill=600)
    if seed == 11:
        return random_ops(5000, 8000, 11011, prefill=3000)
    if seed == 12:
        return random_ops(8000, 8000, 12012, prefill=4000)
    if seed == 13:
        return almost_sorted()
    if seed == 14:
        return random_ops(4000, 6000, 14014, vlo=-5, vhi=4, prefill=2500)
    if seed == 15:
        return adversarial_middle()
    if seed == 16:
        return adversarial_front()
    if seed == 17:
        return periodic()
    if seed == 18:
        return random_ops(200, 4000, 18018, prefill=120)
    if seed == 19:
        return random_ops(10000, 10000, 19019, prefill=6000)
    if seed >= 1000:
        return small_random(seed)
    raise SystemExit(f"seed {seed} は 0 から 19、または 1000 以上にしてください")


def main() -> None:
    seed = int(sys.argv[1])
    b = make(seed)
    out = [f"{b.n} {len(b.ops)}"]
    for t, pos, x in b.ops:
        if t == 2:
            out.append(f"2 {pos}")
        else:
            out.append(f"{t} {pos} {x}")
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
