// abc351-g (Hash on Tree) の期待出力を作る参照実装。Library を include しない手書きの HLD と、
// 1 次関数の合成を持つセグメント木で書く (提出の static top tree とは別の考え方)。
// 葉だけ A'_v = A_v - 1 にして、f(v) = A'_v + prod_c f(c) (空の積は 1) を全頂点で同じ形にする。
// 頂点 v の 1 次関数 x -> L_v x + A'_v (L_v は軽い子の f の積) を重い道の上で上から順に合成し、
// x = 1 を入れると道の上端の f になる。更新は頂点の葉を書き換え、軽い辺を上へ伝える。
#include <cstdio>
#include <vector>

using namespace std;
using u32 = unsigned;
using u64 = unsigned long long;

static constexpr u32 MOD = 998244353;

static inline u32 mulm(u32 a, u32 b) { return u32(u64(a) * b % MOD); }
static u32 powm(u32 b, u64 e) {
  u32 r = 1;
  for (; e; e >>= 1, b = mulm(b, b))
    if (e & 1) r = mulm(r, b);
  return r;
}
struct Aff {
  u32 a, b;  // x -> a x + b
};
static inline Aff comp(const Aff &l, const Aff &r) { return Aff{mulm(l.a, r.a), u32((u64(l.a) * r.b + l.b) % MOD)}; }

int main() {
  int n, q;
  if (scanf("%d %d", &n, &q) != 2) return 1;
  vector<int> par(n, -1);
  for (int i = 1; i < n; ++i) {
    int p;
    if (scanf("%d", &p) != 1) return 1;
    par[i] = p - 1;
  }
  vector<u32> a(n);
  for (auto &x : a)
    if (scanf("%u", &x) != 1) return 1;

  // 子の CSR。p_i < i なので、子は添字の大きい側にいる。
  vector<int> cstart(n + 1, 0), ch(max(0, n - 1));
  for (int i = 1; i < n; ++i) ++cstart[par[i] + 1];
  for (int v = 0; v < n; ++v) cstart[v + 1] += cstart[v];
  {
    vector<int> fill(cstart.begin(), cstart.end() - 1);
    for (int i = 1; i < n; ++i) ch[fill[par[i]]++] = i;
  }
  vector<char> is_leaf(n, 0);
  for (int v = 0; v < n; ++v) is_leaf[v] = cstart[v] == cstart[v + 1];

  // 部分木の大きさと重い子。p_i < i なので、添字の大きい順に親へ足せばよい。
  vector<int> sz(n, 1), heavy(n, -1);
  for (int i = n - 1; i >= 1; --i) sz[par[i]] += sz[i];
  for (int i = n - 1; i >= 1; --i) {
    if (heavy[par[i]] < 0 || sz[i] > sz[heavy[par[i]]]) heavy[par[i]] = i;
  }

  // 道ごとに連続した位置を振る。head[v] は v の道の上端、pstart[head] と plen[head] は道の範囲。
  vector<int> pos(n), head(n), pstart(n, -1), plen(n, 0);
  int cur = 0;
  for (int v = 0; v < n; ++v) {
    if (par[v] >= 0 && heavy[par[v]] == v) continue;
    pstart[v] = cur;
    for (int u = v; u >= 0; u = heavy[u]) pos[u] = cur++, head[u] = v;
    plen[v] = cur - pstart[v];
  }

  // 軽い子の f の積。0 の数を数えて、0 でない積だけを持つ (0 で割らない)。
  vector<u32> lval(n, 1), ap(n);
  vector<int> lzero(n, 0), f(n, 0);
  vector<u32> fval(n, 0);
  for (int v = 0; v < n; ++v) ap[v] = is_leaf[v] ? (a[v] + MOD - 1) % MOD : a[v];
  // 軽い子の積と f を下から。子は添字が大きいので、大きい順に回れば子が先に決まる。
  for (int v = n - 1; v >= 0; --v) {
    u32 prod = 1;
    int zeros = 0;
    for (int j = cstart[v]; j < cstart[v + 1]; ++j) {
      const int c = ch[j];
      if (c == heavy[v]) continue;
      if (f[c] == 0)
        ++zeros;
      else
        prod = mulm(prod, u32(f[c]));
    }
    lval[v] = prod, lzero[v] = zeros;
    const u32 L = zeros ? 0 : prod;
    f[v] = u32(((u64)ap[v] + (heavy[v] >= 0 ? mulm(L, u32(f[heavy[v]])) : L)) % MOD);
  }

  // 位置のセグメント木 (1 次関数の合成)。範囲の外は単位元 (1, 0)。
  int size = 1;
  while (size < n) size <<= 1;
  vector<u32> sga(2 * size_t(size), 1), sgb(2 * size_t(size), 0);
  for (int v = 0; v < n; ++v) {
    const u32 L = lzero[v] ? 0 : lval[v];
    sga[size + pos[v]] = L, sgb[size + pos[v]] = ap[v];
  }
  for (int i = size - 1; i >= 1; --i) {
    const Aff c = comp(Aff{sga[2 * i], sgb[2 * i]}, Aff{sga[2 * i + 1], sgb[2 * i + 1]});
    sga[i] = c.a, sgb[i] = c.b;
  }
  auto set_leaf = [&](int p, u32 la, u32 lb) {
    int i = size + p;
    sga[i] = la, sgb[i] = lb;
    for (i >>= 1; i; i >>= 1) {
      const Aff c = comp(Aff{sga[2 * i], sgb[2 * i]}, Aff{sga[2 * i + 1], sgb[2 * i + 1]});
      sga[i] = c.a, sgb[i] = c.b;
    }
  };
  auto range_prod = [&](int l, int r) {
    Aff L{1, 0}, R{1, 0};
    for (l += size, r += size; l < r; l >>= 1, r >>= 1) {
      if (l & 1) L = comp(L, Aff{sga[l], sgb[l]}), ++l;
      if (r & 1) --r, R = comp(Aff{sga[r], sgb[r]}, R);
    }
    return comp(L, R);
  };
  auto path_value = [&](int h) {
    const Aff F = range_prod(pstart[h], pstart[h] + plen[h]);
    return u32(((u64)F.a + F.b) % MOD);
  };
  for (int v = 0; v < n; ++v)
    if (pstart[v] >= 0) fval[v] = path_value(v);

  vector<char> out;
  out.reserve(size_t(q) * 11);
  char buf[16];
  for (int i = 0; i < q; ++i) {
    int v;
    u32 x;
    if (scanf("%d %u", &v, &x) != 2) return 1;
    --v;
    ap[v] = is_leaf[v] ? (x + MOD - 1) % MOD : x;
    set_leaf(pos[v], lzero[v] ? 0 : lval[v], ap[v]);
    int h = head[v];
    for (;;) {
      const u32 nf = path_value(h), of = fval[h];
      fval[h] = nf;
      if (h == 0 || nf == of) break;
      const int p = par[h];
      if (of == 0)
        --lzero[p];
      else
        lval[p] = mulm(lval[p], powm(of, MOD - 2));
      if (nf == 0)
        ++lzero[p];
      else
        lval[p] = mulm(lval[p], nf);
      set_leaf(pos[p], lzero[p] ? 0 : lval[p], ap[p]);
      h = head[p];
    }
    u32 ans = fval[0];
    int len = 0;
    do buf[len++] = char('0' + ans % 10), ans /= 10;
    while (ans);
    while (len) out.push_back(buf[--len]);
    out.push_back('\n');
  }
  fwrite(out.data(), 1, out.size(), stdout);
  return 0;
}
