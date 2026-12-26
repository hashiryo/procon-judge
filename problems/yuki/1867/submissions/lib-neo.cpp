// anti monge — NeoLibrary の LiChaoTree に、関数 dp[j] + D[j][i] を載せる (lib.cpp と同じ解き方)。
// 関数の型は番号 j だけを持つ。木は渡した範囲の中の x でだけ関数を呼ぶので、添字は溢れない。
#include <algorithm>
#include <limits>
#include <vector>
#include "neo/algo/optimize/line/LiChaoTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
static int N;
static vector<vector<int>> D;
static vector<int> dp;
struct Fn {
  int j;
  int operator()(long long x) const { return j < 0 ? numeric_limits<int>::max() : dp[j] + D[j][x]; }
  static Fn none() { return {-1}; }
};
signed main() {
  in >> N;
  vector<int> P(N);
  in >> P;
  D.assign(N, vector<int>(N + 1));
  for (int i = 0; i < N - 1; ++i) {
    vector<int> R(N + 1);
    for (int j = 0; j <= i; ++j) ++R[P[j]];
    for (int j = 0; j < N; ++j) R[j + 1] += R[j];
    int sum = 0;
    for (int j = i + 1; j < N; ++j) D[i + 1][j + 1] = sum += R[N] - R[P[j]];
  }
  dp.assign(N + 1, 0);
  out << 0 << '\n';
  vector<int> ndp(N + 1);
  for (int k = 1; k < N; ++k) {
    LiChaoTree<int, false, Fn> tree(k, N + 1);
    for (int i = k; i <= N; ++i) {
      ndp[i] = i == k ? 0 : tree.query(i);
      if (i < N) tree.add(Fn{i}, i + 1, N + 1);
    }
    copy(ndp.begin() + k, ndp.end(), dp.begin() + k);
    out << dp[N] << '\n';
  }
  return 0;
}
