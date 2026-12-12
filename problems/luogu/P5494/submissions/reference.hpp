#pragma once
// 参照実装 (ライブラリを使わない)。多重集合を、値の順に並べた treap (各節が値と個数を持つ) で持つ。
// 範囲の切り出しは鍵で 2 回 split、併合は merge、個数の加算は節を探して足し、範囲の個数は
// 接頭辞の和の差、k 番目は部分木の個数で下りて引く。
#include "pj.hpp"

namespace p5494 {
struct Treap {
  struct Node {
    int key, l, r;
    long long cnt, sum;
    unsigned pri;
  };
  vector<Node> t;  // 1 始まり。0 は空。
  unsigned seed = 2463534242u;
  Treap() : t(1) {}
  unsigned next() {
    seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
    return seed;
  }
  int new_node(int key, long long cnt) {
    t.push_back({key, 0, 0, cnt, cnt, next()});
    return (int)t.size() - 1;
  }
  void pull(int a) { t[a].sum = t[a].cnt + t[t[a].l].sum + t[t[a].r].sum; }
  int merge(int a, int b) {
    if (!a || !b) return a ? a : b;
    if (t[a].pri > t[b].pri) {
      t[a].r = merge(t[a].r, b), pull(a);
      return a;
    }
    t[b].l = merge(a, t[b].l), pull(b);
    return b;
  }
  // 鍵が key 未満を l に、key 以上を r に分ける。
  void split(int a, int key, int &l, int &r) {
    if (!a) {
      l = r = 0;
      return;
    }
    if (t[a].key < key) {
      l = a, split(t[a].r, key, t[a].r, r), pull(a);
    } else {
      r = a, split(t[a].l, key, l, t[a].l), pull(a);
    }
  }
  // 鍵が key 未満の個数。
  long long prefix(int a, int key) {
    long long s = 0;
    while (a) {
      if (t[a].key < key) s += t[t[a].l].sum + t[a].cnt, a = t[a].r;
      else a = t[a].l;
    }
    return s;
  }
  // 2 本の treap を併合する (鍵が重なってよい)。
  int unite(int a, int b) {
    if (!a || !b) return a ? a : b;
    if (t[a].pri < t[b].pri) swap(a, b);
    int l, rest, eq, r;
    split(b, t[a].key, l, rest);
    split(rest, t[a].key + 1, eq, r);
    if (eq) t[a].cnt += t[eq].cnt;
    t[a].l = unite(t[a].l, l), t[a].r = unite(t[a].r, r);
    pull(a);
    return a;
  }
  void add(int &root, int key, long long x) {
    int l, mid, r;
    split(root, key, l, mid);
    split(mid, key + 1, mid, r);
    if (mid) t[mid].cnt += x, pull(mid);
    else mid = new_node(key, x);
    root = merge(l, merge(mid, r));
  }
  // k 番目 (1 始まり) に小さい鍵。無ければ -1。
  long long kth(int a, long long k) {
    if (k <= 0 || t[a].sum < k) return -1;
    while (a) {
      const long long ls = t[t[a].l].sum;
      if (k <= ls) a = t[a].l;
      else if (k <= ls + t[a].cnt) return t[a].key;
      else k -= ls + t[a].cnt, a = t[a].r;
    }
    return -1;
  }
};
}  // namespace p5494

struct Solver {
  int n;
  vector<long long> a;
  Solver(int n_, const vector<long long> &a_) : n(n_), a(a_) {}

  vector<long long> run(const vector<array<long long, 4>> &ops) {
    p5494::Treap tr;
    vector<int> root{0};
    for (int i = 0; i < n; ++i)
      if (a[i]) tr.add(root[0], i, a[i]);
    vector<long long> ans;
    for (auto &e : ops) {
      const int p = (int)e[1];
      if (e[0] == 0) {
        int l, mid, r;
        tr.split(root[p], (int)e[2], l, mid);
        tr.split(mid, (int)e[3] + 1, mid, r);
        root[p] = tr.merge(l, r);
        root.push_back(mid);
      } else if (e[0] == 1) {
        const int t = (int)e[2];
        root[p] = tr.unite(root[p], root[t]);
        root[t] = 0;
      } else if (e[0] == 2) {
        tr.add(root[p], (int)e[3], e[2]);
      } else if (e[0] == 3) {
        ans.push_back(tr.prefix(root[p], (int)e[3] + 1) - tr.prefix(root[p], (int)e[2]));
      } else {
        ans.push_back(tr.kth(root[p], e[2]));
      }
    }
    return ans;
  }
};
