#pragma once
// 2 次元の点の集合に対する可換モノイドの範囲積の、書き方の比べ。
// x の順位 (値の種類の中での順位) の bit を上から見て、点を振り分ける (wavelet matrix と同じ並べ方)。段 s の節は順位の
// 2^s 個ずつの区間で、段の配列の中で連続し、その中は y の順に並ぶ。左右への振り分けは bit の列と popcount で数える。
// 段の配列 1 本の上に木を 1 つ置けば、どの節の中の範囲も、その木の範囲積で引ける。
// 節の点が 16 個以下になる段で止め、そこから下は点を直接見る。x と y は、値の種類の少ない方を振り分けに使う。
//   G   : 段の木で 2^G 個ずつまとめる
//   FIX : 端の組を、範囲の外を単位元に替えて 2^G 個ずつ決まった回数で回す
#include <algorithm>
#include <bit>
#include <type_traits>
#include <utility>
#include <vector>
#include "neo/base/core/util/argsort.hpp"
#include "neo/base/core/util/compress.hpp"
namespace seg2d {
template <class M, class X, int G, bool FIX> class Blocks {
 using T = typename M::T;
 using u64 = unsigned long long;
 static constexpr int B = 1 << G;
 struct Word {
  u64 b;       // 左へ行く点の印
  unsigned c;  // この語より前の、左へ行く点の数
 };
 bool sw = false;                                   // x と y を入れ替えて持つか
 int n = 0, top = 0, low = 0, stride = 0, width = 0;  // 一番上の段と一番下の段、段ごとの Word と値の数
 int hs[33] = {}, hi[33] = {}, mid[33] = {};        // 高さ h の列の始まり、段の木の高さ、段で左へ行く点の数
 std::vector<X> xs, ys;                             // x の値の種類と、y の順の y
 std::vector<int> at;                               // 点の番号から、y の順の位置
 std::vector<Word> w;
 std::vector<unsigned char> lo;  // 一番下の段の点の、順位の下 low bit
 std::vector<T> val;
 const Word* row(int s) const { return w.data() + std::size_t(top - s) * stride; }
 T* tree(int s) { return val.data() + std::size_t(top - s) * width; }
 const T* tree(int s) const { return val.data() + std::size_t(top - s) * width; }
 [[gnu::always_inline]] static int rank(const Word* r, int i) { return int(r[i >> 6].c) + __builtin_popcountll(r[i >> 6].b & ((u64(1) << (i & 63)) - 1)); }
 // a を順位に直し、値の種類を返す。
 static std::vector<X> ranks(const std::vector<X>& a, std::vector<int>& r) {
  std::vector<X> t = a, u = compress(t);
  r.assign(t.begin(), t.end());
  return u;
 }
 [[gnu::always_inline]] static T part(const T* u, int l, int r) {
  if constexpr (FIX) {
   T x = M::ti();
   for (int j = 0; j < B; ++j) x = M::op(x, (j >= l) & (j < r) ? u[j] : M::ti());
   return x;
  } else {
   T x = u[l];
   while (++l < r) x = M::op(x, u[l]);
   return x;
  }
 }
 static T group(const T* u) {
  T x = u[0];
  for (int j = 1; j < B; ++j) x = M::op(x, u[j]);
  return x;
 }
 void fold(int s, int l, int r, T& acc) const {
  const T* const t = tree(s);
  if constexpr (G == 1) {
   for (int h = 0; l < r; ++h, l >>= 1, r >>= 1) {
    const T* u = t + hs[h];
    if (l & 1) acc = M::op(acc, u[l++]);
    if (r & 1) acc = M::op(acc, u[--r]);
   }
  } else {
   for (int h = 0; l < r; ++h) {
    const T* u = t + hs[h];
    const int lg = l >> G, rg = (r - 1) >> G;
    if (lg == rg) return void(acc = M::op(acc, part(u + (lg << G), l & (B - 1), ((r - 1) & (B - 1)) + 1)));
    if (h == hi[s]) {
     for (; l < r; ++l) acc = M::op(acc, u[l]);
     return;
    }
    acc = M::op(acc, part(u + (lg << G), l & (B - 1), B)), acc = M::op(acc, part(u + (rg << G), 0, ((r - 1) & (B - 1)) + 1));
    l = lg + 1, r = rg;
   }
  }
 }
 // 一番下の段の節 (順位 a から) の [c, e) のうち、順位が [l, r) のもの。
 void scan(int a, int c, int e, int l, int r, T& acc) const {
  const T* t = tree(low);
  for (l -= a, r -= a; c < e; ++c)
   if (l <= lo[c] && lo[c] < r) acc = M::op(acc, t[c]);
 }

public:
 Blocks() {}
 Blocks(const std::vector<X>& x, const std::vector<X>& y, const std::vector<T>& v) : n(x.size()), ys(n), at(n), lo(n) {
  if (!n) return;
  std::vector<int> cur, nxt(n), yr;
  xs = ranks(x, cur);
  if (std::vector<X> u = ranks(y, yr); u.size() < xs.size()) sw = true, xs.swap(u), cur.swap(yr);
  const std::vector<int> yo = argsort(yr);
  const std::vector<X>& yy = sw ? x : y;
  for (int j = 0; j < n; ++j) ys[j] = yy[yo[j]], at[yo[j]] = j, nxt[j] = cur[yo[j]];
  cur.swap(nxt);
  const int U = xs.size();
  top = std::bit_width(unsigned(U - 1));
  // cnt[i] は順位が i 未満の点の数。段 s の節の点の数の最大から、下の段の止め所と、段の木の高さを決める。
  std::vector<int> cnt(U + 1);
  for (int c : cur) ++cnt[c + 1];
  for (int i = 0; i < U; ++i) cnt[i + 1] += cnt[i];
  auto most = [&](int s) {
   int m = 0;
   for (int i = 0; i < U; i += 1 << s) m = std::max(m, cnt[std::min(U, i + (1 << s))] - cnt[i]);
   return m;
  };
  while (low < top && low < 4 && most(low + 1) <= 16) ++low;
  for (int s = low; s <= top; ++s)
   for (int m = most(s) >> G; m; m >>= G) ++hi[s];
  stride = (n >> 6) + 1, w.assign(std::size_t(top - low) * stride, Word{0, 0});
  for (int h = 0, m = n; h <= hi[top]; ++h, m = (m + B - 1) >> G) hs[h] = width, width += (m + B - 1) >> G << G;
  val.assign(std::size_t(top - low + 1) * width, M::ti());
  for (int j = 0; j < n; ++j) tree(top)[j] = v[yo[j]];
  for (int s = top;; --s) {
   T* const t = tree(s);
   for (int h = 1, m = n; h <= hi[s]; ++h) {
    m = (m + B - 1) >> G;
    for (int j = 0; j < m; ++j) t[hs[h] + j] = group(t + hs[h - 1] + (j << G));
   }
   if (s == low) break;
   Word* const r = w.data() + std::size_t(top - s) * stride;
   for (int j = 0; j < n; ++j) r[j >> 6].b |= u64(~cur[j] >> (s - 1) & 1) << (j & 63);
   unsigned c = 0;
   for (int i = 0; i < stride; ++i) r[i].c = c, c += __builtin_popcountll(r[i].b);
   T* const u = tree(s - 1);
   for (int j = 0, l = 0, g = mid[s] = c; j < n; ++j)
    if (cur[j] >> (s - 1) & 1) nxt[g] = cur[j], u[g++] = t[j];
    else nxt[l] = cur[j], u[l++] = t[j];
   cur.swap(nxt);
  }
  for (int j = 0; j < n; ++j) lo[j] = cur[j] & ((1 << low) - 1);
 }
 int size() const { return n; }
 T get(int i) const { return tree(top)[at[i]]; }
 void set(int i, T v) {
  int p[33];
  for (int s = top, j = at[i];; --s) {
   p[s] = j;
   if (s == low) break;
   const Word* r = row(s);
   const int l = rank(r, j);
   j = r[j >> 6].b >> (j & 63) & 1 ? l : mid[s] + j - l;
  }
  for (int s = top; s >= low; --s) {
   T* d = tree(s);
   int k = p[s];
   d[k] = v;
   for (int h = 1; h <= hi[s]; ++h) k >>= G, d[hs[h] + k] = group(d + hs[h - 1] + (k << G));
  }
 }
 void mul(int i, T v) { set(i, M::op(get(i), v)); }
 // [l, r) x [d, u) の積
 T prod(X l, X d, X r, X u) const {
  T acc = M::ti();
  if (!(l < r) || !(d < u) || !n) return acc;
  if (sw) std::swap(l, d), std::swap(r, u);
  const int L = std::lower_bound(xs.begin(), xs.end(), l) - xs.begin(), R = std::lower_bound(xs.begin(), xs.end(), r) - xs.begin(), U = xs.size();
  int c = std::lower_bound(ys.begin(), ys.end(), d) - ys.begin(), e = std::lower_bound(ys.begin(), ys.end(), u) - ys.begin();
  // [L, R) が半分に分かれる節まで下りる。今の節は、順位が [a, a + 2^s) で、段の配列の [c, e) を見る。
  for (int s = top, a = 0; L < R && c < e; --s) {
   if (L <= a && std::min(U, a + (1 << s)) <= R) return fold(s, c, e, acc), acc;
   if (s == low) return scan(a, c, e, L, R, acc), acc;
   const int m = a + (1 << (s - 1)), lc = rank(row(s), c), le = rank(row(s), e), z = mid[s];
   if (R <= m) c = lc, e = le;
   else if (m <= L) a = m, c += z - lc, e += z - le;
   else {
    // 左の半分の、L から先
    int b = a, i = lc, j = le;
    for (int q = s - 1; i < j; --q) {
     if (L <= b) {
      fold(q, i, j, acc);
      break;
     }
     if (q == low) {
      scan(b, i, j, L, m, acc);
      break;
     }
     const int h = b + (1 << (q - 1)), li = rank(row(q), i), lj = rank(row(q), j), z = mid[q];
     if (L < h) {
      if (i - li < j - lj) fold(q - 1, z + i - li, z + j - lj, acc);
      i = li, j = lj;
     } else b = h, i += z - li, j += z - lj;
    }
    // 右の半分の、R の手前まで
    b = m, i = z + c - lc, j = z + e - le;
    for (int q = s - 1; i < j; --q) {
     if (std::min(U, b + (1 << q)) <= R) {
      fold(q, i, j, acc);
      break;
     }
     if (q == low) {
      scan(b, i, j, m, R, acc);
      break;
     }
     const int h = b + (1 << (q - 1)), li = rank(row(q), i), lj = rank(row(q), j), z = mid[q];
     if (h < R) {
      if (li < lj) fold(q - 1, li, lj, acc);
      b = h, i += z - li, j += z - lj;
     } else i = li, j = lj;
    }
    return acc;
   }
  }
  return acc;
 }
};
}  // namespace seg2d
