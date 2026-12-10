// 期待出力を作る参照実装。LCT と DSU で道のブロックの和を答える実装で、同じ中身の提出 lib-lct-dsu.hpp は 2026-12-11 に消した。
// 新しい構造とは別に書いたもので、Library を include しない。
#pragma once
#include <algorithm>
#include <vector>

// BZOJ 2959 (Code06) と同じ方法を自分で書いた LCT と DSU。辺を足したとき、両端が同じ木にあるなら
// その道を 1 つの二辺連結成分に縮め、道の上のブロックの値の和を答える。親は splay の親と道の親を
// 1 本の配列に持ち、子の指し先で見分ける。ブロックの値は、縮めるたびに代表へ足す。
struct Solver {
  int n;
  std::vector<long long> val, sum, own;  // ブロックの値、splay の部分木の和、地点ごとの値
  std::vector<int> fa, ls, rs, dsu;
  std::vector<char> rev;
  std::vector<int> stk;

  Solver(int n, const std::vector<long long> &a)
      : n(n), val(n + 1), sum(n + 1), own(n + 1), fa(n + 1), ls(n + 1), rs(n + 1), dsu(n + 1), rev(n + 1), stk(n + 1) {
    for (int i = 1; i <= n; ++i) {
      own[i] = val[i] = sum[i] = a[i - 1];
      dsu[i] = i;
    }
  }
  int find(int x) {
    while (dsu[x] != x) x = dsu[x] = dsu[dsu[x]];
    return x;
  }
  bool isroot(int x) const { return ls[fa[x]] != x && rs[fa[x]] != x; }
  void pull(int x) { sum[x] = sum[ls[x]] + sum[rs[x]] + val[x]; }
  void reverse(int x) {
    if (x) std::swap(ls[x], rs[x]), rev[x] ^= 1;
  }
  void push(int x) {
    if (rev[x]) reverse(ls[x]), reverse(rs[x]), rev[x] = 0;
  }
  void rotate(int x) {
    const int f = fa[x], g = fa[f];
    if (ls[f] == x) {
      ls[f] = rs[x];
      if (ls[f]) fa[ls[f]] = f;
      rs[x] = f;
    } else {
      rs[f] = ls[x];
      if (rs[f]) fa[rs[f]] = f;
      ls[x] = f;
    }
    if (!isroot(f)) {
      if (ls[g] == f) ls[g] = x;
      else rs[g] = x;
    }
    fa[f] = x;
    fa[x] = g;
    pull(f);
    pull(x);
  }
  void splay(int x) {
    int top = 0;
    stk[top++] = x;
    for (int y = x; !isroot(y); y = fa[y]) stk[top++] = fa[y];
    while (top) push(stk[--top]);
    while (!isroot(x)) {
      const int f = fa[x];
      if (!isroot(f)) {
        if ((ls[f] == x) == (ls[fa[f]] == f)) rotate(f);
        else rotate(x);
      }
      rotate(x);
    }
  }
  // 根までの道を x の splay 木に積む。道の親は DSU の代表に読み替える。
  void access(int x) {
    x = find(x);
    for (int y = 0; x; y = x, x = fa[x]) {
      splay(x);
      rs[x] = y;
      pull(x);
      fa[x] = find(fa[x]);
    }
  }
  void makeroot(int x) {
    access(x);
    splay(x);
    reverse(x);
  }
  int findroot(int x) {
    access(x);
    splay(x);
    push(x);
    while (ls[x]) x = ls[x], push(x);
    splay(x);
    return x;
  }
  // x の部分木を 1 つのブロック (代表 root) に縮める。
  void condense(int x, int root) {
    int top = 0;
    stk[top++] = x;
    while (top) {
      const int w = stk[--top];
      if (!w) continue;
      dsu[w] = root;
      val[root] += val[w];
      if (ls[w]) stk[top++] = ls[w];
      if (rs[w]) stk[top++] = rs[w];
    }
  }
  void link(int x, int y) {
    x = find(x + 1), y = find(y + 1);
    if (x == y) return;
    makeroot(x);
    if (findroot(y) != x) {
      fa[x] = y;
    } else {
      condense(rs[x], x);
      rs[x] = 0;
      pull(x);
    }
  }
  void set_value(int x, long long v) {
    const long long d = v - own[x + 1];
    own[x + 1] = v;
    x = find(x + 1);
    makeroot(x);
    val[x] += d;
    pull(x);
  }
  long long query(int x, int y) {
    x = find(x + 1), y = find(y + 1);
    if (findroot(x) != findroot(y)) return -1;
    makeroot(x);
    access(y);
    splay(y);
    return sum[y];
  }
};
