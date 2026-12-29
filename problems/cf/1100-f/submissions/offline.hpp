#pragma once
// 手書き。問いを右端の順に数え上げで並べ、位置の新しい元を残す基底 (20 本) を左から育てる。問いごとに 20 本を畳む。
struct Solver {
  const vector<u32> &c;
  const vector<pair<int, int>> &queries;
  vector<u32> ans;
  Solver(const vector<u32> &c, const vector<pair<int, int>> &queries) : c(c), queries(queries) {}

  static constexpr int B = 20;  // 値は 10^6 < 2^20

  void run() {
    const int n = c.size(), q = queries.size();
    vector<int> head(n + 1, -1), next(q);
    for (int k = q; k--;) {
      const int r = queries[k].second;
      next[k] = head[r], head[r] = k;
    }
    ans.assign(q, 0);
    u32 basis[B] = {};
    int pos[B];
    fill(pos, pos + B, -1);
    for (int i = 0; i < n; ++i) {
      u32 x = c[i];
      int p = i;
      for (int h = B - 1; x && h >= 0; --h) {
        if (!(x >> h & 1)) continue;
        if (pos[h] < p) {
          swap(x, basis[h]), swap(p, pos[h]);
          if (p < 0) break;
        }
        x ^= basis[h];
      }
      for (int k = head[i + 1]; k >= 0; k = next[k]) {
        const int l = queries[k].first;
        u32 v = 0;
        for (int h = B - 1; h >= 0; --h) v = max(v, v ^ (pos[h] >= l ? basis[h] : 0));
        ans[k] = v;
      }
    }
  }

  const vector<u32> &answers() const { return ans; }
};
