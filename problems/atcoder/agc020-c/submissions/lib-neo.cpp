// https://atcoder.jp/contests/agc020/tasks/agc020_c
// 空の和の 0 も入れると、部分和を並べた列は合計について対称になる。真ん中は、合計の半分以上で作れる最小の数。
#include <vector>
#include "neo/algo/optimize/knapsack/ReachableSums.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
signed main() {
 Scanner in;
 Printer out;
 int n;
 in >> n;
 vector<int> a(n);
 in >> a;
 int total= 0;
 for (int x : a) total+= x;
 ReachableSums s(total);
 for (int x : a) s.add(x);
 out << s.next((total + 1) / 2) << '\n';
}
