#pragma once
#include <optional>
#include <utility>
#include <vector>

#include "neo/algo/compute/nt/BinomialCoefficient.hpp"

// NeoLibrary の BinomialCoefficient は法 m <= 10^6 だけを受ける。LOJ 181 の法は 1e9 未満で
// 1e6 を超えることがあるので、1e6 以下ならそのまま 1 つ作り、超えるなら素因数に分けて
// 素数べき p^e ごとに 1 つずつ作る (Σ p^e <= 10^6 なので、どれも 1e6 以下になる)。
// 素数べきごとの値は中国剰余定理で法 M の値に束ねる。M = 1 はすべて 0。
class Solver {
 public:
  explicit Solver(int mod) : mod_(mod) {}
  void build() {
    if (mod_ <= 1) return;
    if (mod_ <= 1000000) {
      one_.emplace(mod_);
      return;
    }
    const auto f = factorize_pairs((unsigned long long)mod_);
    for (const auto &[p, e] : f) {
      int pe = 1;
      for (int k = 0; k < e; ++k) pe *= (int)p;
      parts_.push_back(Part{pe, 0, std::nullopt});
    }
    for (auto &part : parts_) {
      part.bc.emplace(part.pe);
      const unsigned long long mi = (unsigned long long)(mod_ / part.pe);
      const long long inv = inv_mod((long long)(mi % part.pe), (long long)part.pe);
      part.coeff = (unsigned long long)((unsigned __int128)mi * (unsigned long long)inv % mod_);
    }
  }
  int query(long long n, long long m) const {
    if (mod_ <= 1) return 0;
    if (one_) return one_->nCr(n, m);
    unsigned long long x = 0;
    for (const auto &part : parts_) {
      const unsigned long long r = (unsigned)part.bc->nCr(n, m);
      x += (unsigned long long)((unsigned __int128)r * part.coeff % mod_);
      if (x >= (unsigned long long)mod_) x -= (unsigned long long)mod_;
    }
    return (int)x;
  }

 private:
  struct Part {
    int pe;
    unsigned long long coeff;
    std::optional<BinomialCoefficient> bc;
  };
  int mod_;
  std::optional<BinomialCoefficient> one_;
  std::vector<Part> parts_;
};
