#pragma once
// NeoLibrary の prime_pi (Deléglise–Rivat) を呼ぶ。yosupo-counting-primes の lib-neo.hpp と同じ
// 部品を、小さい入力 (n <= 10^8) で測る。
#include "neo/algo/count/nt/prime_pi.hpp"

inline unsigned long long run(unsigned long long n) { return prime_pi(n); }
