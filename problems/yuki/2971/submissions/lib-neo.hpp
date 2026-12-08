#pragma once
#include <cmath>
#include "neo/algo/compute/numeric/adaptive_simpson.hpp"
// ∫_0^1 sqrt(x^3 + N^3) dx。N = 0 では端で 2 階微分が発散するので、適応 Simpson で eps = 1e-9 まで詰める。
inline long double run(long long N) {
 using R= long double;
 R n= N;
 auto f= [n](R x) { return std::sqrt(x * x * x + n * n * n); };
 return adaptive_simpson(f, (R)0, (R)1, (R)1e-9, 50);
}
