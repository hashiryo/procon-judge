#include <array>
#include <iostream>
#include "neo/algo/optimize/clique/sparse_independent_set.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, M;
 cin >> N >> M;
 vector<array<int, 2>> es(M);
 for(auto& e: es) cin >> e[0] >> e[1];
 auto ans= max_independent_set_sparse(N, es);
 int n= ans.size();
 cout << n << '\n';
 for(int i= 0; i < n; i++) cout << ans[i] << " \n"[i == n - 1];
 return 0;
}
