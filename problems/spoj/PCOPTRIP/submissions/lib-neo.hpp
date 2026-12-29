#pragma once
// [gcd(a,b)=1] などをメビウス関数の和に開くと、答えは平方因子を持たない x, y, z の
// Σ μ(x)μ(y)μ(z) ⌊N/lcm(x,y)⌋ ⌊N/lcm(y,z)⌋ ⌊N/lcm(z,x)⌋ になる。
// 0 でない項は 3 組の lcm がすべて N 以下のものだけなので、lcm <= N を辺にしたグラフを作り、
// 3 つとも同じ、2 つが同じ、全部違う (三角形を for_each_triangle で列挙して 6 倍) に分けて足す。
#include <numeric>
#include "neo/algo/count/graph/triangles.hpp"

struct Solver {
  const vector<int> &ns;
  vector<long long> ans;
  Solver(const vector<int> &ns) : ns(ns) {}

  static long long solve(int n) {
    vector<int> mu(n + 1, 0), primes, lpf(n + 1, 0);
    if (n >= 1) mu[1] = 1;
    for (int i = 2; i <= n; ++i) {
      if (!lpf[i]) lpf[i] = i, primes.push_back(i), mu[i] = -1;
      for (const int p : primes) {
        if (p > lpf[i] || (long long)i * p > n) break;
        lpf[i * p] = p, mu[i * p] = p == lpf[i] ? 0 : -mu[i];
      }
    }
    // 平方因子を持たない数に 0 からの番号を振り、lcm = l の組 (x < y) を l ごとに作る。
    vector<int> id(n + 1, -1), val;
    for (int x = 1; x <= n; ++x)
      if (mu[x]) id[x] = val.size(), val.push_back(x);
    vector<array<int, 2>> es;
    vector<int> ps, divs;
    for (int l = 2; l <= n; ++l) {
      if (!mu[l]) continue;
      ps.clear();
      for (int m = l; m > 1; m /= lpf[m]) ps.push_back(lpf[m]);
      divs.assign(1, 1);
      for (const int p : ps)
        for (int i = 0, s = divs.size(); i < s; ++i) divs.push_back(divs[i] * p);
      const int k = ps.size();
      for (int mask = 0; mask < (1 << k); ++mask) {
        const int x = divs[mask], rest = ((1 << k) - 1) ^ mask;
        for (int sub = mask;; sub = (sub - 1) & mask) {
          const int y = divs[rest | sub];
          if (x < y) es.push_back({id[x], id[y]});
          if (!sub) break;
        }
      }
    }
    long long res = 0;
    for (const int x : val) res += mu[x] * (long long)(n / x) * (n / x) * (n / x);
    for (const auto &[u, v] : es) {
      const int x = val[u], y = val[v];
      const long long q = n / (x / gcd(x, y) * y);
      res += 3 * q * q * (mu[y] * (long long)(n / x) + mu[x] * (long long)(n / y));
    }
    for_each_triangle(val.size(), es, [&](int a, int b, int c) {
      const int x = val[a], y = val[b], z = val[c];
      const long long q = n / (x / gcd(x, y) * y), r = n / (y / gcd(y, z) * z), s = n / (z / gcd(z, x) * x);
      res += 6 * mu[x] * mu[y] * mu[z] * q * r * s;
    });
    return res;
  }

  void run() {
    for (const int n : ns) ans.push_back(solve(n));
  }

  const vector<long long> &answer() const { return ans; }
};
