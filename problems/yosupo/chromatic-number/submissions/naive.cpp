#include "pj.hpp"
// 愚直解: 色数 k を 1 から順に増やし、k 彩色できるかを頂点の順に色を
// 割り当てるバックトラックで調べる。最悪 O(k^N)。
// Library Checker の sol に naive が無いので、ここで書いた。
// 色は使った色の番号までしか置かず、色の入れ替えで同じになる割り当てを重複して
// 数えない。N = 20 の大きいケースは 10 秒に収まらず TLE になる。
//
// 入力: N M、続く M 行に u v (0 <= u, v < N)。出力: 彩色数 C。
namespace {
int n, m;
int adj[20];  // adj[v] は v の隣接頂点のビットマスク
int col[20];  // col[v] は v に置いた色 (0 始まり)

bool dfs(int v, int k, int used) {
  if (v == n) return true;
  // 使っていない色を 1 つだけ新しい色として許す (色の順列の重複を除く)。
  const int limit = used < k ? used + 1 : k;
  for (int c = 0; c < limit; ++c) {
    bool ok = true;
    for (int u = 0; u < v; ++u) {
      if (col[u] == c && ((adj[v] >> u) & 1)) {
        ok = false;
        break;
      }
    }
    if (!ok) continue;
    col[v] = c;
    const int next_used = used > c ? used : c + 1;
    if (dfs(v + 1, k, next_used)) return true;
  }
  return false;
}
}  // namespace

signed main() {
  must_scan(scanf("%d%d", &n, &m), 2);
  for (int i = 0; i < m; ++i) {
    int u, v;
    must_scan(scanf("%d%d", &u, &v), 2);
    adj[u] |= 1 << v;
    adj[v] |= 1 << u;
  }
  for (int k = 1; k <= n; ++k) {
    if (dfs(0, k, 0)) {
      printf("%d\n", k);
      return 0;
    }
  }
}
