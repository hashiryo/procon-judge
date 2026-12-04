// NeoLibrary の longest_increasing_subsequence (neo/algo/optimize/sequence/) で広義単調の LIS を取る。
// 今の Library の lib.cpp (mylib/misc/longest_increasing_subsequence.hpp) と同じ算法で、
// 列を逆から読んで広義単調の LIS の層の数を出す。
#include <iostream>
#include <vector>
#include "neo/algo/optimize/sequence/longest_increasing_subsequence.hpp"
// 広義単調
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 int N;
 cin >> N;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) cin >> A[N - i - 1];
 auto [_, cand]= longest_increasing_subsequence(A, false);
 cout << cand.size() << '\n';
 return 0;
}
