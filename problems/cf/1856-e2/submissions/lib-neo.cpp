// https://codeforces.com/problemset/problem/1856/E2
// 頂点 v を LCA とする組は、子の部分木を「v より小さい番号」と「大きい番号」の 2 組に分けた、大きさの和の積だけ作れる。どの頂点でも別々に最大にできる。
// 子の 1 つが残りの和以上なら、それだけを片方に置く。そうでなければ、部分和のうち合計の半分にいちばん近いものを取る。
// 部分和を解く頂点では、どの子の大きさも半分より小さいので、1 つの頂点が数えられるのは log n 回までで、合計は O(n log n)。
#include <algorithm>
#include <vector>
#include "neo/algo/optimize/knapsack/ReachableSums.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 Printer out;
 int n;
 in >> n;
 vector<int> parent(n - 1), size(n, 1), big(n), start(n + 1);
 in >> parent;
 for (int i= n; --i;) {
  const int p= --parent[i - 1];
  size[p]+= size[i], big[p]= max(big[p], size[i]), ++start[p + 1];
 }
 for (int v= 0; v < n; ++v) start[v + 1]+= start[v];
 vector<int> child(n - 1), at(start.begin(), start.end() - 1);
 for (int i= 1; i < n; ++i) child[at[parent[i - 1]]++]= size[i];
 long long answer= 0;
 for (int v= 0; v < n; ++v) {
  const int total= size[v] - 1;
  long long x= big[v];
  if (2 * x < total) {
   ReachableSums s(total);
   for (int k= start[v]; k < start[v + 1]; ++k) s.add(child[k]);
   x= s.prev(total / 2);
  }
  answer+= x * (total - x);
 }
 out << answer << '\n';
}
