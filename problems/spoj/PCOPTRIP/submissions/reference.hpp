#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// 同じ和を、次数の小さい頂点から大きい頂点へ向き付けた隣接リストと印の配列で三角形を列挙して求める。
#include <algorithm>
#include <numeric>

struct Solver {
  const vector<int> &ns;
  vector<long long> ans;
  Solver(const vector<int> &ns) : ns(ns) {}

  static long long solve(int n) {
    vector<int> mu(n + 1, 0);
    mu[1] = 1;
    for (int i = 1; i <= n; ++i)
      for (int j = 2 * i; j <= n; j += i) mu[j] -= mu[i];
    vector<int> sf;
    for (int x = 1; x <= n; ++x)
      if (mu[x]) sf.push_back(x);
    // lcm(x, y) <= n の組は、g = gcd を固定して x = g a, y = g b (a, b は互いに素、g a b <= n)。
    vector<array<int, 2>> es;
    for (const int g : sf)
      for (long long a = 1; g * a <= n; ++a) {
        if (!mu[a] || gcd(g, (int)a) > 1) continue;
        for (long long b = a + 1; g * a * b <= n; ++b)
          if (mu[b] && gcd(g, (int)b) == 1 && gcd((int)a, (int)b) == 1) es.push_back({int(g * a), int(g * b)});
      }
    vector<int> deg(n + 1, 0);
    for (const auto &[x, y] : es) ++deg[x], ++deg[y];
    auto before = [&](int x, int y) { return deg[x] < deg[y] || (deg[x] == deg[y] && x < y); };
    vector<vector<int>> out(n + 1);
    for (auto [x, y] : es) {
      if (!before(x, y)) swap(x, y);
      out[x].push_back(y);
    }
    long long res = 0;
    for (const int x : sf) res += mu[x] * (long long)(n / x) * (n / x) * (n / x);
    auto f = [&](int x, int y) -> long long { return n / (x / gcd(x, y) * y); };
    for (const auto &[x, y] : es) {
      const long long q = f(x, y);
      res += 3 * q * q * (mu[y] * (long long)(n / x) + mu[x] * (long long)(n / y));
    }
    vector<long long> mark(n + 1, 0);
    for (const int x : sf) {
      for (const int y : out[x]) mark[y] = mu[y] * f(x, y);
      for (const int y : out[x])
        for (const int z : out[y])
          if (mark[z]) res += 6 * mu[x] * mu[y] * mark[z] * f(x, y) * f(y, z);
      for (const int y : out[x]) mark[y] = 0;
    }
    return res;
  }

  void run() {
    for (const int n : ns) ans.push_back(solve(n));
  }

  const vector<long long> &answer() const { return ans; }
};
