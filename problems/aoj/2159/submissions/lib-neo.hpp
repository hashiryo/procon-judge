#pragma once
// NeoLibrary の geometry (neo/base/core/geo/ の Point、Line、line_through、bisector、reflect) と
// Rational (neo/base/core/algebra/Rational.hpp) で、線対称の軸があるかを確かめる。
// 今の Library の提出 (lib-rational.hpp と common.hpp の GeoSolver<Rational<__int128_t>>) と同じ算法で、座標の型も同じ約分ありの __int128 にした。
// common.hpp は mylib の geometry を include していて提出からは差し替えられないので、同じ手順を Neo の型でこの提出の中に書き直した。
// long long の座標では、reflect の分母が 2.5e18 まで育ち、足し算の num * r.den が 2.5e19 であふれる。
#include <array>
#include <set>
#include <utility>
#include <vector>
#include "pj.hpp"
#include "neo/base/core/algebra/Rational.hpp"
#include "neo/base/core/geo/Line.hpp"

struct Solver {
  using R = Rational<__int128, true>;
  using P = Point<R>;
  using L = Line<R>;

  vector<array<i64, 2>> src;
  bool ans = false;

  explicit Solver(const vector<array<i64, 2>> &src) : src(src) {}

  void run() {
    const int n = (int)src.size();
    vector<P> ps(n);
    std::set<P> s;
    for (int i = 0; i < n; ++i) ps[i] = P{R(src[i][0]), R(src[i][1])}, s.insert(ps[i]);

    // 全部が 1 直線に乗っていると、対称軸が無限にあるので別扱い。
    bool online = true;
    L m = line_through(ps[0], ps[1]);
    for (int i = 2; i < n; ++i) online &= m.where(ps[i]) == 0;
    if (online) {
      ans = false;
      return;
    }

    // 軸があるなら、先頭 3 点のいずれかは軸の上か、他の点と対になる。
    vector<L> ls;
    for (int i = 3; i--;)
      for (int j = i + 1; j < n; ++j) ls.emplace_back(bisector(ps[i], ps[j]));

    auto check = [&](const L &l) {
      int on = 0;
      auto ref = reflect(l);
      for (const P &p : ps) {
        on += l.where(p) == 0;
        if (!s.count(ref(p))) return false;
      }
      return on <= 2;
    };

    ans = false;
    for (auto &l : ls) ans |= check(l);
  }

  bool answer() const { return ans; }
};
