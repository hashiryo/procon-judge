// 今の Library の lib.cpp の算法 (F >= P の辺のグラフの最大独立集合を求める) を NeoLibrary の口に置き換えたもの。
// 辺が 1 本も無いときは k が存在しないので -1 を出す (今の lib.cpp はここで k = N + 1 を出してしまう)。
#include <array>
#include <iostream>
#include <vector>
#include "neo/algo/optimize/clique/clique.hpp"
using namespace std;
long long S;
int gen() { return (int)(S= S * 12345 % 1000003); }
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 cin >> S;
 int N= gen() % 120 + 2;
 int P= gen();
 vector<array<int, 2>> es;
 for(int i= 0; i < N; ++i)
  for(int j= i + 1; j < N; ++j) {
   int k= gen();
   if(k >= P) es.push_back({i, j});
  }
 if(es.empty()) {
  cout << -1 << '\n';
  return 0;
 }
 auto mis= max_independent_set(N, es);
 cout << (int)mis.size() + 1 << '\n';
 for(size_t i= 0; i < mis.size(); ++i) cout << (mis[i] + 1) << " \n"[i + 1 == mis.size()];
 return 0;
}
