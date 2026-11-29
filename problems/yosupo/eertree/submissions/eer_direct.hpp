#pragma once
// eer_hy に direct link を足した版。direct link は、回文木の頂点 v と文字 c について、v の真の回文接尾辞を suffix link でたどったうち
// (odd を除く)、v の中で 1 つ前の文字が c であるものの長さが最大の頂点を指す (Wang、Yang、Zhu の double-ended eertree、arXiv
// 2210.02292 の 2.3.1 節の dlink(v, c)。元は Rubinchik と Shur の工夫)。当てはまるものが無ければ odd を指す。
// 位置 i の文字 x について、直前の最長の回文接尾辞 u を x で伸ばせないときは dlink(u, x) が伸ばせる回文になり、新しい頂点の suffix
// link も dlink(u, x) の x の遷移として 1 回で引けるので、suffix link をたどる繰り返しが消える。表は頂点ごとに幅 k の行で持つ
// (10^6 頂点で 26 文字なら 104 MB。メモリの上限は 1024 MB)。頂点を作るたびに suffix link の先の行を写して 1 か所だけ直すので、
// 頂点あたり k 回の書き込みがかかる。行の写しを避ける形は eer_quick.hpp にある。
// 回文木の実装を比べた記録は algo-notes の notes/eertree.md にある。
#include <array>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>
#ifdef __linux__
#include <sys/mman.h>
#endif
#include "pj.hpp"

namespace eer_direct {
// bytes byte の 0 で埋まった領域。2 MB 以上なら、Linux では 2 MB 境界の mmap に置いて huge page を頼む。
class Zeroed {
  void *p = nullptr;
#ifdef __linux__
  size_t mapped = 0;
#endif

 public:
  explicit Zeroed(size_t bytes) {
#ifdef __linux__
    constexpr size_t H = size_t(1) << 21;
    if (bytes >= H) {
      const size_t b = (bytes + 4095) & ~size_t(4095);
      void *m = mmap(nullptr, b + H, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
      if (m != MAP_FAILED) {
        char *q = static_cast<char *>(m), *a = reinterpret_cast<char *>((reinterpret_cast<uintptr_t>(q) + H - 1) & ~(H - 1));
        if (a != q) munmap(q, a - q);
        munmap(a + b, q + H - a);
        madvise(a, b, MADV_HUGEPAGE);
        p = a, mapped = b;
        return;
      }
    }
#endif
    p = calloc(bytes ? bytes : 1, 1);
  }
  ~Zeroed() {
#ifdef __linux__
    if (mapped) {
      munmap(p, mapped);
      return;
    }
#endif
    free(p);
  }
  Zeroed(const Zeroed &) = delete;
  Zeroed &operator=(const Zeroed &) = delete;
  void *get() const { return p; }
};
// 頂点の長さと suffix link、1 つ目の子 ow、行の番号と 1 つ目の子の文字 ro (上位 24 bit が行の番号で 0 なら行が無い、下位 8 bit が文字で
// 255 なら子が無い)。行の無い頂点は 0 番の行 (0 で埋まっている) を指すので、子は分岐なしで引ける。
struct Node {
  int len, link, ow;
  unsigned ro;
};
constexpr unsigned NONE = 255;
// v に n 個分の領域を取り (中身はまだ書かない)、Linux ではその領域のページに huge page を頼む。vector の領域は 2 MB 境界から
// 始まるとは限らないので、huge page に載るのは領域の内側にある 2 MB の区切りだけになる。
template <class T> inline void reserve_huge(std::vector<T> &v, size_t n) {
  v.reserve(n);
#ifdef __linux__
  const uintptr_t b = reinterpret_cast<uintptr_t>(v.data()) & ~uintptr_t(4095), e = (reinterpret_cast<uintptr_t>(v.data() + n) + 4095) & ~uintptr_t(4095);
  if (b < e) madvise(reinterpret_cast<void *>(b), e - b, MADV_HUGEPAGE);
#endif
}
}  // namespace eer_direct

struct Solver {
  string s;
  EertreeAnswer ans;

  explicit Solver(const string &s) : s(s) {}

  void run() {
    using namespace eer_direct;
    const int n = int(s.size());
    const unsigned char *t = reinterpret_cast<const unsigned char *>(s.data());
    array<unsigned char, 256> code{};
    array<bool, 256> used{};
    for (int i = 0; i < n; ++i) used[t[i]] = true;
    int k = 0;
    for (int c = 0; c < 256; ++c)
      if (used[c]) code[c] = (unsigned char)k++;
    const int cap = n + 2;
    // 頂点の列 (cap 個)、遷移の行、direct link の表 (cap 行、幅 k) を 1 つの領域に置く。direct link の 0 は odd で、0 で埋まった行は
    // そのまま根の行 (どの文字でも odd) になる。
    const size_t rows_cap = (size_t(cap) / 2 + 2) * k;
    Zeroed buf(size_t(cap) * sizeof(Node) + rows_cap * sizeof(int) + size_t(cap) * k * sizeof(int));
    Node *nd = static_cast<Node *>(buf.get());
    int *rows = reinterpret_cast<int *>(nd + cap);
    int *dlt = rows + rows_cap;
    nd[0] = {-1, 0, 0, NONE}, nd[1] = {0, 0, 0, NONE};
    int cnt = 2;
    unsigned nrow = 1;
    auto child = [&](int u, int c) {
      const Node &e = nd[u];
      const int a = e.ow, b = rows[size_t(e.ro >> 8) * k + c];
      return (e.ro & 255) == unsigned(c) ? a : b;
    };
    reserve_huge(ans.par, cap - 1), reserve_huge(ans.link, cap - 1), reserve_huge(ans.last, n);
    ans.last.resize(n);
    ans.par.push_back(0), ans.link.push_back(0);  // 0 番は使わない
    int last = 1;
    for (int i = 0; i < n; ++i) {
      const unsigned char x = t[i];
      const int c = code[x];
      int u = last;
      const int p = i - nd[u].len - 1;
      if (!(p >= 0 && t[p] == x)) u = dlt[size_t(u) * k + c];
      int e = child(u, c);
      if (!e) {
        const int w = cnt++, L = nd[u].len + 2;
        // 新しい頂点の suffix link は、u の direct link の x の遷移 (長さ 1 なら長さ 0 の根)
        int l = 1;
        if (L > 1) l = child(dlt[size_t(u) * k + c], c);
        nd[w] = {L, l, 0, NONE};
        ans.par.push_back(u - 1), ans.link.push_back(l - 1);
        Node &f = nd[u];
        if (f.ro == NONE) {
          f.ow = w, f.ro = unsigned(c);
        } else {
          if (!(f.ro >> 8)) rows[size_t(nrow) * k + (f.ro & 255)] = f.ow, f.ro |= nrow++ << 8;
          rows[size_t(f.ro >> 8) * k + c] = w;
        }
        // 新しい頂点の direct link の行は、suffix link の先の行を写して、その中で長さ len[suffix link] の接尾辞の 1 つ前の文字の欄
        // (長さ 0 なら足した文字) だけを suffix link に直したもの
        int *dw = dlt + size_t(w) * k;
        const int *dl = dlt + size_t(l) * k;
        for (int j = 0; j < k; ++j) dw[j] = dl[j];
        const int L2 = nd[l].len;
        dw[L2 ? int(code[t[i - L2]]) : c] = l;
        e = w;
      }
      last = e;
      ans.last[i] = last - 1;
    }
  }

  const EertreeAnswer &answer() const { return ans; }
};
