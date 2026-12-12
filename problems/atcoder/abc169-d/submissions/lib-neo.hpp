#pragma once
#include "neo/algo/compute/nt/factorize.hpp"

// NeoLibrary の factorize_pairs で N を分解する。素数 p の指数 e に対して、使える z は
// p^1、p^2、… のうち指数の和が e 以下になる相異なるものだけなので、回数の最大は
// k(k+1)/2 <= e を満たす最大の k。素数ごとに独立に足せる。
inline long long run(unsigned long long n) {
  long long ans = 0;
  for (auto [p, e] : factorize_pairs(n)) {
    int k = 0;
    while ((long long)(k + 1) * (k + 2) / 2 <= e) ++k;
    ans += k;
  }
  return ans;
}
