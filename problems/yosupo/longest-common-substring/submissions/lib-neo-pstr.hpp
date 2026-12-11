#pragma once
// NeoLibrary の neo/base/ds/string/PersistentString.hpp (永続文字列) だけを使い、最長共通部分文字列を求める提出。
// 長さ len の共通部分文字列があるかを、s と t の長さ len の窓の hash(pos, len) を並べ替えて突き合わせて決め、
// len を二分探索する。接尾辞配列や接尾辞オートマトンを使わない書き比べになる。
#include <algorithm>
#include <array>
#include <string>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/string/PersistentString.hpp"

struct Solver {
  PersistentString s, t;
  int n1, n2;
  array<int, 4> res{};
  vector<unsigned long long> ha, hb;
  Solver(const string &ss, const string &tt) : s(ss), t(tt), n1(ss.size()), n2(tt.size()) {}
  // 長さ len の共通部分文字列があるか。
  bool exists(int len) {
    const int na = n1 - len + 1, nb = n2 - len + 1;
    ha.resize(na), hb.resize(nb);
    for (int i = 0; i < na; ++i) ha[i] = s.hash(i, len);
    for (int j = 0; j < nb; ++j) hb[j] = t.hash(j, len);
    sort(ha.begin(), ha.end());
    sort(hb.begin(), hb.end());
    int i = 0, j = 0;
    while (i < na && j < nb) {
      if (ha[i] < hb[j]) ++i;
      else if (ha[i] > hb[j]) ++j;
      else return true;
    }
    return false;
  }
  void run() {
    int ok = 0, ng = min(n1, n2) + 1;
    while (ng - ok > 1) {
      const int m = (ok + ng) / 2;
      (exists(m) ? ok : ng) = m;
    }
    if (ok == 0) {
      res = {0, 0, 0, 0};
      return;
    }
    // 長さ ok の共通部分文字列の位置を探す。s の窓を (ハッシュ, 位置) で並べ替える。
    vector<pair<unsigned long long, int>> src(n1 - ok + 1);
    for (int i = 0; i + ok <= n1; ++i) src[i] = {s.hash(i, ok), i};
    sort(src.begin(), src.end());
    for (int j = 0; j + ok <= n2; ++j) {
      const unsigned long long h = t.hash(j, ok);
      const auto it = lower_bound(src.begin(), src.end(), pair<unsigned long long, int>{h, -1});
      if (it != src.end() && it->first == h) {
        res = {it->second, it->second + ok, j, j + ok};
        return;
      }
    }
    res = {0, 0, 0, 0};
  }
  array<int, 4> answer() const { return res; }
};
