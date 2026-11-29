#pragma once
// eer_hy で suffix link をたどる繰り返しを、Rubinchik と Shur の quick link (arXiv 1506.04862) で短くする版。quick link は、頂点 v と
// その suffix link l = link[v] について、v の中で l の 1 つ前にある文字を b としたとき、v の真の回文接尾辞をたどって最初に現れる
// 「1 つ前の文字が b でない」頂点を指す。頂点あたり 1 本なので表は要らず、増えるのは頂点ごとに 4 バイトと 1 バイトだけになる。
// たどるときは、頂点 u で伸ばせなかったら、次に見る link[u] の 1 つ前の文字が足した文字と同じなら link[u] へ、違うなら、同じ文字が
// 続く限り伸ばせないので quick link でその並びを飛ばす。direct link の表を全部持つ版 (eer_direct.hpp) と違って、行の写しが無い。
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

namespace eer_quick {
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
// たどるときに読むもの。qc は、suffix link の 1 つ前の文字の番号に 1 を足したもの (0 は根)。qk は quick link。
struct Node {
  int len, link, qk;
  unsigned qc;
};
// 子を引くときと頂点を作るときにだけ読むもの。ow は 1 つ目の子、ro は行の番号と 1 つ目の子の文字 (上位 24 bit が行の番号で 0 なら
// 行が無い、下位 8 bit が文字で 255 なら子が無い)。
struct Sub {
  int ow;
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
}  // namespace eer_quick

struct Solver {
  string s;
  EertreeAnswer ans;

  explicit Solver(const string &s) : s(s) {}

  void run() {
    using namespace eer_quick;
    const int n = int(s.size());
    const unsigned char *t = reinterpret_cast<const unsigned char *>(s.data());
    array<unsigned char, 256> code{};
    array<bool, 256> used{};
    for (int i = 0; i < n; ++i) used[t[i]] = true;
    int k = 0;
    for (int c = 0; c < 256; ++c)
      if (used[c]) code[c] = (unsigned char)k++;
    const int cap = n + 2;
    // 頂点の列 (cap 個)、子の欄、遷移の行を 1 つの領域に置く。0 番の行 (0 で埋まっている) は、行の無い頂点が指す。
    const size_t rows_cap = (size_t(cap) / 2 + 2) * k;
    Zeroed buf(size_t(cap) * sizeof(Node) + size_t(cap) * sizeof(Sub) + rows_cap * sizeof(int));
    Node *nd = static_cast<Node *>(buf.get());
    Sub *sub = reinterpret_cast<Sub *>(nd + cap);
    int *rows = reinterpret_cast<int *>(sub + cap);
    nd[0] = {-1, 0, 0, 0}, nd[1] = {0, 0, 0, 0};  // 根の quick link は odd (0) で、qc はどの文字とも一致しない 0
    sub[0] = {0, NONE}, sub[1] = {0, NONE};
    int cnt = 2;
    unsigned nrow = 1;
    auto child = [&](int u, int c) {
      const Sub &e = sub[u];
      const int a = e.ow, b = rows[size_t(e.ro >> 8) * k + c];
      return (e.ro & 255) == unsigned(c) ? a : b;
    };
    reserve_huge(ans.par, cap - 1), reserve_huge(ans.link, cap - 1), reserve_huge(ans.last, n);
    ans.last.resize(n);
    ans.par.push_back(0), ans.link.push_back(0);  // 0 番は使わない
    int last = 1;
    for (int i = 0; i < n; ++i) {
      const unsigned char x = t[i];
      const int c = code[x], cq = c + 1;
      int u = last;
      while (true) {
        const int p = i - nd[u].len - 1;
        if (p >= 0 && t[p] == x) break;
        // link[u] の 1 つ前の文字が足した文字なら link[u] で止まり、違うなら同じ文字が続く限り止まらないので quick link で飛ぶ
        u = nd[u].qc == unsigned(cq) ? nd[u].link : nd[u].qk;
      }
      int e = child(u, c);
      if (!e) {
        const int w = cnt++, L = nd[u].len + 2;
        int l = 1;
        if (L > 1) {
          int v = nd[u].link;
          while (true) {
            const int p = i - nd[v].len - 1;
            if (p >= 0 && t[p] == x) break;
            v = nd[v].qc == unsigned(cq) ? nd[v].link : nd[v].qk;
          }
          l = child(v, c);
        }
        // 新しい頂点の quick link は、suffix link の先の quick link か、suffix link の先の 1 つ前の文字が新しい頂点のそれと違えば
        // suffix link の先の suffix link
        const int L2 = nd[l].len;
        const unsigned pc = unsigned(1 + (L2 ? int(code[t[i - L2]]) : c));
        nd[w] = {L, l, nd[l].qc != pc ? nd[l].link : nd[l].qk, pc};
        sub[w] = {0, NONE};
        ans.par.push_back(u - 1), ans.link.push_back(l - 1);
        Sub &f = sub[u];
        if (f.ro == NONE) {
          f.ow = w, f.ro = unsigned(c);
        } else {
          if (!(f.ro >> 8)) rows[size_t(nrow) * k + (f.ro & 255)] = f.ow, f.ro |= nrow++ << 8;
          rows[size_t(f.ro >> 8) * k + c] = w;
        }
        e = w;
      }
      last = e;
      ans.last[i] = last - 1;
    }
  }

  const EertreeAnswer &answer() const { return ans; }
};
