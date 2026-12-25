// NeoLibrary の longest_increasing_subsequence (neo/algo/optimize/sequence/) で広義単調の LIS を取る。
// 今の Library の lib.cpp (mylib/misc/longest_increasing_subsequence.hpp) と同じ算法で、
// 列を逆から読んで広義単調の LIS の層の数を出す。
#include <iostream>
#include <vector>
#include "neo/algo/optimize/sequence/longest_increasing_subsequence.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
// 広義単調
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) in >> A[N - i - 1];
 auto [_, cand]= longest_increasing_subsequence(A, false);
 out << cand.size() << '\n';
 return 0;
}
