// yuki-1153 のチェッカ。引数は入力、提出の出力、期待出力の順 (pj の約束)。
//
// テストデータの .out は「i v」の形をしておらず (問題の内部の値の列)、期待出力に使えない。
// そこで、勝ち負けは入力から自分で求めて、提出の手が最善かを確かめる。
//
// ねこは互いに影響しないので、ゲームはねこごとの不偏ゲームの和になり、全体の Grundy 値の xor で勝ち負けが決まる。
// 木の上のねこの状態は (今いる頂点, 直前にいた頂点) だけで決まる。
// 木なので、それまでにいた頂点のうち今いる頂点に隣り合うのは直前の頂点だけだから。
//   g(v, p) = mex{ g(u, v) : u は v の隣で u != p }
//   g0(v)   = mex{ g(u, v) : u は v の隣 }   (最初の状態)
// 全体の値 X = xor_i g0(A_i)。
// えびちゃん (先手) に必勝法があるのは X != 0 のときだけで、最初の手 (i, v) が最善なのは、その手のあとの値 X ^ g0(A_i) ^ g(v, A_i) が 0 のとき。
#include <cstdio>
#include <vector>
using namespace std;
namespace {
struct Graph {
  int n;
  vector<vector<int>> adj;  // 隣接
  vector<int> par, order;   // 根 0 の親と、親が先に来る順
  vector<int> down, up, g0;
  // down[v] = g(v, par[v])、up[v] = g(par[v], v)、g0[v] = g(v, 無し)。
  explicit Graph(int n): n(n), adj(n), par(n, -1), down(n, 0), up(n, 0), g0(n, 0) {}
  // 辺を入れ終えてから、根 0 の親と、親が先に来る順を作る。
  void build() {
    par.assign(n, -1), order.clear();
    par[0] = 0, order.push_back(0);
    for (int i = 0; i < n; ++i) {
      const int v = order[i];
      for (int u : adj[v])
        if (par[u] == -1) par[u] = v, order.push_back(u);
    }
  }
  // 多重集合 {v : 条件} の mex。cnt は大きさ deg + 2 で、値が deg より大きいものは数えない (mex は集合の大きさ以下なので、それで足りる)。
  static int mex(const vector<int>& cnt, int deg) {
    int m = 0;
    while (m <= deg && cnt[m]) ++m;
    return m;
  }
  void solve() {
    // 子の値から down を作る (子が先に来る順に回る)。
    for (int i = n - 1; i >= 0; --i) {
      const int v = order[i];
      if (v == 0) continue;
      const int deg = (int)adj[v].size();
      vector<int> cnt(deg + 2, 0);
      for (int u : adj[v])
        if (u != par[v] && down[u] <= deg) ++cnt[down[u]];
      down[v] = mex(cnt, deg);
    }
    // 親の側の値から up と g0 を作る (親が先に来る順に回る)。
    for (int i = 0; i < n; ++i) {
      const int v = order[i];
      const int deg = (int)adj[v].size();
      vector<int> cnt(deg + 2, 0);
      for (int u : adj[v])
        if (u != par[v] && down[u] <= deg) ++cnt[down[u]];
      if (v != 0 && up[v] <= deg) ++cnt[up[v]];
      const int m = mex(cnt, deg);
      g0[v] = m;
      // 子 c から見た親の側の値は、v の集まりから down[c] を 1 つ除いた mex。
      // m より大きい値を除いても m のまま。
      // m より小さい値を 1 つだけ除いたときは、その値が新しい mex になる。
      for (int c : adj[v]) {
        if (c == par[v]) continue;
        const int x = down[c];
        up[c] = (x < m && cnt[x] == 1) ? x : m;
      }
    }
  }
  // 状態 (w, u): u の隣の w にいて、直前に u にいた。u は w の親でも子でもよい。
  int g(int u, int w) const {
    if (par[w] == u) return down[w];
    return up[u];  // par[u] == w
  }
};
// 10 進のトークンを long long に読む。-1 は符号つきで受ける。
bool read_int(FILE* f, long long& v) {
  char buf[32];
  if (fscanf(f, "%31s", buf) != 1) return false;
  int i = 0, sgn = 1;
  if (buf[0] == '-') sgn = -1, i = 1;
  if (!buf[i]) return false;
  v = 0;
  for (; buf[i]; ++i) {
    if (buf[i] < '0' || '9' < buf[i]) return false;
    v = v * 10 + (buf[i] - '0');
  }
  v *= sgn;
  return true;
}
int fail(const char* msg) { return fprintf(stderr, "%s\n", msg), 1; }
}  // namespace
int main(int argc, char** argv) {
  if (argc < 4) return 2;
  FILE* in = fopen(argv[1], "r");
  FILE* out = fopen(argv[2], "r");
  if (!in || !out) return 2;
  int n, m;
  if (fscanf(in, "%d %d", &n, &m) != 2) return 2;
  vector<int> a(m);
  for (int i = 0; i < m; ++i) {
    if (fscanf(in, "%d", &a[i]) != 1) return 2;
    --a[i];
  }
  Graph g(n);
  for (int i = 0; i < n - 1; ++i) {
    int u, v;
    if (fscanf(in, "%d %d", &u, &v) != 2) return 2;
    --u, --v;
    g.adj[u].push_back(v), g.adj[v].push_back(u);
  }
  g.build();
  g.solve();
  int x = 0;
  for (int i = 0; i < m; ++i) x ^= g.g0[a[i]];
  long long pi, pv;
  if (!read_int(out, pi) || !read_int(out, pv))
    return fail("出力を 2 つの整数として読めません");
  if (pi == -1) {
    if (pv != -1) return fail("i = -1 のときは v も -1 にしてください");
    if (x != 0) return fail("えびちゃんに必勝法があるのに -1 -1 を出しています");
  } else {
    if (x == 0) return fail("きりちゃんに必勝法がある (えびちゃんに必勝の初手が無い) のに手を出しています");
    if (pi < 1 || pi > m) return fail("i が 1 以上 M 以下ではありません");
    if (pv < 1 || pv > n) return fail("v が 1 以上 N 以下ではありません");
    const int u = a[pi - 1], w = (int)pv - 1;
    if (g.par[w] != u && g.par[u] != w) return fail("頂点 v は A_i に隣り合っていません");
    if ((x ^ g.g0[u] ^ g.g(u, w)) != 0)
      return fail("この手のあとにも相手に必勝法が残ります (最善の手ではありません)");
  }
  char extra[32];
  if (fscanf(out, "%31s", extra) == 1) return fail("出力が多すぎます");
  return 0;
}
