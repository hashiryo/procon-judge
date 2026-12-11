#pragma once
#include <array>
#include <string>
#include "pj.hpp"
#include "neo/algo/count/string/longest_common_substring.hpp"
// 名前の付いた最長の共通部分文字列の関数を呼ぶ。返す {a, b, c, d} は s[a, b) = t[c, d)。
struct Solver {
  std::string s, t;
  std::array<int, 4> ans{};

  Solver(const std::string &s_, const std::string &t_) : s(s_), t(t_) {}

  void run() {
    const LongestCommonSubstring r = longest_common_substring_positions(s, t);
    ans = {r.s_begin, r.s_begin + r.length, r.t_begin, r.t_begin + r.length};
  }

  std::array<int, 4> answer() const { return ans; }
};
