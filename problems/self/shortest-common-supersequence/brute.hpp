#pragma once
// pj testdata crosscheck の愚直解。DP を使わず、入力に出てくる文字だけを並べて作った文字列を
// 長さ 1 から順にすべて試し、すべての s_i を部分列として含む最初の長さを返す。
// 最小の超系列には入力に出てこない文字は要らないので、文字は入力に出てくるものだけを並べる。
// 小さい入力 (seed 1000 以上、k <= 3、各 |s_i| <= 3、文字 <= 3 種類) だけを想定する。
#include <algorithm>
#include <cassert>
#include <string>
#include <vector>

inline int solve(const std::vector<std::string> &ss) {
  std::vector<std::string> v;
  for (const auto &s : ss)
    if (!s.empty()) v.push_back(s);
  if (v.empty()) return 0;
  std::string alpha;
  for (const auto &s : v)
    for (char c : s)
      if (alpha.find(c) == std::string::npos) alpha.push_back(c);
  std::sort(alpha.begin(), alpha.end());
  const int sigma = (int)alpha.size();
  int lo = 0, hi = 0;
  for (const auto &s : v) lo = std::max(lo, (int)s.size()), hi += (int)s.size();
  assert(v.size() <= 4 && hi <= 10 && sigma <= 3);
  auto is_subseq = [](const std::string &a, const std::string &b) {
    int j = 0;
    for (int i = 0; i < (int)a.size(); ++i) {
      while (j < (int)b.size() && b[j] != a[i]) ++j;
      if (j == (int)b.size()) return false;
      ++j;
    }
    return true;
  };
  std::string cur;
  for (int len = lo; len <= hi; ++len) {
    long long total = 1;
    for (int i = 0; i < len; ++i) total *= sigma;
    cur.resize(len);
    for (long long m = 0; m < total; ++m) {
      long long x = m;
      for (int i = len - 1; i >= 0; --i) {
        cur[i] = alpha[(std::size_t)(x % sigma)];
        x /= sigma;
      }
      bool ok = true;
      for (const auto &s : v)
        if (!is_subseq(s, cur)) {
          ok = false;
          break;
        }
      if (ok) return len;
    }
  }
  return hi;
}
