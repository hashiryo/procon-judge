#pragma once
// 多変数の畳み込み (truncated) の方式の試作。NeoLibrary の multivariate_convolve (いつも graded) に、
// 入力の形で方式を選ぶ道を足すとどうなるかを測るためのもの。写し (yosupo_409673) の 3 つの方式を、
// NeoLibrary の核 (Ntt の dft / idft / convolve_range と、AVX2 の実装のベクトル演算) で書き直した。
//
//   ranked: 各変数を n_l 点 (2 なら {0,1}、3 なら {0,1,-1}) で評価し、係数の総次数を rank の軸に持つ。
//           次数が n_l 以上に膨らんだ組は読む rank より上に落ちるので読まれない。
//   split:  外の変数を学校式で回し、内の変数を grade ごとの巡回の変換 (長さ 2^lg) で積む。
//   graded_class: 今の multivariate_convolve (chi のクラスごとに変換、クラスどうしの積)。
//   graded_fused: grade ごとに 1 回の畳み込み (Ntt::convolve_range、葉で積をまとめる) を回して足す。
//
// 口はどれも multivariate_convolve と同じ (dim、f、g を受けて n 個を返す)。係数は法がコンパイル時に
// 決まった ZMod だけ。
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/multivariate.hpp"
#include "neo/base/core/convolve/ntt.hpp"

namespace mv_proto {

using u32 = unsigned;
using u64 = unsigned long long;

// grade の法 (変数の数以上で最小の、写しと同じ並びから選ぶ)。
inline int grade_modulus(std::size_t k) {
 for (u32 m : {1u, 2u, 4u, 7u, 8u, 14u, 16u, 17u, 28u, 32u})
  if (m >= k) return int(m);
 std::abort();
}

// chi(i) = Σ_j floor(i / (n_0 ... n_{j-1}))。桁上がり 1 回で 1 増える (mod は呼ぶ側で取る)。
template <class T> void chi_table(const std::vector<int>& n, T* chi) {
 std::size_t size = 1;
 for (int d : n) size *= d;
 std::vector<int> digit(n.size(), 0);
 T c = 0;
 for (std::size_t i = 0; i < size; ++i) {
  chi[i] = c;
  for (std::size_t j = 0; j + 1 < n.size() && ++digit[j] == n[j]; ++j) digit[j] = 0, ++c;
 }
}

// ---------------------------------------------------------------------------------------------
// 方式の選び方 (写しの条件と費用の見積もり)。ns は各次元の大きさ、size = prod ns。

inline double graded_cost(const std::vector<int>& ns, std::size_t size) {
 const int lg = std::max(6, int(std::bit_width(2 * size - 2)));
 return grade_modulus(ns.size()) * 0.25 * double(std::size_t(1) << lg) * lg;
}

struct SplitPlan {
 std::vector<char> outer;
 double cost = 1e300;
};

inline int split_log(std::size_t inner) { return std::max(7, int(std::bit_width(2 * inner - 1))); }

// 写しの plan_split と同じ探索。外の変数は大きい方から取る (内の位置の連続を長く保つ)。
// ただしメモリの上限を足す: 変換の行を q 本そろえて持つので、q * 2^lg <= 2^22 に収まること。
inline SplitPlan plan_split(const std::vector<int>& ns, std::size_t size) {
 constexpr double kTransformCost = 0.107, kPassCost = 1.0;
 constexpr double kPairCost[6] = {0, 0.19, 0.13, 0.094, 0.094, 0.094};
 constexpr int kMaxSplitLog = 15;
 constexpr u32 kMaxBlock = 5;
 std::vector<u32> values(ns.begin(), ns.end());
 std::ranges::sort(values);
 const auto [first, last] = std::ranges::unique(values);
 values.erase(first, last);
 if (!values.empty() && values.front() == 1) values.erase(values.begin());
 std::vector<int> available, chosen(values.size(), 0), best_chosen;
 for (u32 v : values) available.push_back(int(std::ranges::count(ns, int(v))));
 double best = 1e300;
 const auto search = [&](auto&& self, std::size_t index, std::size_t q, std::size_t pairs, int count, std::size_t block) -> void {
  if (index == values.size()) {
   const int lg = split_log(size / q);
   if (q == 1 || q == size || q > 4096 || lg > kMaxSplitLog) return;  // 外だけ (内が 1 点) は split にしない
   if (std::size_t(q) << lg > (std::size_t(1) << 22)) return;  // 作業の配列 (q 本の行) の上限
   const double len = double(std::size_t(1) << lg);
   const double cost = grade_modulus(ns.size() - count) * (3.0 * q * len * lg * kTransformCost +
                                                           double(pairs) * len * kPairCost[block] + size * kPassCost);
   if (cost < best) best = cost, best_chosen = chosen;
   return;
  }
  const std::size_t v = values[index];
  for (int c = 0; c <= available[index] && q <= 4096; ++c) {
   chosen[index] = c;
   self(self, index + 1, q, pairs, count + c, c > 0 && v <= kMaxBlock ? v : block);
   q *= v, pairs *= v * (v + 1) / 2;
  }
  chosen[index] = 0;
 };
 search(search, 0, 1, 1, 0, 1);
 SplitPlan plan;
 plan.outer.assign(ns.size(), false);
 if (best_chosen.empty()) return plan;
 for (std::size_t i = 0; i < values.size(); ++i)
  for (std::size_t l = ns.size(), left = best_chosen[i]; l-- > 0 && left;)
   if (u32(ns[l]) == values[i]) plan.outer[l] = true, --left;
 plan.cost = best;
 return plan;
}

// ranked を使える形か: 各次元が 2 か 3 で、2 が 3 個以上、Σ(n-1) < 24。
inline bool ranked_fits(const std::vector<int>& dim) {
 int rank = 0, twos = 0;
 bool small = true;
 for (int d : dim) rank += d - 1, twos += (d == 2), small = small && (d == 2 || d == 3);
 return small && twos >= 3 && rank < 24;
}

// ---------------------------------------------------------------------------------------------
// graded (class): 今の multivariate_convolve をそのまま呼ぶ。
template <class Ntt, class K> std::vector<K> graded_class(const std::vector<int>& dim, const std::vector<K>& f, const std::vector<K>& g) {
 return multivariate_convolve<Ntt>(dim, f, g);
}

// graded (fused): grade s ごとに f と g を w^{s chi} で重みづけし、1 回の畳み込み (葉で積をまとめる
// Ntt::convolve_range) の先頭 n 項を w^{-s chi} / m で足す。写しの graded と同じ組み立て。
template <class Ntt, class K> std::vector<K> graded_fused(const std::vector<int>& dim, const std::vector<K>& f, const std::vector<K>& g) {
 static_assert(ntt_internal::static_ntt_mod<K>::value, "法がコンパイル時に決まった ZMod だけ");
 constexpr unsigned P = ntt_internal::static_ntt_mod<K>::mod;
 const int k = int(dim.size());
 std::size_t n = 1;
 for (int d : dim) n *= d;
 if (k == 0) return {f[0] * g[0]};
 const int m = grade_modulus(std::size_t(k));
 const K root = ntt_internal::pow_mod(K(3), (P - 1) / unsigned(m));
 const K inverse_m = K(m).inv();
 std::vector<u32> chi(n);
 chi_table<u32>(dim, chi.data());
 std::vector<K> wf(n), wg(n), h(n), c(n, K());
 for (int s = 0; s < m; ++s) {
  // 重み w^{s r} と w^{-s r} / m の表
  K forward[32], inverse[32];
  {
   const K step = ntt_internal::pow_mod(root, u64(s)), istep = ntt_internal::pow_mod(root, u64((m - s) % m));
   K x = 1, y = inverse_m;
   for (int r = 0; r < m; ++r) forward[r] = x, inverse[r] = y, x *= step, y *= istep;
  }
  for (std::size_t i = 0; i < n; ++i) {
   wf[i] = f[i] * forward[chi[i] % m];
   wg[i] = g[i] * forward[chi[i] % m];
  }
  Ntt::template convolve_range<K>(wf.data(), int(n), wg.data(), int(n), 0, int(n), h.data());
  if (s == 0)
   for (std::size_t i = 0; i < n; ++i) c[i] = h[i] * inverse[chi[i] % m];
  else
   for (std::size_t i = 0; i < n; ++i) c[i]+= h[i] * inverse[chi[i] % m];
 }
 return c;
}

// ---------------------------------------------------------------------------------------------
// split: 外の変数を学校式で回し、内の変数を grade ごとの変換で積む。
// 並べ替えは [外の位置][内の位置]、外の桁は大きい方から。変換は Ntt::dft / idft (長さ 2^lg)。
template <class Ntt, class K>
std::vector<K> split_convolve(const std::vector<int>& dim, const std::vector<K>& f, const std::vector<K>& g, const std::vector<char>& outer) {
 static_assert(ntt_internal::static_ntt_mod<K>::value, "法がコンパイル時に決定まった ZMod だけ");
 constexpr unsigned P = ntt_internal::static_ntt_mod<K>::mod;
 const int k = int(dim.size());
 std::size_t size = 1;
 for (int d : dim) size *= d;
 // 外の変数を選ぶ (入力の順のまま)、内の変数の chi を作る
 std::vector<int> outer_sizes, inner_sizes;
 std::size_t q = 1, inner = 1;
 for (int l = 0; l < k; ++l) {
  if (outer[l]) outer_sizes.push_back(dim[l]), q *= dim[l];
  else inner_sizes.push_back(dim[l]), inner *= dim[l];
 }
 assert(q < size);
 const int lg = split_log(inner);
 const std::size_t len = std::size_t(1) << lg;
 const int m = grade_modulus(inner_sizes.size());
 std::vector<u32> chi(inner);
 chi_table<u32>(inner_sizes, chi.data());
 // 並べ替え: 入力の位置 -> [外][内] の位置
 std::vector<u32> to_split(size);
 {
  std::vector<int> outer_stride(k, 0), inner_stride(k, 0);
  int so = 1, si = 1;
  for (int l = 0; l < k; ++l)
   if (outer[l]) outer_stride[l] = so, so *= dim[l];
   else inner_stride[l] = si, si *= dim[l];
  std::vector<int> digit(k, 0);
  u32 a = 0, i = 0;
  for (std::size_t s = 0; s < size; ++s) {
   to_split[s] = u32(a * inner + i);
   for (int l = 0; l < k; ++l) {
    a += outer_stride[l], i += inner_stride[l];
    if (++digit[l] < dim[l]) break;
    digit[l] = 0, a -= outer_stride[l] * dim[l], i -= inner_stride[l] * dim[l];
   }
  }
 }
 std::vector<K> fs(q * len), gs(q * len), hs(q * len), cs(size, K());
 const K root = ntt_internal::pow_mod(K(3), (P - 1) / unsigned(m));
 const K scale = K(m).inv();
 for (int s = 0; s < m; ++s) {
  K forward[32], inverse[32];
  {
   const K step = ntt_internal::pow_mod(root, u64(s)), istep = ntt_internal::pow_mod(root, u64((m - s) % m));
   K x = 1, y = scale;
   for (int r = 0; r < m; ++r) forward[r] = x, inverse[r] = y, x *= step, y *= istep;
  }
  std::fill(fs.begin(), fs.end(), K()), std::fill(gs.begin(), gs.end(), K());
  for (std::size_t s2 = 0; s2 < size; ++s2) {
   const std::size_t p = to_split[s2], a = p / inner, i = p % inner;
   const K w = forward[chi[i] % m];
   fs[a * len + i] = f[s2] * w;
   gs[a * len + i] = g[s2] * w;
  }
  for (std::size_t a = 0; a < q; ++a) Ntt::template dft<P>(fs.data() + a * len, int(len));
  for (std::size_t a = 0; a < q; ++a) Ntt::template dft<P>(gs.data() + a * len, int(len));
  std::fill(hs.begin(), hs.end(), K());
  // 外の位置 e ごとに、a <= e (桁ごと) の組の積を足す
  {
   std::vector<u32> sub(outer_sizes.size(), 0), digit(outer_sizes.size(), 0);
   for (std::size_t e = 0; e < q; ++e) {
    K* he = hs.data() + e * len;
    std::fill(sub.begin(), sub.end(), 0);
    while (true) {
     std::size_t a = 0;
     for (std::size_t j = outer_sizes.size(), st = q; j-- > 0;) st /= outer_sizes[j], a += sub[j] * st;
     const std::size_t b = e - a;
     const K* fa = fs.data() + a * len;
     const K* gb = gs.data() + b * len;
     for (std::size_t t = 0; t < len; ++t) he[t]+= fa[t] * gb[t];
     std::size_t j = 0;
     while (j < outer_sizes.size() && sub[j] == digit[j]) sub[j++] = 0;
     if (j == outer_sizes.size()) break;
     ++sub[j];
    }
    for (std::size_t j = 0; j < outer_sizes.size() && ++digit[j] == u32(outer_sizes[j]); ++j) digit[j] = 0;
   }
  }
  for (std::size_t e = 0; e < q; ++e) Ntt::template idft<P>(hs.data() + e * len, int(len));
  for (std::size_t e = 0; e < q; ++e)
   for (std::size_t i = 0; i < inner; ++i) cs[e * inner + i]+= hs[e * len + i] * inverse[chi[i] % m];
 }
 std::vector<K> out(size);
 for (std::size_t s = 0; s < size; ++s) out[s] = cs[to_split[s]];
 return out;
}

// ---------------------------------------------------------------------------------------------
// ranked: 2 の変数を 3 つベクトルの 8 レーンに置き、残りをブロック (rank の配列が L2 に載る大きさ) と
// 上 (点ごとに回す) に分ける。係数の総次数 r の値が rank r に入る。
#if !defined(NEO_NTT_SCALAR) && (defined(__AVX2__) || defined(SIMDE_ENABLE_NATIVE_ALIASES))
#define MV_PROTO_VEC 1

namespace vec_op {
using V = __m256i;
using namespace neo_ntt_avx2_internal;

template <unsigned P> inline V add(V x, V y) {  // x, y < P -> < P
 const V s = _mm256_add_epi32(x, y);
 return _mm256_min_epu32(s, _mm256_sub_epi32(s, vsplat<P>(P)));
}
template <unsigned P> inline V sub(V x, V y) {  // x, y < P -> < P
 const V d = _mm256_sub_epi32(x, y);
 return _mm256_min_epu32(d, _mm256_add_epi32(d, vsplat<P>(P)));
}
template <unsigned P> inline V mul(V x, V y) {  // x, y < P -> < P (Montgomery の R^{-1} が付く)
 return vcanon<P>(vmul<P>(x, y));
}
// lane v += lane w (w ⊂ v) の 3 変数の評価 (逆は差)。
template <unsigned P> inline V lanes_sum(V x) {
 x = add<P>(x, _mm256_slli_epi64(x, 32));
 x = add<P>(x, _mm256_slli_si256(x, 8));
 return add<P>(x, _mm256_permute2x128_si256(x, x, 0x08));
}
template <unsigned P> inline V lanes_diff(V x) {
 x = sub<P>(x, _mm256_slli_epi64(x, 32));
 x = sub<P>(x, _mm256_slli_si256(x, 8));
 return sub<P>(x, _mm256_permute2x128_si256(x, x, 0x08));
}
// lane v に x[popcount(v)]
inline V by_popcount(const V* x) {
 const V low = _mm256_blend_epi32(x[0], x[1], 0x16);
 return _mm256_blend_epi32(_mm256_blend_epi32(low, x[2], 0x68), x[3], 0x80);
}
}  // namespace vec_op

template <unsigned P>
std::vector<ZMod<P>> ranked_convolve(const std::vector<int>& dim, const std::vector<ZMod<P>>& fin, const std::vector<ZMod<P>>& gin) {
 using V = __m256i;
 using namespace vec_op;
 const V zero = _mm256_setzero_si256();
 const int k = int(dim.size());
 std::size_t size = 1;
 for (int d : dim) size *= d;

 // 並び: 2 の変数を 3 つ先に、残りは入力の順
 std::vector<int> ord;
 ord.reserve(k);
 for (int l = 0; l < k && int(ord.size()) < 3; ++l)
  if (dim[l] == 2) ord.push_back(l);
 for (int l = 0; l < k; ++l)
  if (std::find(ord.begin(), ord.end(), l) == ord.end()) ord.push_back(l);
 std::vector<int> size_of(k);
 for (int j = 0; j < k; ++j) size_of[j] = dim[ord[j]];

 // 入力の番地へ直す置換 (our -> 入力)
 std::vector<u32> stride_in(k), step_our(k);
 {
  u32 s = 1;
  for (int l = 0; l < k; ++l) stride_in[l] = s, s *= u32(dim[l]);
 }
 for (int j = 0; j < k; ++j) step_our[j] = stride_in[ord[j]];
 std::vector<u32> perm(size);
 {
  std::vector<int> digit(k, 0);
  u32 off = 0;
  for (std::size_t i = 0; i < size; ++i) {
   perm[i] = off;
   for (int j = 0; j < k; ++j) {
    off += step_our[j];
    if (++digit[j] < size_of[j]) break;
    digit[j] = 0, off -= step_our[j] * u32(size_of[j]);
   }
  }
 }
 bool identity = true;
 for (std::size_t i = 0; i < size && identity; ++i) identity = perm[i] == u32(i);
 std::vector<u32> fu(size), gu(size), co(size, 0);
 if (identity) {
  std::memcpy(fu.data(), fin.data(), size * 4), std::memcpy(gu.data(), gin.data(), size * 4);
 } else {
  for (std::size_t i = 0; i < size; ++i) fu[i] = fin[perm[i]].val(), gu[i] = gin[perm[i]].val();
 }

 int rank = 0, threes = 0;
 for (int j = 0; j < k; ++j) rank += size_of[j] - 1, threes += size_of[j] == 3;

 // ブロックと上
#ifndef MV_PROTO_BLOCK_BYTES
#define MV_PROTO_BLOCK_BYTES (640u << 10)
#endif
 int bottom = 3;
 std::size_t bottom_size = 8;
 while (bottom < k && 8 * std::size_t(rank + 1) * bottom_size * std::size_t(size_of[bottom]) <= std::size_t(MV_PROTO_BLOCK_BYTES))
  bottom_size *= size_of[bottom++];
 const std::size_t vectors = bottom_size / 8;
 const std::size_t top_size = size / bottom_size;
 int top_rank = 0;
 for (int j = bottom; j < k; ++j) top_rank += size_of[j] - 1;
 const int planes = top_rank + 1;
 const std::size_t rp1 = std::size_t(rank + 1);

 // ブロックの桁の和 (lane の 3 変数を除く)
 std::vector<u32> vsum(vectors, 0);
 {
  std::vector<int> digit(bottom, 0);
  int sum = 0;
  for (std::size_t u = 0; u < vectors; ++u) {
   vsum[u] = u32(sum);
   for (int j = 3; j < bottom; ++j) {
    if (++digit[j] < size_of[j]) {
     ++sum;
     break;
    }
    digit[j] = 0, sum -= size_of[j] - 1;
   }
  }
 }
 std::vector<std::size_t> vec_stride(k, 0);
 {
  std::size_t s = 1;
  for (int j = 3; j < bottom; ++j) vec_stride[j] = s, s *= std::size_t(size_of[j]);
 }

 // 上の点ごとの項 (行 = 上の桁が固定されたブロックの並び)
 struct Term {
  u32 row;
  bool negative;
  std::uint8_t rank;
 };
 static const int eval_count[2][3] = {{1, 2, 0}, {1, 3, 3}};
 static const int eval_digit[2][3][3] = {{{0}, {0, 1}, {}}, {{0}, {0, 1, 2}, {0, 1, 2}}};
 static const bool eval_neg[2][3][3] = {{{false}, {false, false}, {}}, {{false}, {false, false, false}, {false, true, false}}};
 static const int inv_count[2][3] = {{2, 1, 0}, {2, 2, 2}};
 static const int inv_digit[2][3][3] = {{{0, 1}, {1}, {}}, {{0, 2}, {1, 2}, {1, 2}}};
 static const bool inv_neg[2][3][3] = {{{false, true}, {false}, {}}, {{false, true}, {false, false}, {true, false}}};
 std::vector<Term> eval_terms, inv_terms;
 std::vector<u32> eval_start{0}, inv_start{0};
 std::vector<int> zeros3;
 {
  std::vector<u32> row_stride(k, 0);
  {
   std::size_t s = bottom_size;
   for (int j = bottom; j < k; ++j) row_stride[j] = u32(s / bottom_size), s *= size_of[j];
  }
  std::vector<int> point(k, 0);
  std::vector<Term> ev, iv, next;
  for (std::size_t t = 0; t < top_size; ++t) {
   ev.assign(1, Term{0, false, 0}), iv.assign(1, Term{0, false, 0});
   int z = 0;
   for (int j = bottom; j < k; ++j) {
    const int p = point[j], is3 = size_of[j] == 3 ? 1 : 0;
    if (is3 && p == 0) ++z;
    next.clear();
    for (const Term& x : ev)
     for (int e = 0; e < eval_count[is3][p]; ++e) {
      const int d = eval_digit[is3][p][e];
      next.push_back(Term{x.row + u32(d) * row_stride[j], x.negative != eval_neg[is3][p][e], std::uint8_t(x.rank + d)});
     }
    ev.swap(next);
    next.clear();
    for (const Term& x : iv)
     for (int e = 0; e < inv_count[is3][p]; ++e) {
      const int d = inv_digit[is3][p][e];
      next.push_back(Term{x.row + u32(d) * row_stride[j], x.negative != inv_neg[is3][p][e], std::uint8_t(x.rank + d)});
     }
    iv.swap(next);
   }
   eval_terms.insert(eval_terms.end(), ev.begin(), ev.end()), eval_start.push_back(u32(eval_terms.size()));
   inv_terms.insert(inv_terms.end(), iv.begin(), iv.end()), inv_start.push_back(u32(inv_terms.size()));
   zeros3.push_back(z);
   for (int j = bottom; j < k && ++point[j] == size_of[j]; ++j) point[j] = 0;
  }
 }

 std::vector<V> A(rp1 * vectors), B(rp1 * vectors), pf(std::size_t(planes) * vectors);
 std::vector<u32> pfd(std::size_t(planes) * vectors * 8);  // 面の作業 (unaligned で読み書きする)
 const auto add_row = [&](u32* dst, const u32* src, bool negative, std::size_t count) {
  if (negative)
   for (std::size_t u = 0; u < count; ++u) vstore<P>(dst + 8 * u, sub<P>(vload<P>(dst + 8 * u), vload<P>(src + 8 * u)));
  else
   for (std::size_t u = 0; u < count; ++u) vstore<P>(dst + 8 * u, add<P>(vload<P>(dst + 8 * u), vload<P>(src + 8 * u)));
 };

 for (std::size_t t = 0; t < top_size; ++t) {
  // 評価 (上の点 t の行の ± の和。rank = 係数の総次数)
  std::fill(pfd.begin(), pfd.end(), 0);
  for (u32 i = eval_start[t]; i < eval_start[t + 1]; ++i) {
   const Term& e = eval_terms[i];
   add_row(pfd.data() + std::size_t(e.rank) * vectors * 8, fu.data() + std::size_t(e.row) * bottom_size, e.negative, vectors);
  }
  for (std::size_t u = 0; u < pf.size(); ++u) pf[u] = vload<P>(pfd.data() + 8 * u);
  // spread: A[u][r] の lane v に plane[r - d(u) - popcount(v)]、lane の 3 変数は評価済み
  for (std::size_t u = 0; u < vectors; ++u) {
   V* a = A.data() + u * rp1;
   const int d = int(vsum[u]), last = std::min<int>(rank, d + planes + 2);
   for (int r = 0; r < d; ++r) a[r] = zero;
   for (int r = d; r <= last; ++r) {
    V q[4];
    for (int g = 0; g < 4; ++g) {
     const int rho = r - d - g;
     q[g] = (0 <= rho && rho < planes) ? pf[std::size_t(rho) * vectors + u] : zero;
    }
    a[r] = lanes_sum<P>(by_popcount(q));
   }
   for (int r = last + 1; r <= rank; ++r) a[r] = zero;
  }
  std::fill(pfd.begin(), pfd.end(), 0);
  for (u32 i = eval_start[t]; i < eval_start[t + 1]; ++i) {
   const Term& e = eval_terms[i];
   add_row(pfd.data() + std::size_t(e.rank) * vectors * 8, gu.data() + std::size_t(e.row) * bottom_size, e.negative, vectors);
  }
  for (std::size_t u = 0; u < pf.size(); ++u) pf[u] = vload<P>(pfd.data() + 8 * u);
  for (std::size_t u = 0; u < vectors; ++u) {
   V* b = B.data() + u * rp1;
   const int d = int(vsum[u]), last = std::min<int>(rank, d + planes + 2);
   for (int r = 0; r < d; ++r) b[r] = zero;
   for (int r = d; r <= last; ++r) {
    V q[4];
    for (int g = 0; g < 4; ++g) {
     const int rho = r - d - g;
     q[g] = (0 <= rho && rho < planes) ? pf[std::size_t(rho) * vectors + u] : zero;
    }
    b[r] = lanes_sum<P>(by_popcount(q));
   }
   for (int r = last + 1; r <= rank; ++r) b[r] = zero;
  }
  // ブロックの変数の評価 (順)。rank は変えない (総次数は変数の値に依らない)
  for (int j = 3; j < bottom; ++j) {
   const std::size_t sj = vec_stride[j];
   const std::size_t group = sj * std::size_t(size_of[j]);
   for (int pass = 0; pass < 2; ++pass)
    for (std::size_t base = 0; base < vectors; base += group)
     for (std::size_t q = 0; q < sj; ++q) {
      V* p0 = (pass ? B : A).data() + (base + q) * rp1;
      V* p1 = p0 + sj * rp1;
      if (size_of[j] == 2) {
       for (int r = 0; r <= rank; ++r) p1[r] = add<P>(p0[r], p1[r]);
      } else {
       V* p2 = p1 + sj * rp1;
       for (int r = 0; r <= rank; ++r) {
        const V s = add<P>(p0[r], p2[r]);
        p2[r] = sub<P>(s, p1[r]), p1[r] = add<P>(s, p1[r]);
       }
      }
     }
  }
  // 点ごとの rank の積 (in place、r は降順)
  for (std::size_t u = 0; u < vectors; ++u) {
   V* a = A.data() + u * rp1;
   const V* b = B.data() + u * rp1;
   const int d = int(vsum[u]), top = std::min<int>(rank, 2 * (d + top_rank + 3));
   for (int r = top; r >= 0; --r) {
    V s = mul<P>(a[0], b[r]);
    for (int i = 1; i <= r; ++i) s = vlow<P>(_mm256_add_epi32(s, mul<P>(a[i], b[r - i])));
    a[r] = vcanon<P>(s);  // 2P 未満 -> P 未満 (このあとの加減は [0, P) を前提にする)
   }
  }
  // ブロックの変数の補間 (逆)
  for (int j = bottom - 1; j >= 3; --j) {
   const std::size_t sj = vec_stride[j];
   const std::size_t group = sj * std::size_t(size_of[j]);
   for (std::size_t base = 0; base < vectors; base += group)
    for (std::size_t q = 0; q < sj; ++q) {
     V* p0 = A.data() + (base + q) * rp1;
     V* p1 = p0 + sj * rp1;
     if (size_of[j] == 2) {
      for (int r = 0; r <= rank; ++r) p1[r] = sub<P>(p1[r], p0[r]);
     } else {
      V* p2 = p1 + sj * rp1;
      for (int r = 0; r <= rank; ++r) {
       const V f0 = add<P>(p0[r], p0[r]), f1 = p1[r], f2 = p2[r];
       p0[r] = f0, p1[r] = sub<P>(f1, f2), p2[r] = sub<P>(add<P>(f1, f2), f0);
      }
     }
    }
  }
  // gather: plane[rho][u] の lane v に rank d + rho + popcount(v) の値
  std::fill(pf.begin(), pf.end(), zero);
  for (std::size_t u = 0; u < vectors; ++u) {
   const V* a = A.data() + u * rp1;
   const int d = int(vsum[u]), last = std::min<int>(rank, d + planes + 2);
   V m[32];
   for (int r = d; r <= last; ++r) m[r - d] = lanes_diff<P>(a[r]);
   for (int t2 = last - d + 1; t2 <= planes + 2; ++t2) m[t2] = zero;
   for (int rho = 0; rho < planes; ++rho) pf[std::size_t(rho) * vectors + u] = by_popcount(m + rho);
  }
  // 3 の変数の補間は 2 倍の値を返すので、点 0 の面に 2^z を掛けてそろえる
  if (const int z = zeros3[t]) {
   const V factor = vsplat<P>(smont<P>(u32(1u << z) % P));
   for (auto& x : pf) x = mul<P>(x, factor);
  }
  // 上の変数の補間: c の行に ± 面を足す
  for (u32 i = inv_start[t]; i < inv_start[t + 1]; ++i) {
   const Term& e = inv_terms[i];
   u32* dst = co.data() + std::size_t(e.row) * bottom_size;
   const V* src = pf.data() + std::size_t(e.rank) * vectors;
   if (e.negative)
    for (std::size_t u = 0; u < vectors; ++u) vstore<P>(dst + 8 * u, sub<P>(vload<P>(dst + 8 * u), src[u]));
   else
    for (std::size_t u = 0; u < vectors; ++u) vstore<P>(dst + 8 * u, add<P>(vload<P>(dst + 8 * u), src[u]));
  }
 }
 // 積は 2^-32 を 1 つ持ち、3 の変数の補間が 2 を 1 つ持つ
 {
  const u32 inv2 = (P + 1) / 2;
  const u32 c = u32(u64(mc<P>::r) * spow<P>(inv2, u32(threes)) % P);
  const V cv = vsplat<P>(smont<P>(c));
  for (std::size_t i = 0; i + 8 <= size; i += 8) vstore<P>(co.data() + i, mul<P>(vload<P>(co.data() + i), cv));
  for (std::size_t i = size & ~std::size_t(7); i < size; ++i) co[i] = smul<P>(co[i], smont<P>(c));
 }
 std::vector<ZMod<P>> out(size);
 if (identity) {
  for (std::size_t i = 0; i < size; ++i) out[i] = ZMod<P>::raw(co[i]);
 } else {
  for (std::size_t i = 0; i < size; ++i) out[perm[i]] = ZMod<P>::raw(co[i]);
 }
 return out;
}
#endif  // MV_PROTO_VEC

// ---------------------------------------------------------------------------------------------
// 方式の選び分け。条件は写しに合わせ、ranked > split (見積もりが graded より小さい) > graded。
enum class Method { Ranked, Split, GradedClass, GradedFused };

// 手元の min-of-3 (Apple M2 Max、SIMDe) では、graded は葉で積をまとめる形 (graded_fused) が
// 今の形 (graded_class) よりどのケースでも 1.2〜2.0 倍速かったので、既定は fused にする。
inline Method choose_method(const std::vector<int>& dim, std::size_t size) {
 if (ranked_fits(dim)) return Method::Ranked;
 const SplitPlan plan = plan_split(dim, size);
 if (plan.cost < graded_cost(dim, size)) return Method::Split;
 return Method::GradedFused;
}

template <class Ntt, class K> std::vector<K> multivariate_convolve_select(const std::vector<int>& dim, const std::vector<K>& f, const std::vector<K>& g) {
 static_assert(ntt_internal::static_ntt_mod<K>::value, "法がコンパイル時に決まった ZMod だけ");
 constexpr unsigned P = ntt_internal::static_ntt_mod<K>::mod;
 std::size_t size = 1;
 for (int d : dim) size *= d;
 switch (choose_method(dim, size)) {
#ifdef MV_PROTO_VEC
  case Method::Ranked: return ranked_convolve<P>(dim, f, g);
#endif
  case Method::Split: {
   const SplitPlan plan = plan_split(dim, size);
   return split_convolve<Ntt, K>(dim, f, g, plan.outer);
  }
  case Method::GradedFused: return graded_fused<Ntt, K>(dim, f, g);
  default: return graded_class<Ntt, K>(dim, f, g);
 }
}
}  // namespace mv_proto
