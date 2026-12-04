#include "pj.hpp"
// Library Checker の graph/tree_decomposition_width_2 を、NeoLibrary の tree_decomposition_width2
// (neo/algo/decide/graph/tree_decomposition_width2.hpp) で解く。次数 2 以下の頂点を消していく縮約で
// 木幅が 2 以下かを判定し、2 以下なら袋 (消した頂点と、消すときの残りの隣) と袋の木を出す。
// 次数 3 以上の頂点が残れば -1。出力は PACE 2017 Track A の形 (s td K w N、b の行、木の辺の行)。
// 写し (yosupo_404920.cpp) は同じ方法で、入出力が FastScanner と fwrite の版。
// 出力は行の形が一定でないので、pj.hpp の put_int で 1 MB ずつ組んで fwrite する。
#include "neo/algo/decide/graph/tree_decomposition_width2.hpp"

signed main() {
  read_token();  // p
  read_token();  // tw
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<array<int, 2>> es(m);
  for (auto& e : es) {
    must_scan(scanf("%d %d", &e[0], &e[1]), 2);
    --e[0], --e[1];
  }
  const auto td = tree_decomposition_width2(n, es);
  if (!td) {
    fputs("-1\n", stdout);
    return 0;
  }
  const int K = (int)td->start.size() - 1;
  auto buf = unique_ptr<char[]>(new char[1 << 20]);
  char *b = buf.get(), *p = b, *lim = b + (1 << 20) - 64;
  auto flush = [&] { fwrite(b, 1, p - b, stdout), p = b; };
  *p++ = 's', *p++ = ' ', *p++ = 't', *p++ = 'd', *p++ = ' ';
  p = put_int(p, K), *p++ = ' ';
  p = put_int(p, td->width), *p++ = ' ';
  p = put_int(p, n), *p++ = '\n';
  for (int k = 0; k < K; ++k) {
    *p++ = 'b', *p++ = ' ';
    p = put_int(p, k + 1);
    for (int j = td->start[k]; j < td->start[k + 1]; ++j) *p++ = ' ', p = put_int(p, td->vertex[j] + 1);
    *p++ = '\n';
    if (p > lim) flush();
  }
  for (const auto& e : td->tree_edge) {
    p = put_int(p, e[0] + 1), *p++ = ' ';
    p = put_int(p, e[1] + 1), *p++ = '\n';
    if (p > lim) flush();
  }
  flush();
  return 0;
}
