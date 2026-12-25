#pragma once
// NeoLibrary の wildcard_pattern_matching_fast (neo/algo/count/string/wildcard_pattern_matching_fast.hpp、sirkit の写し) を使う。
// 同じ問題の写し yosupo_422854.hpp と、ライブラリ部分を NeoLibrary から読むほかは同じ中身。構築は文字列を写すだけで、照合は
// すべて計測区間に入る。
#include <string>
#include "neo/algo/count/string/wildcard_pattern_matching_fast.hpp"
struct Solver {
  std::string s, t, ans;
  Solver(const std::string &s_, const std::string &t_) : s(s_), t(t_) {}
  void run() {
    const auto m = wildcard_pattern_matching_fast(s, t);
    ans.resize(m.size());
    for (std::size_t i = 0; i < m.size(); ++i) ans[i] = m[i] ? '1' : '0';
  }
  const std::string &answer() const { return ans; }
};
