#pragma once
// NeoLibrary の discrete_log を呼ぶ。yosupo-discrete-logarithm-mod の lib-neo.hpp と同じ部品を、
// p < 2^31 の素数 1 件の入力で測る。p はこの問題の制約で素数なので、内部の合成数の道は通らない。
#include "neo/algo/compute/nt/discrete_log.hpp"

inline long long run(unsigned long long p, unsigned long long b, unsigned long long n) {
  return discrete_log(b, n, p);
}
