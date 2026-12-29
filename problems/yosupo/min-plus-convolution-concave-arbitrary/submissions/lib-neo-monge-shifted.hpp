#pragma once
#include <algorithm>
#include <cstdint>
#include "pj.hpp"
#include "neo/algo/optimize/monge/min_plus_convolution.hpp"

// lib-neo-monge.hpp と同じ計算を、型の直し (最小を引いて u32 にする) を構築子で済ませて、ライブラリの shifted の口で解く。
// yosupo_409555.hpp が入力の直しを計測区間の外でやるので、同じ条件で核どうしを比べる。
struct Solver {
  int n, m;
  std::vector<std::uint32_t> a, b;  // a は値の前後に 8 個ずつ余白を取る
  i64 off = 0;
  vector<i64> c;

  Solver(const vector<i64> &sa, const vector<i64> &sb) : n(sa.size()), m(sb.size()), a(sa.size() + 16, 0), b(sb.size()) {
    const i64 amin = *std::min_element(sa.begin(), sa.end()), bmin = *std::min_element(sb.begin(), sb.end());
    off = amin + bmin;
    for (int i = 0; i < n; ++i) a[i + 8] = std::uint32_t(sa[i] - amin);
    for (int i = 0; i < m; ++i) b[i] = std::uint32_t(sb[i] - bmin);
  }

  void run() {
    const auto d = min_plus_convolution_concave_shifted(a.data() + 8, b.data(), n, m);
    c.resize(d.size());
    for (std::size_t i = 0; i < d.size(); ++i) c[i] = off + i64(d[i]);
  }

  const vector<i64> &answer() const { return c; }
};
