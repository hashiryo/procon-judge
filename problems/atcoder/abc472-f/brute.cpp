// abc472-f の愚直解。各質問について、頂点 u から境界に沿って頂点 v まで進む鎖の頂点をそのまま並べ、
// その部分多角形の面積と重心を靴ひも公式で直接計算する。接頭和は使わないので、提出とは別の考え方になる。
// O(NQ) なので、小さい入力でだけ使う。
#include <cstdio>
#include <vector>
using namespace std;
using i128 = __int128_t;
int main() {
  int N, Q;
  if (scanf("%d %d", &N, &Q) != 2) return 1;
  vector<long long> x(N), y(N);
  for (int i = 0; i < N; ++i)
    if (scanf("%lld %lld", &x[i], &y[i]) != 2) return 1;
  vector<int> idx;
  for (int qi = 0; qi < Q; ++qi) {
    int u, v;
    if (scanf("%d %d", &u, &v) != 2) return 1;
    --u, --v;
    idx.clear();
    for (int i = u;; i = (i + 1) % N) {
      idx.push_back(i);
      if (i == v) break;
    }
    const int m = (int)idx.size();
    i128 a2 = 0, mx = 0, my = 0;
    for (int k = 0; k < m; ++k) {
      const int a = idx[k], b = idx[(k + 1) % m];
      const i128 cr = (i128)x[a] * y[b] - (i128)y[a] * x[b];
      a2 += cr;
      mx += cr * ((i128)x[a] + x[b]);
      my += cr * ((i128)y[a] + y[b]);
    }
    const long double d = 3.0L * (long double)a2;
    printf("%.15Lf %.15Lf\n", (long double)mx / d, (long double)my / d);
  }
}
