#include <iostream>
#include <vector>
#include "neo/base/core/util/fibonacci_search.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 string S;
 in >> S;
 vector<int> p;
 for(int i= 0; i < N; ++i)
  if(S[i] == '?') p.push_back(i);
 auto f= [&](int n) {
  for(int i= 0; i < n; ++i) S[p[i]]= 'A';
  for(int i= n; i < (int)p.size(); ++i) S[p[i]]= 'C';
  long long a= 0, ret= 0;
  for(int i= 0; i < N; ++i) {
   if(S[i] == 'A') ++a;
   else ret+= a;
  }
  return ret;
 };
 auto [x, fx]= fibonacci_search<true>(f, 0, p.size());
 out << fx << '\n';
 return 0;
}
