#pragma once
#include "neo/algo/compute/nt/tetration.hpp"

// テトレーション A↑↑N を法 M で求める。指数を λ のような値でたどる再帰 (法が小さいときは
// 65536 未満の素数の表で試し割りする道) は NeoLibrary の tetration.hpp が持っている。
// M <= 2000 なので、指数の法はすぐ 1 まで落ちる。
inline unsigned long long run(unsigned long long a, unsigned long long n, unsigned long long m) {
  return mod_tetration(a, n, m);
}
