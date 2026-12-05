#pragma once
// luogu-P5903 の提出が共有する、手書きの長さ優先の分解と ladder (NeoLibrary は使わない)。
// 親の列から深さ、行きがけ順、高さ、長い子、道の頭、道を上へ道の長さだけ伸ばした ladder を O(N) で作る。
// 飛び先の表は形ごとに違うので、頭 (道の頭) の表と葉 (道の終わり) の表をここで作る。
#include <algorithm>
#include <cstddef>
#include <vector>

namespace p5903 {

// xorshift。問題文の get と同じ (x ^= x << 13; x ^= x >> 17; x ^= x << 5; で s に入れる)。
inline unsigned int next_rand(unsigned int& s) {
  unsigned int x = s;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  return s = x;
}

// floor(log2(x))。x >= 1。
inline int floor_log2(unsigned int x) { return 31 - __builtin_clz(x); }

struct LongPath {
  int n = 0;
  std::vector<int> par;    // 親 (根は -1)
  std::vector<int> dep;    // 深さ (根は 0)
  std::vector<int> pre;    // 行きがけ順の頂点
  std::vector<int> hgt;    // 部分木の高さ (葉は 0)
  std::vector<int> son;    // 高さが最大の子 (葉は -1)
  std::vector<int> head;   // 道の頭
  std::vector<int> vth;    // 道の頭までの距離
  std::vector<int> lpos;   // ladder での位置
  std::vector<int> ladder;  // 道を上へ道の長さだけ伸ばした列

  // 親の列から作る。森でもよい。
  void build(const std::vector<int>& par_) {
    n = int(par_.size());
    par = par_;
    dep.assign(std::size_t(n), 0);
    if (n <= 0) return;
    // 子の CSR
    std::vector<int> cc(std::size_t(n) + 1, 0), cs(std::size_t(n), 0);
    for (int v = 0; v < n; ++v)
      if (par[v] >= 0) ++cc[std::size_t(par[v]) + 1];
    for (int v = 0; v < n; ++v) cc[std::size_t(v) + 1] += cc[std::size_t(v)];
    {
      std::vector<int> w(cc.begin(), cc.end() - 1);
      for (int v = 0; v < n; ++v)
        if (par[v] >= 0) cs[std::size_t(w[std::size_t(par[v])]++)] = v;
    }
    // 行きがけ順 (根から反復 DFS)。根が複数あるときは番号の小さい根から。
    pre.clear(), pre.reserve(std::size_t(n));
    std::vector<int> st;
    st.reserve(std::size_t(n));
    for (int r = 0; r < n; ++r) {
      if (par[r] >= 0) continue;
      st.push_back(r);
      while (!st.empty()) {
        const int v = st.back();
        st.pop_back();
        pre.push_back(v);
        for (int i = cc[std::size_t(v)]; i < cc[std::size_t(v) + 1]; ++i) {
          const int c = cs[std::size_t(i)];
          dep[std::size_t(c)] = dep[std::size_t(v)] + 1;
          st.push_back(c);
        }
      }
    }
    // 高さと長い子 (行きがけ順の逆から)
    hgt.assign(std::size_t(n), 0), son.assign(std::size_t(n), -1);
    for (int i = n; i--;) {
      const int v = pre[std::size_t(i)], p = par[v];
      if (p < 0) continue;
      const int h = hgt[std::size_t(v)] + 1;
      if (h > hgt[std::size_t(p)]) hgt[std::size_t(p)] = h, son[std::size_t(p)] = v;
    }
    // 道と ladder。道の頭から長い子をたどり、区画の前に頭の祖先を道の長さだけ置く (根で切る)。
    head.assign(std::size_t(n), 0), vth.assign(std::size_t(n), 0), lpos.assign(std::size_t(n), 0);
    ladder.clear(), ladder.reserve(std::size_t(2) * n);
    std::vector<int> anc;
    for (const int v : pre) {
      if (par[v] >= 0 && son[std::size_t(par[v])] == v) continue;
      const int len = hgt[std::size_t(v)] + 1, ext = std::min(len, dep[std::size_t(v)]);
      anc.resize(std::size_t(ext));
      for (int k = 0, x = par[v]; k < ext; ++k) anc[std::size_t(k)] = x, x = par[x];
      for (int k = ext; k--;) ladder.push_back(anc[std::size_t(k)]);
      for (int k = 0, y = v; k < len; ++k) {
        head[std::size_t(y)] = v, vth[std::size_t(y)] = k, lpos[std::size_t(y)] = int(ladder.size());
        ladder.push_back(y), y = son[std::size_t(y)];
      }
    }
  }

  // 根からの道の表 (作業)。位置の順 (行きがけ順) に v を回したときの last_at_depth[dep[v]] が v の祖先の道になる。
  std::vector<int> make_last_at_depth() const {
    std::vector<int> last(std::size_t(dep.empty() ? 0 : *std::max_element(dep.begin(), dep.end())) + 1, 0);
    return last;
  }

  // 道の頭ごとの 2^j 個上の祖先の表。tab はその祖先の ladder での位置で、toff は頂点 → その道の表の始まり。
  void head_table(std::vector<int>& tab, std::vector<int>& toff) const {
    tab.clear(), toff.assign(std::size_t(n), -1);
    if (n <= 0) return;
    std::size_t total = 0;
    for (int v = 0; v < n; ++v)
      if (head[std::size_t(v)] == v) total += std::size_t(dep[std::size_t(v)] ? floor_log2(unsigned(dep[std::size_t(v)])) + 1 : 0);
    tab.reserve(total);
    std::vector<int> last = make_last_at_depth();
    for (int i = 0; i < n; ++i) {
      const int v = pre[std::size_t(i)], d = dep[std::size_t(v)];
      last[std::size_t(d)] = v;
      if (head[std::size_t(v)] != v) continue;
      const int k = d ? floor_log2(unsigned(d)) + 1 : 0;  // 根は 0 個
      const int off = int(tab.size());
      for (int j = 0; j < k; ++j) tab.push_back(lpos[std::size_t(last[std::size_t(d - (1 << j))])]);
      for (int y = v; y >= 0; y = son[std::size_t(y)]) toff[std::size_t(y)] = off;
    }
  }

  // 葉 (道の終わり) ごとの 2^j 個上の祖先の表。tab はその祖先の ladder での位置で、toff は頂点 → その道の表の始まり。
  void leaf_table(std::vector<int>& tab, std::vector<int>& toff) const {
    tab.clear(), toff.assign(std::size_t(n), -1);
    if (n <= 0) return;
    std::size_t total = 0;
    for (int v = 0; v < n; ++v)
      if (hgt[std::size_t(v)] == 0) total += std::size_t(dep[std::size_t(v)] ? floor_log2(unsigned(dep[std::size_t(v)])) + 1 : 0);
    tab.reserve(total);
    std::vector<int> last = make_last_at_depth();
    for (int i = 0; i < n; ++i) {
      const int v = pre[std::size_t(i)], d = dep[std::size_t(v)];
      last[std::size_t(d)] = v;
      if (hgt[std::size_t(v)] != 0) continue;  // 葉だけ
      const int k = d ? floor_log2(unsigned(d)) + 1 : 0;  // 根は 0 個
      const int off = int(tab.size());
      for (int j = 0; j < k; ++j) tab.push_back(lpos[std::size_t(last[std::size_t(d - (1 << j))])]);
      for (int y = head[std::size_t(v)]; y >= 0; y = son[std::size_t(y)]) toff[std::size_t(y)] = off;
    }
  }

  // 頂点ごとの 2 の冪の飛び先の表 (n * LOG)。LOG は floor(log2(n)) + 1。
  void full_table(std::vector<int>& up, int& LOG) const {
    LOG = 0;
    while ((1 << LOG) <= n) ++LOG;
    if (LOG < 1) LOG = 1;
    if (n <= 0) return;
    up.assign(std::size_t(n) * std::size_t(LOG), 0);
    for (int v = 0; v < n; ++v) up[std::size_t(v) * std::size_t(LOG)] = par[v] < 0 ? v : par[v];
    for (int j = 1; j < LOG; ++j)
      for (int v = 0; v < n; ++v) {
        const int a = up[std::size_t(v) * std::size_t(LOG) + std::size_t(j - 1)];
        up[std::size_t(v) * std::size_t(LOG) + std::size_t(j)] = up[std::size_t(a) * std::size_t(LOG) + std::size_t(j - 1)];
      }
  }
};

}  // namespace p5903
