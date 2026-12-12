#pragma once
#include <optional>

#include "neo/algo/compute/nt/BinomialCoefficient.hpp"

// NeoLibrary の BinomialCoefficient をそのまま呼ぶ。法の上限が 10^9 に広がったので、素数べきに
// 分けずに法をそのまま渡せる (素数べきの和 Σ p^e <= 10^6 は構築子が確かめる。LOJ 181 の制約と同じ)。
// 法 1 はすべて 0。
class Solver {
 public:
  explicit Solver(int mod) : mod_(mod) {}
  void build() {
    if (mod_ > 1) bc_.emplace(mod_);
  }
  int query(long long n, long long m) const { return mod_ <= 1 ? 0 : bc_->nCr(n, m); }

 private:
  int mod_;
  std::optional<BinomialCoefficient> bc_;
};
