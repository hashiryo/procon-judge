#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <tuple>
#include <vector>
// enumerate_quotients の前の版。l を 1 から進めて q = N / l、r = N / q で飛ばし、q は大きい順に出るので
// 最後に逆順にする。区間 1 つあたり整数の割り算を 2 回使う。
// neo/base/core/nt/quotient.hpp が q の昇順に 1 回ずつ割る形に替えたので、書き比べの記録として置く。
inline std::vector<std::tuple<unsigned long long, unsigned long long, unsigned long long>>
enumerate_quotients_two_div(unsigned long long N) {
 std::vector<std::tuple<unsigned long long, unsigned long long, unsigned long long>> ret;
 if(!N) return ret;
 unsigned long long s= std::sqrt((long double)N);
 while(s > 0 && s * s > N) --s;
 while((s + 1) <= N / (s + 1)) ++s;
 ret.reserve(2 * s + 1);
 for(unsigned long long l= 1;;) {
  const unsigned long long q= N / l, r= N / q;
  ret.emplace_back(q, l - 1, r);
  if(r == N) break;
  l= r + 1;
 }
 std::reverse(ret.begin(), ret.end());
 return ret;
}
