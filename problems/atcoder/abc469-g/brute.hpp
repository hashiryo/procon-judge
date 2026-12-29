#pragma once
// 愚直解。添字の置換を文字列の順に合成する (群の式も周期性も使わない)。N と |T| が小さいときだけ解ける。
#include <numeric>

struct Solver {
  const vector<string> &s;
  const long long n;
  const string &t;
  string ans;
  Solver(const vector<string> &s, long long n, const string &t) : s(s), n(n), t(t) {}

  void run() {
    const int k = s.size(), L = t.size();
    vector<int> a(L), b(L), id(L);
    iota(id.begin(), id.end(), 0);
    for (int i = 0; i < L; ++i) a[i] = (i + 1) % L, b[i] = L - 1 - i;
    // p を当ててから q を当てる合成は、i -> p[q[i]]。
    auto compose = [&](const vector<int> &p, const vector<int> &q) {
      vector<int> res(L);
      for (int i = 0; i < L; ++i) res[i] = p[q[i]];
      return res;
    };
    vector<vector<int>> g;
    for (const string &w : s) {
      vector<int> p = id;
      for (const char c : w) p = compose(p, c == 'a' ? a : b);
      g.push_back(p);
    }
    while ((long long)g.size() < n) {
      vector<int> p = id;
      for (int j = 1; j <= k; ++j) p = compose(p, g[g.size() - j]);
      g.push_back(p);
    }
    ans.resize(L);
    for (int i = 0; i < L; ++i) ans[i] = t[g[n - 1][i]];
  }

  const string &answer() const { return ans; }
};
