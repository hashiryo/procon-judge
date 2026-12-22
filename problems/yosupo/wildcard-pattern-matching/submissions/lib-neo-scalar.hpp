#pragma once
#include <string>
#include <vector>
#include "pj.hpp"
#include "neo/algo/count/string/wildcard_pattern_matching_scalar.hpp"
// Codeforces の 64 KiB に収めるためのスカラーの核の版の確かめ。呼び方は lib-neo-wildcard.hpp と同じ。
struct Solver {
  std::string s, t, ans;

  Solver(const std::string &s_, const std::string &t_) : s(s_), t(t_) {}

  void run() {
    const std::vector<char> r = wildcard_pattern_matching(s, t);
    ans.resize(r.size());
    for (std::size_t i = 0; i < r.size(); ++i) ans[i] = r[i] ? '1' : '0';
  }

  const std::string &answer() const { return ans; }
};
