#pragma once
#include <cmath>
// 手書きの固定の分割数の Simpson。1024 等分 (2049 回)。N = 0 の x^(3/2) でも誤差は 1e-9 程度で、
// この問題の許す 1e-3 より十分小さい。
inline long double run(long long N) {
 using R= long double;
 R n= N;
 auto f= [n](R x) { return std::sqrt(x * x * x + n * n * n); };
 constexpr int M= 1024;
 R h= (R)1 / M, s= f(0) + f(1);
 for(int i= 1; i < M; ++i) s+= (i % 2 ? 4 : 2) * f(h * i);
 return s * h / 3;
}
