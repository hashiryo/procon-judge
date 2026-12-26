#pragma once
#include <string>
#include <vector>
#include "pj.hpp"
#include "neo/algo/count/string/wildcard_pattern_matching.hpp"
// 名前の付いたワイルドカード一致の関数を呼ぶ。構築は文字列を写すだけで、照合はすべて run() の中で行う。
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
