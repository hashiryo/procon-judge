// lib.cpp を NeoLibrary の Rerooting (木は辺の列で渡す) で書いたもの。値は bool。
#include <array>
#include <iostream>
#include <vector>
#include "neo/base/engine/tree/Rerooting.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<array<int, 2>> es(N - 1);
 for(auto& [a, b]: es) in >> a >> b, --a, --b;
 auto put_edge= [&](int, int, bool d) { return d; };
 auto op= [&](bool l, bool r) { return l | r; };
 auto put_vertex= [&](int, bool d) { return !d; };
 Rerooting<bool> dp(N, es, put_edge, op, false, put_vertex);
 vector<int> ans;
 for(int i= 0; i < N; ++i)
  if(dp[i]) ans.push_back(i + 1);
 out << ans.size() << '\n';
 for(int x: ans) out << x << '\n';
 return 0;
}
