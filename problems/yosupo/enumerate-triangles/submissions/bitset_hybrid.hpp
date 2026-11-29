#pragma once
// 三角形の重みの和。各三角形を 3 頂点のうち順位が最大の頂点 c の回で 1 回だけ数える。
// 行き先の多い頂点は行き先を bitset で持つ。c の下位の隣接 a との共通部分は、
// まず語単位の AND の popcount で大きさを見て、小さいときは立っている bit を拾い、
// 大きいときは短い方の列 (out(a) か in(c)) を走査する。まばらなグラフでは
// 印の配列の走査だけになる。
#include <algorithm>
#include <numeric>
#include <vector>

struct Solver {
  static constexpr long long mod = 998244353;

  int n = 0;
  std::vector<int> x;                     // 順位に並べ替えたあとの頂点の値
  std::vector<int> in_head, in_list, in_val;   // in(c): c へ入る辺の相手と値
  std::vector<int> out_head, out_list, out_val;  // out(a): a から出る辺の先と値
  std::vector<int> bits_head;             // 重い頂点の bitset の位置 (軽い頂点は -1)
  std::vector<unsigned long long> bits_pool;
  int words = 0;
  long long ans = 0;

  Solver(int n_, std::vector<int> x_, std::vector<int> u, std::vector<int> v)
      : n(n_) {
    const int m = (int)u.size();
    std::vector<int> deg(n, 0);
    for (int i = 0; i < m; ++i) ++deg[u[i]], ++deg[v[i]];
    std::vector<int> ord(n);
    std::iota(ord.begin(), ord.end(), 0);
    std::sort(ord.begin(), ord.end(), [&](int p, int q) {
      return deg[p] != deg[q] ? deg[p] < deg[q] : p < q;
    });
    std::vector<int> rank(n);
    for (int i = 0; i < n; ++i) rank[ord[i]] = i;
    x.resize(n);
    for (int i = 0; i < n; ++i) x[i] = x_[ord[i]];
    std::vector<int> ea(m), eb(m), ord2(m);
    for (int i = 0; i < m; ++i) {
      int p = rank[u[i]], q = rank[v[i]];
      if (p > q) std::swap(p, q);
      ea[i] = p, eb[i] = q, ord2[i] = i;
    }
    std::sort(ord2.begin(), ord2.end(), [&](int p, int q) {
      return ea[p] != ea[q] ? ea[p] < ea[q] : eb[p] < eb[q];
    });
    out_head.assign(n + 1, 0);
    in_head.assign(n + 1, 0);
    for (int i = 0; i < m; ++i) ++out_head[ea[i] + 1], ++in_head[eb[i] + 1];
    for (int i = 0; i < n; ++i) out_head[i + 1] += out_head[i], in_head[i + 1] += in_head[i];
    out_list.resize(m);
    out_val.resize(m);
    in_list.resize(m);
    in_val.resize(m);
    std::vector<int> op(out_head.begin(), out_head.end() - 1);
    std::vector<int> ip(in_head.begin(), in_head.end() - 1);
    for (int t = 0; t < m; ++t) {
      const int i = ord2[t];
      out_list[op[ea[i]]] = eb[i];
      out_val[op[ea[i]]++] = x[eb[i]];
      in_list[ip[eb[i]]] = ea[i];
      in_val[ip[eb[i]]++] = x[ea[i]];
    }
    // 行き先の多い頂点だけ bitset を持つ。1 回の AND (words 語) に見合うかで決める。
    words = (n + 63) >> 6;
    bits_head.assign(n, -1);
    const long long thr = (long long)words * 4;
    for (int a = 0; a < n; ++a) {
      if (out_head[a + 1] - out_head[a] <= thr) continue;
      bits_head[a] = (int)bits_pool.size();
      bits_pool.resize(bits_pool.size() + words, 0ULL);
      unsigned long long *dst = bits_pool.data() + bits_head[a];
      for (int j = out_head[a]; j < out_head[a + 1]; ++j)
        dst[out_list[j] >> 6] |= 1ULL << (out_list[j] & 63);
    }
  }

  void run() {
    ans = 0;
    std::vector<unsigned int> mark(n, 0);
    std::vector<unsigned long long> in_bits(words), cur(words);
    unsigned int st = 0;
    for (int c = 0; c < n; ++c) {
      const int ih = in_head[c], ie = in_head[c + 1];
      const int ilen = ie - ih;
      if (ilen == 0) continue;
      ++st;
      for (int i = ih; i < ie; ++i) mark[in_list[i]] = st;
      // 重い a の走査の手間が bitset の下ごしらえに見合うなら in(c) の bitset を作る。
      long long heavy_scan = 0;
      int heavy_cnt = 0;
      for (int i = ih; i < ie; ++i) {
        const int a = in_list[i];
        if (bits_head[a] >= 0) heavy_scan += out_head[a + 1] - out_head[a], ++heavy_cnt;
      }
      const bool use_bits = heavy_cnt >= 1 && heavy_scan > (long long)words * 4;
      if (use_bits) {
        std::fill(in_bits.begin(), in_bits.end(), 0ULL);
        for (int i = ih; i < ie; ++i) {
          const int a = in_list[i];
          in_bits[a >> 6] |= 1ULL << (a & 63);
        }
      }
      const long long xc = x[c];
      long long acc = 0;
      for (int i = ih; i < ie; ++i) {
        const int a = in_list[i];
        const int bh = bits_head[a];
        const int olen = out_head[a + 1] - out_head[a];
        unsigned long long s = 0;
        if (bh >= 0 && use_bits) {
          const unsigned long long *src = bits_pool.data() + bh;
          long long cnt = 0;
          for (int t = 0; t < words; ++t) {
            cur[t] = src[t] & in_bits[t];
            cnt += __builtin_popcountll(cur[t]);
          }
          if (words + 2 * cnt < std::min(ilen, olen)) {
            // 共通部分が短い: 立っている bit を拾う。
            for (int t = 0; t < words; ++t) {
              unsigned long long w = cur[t];
              const int base = t << 6;
              while (w) {
                s += (unsigned long long)x[base + __builtin_ctzll(w)];
                w &= w - 1;
              }
            }
          } else if (ilen < olen) {
            // c に入る辺を走査し、a の bitset で membership を引く。
            for (int t2 = ih; t2 < ie; ++t2) {
              const int b = in_list[t2];
              s += (unsigned long long)in_val[t2] &
                   (0ULL - ((src[b >> 6] >> (b & 63)) & 1ULL));
            }
          } else {
            for (int j = out_head[a]; j < out_head[a + 1]; ++j) {
              const unsigned long long hit = (mark[out_list[j]] == st);
              s += (unsigned long long)out_val[j] & (0ULL - hit);
            }
          }
        } else {
          for (int j = out_head[a], je = out_head[a + 1]; j < je; ++j) {
            const unsigned long long hit = (mark[out_list[j]] == st);
            s += (unsigned long long)out_val[j] & (0ULL - hit);
          }
        }
        if (s) acc += (long long)x[a] * xc % mod * (long long)(s % mod) % mod;
      }
      ans = (ans + acc) % mod;
    }
  }

  long long answer() const { return ans; }
};
