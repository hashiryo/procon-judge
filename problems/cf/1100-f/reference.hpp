#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// 問いを右端の順に並べ、要ごとに一番右の元を残す基底を左から育てる。位置が l 以上の要だけを使うと区間の基底になる。
#include <algorithm>
#include <numeric>

struct Solver {
  const vector<u32> &c;
  const vector<pair<int, int>> &queries;
  vector<u32> ans;
  Solver(const vector<u32> &c, const vector<pair<int, int>> &queries) : c(c), queries(queries) {}

  void run() {
    const int q = queries.size();
    vector<int> order(q);
    iota(order.begin(), order.end(), 0);
    stable_sort(order.begin(), order.end(), [&](int a, int b) { return queries[a].second < queries[b].second; });
    ans.assign(q, 0);
    u32 basis[32] = {};
    int pos[32] = {};
    int i = 0;
    for (const int k : order) {
      const auto [l, r] = queries[k];
      for (; i < r; ++i) {
        u32 x = c[i];
        int p = i;
        for (int h = 31; h >= 0 && x; --h) {
          if (!(x >> h & 1)) continue;
          if (!basis[h]) {
            basis[h] = x, pos[h] = p;
            break;
          }
          if (pos[h] < p) swap(x, basis[h]), swap(p, pos[h]);
          x ^= basis[h];
        }
      }
      u32 v = 0;
      for (int h = 31; h >= 0; --h)
        if (basis[h] && pos[h] >= l && (v ^ basis[h]) > v) v ^= basis[h];
      ans[k] = v;
    }
  }

  const vector<u32> &answers() const { return ans; }
};
