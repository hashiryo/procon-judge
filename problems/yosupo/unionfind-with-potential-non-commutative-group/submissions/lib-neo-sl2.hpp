#pragma once
// NeoLibrary の PotentializedUnionFind に、2 次の正方行列を ZMod の 4 つの値で持つ群を載せる。common.hpp の群 (今の Library の
// 可変長の Matrix) は積のたびに領域を確保するので、群の側を sirkit の写し (yosupo_419950.hpp、固定の 4 つの値) にそろえて、
// Union-Find どうしを比べるための提出。
#include <array>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
struct SL2Fixed {
  using Z = ZMod<998244353>;
  struct T {
    Z a, b, c, d;
    bool operator==(const T &) const = default;
  };
  static T ti() { return {Z(1), Z(0), Z(0), Z(1)}; }
  static T op(const T &x, const T &y) {
    return {x.a * y.a + x.b * y.c, x.a * y.b + x.b * y.d, x.c * y.a + x.d * y.c, x.c * y.b + x.d * y.d};
  }
  // 行列式が 1 なので、逆行列は余因子を並べ替えるだけで出る。
  static T inv(const T &x) { return {x.d, -x.b, -x.c, x.a}; }
};
struct Solver {
  using Z = SL2Fixed::Z;
  PotentializedUnionFind<SL2Fixed> uf;
  explicit Solver(int n) : uf(n) {}
  int unite(int u, int v, const std::array<long long, 4> &x) {
    return uf.unite(u, v, SL2Fixed::T{Z(x[0]), Z(x[1]), Z(x[2]), Z(x[3])}) != 2;
  }
  bool diff(int u, int v, std::array<long long, 4> &out) {
    const auto d = uf.diff(u, v);
    if (!d) return false;
    out = {(long long)d->a.val(), (long long)d->b.val(), (long long)d->c.val(), (long long)d->d.val()};
    return true;
  }
};
