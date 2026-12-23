// https://atcoder.jp/contests/abc221/tasks/abc221_g
// (x + y, x - y) で見ると、1 回の跳びはどちらの座標も D だけ増減し、増減は別々に選べる (上は +-、下は -+、左は --、右は ++)。
// 合計を S とすると、+ を選ぶ D の和が、それぞれ (S + A + B) / 2 と (S + A - B) / 2 になればよい。
#include <string>
#include <vector>
#include "neo/algo/optimize/knapsack/ReachableSums.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
signed main() {
 Scanner in;
 Printer out;
 int n, a, b;
 in >> n >> a >> b;
 vector<int> d(n);
 in >> d;
 int total= 0;
 for (int x : d) total+= x;
 ReachableSums s(total);
 for (int x : d) s.add(x);
 const int p= total + a + b, q= total + a - b;
 if (p % 2 != 0 || !s.contains(p / 2) || !s.contains(q / 2)) return out << "No\n", 0;
 vector<int> plus(n);
 for (int i : s.pick(p / 2)) plus[i]|= 1;
 for (int i : s.pick(q / 2)) plus[i]|= 2;
 string t(n, ' ');
 for (int i= 0; i < n; ++i) t[i]= "LUDR"[plus[i]];
 out << "Yes\n" << t << '\n';
}
