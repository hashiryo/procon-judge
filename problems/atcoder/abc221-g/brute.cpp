// 愚直解。4^N 通りの跳び方を全部試す。N <= 8 くらいまで。
#include <cstdio>
#include <string>
#include <vector>
using namespace std;
static int n, a, b;
static vector<int> d;
static string t;
static bool go(int i, int x, int y) {
  if (i == n) return x == a && y == b;
  static const char C[] = "UDLR";
  static const int X[] = {0, 0, -1, 1}, Y[] = {1, -1, 0, 0};
  for (int k = 0; k < 4; ++k) {
    t.push_back(C[k]);
    if (go(i + 1, x + d[i] * X[k], y + d[i] * Y[k])) return true;
    t.pop_back();
  }
  return false;
}
int main() {
  if (scanf("%d %d %d", &n, &a, &b) != 3) return 1;
  d.resize(n);
  for (int& x : d)
    if (scanf("%d", &x) != 1) return 1;
  if (go(0, 0, 0)) printf("Yes\n%s\n", t.c_str());
  else puts("No");
}
