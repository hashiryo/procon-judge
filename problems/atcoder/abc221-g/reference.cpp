// 期待出力を作る参照実装。部分和を足す順に調べ、作れるようになった番号を残して跳び方を復元する、O(N S) の DP。
// (x + y, x - y) で見ると、上は (+, -)、下は (-, +)、左は (-, -)、右は (+, +) になる。
#include <cstdio>
#include <string>
#include <vector>
using namespace std;
int main() {
  int n, a, b, s = 0;
  if (scanf("%d %d %d", &n, &a, &b) != 3) return 1;
  vector<int> d(n);
  for (int& x : d) {
    if (scanf("%d", &x) != 1) return 1;
    s += x;
  }
  const int p = s + a + b, q = s + a - b;
  if (p % 2 || p < 0 || q < 0 || p > 2 * s || q > 2 * s) return puts("No"), 0;
  vector<short> first(s + 1, -1);
  first[0] = 0;
  int m = 0;
  for (int i = 1; i <= n; ++i) {
    m += d[i - 1];
    short* const f = first.data();
    for (int x = m; x >= d[i - 1]; --x)
      if (f[x] < 0 && f[x - d[i - 1]] >= 0) f[x] = short(i);
  }
  if (first[p / 2] < 0 || first[q / 2] < 0) return puts("No"), 0;
  vector<char> u(n), v(n);
  for (int x = p / 2; x; x -= d[first[x] - 1]) u[first[x] - 1] = 1;
  for (int x = q / 2; x; x -= d[first[x] - 1]) v[first[x] - 1] = 1;
  string t(n, ' ');
  for (int i = 0; i < n; ++i) t[i] = u[i] ? v[i] ? 'R' : 'U' : v[i] ? 'D' : 'L';
  printf("Yes\n%s\n", t.c_str());
}
