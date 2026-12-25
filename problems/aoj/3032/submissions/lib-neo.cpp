// NeoLibrary の GeneralMatching (neo/algo/optimize/matching/GeneralMatching.hpp) で解く。
#include <array>
#include <cstdlib>
#include <iostream>
#include <vector>
#include "neo/algo/optimize/matching/GeneralMatching.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, A, B;
 in >> N >> A >> B;
 vector<int> a(N), b(N);
 for(int i= 0; i < N; i++) in >> a[i] >> b[i];
 vector<array<int, 2>> es;
 for(int i= 0; i < N; i++) {
  if(abs(a[i] - b[i]) <= A || (B <= abs(a[i] - b[i]) && abs(a[i] - b[i]) <= 2 * A)) es.push_back({i, i + N});
  for(int j= i + 1; j < N; j++) {
   int tmp= abs(a[i] + a[j] - b[i] - b[j]);
   if(tmp <= A || (B <= tmp && tmp <= 2 * A)) es.push_back({i, j});
  }
 }
 out << GeneralMatching(2 * N, es).size() << '\n';
 return 0;
}
