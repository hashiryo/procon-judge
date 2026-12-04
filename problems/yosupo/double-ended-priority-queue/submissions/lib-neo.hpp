#pragma once
#include <algorithm>
#include "pj.hpp"
#include "neo/base/ds/set/OrderedSet.hpp"
// 両端から取り出せる多重集合を、NeoLibrary の OrderedSet (B+ 木) と値ごとの残りの個数で持つ。
// 値は全部構築のときに分かるので、座標圧縮した順位を OrderedSet のキーにする (計測区間の外)。
// 最小は next(0)、最大は prev(m - 1) で引く。
struct Solver {
  int n;
  std::vector<long long> s;
  std::vector<int> type;
  std::vector<long long> x;
  std::vector<long long> vals;  // 座標圧縮した値 (昇順)
  std::vector<int> rs;          // s の順位
  std::vector<int> rx;          // type 0 の x の順位 (それ以外は -1)
  std::vector<long long> ans;

  Solver(int n_, std::vector<long long> s_, std::vector<int> type_,
         std::vector<long long> x_)
      : n(n_), s(std::move(s_)), type(std::move(type_)), x(std::move(x_)) {
    vals.reserve(s.size() + type.size());
    for (long long v : s) vals.push_back(v);
    for (std::size_t i = 0; i < type.size(); ++i)
      if (type[i] == 0) vals.push_back(x[i]);
    std::sort(vals.begin(), vals.end());
    vals.erase(std::unique(vals.begin(), vals.end()), vals.end());
    rs.resize(s.size());
    for (std::size_t i = 0; i < s.size(); ++i)
      rs[i] = (int)(std::lower_bound(vals.begin(), vals.end(), s[i]) - vals.begin());
    rx.assign(type.size(), -1);
    for (std::size_t i = 0; i < type.size(); ++i)
      if (type[i] == 0)
        rx[i] = (int)(std::lower_bound(vals.begin(), vals.end(), x[i]) - vals.begin());
  }

  void run() {
    OrderedSet<false> st;
    std::vector<int> cnt(vals.size(), 0);
    for (int r : rs)
      if (cnt[r]++ == 0) st.insert(r);
    ans.clear();
    ans.reserve(type.size());
    for (std::size_t i = 0; i < type.size(); ++i) {
      if (type[i] == 0) {
        const int r = rx[i];
        if (cnt[r]++ == 0) st.insert(r);
      } else if (type[i] == 1) {
        const int r = *st.next(0);
        ans.push_back(vals[r]);
        if (--cnt[r] == 0) st.erase(r);
      } else {
        const int r = *st.prev((int)vals.size() - 1);
        ans.push_back(vals[r]);
        if (--cnt[r] == 0) st.erase(r);
      }
    }
  }

  const std::vector<long long> &answer() const { return ans; }
};
