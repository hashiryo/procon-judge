#pragma once
#include <algorithm>
#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/quotient.hpp"

// 商 floor(n / i) が同じ i の区間ごとにまとめて足す。区間は O(sqrt N) 個。
// 今の Library の lib-enumerate-quotients.hpp と同じ算法で、区間の列挙を
// neo/base/core/nt/quotient.hpp の for_each_quotient に、剰余を ZMod に替えたもの。
// for_each_quotient は区間を vector に積まずに 1 つずつ渡すので、確保をしない。
struct Solver {
  i64 n, m, ans = 0;

  Solver(i64 n, i64 m) : n(n), m(m) {}

  void run() {
    using Z = ZMod<998244353>;
    Z sum = 0;
    for_each_quotient((u64)n, [&](u64 q, u64 l, u64 r) {
      const i64 ll = (i64)l, h = std::min<i64>(m, (i64)r);
      if (ll >= h) return;
      sum += Z((h * (h + 1) - ll * (ll + 1)) / 2) * Z((i64)q * ((i64)q + 3) / 2);
    });
    ans = sum.val();
  }

  i64 answer() const { return ans; }
};
