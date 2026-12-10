#pragma once
// NeoLibrary の prime_pi (Deléglise–Rivat) を呼ぶ。yosupo-counting-primes の lib-neo.hpp と
// 同じ部品を、n <= 10^11 の大きい入力で測る。
#include "neo/algo/count/nt/prime_pi.hpp"

inline unsigned long long run(unsigned long long n) { return prime_pi(n); }
