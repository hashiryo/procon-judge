#pragma once
#include <array>
#include <cstddef>
#include <cstdlib>
#include <vector>

#ifdef __linux__
#include <sys/mman.h>
#endif

// 重心分解。クエリは「p からの距離が [l, r) の頂点に x を足す」と「a_p を出す」。
//
// 参照解と同じ足し引きを使うが、木を回るのをやめて、列ごとにまとめてから流す。
// 列は重心 c の成分 (c からの距離が添字) と、c の子成分 (c からの距離が添字) の 2 種類で、
// 加算 (p, l, r, x) は p の重心祖先の列に [l - d, r - d) を、子成分の列に同じ区間を -x、
// 取得 (p) は両方の列の添字 d を読む。そこで全クエリを先に列へ振り分け (振り分けは
// 計測区間の外)、列ごとに時刻順へ流す。列の中では距離の差分に足すだけなので、
// 列の Fenwick 木が L1/L2 に載ったまま 1 本ずつ流せる。
//
// 列の数は 2N 未満、イベントの数は (クエリ数) x (重心木の深さ) x 2 程度。
// イベントは 12 byte で持つ。
//
// 計算量は構築 O(N log N)、流すのが O((N + Q log N) log N)。

namespace caof {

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

}  // namespace caof

struct Solver {
  // 頂点 1 つ、重心祖先 1 つぶんの記録。
  struct Rec {
    int cid;   // 重心の列の番号 (= 重心の番号)
    int ch;    // p を含む子成分の列の番号。p 自身が重心なら -1
    int dist;  // dist(p, 重心)。両方の列の添字
  };
  // 列に積むイベント。aux >= 0 なら [pos, aux) に x を足す。aux < 0 なら
  // 添字 pos を読んで、答えの -aux - 1 番に足す。
  struct Ev {
    int pos, aux, x;
  };

  int n, stride;
  std::vector<int> adj_off, adj;
  std::vector<int> rec_cnt;
  caof::HugeArray<Rec> recs;  // n * stride
  std::vector<int> seq_len, seq_off;
  caof::HugeArray<long long> fw;
  caof::HugeArray<Ev> ev;
  std::vector<int> ev_start;  // 列の数 + 1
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
    seq_len.assign(std::size_t(2) * n, 0);
    build();

    seq_off.assign(std::size_t(2) * n + 1, 0);
    for (std::size_t s = 0; s < std::size_t(2) * n; ++s) seq_off[s + 1] = seq_off[s] + seq_len[s] + 1;
    fw.init(seq_off[std::size_t(2) * n]);

    build_events();
  }

  // 重心分解。列は 0..n-1 を重心、n.. を子成分の番号にして、長さだけ先に決める。
  void build() {
    std::vector<char> removed(n, 0);
    std::vector<int> par(n, -1), sz(n, 0), par2(n, -1), distc(n, 0);
    std::vector<int> child(n, -1), child_seq(n, -1);
    std::vector<int> comp, comp2;
    std::vector<int> child_len(std::size_t(2) * n, 0);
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
        child_len[child_seq[v]] = 2;  // 距離 1 の頂点だけなので、枠は 2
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

      // 列の長さ。重心の列は距離 0..maxdc、子成分の列は c からの距離で数える。
      seq_len[c] = maxdc + 1;
      for (int e = adj_off[c]; e < adj_off[c + 1]; ++e) {
        const int v = adj[e];
        if (!removed[v]) seq_len[child_seq[v]] = child_len[child_seq[v]];
      }

      for (std::size_t i = 0; i < comp2.size(); ++i) {
        const int u = comp2[i];
        Rec &rc = recs[std::size_t(u) * stride + rec_cnt[u]++];
        rc.cid = c;
        rc.ch = (u == c) ? -1 : child_seq[child[u]];
        rc.dist = distc[u];
      }

      removed[c] = 1;
      for (int e = adj_off[c]; e < adj_off[c + 1]; ++e) {
        const int v = adj[e];
        if (!removed[v]) stk.push_back(v);
      }
    }
  }

  static int clamp_pos(long long v, int len) {
    if (v < 0) return 0;
    if (v > len) return len;
    return (int)v;
  }

  // 全クエリを列へ振り分ける。数えてから詰めるので、列ごとに連続な配列になる。
  void build_events() {
    const int nseq = (int)seq_off.size() - 1;
    int gets = 0;
    for (const auto &e : queries)
      if (e[0] != 0) ++gets;
    ans.assign(gets, 0);

    std::vector<int> cnt(nseq, 0);
    int ng = 0;
    for (const auto &e : queries) {
      const int p = (int)e[1];
      const Rec *rp = recs.data() + std::size_t(p) * stride;
      const int levels = rec_cnt[p];
      if (e[0] == 0) {
        const long long l = e[2], r = e[3];
        for (int k = 0; k < levels; ++k) {
          const int lo = clamp_pos(l - rp[k].dist, seq_len[rp[k].cid]);
          const int hi = clamp_pos(r - rp[k].dist, seq_len[rp[k].cid]);
          if (lo < hi) ++cnt[rp[k].cid];
          if (rp[k].ch >= 0) {
            const int lo2 = clamp_pos(l - rp[k].dist, seq_len[rp[k].ch]);
            const int hi2 = clamp_pos(r - rp[k].dist, seq_len[rp[k].ch]);
            if (lo2 < hi2) ++cnt[rp[k].ch];
          }
        }
      } else {
        ans[ng++] = a[p];
        for (int k = 0; k < levels; ++k) {
          ++cnt[rp[k].cid];
          if (rp[k].ch >= 0) ++cnt[rp[k].ch];
        }
      }
    }

    ev_start.assign(nseq + 1, 0);
    for (int s = 0; s < nseq; ++s) ev_start[s + 1] = ev_start[s] + cnt[s];
    ev.init((std::size_t)ev_start[nseq]);
    std::vector<int> cur(ev_start.begin(), ev_start.end() - 1);

    ng = 0;
    for (const auto &e : queries) {
      const int p = (int)e[1];
      const Rec *rp = recs.data() + std::size_t(p) * stride;
      const int levels = rec_cnt[p];
      if (e[0] == 0) {
        const long long l = e[2], r = e[3];
        const int x = (int)e[4];
        for (int k = 0; k < levels; ++k) {
          const int lo = clamp_pos(l - rp[k].dist, seq_len[rp[k].cid]);
          const int hi = clamp_pos(r - rp[k].dist, seq_len[rp[k].cid]);
          if (lo < hi) {
            Ev &w = ev[cur[rp[k].cid]++];
            w.pos = lo;
            w.aux = hi;
            w.x = x;
          }
          if (rp[k].ch >= 0) {
            const int lo2 = clamp_pos(l - rp[k].dist, seq_len[rp[k].ch]);
            const int hi2 = clamp_pos(r - rp[k].dist, seq_len[rp[k].ch]);
            if (lo2 < hi2) {
              Ev &w = ev[cur[rp[k].ch]++];
              w.pos = lo2;
              w.aux = hi2;
              w.x = -x;
            }
          }
        }
      } else {
        const int qid = ng++;
        for (int k = 0; k < levels; ++k) {
          Ev &w = ev[cur[rp[k].cid]++];
          w.pos = rp[k].dist;
          w.aux = -qid - 1;
          w.x = 0;
          if (rp[k].ch >= 0) {
            Ev &u = ev[cur[rp[k].ch]++];
            u.pos = rp[k].dist;
            u.aux = -qid - 1;
            u.x = 0;
          }
        }
      }
    }
  }

  void run() {
    const int nseq = (int)seq_off.size() - 1;
    for (int s = 0; s < nseq; ++s) {
      const int len = seq_len[s];
      long long *b = fw.data() + seq_off[s];
      const Ev *e = ev.data() + ev_start[s];
      const Ev *end = ev.data() + ev_start[s + 1];
      for (; e != end; ++e) {
        const int aux = e->aux;
        if (aux >= 0) {
          for (int i = e->pos + 1; i <= len; i += i & -i) b[i] += e->x;
          for (int i = aux + 1; i <= len; i += i & -i) b[i] -= e->x;
        } else {
          long long v = 0;
          for (int i = e->pos + 1; i > 0; i -= i & -i) v += b[i];
          ans[-aux - 1] += v;
        }
      }
    }
  }

  const std::vector<long long> &answers() const { return ans; }
};
