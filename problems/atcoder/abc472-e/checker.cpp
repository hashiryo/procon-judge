// atcoder-abc472-e のチェッカ。引数は入力、提出の出力、期待出力の順 (pj の約束)。
// 答えは 1 つに決まらないので、出入力のグラフに対して提出の出力が正しいかを確かめる。
// 各テストケースについて、-1 ならグラフが二部グラフであること、頂点の列なら長さ K が 3 以上の奇数で、
// 頂点がすべて 1 から N の範囲で相異なり、隣り合う頂点 (最後と最初を含む) の間に辺があることを見る。
// 期待出力は使わない (参照実装の出力も、愚直解の出力も、同じ規則で判定する)。
#include <algorithm>
#include <cstdio>
#include <vector>
using namespace std;
namespace {
bool read_int(FILE* f, int& x) { return fscanf(f, "%d", &x) == 1; }
int fail(const char* msg) {
  fprintf(stderr, "%s\n", msg);
  return 1;
}
}  // namespace
int main(int argc, char** argv) {
  if (argc < 4) return 2;
  FILE* in = fopen(argv[1], "r");
  FILE* out = fopen(argv[2], "r");
  FILE* exp = fopen(argv[3], "r");
  if (!in || !out || !exp) return 2;
  int t;
  if (!read_int(in, t)) return 2;
  vector<int> seen;
  for (int ti = 0; ti < t; ++ti) {
    int n, m;
    if (!read_int(in, n) || !read_int(in, m)) return 2;
    vector<vector<int>> adj(n);
    for (int i = 0; i < m; ++i) {
      int a, b;
      if (!read_int(in, a) || !read_int(in, b)) return 2;
      --a, --b;
      adj[a].push_back(b), adj[b].push_back(a);
    }
    for (auto& v : adj) sort(v.begin(), v.end());
    // グラフが二部グラフかどうか。
    vector<int> col(n, -1), q(n);
    bool bip = true;
    for (int s = 0; s < n && bip; ++s) {
      if (col[s] >= 0) continue;
      int head = 0, tail = 0;
      col[s] = 0, q[tail++] = s;
      while (head < tail && bip) {
        const int u = q[head++];
        for (const int v : adj[u]) {
          if (col[v] < 0) {
            col[v] = col[u] ^ 1;
            q[tail++] = v;
          } else if (col[v] == col[u]) {
            bip = false;
            break;
          }
        }
      }
    }
    int k;
    if (!read_int(out, k)) return fail("提出の出力が途中で終わっています");
    if (k == -1) {
      if (!bip) return fail("奇数長の閉路があるのに -1 を出しています");
      continue;
    }
    if (k < 3 || k % 2 == 0 || k > n) return fail("K が 3 以上の奇数でないか、N を超えています");
    if ((int)seen.size() < n) seen.assign(n, -1);
    vector<int> vs(k);
    for (int i = 0; i < k; ++i) {
      if (!read_int(out, vs[i])) return fail("頂点の列が途中で終わっています");
      --vs[i];
      if (vs[i] < 0 || vs[i] >= n) return fail("頂点の番号が 1 から N の外です");
      if (seen[vs[i]] == ti) return fail("同じ頂点が 2 回出てきます");
      seen[vs[i]] = ti;
    }
    for (int i = 0; i < k; ++i) {
      const int a = vs[i], b = vs[(i + 1) % k];
      if (!binary_search(adj[a].begin(), adj[a].end(), b)) return fail("隣り合う頂点の間に辺がありません");
    }
  }
  int extra;
  if (read_int(out, extra)) return fail("余計な出力があります");
  return 0;
}
