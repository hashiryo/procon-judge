#pragma once
// 手元の比較用の写し (先頭が _ なので pj は提出として扱わない)。
// 極大クリークの列挙を、外側の段を縮退の順に回す Eppstein–Löffler–Strash の形 (Bron–Kerbosch に
// Tomita のピボット、頂点の集合はビット列) で解く。NeoLibrary の maximal_cliques.hpp (外側の段を
// 縮退の順にしない形) と手元の速さを比べるためだけのもので、提出ではない。solve の口と戻り値は
// lib-neo.hpp と同じ。
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <functional>
#include <queue>
#include <type_traits>
#include <vector>
#include "neo/algo/optimize/clique/clique.hpp"

namespace bk_els_internal {
using clique_internal::u64;
using clique_internal::u128;
using clique_internal::row;
using clique_internal::count_row;
// 最小幅 (smallest-last) の順。次数の小さい頂点から順に外し、次数が同じなら番号の小さい頂点から外す。
// 外した順の逆を並べる。新番号 i の頂点はこの順の i 番目で、この順に番号を振り直して根で 1 回彩色すると、
// 貪欲彩色の色の数が小さくなりやすい (Prosser, arXiv:1207.4616)。
inline std::vector<int> smallest_last_order(const std::vector<u128>& adj, int n, int w) {
 using node= std::pair<int, int>;  // (次数, 頂点)
 std::priority_queue<node, std::vector<node>, std::greater<node>> pq;
 std::vector<int> deg(n);
 for(int v= 0; v < n; ++v) {
  deg[v]= count_row(row(adj, w, v), w);
  pq.emplace(deg[v], v);
 }
 std::vector<char> gone(n, 0);
 std::vector<int> removal;
 removal.reserve(n);
 for(int step= 0; step < n; ++step) {
  // 次数は減る一方なので、残っている頂点について最後に push した (次数, 番号) が最初に出てくる。
  int v;
  while(true) {
   const node p= pq.top();
   pq.pop();
   if(!gone[p.second] && deg[p.second] == p.first) {
    v= p.second;
    break;
   }
  }
  gone[v]= 1, removal.push_back(v);
  const u128* a= row(adj, w, v);
  for(int i= 0; i < w; ++i) {
   u64 lo= u64(a[i]), hi= u64(a[i] >> 64);
   for(; lo; lo&= lo - 1) {
    const int u= i * 128 + __builtin_ctzll(lo);
    if(gone[u]) continue;
    --deg[u], pq.emplace(deg[u], u);
   }
   for(; hi; hi&= hi - 1) {
    const int u= i * 128 + 64 + __builtin_ctzll(hi);
    if(gone[u]) continue;
    --deg[u], pq.emplace(deg[u], u);
   }
  }
 }
 std::vector<int> order(n);
 for(int i= 0; i < n; ++i) order[i]= removal[n - 1 - i];
 return order;
}
// 頂点を to_new で振り直した隣接を組む。build で多重辺は 1 本のビットにしてあるので、u < v の組だけを見る。
inline std::vector<u128> renumber(const std::vector<u128>& adj, int n, int w, const std::vector<int>& to_new) {
 std::vector<u128> ret(std::size_t(n) * w);
 for(int u= 0; u < n; ++u) {
  const u128* a= row(adj, w, u);
  const int ru= to_new[u];
  for(int i= 0; i < w; ++i) {
   u64 lo= u64(a[i]), hi= u64(a[i] >> 64);
   for(; lo; lo&= lo - 1) {
    const int v= i * 128 + __builtin_ctzll(lo);
    if(v <= u) continue;
    const int rv= to_new[v];
    ret[std::size_t(ru) * w + (rv >> 7)]|= u128(1) << (rv & 127);
    ret[std::size_t(rv) * w + (ru >> 7)]|= u128(1) << (ru & 127);
   }
   for(; hi; hi&= hi - 1) {
    const int v= i * 128 + 64 + __builtin_ctzll(hi);
    if(v <= u) continue;
    const int rv= to_new[v];
    ret[std::size_t(ru) * w + (rv >> 7)]|= u128(1) << (rv & 127);
    ret[std::size_t(rv) * w + (ru >> 7)]|= u128(1) << (ru & 127);
   }
  }
 }
 return ret;
}
template <class F>
[[gnu::always_inline]] inline bool emit(const F& out, std::vector<int>& clique) {
  if constexpr (std::is_same_v<std::invoke_result_t<const F&, std::vector<int>&>, bool>) return !out(clique);
  else {
    out(clique);
    return false;
  }
}
[[gnu::always_inline]] inline int popcount_and(const u128* a, const u128* b, int w) {
  int c = 0;
  for (int k = 0; k < w; ++k) {
    const u128 x = a[k] & b[k];
    c += __builtin_popcountll(u64(x >> 64)) + __builtin_popcountll(u64(x));
  }
  return c;
}
[[gnu::always_inline]] inline int popcount_all(const u128* a, int w) {
  int c = 0;
  for (int k = 0; k < w; ++k) c += __builtin_popcountll(u64(a[k] >> 64)) + __builtin_popcountll(u64(a[k]));
  return c;
}
template <class F>
class Enumerator {
  const std::vector<u128>& adj;
  const int w;
  const std::vector<int>& to_old;
  const F& out;
  std::vector<u128> pbuf, xbuf;
  std::vector<int> clique;
  [[gnu::always_inline]] void reserve_depth(int d) {
    const std::size_t need = std::size_t(d + 1) * w;
    if (pbuf.size() < need) pbuf.resize(std::max(need, pbuf.size() * 2 + w));
    if (xbuf.size() < need) xbuf.resize(std::max(need, xbuf.size() * 2 + w));
  }
  [[gnu::always_inline]] u128* p_at(int d) { return pbuf.data() + std::size_t(d) * w; }
  [[gnu::always_inline]] u128* x_at(int d) { return xbuf.data() + std::size_t(d) * w; }
  bool step(int depth, int v) {
    const u128* P = p_at(depth);
    const u128* X = x_at(depth);
    const u128* av = clique_internal::row(adj, w, v);
    u128* cp = p_at(depth + 1);
    u128* cx = x_at(depth + 1);
    bool any_p = false, any_x = false;
    for (int k = 0; k < w; ++k) {
      const u128 a = P[k] & av[k];
      cp[k] = a, any_p |= a != 0;
      const u128 b = X[k] & av[k];
      cx[k] = b, any_x |= b != 0;
    }
    clique.push_back(to_old[v]);
    bool stop = false;
    if (any_p) stop = dfs(depth + 1);
    else if (!any_x) stop = emit(out, clique);
    clique.pop_back();
    p_at(depth)[v >> 7] &= ~(u128(1) << (v & 127));
    x_at(depth)[v >> 7] |= u128(1) << (v & 127);
    return stop;
  }
  bool dfs(int depth) {
    reserve_depth(depth + 1);
    int best_u = -1, best_c = -1;
    {
      const u128* P = p_at(depth);
      const int pcount = popcount_all(P, w);
      for (int k = 0; k < w; ++k) {
        u64 lo = u64(P[k]), hi = u64(P[k] >> 64);
        for (; lo; lo &= lo - 1) {
          const int u = (k << 7) + __builtin_ctzll(lo);
          const int c = popcount_and(P, clique_internal::row(adj, w, u), w);
          if (c > best_c) best_c = c, best_u = u;
        }
        for (; hi; hi &= hi - 1) {
          const int u = (k << 7) + 64 + __builtin_ctzll(hi);
          const int c = popcount_and(P, clique_internal::row(adj, w, u), w);
          if (c > best_c) best_c = c, best_u = u;
        }
      }
      if (best_c < pcount) {
        const u128* X = x_at(depth);
        for (int k = 0; k < w && best_c < pcount; ++k) {
          u64 lo = u64(X[k]), hi = u64(X[k] >> 64);
          for (; lo && best_c < pcount; lo &= lo - 1) {
            const int u = (k << 7) + __builtin_ctzll(lo);
            const int c = popcount_and(P, clique_internal::row(adj, w, u), w);
            if (c > best_c) best_c = c, best_u = u;
          }
          for (; hi && best_c < pcount; hi &= hi - 1) {
            const int u = (k << 7) + 64 + __builtin_ctzll(hi);
            const int c = popcount_and(P, clique_internal::row(adj, w, u), w);
            if (c > best_c) best_c = c, best_u = u;
          }
        }
      }
    }
    const u128* au = clique_internal::row(adj, w, best_u);
    for (int k = 0; k < w; ++k) {
      u64 lo = u64(p_at(depth)[k]) & ~u64(au[k]);
      for (; lo; lo &= lo - 1)
        if (step(depth, (k << 7) + __builtin_ctzll(lo))) return true;
      u64 hi = u64(p_at(depth)[k] >> 64) & ~u64(au[k] >> 64);
      for (; hi; hi &= hi - 1)
        if (step(depth, (k << 7) + 64 + __builtin_ctzll(hi))) return true;
    }
    return false;
  }
 public:
  Enumerator(const std::vector<u128>& adj_, int w_, const std::vector<int>& to_old_, const F& out_)
      : adj(adj_), w(w_), to_old(to_old_), out(out_) {}
  void run(int n) {
    reserve_depth(0);
    for (int i = 0; i < n; ++i) {
      u128* P = p_at(0);
      u128* X = x_at(0);
      const u128* a = clique_internal::row(adj, w, i);
      const int wi = i >> 7, bi = i & 127;
      const u128 low_mask = (u128(1) << bi) - 1;
      bool any_p = false, any_x = false;
      for (int k = 0; k < w; ++k) {
        if (k < wi) X[k] = a[k], P[k] = 0, any_x |= X[k] != 0;
        else if (k > wi) P[k] = a[k], X[k] = 0, any_p |= P[k] != 0;
        else {
          P[k] = a[k] & ~low_mask, X[k] = a[k] & low_mask;
          any_p |= P[k] != 0, any_x |= X[k] != 0;
        }
      }
      bool stop = false;
      if (any_p) clique.assign(1, to_old[i]), stop = dfs(0);
      else if (!any_x) clique.assign(1, to_old[i]), stop = emit(out, clique);
      if (stop) return;
    }
  }
};
}  // namespace bk_els_internal

inline std::vector<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es) {
  assert(n >= 0);
  std::vector<std::vector<int>> res;
  if (n == 0) return res;
  const int w = (n + 127) >> 7;
  std::vector<clique_internal::u128> adj = clique_internal::build(n, es);
  const std::vector<int> sl = bk_els_internal::smallest_last_order(adj, n, w);
  std::vector<int> to_new(n), to_old(n);
  for (int i = 0; i < n; ++i) {
    to_old[i] = sl[n - 1 - i];
    to_new[to_old[i]] = i;
  }
  std::vector<clique_internal::u128> adj2 = bk_els_internal::renumber(adj, n, w, to_new);
  auto collect = [&](const std::vector<int> &c) { res.push_back(c); };
  bk_els_internal::Enumerator<decltype(collect)> solver(adj2, w, to_old, collect);
  solver.run(n);
  return res;
}
