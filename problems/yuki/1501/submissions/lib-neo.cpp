// NeoLibrary の Rational (neo/base/core/algebra/Rational.hpp) で遷移の確率を分数のまま足し、
// K 番目の境目までの確率を全体で割る。今の Library の lib.cpp (mylib/algebra/Rational.hpp) と同じ算法。
#include <iostream>
#include "neo/base/core/algebra/Rational.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Q= Rational<long long>;
 int N, K;
 in >> N >> K;
 int A[N];
 for(int i= 0; i < N; ++i) in >> A[i];
 if(N == 1) return out << "1/1" << '\n', 0;
 Q d= 0, n= 0;
 for(int i= 0; i < N - 1; ++i) {
  d+= Q(1, A[i] * A[i + 1]);
  if(i == K - 2) n= d;
 }
 Q ans= n / d;
 if(ans == 0) out << 0 << '\n';
 else out << ans.num << "/" << ans.den << '\n';
 return 0;
}
