#include <iostream>
#include <vector>
#include <algorithm>
#include "neo/base/ds/tree/CartesianTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> p(N);
 for(int i= 0; i < N; ++i) in >> p[i];
 long long ans= 0;
 for(int _= 2; _--;) {
  reverse(p.begin(), p.end());
  CartesianTree ct(p, false);
  vector<array<int, 2>> st;
  for(int i= 0; i < N; ++i) {
   while(!st.empty() && st.back()[1] > p[i]) st.pop_back();
   int l= ct.range(i)[0];
   int n= lower_bound(st.begin(), st.end(), array{l, -1}) - st.begin();
   ans+= st.size() - n;
   st.push_back(array{i, p[i]});
  }
 }
 out << ans << '\n';
 return 0;
}
