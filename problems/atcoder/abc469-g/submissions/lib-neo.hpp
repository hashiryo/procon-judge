#pragma once
// NeoLibrary の reeds_sloane と linear_recurrence を使う。
// 操作は添字の写し替え i -> r + s i (mod |T|、s = ±1) で、文字列の連結は写し替えの合成になる (二面体群)。
// 向き s は K+1 番ごとに同じになるので、番号を K+1 おきに取った回転量は、1 周期分の遷移行列の特性多項式 (次数 K 以下) の漸化式に法 |T| で従う。
// |T| は素数とは限らないので、2K 項から reeds_sloane で最短の漸化式を求め、linear_recurrence で先の項へ飛ぶ。
// 真の漸化式も最短の漸化式も長さは K 以下なので、2K 項が一致すれば先の項も一致する。
#include "neo/algo/compute/poly/linear_recurrence.hpp"
#include "neo/algo/compute/poly/reeds_sloane.hpp"
#include "neo/base/core/algebra/ZMod.hpp"

struct Solver {
  const vector<string> &s;
  const long long n;
  const string &t;
  string ans;
  Solver(const vector<string> &s, long long n, const string &t) : s(s), n(n), t(t) {}

  void run() {
    const int k = s.size();
    const u32 len = t.size();
    vector<u32> r;
    vector<char> f;
    // 写し替え (回転量 r、反転の有無 f) の合成は (x, y) o (z, w) = (x + (y ? -z : z), y ^ w)。
    auto compose = [&](u32 &x, char &y, u32 z, char w) { x = (x + (y ? len - z : z)) % len, y ^= w; };
    for (const string &str : s) {
      u32 x = 0;
      char y = 0;
      for (const char c : str) compose(x, y, c == 'a' ? 1 % len : len - 1, c == 'b');
      r.push_back(x), f.push_back(y);
    }
    const long long limit = 2 * k + (2 * k - 1) * (long long)(k + 1);
    while ((long long)r.size() < min(n, limit)) {
      const int i = r.size();
      u32 x = 0;
      char y = 0;
      for (int j = 1; j <= k; ++j) compose(x, y, r[i - j], f[i - j]);
      r.push_back(x), f.push_back(y);
    }
    u32 rn = 0;
    char fn = 0;
    if (n <= (long long)r.size()) rn = r[n - 1], fn = f[n - 1];
    else {
      // n0 は n と K+1 を法として同じで、K 以上 2K 以下。
      const long long n0 = k + (n - k) % (k + 1);
      vector<u32> x(2 * k);
      for (int j = 0; j < 2 * k; ++j) x[j] = r[n0 - 1 + j * (k + 1)];
      const vector<u32> c = reeds_sloane(x, len);
      if (!c.empty()) {
        using Z = ZMod<0>;
        Z::set_mod(len);
        vector<Z> cz(c.begin(), c.end()), a(x.begin(), x.begin() + c.size());
        rn = linear_recurrence(cz, a, (n - n0) / (k + 1)).val();
      }
      fn = f[n0 - 1];
    }
    ans.resize(len);
    for (u32 i = 0; i < len; ++i) ans[i] = t[(rn + (fn ? len - i : i)) % len];
  }

  const string &answer() const { return ans; }
};
