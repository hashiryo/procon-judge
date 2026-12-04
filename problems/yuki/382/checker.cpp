// yuki-382 のチェッカ。引数は入力、提出の出力、期待出力の順 (pj の約束)。
//
// 問題は、親しさ F_ij が P 以上の組を 1 つも含まないチームの最大の人数 alpha を求め、k = alpha + 1 (どの k 人にもそのような組がある最小の k) と、alpha 人のそのようなチームを出すもの。
// F_ij >= P の辺を持つグラフを G とすると、alpha は G の最大独立集合の大きさで、alpha = N (G に辺が無い) のときだけ k が存在しない (-1)。
//
// 答えが一意でないので、k は入力から求めた値と比べ、チームの方は「k - 1 人、番号は 1..N、重複なし、どの 2 人も F < P」を確かめる。
// 期待出力は使わない。
#include <cstdio>
#include <cstring>
#include <vector>
using namespace std;
namespace {
int n;
unsigned long long adj[128][2];  // G の補グラフ (F < P の辺) の隣接
int best;
// 候補 P の頂点を貪欲彩色の色の昇順に並べる。
// 各色の頂点は互いに隣り合わない (補グラフ) ので、クリークは色ごとに 1 頂点しか使えず、色の数が大きさの上限になる。
int color_sort(const unsigned long long P[2], int* order, int* colors) {
  unsigned long long U[2] = {P[0], P[1]};
  int m = 0, c = 0;
  while (U[0] | U[1]) {
    ++c;
    unsigned long long Q[2] = {U[0], U[1]};
    while (Q[0] | Q[1]) {
      const int v = Q[0] ? __builtin_ctzll(Q[0]) : 64 + __builtin_ctzll(Q[1]);
      order[m] = v, colors[m++] = c;
      Q[v >> 6] &= ~(1ull << (v & 63));
      Q[0] &= ~adj[v][0], Q[1] &= ~adj[v][1];
      U[v >> 6] &= ~(1ull << (v & 63));
    }
  }
  return m;
}
// 補グラフの最大クリーク (Tomita の MCS)。best を更新する。
// order と colors は再帰の各段が自分用に持つ (共有すると、深い段が上書きして壊れる)。
void expand(int sz, unsigned long long P[2]) {
  int order[128], colors[128];
  const int m = color_sort(P, order, colors);
  for (int i = m - 1; i >= 0; --i) {
    if (sz + colors[i] <= best) return;
    const int v = order[i];
    unsigned long long Q[2] = {P[0] & adj[v][0], P[1] & adj[v][1]};
    if (sz + 1 > best) best = sz + 1;
    expand(sz + 1, Q);
    P[v >> 6] &= ~(1ull << (v & 63));
  }
}
int fail(const char* msg) { return fprintf(stderr, "%s\n", msg), 1; }
bool read_ll(FILE* f, long long& v) {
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
}  // namespace
int main(int argc, char** argv) {
  if (argc < 4) return 2;
  FILE* in = fopen(argv[1], "r");
  FILE* out = fopen(argv[2], "r");
  if (!in || !out) return 2;
  long long S0;
  if (fscanf(in, "%lld", &S0) != 1) return 2;
  // 問題文の擬似コードで N、P、F を作り直す。
  unsigned long long S = (unsigned long long)S0;
  S = S * 12345 % 1000003;
  n = (int)(S % 120) + 2;
  S = S * 12345 % 1000003;
  const int P = (int)S;
  vector<vector<int>> f(n, vector<int>(n, 0));
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j) {
      S = S * 12345 % 1000003;
      f[i][j] = f[j][i] = (int)S;
    }
  bool has_edge = false;
  memset(adj, 0, sizeof(adj));
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j) {
      if (f[i][j] >= P) has_edge = true;
      else adj[i][j >> 6] |= 1ull << (j & 63), adj[j][i >> 6] |= 1ull << (i & 63);
    }
  // G の最大独立集合の大きさ alpha (= 補グラフの最大クリークの大きさ)。
  best = 0;
  {
    unsigned long long P0[2] = {0, 0};
    for (int v = 0; v < n; ++v) P0[v >> 6] |= 1ull << (v & 63);
    expand(0, P0);
  }
  const int alpha = best;
  const long long k = has_edge ? alpha + 1 : -1;
  long long kk;
  if (!read_ll(out, kk)) return fail("出力を整数として読めません");
  if (kk != k) {
    if (k == -1)
      return fprintf(stderr, "G に辺が無い (どの k 人にも F >= P の組が無い) のに %lld を出しています\n", kk), 1;
    return fprintf(stderr, "k = %lld が最小ではありません (正しくは %lld)\n", kk, k), 1;
  }
  if (k == -1) {
    char extra[32];
    if (fscanf(out, "%31s", extra) == 1) return fail("-1 のあとに余計な出力があります");
    return 0;
  }
  // k - 1 人を読み、番号の範囲・重複・どの 2 人も F < P を確かめる。
  vector<int> team;
  vector<char> used(n + 1, 0);
  for (long long t = 0; t < k - 1; ++t) {
    long long x;
    if (!read_ll(out, x)) return fprintf(stderr, "チームの %lld 人目を読めません\n", t + 1), 1;
    if (x < 1 || x > n)
      return fprintf(stderr, "チームの %lld 人目の番号 %lld が 1 以上 N 以下ではありません\n", t + 1, x), 1;
    if (used[x]) return fprintf(stderr, "チームに %lld 番が 2 回出ています\n", x), 1;
    used[x] = 1;
    team.push_back((int)x - 1);
  }
  for (size_t i = 0; i < team.size(); ++i)
    for (size_t j = i + 1; j < team.size(); ++j)
      if (f[team[i]][team[j]] >= P)
        return fprintf(stderr, "%d 番と %d 番の親しさが P 以上です\n", team[i] + 1, team[j] + 1), 1;
  char extra[32];
  if (fscanf(out, "%31s", extra) == 1) return fail("出力が多すぎます");
  return 0;
}
