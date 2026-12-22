#pragma once
// 実験: lib-neo-blocks と同じ計算を、huge page のヒープで 1 度済ませてから測る。
#include "neo/base/core/util/huge_heap.hpp"
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/ntt/fps_blocks.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> f, g, q, r;

 Solver(const std::vector<i64>& a, const std::vector<i64>& b): f(a.size()), g(b.size()) {
  for (size_t i= 0; i < a.size(); ++i) f[i]= Z::raw((unsigned)a[i]);
  for (size_t i= 0; i < b.size(); ++i) g[i]= Z::raw((unsigned)b[i]);
  run(), std::vector<Z>().swap(q), std::vector<Z>().swap(r);
 }

 void run() {
  auto qr= fps_blocks::divmod(f, g);
  q.swap(qr.first), r.swap(qr.second);
 }

 std::vector<i64> quotient() const { return conv(q); }
 std::vector<i64> remainder() const { return conv(r); }

 private:
 static std::vector<i64> conv(const std::vector<Z>& v) {
  std::vector<i64> w(v.size());
  for (size_t i= 0; i < v.size(); ++i) w[i]= v[i].val();
  return w;
 }
};
