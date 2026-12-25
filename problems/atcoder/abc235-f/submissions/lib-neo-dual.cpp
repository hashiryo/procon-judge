// lib-neo.cpp と同じ DFA の桁 DP を、値に二重数 DualNumber (neo/base/core/algebra/DualNumber.hpp) を使い、
// 個数と和を 1 つの型で持って回す。数字列の値を、位置 i の数字 d を掛けるたびに (1 + d * 10^(n-1-i) ε) を
// 掛けて 1 + (数) ε の形で作る。ε^2 = 0 なので、受理された列の値の和の ε の係数が求める和になる。
#include <string>
#include <vector>
#include "neo/algo/count/automata/DFA.hpp"
#include "neo/base/core/algebra/DualNumber.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  using Mint = ZMod<998244353>;
  std::string N;
  int M;
  in >> N >> M;
  int c = 0;
  for (int i = 0; i < M; ++i) {
    int C;
    in >> C, c |= 1 << C;
  }
  const int n = (int)N.size();
  std::vector<Mint> pw10(n);
  pw10[0] = 1;
  for (int i = 1; i < n; ++i) pw10[i] = pw10[i - 1] * 10;
  const std::vector<int> alp = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  auto tr1 = [&](int s, int q) { return s | ((q || s) << q); };
  auto ac1 = [&](int s) { return (s & c) == c; };
  DFA dfa_variety(alp, 0, tr1, ac1);
  auto dfa = leq_digits(N) & dfa_variety;
  using T = DualNumber<Mint>;
  auto op = [](const T &l, const T &r) { return l + r; };
  auto f = [&](const T &v, int a, int i) { return v * T(Mint(1), Mint(a) * pw10[n - 1 - i]); };
  out << dfa.dp(n, op, T(Mint(0), Mint(0)), f, T(Mint(1), Mint(0))).b << '\n';
}
