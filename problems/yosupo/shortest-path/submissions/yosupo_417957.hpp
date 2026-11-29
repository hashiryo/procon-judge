#pragma once
// Library Checker の shortest_path の提出 417957 (最速、0.023 s) の写し。
// 出どころ: https://judge.yosupo.jp/submission/417957
//   API に作者の名前は出てこない (user_name が空の提出)。
// 提出の頭の説明 (写したものの要約):
//   - 入力は判定機の stdin を mmap し、1 行 "a b c" を AVX2 の 1 回の shuffle と
//     multiply-add で読む。次数は u8 の配列で数え、256 回ごとに溢れを記録する。
//   - グラフは頂点ごとの塊 {dist, meta, arcs...} (各 u64) 1 本で持ち、弧は行き先の塊の
//     オフセットを指す。入次数 1 の鎖が多いグラフは、塊を鎖に沿って並べる。
//   - 探索は 2 進 radix heap と、入ってくる弧を全部緩和し終えた頂点の LIFO。
//     LIFO が尽きるまで heap への push を遅らせるので、DAG に近い部分は heap に触れない。
//   - 確定した頂点を順に log に残し、道は log から組み直す。
// 写したときに変えた所:
//   - 入出力 (mmap の解析と AVX2 の読み取り、3 桁ずつの整形) はハーネスに任せ、
//     グラフの構築と Dijkstra だけを写した。辺は a, b, c の配列で渡ってくるので、
//     次数の数え上げから始める。重みの u32 への直しは構築 (計測区間の外) で行う。
//   - prefetch は _mm_prefetch ではなく __builtin_prefetch にした (arm でも組めるように)。
//     BMI の組み込み関数 (_blsr_u64, _tzcnt_u64) は使っていない。
//   - MADV_HUGEPAGE / MADV_NOHUGEPAGE / MADV_POPULATE_WRITE は、定義がある環境
//     (Linux) のときだけ呼ぶ。透明巨大ページの確認も Linux のときだけ行う。
//   - 提出の `#pragma GCC optimize("Ofast,inline,unroll-loops")` はそのまま残した (下)。
#pragma GCC optimize("Ofast,inline,unroll-loops")
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#ifndef MADV_POPULATE_WRITE
#define MADV_POPULATE_WRITE 23
#endif

namespace sp_yosupo_417957 {

using u32 = uint32_t;
using u64 = uint64_t;

static constexpr u64 INF = 1ull << 62;
// 頂点の塊 = {dist, meta, arcs...}、すべて u64。meta のビット:
static constexpr u64 REM_MASK = (1ull << 20) - 1;  // 0..19  まだ緩和していない入ってくる弧
static constexpr u64 DONE = 1ull << 20;            // 20     確定
static constexpr u64 NOARC = 1ull << 21;           // 21     出ていく弧が無い
static constexpr int LAB_SHIFT = 22;               // 22..41 元の頂点番号
static constexpr int PRED_SHIFT = 42;              // 42..61 直前の頂点の確定の番号 (構築中は詰めた本数)
static constexpr u64 PRED_MASK = ((1ull << 20) - 1) << PRED_SHIFT;
// 弧 = to | w << 32。to は塊のオフセット (u64 単位)。bit 31 は塊の最後の弧の印。
static constexpr u64 LAST = 0x80000000u;
static constexpr u32 NONE = 0xffffffffu;

struct Arena {
  char* base;
  size_t used = 0;
  void* take(size_t bytes) {
    void* r = base + used;
    used += (bytes + 63) & ~size_t(63);
    return r;
  }
};

// 新しい記憶は触ったページごとにページフォールトが起きる。透明巨大ページが使えると
// 2 MB に 1 回で済む。使えないときは、全部を先に触っておくほうが 4 KB ずつ頁を起こすより安い。
inline bool thp_available() {
#if defined(__linux__)
  char buf[128];
  const int fd = open("/sys/kernel/mm/transparent_hugepage/enabled", O_RDONLY);
  if (fd < 0) return false;
  const ssize_t r = read(fd, buf, sizeof buf - 1);
  close(fd);
  if (r <= 0) return false;
  buf[r] = 0;
  return !strstr(buf, "[never]");
#else
  return false;
#endif
}

struct Radix {
  struct Item {
    u64 key;
    u32 v;
  };
  Item* b[65];
  u32 n[65];
  u64 last = 0, occupied = 0, mins[65];
  u32 minv[65];
  size_t count = 0;
  void init(Item* mem, size_t cap) {
    for (int i = 0; i < 65; i++) {
      b[i] = mem + i * cap;
      n[i] = 0;
      mins[i] = ~0ull;
    }
  }
  inline void put(u64 key, u32 v) {
    unsigned i = key == last ? 0 : 64 - __builtin_clzll(key ^ last);
    b[i][n[i]++] = {key, v};
    if (i) {
      occupied |= 1ull << (i - 1);
      if (key < mins[i]) mins[i] = key, minv[i] = v;
    }
  }
  // このあと何も押さなければ、次の pop() が返す頂点
  inline u32 peek() const {
    if (n[0]) return b[0][n[0] - 1].v;
    return occupied ? minv[__builtin_ctzll(occupied) + 1] : NONE;
  }
  inline void push(u64 key, u32 v) {
    put(key, v);
    ++count;
  }
  inline Item pop() {
    if (!n[0]) {
      unsigned i = __builtin_ctzll(occupied) + 1;
      last = mins[i];
      mins[i] = ~0ull;
      occupied &= occupied - 1;
      const Item* src = b[i];
      for (u32 k = 0, e = n[i]; k < e; k++) put(src[k].key, src[k].v);
      n[i] = 0;
    }
    --count;
    return b[0][--n[0]];
  }
};

struct Edge {
  u32 a, b, w;
};

struct Solution {
  bool found = false;
  u64 dist = 0;
  std::vector<int> path;
};

// n, s, t、辺は a, b, w (w は u32 に直した重み)。結果を out に書く。
inline void dijkstra_blocks(int n_in, int s, int t, const std::vector<int>& a,
                            const std::vector<int>& b, const std::vector<u32>& w,
                            Solution& out) {
  const u32 n = u32(n_in), m = (u32)a.size();
  // 下で使うものを全部 1 つの領域から取る。
  const size_t need = 12 * size_t(m) + 6 * (size_t(n) + 1) +
                      4 * (size_t(m) / 128 + 2) + 8 * (2 * size_t(n) + m) +
                      8 * (size_t(n) / 64 + 1) + 8 * size_t(n) + (64u << 10) + 4096;
  const size_t cap = (need + (2u << 20) - 1) & ~size_t((2u << 20) - 1);
  char* r = (char*)mmap(nullptr, cap + (2u << 20), PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
  Arena arena;
  arena.base = (char*)(((uintptr_t)r + (2u << 20) - 1) & ~uintptr_t((2u << 20) - 1));
#ifdef MADV_HUGEPAGE
  madvise(arena.base, cap, MADV_HUGEPAGE);
#endif
  Edge* E = (Edge*)arena.take(sizeof(Edge) * m);
  u32* P = (u32*)arena.take(4 * (size_t(n) + 1));  // 頂点ごとの塊のオフセット。あとで LIFO と道に使う
  // 次数は u8 で数える (両方 L2 に収まる)。256 回ごとの溢れだけ記録する。
  uint8_t* od8 = (uint8_t*)arena.take(n + 1);
  uint8_t* id8 = (uint8_t*)arena.take(n + 1);
  u32* ovf = (u32*)arena.take(4 * (size_t(m) / 128 + 2));  // 頂点 | (1u << 31) は入次数
  u64* B = (u64*)arena.take(8 * (2 * size_t(n) + m));      // 頂点の塊
#if defined(__linux__)
  if (!thp_available()) madvise(arena.base, arena.used, MADV_POPULATE_WRITE);
#endif
  u32 novf = 0;
  for (u32 k = 0; k < m; ++k) {
    E[k] = {u32(a[k]), u32(b[k]), w[k]};
    if (__builtin_expect(++od8[a[k]] == 0, 0)) ovf[novf++] = u32(a[k]);
    if (__builtin_expect(++id8[b[k]] == 0, 0)) ovf[novf++] = u32(b[k]) | 0x80000000u;
  }

  // 溢れた出次数は P (まだ 0) に足す。入次数の分はあとで塊の頭に足す。
  for (u32 k = 0; k < novf; k++)
    if (!(ovf[k] >> 31)) P[ovf[k]] += 256;
  u32 acc = 0;
#define SP_PLACE(v)                                                       \
  {                                                                       \
    const u32 od = od8[v] + P[v];                                         \
    P[v] = acc;                                                           \
    B[acc] = INF;                                                         \
    B[acc + 1] = id8[v] | (u64(v) << LAB_SHIFT) | (od ? 0 : NOARC);       \
    if (od) B[acc + 1 + od] = LAST;                                       \
    acc += 2 + od;                                                        \
  }
  // 並べ方。既定は頂点の番号順。入次数 1 の鎖の頂点が多ければ、鎖に沿って並べる。
  // (次数は u8 の概算でよい。これは置き場所を決めるだけ。)
  u32* ord = nullptr;
  if (n >= 4096 && m >= 4096) {
    // 辺を間引いて見て、鎖の辺 (a の出る弧が 1 本だけ、b の入る弧が 1 本だけ) の割合を出す。
    u32 hits = 0, samples = 0;
    for (u32 k = 0; k < m; k += 61, ++samples) hits += (od8[E[k].a] == 1) & (id8[E[k].b] == 1);
    if (4 * u64(hits) * m >= 3 * u64(samples) * n) {
      // 入次数 1 の頂点 b を直前の a につなぐ (a は最後のその b を保つ)。
      // 作業場所は B の (まだ触っていない、0 の) 領域の頭と末尾に取る。
      u32* nx = (u32*)B;  // 次の頂点 + 1、0 は無し
      u64* lk = (u64*)(((uintptr_t)(nx + n + 1) + 63) & ~uintptr_t(63));  // つないだ頂点のビットマップ
      u32 linked = 0;
      for (u32 k = 0; k < m; k++) {
        if (k + 16 < m) {
          __builtin_prefetch(&id8[E[k + 16].b], 0, 3);
          __builtin_prefetch(&nx[E[k + 16].a], 0, 3);
        }
        const u32 a0 = E[k].a, b0 = E[k].b;
        if (id8[b0] == 1 && !((lk[b0 >> 6] >> (b0 & 63)) & 1)) {
          const u32 old = nx[a0];
          if (old) lk[(old - 1) >> 6] &= ~(1ull << ((old - 1) & 63));
          else ++linked;
          nx[a0] = b0 + 1;
          lk[b0 >> 6] |= 1ull << (b0 & 63);
        }
      }
      if (4 * size_t(linked) >= 3 * size_t(n)) {
        // 鎖を G 本の歩き手を交ぜてたどる (独立な読み込みが重なる)。先頭と、番号が 64 で
        // 割り切れる頂点が区切りの頭。区切りは次の頭の手前か鎖の終わりで終わる。
        ord = (u32*)(B + 2 * size_t(n) + m) - n;
        constexpr u32 G = 16, CH = 64, SAMPLE = 63;
        u32 wu[G], wl[G], wb[G][CH];
        u32 h = 0, k = 0, active = 0;
        auto next_start = [&]() -> u32 {
          while (h < n) {
            const u32 x = h++;
            if (!((lk[x >> 6] >> (x & 63)) & 1) || !(x & SAMPLE)) return x;
          }
          return NONE;
        };
        for (u32 g = 0; g < G; g++) {
          wu[g] = next_start();
          wl[g] = 0;
          active += wu[g] != NONE;
        }
        while (active) {
          for (u32 g = 0; g < G; g++) {
            const u32 u = wu[g];
            if (u == NONE) continue;
            wb[g][wl[g]++] = u;
            const u32 x = nx[u];
            const bool stop = !x || !((x - 1) & SAMPLE);
            if (stop || wl[g] == CH) {
              memcpy(ord + k, wb[g], 4 * wl[g]);
              k += wl[g];
              wl[g] = 0;
            }
            if (stop) {
              wu[g] = next_start();
              active -= wu[g] == NONE;
            } else {
              wu[g] = x - 1;
            }
          }
        }
        if (k < n) {  // 区切りの頭が無い閉路: 1 頂点ずつ置く (まれ)
          u64* pl = (u64*)arena.take(8 * (size_t(n) / 64 + 1));
          for (u32 j = 0; j < k; j++) pl[ord[j] >> 6] |= 1ull << (ord[j] & 63);
          for (u32 v = 0; v < n; v++) {
            for (u32 u = v; !((pl[u >> 6] >> (u & 63)) & 1);) {
              pl[u >> 6] |= 1ull << (u & 63);
              ord[k++] = u;
              const u32 x = nx[u];
              if (!x) break;
              u = x - 1;
            }
          }
        }
      }
    }
  }
  if (ord) {
    for (u32 j = 0; j < n; j++) {
      if (j + 16 < n) {
        const u32 v0 = ord[j + 16];
        __builtin_prefetch(&P[v0], 0, 3);
        __builtin_prefetch(&od8[v0], 0, 3);
        __builtin_prefetch(&id8[v0], 0, 3);
      }
      const u32 v = ord[j];
      const u32 a0 = acc;
      SP_PLACE(v);
      // B はここまで作業場所だったが、弧は自分の場所に OR で入れる。LAST の場所だけ残して 0 に戻す
      for (u32 x = a0 + 2; x + 1 < acc; x++) B[x] = 0;
    }
  } else {
    for (u32 v = 0; v < n; v++) SP_PLACE(v);
  }
  for (u32 k = 0; k < novf; k++)  // 入次数の繰り上がり
    if (ovf[k] >> 31) B[P[ovf[k] & 0x7fffffffu] + 1] += 256;
  // 弧を入れる。塊の頭の (まだ使っていない) pred の欄に、今まで詰めた本数を置く。最後には
  // そこに出す弧の本数が残るが害は無い (pred は改善のたびに書き直され、s のものは読まない)。
  {
    constexpr u32 D1 = 32, D2 = 16;  // prefetch の距離: まず頂点の塊のオフセット、次に出る側の塊
    constexpr u64 FILL1 = 1ull << PRED_SHIFT;
    const u32 mm = m > D1 ? m - D1 : 0;
    u32 k = 0;
    for (; k < mm; k++) {
      __builtin_prefetch(&P[E[k + D1].a], 0, 3);
      __builtin_prefetch(&P[E[k + D1].b], 0, 3);
      __builtin_prefetch(B + P[E[k + D2].a], 1, 3);
      const Edge e = E[k];
      const u32 pa = P[e.a];
      const u64 ma = B[pa + 1];
      B[pa + 2 + u32(ma >> PRED_SHIFT)] |= P[e.b] | (u64(e.w) << 32);
      B[pa + 1] = ma + FILL1;
    }
    for (; k < m; k++) {
      const Edge e = E[k];
      const u32 pa = P[e.a];
      const u64 ma = B[pa + 1];
      B[pa + 2 + u32(ma >> PRED_SHIFT)] |= P[e.b] | (u64(e.w) << 32);
      B[pa + 1] = ma + FILL1;
    }
  }

  // ---- Dijkstra と、入ってくる弧を全部緩和し終えた頂点の LIFO ----
  const u32 ps = P[u32(s)], pt = P[u32(t)];
  u32* stk = P;  // もう死んでいる
  u64* log = 12 * size_t(m) >= 8 * size_t(n) ? (u64*)E : (u64*)arena.take(8 * size_t(n));
  Radix q;
  Radix::Item* defer;  // 改善したがまだ確定しない頂点。LIFO が尽きたときだけ heap へ行く
  {
    size_t qcap = size_t(m) + 1;
    size_t bytes = 66 * qcap * sizeof(Radix::Item) + 4096;
    char* qr = (char*)mmap(nullptr, bytes, PROT_READ | PROT_WRITE,
                          MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
#ifdef MADV_NOHUGEPAGE
    madvise(qr, bytes, MADV_NOHUGEPAGE);  // 65 本の桶は疎にしか使わないので 2 MB 頁は無駄
#endif
    q.init((Radix::Item*)qr, qcap);
    defer = (Radix::Item*)qr + 65 * qcap;
  }
  u32 top = 0, cnt = 0, ndef = 0;
  B[ps] = 0;
  u32 v = ps;
  bool found = false;
  for (;;) {
    u64* h = B + v;
    const u64 meta = h[1] | DONE;
    h[1] = meta;
    const u32 idx = cnt++;
    log[idx] = meta;
    if (v == pt) {
      found = true;
      break;
    }
    u32 nxt = NONE;
    if (!(meta & NOARC)) {
      const u64 d = h[0];
      const u64 pid = u64(idx) << PRED_SHIFT;
      for (const u64* arc = h + 2;; ++arc) {
        const u64 x = *arc;
        const u32 to = u32(x) & 0x7fffffffu;
        u64* g = B + to;
        const u64 nd = d + (x >> 32);
        u64 gm = g[1] - 1;
        const bool better = nd < g[0];
        if (!(gm & (NOARC | DONE)))  // g はまもなく確定しそう: 最初の弧の行き先を温める
          __builtin_prefetch(B + (u32(g[2]) & 0x7fffffffu), 0, 3);
        if (better) {
          g[0] = nd;
          gm = (gm & ~PRED_MASK) | pid;
        }
        g[1] = gm;
        if (!(gm & (REM_MASK | DONE))) {
          if (nxt != NONE) stk[top++] = nxt;
          nxt = to;
        } else if (better) {
          defer[ndef++] = {nd, to};
        }
        if (x & LAST) break;
      }
    }
    if (nxt != NONE) {
      v = nxt;
      continue;
    }
    if (top) {
      v = stk[--top];
      continue;
    }
    for (u32 k = 0; k < ndef; k++) {
      const Radix::Item e = defer[k];
      if (e.key == B[e.v] && !(B[e.v + 1] & DONE)) q.push(e.key, e.v);
    }
    ndef = 0;
    for (;;) {
      if (!q.count) goto done;
      auto it = q.pop();
      if (it.key == B[it.v] && !(B[it.v + 1] & DONE)) {
        v = it.v;
        break;
      }
    }
    if (const u32 pv = q.peek(); pv != NONE) __builtin_prefetch(B + pv, 0, 3);
  }
done:
  out.found = found;
  if (!found) return;
  out.dist = B[pt];
  // ---- 道: 確定の log から組み直す (t から s へ並ぶ) ----
  u32* path = P;  // LIFO はもう死んでいる
  u32 len = 0;
  {
    u32 k = cnt - 1;
    path[len++] = u32(log[k] >> LAB_SHIFT) & 0xfffffu;
    while (k) {
      k = u32(log[k] >> PRED_SHIFT) & 0xfffffu;
      path[len++] = u32(log[k] >> LAB_SHIFT) & 0xfffffu;
    }
  }
  out.path.resize(len);
  for (u32 i = 0; i < len; ++i) out.path[i] = int(path[len - 1 - i]);
#undef SP_PLACE
}

}  // namespace sp_yosupo_417957

struct Solver {
  int n, s, t;
  std::vector<int> a, b;
  std::vector<u32> w;
  sp_yosupo_417957::Solution sol;

  Solver(int n, int s, int t, std::vector<int> a, std::vector<int> b, std::vector<long long> c)
      : n(n), s(s), t(t), a(std::move(a)), b(std::move(b)), w(c.size()) {
    for (size_t k = 0; k < w.size(); ++k) w[k] = u32(c[k]);
  }

  void run() { sp_yosupo_417957::dijkstra_blocks(n, s, t, a, b, w, sol); }

  bool ok() const { return sol.found; }
  long long weight() const { return (long long)sol.dist; }
  const std::vector<int>& path() const { return sol.path; }
};
