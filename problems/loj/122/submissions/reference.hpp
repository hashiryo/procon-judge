#pragma once
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// ライブラリを読まない別の実装。全域森を Link-Cut Tree で持ち、非木辺は頂点ごとのリストに置く。
// 木の辺を消したときに切った所を渡る非木辺があるかは、非木辺ごとの乱数の xor で判定する。
// 森の一方の側の頂点の値 (そこに接する非木辺の乱数の xor) を全部 xor すると、両端が同じ側の辺は
// 打ち消えて、切った所を渡る非木辺の乱数の xor だけが残る。0 なら渡る辺が無いとみなして成分を
// 分け、0 でなければ小さい側を歩いて渡る辺を 1 本見つけ、森に足す。乱数が偶然打ち消すと誤るので、
// 正しいのは 1 - 2^-64 ほどの確率。最悪計算量の保証は無い (渡る辺を探す走査は小さい側の辺の数に
// 比例する) が、この問題の制約 (n <= 5000、5 * 10^5 回) の入力では足りる。
namespace loj122_ref {
// 連結成分の頂点数と、頂点の値の xor を成分ごとに返す Link-Cut Tree。仮想の子の集計を持ち、
// access のたびに、好みの子から外れる部分木を仮想に足し、仮想から好みの子になる部分木を引く。
class LinkCutTree {
 public:
  explicit LinkCutTree(int n)
      : ch0_(n + 1, 0), ch1_(n + 1, 0), par_(n + 1, 0), st_(n + 1, 0), rev_(n + 1, 0),
        val_(n + 1, 0), sz_(n + 1, 1), vsz_(n + 1, 0), sx_(n + 1, 0), vx_(n + 1, 0) {
    sz_[0] = 0;
  }
  // 頂点は 0 始まりで受ける。中の節は 0 を番兵にするので、1 を足して持つ。
  bool connected(int x, int y) {
    if (x == y) return true;
    return find_root(x + 1) == find_root(y + 1);
  }
  void link(int x, int y) {
    make_root(x + 1);
    access(y + 1), splay(y + 1);
    par_[x + 1] = y + 1, vsz_[y + 1] += sz_[x + 1], vx_[y + 1] ^= sx_[x + 1];
    pull(y + 1);
  }
  void cut(int x, int y) {
    make_root(x + 1), access(y + 1), splay(y + 1);
    ch0_[y + 1] = 0, par_[x + 1] = 0;
    pull(y + 1);
  }
  int comp_size(int x) {
    access(x + 1), splay(x + 1);
    return sz_[x + 1];
  }
  std::uint64_t comp_xor(int x) {
    access(x + 1), splay(x + 1);
    return sx_[x + 1];
  }
  void set_value(int x, std::uint64_t v) {
    access(x + 1), splay(x + 1);
    val_[x + 1] = v;
    pull(x + 1);
  }

 private:
  bool is_root(int x) const { return par_[x] == 0 || (ch0_[par_[x]] != x && ch1_[par_[x]] != x); }
  void pull(int x) {
    sz_[x] = 1 + vsz_[x] + sz_[ch0_[x]] + sz_[ch1_[x]];
    sx_[x] = val_[x] ^ vx_[x] ^ sx_[ch0_[x]] ^ sx_[ch1_[x]];
  }
  void push(int x) {
    if (!rev_[x]) return;
    std::swap(ch0_[x], ch1_[x]);
    rev_[x] = 0;
    if (ch0_[x]) rev_[ch0_[x]] ^= 1;
    if (ch1_[x]) rev_[ch1_[x]] ^= 1;
  }
  void rotate(int x) {
    const int p = par_[x], g = par_[p];
    const bool right = (ch1_[p] == x);
    if (!is_root(p)) (ch0_[g] == p ? ch0_[g] : ch1_[g]) = x;
    par_[x] = g;
    if (right) {
      ch1_[p] = ch0_[x];
      if (ch0_[x]) par_[ch0_[x]] = p;
      ch0_[x] = p;
    } else {
      ch0_[p] = ch1_[x];
      if (ch1_[x]) par_[ch1_[x]] = p;
      ch1_[x] = p;
    }
    par_[p] = x;
    pull(p), pull(x);
  }
  void splay(int x) {
    int top = 0;
    st_[top++] = x;
    for (int y = x; !is_root(y);) y = par_[y], st_[top++] = y;
    while (top) push(st_[--top]);
    while (!is_root(x)) {
      const int p = par_[x], g = par_[p];
      if (!is_root(p)) rotate((ch0_[p] == x) == (ch0_[g] == p) ? p : x);
      rotate(x);
    }
  }
  void access(int x) {
    for (int y = 0; x; y = x, x = par_[x]) {
      splay(x);
      vsz_[x] += sz_[ch1_[x]] - sz_[y];
      vx_[x] ^= sx_[ch1_[x]] ^ sx_[y];
      ch1_[x] = y;
      pull(x);
    }
  }
  void make_root(int x) { access(x), splay(x), rev_[x] ^= 1; }
  int find_root(int x) {
    access(x), splay(x);
    while (true) {
      push(x);
      if (!ch0_[x]) break;
      x = ch0_[x];
    }
    splay(x);
    return x;
  }
  std::vector<int> ch0_, ch1_, par_, st_;
  std::vector<char> rev_;
  std::vector<std::uint64_t> val_;
  std::vector<int> sz_, vsz_;
  std::vector<std::uint64_t> sx_, vx_;
};

class Solver {
 public:
  explicit Solver(int n)
      : n_(n), lct_(n), nt_(n), tr_(n), xval_(n + 1, 0), vis_(n + 1, 0) {
    rng_ = (std::uint64_t)std::chrono::steady_clock::now().time_since_epoch().count() | 1;
  }
  void add(int u, int v) {
    const int id = (int)edges_.size();
    edges_.push_back(Edge{u, v, mix(), {-1, -1}, {-1, -1}, false});
    hmap_[key(u, v)] = id;
    const std::uint64_t r = edges_[id].r;
    if (lct_.connected(u, v)) {
      push_nt(id, 0), push_nt(id, 1);
      xval_[u] ^= r, xval_[v] ^= r;
      lct_.set_value(u, xval_[u]), lct_.set_value(v, xval_[v]);
    } else {
      edges_[id].tree = true;
      lct_.link(u, v);
      push_tr(id, 0), push_tr(id, 1);
    }
  }
  void remove(int u, int v) {
    const auto it = hmap_.find(key(u, v));
    const int id = it->second;
    hmap_.erase(it);
    if (!edges_[id].tree) {
      const std::uint64_t r = edges_[id].r;
      pop_nt(id, 0), pop_nt(id, 1);
      xval_[u] ^= r, xval_[v] ^= r;
      lct_.set_value(u, xval_[u]), lct_.set_value(v, xval_[v]);
      return;
    }
    pop_tr(id, 0), pop_tr(id, 1);
    lct_.cut(u, v);
    // 切った所を渡る非木辺が無ければ、成分はこのまま分かれる (高確率)。
    if (lct_.comp_xor(u) == 0) return;
    const int su = lct_.comp_size(u), sv = lct_.comp_size(v);
    walk(su <= sv ? u : v);
    int found = -1;
    for (int x : side_) {
      for (int eid : nt_[x]) {
        const Edge &f = edges_[eid];
        if (vis_[f.a == x ? f.b : f.a] != stamp_) {
          found = eid;
          break;
        }
      }
      if (found != -1) break;
    }
    if (found == -1) return;
    const int a = edges_[found].a, b = edges_[found].b;
    const std::uint64_t r = edges_[found].r;
    edges_[found].tree = true;
    pop_nt(found, 0), pop_nt(found, 1);
    push_tr(found, 0), push_tr(found, 1);
    xval_[a] ^= r, xval_[b] ^= r;
    lct_.set_value(a, xval_[a]), lct_.set_value(b, xval_[b]);
    lct_.link(a, b);
  }
  bool connected(int u, int v) { return lct_.connected(u, v); }

 private:
  struct Edge {
    int a, b;
    std::uint64_t r;
    int pos_nt[2], pos_tree[2];
    bool tree;
  };
  std::uint64_t mix() {
    std::uint64_t z = (rng_ += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
  }
  std::uint64_t key(int u, int v) const {
    if (u > v) std::swap(u, v);
    return (std::uint64_t)u * (std::uint64_t)n_ + v + 1;
  }
  void push_nt(int id, int k) {
    Edge &e = edges_[id];
    std::vector<int> &L = nt_[k ? e.b : e.a];
    L.push_back(id), e.pos_nt[k] = (int)L.size() - 1;
  }
  void push_tr(int id, int k) {
    Edge &e = edges_[id];
    std::vector<int> &L = tr_[k ? e.b : e.a];
    L.push_back(id), e.pos_tree[k] = (int)L.size() - 1;
  }
  void pop_nt(int id, int k) {
    Edge &e = edges_[id];
    const int v = k ? e.b : e.a;
    std::vector<int> &L = nt_[v];
    const int pos = e.pos_nt[k], last = L.back();
    L[pos] = last, L.pop_back();
    if (pos < (int)L.size()) {
      Edge &f = edges_[last];
      (f.a == v ? f.pos_nt[0] : f.pos_nt[1]) = pos;
    }
  }
  void pop_tr(int id, int k) {
    Edge &e = edges_[id];
    const int v = k ? e.b : e.a;
    std::vector<int> &L = tr_[v];
    const int pos = e.pos_tree[k], last = L.back();
    L[pos] = last, L.pop_back();
    if (pos < (int)L.size()) {
      Edge &f = edges_[last];
      (f.a == v ? f.pos_tree[0] : f.pos_tree[1]) = pos;
    }
  }
  // 切った所の root の側の頂点を集める。
  void walk(int root) {
    side_.clear(), ++stamp_;
    side_.push_back(root), vis_[root] = stamp_;
    for (std::size_t h = 0; h < side_.size(); ++h) {
      const int x = side_[h];
      for (int eid : tr_[x]) {
        const Edge &f = edges_[eid];
        const int y = f.a == x ? f.b : f.a;
        if (vis_[y] != stamp_) vis_[y] = stamp_, side_.push_back(y);
      }
    }
  }
  int n_, stamp_ = 0;
  LinkCutTree lct_;
  std::vector<std::vector<int>> nt_, tr_;
  std::vector<Edge> edges_;
  std::unordered_map<std::uint64_t, int> hmap_;
  std::vector<std::uint64_t> xval_;
  std::vector<int> vis_, side_;
  std::uint64_t rng_ = 0;
};
}  // namespace loj122_ref

inline std::string run(int n, const std::vector<std::array<int, 3>> &ops) {
  using namespace loj122_ref;
  Solver s(n);
  int last = 0;
  std::string out;
  out.reserve(ops.size() * 2);
  for (const auto &e : ops) {
    const int u = e[1] ^ last, v = e[2] ^ last;
    if (e[0] == 0) s.add(u - 1, v - 1);
    else if (e[0] == 1) s.remove(u - 1, v - 1);
    else {
      const bool connected = s.connected(u - 1, v - 1);
      out += connected ? "Y\n" : "N\n";
      last = connected ? u : v;
    }
  }
  return out;
}
