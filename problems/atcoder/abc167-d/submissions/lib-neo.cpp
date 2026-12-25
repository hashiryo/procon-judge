// lib.cpp を NeoLibrary の FunctionalGraph で書いたもの。
#include <iostream>
#include <vector>
#include "neo/base/ds/tree/FunctionalGraph.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 long long K;
 in >> N >> K;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) in >> A[i], --A[i];
 out << FunctionalGraph(A).jump(0, K) + 1 << '\n';
 return 0;
}
