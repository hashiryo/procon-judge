#pragma once
#include <array>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#ifdef __linux__
#include <sys/mman.h>
#endif

// 重心分解。クエリは「p からの距離が [l, r) の頂点に x を足す」と「a_p を出す」。
//
// 参照解と同じ算法で、記録の置き方だけを変える。重心 c ごとに、c の成分を距離で
// 束ねた差分の Fenwick 木 (区間加算と 1 点取得) と、p を含む子成分を c から見た距離で
// 束ねた同じものを持つ。加算は p の重心祖先を回り、全体の列に [l - d, r - d) を +x、
// 子成分の列に同じ区間を -x する。取得は p の重心祖先を回り、両方の列の添字 dist(p, c)
// を足す (子成分の列には -x が入っているので足すだけでよい)。
//
// 参照解は記録に列の番号だけを持ち、長さと先頭を 2 つの配列から引き直す。こちらは
// 1 段ぶんの (Fenwick の先頭, 長さ, 距離) を記録に直接詰めるので、段ごとの従属した
// 読み込みが 4 回から 1 回になる。記録と Fenwick 木は 2 MB 境界に取って huge page を頼む。
//
// 計算量は構築 O(N log N)、加算と取得が O(log^2 N)。

namespace capk {

constexpr std::size_t kHuge = std::size_t(1) << 21;

// 2 MB 境界に取り、huge page を頼んで、触る前に用意させる。解放は std::free。
inline void *alloc_huge(std::size_t bytes) {
  const std::size_t size = (bytes + kHuge - 1) / kHuge * kHuge;
  void *p = std::aligned_alloc(kHuge, size);
  if (p == nullptr) return nullptr;
#ifdef __linux__
  madvise(p, size, MADV_HUGEPAGE);
  madvise(p, size, 23);  // MADV_POPULATE_WRITE
#endif
  return p;
}

template <class T>
class HugeArray {
 public:
  HugeArray() = default;
  ~HugeArray() { std::free(p_); }
  HugeArray(const HugeArray &) = delete;
  HugeArray &operator=(const HugeArray &) = delete;
  void init(std::size_t n) {
    n_ = n;
    if (n != 0) p_ = static_cast<T *>(alloc_huge(n * sizeof(T)));
  }
  T *data() { return p_; }
  const T *data() const { return p_; }
  std::size_t size() const { return n_; }
  T &operator[](std::size_t i) { return p_[i]; }
  const T &operator[](std::size_t i) const { return p_[i]; }

 private:
  T *p_ = nullptr;
  std::size_t n_ = 0;
};

}  // namespace capk

struct Solver {
  // 頂点 1 つ、重心祖先 1 つぶんの記録。重心の列と子成分の列を直接持つ。
  struct Rec {
    int fbase, flen;  // 重心の列 (距離を添字にする差分の Fenwick 木)
    int gbase, glen;  // p を含む子成分の列。p 自身が重心なら glen = 0
    int dist;         // dist(p, 重心)。両方の列の添字になる
  };

  int n, stride;
  std::vector<int> adj_off, adj;
  std::vector<int> rec_cnt;
  capk::HugeArray<Rec> recs;  // n * stride
  capk::HugeArray<long long> fw;
  std::vector<long long> a;
  const std::vector<std::array<long long, 5>> &queries;
  std::vector<long long> ans;

  Solver(int n_, const std::vector<long long> &a_,
         const std::vector<std::pair<int, int>> &edges,
         const std::vector<std::array<long long, 5>> &qs)
      : n(n_), a(a_), queries(qs) {
    // 重心分解の深さは log2(n) + 1 以下なので、その分の枠を頂点ごとに取る。
    stride = 1;
    while ((1 << stride) < n) ++stride;
    ++stride;

    adj_off.assign(n + 1, 0);
    for (const auto &e : edges) ++adj_off[e.first + 1], ++adj_off[e.second + 1];
    for (int i = 0; i < n; ++i) adj_off[i + 1] += adj_off[i];
    adj.resize(std::size_t(2) * edges.size());
    {
      std::vector<int> pos(adj_off.begin(), adj_off.end() - 1);
      for (const auto &e : edges) {
        adj[pos[e.first]++] = e.second;
        adj[pos[e.second]++] = e.first;
      }
    }

    rec_cnt.assign(n, 0);
    recs.init(std::size_t(n) * stride);

    std::vector<long long> tmp;
    tmp.reserve(std::size_t(n) * 40);
    build(tmp);
    fw.init(tmp.size());
    if (!tmp.empty()) std::memcpy(fw.data(), tmp.data(), tmp.size() * sizeof(long long));
    std::vector<long long>().swap(tmp);

    int gets = 0;
    for (const auto &e : queries)
      if (e[0] != 0) ++gets;
    ans.reserve(gets);
  }

  // 重心分解。列は 0..n-1 を重心、n.. を子成分の番号にして、長さだけ先に決める。
  void build(std::vector<long long> &tmp) {
    std::vector<char> removed(n, 0);
    std::vector<int> par(n, -1), sz(n, 0), dist(n, 0), par2(n, -1), distc(n, 0);
    std::vector<int> child(n, -1), child_seq(n, -1);
    std::vector<int> comp, comp2;
    std::vector<int> child_base(std::size_t(2) * n), child_len(std::size_t(2) * n);
    int nseq = n;

    std::vector<int> stk;
    stk.push_back(0);
    while (!stk.empty()) {
      const int r = stk.back();
      stk.pop_back();

      // 成分を集める。ついでに r を根とする親子関係も入れる。
      comp.clear();
      comp.push_back(r);
      par[r] = -1;
      for (std::size_t i = 0; i < comp.size(); ++i) {
        const int u = comp[i];
        for (int e = adj_off[u]; e < adj_off[u + 1]; ++e) {
          const int v = adj[e];
          if (removed[v] || v == par[u]) continue;
          par[v] = u;
          comp.push_back(v);
        }
      }
      const int total = (int)comp.size();

      // 部分木の大きさ。comp は親が先に並ぶので、逆順で足せる。
      for (int i = total - 1; i >= 0; --i) {
        const int u = comp[i];
        int s = 1;
        for (int e = adj_off[u]; e < adj_off[u + 1]; ++e) {
          const int v = adj[e];
          if (!removed[v] && par[v] == u) s += sz[v];
        }
        sz[u] = s;
      }

      // 重心。どの隣を切っても残りが半分以下になる頂点。
      int c = r;
      for (int i = 0; i < total; ++i) {
        const int u = comp[i];
        int mx = total - sz[u];
        for (int e = adj_off[u]; e < adj_off[u + 1]; ++e) {
          const int v = adj[e];
          if (!removed[v] && par[v] == u && sz[v] > mx) mx = sz[v];
        }
        if (mx * 2 <= total) {
          c = u;
          break;
        }
      }

      // c からの BFS。距離と、どの子成分に入るかを振る。
      comp2.clear();
      comp2.push_back(c);
      par2[c] = -1;
      distc[c] = 0;
      child[c] = -1;
      for (int e = adj_off[c]; e < adj_off[c + 1]; ++e) {
        const int v = adj[e];
        if (removed[v]) continue;
        child_seq[v] = nseq++;
        child_len[child_seq[v]] = 1;
        child_base[child_seq[v]] = 0;
      }
      int maxdc = 0;
      for (std::size_t i = 0; i < comp2.size(); ++i) {
        const int u = comp2[i];
        for (int e = adj_off[u]; e < adj_off[u + 1]; ++e) {
          const int v = adj[e];
          if (removed[v] || v == par2[u]) continue;
          par2[v] = u;
          distc[v] = distc[u] + 1;
          child[v] = (u == c) ? v : child[u];
          if (distc[v] > maxdc) maxdc = distc[v];
          const int s = child_seq[child[v]];
          if (distc[v] + 1 > child_len[s]) child_len[s] = distc[v] + 1;
          comp2.push_back(v);
        }
      }

      // 重心の列の枠。距離 0..maxdc に 1 起点で対応する。
      const int fbase = (int)tmp.size(), flen = maxdc + 1;
      tmp.resize(tmp.size() + flen + 1);
      // 子成分の列の枠。
      for (int e = adj_off[c]; e < adj_off[c + 1]; ++e) {
        const int v = adj[e];
        if (removed[v]) continue;
        const int s = child_seq[v];
        child_base[s] = (int)tmp.size();
        tmp.resize(tmp.size() + child_len[s] + 1);
      }

      for (std::size_t i = 0; i < comp2.size(); ++i) {
        const int u = comp2[i];
        Rec &rc = recs[std::size_t(u) * stride + rec_cnt[u]++];
        rc.fbase = fbase;
        rc.flen = flen;
        if (u == c) {
          rc.gbase = 0;
          rc.glen = 0;
        } else {
          const int s = child_seq[child[u]];
          rc.gbase = child_base[s];
          rc.glen = child_len[s];
        }
        rc.dist = distc[u];
      }

      removed[c] = 1;
      for (int e = adj_off[c]; e < adj_off[c + 1]; ++e) {
        const int v = adj[e];
        if (!removed[v]) stk.push_back(v);
      }
    }
  }

  // 列の位置 pos (0 起点) に x を足す。pos が列の長さ以上なら何もしない。
  static void bit_add(long long *b, int len, int pos, long long x) {
    for (int i = pos + 1; i <= len; i += i & -i) b[i] += x;
  }
  // 列の [0, pos] の和。
  static long long bit_sum(const long long *b, int pos) {
    long long s = 0;
    for (int i = pos + 1; i > 0; i -= i & -i) s += b[i];
    return s;
  }

  void run() {
    long long *d = fw.data();
    for (const auto &e : queries) {
      const int p = (int)e[1];
      const Rec *rp = recs.data() + std::size_t(p) * stride;
      const int cnt = rec_cnt[p];
      if (e[0] == 0) {
        const long long l = e[2], r = e[3], x = e[4];
        for (int k = 0; k < cnt; ++k) {
          const Rec &q = rp[k];
          long long lo = l - q.dist, hi = r - q.dist;
          if (lo < 0) lo = 0;
          if (hi > q.flen) hi = q.flen;
          if (lo >= hi) continue;
          bit_add(d + q.fbase, q.flen, (int)lo, x);
          bit_add(d + q.fbase, q.flen, (int)hi, -x);
          if (q.glen != 0) {
            bit_add(d + q.gbase, q.glen, (int)lo, -x);
            bit_add(d + q.gbase, q.glen, (int)hi, x);
          }
        }
      } else {
        long long v = a[p];
        for (int k = 0; k < cnt; ++k) {
          const Rec &q = rp[k];
          v += bit_sum(d + q.fbase, q.dist);
          if (q.glen != 0) v += bit_sum(d + q.gbase, q.dist);
        }
        ans.push_back(v);
      }
    }
  }

  const std::vector<long long> &answers() const { return ans; }
};
