// 愚直解。空でない部分集合の和を全部並べて、真ん中を出す。N <= 20 くらいまで。
#include <algorithm>
#include <cstdio>
#include <vector>
using namespace std;
int main() {
  int n;
  if (scanf("%d", &n) != 1) return 1;
  vector<int> a(n), s;
  for (int& x : a)
    if (scanf("%d", &x) != 1) return 1;
  for (int t = 1; t < 1 << n; ++t) {
    int x = 0;
    for (int i = 0; i < n; ++i)
      if (t >> i & 1) x += a[i];
    s.push_back(x);
  }
  sort(s.begin(), s.end());
  printf("%d\n", s[s.size() / 2]);
}
