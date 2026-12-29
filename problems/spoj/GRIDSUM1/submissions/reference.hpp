#pragma once
// 参照実装。1 行目 (e, q1, q2) を全部試す。2 行目と 3 行目は、それぞれ先頭の値の取れる範囲の幅を掛ける。O(R^3)。
#include <algorithm>

struct Solver {
  const vector<Query> &queries;
  vector<u64> ans;
  Solver(const vector<Query> &queries) : queries(queries) {}

  void run() {
    for (const Query &query : queries) {
      const long long R = query.b - query.a, s = query.n - 4 * query.a;
      u64 total = 0;
      if (s >= 0 && s <= 4 * R)
        for (long long e = 0; e <= R; ++e)
          for (long long q1 = 0; q1 <= R; ++q1) {
            // 2 行目の先頭 t は [0, R] ∩ [s - e - q1 - R, s - e - q1] ∩ [q2 - e, R + q2 - e]。
            const long long lo1 = max(0LL, s - e - q1 - R), hi1 = min(R, s - e - q1);
            for (long long q2 = 0; q2 <= R; ++q2) {
              const long long odd = min(hi1, R + q2 - e) - max(lo1, q2 - e) + 1;
              if (odd <= 0) continue;
              // 3 行目の先頭 t は [0, R] ∩ [e - q2, R + e - q2] ∩ [q1 + e - R, q1 + e]。
              const long long even = min({R, R + e - q2, q1 + e}) - max({0LL, e - q2, q1 + e - R}) + 1;
              if (even > 0) total += odd * even;
            }
          }
      ans.push_back(total);
    }
  }

  const vector<u64> &answer() const { return ans; }
};
