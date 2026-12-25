#include <iostream>
#include <vector>
#include <numeric>
#include "neo/algo/compute/DiscreteLogAction.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> p(N);
 iota(p.begin(), p.end(), 0);
 int K;
 in >> K;
 while(K--) {
  int X, Y;
  in >> X >> Y;
  swap(p[--X], p[--Y]);
 }
 auto f= [](const vector<int>& l, const vector<int>& r) {
  const int n= l.size();
  vector<int> ret(n);
  for(int i= 0; i < n; ++i) ret[i]= r[l[i]];
  return ret;
 };
 DiscreteLogAction log(f, f, [](const vector<int>& x) { return x[0]; }, 1e9);
 int Q;
 in >> Q;
 while(Q--) {
  vector<int> A(N);
  for(int i= 0; i < N; ++i) in >> A[i], --A[i];
  auto ans= log(p, p, A) + 1;
  out << (ans ? ans : -1) << '\n';
 }
 return 0;
}
