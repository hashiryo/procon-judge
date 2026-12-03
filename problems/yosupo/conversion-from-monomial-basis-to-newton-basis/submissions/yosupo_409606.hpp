#pragma once
// Conversion from Monomial Basis to Newton Basis の Library Checker の C++ の最速。
//
// https://judge.yosupo.jp/submission/409606 (Aiyiyi、cpp、ケースの最大 13 ms) の写し。
// 方式: 部分積木と転置の降下 (monomial 基底から Newton 基底へ)。x86-64 の AVX2 を使う。
// 変えた所:
//   - 入出力 (同梱の io と fields) を外し、base.cpp の Solver の口にした。入力の変換は
//     構築子、計算は run() に置く。
//   - x86 以外と SIMDe のビルドではこの枝を組めないので、#else に sol/correct.cpp の写しを置いた
//     (分割統治、スカラー)。arm でも答えは同じで、速さは CI の値を見る。
//   - .preinit_array で io より先に走らせる仕掛けは、io を外したので落とした。
//
// 写しの中のコメントにある方式: F = rev(f)、Q_t = Π_{i<t}(1 - p_i x) とすると c_k = [x^(n-1-k)] F / Q_(k+1)。
// 点 [lo, hi) の節の窓 W を半分に割って、右の子 [mid, hi) に W[0, hi-mid) を、左の子に
// (W Q_r)[hi-mid, hi-lo) を渡す (Q_r = Π_{mid<=i<hi}(1 - p_i x))。節ごとに middle product 1 回で、
// 多点評価の降下の 2 回に対する。

#if (defined(__x86_64__) || defined(__i386__)) && !defined(USE_SIMDE)
#include <immintrin.h>
#include <sys/mman.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <span>

// lib/poly/newton.hpp
// Conversion from the monomial basis to the Newton basis modulo 998244353 by a product tree.
// x86-64 with AVX2. Design: lib/poly/notes.md (Newton basis).
//
//   poly::Arena arena(poly::to_newton_words(n));
//   poly::to_newton(arena, f, points, c);  // f = sum_k c_k prod_(i < k) (x - points[i]), n of each
//
// With F = rev(f) (n coefficients) and Q_t = prod_(i < t) (1 - p_i x), c_k = [x^(n-1-k)] F / Q_(k+1).
// Node v of points [lo, hi) gets the window W_v = (F / Q_hi)[n - hi, n - lo); split at mid, its
// right child [mid, hi) gets W_v[0, hi - mid) and its left child (W_v Q_r)[hi - mid, hi - lo),
// Q_r = prod_(mid <= i < hi) (1 - p_i x): one middle product per node, where multipoint
// evaluation's descent has two. The root's window is F / Q mod x^n (evaluation.hpp's divide); a
// point's is c_k.
//
// NewtonTree: the trees of evaluation.hpp's PointTree, but lane l holds points [l C, (l + 1) C),
// C = m8 / 8, so every node covers consecutive points (padding points at the end add Newton
// coefficients 0), and only the right children's transforms are kept. The left child's state comes
// from the product, as in PointTree::descend; the right child's from the node's own state, halved
// to its lower half when the left child fills the upper half (no product).

#include <immintrin.h>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <span>

// lib/poly/evaluation.hpp
// Multipoint evaluation modulo 998244353 by the transposed product tree. x86-64 with AVX2.
// Design: lib/poly/notes.md (Multipoint evaluation).
//
//   poly::Arena arena(poly::evaluate_words(n, m));
//   poly::evaluate(arena, f, points, values);  // values[i] = f(points[i]), f of n coefficients
//
// PointTree: the product tree of Q = prod (1 - a_i x) over m points (padded with zeros to m8, a
// multiple of 8), every node's transform kept at its parent's length. Point 8k + l is slot k of
// lane l: one lane tree (LaneLayout) multiplies the 8 lanes side by side, a top tree
// (StandardLayout) the 8 lane products.
//
// Descent (the transpose of the sum of fractions sum_i v_i / (1 - a_i x)): for a series G and
// K >= m8, node v of degree s_v gets the window W_v = (G / Q_v)[K - s_v, K). A child c with
// sibling d gets W_c = (W_v Q_d)[s_d, s_v), a middle product that a cyclic product of length
// L >= s_v gives exactly (the stored transforms' length). The descent keeps each node's window as
// a transform of its length and halves the product's (PointTree::halve): per child one product
// of length L, one inverse_upper and one forward of length L/2. A single point's window is
// [x^(K-1)] G / (1 - a_i x). With G = x^(K - n) rev(f), that is f(a_i); the root's window needs
// 1 / Q mod x^K and one product.

#include <immintrin.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <span>

// lib/poly/calculus.hpp
// Coefficient-wise operations on power series modulo 998244353: derivative and division by
// consecutive integers (integration). x86-64 with AVX2. Log: lib/poly/notes.md.
//
//   poly::derivative(f, d);              // d[i] = (i + 1) f[i + 1]; d may be f (in place)
//   poly::divide_by_index(a, first, q);  // q[i] = a[i] / (first + i)
//   poly::divide_by_index(a, 1, q.subspan(1)), q[0] = 0;  // q = the integral of a
//
// Coefficients in [0, P), spans of any size and alignment.

#include <immintrin.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>

// lib/poly/transform.hpp
// Transforms modulo 998244353 for power series code. Linux or macOS, x86-64 with AVX2.
// Design, measurements and sources: lib/poly/notes.md.
//
//   poly::Arena arena(words);                  // memory for spans (huge pages), owned by the caller
//   poly::Transform t(arena, lg_max);          // tables for lengths 2^6 .. 2^lg_max
//   auto a = arena.take(n), b = arena.take(n); // n = 2^lg; coefficients in [0, P)
//   t.forward(b);                              // b becomes its transform
//   t.cyclic_product(a, b);                    // a = a b mod (x^n - 1), b unchanged
//   t.multiply(b, c);                          // b = b c, both transforms
//   t.inverse(b);                              // a transform back to coefficients
//   t.inverse_product(b, c, a);                // a = b c mod (x^n - 1) from transforms b, c
//   t.inverse_product_sum(pairs, a);           // a = the sum of the pairs' products, up to 3 pairs
//   t.forward_product(a, 0, c, b);             // c = the transform of a b mod (x^n - 1)
//   t.inverse_with(bottom, a);                 // a = the inverse of leaves a caller's bottom computes
//   t.forward(f.first(m), 0, a);               // out of place: a = transform of f[0, m), m <= n
//   t.cyclic_product(a.subspan(n / 2), n / 2, a, b, poly::Half::kUpper);
//                                              // a = x^(n/2) a[n/2, n) b mod (x^n - 1), upper half
//
// Spans: size n = 2^lg with 6 <= lg <= lg_max, 32-byte aligned, 4 readable bytes after the end
// (the forward kernels read past the last vector). Arena::take gives such spans.
//
// The transform of a polynomial a of length n holds n / 8 leaves: leaf p is a mod (x^8 - w_p),
// 8 coefficients in [0, P). Here w_p = r[p / 2] for even p,
// -r[p / 2] for odd p, and r[m] is the product of roots[j] over the set bits j of m, roots[j]
// of order 2^(j + 2) (lib/ntt's twiddle table). w_p does not depend on n, so the transform of
// length n is the first half of the transform of length 2n.

#include <immintrin.h>
#include <sys/mman.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>

// lib/ntt/ntt.hpp
// Polynomial multiplication modulo 998244353 with AVX2 number-theoretic transforms.
// Linux or macOS, x86-64 with AVX2. Design, measurements and sources: lib/ntt/notes.md.
//
//   ntt::Convolution conv(n, m);               // factors of n and m coefficients
//   in.read(conv.a(), n);                      // coefficients < 998244353
//   in.read(conv.b(), m);
//   const std::uint32_t* c = conv.multiply();  // the n + m - 1 coefficients of a * b
//
// A product of length L uses a cyclic transform of length 2^lg >= L (lg >= 6): 2^lg / 2 bytes
// of tables and 2^lg * 8 bytes for a and b, in huge pages where the kernel allows.

#include <immintrin.h>
#include <sys/mman.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

// lib/ntt/kernels.hpp
// Generated by lib/ntt/gen_kernels.py. Do not edit.
// AVX2 loops of the NTT as inline assembly, scheduled for Zen 3. Arithmetic and ranges: notes.md.
// Vectors hold 8 residues mod P = 998244353. A twiddle w < P comes with its Shoup quotient
// floor(w 2^32 / P) 8 words later (block table layout, see ntt.hpp). The forward kernels read
// 4 bytes past their last vector: the odd lanes of a multiplicand come from a load 4 bytes on.

#include <immintrin.h>

#include <cstddef>
#include <cstdint>

namespace ntt::kernels {

using Vec = __m256i;

inline constexpr std::uint32_t kP = 998244353, k2P = 2 * kP, kNI = 998244351;  // kNI = -1 / P mod 2^32

// Forward radix-4 butterflies j < h of one group on a[j + t h], t < 4; values < 4P.
// x, y: twiddles r[k], r[2k] in the block table; z = r[2k + 1] follows y. h even.
inline void forward(Vec* a, std::size_t h, const std::uint32_t* x, const std::uint32_t* y) {
    alignas(32) Vec w[3];  // twiddle values x, y, z; their quotients stay in ymm11-13
    Vec* const end = a + h;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss (%[x]), %%ymm0\n\t"
        "vmovdqa %%ymm0, (%[w])\n\t"
        "vbroadcastss 32(%[x]), %%ymm11\n\t"
        "vbroadcastss (%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 32(%[w])\n\t"
        "vbroadcastss 32(%[y]), %%ymm12\n\t"
        "vbroadcastss 4(%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 64(%[w])\n\t"
        "vbroadcastss 36(%[y]), %%ymm13\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vmovdqa (%[a],%[h3]), %%ymm0\n\t"
        "vmovdqa 32(%[a],%[h3]), %%ymm1\n\t"
        "vmovdqa (%[a],%[h]), %%ymm2\n\t"
        "vmovdqa 32(%[a],%[h]), %%ymm3\n\t"
        "vpmuludq (%[a],%[h3]), %%ymm11, %%ymm4\n\t"
        "vpmuludq 32(%[a],%[h3]), %%ymm11, %%ymm5\n\t"
        "vpmuludq 4(%[a],%[h3]), %%ymm11, %%ymm6\n\t"
        "vpmuludq 36(%[a],%[h3]), %%ymm11, %%ymm7\n\t"
        "vmovdqa (%[a],%[h],2), %%ymm8\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vmovdqa 32(%[a],%[h],2), %%ymm9\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpblendd $170, %%ymm6, %%ymm4, %%ymm6\n\t"
        "vpblendd $170, %%ymm7, %%ymm5, %%ymm7\n\t"
        "vmovdqa (%[a]), %%ymm5\n\t"
        "vpmulld (%[w]), %%ymm0, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vmovdqa 32(%[a]), %%ymm4\n\t"
        "vpmulld (%[w]), %%ymm1, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm10\n\t"
        "vpminud %%ymm10, %%ymm2, %%ymm10\n\t"
        "vpmuludq (%[a],%[h],2), %%ymm11, %%ymm2\n\t"
        "vpsubd %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm0\n\t"
        "vpminud %%ymm0, %%ymm3, %%ymm0\n\t"
        "vpsubd %%ymm7, %%ymm1, %%ymm7\n\t"
        "vpmuludq 32(%[a],%[h],2), %%ymm11, %%ymm1\n\t"
        "vpmuludq 4(%[a],%[h],2), %%ymm11, %%ymm3\n\t"
        "vpsrlq $32, %%ymm2, %%ymm2\n\t"
        "vpmulld (%[w]), %%ymm8, %%ymm8\n\t"
        "vpmulld (%[w]), %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpmuludq 36(%[a],%[h],2), %%ymm11, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpblendd $170, %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm1\n\t"
        "vpaddd %%ymm6, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm6, %%ymm1, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm3, %%ymm8, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm8\n\t"
        "vpaddd %%ymm7, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm7, %%ymm8, %%ymm7\n\t"
        "vpsrlq $32, %%ymm10, %%ymm8\n\t"
        "vpmuludq %%ymm12, %%ymm10, %%ymm1\n\t"
        "vpmuludq %%ymm12, %%ymm8, %%ymm8\n\t"
        "vpmulld 32(%[w]), %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm2, %%ymm9, %%ymm2\n\t"
        "vpsrlq $32, %%ymm6, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm8, %%ymm1, %%ymm8\n\t"
        "vpmuludq %%ymm13, %%ymm6, %%ymm1\n\t"
        "vpmulld 64(%[w]), %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm9, %%ymm1, %%ymm9\n\t"
        "vpsubd %%ymm8, %%ymm10, %%ymm8\n\t"
        "vpsrlq $32, %%ymm0, %%ymm10\n\t"
        "vpmuludq %%ymm12, %%ymm0, %%ymm1\n\t"
        "vpmuludq %%ymm12, %%ymm10, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpmulld 32(%[w]), %%ymm0, %%ymm0\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm10, %%ymm1, %%ymm10\n\t"
        "vpsubd %%ymm9, %%ymm6, %%ymm9\n\t"
        "vpsrlq $32, %%ymm7, %%ymm6\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm1\n\t"
        "vpmuludq %%ymm13, %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpmulld 64(%[w]), %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm6, %%ymm1, %%ymm6\n\t"
        "vpsubd %%ymm10, %%ymm0, %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm1\n\t"
        "vpminud %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpminud %%ymm1, %%ymm4, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpaddd %%ymm3, %%ymm0, %%ymm4\n\t"
        "vpsubd %%ymm3, %%ymm0, %%ymm3\n\t"
        "vpaddd %%ymm2, %%ymm1, %%ymm0\n\t"
        "vpsubd %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm1\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm5\n\t"
        "vpminud %%ymm1, %%ymm4, %%ymm1\n\t"
        "vpminud %%ymm5, %%ymm3, %%ymm5\n\t"
        "vpsubd %%ymm6, %%ymm7, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm3\n\t"
        "vpminud %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm5, %%ymm4\n\t"
        "vpminud %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpaddd %%ymm8, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpaddd %%ymm9, %%ymm5, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm2\n\t"
        "vpsubd %%ymm9, %%ymm4, %%ymm9\n\t"
        "vpaddd %%ymm10, %%ymm7, %%ymm7\n\t"
        "vmovdqa %%ymm1, (%[a])\n\t"
        "vpsubd %%ymm10, %%ymm0, %%ymm10\n\t"
        "vpaddd %%ymm6, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm6, %%ymm2, %%ymm6\n\t"
        "vmovdqa %%ymm8, (%[a],%[h])\n\t"
        "vmovdqa %%ymm5, (%[a],%[h],2)\n\t"
        "vmovdqa %%ymm9, (%[a],%[h3])\n\t"
        "vmovdqa %%ymm7, 32(%[a])\n\t"
        "vmovdqa %%ymm10, 32(%[a],%[h])\n\t"
        "vmovdqa %%ymm3, 32(%[a],%[h],2)\n\t"
        "vmovdqa %%ymm6, 32(%[a],%[h3])\n\t"
        "add $64, %[a]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a)
        : [end] "r"(end), [h] "r"(32 * h), [h3] "r"(96 * h), [y] "r"(y), [x] "r"(x), [w] "r"(w), [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// forward() on a and b with the same twiddles, one butterfly of each per step.
inline void forward_pair(Vec* a, Vec* b, std::size_t h, const std::uint32_t* x, const std::uint32_t* y) {
    alignas(32) Vec w[3];  // twiddle values x, y, z; their quotients stay in ymm11-13
    Vec* const end = a + h;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss (%[x]), %%ymm0\n\t"
        "vmovdqa %%ymm0, (%[w])\n\t"
        "vbroadcastss 32(%[x]), %%ymm11\n\t"
        "vbroadcastss (%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 32(%[w])\n\t"
        "vbroadcastss 32(%[y]), %%ymm12\n\t"
        "vbroadcastss 4(%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 64(%[w])\n\t"
        "vbroadcastss 36(%[y]), %%ymm13\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vmovdqa (%[a],%[h3]), %%ymm0\n\t"
        "vmovdqa (%[b],%[h3]), %%ymm1\n\t"
        "vmovdqa (%[a],%[h]), %%ymm2\n\t"
        "vmovdqa (%[b],%[h]), %%ymm3\n\t"
        "vpmuludq (%[a],%[h3]), %%ymm11, %%ymm4\n\t"
        "vpmuludq (%[b],%[h3]), %%ymm11, %%ymm5\n\t"
        "vmovdqa (%[a],%[h],2), %%ymm6\n\t"
        "vpmuludq 4(%[a],%[h3]), %%ymm11, %%ymm7\n\t"
        "vpmuludq 4(%[b],%[h3]), %%ymm11, %%ymm8\n\t"
        "vmovdqa (%[b],%[h],2), %%ymm9\n\t"
        "vmovdqa (%[a]), %%ymm10\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpblendd $170, %%ymm7, %%ymm4, %%ymm7\n\t"
        "vpblendd $170, %%ymm8, %%ymm5, %%ymm8\n\t"
        "vmovdqa (%[b]), %%ymm5\n\t"
        "vpmuludq (%[a],%[h],2), %%ymm11, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpmulld (%[w]), %%ymm0, %%ymm0\n\t"
        "vpmulld (%[w]), %%ymm1, %%ymm1\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpmulld (%[w]), %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpsubd %%ymm8, %%ymm1, %%ymm8\n\t"
        "vpmulld (%[w]), %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm1\n\t"
        "vpminud %%ymm1, %%ymm2, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm2\n\t"
        "vpmuludq (%[b],%[h],2), %%ymm11, %%ymm0\n\t"
        "vpminud %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpmuludq 4(%[a],%[h],2), %%ymm11, %%ymm3\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm3, %%ymm4, %%ymm3\n\t"
        "vpmuludq 4(%[b],%[h],2), %%ymm11, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpblendd $170, %%ymm4, %%ymm0, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm0\n\t"
        "vpaddd %%ymm7, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm3, %%ymm6, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm6\n\t"
        "vpaddd %%ymm8, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm8, %%ymm6, %%ymm8\n\t"
        "vpsrlq $32, %%ymm1, %%ymm6\n\t"
        "vpmuludq %%ymm12, %%ymm1, %%ymm0\n\t"
        "vpmuludq %%ymm12, %%ymm6, %%ymm6\n\t"
        "vpmulld 32(%[w]), %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm4, %%ymm9, %%ymm4\n\t"
        "vpsrlq $32, %%ymm7, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm0\n\t"
        "vpmulld 64(%[w]), %%ymm7, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpsubd %%ymm6, %%ymm1, %%ymm6\n\t"
        "vpsrlq $32, %%ymm2, %%ymm1\n\t"
        "vpmuludq %%ymm12, %%ymm2, %%ymm0\n\t"
        "vpmuludq %%ymm12, %%ymm1, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpmulld 32(%[w]), %%ymm2, %%ymm2\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm1, %%ymm0, %%ymm1\n\t"
        "vpsubd %%ymm9, %%ymm7, %%ymm9\n\t"
        "vpsrlq $32, %%ymm8, %%ymm7\n\t"
        "vpmuludq %%ymm13, %%ymm8, %%ymm0\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpmulld 64(%[w]), %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpsubd %%ymm1, %%ymm2, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm2\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm0\n\t"
        "vpminud %%ymm2, %%ymm10, %%ymm2\n\t"
        "vpminud %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpaddd %%ymm3, %%ymm2, %%ymm5\n\t"
        "vpsubd %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpaddd %%ymm4, %%ymm0, %%ymm2\n\t"
        "vpsubd %%ymm4, %%ymm0, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm10\n\t"
        "vpminud %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpminud %%ymm10, %%ymm3, %%ymm10\n\t"
        "vpsubd %%ymm7, %%ymm8, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm4, %%ymm3\n\t"
        "vpminud %%ymm8, %%ymm2, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm5\n\t"
        "vpminud %%ymm3, %%ymm4, %%ymm3\n\t"
        "vpaddd %%ymm6, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm6, %%ymm2, %%ymm6\n\t"
        "vpaddd %%ymm9, %%ymm10, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm4\n\t"
        "vpsubd %%ymm9, %%ymm5, %%ymm9\n\t"
        "vpaddd %%ymm1, %%ymm8, %%ymm8\n\t"
        "vmovdqa %%ymm0, (%[a])\n\t"
        "vpsubd %%ymm1, %%ymm2, %%ymm1\n\t"
        "vpaddd %%ymm7, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm7, %%ymm4, %%ymm7\n\t"
        "vmovdqa %%ymm6, (%[a],%[h])\n\t"
        "vmovdqa %%ymm10, (%[a],%[h],2)\n\t"
        "vmovdqa %%ymm9, (%[a],%[h3])\n\t"
        "vmovdqa %%ymm8, (%[b])\n\t"
        "vmovdqa %%ymm1, (%[b],%[h])\n\t"
        "vmovdqa %%ymm3, (%[b],%[h],2)\n\t"
        "vmovdqa %%ymm7, (%[b],%[h3])\n\t"
        "add $32, %[b]\n\t"
        "add $32, %[a]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a), [b] "+r"(b)
        : [end] "r"(end), [h] "r"(32 * h), [h3] "r"(96 * h), [y] "r"(y), [x] "r"(x), [w] "r"(w), [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// Inverse radix-4 butterflies j < h of one group, values < 2P; inverse twiddles. h even.
inline void inverse(Vec* a, std::size_t h, const std::uint32_t* x, const std::uint32_t* y) {
    alignas(32) Vec w[3];  // twiddle values x, y, z; their quotients stay in ymm11-13
    Vec* const end = a + h;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss (%[x]), %%ymm0\n\t"
        "vmovdqa %%ymm0, (%[w])\n\t"
        "vbroadcastss 32(%[x]), %%ymm11\n\t"
        "vbroadcastss (%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 32(%[w])\n\t"
        "vbroadcastss 32(%[y]), %%ymm12\n\t"
        "vbroadcastss 4(%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 64(%[w])\n\t"
        "vbroadcastss 36(%[y]), %%ymm13\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vmovdqa (%[a]), %%ymm0\n\t"
        "vmovdqa 32(%[a]), %%ymm1\n\t"
        "vmovdqa (%[a],%[h],2), %%ymm2\n\t"
        "vmovdqa 32(%[a],%[h],2), %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm4\n\t"
        "vpaddd (%[a],%[h]), %%ymm0, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm5\n\t"
        "vpsubd (%[a],%[h]), %%ymm4, %%ymm4\n\t"
        "vpaddd 32(%[a],%[h]), %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm7\n\t"
        "vpsubd 32(%[a],%[h]), %%ymm5, %%ymm5\n\t"
        "vpsrlq $32, %%ymm4, %%ymm8\n\t"
        "vpmuludq %%ymm12, %%ymm4, %%ymm9\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm10\n\t"
        "vpsubd (%[a],%[h3]), %%ymm7, %%ymm7\n\t"
        "vpmuludq %%ymm12, %%ymm8, %%ymm8\n\t"
        "vpmulld 32(%[w]), %%ymm4, %%ymm4\n\t"
        "vpsubd 32(%[a],%[h3]), %%ymm10, %%ymm10\n\t"
        "vpaddd (%[a],%[h3]), %%ymm2, %%ymm2\n\t"
        "vpminud %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpsrlq $32, %%ymm5, %%ymm0\n\t"
        "vpmuludq %%ymm12, %%ymm0, %%ymm0\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpaddd 32(%[a],%[h3]), %%ymm3, %%ymm3\n\t"
        "vpblendd $170, %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpmuludq %%ymm12, %%ymm5, %%ymm9\n\t"
        "vpmulld 32(%[w]), %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpblendd $170, %%ymm0, %%ymm9, %%ymm0\n\t"
        "vpsubd %%ymm8, %%ymm4, %%ymm8\n\t"
        "vpsrlq $32, %%ymm7, %%ymm4\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm4, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm0, %%ymm0\n\t"
        "vpmulld 64(%[w]), %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpblendd $170, %%ymm4, %%ymm9, %%ymm4\n\t"
        "vpsubd %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpsrlq $32, %%ymm10, %%ymm5\n\t"
        "vpmuludq %%ymm13, %%ymm10, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpmulld 64(%[w]), %%ymm10, %%ymm10\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpblendd $170, %%ymm5, %%ymm9, %%ymm5\n\t"
        "vpsubd %%ymm4, %%ymm7, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpminud %%ymm7, %%ymm1, %%ymm7\n\t"
        "vpminud %%ymm9, %%ymm2, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm6, %%ymm1\n\t"
        "vpminud %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm3\n\t"
        "vpaddd %%ymm9, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm9, %%ymm1, %%ymm9\n\t"
        "vpsubd %%ymm2, %%ymm3, %%ymm3\n\t"
        "vpaddd %%ymm2, %%ymm7, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm7\n\t"
        "vpsubd %%ymm5, %%ymm10, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm10\n\t"
        "vpsubd %%ymm4, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm9, %%ymm1\n\t"
        "vpsubd %%ymm5, %%ymm10, %%ymm10\n\t"
        "vpmuludq %%ymm11, %%ymm1, %%ymm1\n\t"
        "vpaddd %%ymm4, %%ymm8, %%ymm4\n\t"
        "vpaddd %%ymm5, %%ymm0, %%ymm5\n\t"
        "vpmuludq %%ymm11, %%ymm9, %%ymm0\n\t"
        "vpsrlq $32, %%ymm7, %%ymm8\n\t"
        "vpmulld (%[w]), %%ymm9, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm1, %%ymm0, %%ymm1\n\t"
        "vpmuludq %%ymm11, %%ymm7, %%ymm0\n\t"
        "vpmulld (%[w]), %%ymm7, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpsubd %%ymm1, %%ymm9, %%ymm1\n\t"
        "vpsrlq $32, %%ymm3, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm3, %%ymm0\n\t"
        "vpmuludq %%ymm11, %%ymm9, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vmovdqa %%ymm1, (%[a],%[h],2)\n\t"
        "vpsrlq $32, %%ymm10, %%ymm1\n\t"
        "vpmuludq %%ymm11, %%ymm1, %%ymm1\n\t"
        "vpmulld (%[w]), %%ymm3, %%ymm3\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpsubd %%ymm8, %%ymm7, %%ymm8\n\t"
        "vpmuludq %%ymm11, %%ymm10, %%ymm7\n\t"
        "vpmulld (%[w]), %%ymm10, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm0\n\t"
        "vmovdqa %%ymm8, (%[a],%[h3])\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm8\n\t"
        "vpminud %%ymm0, %%ymm6, %%ymm0\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm6\n\t"
        "vpminud %%ymm8, %%ymm4, %%ymm8\n\t"
        "vmovdqa %%ymm0, (%[a])\n\t"
        "vpblendd $170, %%ymm1, %%ymm7, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm7\n\t"
        "vpminud %%ymm6, %%ymm2, %%ymm6\n\t"
        "vpsubd %%ymm9, %%ymm3, %%ymm9\n\t"
        "vmovdqa %%ymm8, (%[a],%[h])\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpminud %%ymm7, %%ymm5, %%ymm7\n\t"
        "vmovdqa %%ymm6, 32(%[a])\n\t"
        "vmovdqa %%ymm7, 32(%[a],%[h])\n\t"
        "vmovdqa %%ymm9, 32(%[a],%[h],2)\n\t"
        "vpsubd %%ymm1, %%ymm10, %%ymm1\n\t"
        "vmovdqa %%ymm1, 32(%[a],%[h3])\n\t"
        "add $64, %[a]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a)
        : [end] "r"(end), [h] "r"(32 * h), [h3] "r"(96 * h), [y] "r"(y), [x] "r"(x), [w] "r"(w), [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// forward() for group 0 (x = y = 1); z = y[1]: pass the table start. h even.
inline void forward_identity(Vec* a, std::size_t h, const std::uint32_t* y) {
    Vec* const end = a + h;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss 4(%[y]), %%ymm12\n\t"
        "vbroadcastss 36(%[y]), %%ymm13\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vmovdqa (%[a],%[h]), %%ymm0\n\t"
        "vmovdqa 32(%[a],%[h]), %%ymm1\n\t"
        "vmovdqa (%[a],%[h3]), %%ymm2\n\t"
        "vmovdqa 32(%[a],%[h3]), %%ymm3\n\t"
        "vmovdqa (%[a]), %%ymm4\n\t"
        "vmovdqa (%[a],%[h],2), %%ymm5\n\t"
        "vmovdqa 32(%[a]), %%ymm6\n\t"
        "vmovdqa 32(%[a],%[h],2), %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm9\n\t"
        "vpminud %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm0\n\t"
        "vpminud %%ymm9, %%ymm1, %%ymm9\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm10\n\t"
        "vpminud %%ymm0, %%ymm2, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm2\n\t"
        "vpminud %%ymm10, %%ymm3, %%ymm10\n\t"
        "vpsubd %%ymm0, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm3\n\t"
        "vpaddd %%ymm0, %%ymm8, %%ymm0\n\t"
        "vpsubd %%ymm10, %%ymm2, %%ymm2\n\t"
        "vpsrlq $32, %%ymm1, %%ymm8\n\t"
        "vpmuludq %%ymm13, %%ymm1, %%ymm11\n\t"
        "vpminud %%ymm3, %%ymm4, %%ymm3\n\t"
        "vpsrlq $32, %%ymm2, %%ymm4\n\t"
        "vpmuludq %%ymm13, %%ymm8, %%ymm8\n\t"
        "vpmulld %%ymm12, %%ymm1, %%ymm1\n\t"
        "vpaddd %%ymm10, %%ymm9, %%ymm10\n\t"
        "vpmuludq %%ymm13, %%ymm2, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm4, %%ymm4\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpmulld %%ymm12, %%ymm2, %%ymm2\n\t"
        "vpblendd $170, %%ymm8, %%ymm11, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm11\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpminud %%ymm11, %%ymm5, %%ymm11\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm5\n\t"
        "vpminud %%ymm5, %%ymm6, %%ymm5\n\t"
        "vpblendd $170, %%ymm4, %%ymm9, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm9\n\t"
        "vpaddd %%ymm11, %%ymm3, %%ymm6\n\t"
        "vpminud %%ymm9, %%ymm7, %%ymm9\n\t"
        "vpsubd %%ymm11, %%ymm3, %%ymm11\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm3\n\t"
        "vpaddd %%ymm9, %%ymm5, %%ymm7\n\t"
        "vpsubd %%ymm9, %%ymm5, %%ymm9\n\t"
        "vpaddd %%ymm14, %%ymm11, %%ymm5\n\t"
        "vpminud %%ymm3, %%ymm6, %%ymm3\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm6\n\t"
        "vpminud %%ymm5, %%ymm11, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm11\n\t"
        "vpsubd %%ymm8, %%ymm1, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm1\n\t"
        "vpminud %%ymm6, %%ymm7, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm7\n\t"
        "vpminud %%ymm11, %%ymm0, %%ymm11\n\t"
        "vpminud %%ymm1, %%ymm9, %%ymm1\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm9\n\t"
        "vpaddd %%ymm14, %%ymm5, %%ymm0\n\t"
        "vpminud %%ymm7, %%ymm10, %%ymm7\n\t"
        "vpsubd %%ymm4, %%ymm2, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm6, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm10\n\t"
        "vpaddd %%ymm11, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm11, %%ymm9, %%ymm11\n\t"
        "vpaddd %%ymm8, %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpaddd %%ymm7, %%ymm6, %%ymm6\n\t"
        "vmovdqa %%ymm3, (%[a])\n\t"
        "vpsubd %%ymm7, %%ymm2, %%ymm7\n\t"
        "vpaddd %%ymm4, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm4, %%ymm10, %%ymm4\n\t"
        "vmovdqa %%ymm11, (%[a],%[h])\n\t"
        "vmovdqa %%ymm5, (%[a],%[h],2)\n\t"
        "vmovdqa %%ymm8, (%[a],%[h3])\n\t"
        "vmovdqa %%ymm6, 32(%[a])\n\t"
        "vmovdqa %%ymm7, 32(%[a],%[h])\n\t"
        "vmovdqa %%ymm1, 32(%[a],%[h],2)\n\t"
        "vmovdqa %%ymm4, 32(%[a],%[h3])\n\t"
        "add $64, %[a]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a)
        : [end] "r"(end), [h] "r"(32 * h), [h3] "r"(96 * h), [y] "r"(y), [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// inverse() for group 0; z = y[1]: pass the inverse table start. h even.
inline void inverse_identity(Vec* a, std::size_t h, const std::uint32_t* y) {
    Vec* const end = a + h;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss 4(%[y]), %%ymm12\n\t"
        "vbroadcastss 36(%[y]), %%ymm13\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vmovdqa (%[a],%[h],2), %%ymm0\n\t"
        "vmovdqa 32(%[a],%[h],2), %%ymm1\n\t"
        "vmovdqa (%[a]), %%ymm2\n\t"
        "vmovdqa 32(%[a]), %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm4\n\t"
        "vpaddd (%[a],%[h3]), %%ymm0, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm5\n\t"
        "vpsubd (%[a],%[h3]), %%ymm4, %%ymm4\n\t"
        "vpaddd 32(%[a],%[h3]), %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm6\n\t"
        "vpsubd 32(%[a],%[h3]), %%ymm5, %%ymm5\n\t"
        "vpsrlq $32, %%ymm4, %%ymm7\n\t"
        "vpmuludq %%ymm13, %%ymm4, %%ymm8\n\t"
        "vpmulld %%ymm12, %%ymm4, %%ymm4\n\t"
        "vpsrlq $32, %%ymm5, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm5, %%ymm10\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm7\n\t"
        "vpaddd (%[a],%[h]), %%ymm2, %%ymm11\n\t"
        "vpmuludq %%ymm13, %%ymm9, %%ymm9\n\t"
        "vpmulld %%ymm12, %%ymm5, %%ymm5\n\t"
        "vpsubd (%[a],%[h]), %%ymm2, %%ymm2\n\t"
        "vpminud %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vpaddd 32(%[a],%[h]), %%ymm3, %%ymm0\n\t"
        "vpsubd 32(%[a],%[h]), %%ymm3, %%ymm3\n\t"
        "vpsrlq $32, %%ymm10, %%ymm10\n\t"
        "vpblendd $170, %%ymm7, %%ymm8, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm8\n\t"
        "vpblendd $170, %%ymm9, %%ymm10, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpminud %%ymm8, %%ymm11, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm11\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm10\n\t"
        "vpminud %%ymm11, %%ymm2, %%ymm11\n\t"
        "vpaddd %%ymm6, %%ymm8, %%ymm2\n\t"
        "vpminud %%ymm10, %%ymm0, %%ymm10\n\t"
        "vpsubd %%ymm6, %%ymm8, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm0\n\t"
        "vpsubd %%ymm7, %%ymm4, %%ymm7\n\t"
        "vpminud %%ymm8, %%ymm1, %%ymm8\n\t"
        "vpminud %%ymm0, %%ymm3, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm3\n\t"
        "vpsubd %%ymm9, %%ymm5, %%ymm9\n\t"
        "vpaddd %%ymm7, %%ymm11, %%ymm5\n\t"
        "vpsubd %%ymm7, %%ymm11, %%ymm7\n\t"
        "vpaddd %%ymm8, %%ymm10, %%ymm11\n\t"
        "vpaddd %%ymm9, %%ymm0, %%ymm1\n\t"
        "vpsubd %%ymm8, %%ymm10, %%ymm8\n\t"
        "vpsubd %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm6, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm4\n\t"
        "vpminud %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpminud %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm2\n\t"
        "vpminud %%ymm10, %%ymm6, %%ymm10\n\t"
        "vpminud %%ymm4, %%ymm7, %%ymm4\n\t"
        "vmovdqa %%ymm3, (%[a])\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm7\n\t"
        "vpminud %%ymm5, %%ymm11, %%ymm5\n\t"
        "vpminud %%ymm2, %%ymm1, %%ymm2\n\t"
        "vmovdqa %%ymm0, (%[a],%[h])\n\t"
        "vpminud %%ymm3, %%ymm8, %%ymm3\n\t"
        "vpminud %%ymm7, %%ymm9, %%ymm7\n\t"
        "vmovdqa %%ymm10, (%[a],%[h],2)\n\t"
        "vmovdqa %%ymm4, (%[a],%[h3])\n\t"
        "vmovdqa %%ymm5, 32(%[a])\n\t"
        "vmovdqa %%ymm2, 32(%[a],%[h])\n\t"
        "vmovdqa %%ymm3, 32(%[a],%[h],2)\n\t"
        "vmovdqa %%ymm7, 32(%[a],%[h3])\n\t"
        "add $64, %[a]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a)
        : [end] "r"(end), [h] "r"(32 * h), [h3] "r"(96 * h), [y] "r"(y), [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// Last radix-2 layer and scale: a[j], a[j + h] < 2P become canonical s (a[j] + a[j + h])
// and s (a[j] - a[j + h]); s = y[1], its quotient y[9]. h even.
inline void scale_radix2(Vec* a, std::size_t h, const std::uint32_t* y) {
    Vec* const end = a + h;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss 4(%[y]), %%ymm12\n\t"
        "vbroadcastss 36(%[y]), %%ymm13\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vmovdqa (%[a]), %%ymm0\n\t"
        "vmovdqa 32(%[a]), %%ymm1\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm2\n\t"
        "vpaddd (%[a],%[h]), %%ymm0, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm3\n\t"
        "vpsubd (%[a],%[h]), %%ymm2, %%ymm2\n\t"
        "vpaddd 32(%[a],%[h]), %%ymm1, %%ymm1\n\t"
        "vpsrlq $32, %%ymm0, %%ymm4\n\t"
        "vpsubd 32(%[a],%[h]), %%ymm3, %%ymm3\n\t"
        "vpmuludq %%ymm13, %%ymm0, %%ymm5\n\t"
        "vpsrlq $32, %%ymm2, %%ymm6\n\t"
        "vpmuludq %%ymm13, %%ymm2, %%ymm7\n\t"
        "vpsrlq $32, %%ymm1, %%ymm8\n\t"
        "vpmuludq %%ymm13, %%ymm1, %%ymm9\n\t"
        "vpsrlq $32, %%ymm3, %%ymm10\n\t"
        "vpmuludq %%ymm13, %%ymm3, %%ymm11\n\t"
        "vpmuludq %%ymm13, %%ymm4, %%ymm4\n\t"
        "vpmuludq %%ymm13, %%ymm6, %%ymm6\n\t"
        "vpmuludq %%ymm13, %%ymm8, %%ymm8\n\t"
        "vpmuludq %%ymm13, %%ymm10, %%ymm10\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpmulld %%ymm12, %%ymm0, %%ymm0\n\t"
        "vpmulld %%ymm12, %%ymm2, %%ymm2\n\t"
        "vpblendd $170, %%ymm4, %%ymm5, %%ymm4\n\t"
        "vpblendd $170, %%ymm6, %%ymm7, %%ymm6\n\t"
        "vpmulld %%ymm12, %%ymm1, %%ymm1\n\t"
        "vpmulld %%ymm12, %%ymm3, %%ymm3\n\t"
        "vpblendd $170, %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpblendd $170, %%ymm10, %%ymm11, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm4, %%ymm0, %%ymm4\n\t"
        "vpsubd %%ymm6, %%ymm2, %%ymm6\n\t"
        "vpsubd %%ymm8, %%ymm1, %%ymm8\n\t"
        "vpsubd %%ymm10, %%ymm3, %%ymm10\n\t"
        "vpsubd %%ymm15, %%ymm4, %%ymm3\n\t"
        "vpsubd %%ymm15, %%ymm6, %%ymm1\n\t"
        "vpsubd %%ymm15, %%ymm8, %%ymm2\n\t"
        "vpsubd %%ymm15, %%ymm10, %%ymm0\n\t"
        "vpminud %%ymm3, %%ymm4, %%ymm3\n\t"
        "vpminud %%ymm1, %%ymm6, %%ymm1\n\t"
        "vpminud %%ymm2, %%ymm8, %%ymm2\n\t"
        "vpminud %%ymm0, %%ymm10, %%ymm0\n\t"
        "vmovdqa %%ymm3, (%[a])\n\t"
        "vmovdqa %%ymm1, (%[a],%[h])\n\t"
        "vmovdqa %%ymm2, 32(%[a])\n\t"
        "vmovdqa %%ymm0, 32(%[a],%[h])\n\t"
        "add $64, %[a]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a)
        : [end] "r"(end), [h] "r"(32 * h), [h3] "r"(96 * h), [y] "r"(y), [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// Bottom stage: a batch of four vectors is a radix-4 group with h = 1; each output vector
// v_t is a leaf, a polynomial mod x^8 - w_t. buf, cur: leaf buffers (384 bytes, 64-byte
// aligned); w: the four leaf weights, then their quotients.

// Forward half of the bottom stage for the batch at a, b; fills buf.
inline void bottom_first(const void* a, const void* b, void* buf, const void* x, const void* y, const void* w) {
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vpbroadcastd %[NI], %%ymm13\n\t"
        "vmovdqa 32(%[a]), %%ymm0\n\t"
        "vbroadcastss 32(%[x]), %%ymm1\n\t"
        "vbroadcastss 32(%[x]), %%ymm2\n\t"
        "vbroadcastss (%[x]), %%ymm3\n\t"
        "vmovdqa (%[a]), %%ymm4\n\t"
        "vbroadcastss 32(%[x]), %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm6\n\t"
        "vbroadcastss 32(%[x]), %%ymm7\n\t"
        "vpmuludq 64(%[a]), %%ymm1, %%ymm1\n\t"
        "vpminud %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpmuludq 68(%[a]), %%ymm2, %%ymm2\n\t"
        "vpmulld 64(%[a]), %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm0\n\t"
        "vbroadcastss (%[x]), %%ymm8\n\t"
        "vpmuludq 96(%[a]), %%ymm5, %%ymm5\n\t"
        "vpminud %%ymm0, %%ymm4, %%ymm0\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpmuludq 100(%[a]), %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm6, %%ymm3\n\t"
        "vpaddd %%ymm2, %%ymm0, %%ymm1\n\t"
        "vpsubd %%ymm2, %%ymm0, %%ymm2\n\t"
        "vbroadcastss 32(%[y]), %%ymm0\n\t"
        "vpmulld 96(%[a]), %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 32(%[y]), %%ymm10\n\t"
        "vpblendd $170, %%ymm7, %%ymm5, %%ymm7\n\t"
        "vpminud %%ymm4, %%ymm1, %%ymm4\n\t"
        "vpminud %%ymm9, %%ymm2, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vbroadcastss (%[y]), %%ymm2\n\t"
        "vpsubd %%ymm7, %%ymm8, %%ymm7\n\t"
        "vbroadcastss 36(%[y]), %%ymm8\n\t"
        "vpaddd %%ymm7, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm7, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 36(%[y]), %%ymm3\n\t"
        "vpsrlq $32, %%ymm6, %%ymm1\n\t"
        "vpsrlq $32, %%ymm7, %%ymm5\n\t"
        "vbroadcastss 4(%[y]), %%ymm11\n\t"
        "vpmuludq %%ymm0, %%ymm6, %%ymm0\n\t"
        "vpmuludq %%ymm10, %%ymm1, %%ymm10\n\t"
        "vpmulld %%ymm2, %%ymm6, %%ymm2\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm10, %%ymm0, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm4, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpmuludq %%ymm8, %%ymm7, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm6\n\t"
        "vpmuludq %%ymm3, %%ymm5, %%ymm3\n\t"
        "vpmulld %%ymm11, %%ymm7, %%ymm11\n\t"
        "vpsubd %%ymm10, %%ymm2, %%ymm10\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vpaddd %%ymm10, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm10, %%ymm0, %%ymm10\n\t"
        "vpblendd $170, %%ymm3, %%ymm8, %%ymm3\n\t"
        "vbroadcastss 16(%[w]), %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vbroadcastss 16(%[w]), %%ymm2\n\t"
        "vpminud %%ymm0, %%ymm4, %%ymm0\n\t"
        "vbroadcastss (%[w]), %%ymm4\n\t"
        "vpsubd %%ymm15, %%ymm0, %%ymm7\n\t"
        "vpminud %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpsubd %%ymm3, %%ymm11, %%ymm3\n\t"
        "vpsrlq $32, %%ymm7, %%ymm11\n\t"
        "vmovdqa %%ymm7, 32(%[buf])\n\t"
        "vpaddd %%ymm3, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm3, %%ymm6, %%ymm3\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm6\n\t"
        "vpminud %%ymm6, %%ymm10, %%ymm6\n\t"
        "vpsubd %%ymm15, %%ymm6, %%ymm10\n\t"
        "vpmuludq %%ymm8, %%ymm7, %%ymm8\n\t"
        "vpminud %%ymm10, %%ymm6, %%ymm10\n\t"
        "vpmuludq %%ymm2, %%ymm11, %%ymm2\n\t"
        "vbroadcastss 20(%[w]), %%ymm11\n\t"
        "vpsrlq $32, %%ymm10, %%ymm6\n\t"
        "vpmulld %%ymm4, %%ymm7, %%ymm4\n\t"
        "vmovdqa %%ymm10, 96(%[buf])\n\t"
        "vbroadcastss 20(%[w]), %%ymm7\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vbroadcastss 4(%[w]), %%ymm0\n\t"
        "vpblendd $170, %%ymm2, %%ymm8, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm2, %%ymm4, %%ymm2\n\t"
        "vpsubd %%ymm15, %%ymm2, %%ymm4\n\t"
        "vpmuludq %%ymm11, %%ymm10, %%ymm11\n\t"
        "vpminud %%ymm4, %%ymm2, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm2\n\t"
        "vpmuludq %%ymm7, %%ymm6, %%ymm7\n\t"
        "vmovdqa %%ymm4, (%[buf])\n\t"
        "vpminud %%ymm2, %%ymm9, %%ymm2\n\t"
        "vpmulld %%ymm0, %%ymm10, %%ymm0\n\t"
        "vbroadcastss 24(%[w]), %%ymm10\n\t"
        "vpsubd %%ymm15, %%ymm2, %%ymm9\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vbroadcastss 24(%[w]), %%ymm4\n\t"
        "vpminud %%ymm9, %%ymm2, %%ymm9\n\t"
        "vpblendd $170, %%ymm7, %%ymm11, %%ymm7\n\t"
        "vbroadcastss 8(%[w]), %%ymm11\n\t"
        "vpsrlq $32, %%ymm9, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vmovdqa %%ymm9, 160(%[buf])\n\t"
        "vpsubd %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpsubd %%ymm15, %%ymm7, %%ymm0\n\t"
        "vpminud %%ymm0, %%ymm7, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm7\n\t"
        "vpmuludq %%ymm10, %%ymm9, %%ymm10\n\t"
        "vmovdqa %%ymm0, 64(%[buf])\n\t"
        "vpminud %%ymm7, %%ymm3, %%ymm7\n\t"
        "vpmuludq %%ymm4, %%ymm2, %%ymm4\n\t"
        "vpsubd %%ymm15, %%ymm7, %%ymm2\n\t"
        "vpmulld %%ymm11, %%ymm9, %%ymm11\n\t"
        "vbroadcastss 28(%[w]), %%ymm9\n\t"
        "vpminud %%ymm2, %%ymm7, %%ymm2\n\t"
        "vpsrlq $32, %%ymm10, %%ymm10\n\t"
        "vbroadcastss 28(%[w]), %%ymm7\n\t"
        "vpsrlq $32, %%ymm2, %%ymm3\n\t"
        "vpblendd $170, %%ymm4, %%ymm10, %%ymm4\n\t"
        "vmovdqa %%ymm2, 224(%[buf])\n\t"
        "vbroadcastss 12(%[w]), %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm4, %%ymm11, %%ymm4\n\t"
        "vpsubd %%ymm15, %%ymm4, %%ymm11\n\t"
        "vpminud %%ymm11, %%ymm4, %%ymm11\n\t"
        "vmovdqa (%[b]), %%ymm4\n\t"
        "vpmuludq %%ymm9, %%ymm2, %%ymm9\n\t"
        "vmovdqa %%ymm11, 128(%[buf])\n\t"
        "vmovdqa 32(%[b]), %%ymm11\n\t"
        "vpmuludq %%ymm7, %%ymm3, %%ymm7\n\t"
        "vpmulld %%ymm10, %%ymm2, %%ymm10\n\t"
        "vbroadcastss 32(%[x]), %%ymm2\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vbroadcastss 32(%[x]), %%ymm3\n\t"
        "vpblendd $170, %%ymm7, %%ymm9, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm9\n\t"
        "vpsubd %%ymm7, %%ymm10, %%ymm7\n\t"
        "vbroadcastss (%[x]), %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm0\n\t"
        "vpminud %%ymm9, %%ymm4, %%ymm9\n\t"
        "vpsubd %%ymm15, %%ymm7, %%ymm4\n\t"
        "vbroadcastss 32(%[x]), %%ymm6\n\t"
        "vpminud %%ymm0, %%ymm11, %%ymm0\n\t"
        "vpminud %%ymm4, %%ymm7, %%ymm4\n\t"
        "vbroadcastss 32(%[x]), %%ymm7\n\t"
        "vpmuludq 64(%[b]), %%ymm2, %%ymm2\n\t"
        "vmovdqa %%ymm4, 192(%[buf])\n\t"
        "vbroadcastss (%[x]), %%ymm4\n\t"
        "vpmuludq 68(%[b]), %%ymm3, %%ymm3\n\t"
        "vpsrlq $32, %%ymm2, %%ymm2\n\t"
        "vpblendd $170, %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpmulld 64(%[b]), %%ymm10, %%ymm10\n\t"
        "vpmuludq 96(%[b]), %%ymm6, %%ymm6\n\t"
        "vpmuludq 100(%[b]), %%ymm7, %%ymm7\n\t"
        "vpmulld 96(%[b]), %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm3, %%ymm10, %%ymm3\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm10\n\t"
        "vpaddd %%ymm3, %%ymm9, %%ymm2\n\t"
        "vpsubd %%ymm3, %%ymm9, %%ymm3\n\t"
        "vbroadcastss 32(%[y]), %%ymm9\n\t"
        "vpblendd $170, %%ymm7, %%ymm6, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 32(%[y]), %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpminud %%ymm6, %%ymm2, %%ymm6\n\t"
        "vpminud %%ymm11, %%ymm3, %%ymm11\n\t"
        "vbroadcastss (%[y]), %%ymm3\n\t"
        "vpsubd %%ymm7, %%ymm4, %%ymm7\n\t"
        "vbroadcastss 36(%[y]), %%ymm4\n\t"
        "vpaddd %%ymm7, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm7, %%ymm10, %%ymm7\n\t"
        "vbroadcastss 36(%[y]), %%ymm10\n\t"
        "vpsrlq $32, %%ymm0, %%ymm2\n\t"
        "vpsrlq $32, %%ymm7, %%ymm5\n\t"
        "vbroadcastss 4(%[y]), %%ymm1\n\t"
        "vpmuludq %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpmuludq %%ymm8, %%ymm2, %%ymm8\n\t"
        "vpmulld %%ymm3, %%ymm0, %%ymm3\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpblendd $170, %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm6, %%ymm9\n\t"
        "vpmuludq %%ymm4, %%ymm7, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpmuludq %%ymm10, %%ymm5, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm11, %%ymm5\n\t"
        "vpmulld %%ymm1, %%ymm7, %%ymm1\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm8, %%ymm3, %%ymm8\n\t"
        "vpblendd $170, %%ymm10, %%ymm4, %%ymm10\n\t"
        "vpaddd %%ymm8, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm8, %%ymm4\n\t"
        "vpminud %%ymm9, %%ymm6, %%ymm9\n\t"
        "vpminud %%ymm4, %%ymm8, %%ymm4\n\t"
        "vpsubd %%ymm15, %%ymm9, %%ymm8\n\t"
        "vpsubd %%ymm15, %%ymm4, %%ymm6\n\t"
        "vpsubd %%ymm10, %%ymm1, %%ymm10\n\t"
        "vpminud %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpminud %%ymm6, %%ymm4, %%ymm6\n\t"
        "vpaddd %%ymm10, %%ymm11, %%ymm11\n\t"
        "vpsubd %%ymm10, %%ymm5, %%ymm10\n\t"
        "vmovdqa %%ymm8, 256(%[buf])\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm5\n\t"
        "vmovdqa %%ymm6, 288(%[buf])\n\t"
        "vpminud %%ymm8, %%ymm11, %%ymm8\n\t"
        "vpminud %%ymm5, %%ymm10, %%ymm5\n\t"
        "vpsubd %%ymm15, %%ymm8, %%ymm10\n\t"
        "vpsubd %%ymm15, %%ymm5, %%ymm11\n\t"
        "vpminud %%ymm10, %%ymm8, %%ymm10\n\t"
        "vpminud %%ymm11, %%ymm5, %%ymm11\n\t"
        "vmovdqa %%ymm10, 320(%[buf])\n\t"
        "vmovdqa %%ymm11, 352(%[buf])\n\t"
        :
        : [a] "r"(a), [b] "r"(b), [buf] "r"(buf), [x] "r"(x), [y] "r"(y), [w] "r"(w),
          [P] "m"(kP), [P2] "m"(k2P), [NI] "m"(kNI)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory");
}

// Leaf products from cur and the inverse butterfly; writes the batch at out.
inline void bottom_last(void* out, const void* cur, const void* ix, const void* iy) {
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vpbroadcastd %[NI], %%ymm13\n\t"
        "vbroadcastss 256(%[cur]), %%ymm0\n\t"
        "vmovdqu 28(%[cur]), %%ymm1\n\t"
        "vbroadcastss 264(%[cur]), %%ymm2\n\t"
        "vmovdqa 32(%[cur]), %%ymm3\n\t"
        "vbroadcastss 260(%[cur]), %%ymm4\n\t"
        "vmovdqu 36(%[cur]), %%ymm5\n\t"
        "vbroadcastss 264(%[cur]), %%ymm6\n\t"
        "vmovdqu 24(%[cur]), %%ymm7\n\t"
        "vbroadcastss 256(%[cur]), %%ymm8\n\t"
        "vbroadcastss 260(%[cur]), %%ymm9\n\t"
        "vbroadcastss 268(%[cur]), %%ymm10\n\t"
        "vpmuludq %%ymm0, %%ymm3, %%ymm0\n\t"
        "vpmuludq %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpmuludq %%ymm4, %%ymm1, %%ymm4\n\t"
        "vmovdqu 20(%[cur]), %%ymm1\n\t"
        "vpmuludq %%ymm6, %%ymm7, %%ymm6\n\t"
        "vbroadcastss 268(%[cur]), %%ymm11\n\t"
        "vpmuludq %%ymm8, %%ymm5, %%ymm8\n\t"
        "vpmuludq %%ymm9, %%ymm3, %%ymm9\n\t"
        "vbroadcastss 272(%[cur]), %%ymm3\n\t"
        "vpaddq %%ymm4, %%ymm0, %%ymm4\n\t"
        "vpmuludq %%ymm10, %%ymm7, %%ymm10\n\t"
        "vmovdqu 16(%[cur]), %%ymm7\n\t"
        "vbroadcastss 272(%[cur]), %%ymm0\n\t"
        "vbroadcastss 276(%[cur]), %%ymm5\n\t"
        "vpaddq %%ymm6, %%ymm4, %%ymm6\n\t"
        "vpaddq %%ymm9, %%ymm8, %%ymm9\n\t"
        "vmovdqu 12(%[cur]), %%ymm8\n\t"
        "vpaddq %%ymm2, %%ymm9, %%ymm2\n\t"
        "vbroadcastss 276(%[cur]), %%ymm9\n\t"
        "vpaddq %%ymm10, %%ymm2, %%ymm10\n\t"
        "vbroadcastss 280(%[cur]), %%ymm2\n\t"
        "vpmuludq %%ymm11, %%ymm1, %%ymm11\n\t"
        "vpmuludq %%ymm3, %%ymm1, %%ymm3\n\t"
        "vmovdqu 8(%[cur]), %%ymm1\n\t"
        "vbroadcastss 280(%[cur]), %%ymm4\n\t"
        "vpmuludq %%ymm0, %%ymm7, %%ymm0\n\t"
        "vpaddq %%ymm11, %%ymm6, %%ymm11\n\t"
        "vpmuludq %%ymm5, %%ymm7, %%ymm5\n\t"
        "vbroadcastss 284(%[cur]), %%ymm7\n\t"
        "vpaddq %%ymm3, %%ymm10, %%ymm3\n\t"
        "vbroadcastss 284(%[cur]), %%ymm10\n\t"
        "vmovdqu 4(%[cur]), %%ymm6\n\t"
        "vpmuludq %%ymm9, %%ymm8, %%ymm9\n\t"
        "vpmuludq %%ymm2, %%ymm8, %%ymm2\n\t"
        "vpaddq %%ymm0, %%ymm11, %%ymm0\n\t"
        "vpaddq %%ymm5, %%ymm3, %%ymm5\n\t"
        "vpaddq %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpaddq %%ymm2, %%ymm5, %%ymm2\n\t"
        "vpmuludq %%ymm4, %%ymm1, %%ymm4\n\t"
        "vpmuludq %%ymm7, %%ymm1, %%ymm7\n\t"
        "vpmuludq %%ymm10, %%ymm6, %%ymm10\n\t"
        "vpaddq %%ymm4, %%ymm9, %%ymm4\n\t"
        "vpaddq %%ymm7, %%ymm2, %%ymm7\n\t"
        "vmovdqu 100(%[cur]), %%ymm2\n\t"
        "vpaddq %%ymm10, %%ymm4, %%ymm10\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm4\n\t"
        "vbroadcastss 288(%[cur]), %%ymm9\n\t"
        "vmovdqa 96(%[cur]), %%ymm6\n\t"
        "vbroadcastss 288(%[cur]), %%ymm1\n\t"
        "vpmuludq %%ymm13, %%ymm10, %%ymm5\n\t"
        "vbroadcastss 292(%[cur]), %%ymm0\n\t"
        "vpmuludq %%ymm15, %%ymm4, %%ymm4\n\t"
        "vmovdqu 92(%[cur]), %%ymm3\n\t"
        "vbroadcastss 292(%[cur]), %%ymm11\n\t"
        "vpmuludq %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpaddq %%ymm4, %%ymm7, %%ymm4\n\t"
        "vbroadcastss 296(%[cur]), %%ymm7\n\t"
        "vpaddq %%ymm5, %%ymm10, %%ymm5\n\t"
        "vpmuludq %%ymm9, %%ymm2, %%ymm9\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vmovdqu 88(%[cur]), %%ymm2\n\t"
        "vpmuludq %%ymm1, %%ymm6, %%ymm1\n\t"
        "vpblendd $170, %%ymm4, %%ymm5, %%ymm4\n\t"
        "vbroadcastss 296(%[cur]), %%ymm5\n\t"
        "vbroadcastss 300(%[cur]), %%ymm10\n\t"
        "vpmuludq %%ymm0, %%ymm6, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm6\n\t"
        "vpminud %%ymm6, %%ymm4, %%ymm6\n\t"
        "vbroadcastss 300(%[cur]), %%ymm4\n\t"
        "vmovdqu 84(%[cur]), %%ymm8\n\t"
        "vpmuludq %%ymm11, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 304(%[cur]), %%ymm12\n\t"
        "vpaddq %%ymm0, %%ymm9, %%ymm0\n\t"
        "vpmuludq %%ymm7, %%ymm3, %%ymm7\n\t"
        "vmovdqu 80(%[cur]), %%ymm3\n\t"
        "vpaddq %%ymm11, %%ymm1, %%ymm11\n\t"
        "vbroadcastss 304(%[cur]), %%ymm1\n\t"
        "vbroadcastss 308(%[cur]), %%ymm9\n\t"
        "vpaddq %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpmuludq %%ymm5, %%ymm2, %%ymm5\n\t"
        "vpmuludq %%ymm10, %%ymm2, %%ymm10\n\t"
        "vpmuludq %%ymm4, %%ymm8, %%ymm4\n\t"
        "vbroadcastss 308(%[cur]), %%ymm2\n\t"
        "vmovdqu 76(%[cur]), %%ymm0\n\t"
        "vpmuludq %%ymm12, %%ymm8, %%ymm12\n\t"
        "vbroadcastss 312(%[cur]), %%ymm8\n\t"
        "vpaddq %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpaddq %%ymm5, %%ymm11, %%ymm5\n\t"
        "vpaddq %%ymm4, %%ymm5, %%ymm4\n\t"
        "vbroadcastss 312(%[cur]), %%ymm5\n\t"
        "vmovdqu 72(%[cur]), %%ymm11\n\t"
        "vpmuludq %%ymm1, %%ymm3, %%ymm1\n\t"
        "vpaddq %%ymm12, %%ymm10, %%ymm12\n\t"
        "vbroadcastss 316(%[cur]), %%ymm10\n\t"
        "vpmuludq %%ymm9, %%ymm3, %%ymm9\n\t"
        "vmovdqu 68(%[cur]), %%ymm3\n\t"
        "vbroadcastss 316(%[cur]), %%ymm7\n\t"
        "vpaddq %%ymm1, %%ymm4, %%ymm1\n\t"
        "vpmuludq %%ymm2, %%ymm0, %%ymm2\n\t"
        "vpaddq %%ymm9, %%ymm12, %%ymm9\n\t"
        "vpmuludq %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpmuludq %%ymm5, %%ymm11, %%ymm5\n\t"
        "vpaddq %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpmuludq %%ymm10, %%ymm11, %%ymm10\n\t"
        "vpaddq %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpmuludq %%ymm7, %%ymm3, %%ymm7\n\t"
        "vpaddq %%ymm5, %%ymm2, %%ymm5\n\t"
        "vpaddq %%ymm10, %%ymm8, %%ymm10\n\t"
        "vmovdqu 164(%[cur]), %%ymm8\n\t"
        "vpmuludq %%ymm13, %%ymm10, %%ymm2\n\t"
        "vbroadcastss 320(%[cur]), %%ymm3\n\t"
        "vpaddq %%ymm7, %%ymm5, %%ymm7\n\t"
        "vmovdqa 160(%[cur]), %%ymm5\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm9\n\t"
        "vbroadcastss 324(%[cur]), %%ymm11\n\t"
        "vbroadcastss 320(%[cur]), %%ymm1\n\t"
        "vpmuludq %%ymm15, %%ymm2, %%ymm2\n\t"
        "vmovdqu 156(%[cur]), %%ymm0\n\t"
        "vpmuludq %%ymm15, %%ymm9, %%ymm9\n\t"
        "vbroadcastss 324(%[cur]), %%ymm12\n\t"
        "vpaddq %%ymm2, %%ymm10, %%ymm2\n\t"
        "vbroadcastss 328(%[cur]), %%ymm10\n\t"
        "vpaddq %%ymm9, %%ymm7, %%ymm9\n\t"
        "vpmuludq %%ymm3, %%ymm8, %%ymm3\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vbroadcastss 328(%[cur]), %%ymm8\n\t"
        "vmovdqu 152(%[cur]), %%ymm7\n\t"
        "vpmuludq %%ymm1, %%ymm5, %%ymm1\n\t"
        "vpmuludq %%ymm11, %%ymm5, %%ymm11\n\t"
        "vpblendd $170, %%ymm2, %%ymm9, %%ymm2\n\t"
        "vbroadcastss 332(%[cur]), %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm5\n\t"
        "vpmuludq %%ymm12, %%ymm0, %%ymm12\n\t"
        "vpminud %%ymm5, %%ymm2, %%ymm5\n\t"
        "vmovdqu 148(%[cur]), %%ymm2\n\t"
        "vpaddq %%ymm11, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 332(%[cur]), %%ymm3\n\t"
        "vbroadcastss 336(%[cur]), %%ymm4\n\t"
        "vpmuludq %%ymm10, %%ymm0, %%ymm10\n\t"
        "vmovdqu 144(%[cur]), %%ymm0\n\t"
        "vpaddq %%ymm12, %%ymm1, %%ymm12\n\t"
        "vbroadcastss 336(%[cur]), %%ymm1\n\t"
        "vpmuludq %%ymm8, %%ymm7, %%ymm8\n\t"
        "vpaddq %%ymm10, %%ymm11, %%ymm10\n\t"
        "vbroadcastss 340(%[cur]), %%ymm11\n\t"
        "vpmuludq %%ymm9, %%ymm7, %%ymm9\n\t"
        "vmovdqu 140(%[cur]), %%ymm7\n\t"
        "vpaddq %%ymm8, %%ymm12, %%ymm8\n\t"
        "vbroadcastss 340(%[cur]), %%ymm12\n\t"
        "vpmuludq %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpmuludq %%ymm4, %%ymm2, %%ymm4\n\t"
        "vbroadcastss 344(%[cur]), %%ymm2\n\t"
        "vpaddq %%ymm9, %%ymm10, %%ymm9\n\t"
        "vmovdqu 136(%[cur]), %%ymm10\n\t"
        "vpmuludq %%ymm1, %%ymm0, %%ymm1\n\t"
        "vpaddq %%ymm3, %%ymm8, %%ymm3\n\t"
        "vpaddq %%ymm4, %%ymm9, %%ymm4\n\t"
        "vbroadcastss 344(%[cur]), %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm0, %%ymm11\n\t"
        "vbroadcastss 348(%[cur]), %%ymm0\n\t"
        "vpaddq %%ymm1, %%ymm3, %%ymm1\n\t"
        "vmovdqu 132(%[cur]), %%ymm3\n\t"
        "vbroadcastss 348(%[cur]), %%ymm8\n\t"
        "vpmuludq %%ymm12, %%ymm7, %%ymm12\n\t"
        "vpaddq %%ymm11, %%ymm4, %%ymm11\n\t"
        "vpmuludq %%ymm2, %%ymm7, %%ymm2\n\t"
        "vpaddq %%ymm12, %%ymm1, %%ymm12\n\t"
        "vpmuludq %%ymm9, %%ymm10, %%ymm9\n\t"
        "vpaddq %%ymm2, %%ymm11, %%ymm2\n\t"
        "vpmuludq %%ymm0, %%ymm10, %%ymm0\n\t"
        "vpmuludq %%ymm8, %%ymm3, %%ymm8\n\t"
        "vpaddq %%ymm9, %%ymm12, %%ymm9\n\t"
        "vpaddq %%ymm0, %%ymm2, %%ymm0\n\t"
        "vmovdqu 228(%[cur]), %%ymm2\n\t"
        "vpmuludq %%ymm13, %%ymm0, %%ymm12\n\t"
        "vbroadcastss 352(%[cur]), %%ymm3\n\t"
        "vpaddq %%ymm8, %%ymm9, %%ymm8\n\t"
        "vbroadcastss 352(%[cur]), %%ymm9\n\t"
        "vmovdqa 224(%[cur]), %%ymm10\n\t"
        "vbroadcastss 356(%[cur]), %%ymm11\n\t"
        "vpmuludq %%ymm13, %%ymm8, %%ymm1\n\t"
        "vpmuludq %%ymm15, %%ymm12, %%ymm12\n\t"
        "vmovdqu 220(%[cur]), %%ymm7\n\t"
        "vbroadcastss 356(%[cur]), %%ymm4\n\t"
        "vpmuludq %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpaddq %%ymm12, %%ymm0, %%ymm12\n\t"
        "vbroadcastss 360(%[cur]), %%ymm0\n\t"
        "vpmuludq %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpaddq %%ymm1, %%ymm8, %%ymm1\n\t"
        "vpmuludq %%ymm9, %%ymm10, %%ymm9\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vmovdqu 216(%[cur]), %%ymm8\n\t"
        "vpmuludq %%ymm11, %%ymm10, %%ymm11\n\t"
        "vpblendd $170, %%ymm12, %%ymm1, %%ymm12\n\t"
        "vbroadcastss 360(%[cur]), %%ymm1\n\t"
        "vbroadcastss 364(%[cur]), %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm12, %%ymm2\n\t"
        "vpmuludq %%ymm4, %%ymm7, %%ymm4\n\t"
        "vpminud %%ymm2, %%ymm12, %%ymm2\n\t"
        "vmovdqu 212(%[cur]), %%ymm12\n\t"
        "vpaddq %%ymm11, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 364(%[cur]), %%ymm3\n\t"
        "vpmuludq %%ymm0, %%ymm7, %%ymm0\n\t"
        "vbroadcastss 368(%[cur]), %%ymm7\n\t"
        "vpaddq %%ymm4, %%ymm9, %%ymm4\n\t"
        "vmovdqu 208(%[cur]), %%ymm9\n\t"
        "vpaddq %%ymm0, %%ymm11, %%ymm0\n\t"
        "vbroadcastss 368(%[cur]), %%ymm11\n\t"
        "vpmuludq %%ymm1, %%ymm8, %%ymm1\n\t"
        "vpmuludq %%ymm10, %%ymm8, %%ymm10\n\t"
        "vbroadcastss 372(%[cur]), %%ymm8\n\t"
        "vpmuludq %%ymm3, %%ymm12, %%ymm3\n\t"
        "vpaddq %%ymm1, %%ymm4, %%ymm1\n\t"
        "vbroadcastss 372(%[cur]), %%ymm4\n\t"
        "vpmuludq %%ymm7, %%ymm12, %%ymm7\n\t"
        "vpaddq %%ymm10, %%ymm0, %%ymm10\n\t"
        "vmovdqu 204(%[cur]), %%ymm0\n\t"
        "vmovdqu 200(%[cur]), %%ymm12\n\t"
        "vpaddq %%ymm3, %%ymm1, %%ymm3\n\t"
        "vbroadcastss 376(%[cur]), %%ymm1\n\t"
        "vpmuludq %%ymm11, %%ymm9, %%ymm11\n\t"
        "vpaddq %%ymm7, %%ymm10, %%ymm7\n\t"
        "vbroadcastss 376(%[cur]), %%ymm10\n\t"
        "vpmuludq %%ymm8, %%ymm9, %%ymm8\n\t"
        "vbroadcastss 380(%[cur]), %%ymm9\n\t"
        "vpaddq %%ymm11, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 380(%[cur]), %%ymm3\n\t"
        "vpmuludq %%ymm4, %%ymm0, %%ymm4\n\t"
        "vpaddq %%ymm8, %%ymm7, %%ymm8\n\t"
        "vmovdqu 196(%[cur]), %%ymm7\n\t"
        "vpmuludq %%ymm1, %%ymm12, %%ymm1\n\t"
        "vpmuludq %%ymm10, %%ymm0, %%ymm10\n\t"
        "vpaddq %%ymm4, %%ymm11, %%ymm4\n\t"
        "vpmuludq %%ymm9, %%ymm12, %%ymm9\n\t"
        "vpaddq %%ymm1, %%ymm4, %%ymm1\n\t"
        "vpaddq %%ymm10, %%ymm8, %%ymm10\n\t"
        "vpmuludq %%ymm3, %%ymm7, %%ymm3\n\t"
        "vpaddq %%ymm9, %%ymm10, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm9, %%ymm10\n\t"
        "vpaddd %%ymm5, %%ymm6, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm8\n\t"
        "vpaddq %%ymm3, %%ymm1, %%ymm3\n\t"
        "vpminud %%ymm8, %%ymm7, %%ymm8\n\t"
        "vpmuludq %%ymm13, %%ymm3, %%ymm7\n\t"
        "vpmuludq %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm5, %%ymm6, %%ymm5\n\t"
        "vpmuludq %%ymm15, %%ymm7, %%ymm7\n\t"
        "vbroadcastss 32(%[iy]), %%ymm6\n\t"
        "vpaddq %%ymm10, %%ymm9, %%ymm10\n\t"
        "vpsrlq $32, %%ymm5, %%ymm9\n\t"
        "vbroadcastss 32(%[iy]), %%ymm1\n\t"
        "vpaddq %%ymm7, %%ymm3, %%ymm7\n\t"
        "vbroadcastss (%[iy]), %%ymm3\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpblendd $170, %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm4\n\t"
        "vpminud %%ymm7, %%ymm10, %%ymm7\n\t"
        "vpmuludq %%ymm6, %%ymm5, %%ymm6\n\t"
        "vpsubd %%ymm7, %%ymm4, %%ymm4\n\t"
        "vpaddd %%ymm7, %%ymm2, %%ymm7\n\t"
        "vbroadcastss 36(%[iy]), %%ymm2\n\t"
        "vbroadcastss 36(%[iy]), %%ymm10\n\t"
        "vpmuludq %%ymm1, %%ymm9, %%ymm1\n\t"
        "vpsrlq $32, %%ymm4, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm12\n\t"
        "vpminud %%ymm12, %%ymm7, %%ymm12\n\t"
        "vbroadcastss 4(%[iy]), %%ymm7\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpblendd $170, %%ymm1, %%ymm6, %%ymm1\n\t"
        "vpmulld %%ymm3, %%ymm5, %%ymm3\n\t"
        "vpaddd %%ymm12, %%ymm8, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm6\n\t"
        "vpminud %%ymm6, %%ymm5, %%ymm6\n\t"
        "vmovdqa %%ymm6, (%[out])\n\t"
        "vpsubd %%ymm1, %%ymm3, %%ymm1\n\t"
        "vpmuludq %%ymm2, %%ymm4, %%ymm2\n\t"
        "vpmuludq %%ymm10, %%ymm9, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm8\n\t"
        "vbroadcastss 32(%[ix]), %%ymm9\n\t"
        "vpmulld %%ymm7, %%ymm4, %%ymm7\n\t"
        "vpsubd %%ymm12, %%ymm8, %%ymm12\n\t"
        "vbroadcastss 32(%[ix]), %%ymm8\n\t"
        "vpsrlq $32, %%ymm12, %%ymm4\n\t"
        "vpsrlq $32, %%ymm2, %%ymm2\n\t"
        "vpblendd $170, %%ymm10, %%ymm2, %%ymm10\n\t"
        "vbroadcastss (%[ix]), %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpmuludq %%ymm9, %%ymm12, %%ymm9\n\t"
        "vpaddd %%ymm10, %%ymm1, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm1\n\t"
        "vpmuludq %%ymm8, %%ymm4, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm4\n\t"
        "vbroadcastss 32(%[ix]), %%ymm3\n\t"
        "vpsubd %%ymm10, %%ymm1, %%ymm10\n\t"
        "vpminud %%ymm4, %%ymm7, %%ymm4\n\t"
        "vbroadcastss 32(%[ix]), %%ymm7\n\t"
        "vpsrlq $32, %%ymm10, %%ymm1\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpmulld %%ymm2, %%ymm12, %%ymm2\n\t"
        "vmovdqa %%ymm4, 32(%[out])\n\t"
        "vbroadcastss (%[ix]), %%ymm4\n\t"
        "vpblendd $170, %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm8, %%ymm2, %%ymm8\n\t"
        "vmovdqa %%ymm8, 64(%[out])\n\t"
        "vpmuludq %%ymm3, %%ymm10, %%ymm3\n\t"
        "vpmuludq %%ymm7, %%ymm1, %%ymm7\n\t"
        "vpmulld %%ymm4, %%ymm10, %%ymm4\n\t"
        "vpsrlq $32, %%ymm3, %%ymm3\n\t"
        "vpblendd $170, %%ymm7, %%ymm3, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm7, %%ymm4, %%ymm7\n\t"
        "vmovdqa %%ymm7, 96(%[out])\n\t"
        :
        : [out] "r"(out), [cur] "r"(cur), [ix] "r"(ix), [iy] "r"(iy),
          [P] "m"(kP), [P2] "m"(k2P), [NI] "m"(kNI)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory");
}

// last() for the current batch interleaved with first() for the next.
inline void bottom_both(const void* a, const void* b, void* buf, const void* x, const void* y, const void* w, void* out, const void* cur, const void* ix, const void* iy) {
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vpbroadcastd %[NI], %%ymm13\n\t"
        "vmovdqa 32(%[a]), %%ymm0\n\t"
        "vmovdqu 36(%[cur]), %%ymm1\n\t"
        "vbroadcastss 256(%[cur]), %%ymm2\n\t"
        "vbroadcastss 32(%[x]), %%ymm3\n\t"
        "vbroadcastss 32(%[x]), %%ymm4\n\t"
        "vbroadcastss (%[x]), %%ymm5\n\t"
        "vmovdqa 32(%[cur]), %%ymm6\n\t"
        "vbroadcastss 256(%[cur]), %%ymm7\n\t"
        "vmovdqa (%[a]), %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm9\n\t"
        "vpminud %%ymm9, %%ymm0, %%ymm9\n\t"
        "vbroadcastss 260(%[cur]), %%ymm0\n\t"
        "vpmuludq %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpmuludq 64(%[a]), %%ymm3, %%ymm3\n\t"
        "vbroadcastss 32(%[x]), %%ymm1\n\t"
        "vpmuludq 68(%[a]), %%ymm4, %%ymm4\n\t"
        "vmovdqu 28(%[cur]), %%ymm10\n\t"
        "vbroadcastss 260(%[cur]), %%ymm11\n\t"
        "vpmuludq %%ymm7, %%ymm6, %%ymm7\n\t"
        "vpsrlq $32, %%ymm3, %%ymm3\n\t"
        "vpmulld 64(%[a]), %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm8, %%ymm12\n\t"
        "vpblendd $170, %%ymm4, %%ymm3, %%ymm4\n\t"
        "vpminud %%ymm12, %%ymm8, %%ymm12\n\t"
        "vbroadcastss 264(%[cur]), %%ymm8\n\t"
        "vbroadcastss 32(%[x]), %%ymm3\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpmuludq %%ymm0, %%ymm6, %%ymm0\n\t"
        "vpsubd %%ymm4, %%ymm5, %%ymm4\n\t"
        "vmovdqu 24(%[cur]), %%ymm5\n\t"
        "vbroadcastss 264(%[cur]), %%ymm6\n\t"
        "vpmuludq 96(%[a]), %%ymm1, %%ymm1\n\t"
        "vpmuludq %%ymm11, %%ymm10, %%ymm11\n\t"
        "vpaddq %%ymm0, %%ymm2, %%ymm0\n\t"
        "vbroadcastss (%[x]), %%ymm2\n\t"
        "vpmuludq %%ymm8, %%ymm10, %%ymm8\n\t"
        "vpmuludq 100(%[a]), %%ymm3, %%ymm3\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vbroadcastss 268(%[cur]), %%ymm10\n\t"
        "vpaddq %%ymm11, %%ymm7, %%ymm11\n\t"
        "vmovdqu 20(%[cur]), %%ymm7\n\t"
        "vpaddq %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpblendd $170, %%ymm3, %%ymm1, %%ymm3\n\t"
        "vbroadcastss 268(%[cur]), %%ymm1\n\t"
        "vpaddd %%ymm4, %%ymm12, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm4, %%ymm12, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm12\n\t"
        "vpmuludq %%ymm6, %%ymm5, %%ymm6\n\t"
        "vpminud %%ymm12, %%ymm0, %%ymm12\n\t"
        "vbroadcastss 272(%[cur]), %%ymm0\n\t"
        "vpmulld 96(%[a]), %%ymm2, %%ymm2\n\t"
        "vpmuludq %%ymm10, %%ymm5, %%ymm10\n\t"
        "vpaddq %%ymm6, %%ymm11, %%ymm6\n\t"
        "vmovdqu 16(%[cur]), %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm4, %%ymm5\n\t"
        "vpminud %%ymm5, %%ymm4, %%ymm5\n\t"
        "vbroadcastss 272(%[cur]), %%ymm4\n\t"
        "vpsubd %%ymm3, %%ymm2, %%ymm3\n\t"
        "vbroadcastss 276(%[cur]), %%ymm2\n\t"
        "vpmuludq %%ymm1, %%ymm7, %%ymm1\n\t"
        "vpaddq %%ymm10, %%ymm8, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm8\n\t"
        "vpaddd %%ymm3, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm3, %%ymm8, %%ymm3\n\t"
        "vbroadcastss 276(%[cur]), %%ymm8\n\t"
        "vpmuludq %%ymm0, %%ymm7, %%ymm0\n\t"
        "vmovdqu 12(%[cur]), %%ymm7\n\t"
        "vpaddq %%ymm1, %%ymm6, %%ymm1\n\t"
        "vbroadcastss 32(%[y]), %%ymm6\n\t"
        "vpaddq %%ymm0, %%ymm10, %%ymm0\n\t"
        "vbroadcastss 280(%[cur]), %%ymm10\n\t"
        "vpmuludq %%ymm4, %%ymm11, %%ymm4\n\t"
        "vpmuludq %%ymm2, %%ymm11, %%ymm2\n\t"
        "vbroadcastss 32(%[y]), %%ymm11\n\t"
        "vpaddq %%ymm4, %%ymm1, %%ymm4\n\t"
        "vmovdqu 8(%[cur]), %%ymm1\n\t"
        "vpmuludq %%ymm8, %%ymm7, %%ymm8\n\t"
        "vpaddq %%ymm2, %%ymm0, %%ymm2\n\t"
        "vbroadcastss 280(%[cur]), %%ymm0\n\t"
        "vpmuludq %%ymm6, %%ymm9, %%ymm6\n\t"
        "vpmuludq %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpaddq %%ymm8, %%ymm4, %%ymm8\n\t"
        "vbroadcastss 284(%[cur]), %%ymm4\n\t"
        "vbroadcastss (%[y]), %%ymm7\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpaddq %%ymm10, %%ymm2, %%ymm10\n\t"
        "vmovdqu 4(%[cur]), %%ymm2\n\t"
        "vpmuludq %%ymm0, %%ymm1, %%ymm0\n\t"
        "vpaddq %%ymm0, %%ymm8, %%ymm0\n\t"
        "vpmuludq %%ymm4, %%ymm1, %%ymm4\n\t"
        "vpmulld %%ymm7, %%ymm9, %%ymm7\n\t"
        "vbroadcastss 284(%[cur]), %%ymm1\n\t"
        "vpsrlq $32, %%ymm3, %%ymm8\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm9, %%ymm11\n\t"
        "vbroadcastss 36(%[y]), %%ymm9\n\t"
        "vpaddq %%ymm4, %%ymm10, %%ymm4\n\t"
        "vbroadcastss 36(%[y]), %%ymm10\n\t"
        "vpblendd $170, %%ymm11, %%ymm6, %%ymm11\n\t"
        "vpmuludq %%ymm13, %%ymm4, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vpmuludq %%ymm1, %%ymm2, %%ymm1\n\t"
        "vpmuludq %%ymm15, %%ymm6, %%ymm6\n\t"
        "vbroadcastss 4(%[y]), %%ymm2\n\t"
        "vpsubd %%ymm11, %%ymm7, %%ymm11\n\t"
        "vpmuludq %%ymm9, %%ymm3, %%ymm9\n\t"
        "vpaddq %%ymm1, %%ymm0, %%ymm1\n\t"
        "vpaddq %%ymm6, %%ymm4, %%ymm6\n\t"
        "vpmuludq %%ymm10, %%ymm8, %%ymm10\n\t"
        "vmovdqu 100(%[cur]), %%ymm8\n\t"
        "vpmuludq %%ymm13, %%ymm1, %%ymm4\n\t"
        "vbroadcastss 288(%[cur]), %%ymm0\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpblendd $170, %%ymm10, %%ymm9, %%ymm10\n\t"
        "vpaddd %%ymm11, %%ymm12, %%ymm9\n\t"
        "vbroadcastss 288(%[cur]), %%ymm7\n\t"
        "vpmuludq %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm12, %%ymm12\n\t"
        "vpmulld %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpsubd %%ymm11, %%ymm12, %%ymm11\n\t"
        "vmovdqa 96(%[cur]), %%ymm12\n\t"
        "vbroadcastss 292(%[cur]), %%ymm3\n\t"
        "vpaddq %%ymm4, %%ymm1, %%ymm4\n\t"
        "vmovdqu 92(%[cur]), %%ymm1\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpblendd $170, %%ymm6, %%ymm4, %%ymm6\n\t"
        "vpsubd %%ymm10, %%ymm2, %%ymm10\n\t"
        "vbroadcastss 292(%[cur]), %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm5, %%ymm4\n\t"
        "vpmuludq %%ymm0, %%ymm8, %%ymm0\n\t"
        "vpaddd %%ymm10, %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm10, %%ymm4, %%ymm10\n\t"
        "vbroadcastss 296(%[cur]), %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm8\n\t"
        "vpminud %%ymm8, %%ymm6, %%ymm8\n\t"
        "vmovdqu 88(%[cur]), %%ymm6\n\t"
        "vpmuludq %%ymm7, %%ymm12, %%ymm7\n\t"
        "vpmuludq %%ymm3, %%ymm12, %%ymm3\n\t"
        "vbroadcastss 296(%[cur]), %%ymm12\n\t"
        "vpmuludq %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpmuludq %%ymm4, %%ymm1, %%ymm4\n\t"
        "vpaddq %%ymm3, %%ymm0, %%ymm3\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm0\n\t"
        "vbroadcastss 300(%[cur]), %%ymm1\n\t"
        "vpminud %%ymm0, %%ymm9, %%ymm0\n\t"
        "vpaddq %%ymm2, %%ymm7, %%ymm2\n\t"
        "vbroadcastss 16(%[w]), %%ymm7\n\t"
        "vpsubd %%ymm15, %%ymm0, %%ymm9\n\t"
        "vpaddq %%ymm4, %%ymm3, %%ymm4\n\t"
        "vpminud %%ymm9, %%ymm0, %%ymm9\n\t"
        "vbroadcastss 300(%[cur]), %%ymm0\n\t"
        "vmovdqu 84(%[cur]), %%ymm3\n\t"
        "vmovdqa %%ymm9, 32(%[buf])\n\t"
        "vpmuludq %%ymm12, %%ymm6, %%ymm12\n\t"
        "vpaddq %%ymm12, %%ymm2, %%ymm12\n\t"
        "vbroadcastss 304(%[cur]), %%ymm2\n\t"
        "vpmuludq %%ymm1, %%ymm6, %%ymm1\n\t"
        "vbroadcastss 16(%[w]), %%ymm6\n\t"
        "vpmuludq %%ymm7, %%ymm9, %%ymm7\n\t"
        "vpmuludq %%ymm0, %%ymm3, %%ymm0\n\t"
        "vpaddq %%ymm1, %%ymm4, %%ymm1\n\t"
        "vbroadcastss 304(%[cur]), %%ymm4\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpaddq %%ymm0, %%ymm12, %%ymm0\n\t"
        "vmovdqu 80(%[cur]), %%ymm12\n\t"
        "vpmuludq %%ymm2, %%ymm3, %%ymm2\n\t"
        "vbroadcastss 308(%[cur]), %%ymm3\n\t"
        "vpaddq %%ymm2, %%ymm1, %%ymm2\n\t"
        "vbroadcastss (%[w]), %%ymm1\n\t"
        "vpmuludq %%ymm4, %%ymm12, %%ymm4\n\t"
        "vpmuludq %%ymm3, %%ymm12, %%ymm3\n\t"
        "vmovdqu 76(%[cur]), %%ymm12\n\t"
        "vpaddq %%ymm4, %%ymm0, %%ymm4\n\t"
        "vbroadcastss 308(%[cur]), %%ymm0\n\t"
        "vpaddq %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpmulld %%ymm1, %%ymm9, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm2\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpminud %%ymm2, %%ymm11, %%ymm2\n\t"
        "vpmuludq %%ymm6, %%ymm9, %%ymm6\n\t"
        "vbroadcastss 312(%[cur]), %%ymm9\n\t"
        "vmovdqu 72(%[cur]), %%ymm11\n\t"
        "vpblendd $170, %%ymm6, %%ymm7, %%ymm6\n\t"
        "vpsubd %%ymm15, %%ymm2, %%ymm7\n\t"
        "vpminud %%ymm7, %%ymm2, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vbroadcastss 312(%[cur]), %%ymm2\n\t"
        "vpmuludq %%ymm0, %%ymm12, %%ymm0\n\t"
        "vmovdqa %%ymm7, 96(%[buf])\n\t"
        "vpsubd %%ymm6, %%ymm1, %%ymm6\n\t"
        "vbroadcastss 316(%[cur]), %%ymm1\n\t"
        "vpmuludq %%ymm9, %%ymm12, %%ymm9\n\t"
        "vpaddq %%ymm0, %%ymm4, %%ymm0\n\t"
        "vbroadcastss 20(%[w]), %%ymm4\n\t"
        "vpsrlq $32, %%ymm7, %%ymm12\n\t"
        "vpaddq %%ymm9, %%ymm3, %%ymm9\n\t"
        "vbroadcastss 316(%[cur]), %%ymm3\n\t"
        "vpmuludq %%ymm2, %%ymm11, %%ymm2\n\t"
        "vpmuludq %%ymm1, %%ymm11, %%ymm1\n\t"
        "vpaddq %%ymm2, %%ymm0, %%ymm2\n\t"
        "vmovdqu 68(%[cur]), %%ymm0\n\t"
        "vpsubd %%ymm15, %%ymm6, %%ymm11\n\t"
        "vpmuludq %%ymm4, %%ymm7, %%ymm4\n\t"
        "vpminud %%ymm11, %%ymm6, %%ymm11\n\t"
        "vbroadcastss 20(%[w]), %%ymm6\n\t"
        "vmovdqa %%ymm11, (%[buf])\n\t"
        "vbroadcastss 4(%[w]), %%ymm11\n\t"
        "vpaddq %%ymm1, %%ymm9, %%ymm1\n\t"
        "vpmuludq %%ymm13, %%ymm1, %%ymm9\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpmuludq %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpmuludq %%ymm3, %%ymm0, %%ymm3\n\t"
        "vpmuludq %%ymm6, %%ymm12, %%ymm6\n\t"
        "vpaddq %%ymm9, %%ymm1, %%ymm9\n\t"
        "vpmulld %%ymm11, %%ymm7, %%ymm11\n\t"
        "vpaddq %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpmuludq %%ymm13, %%ymm3, %%ymm2\n\t"
        "vpblendd $170, %%ymm6, %%ymm4, %%ymm6\n\t"
        "vmovdqu 164(%[cur]), %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vbroadcastss 320(%[cur]), %%ymm7\n\t"
        "vpmuludq %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm1\n\t"
        "vbroadcastss 320(%[cur]), %%ymm12\n\t"
        "vmovdqa 160(%[cur]), %%ymm0\n\t"
        "vpminud %%ymm1, %%ymm5, %%ymm1\n\t"
        "vpsubd %%ymm6, %%ymm11, %%ymm6\n\t"
        "vbroadcastss 324(%[cur]), %%ymm11\n\t"
        "vpaddq %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpsubd %%ymm15, %%ymm1, %%ymm3\n\t"
        "vpsubd %%ymm15, %%ymm6, %%ymm5\n\t"
        "vpsrlq $32, %%ymm2, %%ymm2\n\t"
        "vpminud %%ymm3, %%ymm1, %%ymm3\n\t"
        "vpminud %%ymm5, %%ymm6, %%ymm5\n\t"
        "vbroadcastss 324(%[cur]), %%ymm6\n\t"
        "vmovdqu 156(%[cur]), %%ymm1\n\t"
        "vpblendd $170, %%ymm9, %%ymm2, %%ymm9\n\t"
        "vmovdqa %%ymm5, 64(%[buf])\n\t"
        "vbroadcastss 24(%[w]), %%ymm5\n\t"
        "vpsrlq $32, %%ymm3, %%ymm2\n\t"
        "vpmuludq %%ymm7, %%ymm4, %%ymm7\n\t"
        "vmovdqa %%ymm3, 160(%[buf])\n\t"
        "vbroadcastss 328(%[cur]), %%ymm4\n\t"
        "vpmuludq %%ymm12, %%ymm0, %%ymm12\n\t"
        "vpmuludq %%ymm11, %%ymm0, %%ymm11\n\t"
        "vmovdqu 152(%[cur]), %%ymm0\n\t"
        "vpmuludq %%ymm6, %%ymm1, %%ymm6\n\t"
        "vpaddq %%ymm11, %%ymm7, %%ymm11\n\t"
        "vpmuludq %%ymm5, %%ymm3, %%ymm5\n\t"
        "vbroadcastss 328(%[cur]), %%ymm7\n\t"
        "vpmuludq %%ymm4, %%ymm1, %%ymm4\n\t"
        "vbroadcastss 332(%[cur]), %%ymm1\n\t"
        "vpaddq %%ymm6, %%ymm12, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm12\n\t"
        "vpminud %%ymm12, %%ymm9, %%ymm12\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vbroadcastss 24(%[w]), %%ymm9\n\t"
        "vpaddq %%ymm4, %%ymm11, %%ymm4\n\t"
        "vbroadcastss 332(%[cur]), %%ymm11\n\t"
        "vpmuludq %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpmuludq %%ymm1, %%ymm0, %%ymm1\n\t"
        "vmovdqu 148(%[cur]), %%ymm0\n\t"
        "vpaddq %%ymm7, %%ymm6, %%ymm7\n\t"
        "vpmuludq %%ymm9, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 336(%[cur]), %%ymm2\n\t"
        "vbroadcastss 8(%[w]), %%ymm6\n\t"
        "vpaddq %%ymm1, %%ymm4, %%ymm1\n\t"
        "vmovdqu 144(%[cur]), %%ymm4\n\t"
        "vpblendd $170, %%ymm9, %%ymm5, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpminud %%ymm5, %%ymm10, %%ymm5\n\t"
        "vbroadcastss 336(%[cur]), %%ymm10\n\t"
        "vpmuludq %%ymm11, %%ymm0, %%ymm11\n\t"
        "vpmuludq %%ymm2, %%ymm0, %%ymm2\n\t"
        "vpmulld %%ymm6, %%ymm3, %%ymm6\n\t"
        "vbroadcastss 340(%[cur]), %%ymm3\n\t"
        "vpsubd %%ymm15, %%ymm5, %%ymm0\n\t"
        "vpaddq %%ymm11, %%ymm7, %%ymm11\n\t"
        "vpminud %%ymm0, %%ymm5, %%ymm0\n\t"
        "vbroadcastss 340(%[cur]), %%ymm5\n\t"
        "vmovdqu 140(%[cur]), %%ymm7\n\t"
        "vpaddq %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpsubd %%ymm9, %%ymm6, %%ymm9\n\t"
        "vmovdqa %%ymm0, 224(%[buf])\n\t"
        "vpsrlq $32, %%ymm0, %%ymm6\n\t"
        "vbroadcastss 344(%[cur]), %%ymm1\n\t"
        "vpmuludq %%ymm10, %%ymm4, %%ymm10\n\t"
        "vpmuludq %%ymm3, %%ymm4, %%ymm3\n\t"
        "vpaddq %%ymm10, %%ymm11, %%ymm10\n\t"
        "vbroadcastss 28(%[w]), %%ymm11\n\t"
        "vbroadcastss 28(%[w]), %%ymm4\n\t"
        "vpmuludq %%ymm5, %%ymm7, %%ymm5\n\t"
        "vpaddq %%ymm3, %%ymm2, %%ymm3\n\t"
        "vbroadcastss 344(%[cur]), %%ymm2\n\t"
        "vpmuludq %%ymm1, %%ymm7, %%ymm1\n\t"
        "vmovdqu 136(%[cur]), %%ymm7\n\t"
        "vpaddq %%ymm5, %%ymm10, %%ymm5\n\t"
        "vbroadcastss 348(%[cur]), %%ymm10\n\t"
        "vpaddq %%ymm1, %%ymm3, %%ymm1\n\t"
        "vbroadcastss 12(%[w]), %%ymm3\n\t"
        "vpmuludq %%ymm4, %%ymm6, %%ymm4\n\t"
        "vpmuludq %%ymm11, %%ymm0, %%ymm11\n\t"
        "vpsubd %%ymm15, %%ymm9, %%ymm6\n\t"
        "vpminud %%ymm6, %%ymm9, %%ymm6\n\t"
        "vbroadcastss 348(%[cur]), %%ymm9\n\t"
        "vmovdqa %%ymm6, 128(%[buf])\n\t"
        "vmovdqu 132(%[cur]), %%ymm6\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpmuludq %%ymm2, %%ymm7, %%ymm2\n\t"
        "vpblendd $170, %%ymm4, %%ymm11, %%ymm4\n\t"
        "vpmuludq %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpaddq %%ymm2, %%ymm5, %%ymm2\n\t"
        "vpmulld %%ymm3, %%ymm0, %%ymm3\n\t"
        "vpaddq %%ymm10, %%ymm1, %%ymm10\n\t"
        "vmovdqa (%[b]), %%ymm1\n\t"
        "vpmuludq %%ymm13, %%ymm10, %%ymm0\n\t"
        "vpmuludq %%ymm9, %%ymm6, %%ymm9\n\t"
        "vpsubd %%ymm4, %%ymm3, %%ymm4\n\t"
        "vpsubd %%ymm15, %%ymm4, %%ymm3\n\t"
        "vpmuludq %%ymm15, %%ymm0, %%ymm0\n\t"
        "vpminud %%ymm3, %%ymm4, %%ymm3\n\t"
        "vpaddq %%ymm9, %%ymm2, %%ymm9\n\t"
        "vmovdqa 32(%[b]), %%ymm2\n\t"
        "vmovdqa %%ymm3, 192(%[buf])\n\t"
        "vmovdqu 228(%[cur]), %%ymm3\n\t"
        "vpmuludq %%ymm13, %%ymm9, %%ymm4\n\t"
        "vbroadcastss 352(%[cur]), %%ymm6\n\t"
        "vpaddq %%ymm0, %%ymm10, %%ymm0\n\t"
        "vbroadcastss 32(%[x]), %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm5\n\t"
        "vmovdqa 224(%[cur]), %%ymm7\n\t"
        "vpmuludq %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpminud %%ymm5, %%ymm1, %%ymm5\n\t"
        "vbroadcastss 352(%[cur]), %%ymm1\n\t"
        "vbroadcastss 32(%[x]), %%ymm11\n\t"
        "vpaddq %%ymm4, %%ymm9, %%ymm4\n\t"
        "vbroadcastss 356(%[cur]), %%ymm9\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpblendd $170, %%ymm0, %%ymm4, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm4\n\t"
        "vpmuludq %%ymm6, %%ymm3, %%ymm6\n\t"
        "vpminud %%ymm4, %%ymm2, %%ymm4\n\t"
        "vbroadcastss 356(%[cur]), %%ymm2\n\t"
        "vmovdqu 220(%[cur]), %%ymm3\n\t"
        "vpmuludq 64(%[b]), %%ymm10, %%ymm10\n\t"
        "vpmuludq %%ymm1, %%ymm7, %%ymm1\n\t"
        "vpmuludq 68(%[b]), %%ymm11, %%ymm11\n\t"
        "vpsrlq $32, %%ymm10, %%ymm10\n\t"
        "vpmuludq %%ymm9, %%ymm7, %%ymm9\n\t"
        "vbroadcastss 360(%[cur]), %%ymm7\n\t"
        "vpblendd $170, %%ymm11, %%ymm10, %%ymm11\n\t"
        "vmovdqu 216(%[cur]), %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vpmuludq %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpaddq %%ymm9, %%ymm6, %%ymm9\n\t"
        "vbroadcastss 360(%[cur]), %%ymm6\n\t"
        "vpaddq %%ymm2, %%ymm1, %%ymm2\n\t"
        "vbroadcastss 32(%[x]), %%ymm1\n\t"
        "vpmuludq %%ymm7, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 364(%[cur]), %%ymm3\n\t"
        "vpmuludq %%ymm6, %%ymm10, %%ymm6\n\t"
        "vpaddq %%ymm7, %%ymm9, %%ymm7\n\t"
        "vbroadcastss 32(%[x]), %%ymm9\n\t"
        "vpaddq %%ymm6, %%ymm2, %%ymm6\n\t"
        "vpmuludq 96(%[b]), %%ymm1, %%ymm1\n\t"
        "vmovdqu 212(%[cur]), %%ymm2\n\t"
        "vpmuludq %%ymm3, %%ymm10, %%ymm3\n\t"
        "vbroadcastss 364(%[cur]), %%ymm10\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpaddq %%ymm3, %%ymm7, %%ymm3\n\t"
        "vpmuludq 100(%[b]), %%ymm9, %%ymm9\n\t"
        "vbroadcastss 368(%[cur]), %%ymm7\n\t"
        "vpblendd $170, %%ymm9, %%ymm1, %%ymm9\n\t"
        "vbroadcastss (%[x]), %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpmuludq %%ymm10, %%ymm2, %%ymm10\n\t"
        "vpaddq %%ymm10, %%ymm6, %%ymm10\n\t"
        "vpmuludq %%ymm7, %%ymm2, %%ymm7\n\t"
        "vbroadcastss 368(%[cur]), %%ymm2\n\t"
        "vmovdqu 208(%[cur]), %%ymm6\n\t"
        "vpaddq %%ymm7, %%ymm3, %%ymm7\n\t"
        "vpmulld 96(%[b]), %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm3\n\t"
        "vpminud %%ymm3, %%ymm0, %%ymm3\n\t"
        "vbroadcastss 372(%[cur]), %%ymm0\n\t"
        "vpsubd %%ymm9, %%ymm1, %%ymm9\n\t"
        "vbroadcastss (%[x]), %%ymm1\n\t"
        "vpmuludq %%ymm2, %%ymm6, %%ymm2\n\t"
        "vpaddq %%ymm2, %%ymm10, %%ymm2\n\t"
        "vmovdqu 204(%[cur]), %%ymm10\n\t"
        "vpmuludq %%ymm0, %%ymm6, %%ymm0\n\t"
        "vbroadcastss 372(%[cur]), %%ymm6\n\t"
        "vpmulld 64(%[b]), %%ymm1, %%ymm1\n\t"
        "vpaddq %%ymm0, %%ymm7, %%ymm0\n\t"
        "vbroadcastss 376(%[cur]), %%ymm7\n\t"
        "vpsubd %%ymm11, %%ymm1, %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm4, %%ymm1\n\t"
        "vpaddd %%ymm9, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm9, %%ymm1, %%ymm9\n\t"
        "vmovdqu 200(%[cur]), %%ymm1\n\t"
        "vpmuludq %%ymm6, %%ymm10, %%ymm6\n\t"
        "vpmuludq %%ymm7, %%ymm10, %%ymm7\n\t"
        "vpaddq %%ymm6, %%ymm2, %%ymm6\n\t"
        "vbroadcastss 376(%[cur]), %%ymm2\n\t"
        "vpsrlq $32, %%ymm4, %%ymm10\n\t"
        "vpaddq %%ymm7, %%ymm0, %%ymm7\n\t"
        "vbroadcastss 380(%[cur]), %%ymm0\n\t"
        "vpmuludq %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpmuludq %%ymm0, %%ymm1, %%ymm0\n\t"
        "vpaddq %%ymm2, %%ymm6, %%ymm2\n\t"
        "vbroadcastss 32(%[y]), %%ymm6\n\t"
        "vbroadcastss 32(%[y]), %%ymm1\n\t"
        "vpaddq %%ymm0, %%ymm7, %%ymm0\n\t"
        "vmovdqu 196(%[cur]), %%ymm7\n\t"
        "vpmuludq %%ymm1, %%ymm10, %%ymm1\n\t"
        "vpmuludq %%ymm6, %%ymm4, %%ymm6\n\t"
        "vbroadcastss 380(%[cur]), %%ymm10\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpblendd $170, %%ymm1, %%ymm6, %%ymm1\n\t"
        "vbroadcastss (%[y]), %%ymm6\n\t"
        "vpmuludq %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpsubd %%ymm11, %%ymm5, %%ymm7\n\t"
        "vpaddd %%ymm11, %%ymm5, %%ymm11\n\t"
        "vpmuludq %%ymm13, %%ymm0, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpaddq %%ymm10, %%ymm2, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm2\n\t"
        "vpmuludq %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm6, %%ymm4, %%ymm6\n\t"
        "vpminud %%ymm2, %%ymm7, %%ymm2\n\t"
        "vpsrlq $32, %%ymm9, %%ymm7\n\t"
        "vpmuludq %%ymm13, %%ymm10, %%ymm4\n\t"
        "vpaddq %%ymm5, %%ymm0, %%ymm5\n\t"
        "vpsubd %%ymm1, %%ymm6, %%ymm1\n\t"
        "vbroadcastss 36(%[y]), %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm0\n\t"
        "vpmuludq %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpminud %%ymm0, %%ymm11, %%ymm0\n\t"
        "vbroadcastss 36(%[y]), %%ymm11\n\t"
        "vpaddq %%ymm4, %%ymm10, %%ymm4\n\t"
        "vpaddd %%ymm12, %%ymm8, %%ymm10\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpblendd $170, %%ymm5, %%ymm4, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm8\n\t"
        "vpminud %%ymm4, %%ymm10, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm10\n\t"
        "vpminud %%ymm10, %%ymm5, %%ymm10\n\t"
        "vpsubd %%ymm12, %%ymm8, %%ymm12\n\t"
        "vpmuludq %%ymm6, %%ymm9, %%ymm6\n\t"
        "vbroadcastss 4(%[y]), %%ymm8\n\t"
        "vbroadcastss 32(%[iy]), %%ymm5\n\t"
        "vpmuludq %%ymm11, %%ymm7, %%ymm11\n\t"
        "vbroadcastss 32(%[iy]), %%ymm7\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpblendd $170, %%ymm11, %%ymm6, %%ymm11\n\t"
        "vpsrlq $32, %%ymm12, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vpmulld %%ymm8, %%ymm9, %%ymm8\n\t"
        "vbroadcastss (%[iy]), %%ymm9\n\t"
        "vpmuludq %%ymm5, %%ymm12, %%ymm5\n\t"
        "vpmuludq %%ymm7, %%ymm6, %%ymm7\n\t"
        "vpaddd %%ymm10, %%ymm3, %%ymm6\n\t"
        "vpsubd %%ymm11, %%ymm8, %%ymm11\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm3\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpminud %%ymm8, %%ymm6, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm6\n\t"
        "vpsubd %%ymm10, %%ymm3, %%ymm10\n\t"
        "vpblendd $170, %%ymm7, %%ymm5, %%ymm7\n\t"
        "vpsubd %%ymm11, %%ymm6, %%ymm6\n\t"
        "vpaddd %%ymm11, %%ymm2, %%ymm11\n\t"
        "vbroadcastss 36(%[iy]), %%ymm2\n\t"
        "vbroadcastss 36(%[iy]), %%ymm5\n\t"
        "vpsrlq $32, %%ymm10, %%ymm3\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpmulld %%ymm9, %%ymm12, %%ymm9\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm12\n\t"
        "vpaddd %%ymm1, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm1, %%ymm12, %%ymm1\n\t"
        "vbroadcastss 4(%[iy]), %%ymm12\n\t"
        "vpsubd %%ymm7, %%ymm9, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm9\n\t"
        "vpminud %%ymm9, %%ymm1, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm1\n\t"
        "vpmuludq %%ymm2, %%ymm10, %%ymm2\n\t"
        "vpminud %%ymm1, %%ymm0, %%ymm1\n\t"
        "vpaddd %%ymm8, %%ymm4, %%ymm0\n\t"
        "vpmuludq %%ymm5, %%ymm3, %%ymm5\n\t"
        "vpsubd %%ymm15, %%ymm1, %%ymm3\n\t"
        "vpminud %%ymm3, %%ymm1, %%ymm3\n\t"
        "vpsubd %%ymm15, %%ymm9, %%ymm1\n\t"
        "vpsrlq $32, %%ymm2, %%ymm2\n\t"
        "vmovdqa %%ymm3, 256(%[buf])\n\t"
        "vpminud %%ymm1, %%ymm9, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm9\n\t"
        "vpblendd $170, %%ymm5, %%ymm2, %%ymm5\n\t"
        "vpmulld %%ymm12, %%ymm10, %%ymm12\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm10\n\t"
        "vmovdqa %%ymm1, 288(%[buf])\n\t"
        "vpminud %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm4, %%ymm4\n\t"
        "vpminud %%ymm10, %%ymm11, %%ymm10\n\t"
        "vmovdqa %%ymm9, (%[out])\n\t"
        "vbroadcastss 32(%[ix]), %%ymm9\n\t"
        "vpsubd %%ymm8, %%ymm4, %%ymm8\n\t"
        "vpsubd %%ymm15, %%ymm10, %%ymm4\n\t"
        "vbroadcastss 32(%[ix]), %%ymm11\n\t"
        "vpsrlq $32, %%ymm8, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm1\n\t"
        "vpminud %%ymm4, %%ymm10, %%ymm4\n\t"
        "vpsubd %%ymm5, %%ymm12, %%ymm5\n\t"
        "vpminud %%ymm1, %%ymm6, %%ymm1\n\t"
        "vmovdqa %%ymm4, 320(%[buf])\n\t"
        "vbroadcastss (%[ix]), %%ymm4\n\t"
        "vpaddd %%ymm5, %%ymm7, %%ymm6\n\t"
        "vpsubd %%ymm15, %%ymm1, %%ymm12\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm10\n\t"
        "vpminud %%ymm12, %%ymm1, %%ymm12\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm7\n\t"
        "vpminud %%ymm10, %%ymm6, %%ymm10\n\t"
        "vmovdqa %%ymm12, 352(%[buf])\n\t"
        "vbroadcastss 32(%[ix]), %%ymm12\n\t"
        "vpsubd %%ymm5, %%ymm7, %%ymm5\n\t"
        "vmovdqa %%ymm10, 32(%[out])\n\t"
        "vbroadcastss 32(%[ix]), %%ymm10\n\t"
        "vpsrlq $32, %%ymm5, %%ymm7\n\t"
        "vpmuludq %%ymm9, %%ymm8, %%ymm9\n\t"
        "vbroadcastss (%[ix]), %%ymm6\n\t"
        "vpmuludq %%ymm11, %%ymm0, %%ymm11\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpmulld %%ymm4, %%ymm8, %%ymm4\n\t"
        "vpblendd $170, %%ymm11, %%ymm9, %%ymm11\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vpmuludq %%ymm12, %%ymm5, %%ymm12\n\t"
        "vpmuludq %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpsubd %%ymm11, %%ymm4, %%ymm11\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vpmulld %%ymm6, %%ymm5, %%ymm6\n\t"
        "vmovdqa %%ymm11, 64(%[out])\n\t"
        "vpblendd $170, %%ymm10, %%ymm12, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm10, %%ymm6, %%ymm10\n\t"
        "vmovdqa %%ymm10, 96(%[out])\n\t"
        :
        : [a] "r"(a), [b] "r"(b), [buf] "r"(buf), [x] "r"(x), [y] "r"(y), [w] "r"(w), [out] "r"(out), [cur] "r"(cur), [ix] "r"(ix), [iy] "r"(iy),
          [P] "m"(kP), [P2] "m"(k2P), [NI] "m"(kNI)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory");
}

}  // namespace ntt::kernels

namespace ntt {

inline constexpr std::uint32_t kModulus = kernels::kP;
inline constexpr int kMaxLog = 25;  // products of up to 2^25 coefficients

namespace detail {

using kernels::Vec;
using kernels::kP;

constexpr std::uint32_t multiply_mod(std::uint32_t x, std::uint32_t y) {
    return std::uint32_t(std::uint64_t(x) * y % kP);
}

constexpr std::uint32_t power(std::uint32_t x, std::uint32_t e) {
    std::uint32_t r = 1;
    for (; e; e >>= 1, x = multiply_mod(x, x))
        if (e & 1) r = multiply_mod(r, x);
    return r;
}

// Shoup quotient floor(w 2^32 / P) of a constant w < P.
constexpr std::uint32_t quotient(std::uint32_t w) { return std::uint32_t((std::uint64_t(w) << 32) / kP); }

inline constexpr std::uint32_t kR = std::uint32_t((std::uint64_t(1) << 32) % kP);  // 2^32 mod P

// kRoots[j] has order 2^(j + 2); 3 generates the multiplicative group.
inline constexpr int kRootCount = kMaxLog - 4;
inline constexpr auto kRoots = [] {
    std::array<std::array<std::uint32_t, kRootCount>, 2> t{};  // forward, inverse
    for (int j = 0; j < kRootCount; ++j) {
        t[0][j] = power(3, (kP - 1) >> (j + 2));
        t[1][j] = power(t[0][j], kP - 2);
    }
    return t;
}();

inline Vec broadcast(std::uint32_t x) { return _mm256_set1_epi32(int(x)); }
inline Vec add(Vec x, Vec y) { return _mm256_add_epi32(x, y); }
inline Vec diff(Vec x, Vec y) { return _mm256_sub_epi32(_mm256_add_epi32(x, broadcast(2 * kP)), y); }  // x - y + 2P

// x < 2 bound -> x mod bound.
inline Vec reduce(Vec x, std::uint32_t bound) { return _mm256_min_epu32(x, _mm256_sub_epi32(x, broadcast(bound))); }

// A constant factor w < P and its Shoup quotient.
struct Factor {
    Vec w, q;
    explicit Factor(std::uint32_t value) : w(broadcast(value)), q(broadcast(quotient(value))) {}
    Factor(std::uint32_t value, std::uint32_t value_quotient) : w(broadcast(value)), q(broadcast(value_quotient)) {}
};

// x w mod P in [0, 2P), for any x < 2^32.
inline Vec multiply(Vec x, const Factor& f) {
    const Vec even = _mm256_srli_epi64(_mm256_mul_epu32(x, f.q), 32);
    const Vec odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), f.q);
    const Vec q = _mm256_blend_epi32(even, odd, 0xAA);
    return _mm256_sub_epi32(_mm256_mullo_epi32(x, f.w), _mm256_mullo_epi32(q, broadcast(kP)));
}

// Twiddle tables: entry k is the product of roots[j] over the set bits j of k, so entry 1 is
// sqrt(-1) and entry 2k is a square root of entry k. Blocks of 8 values, then their 8 quotients.
inline std::size_t slot(std::size_t k) { return (k >> 3 << 4) | (k & 7); }

inline std::size_t table_words(int lg) { return (std::size_t(1) << lg) / 8 + 16; }

// Entries [0, count) of the table for roots.
inline void build_table(std::uint32_t* t, std::size_t count, const std::array<std::uint32_t, kRootCount>& roots) {
    t[slot(0)] = 1;
    t[slot(0) + 8] = quotient(1);
    for (std::size_t h = 1; h < count; h *= 2) {
        const std::uint32_t root = roots[std::countr_zero(h)];
        if (h < 8) {
            for (std::size_t j = 0; j < h; ++j) {
                const std::uint32_t v = multiply_mod(t[slot(j)], root);
                t[slot(h + j)] = v;
                t[slot(h + j) + 8] = quotient(v);
            }
            continue;
        }
        // Quotient of v: (v 2^32 mod P) / -P mod 2^32.
        const Factor by(root), to_r(kR);
        for (std::size_t j = 0; j < h; j += 8) {
            const Vec v = reduce(multiply(_mm256_load_si256(reinterpret_cast<const Vec*>(t + slot(j))), by), kP);
            const Vec vr = reduce(multiply(v, to_r), kP);
            _mm256_store_si256(reinterpret_cast<Vec*>(t + slot(h + j)), v);
            _mm256_store_si256(reinterpret_cast<Vec*>(t + slot(h + j) + 8), _mm256_mullo_epi32(vr, broadcast(kernels::kNI)));
        }
    }
}

// Depth-first recursion over radix-4 groups. Group k at stride h holds 4h vectors, a polynomial
// mod X^4 - r[k]^2 with X = x^(8h); its outputs are the children 4k + t. A vector is a leaf: a
// polynomial mod x^8 - w, multiplied directly.
class Recursion {
public:
    Recursion(const std::uint32_t* roots, const std::uint32_t* inverse_roots) : r_(roots), ir_(inverse_roots) {}

    // Forward transforms of a and b, leaf products into a, inverse transform; nv a power of 4.
    void visit(Vec* a, Vec* b, std::size_t nv, std::size_t k) const {
        switch (nv) {
        case 4: return tile<4>(a, b, k);
        case 16: return tile<16>(a, b, k);
        case 64: return tile<64>(a, b, k);
        case 256: return tile<256>(a, b, k);
        }
        const std::size_t h = nv / 4;
        forward(a, b, h, k);
        for (std::size_t t = 0; t < 4; ++t) visit(a + t * h, b + t * h, h, 4 * k + t);
        inverse(a, h, k);
    }

private:
    // A subtree small enough for L2, level by level.
    template <std::size_t NV>
    [[gnu::noinline]] void tile(Vec* a, Vec* b, std::size_t k) const {
        for (std::size_t h = NV / 4; h >= 4; h /= 4)
            for (std::size_t j = 0, g = k * (NV / (4 * h)); j < NV; j += 4 * h, ++g) forward(a + j, b + j, h, g);
        bottom(a, b, NV, k * (NV / 4));
        for (std::size_t h = 4; h < NV; h *= 4)
            for (std::size_t j = 0, g = k * (NV / (4 * h)); j < NV; j += 4 * h, ++g) inverse(a + j, h, g);
    }

    void forward(Vec* a, Vec* b, std::size_t h, std::size_t k) const {
        if (k == 0) {
            kernels::forward_identity(a, h, r_);
            kernels::forward_identity(b, h, r_);
            return;
        }
        const std::uint32_t *x = r_ + slot(k), *y = r_ + slot(2 * k);
        if (h == 4) return kernels::forward_pair(a, b, h, x, y);
        kernels::forward(a, h, x, y);
        kernels::forward(b, h, x, y);
    }

    void inverse(Vec* a, std::size_t h, std::size_t k) const {
        if (k == 0) return kernels::inverse_identity(a, h, ir_);
        kernels::inverse(a, h, ir_ + slot(k), ir_ + slot(2 * k));
    }

    struct alignas(64) Leaves {
        std::uint32_t window[4][16];  // [w A_t, A_t]: x^i A_t mod x^8 - w is a sliding window
        std::uint32_t coefficients[4][8];
    };

    // Moduli x^8 - w of the four leaves under group k: w = y, -y, z, -z, then their quotients.
    void leaf_weights(std::size_t k, std::uint32_t* w) const {
        const std::uint32_t* y = r_ + slot(2 * k);
        w[0] = y[0], w[1] = kP - y[0], w[2] = y[1], w[3] = kP - y[1];
        w[4] = y[8], w[5] = ~y[8], w[6] = y[9], w[7] = ~y[9];  // quotient(P - w) = ~quotient(w)
    }

    // Groups [first, first + nv / 4) with h = 1 and their leaves; batch j + 1's forward half
    // overlaps batch j's products and inverse.
    void bottom(Vec* a, Vec* b, std::size_t nv, std::size_t first) const {
        Leaves leaves[2];
        alignas(32) std::uint32_t w[2][8];
        leaf_weights(first, w[0]);
        kernels::bottom_first(a, b, &leaves[0], r_ + slot(first), r_ + slot(2 * first), w[0]);
        for (std::size_t j = 0, k = first; j < nv; j += 4, ++k) {
            const std::size_t cur = j / 4 % 2, next = cur ^ 1;
            const std::uint32_t *ix = ir_ + slot(k), *iy = ir_ + slot(2 * k);
            if (j + 4 == nv) {
                kernels::bottom_last(a + j, &leaves[cur], ix, iy);
                break;
            }
            leaf_weights(k + 1, w[next]);
            kernels::bottom_both(a + j + 4, b + j + 4, &leaves[next], r_ + slot(k + 1), r_ + slot(2 * k + 2), w[next],
                                 a + j, &leaves[cur], ix, iy);
        }
    }

    const std::uint32_t *r_, *ir_;
};

// Inputs of the first level are canonical. If an input's upper half is zero ("sparse"), the
// first radix-2 level is a copy and the first radix-4 level reads only the lower half.

// f[i] and f[i + h] for i < h -> their sum and difference, < 2P.
inline void forward_radix2(Vec* f, std::size_t h, bool sparse) {
    if (sparse) {
        std::memcpy(f + h, f, h * sizeof(Vec));
        return;
    }
    for (std::size_t i = 0; i < h; ++i) {
        const Vec x = f[i], y = f[i + h];
        f[i] = reduce(add(x, y), 2 * kP);
        f[i + h] = reduce(diff(x, y), 2 * kP);
    }
}

// forward_identity() on canonical input; z = r[1].
inline void forward_radix4(Vec* f, std::size_t h, bool sparse, const std::uint32_t* roots) {
    if (!sparse) return kernels::forward_identity(f, h, roots);
    const Factor z(roots[1], roots[9]);
    for (std::size_t j = 0; j < h; ++j) {
        const Vec a = f[j], b = f[j + h], zb = multiply(b, z);  // < 4P
        f[j] = add(a, b), f[j + h] = diff(a, b), f[j + 2 * h] = add(a, zb), f[j + 3 * h] = diff(a, zb);
    }
}

// inverse_identity() and the scale s: canonical output; z = r^-1[1].
inline void inverse_radix4(Vec* f, std::size_t h, const std::uint32_t* inverse_roots, const Factor& s) {
    const Factor z(inverse_roots[1], inverse_roots[9]);
    const auto scale = [&s](Vec x) { return reduce(multiply(x, s), kP); };
    for (std::size_t j = 0; j < h; ++j) {
        const Vec p0 = f[j], p1 = f[j + h], p2 = f[j + 2 * h], p3 = f[j + 3 * h];  // < 2P
        const Vec ab = reduce(add(p0, p1), 2 * kP), cd = reduce(add(p2, p3), 2 * kP);
        const Vec amb = reduce(diff(p0, p1), 2 * kP), cmd = multiply(diff(p2, p3), z);
        f[j] = scale(add(ab, cd)), f[j + h] = scale(add(amb, cmd));
        f[j + 2 * h] = scale(diff(ab, cd)), f[j + 3 * h] = scale(diff(amb, cmd));
    }
}

}  // namespace detail

// a * b for a of n and b of m coefficients, n, m >= 1, n + m - 1 <= 2^kMaxLog. Single use.
class Convolution {
public:
    Convolution(std::size_t n, std::size_t m)
        : n_(n), m_(m), lg_(std::max(6, int(std::bit_width(n + m - 2)))) {
        if (n == 0 || m == 0 || lg_ > kMaxLog) std::abort();
        const std::size_t len = length(), words = 2 * (len + kPadding) + 2 * detail::table_words(lg_);
        constexpr std::size_t kHuge = std::size_t(1) << 21;
        bytes_ = (words * sizeof(std::uint32_t) + kHuge - 1) / kHuge * kHuge + kHuge;
        region_ = ::mmap(nullptr, bytes_, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (region_ == MAP_FAILED) std::abort();
        const std::uintptr_t aligned = (reinterpret_cast<std::uintptr_t>(region_) + kHuge - 1) & ~(kHuge - 1);
        auto* start = reinterpret_cast<std::uint32_t*>(aligned);
#ifdef MADV_HUGEPAGE
        ::madvise(start, bytes_ - kHuge, MADV_HUGEPAGE);
#endif
        a_ = start;
        b_ = a_ + len + kPadding;
        roots_ = b_ + len + kPadding;
        inverse_roots_ = roots_ + detail::table_words(lg_);
    }

    ~Convolution() { ::munmap(region_, bytes_); }

    Convolution(const Convolution&) = delete;
    Convolution& operator=(const Convolution&) = delete;

    // The factors, zero-filled: n and m coefficients < kModulus.
    std::uint32_t* a() { return a_; }
    std::uint32_t* b() { return b_; }

    // The n + m - 1 coefficients of a * b, canonical, in a(); b() is destroyed.
    const std::uint32_t* multiply() {
        using namespace detail;
        const std::size_t len = length(), nv = len / 8;
        build_table(roots_, len / 16, kRoots[0]);
        build_table(inverse_roots_, len / 16, kRoots[1]);
        const Recursion recursion(roots_, inverse_roots_);
        const std::uint32_t scale = multiply_mod(power(std::uint32_t(nv), kP - 2), kR);  // undoes nv / 2^32
        auto* a = reinterpret_cast<Vec*>(a_);
        auto* b = reinterpret_cast<Vec*>(b_);
        const bool sparse_a = n_ <= len / 2, sparse_b = m_ <= len / 2;
        if (std::countr_zero(nv) % 2) {  // nv = 2 * 4^j
            const std::size_t h = nv / 2;
            forward_radix2(a, h, sparse_a);
            forward_radix2(b, h, sparse_b);
            recursion.visit(a, b, h, 0);
            recursion.visit(a + h, b + h, h, 1);
            alignas(32) std::uint32_t s[16] = {};  // table layout: s at entry 1
            s[1] = scale;
            s[9] = quotient(scale);
            kernels::scale_radix2(a, h, s);
        } else {  // nv = 4^j
            const std::size_t h = nv / 4;
            forward_radix4(a, h, sparse_a, roots_);
            forward_radix4(b, h, sparse_b, roots_);
            for (std::size_t t = 0; t < 4; ++t) recursion.visit(a + t * h, b + t * h, h, t);
            inverse_radix4(a, h, inverse_roots_, Factor(scale));
        }
        return a_;
    }

private:
    static constexpr std::size_t kPadding = 16;  // words after each factor: the kernels read 4 bytes past

    std::size_t length() const { return std::size_t(1) << lg_; }

    std::size_t n_, m_;
    int lg_;
    void* region_;
    std::size_t bytes_;
    std::uint32_t *a_, *b_, *roots_, *inverse_roots_;
};

}  // namespace ntt
// lib/poly/kernels.hpp
// Generated by lib/poly/gen_kernels.py. Do not edit.
// AVX2 loops of the transform's lowest radix-4 levels and of pruned transforms' column levels as
// inline assembly, scheduled for Zen 3.
// Table layout and arithmetic as lib/ntt's kernels (lib/ntt/notes.md). The forward loops read 4
// bytes past their last vector.

#include <immintrin.h>

#include <cstddef>
#include <cstdint>

namespace poly::kernels {

using Vec = __m256i;

inline constexpr std::uint32_t kP = 998244353, k2P = 2 * kP;

// Forward radix-4 butterflies at h = 4 of count >= 1 groups from group k (16 vectors each),
// values < 4P; table: the twiddle table.
[[gnu::noinline]] inline void forward_h4(Vec* a, std::size_t count, const std::uint32_t* table, std::size_t k) {
    Vec* const end = a + 16 * count;
    const std::uint32_t *tx, *ty;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "mov %[k], %[tx]\n\t"
        "and $-8, %[tx]\n\t"
        "add %[k], %[tx]\n\t"
        "lea (%[table],%[tx],4), %[tx]\n\t"
        "lea (%[k],%[k]), %[ty]\n\t"
        "and $-8, %[ty]\n\t"
        "lea (%[ty],%[k],2), %[ty]\n\t"
        "lea (%[table],%[ty],4), %[ty]\n\t"
        "vbroadcastss 32(%[tx]), %%ymm0\n\t"
        "vbroadcastss (%[tx]), %%ymm1\n\t"
        "vmovdqa 128(%[a]), %%ymm2\n\t"
        "vmovdqa (%[a]), %%ymm3\n\t"
        "vpmuludq 384(%[a]), %%ymm0, %%ymm4\n\t"
        "vpmuludq 388(%[a]), %%ymm0, %%ymm5\n\t"
        "vpmulld 384(%[a]), %%ymm1, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm7\n\t"
        "vpmuludq 256(%[a]), %%ymm0, %%ymm8\n\t"
        "vpminud %%ymm7, %%ymm2, %%ymm7\n\t"
        "vpmuludq 260(%[a]), %%ymm0, %%ymm2\n\t"
        "vpmulld 256(%[a]), %%ymm1, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm10\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpminud %%ymm10, %%ymm3, %%ymm10\n\t"
        "vpblendd $170, %%ymm5, %%ymm4, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm4\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vbroadcastss 32(%[ty]), %%ymm3\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpblendd $170, %%ymm2, %%ymm8, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vbroadcastss (%[ty]), %%ymm8\n\t"
        "vpsubd %%ymm5, %%ymm6, %%ymm5\n\t"
        "vpaddd %%ymm5, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm5, %%ymm4, %%ymm5\n\t"
        "vpsubd %%ymm2, %%ymm9, %%ymm2\n\t"
        "vbroadcastss 36(%[ty]), %%ymm9\n\t"
        "vpsrlq $32, %%ymm7, %%ymm4\n\t"
        "vpsrlq $32, %%ymm5, %%ymm6\n\t"
        "vpaddd %%ymm2, %%ymm10, %%ymm11\n\t"
        "vpsubd %%ymm2, %%ymm10, %%ymm2\n\t"
        "vbroadcastss 4(%[ty]), %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm12\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm13\n\t"
        "vpminud %%ymm12, %%ymm11, %%ymm12\n\t"
        "vpminud %%ymm13, %%ymm2, %%ymm13\n\t"
        "vpmuludq %%ymm3, %%ymm7, %%ymm2\n\t"
        "vpmuludq %%ymm3, %%ymm4, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm12, %%ymm11\n\t"
        "vpmulld %%ymm8, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm2, %%ymm2\n\t"
        "vpblendd $170, %%ymm4, %%ymm2, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm13, %%ymm2\n\t"
        "vpmuludq %%ymm9, %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm4, %%ymm7, %%ymm4\n\t"
        "vmovdqa 32(%[a]), %%ymm7\n\t"
        "vpaddd %%ymm4, %%ymm12, %%ymm12\n\t"
        "vpsubd %%ymm4, %%ymm11, %%ymm4\n\t"
        "vpmuludq %%ymm9, %%ymm5, %%ymm11\n\t"
        "vpmulld %%ymm10, %%ymm5, %%ymm5\n\t"
        "vmovdqa %%ymm12, (%[a])\n\t"
        "vmovdqa 160(%[a]), %%ymm12\n\t"
        "vmovdqa %%ymm4, 128(%[a])\n\t"
        "vpmuludq 288(%[a]), %%ymm0, %%ymm4\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpblendd $170, %%ymm6, %%ymm11, %%ymm6\n\t"
        "vpmuludq 292(%[a]), %%ymm0, %%ymm11\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpblendd $170, %%ymm11, %%ymm4, %%ymm11\n\t"
        "vpmuludq 416(%[a]), %%ymm0, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vpsubd %%ymm6, %%ymm5, %%ymm6\n\t"
        "vpmuludq 420(%[a]), %%ymm0, %%ymm5\n\t"
        "vpaddd %%ymm6, %%ymm13, %%ymm13\n\t"
        "vpsubd %%ymm6, %%ymm2, %%ymm6\n\t"
        "vpmulld 416(%[a]), %%ymm1, %%ymm2\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vmovdqa %%ymm13, 256(%[a])\n\t"
        "vpsubd %%ymm14, %%ymm12, %%ymm13\n\t"
        "vpblendd $170, %%ymm5, %%ymm4, %%ymm5\n\t"
        "vpminud %%ymm13, %%ymm12, %%ymm13\n\t"
        "vmovdqa %%ymm6, 384(%[a])\n\t"
        "vpmulld 288(%[a]), %%ymm1, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm12\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm13, %%ymm4\n\t"
        "vpminud %%ymm12, %%ymm7, %%ymm12\n\t"
        "vpsubd %%ymm11, %%ymm6, %%ymm11\n\t"
        "vpsubd %%ymm5, %%ymm2, %%ymm5\n\t"
        "vpaddd %%ymm11, %%ymm12, %%ymm2\n\t"
        "vpsubd %%ymm11, %%ymm12, %%ymm11\n\t"
        "vpaddd %%ymm5, %%ymm13, %%ymm13\n\t"
        "vpsubd %%ymm5, %%ymm4, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm11, %%ymm12\n\t"
        "vpsrlq $32, %%ymm13, %%ymm6\n\t"
        "vpmuludq %%ymm3, %%ymm13, %%ymm7\n\t"
        "vpmulld %%ymm8, %%ymm13, %%ymm13\n\t"
        "vpminud %%ymm4, %%ymm2, %%ymm4\n\t"
        "vpsrlq $32, %%ymm5, %%ymm2\n\t"
        "vpmuludq %%ymm3, %%ymm6, %%ymm6\n\t"
        "vpminud %%ymm12, %%ymm11, %%ymm12\n\t"
        "vpaddd %%ymm14, %%ymm4, %%ymm11\n\t"
        "vpmuludq %%ymm9, %%ymm2, %%ymm2\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpblendd $170, %%ymm6, %%ymm7, %%ymm6\n\t"
        "vpmuludq %%ymm9, %%ymm5, %%ymm7\n\t"
        "vpmulld %%ymm10, %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpblendd $170, %%ymm2, %%ymm7, %%ymm2\n\t"
        "vpsubd %%ymm6, %%ymm13, %%ymm6\n\t"
        "vmovdqa 64(%[a]), %%ymm13\n\t"
        "vpaddd %%ymm14, %%ymm12, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpaddd %%ymm6, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm6, %%ymm11, %%ymm6\n\t"
        "vmovdqa 192(%[a]), %%ymm11\n\t"
        "vmovdqa %%ymm4, 32(%[a])\n\t"
        "vpmuludq 320(%[a]), %%ymm0, %%ymm4\n\t"
        "vmovdqa %%ymm6, 160(%[a])\n\t"
        "vpmuludq 324(%[a]), %%ymm0, %%ymm6\n\t"
        "vpsubd %%ymm2, %%ymm5, %%ymm2\n\t"
        "vpmuludq 448(%[a]), %%ymm0, %%ymm5\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpaddd %%ymm2, %%ymm12, %%ymm12\n\t"
        "vpsubd %%ymm2, %%ymm7, %%ymm2\n\t"
        "vpmuludq 452(%[a]), %%ymm0, %%ymm7\n\t"
        "vpblendd $170, %%ymm6, %%ymm4, %%ymm6\n\t"
        "vmovdqa %%ymm12, 288(%[a])\n\t"
        "vpmulld 448(%[a]), %%ymm1, %%ymm12\n\t"
        "vpmulld 320(%[a]), %%ymm1, %%ymm4\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vmovdqa %%ymm2, 416(%[a])\n\t"
        "vpblendd $170, %%ymm7, %%ymm5, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm13, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm2\n\t"
        "vpminud %%ymm5, %%ymm13, %%ymm5\n\t"
        "vpminud %%ymm2, %%ymm11, %%ymm2\n\t"
        "vpsubd %%ymm6, %%ymm4, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm4\n\t"
        "vpaddd %%ymm6, %%ymm5, %%ymm11\n\t"
        "vpsubd %%ymm6, %%ymm5, %%ymm6\n\t"
        "vpsubd %%ymm7, %%ymm12, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm12\n\t"
        "vpaddd %%ymm14, %%ymm6, %%ymm5\n\t"
        "vpaddd %%ymm7, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm7, %%ymm4, %%ymm7\n\t"
        "vpminud %%ymm12, %%ymm11, %%ymm12\n\t"
        "vpminud %%ymm5, %%ymm6, %%ymm5\n\t"
        "vpsrlq $32, %%ymm2, %%ymm6\n\t"
        "vpmuludq %%ymm3, %%ymm2, %%ymm11\n\t"
        "vpsrlq $32, %%ymm7, %%ymm4\n\t"
        "vpmuludq %%ymm9, %%ymm7, %%ymm13\n\t"
        "vpmuludq %%ymm3, %%ymm6, %%ymm6\n\t"
        "vpmuludq %%ymm9, %%ymm4, %%ymm4\n\t"
        "vpmulld %%ymm8, %%ymm2, %%ymm2\n\t"
        "vpmulld %%ymm10, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpsrlq $32, %%ymm13, %%ymm13\n\t"
        "vpblendd $170, %%ymm6, %%ymm11, %%ymm6\n\t"
        "vpblendd $170, %%ymm4, %%ymm13, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm12, %%ymm13\n\t"
        "vpaddd %%ymm14, %%ymm5, %%ymm11\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm6, %%ymm2, %%ymm6\n\t"
        "vpsubd %%ymm4, %%ymm7, %%ymm4\n\t"
        "vmovdqa 224(%[a]), %%ymm7\n\t"
        "vmovdqa 96(%[a]), %%ymm2\n\t"
        "vpaddd %%ymm6, %%ymm12, %%ymm12\n\t"
        "vpsubd %%ymm6, %%ymm13, %%ymm6\n\t"
        "vpaddd %%ymm4, %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm4, %%ymm11, %%ymm4\n\t"
        "vpmuludq 480(%[a]), %%ymm0, %%ymm11\n\t"
        "vpmuludq 352(%[a]), %%ymm0, %%ymm13\n\t"
        "vmovdqa %%ymm12, 64(%[a])\n\t"
        "vpmuludq 484(%[a]), %%ymm0, %%ymm12\n\t"
        "vpmuludq 356(%[a]), %%ymm0, %%ymm0\n\t"
        "vmovdqa %%ymm6, 192(%[a])\n\t"
        "vpmulld 480(%[a]), %%ymm1, %%ymm6\n\t"
        "vpmulld 352(%[a]), %%ymm1, %%ymm1\n\t"
        "vmovdqa %%ymm5, 320(%[a])\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpsrlq $32, %%ymm13, %%ymm13\n\t"
        "vmovdqa %%ymm4, 448(%[a])\n\t"
        "vpblendd $170, %%ymm12, %%ymm11, %%ymm12\n\t"
        "vpblendd $170, %%ymm0, %%ymm13, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm12, %%ymm12\n\t"
        "vpmulld %%ymm15, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm13\n\t"
        "vpminud %%ymm13, %%ymm7, %%ymm13\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm7\n\t"
        "vpsubd %%ymm12, %%ymm6, %%ymm12\n\t"
        "vpaddd %%ymm14, %%ymm13, %%ymm6\n\t"
        "vpminud %%ymm7, %%ymm2, %%ymm7\n\t"
        "vpsubd %%ymm0, %%ymm1, %%ymm0\n\t"
        "vpaddd %%ymm12, %%ymm13, %%ymm13\n\t"
        "vpsubd %%ymm12, %%ymm6, %%ymm12\n\t"
        "vpaddd %%ymm0, %%ymm7, %%ymm6\n\t"
        "vpsubd %%ymm0, %%ymm7, %%ymm0\n\t"
        "vpsrlq $32, %%ymm13, %%ymm7\n\t"
        "vpmuludq %%ymm3, %%ymm13, %%ymm1\n\t"
        "vpsrlq $32, %%ymm12, %%ymm2\n\t"
        "vpmuludq %%ymm9, %%ymm12, %%ymm11\n\t"
        "vpmuludq %%ymm3, %%ymm7, %%ymm3\n\t"
        "vpmuludq %%ymm9, %%ymm2, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm7\n\t"
        "vpmulld %%ymm8, %%ymm13, %%ymm8\n\t"
        "vpmulld %%ymm10, %%ymm12, %%ymm10\n\t"
        "vpminud %%ymm2, %%ymm6, %%ymm2\n\t"
        "vpminud %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm6\n\t"
        "vpblendd $170, %%ymm3, %%ymm1, %%ymm3\n\t"
        "vpblendd $170, %%ymm9, %%ymm11, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm3, %%ymm8, %%ymm3\n\t"
        "vpsubd %%ymm9, %%ymm10, %%ymm9\n\t"
        "vpaddd %%ymm3, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm3, %%ymm0, %%ymm3\n\t"
        "vpaddd %%ymm9, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm9, %%ymm6, %%ymm9\n\t"
        "vmovdqa %%ymm2, 96(%[a])\n\t"
        "vmovdqa %%ymm3, 224(%[a])\n\t"
        "vmovdqa %%ymm7, 352(%[a])\n\t"
        "vmovdqa %%ymm9, 480(%[a])\n\t"
        "add $512, %[a]\n\t"
        "inc %[k]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a), [k] "+r"(k), [tx] "=&r"(tx), [ty] "=&r"(ty)
        : [end] "r"(end), [table] "r"(table), [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// Inverse radix-4 butterflies at h = 4 of count >= 1 groups from group k, values < 2P;
// table: the inverse twiddle table.
[[gnu::noinline]] inline void inverse_h4(Vec* a, std::size_t count, const std::uint32_t* table, std::size_t k) {
    Vec* const end = a + 16 * count;
    const std::uint32_t *tx, *ty;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "mov %[k], %[tx]\n\t"
        "and $-8, %[tx]\n\t"
        "add %[k], %[tx]\n\t"
        "lea (%[table],%[tx],4), %[tx]\n\t"
        "lea (%[k],%[k]), %[ty]\n\t"
        "and $-8, %[ty]\n\t"
        "lea (%[ty],%[k],2), %[ty]\n\t"
        "lea (%[table],%[ty],4), %[ty]\n\t"
        "vmovdqa (%[a]), %%ymm0\n\t"
        "vmovdqa 256(%[a]), %%ymm1\n\t"
        "vbroadcastss 32(%[ty]), %%ymm2\n\t"
        "vbroadcastss (%[ty]), %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm4\n\t"
        "vpaddd 128(%[a]), %%ymm0, %%ymm0\n\t"
        "vpsubd 128(%[a]), %%ymm4, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm6\n\t"
        "vpaddd 384(%[a]), %%ymm1, %%ymm1\n\t"
        "vbroadcastss 36(%[ty]), %%ymm7\n\t"
        "vpsrlq $32, %%ymm4, %%ymm8\n\t"
        "vpmuludq %%ymm2, %%ymm4, %%ymm9\n\t"
        "vpsubd 384(%[a]), %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm3, %%ymm4, %%ymm4\n\t"
        "vbroadcastss 4(%[ty]), %%ymm10\n\t"
        "vpmuludq %%ymm2, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm5, %%ymm11\n\t"
        "vpminud %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm0\n\t"
        "vpminud %%ymm0, %%ymm1, %%ymm0\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpaddd %%ymm0, %%ymm6, %%ymm1\n\t"
        "vpblendd $170, %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm6, %%ymm6\n\t"
        "vpminud %%ymm9, %%ymm1, %%ymm9\n\t"
        "vbroadcastss 32(%[tx]), %%ymm1\n\t"
        "vpsubd %%ymm0, %%ymm6, %%ymm0\n\t"
        "vmovdqa %%ymm9, (%[a])\n\t"
        "vpsrlq $32, %%ymm0, %%ymm9\n\t"
        "vpmuludq %%ymm7, %%ymm5, %%ymm6\n\t"
        "vpmuludq %%ymm7, %%ymm11, %%ymm11\n\t"
        "vpsubd %%ymm8, %%ymm4, %%ymm8\n\t"
        "vpmulld %%ymm10, %%ymm5, %%ymm5\n\t"
        "vbroadcastss (%[tx]), %%ymm4\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpblendd $170, %%ymm11, %%ymm6, %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vpmuludq %%ymm1, %%ymm0, %%ymm12\n\t"
        "vpmuludq %%ymm1, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm11, %%ymm5, %%ymm11\n\t"
        "vpsubd %%ymm11, %%ymm6, %%ymm6\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vpmulld %%ymm4, %%ymm0, %%ymm0\n\t"
        "vpaddd %%ymm11, %%ymm8, %%ymm11\n\t"
        "vpsrlq $32, %%ymm6, %%ymm8\n\t"
        "vpmuludq %%ymm1, %%ymm6, %%ymm5\n\t"
        "vpblendd $170, %%ymm9, %%ymm12, %%ymm9\n\t"
        "vpmulld %%ymm4, %%ymm6, %%ymm6\n\t"
        "vmovdqa 32(%[a]), %%ymm12\n\t"
        "vpmuludq %%ymm1, %%ymm8, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm13\n\t"
        "vpminud %%ymm13, %%ymm11, %%ymm13\n\t"
        "vmovdqa 288(%[a]), %%ymm11\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vmovdqa %%ymm13, 128(%[a])\n\t"
        "vpblendd $170, %%ymm8, %%ymm5, %%ymm8\n\t"
        "vpsubd %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vmovdqa %%ymm9, 256(%[a])\n\t"
        "vpsubd %%ymm8, %%ymm6, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm12, %%ymm6\n\t"
        "vpaddd 160(%[a]), %%ymm12, %%ymm12\n\t"
        "vmovdqa %%ymm8, 384(%[a])\n\t"
        "vpsubd 160(%[a]), %%ymm6, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm11, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm12, %%ymm9\n\t"
        "vpaddd 416(%[a]), %%ymm11, %%ymm11\n\t"
        "vpsrlq $32, %%ymm6, %%ymm0\n\t"
        "vpmuludq %%ymm2, %%ymm6, %%ymm5\n\t"
        "vpsubd 416(%[a]), %%ymm8, %%ymm8\n\t"
        "vpmulld %%ymm3, %%ymm6, %%ymm6\n\t"
        "vpmuludq %%ymm2, %%ymm0, %%ymm0\n\t"
        "vpsrlq $32, %%ymm8, %%ymm13\n\t"
        "vpminud %%ymm9, %%ymm12, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm12\n\t"
        "vpmuludq %%ymm7, %%ymm13, %%ymm13\n\t"
        "vpminud %%ymm12, %%ymm11, %%ymm12\n\t"
        "vpmuludq %%ymm7, %%ymm8, %%ymm11\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm10, %%ymm8, %%ymm8\n\t"
        "vpblendd $170, %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm5\n\t"
        "vpaddd %%ymm12, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpmulld %%ymm15, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm12, %%ymm5, %%ymm12\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm5\n\t"
        "vpblendd $170, %%ymm13, %%ymm11, %%ymm13\n\t"
        "vpminud %%ymm5, %%ymm9, %%ymm5\n\t"
        "vpsrlq $32, %%ymm12, %%ymm9\n\t"
        "vpmuludq %%ymm1, %%ymm12, %%ymm11\n\t"
        "vpmulld %%ymm15, %%ymm13, %%ymm13\n\t"
        "vpmuludq %%ymm1, %%ymm9, %%ymm9\n\t"
        "vmovdqa %%ymm5, 32(%[a])\n\t"
        "vpsubd %%ymm0, %%ymm6, %%ymm0\n\t"
        "vpmulld %%ymm4, %%ymm12, %%ymm12\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm6\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpsubd %%ymm13, %%ymm8, %%ymm13\n\t"
        "vpblendd $170, %%ymm9, %%ymm11, %%ymm9\n\t"
        "vpsubd %%ymm13, %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpaddd %%ymm13, %%ymm0, %%ymm13\n\t"
        "vmovdqa 64(%[a]), %%ymm0\n\t"
        "vpsrlq $32, %%ymm6, %%ymm11\n\t"
        "vpmuludq %%ymm1, %%ymm6, %%ymm8\n\t"
        "vpmulld %%ymm4, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm13, %%ymm5\n\t"
        "vpmuludq %%ymm1, %%ymm11, %%ymm11\n\t"
        "vpminud %%ymm5, %%ymm13, %%ymm5\n\t"
        "vmovdqa 320(%[a]), %%ymm13\n\t"
        "vpsubd %%ymm9, %%ymm12, %%ymm9\n\t"
        "vmovdqa %%ymm5, 160(%[a])\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vmovdqa %%ymm9, 288(%[a])\n\t"
        "vpblendd $170, %%ymm11, %%ymm8, %%ymm11\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm8\n\t"
        "vpaddd 192(%[a]), %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm11, %%ymm6, %%ymm11\n\t"
        "vpsubd 192(%[a]), %%ymm8, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm13, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm9\n\t"
        "vpaddd 448(%[a]), %%ymm13, %%ymm13\n\t"
        "vmovdqa %%ymm11, 416(%[a])\n\t"
        "vpsrlq $32, %%ymm8, %%ymm11\n\t"
        "vpmuludq %%ymm2, %%ymm8, %%ymm5\n\t"
        "vpsubd 448(%[a]), %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm3, %%ymm8, %%ymm8\n\t"
        "vpmuludq %%ymm2, %%ymm11, %%ymm11\n\t"
        "vpsrlq $32, %%ymm6, %%ymm12\n\t"
        "vpminud %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm13, %%ymm0\n\t"
        "vpmuludq %%ymm7, %%ymm12, %%ymm12\n\t"
        "vpminud %%ymm0, %%ymm13, %%ymm0\n\t"
        "vpmuludq %%ymm7, %%ymm6, %%ymm13\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm10, %%ymm6, %%ymm6\n\t"
        "vpblendd $170, %%ymm11, %%ymm5, %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm5\n\t"
        "vpaddd %%ymm0, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm13, %%ymm13\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vpsubd %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm5\n\t"
        "vpblendd $170, %%ymm12, %%ymm13, %%ymm12\n\t"
        "vpminud %%ymm5, %%ymm9, %%ymm5\n\t"
        "vpsrlq $32, %%ymm0, %%ymm9\n\t"
        "vpmuludq %%ymm1, %%ymm0, %%ymm13\n\t"
        "vpmulld %%ymm15, %%ymm12, %%ymm12\n\t"
        "vpmuludq %%ymm1, %%ymm9, %%ymm9\n\t"
        "vmovdqa %%ymm5, 64(%[a])\n\t"
        "vpsubd %%ymm11, %%ymm8, %%ymm11\n\t"
        "vpmulld %%ymm4, %%ymm0, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm11, %%ymm8\n\t"
        "vpsrlq $32, %%ymm13, %%ymm13\n\t"
        "vpsubd %%ymm12, %%ymm6, %%ymm12\n\t"
        "vpblendd $170, %%ymm9, %%ymm13, %%ymm9\n\t"
        "vpsubd %%ymm12, %%ymm8, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpaddd %%ymm12, %%ymm11, %%ymm12\n\t"
        "vmovdqa 96(%[a]), %%ymm11\n\t"
        "vpsrlq $32, %%ymm8, %%ymm13\n\t"
        "vpmuludq %%ymm1, %%ymm8, %%ymm6\n\t"
        "vpmulld %%ymm4, %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm12, %%ymm5\n\t"
        "vpmuludq %%ymm1, %%ymm13, %%ymm13\n\t"
        "vpminud %%ymm5, %%ymm12, %%ymm5\n\t"
        "vmovdqa 352(%[a]), %%ymm12\n\t"
        "vpsubd %%ymm9, %%ymm0, %%ymm9\n\t"
        "vmovdqa %%ymm5, 192(%[a])\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vmovdqa %%ymm9, 320(%[a])\n\t"
        "vpblendd $170, %%ymm13, %%ymm6, %%ymm13\n\t"
        "vpmulld %%ymm15, %%ymm13, %%ymm13\n\t"
        "vpaddd %%ymm14, %%ymm11, %%ymm6\n\t"
        "vpaddd 224(%[a]), %%ymm11, %%ymm11\n\t"
        "vpsubd %%ymm13, %%ymm8, %%ymm13\n\t"
        "vpsubd 224(%[a]), %%ymm6, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm12, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm9\n\t"
        "vpaddd 480(%[a]), %%ymm12, %%ymm12\n\t"
        "vmovdqa %%ymm13, 448(%[a])\n\t"
        "vpsrlq $32, %%ymm6, %%ymm13\n\t"
        "vpmuludq %%ymm2, %%ymm6, %%ymm5\n\t"
        "vpsubd 480(%[a]), %%ymm8, %%ymm8\n\t"
        "vpmulld %%ymm3, %%ymm6, %%ymm3\n\t"
        "vpmuludq %%ymm2, %%ymm13, %%ymm2\n\t"
        "vpsrlq $32, %%ymm8, %%ymm13\n\t"
        "vpmuludq %%ymm7, %%ymm8, %%ymm6\n\t"
        "vpminud %%ymm9, %%ymm11, %%ymm9\n\t"
        "vpmuludq %%ymm7, %%ymm13, %%ymm7\n\t"
        "vpmulld %%ymm10, %%ymm8, %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm12, %%ymm8\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpminud %%ymm8, %%ymm12, %%ymm8\n\t"
        "vpblendd $170, %%ymm2, %%ymm5, %%ymm2\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm5\n\t"
        "vpaddd %%ymm8, %%ymm9, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpblendd $170, %%ymm7, %%ymm6, %%ymm7\n\t"
        "vpsubd %%ymm8, %%ymm5, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm8, %%ymm6\n\t"
        "vpmuludq %%ymm1, %%ymm8, %%ymm12\n\t"
        "vpminud %%ymm5, %%ymm9, %%ymm5\n\t"
        "vpmuludq %%ymm1, %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm4, %%ymm8, %%ymm8\n\t"
        "vmovdqa %%ymm5, 96(%[a])\n\t"
        "vpsubd %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpsubd %%ymm7, %%ymm10, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm10\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vpsubd %%ymm7, %%ymm10, %%ymm10\n\t"
        "vpblendd $170, %%ymm6, %%ymm12, %%ymm6\n\t"
        "vpaddd %%ymm7, %%ymm2, %%ymm7\n\t"
        "vpsrlq $32, %%ymm10, %%ymm2\n\t"
        "vpmuludq %%ymm1, %%ymm10, %%ymm12\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm3\n\t"
        "vpmuludq %%ymm1, %%ymm2, %%ymm1\n\t"
        "vpmulld %%ymm4, %%ymm10, %%ymm4\n\t"
        "vpminud %%ymm3, %%ymm7, %%ymm3\n\t"
        "vmovdqa %%ymm3, 224(%[a])\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vpsubd %%ymm6, %%ymm8, %%ymm6\n\t"
        "vpblendd $170, %%ymm1, %%ymm12, %%ymm1\n\t"
        "vmovdqa %%ymm6, 352(%[a])\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm1, %%ymm4, %%ymm1\n\t"
        "vmovdqa %%ymm1, 480(%[a])\n\t"
        "add $512, %[a]\n\t"
        "inc %[k]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a), [k] "+r"(k), [tx] "=&r"(tx), [ty] "=&r"(ty)
        : [end] "r"(end), [table] "r"(table), [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// Forward radix-4 butterflies at h = 1 of count groups from group k (4 vectors each),
// canonical outputs: the leaves. count and k multiples of 8; x, y: slots k and 2k of the table.
[[gnu::noinline]] inline void forward_bottom(Vec* a, std::size_t count, const std::uint32_t* x, const std::uint32_t* y) {
    Vec* const end = a + 4 * count;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vbroadcastss 32(%[x]), %%ymm0\n\t"
        "vbroadcastss (%[x]), %%ymm1\n\t"
        "vmovdqa 32(%[a]), %%ymm2\n\t"
        "vbroadcastss 32(%[y]), %%ymm3\n\t"
        "vbroadcastss 36(%[y]), %%ymm4\n\t"
        "vmovdqa (%[a]), %%ymm5\n\t"
        "vbroadcastss (%[y]), %%ymm6\n\t"
        "vpmuludq 96(%[a]), %%ymm0, %%ymm7\n\t"
        "vpmuludq 100(%[a]), %%ymm0, %%ymm8\n\t"
        "vpmulld 96(%[a]), %%ymm1, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm10\n\t"
        "vpmuludq 64(%[a]), %%ymm0, %%ymm11\n\t"
        "vpminud %%ymm10, %%ymm2, %%ymm10\n\t"
        "vpmuludq 68(%[a]), %%ymm0, %%ymm0\n\t"
        "vbroadcastss 4(%[y]), %%ymm2\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm12\n\t"
        "vpmulld 64(%[a]), %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm13\n\t"
        "vpblendd $170, %%ymm8, %%ymm7, %%ymm8\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpminud %%ymm13, %%ymm5, %%ymm13\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpblendd $170, %%ymm0, %%ymm11, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpaddd %%ymm8, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm8, %%ymm12, %%ymm8\n\t"
        "vpsubd %%ymm0, %%ymm1, %%ymm0\n\t"
        "vpsrlq $32, %%ymm10, %%ymm1\n\t"
        "vpmuludq %%ymm3, %%ymm10, %%ymm12\n\t"
        "vpsrlq $32, %%ymm8, %%ymm9\n\t"
        "vpmuludq %%ymm4, %%ymm8, %%ymm11\n\t"
        "vpmuludq %%ymm3, %%ymm1, %%ymm3\n\t"
        "vpmuludq %%ymm4, %%ymm9, %%ymm4\n\t"
        "vpaddd %%ymm0, %%ymm13, %%ymm9\n\t"
        "vpsubd %%ymm0, %%ymm13, %%ymm0\n\t"
        "vpmulld %%ymm6, %%ymm10, %%ymm6\n\t"
        "vpmulld %%ymm2, %%ymm8, %%ymm2\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm10\n\t"
        "vmovdqa 160(%[a]), %%ymm13\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpminud %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpminud %%ymm10, %%ymm0, %%ymm10\n\t"
        "vbroadcastss 36(%[x]), %%ymm0\n\t"
        "vmovdqa 128(%[a]), %%ymm9\n\t"
        "vpblendd $170, %%ymm3, %%ymm12, %%ymm3\n\t"
        "vpblendd $170, %%ymm4, %%ymm11, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm12\n\t"
        "vbroadcastss 4(%[x]), %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm3, %%ymm6, %%ymm3\n\t"
        "vpsubd %%ymm4, %%ymm2, %%ymm4\n\t"
        "vpaddd %%ymm3, %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm3, %%ymm11, %%ymm3\n\t"
        "vpaddd %%ymm4, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm4, %%ymm12, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm13, %%ymm12\n\t"
        "vpsubd %%ymm14, %%ymm8, %%ymm11\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm2\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm6\n\t"
        "vpmuludq 224(%[a]), %%ymm0, %%ymm5\n\t"
        "vpmuludq 228(%[a]), %%ymm0, %%ymm7\n\t"
        "vpminud %%ymm12, %%ymm13, %%ymm12\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm13\n\t"
        "vpminud %%ymm13, %%ymm9, %%ymm13\n\t"
        "vpminud %%ymm11, %%ymm8, %%ymm11\n\t"
        "vpminud %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpminud %%ymm6, %%ymm10, %%ymm6\n\t"
        "vbroadcastss 40(%[y]), %%ymm10\n\t"
        "vpmulld 224(%[a]), %%ymm1, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm12, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm9\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpmulld 192(%[a]), %%ymm1, %%ymm1\n\t"
        "vpminud %%ymm9, %%ymm4, %%ymm9\n\t"
        "vpmuludq 192(%[a]), %%ymm0, %%ymm4\n\t"
        "vpblendd $170, %%ymm7, %%ymm5, %%ymm7\n\t"
        "vpmuludq 196(%[a]), %%ymm0, %%ymm0\n\t"
        "vbroadcastss 44(%[y]), %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpblendd $170, %%ymm0, %%ymm4, %%ymm0\n\t"
        "vbroadcastss 8(%[y]), %%ymm4\n\t"
        "vpsubd %%ymm7, %%ymm3, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm0, %%ymm0\n\t"
        "vbroadcastss 12(%[y]), %%ymm3\n\t"
        "vpaddd %%ymm7, %%ymm12, %%ymm12\n\t"
        "vpsubd %%ymm7, %%ymm8, %%ymm7\n\t"
        "vpsubd %%ymm15, %%ymm11, %%ymm8\n\t"
        "vpminud %%ymm8, %%ymm11, %%ymm8\n\t"
        "vpsrlq $32, %%ymm12, %%ymm11\n\t"
        "vpmuludq %%ymm10, %%ymm11, %%ymm11\n\t"
        "vpsubd %%ymm0, %%ymm1, %%ymm0\n\t"
        "vmovdqa %%ymm8, (%[a])\n\t"
        "vpmuludq %%ymm10, %%ymm12, %%ymm10\n\t"
        "vpsrlq $32, %%ymm7, %%ymm8\n\t"
        "vpmuludq %%ymm5, %%ymm8, %%ymm8\n\t"
        "vpmuludq %%ymm5, %%ymm7, %%ymm5\n\t"
        "vpaddd %%ymm0, %%ymm13, %%ymm1\n\t"
        "vpsubd %%ymm0, %%ymm13, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm13\n\t"
        "vpsrlq $32, %%ymm10, %%ymm10\n\t"
        "vpminud %%ymm13, %%ymm1, %%ymm13\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm1\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpblendd $170, %%ymm11, %%ymm10, %%ymm11\n\t"
        "vpmulld %%ymm4, %%ymm12, %%ymm4\n\t"
        "vpminud %%ymm1, %%ymm0, %%ymm1\n\t"
        "vpblendd $170, %%ymm8, %%ymm5, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vpmulld %%ymm3, %%ymm7, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm13, %%ymm7\n\t"
        "vmovdqa 256(%[a]), %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm0\n\t"
        "vpsubd %%ymm15, %%ymm2, %%ymm12\n\t"
        "vpsubd %%ymm15, %%ymm6, %%ymm10\n\t"
        "vpminud %%ymm12, %%ymm2, %%ymm12\n\t"
        "vpminud %%ymm10, %%ymm6, %%ymm10\n\t"
        "vbroadcastss 40(%[x]), %%ymm6\n\t"
        "vmovdqa 288(%[a]), %%ymm2\n\t"
        "vpsubd %%ymm11, %%ymm4, %%ymm11\n\t"
        "vmovdqa %%ymm12, 32(%[a])\n\t"
        "vbroadcastss 8(%[x]), %%ymm12\n\t"
        "vpsubd %%ymm15, %%ymm9, %%ymm4\n\t"
        "vpsubd %%ymm8, %%ymm3, %%ymm8\n\t"
        "vpaddd %%ymm11, %%ymm13, %%ymm13\n\t"
        "vpsubd %%ymm11, %%ymm7, %%ymm11\n\t"
        "vpminud %%ymm4, %%ymm9, %%ymm4\n\t"
        "vmovdqa %%ymm10, 64(%[a])\n\t"
        "vpaddd %%ymm8, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm13, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm10\n\t"
        "vmovdqa %%ymm4, 96(%[a])\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm8, %%ymm9\n\t"
        "vpminud %%ymm0, %%ymm13, %%ymm0\n\t"
        "vpminud %%ymm10, %%ymm11, %%ymm10\n\t"
        "vpminud %%ymm4, %%ymm1, %%ymm4\n\t"
        "vpminud %%ymm9, %%ymm8, %%ymm9\n\t"
        "vpsubd %%ymm15, %%ymm0, %%ymm8\n\t"
        "vpsubd %%ymm15, %%ymm10, %%ymm1\n\t"
        "vbroadcastss 48(%[y]), %%ymm11\n\t"
        "vpsubd %%ymm15, %%ymm4, %%ymm13\n\t"
        "vpsubd %%ymm15, %%ymm9, %%ymm7\n\t"
        "vpminud %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpminud %%ymm1, %%ymm10, %%ymm1\n\t"
        "vbroadcastss 16(%[y]), %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm0\n\t"
        "vpminud %%ymm13, %%ymm4, %%ymm13\n\t"
        "vpminud %%ymm7, %%ymm9, %%ymm7\n\t"
        "vmovdqa %%ymm8, 128(%[a])\n\t"
        "vpmuludq 352(%[a]), %%ymm6, %%ymm8\n\t"
        "vpmuludq 356(%[a]), %%ymm6, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm4\n\t"
        "vpminud %%ymm0, %%ymm5, %%ymm0\n\t"
        "vmovdqa %%ymm1, 160(%[a])\n\t"
        "vbroadcastss 52(%[y]), %%ymm1\n\t"
        "vpmulld 352(%[a]), %%ymm12, %%ymm5\n\t"
        "vpminud %%ymm4, %%ymm2, %%ymm4\n\t"
        "vmovdqa %%ymm13, 192(%[a])\n\t"
        "vpmuludq 320(%[a]), %%ymm6, %%ymm13\n\t"
        "vpmuludq 324(%[a]), %%ymm6, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm4, %%ymm2\n\t"
        "vmovdqa %%ymm7, 224(%[a])\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vbroadcastss 20(%[y]), %%ymm7\n\t"
        "vpmulld 320(%[a]), %%ymm12, %%ymm12\n\t"
        "vpblendd $170, %%ymm9, %%ymm8, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm13, %%ymm13\n\t"
        "vpblendd $170, %%ymm6, %%ymm13, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm9, %%ymm5, %%ymm9\n\t"
        "vpaddd %%ymm9, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm9, %%ymm2, %%ymm9\n\t"
        "vpsrlq $32, %%ymm4, %%ymm2\n\t"
        "vpmuludq %%ymm11, %%ymm4, %%ymm5\n\t"
        "vpsrlq $32, %%ymm9, %%ymm13\n\t"
        "vpmuludq %%ymm1, %%ymm9, %%ymm8\n\t"
        "vpmuludq %%ymm11, %%ymm2, %%ymm11\n\t"
        "vpmuludq %%ymm1, %%ymm13, %%ymm1\n\t"
        "vpsubd %%ymm6, %%ymm12, %%ymm6\n\t"
        "vpaddd %%ymm6, %%ymm0, %%ymm12\n\t"
        "vpsubd %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpmulld %%ymm10, %%ymm4, %%ymm10\n\t"
        "vpmulld %%ymm7, %%ymm9, %%ymm7\n\t"
        "vmovdqa 384(%[a]), %%ymm9\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm12, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm6, %%ymm0\n\t"
        "vbroadcastss 44(%[x]), %%ymm13\n\t"
        "vmovdqa 416(%[a]), %%ymm2\n\t"
        "vpblendd $170, %%ymm11, %%ymm5, %%ymm11\n\t"
        "vpblendd $170, %%ymm1, %%ymm8, %%ymm1\n\t"
        "vpminud %%ymm4, %%ymm12, %%ymm4\n\t"
        "vpminud %%ymm0, %%ymm6, %%ymm0\n\t"
        "vbroadcastss 12(%[x]), %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpaddd %%ymm14, %%ymm4, %%ymm12\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm8\n\t"
        "vpsubd %%ymm11, %%ymm10, %%ymm11\n\t"
        "vpsubd %%ymm1, %%ymm7, %%ymm1\n\t"
        "vpaddd %%ymm11, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm11, %%ymm12, %%ymm11\n\t"
        "vpaddd %%ymm1, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm1, %%ymm8, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm12\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm10\n\t"
        "vpmuludq 480(%[a]), %%ymm13, %%ymm5\n\t"
        "vpmuludq 484(%[a]), %%ymm13, %%ymm3\n\t"
        "vpminud %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm9\n\t"
        "vpminud %%ymm12, %%ymm4, %%ymm12\n\t"
        "vpminud %%ymm7, %%ymm11, %%ymm7\n\t"
        "vpminud %%ymm10, %%ymm0, %%ymm10\n\t"
        "vpminud %%ymm9, %%ymm1, %%ymm9\n\t"
        "vbroadcastss 56(%[y]), %%ymm1\n\t"
        "vpmulld 480(%[a]), %%ymm6, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm11\n\t"
        "vpsubd %%ymm15, %%ymm12, %%ymm4\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpminud %%ymm11, %%ymm2, %%ymm11\n\t"
        "vpmulld 448(%[a]), %%ymm6, %%ymm6\n\t"
        "vpminud %%ymm4, %%ymm12, %%ymm4\n\t"
        "vbroadcastss 24(%[y]), %%ymm12\n\t"
        "vpblendd $170, %%ymm3, %%ymm5, %%ymm3\n\t"
        "vmovdqa %%ymm4, 256(%[a])\n\t"
        "vbroadcastss 60(%[y]), %%ymm4\n\t"
        "vpmuludq 448(%[a]), %%ymm13, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm11, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpmuludq 452(%[a]), %%ymm13, %%ymm13\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm3, %%ymm0, %%ymm3\n\t"
        "vpblendd $170, %%ymm13, %%ymm5, %%ymm13\n\t"
        "vbroadcastss 28(%[y]), %%ymm5\n\t"
        "vpsubd %%ymm15, %%ymm7, %%ymm0\n\t"
        "vpaddd %%ymm3, %%ymm11, %%ymm11\n\t"
        "vpsubd %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpmulld %%ymm15, %%ymm13, %%ymm13\n\t"
        "vpminud %%ymm0, %%ymm7, %%ymm0\n\t"
        "vpsrlq $32, %%ymm11, %%ymm7\n\t"
        "vpmuludq %%ymm1, %%ymm11, %%ymm2\n\t"
        "vmovdqa %%ymm0, 288(%[a])\n\t"
        "vpmuludq %%ymm1, %%ymm7, %%ymm1\n\t"
        "vpmulld %%ymm12, %%ymm11, %%ymm12\n\t"
        "vpsrlq $32, %%ymm3, %%ymm11\n\t"
        "vpsubd %%ymm15, %%ymm10, %%ymm7\n\t"
        "vpmuludq %%ymm4, %%ymm11, %%ymm11\n\t"
        "vpsubd %%ymm13, %%ymm6, %%ymm13\n\t"
        "vpminud %%ymm7, %%ymm10, %%ymm7\n\t"
        "vpmuludq %%ymm4, %%ymm3, %%ymm4\n\t"
        "vpsrlq $32, %%ymm2, %%ymm2\n\t"
        "vpaddd %%ymm13, %%ymm8, %%ymm10\n\t"
        "vpsubd %%ymm13, %%ymm8, %%ymm13\n\t"
        "vpsubd %%ymm15, %%ymm9, %%ymm8\n\t"
        "vmovdqa %%ymm7, 320(%[a])\n\t"
        "vpblendd $170, %%ymm1, %%ymm2, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm13, %%ymm7\n\t"
        "vpminud %%ymm8, %%ymm9, %%ymm8\n\t"
        "vmovdqa 544(%[a]), %%ymm9\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpminud %%ymm2, %%ymm10, %%ymm2\n\t"
        "vpminud %%ymm7, %%ymm13, %%ymm7\n\t"
        "vmovdqa %%ymm8, 352(%[a])\n\t"
        "vbroadcastss 48(%[x]), %%ymm8\n\t"
        "vmovdqa 512(%[a]), %%ymm13\n\t"
        "vbroadcastss 16(%[x]), %%ymm10\n\t"
        "vpblendd $170, %%ymm11, %%ymm4, %%ymm11\n\t"
        "vpmulld %%ymm5, %%ymm3, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vpsubd %%ymm1, %%ymm12, %%ymm1\n\t"
        "vpaddd %%ymm1, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm1, %%ymm3, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm3\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm12\n\t"
        "vpsubd %%ymm11, %%ymm5, %%ymm11\n\t"
        "vpminud %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpminud %%ymm12, %%ymm1, %%ymm12\n\t"
        "vpaddd %%ymm11, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm11, %%ymm4, %%ymm11\n\t"
        "vpsubd %%ymm15, %%ymm3, %%ymm4\n\t"
        "vpsubd %%ymm15, %%ymm12, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm2\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm6\n\t"
        "vpminud %%ymm4, %%ymm3, %%ymm4\n\t"
        "vpmuludq 608(%[a]), %%ymm8, %%ymm3\n\t"
        "vpmuludq 612(%[a]), %%ymm8, %%ymm0\n\t"
        "vpminud %%ymm2, %%ymm9, %%ymm2\n\t"
        "vpsubd %%ymm14, %%ymm13, %%ymm9\n\t"
        "vmovdqa %%ymm4, 384(%[a])\n\t"
        "vpminud %%ymm9, %%ymm13, %%ymm9\n\t"
        "vpminud %%ymm5, %%ymm7, %%ymm5\n\t"
        "vpminud %%ymm6, %%ymm11, %%ymm6\n\t"
        "vpminud %%ymm1, %%ymm12, %%ymm1\n\t"
        "vbroadcastss 96(%[y]), %%ymm12\n\t"
        "vbroadcastss 64(%[y]), %%ymm11\n\t"
        "vbroadcastss 100(%[y]), %%ymm7\n\t"
        "vpmulld 608(%[a]), %%ymm10, %%ymm13\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm4\n\t"
        "vmovdqa %%ymm1, 416(%[a])\n\t"
        "vpsrlq $32, %%ymm3, %%ymm3\n\t"
        "vpmulld 576(%[a]), %%ymm10, %%ymm10\n\t"
        "vpmuludq 576(%[a]), %%ymm8, %%ymm1\n\t"
        "vpblendd $170, %%ymm0, %%ymm3, %%ymm0\n\t"
        "vpmuludq 580(%[a]), %%ymm8, %%ymm8\n\t"
        "vbroadcastss 68(%[y]), %%ymm3\n\t"
        "vpmulld %%ymm15, %%ymm0, %%ymm0\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm8, %%ymm1, %%ymm8\n\t"
        "vpsubd %%ymm15, %%ymm5, %%ymm1\n\t"
        "vpsubd %%ymm0, %%ymm13, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpminud %%ymm1, %%ymm5, %%ymm1\n\t"
        "vpsubd %%ymm15, %%ymm6, %%ymm5\n\t"
        "vpaddd %%ymm0, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm0, %%ymm4, %%ymm0\n\t"
        "vpminud %%ymm5, %%ymm6, %%ymm5\n\t"
        "vmovdqa %%ymm1, 448(%[a])\n\t"
        "vpsrlq $32, %%ymm2, %%ymm1\n\t"
        "vpmuludq %%ymm12, %%ymm2, %%ymm6\n\t"
        "vpsrlq $32, %%ymm0, %%ymm4\n\t"
        "vpmuludq %%ymm7, %%ymm0, %%ymm13\n\t"
        "vmovdqa %%ymm5, 480(%[a])\n\t"
        "vpmuludq %%ymm12, %%ymm1, %%ymm12\n\t"
        "vpmuludq %%ymm7, %%ymm4, %%ymm7\n\t"
        "vpsubd %%ymm8, %%ymm10, %%ymm8\n\t"
        "vpaddd %%ymm8, %%ymm9, %%ymm10\n\t"
        "vpsubd %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpmulld %%ymm11, %%ymm2, %%ymm11\n\t"
        "vpmulld %%ymm3, %%ymm0, %%ymm3\n\t"
        "vmovdqa 640(%[a]), %%ymm0\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpsrlq $32, %%ymm13, %%ymm13\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm9\n\t"
        "vbroadcastss 52(%[x]), %%ymm4\n\t"
        "vmovdqa 672(%[a]), %%ymm1\n\t"
        "vpblendd $170, %%ymm12, %%ymm6, %%ymm12\n\t"
        "vpblendd $170, %%ymm7, %%ymm13, %%ymm7\n\t"
        "vpminud %%ymm2, %%ymm10, %%ymm2\n\t"
        "vpminud %%ymm9, %%ymm8, %%ymm9\n\t"
        "vbroadcastss 20(%[x]), %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm12, %%ymm12\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm13\n\t"
        "vpsubd %%ymm12, %%ymm11, %%ymm12\n\t"
        "vpsubd %%ymm7, %%ymm3, %%ymm7\n\t"
        "vpaddd %%ymm12, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm12, %%ymm10, %%ymm12\n\t"
        "vpaddd %%ymm7, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm7, %%ymm13, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm13\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm12, %%ymm3\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm11\n\t"
        "vpmuludq 736(%[a]), %%ymm4, %%ymm6\n\t"
        "vpmuludq 740(%[a]), %%ymm4, %%ymm5\n\t"
        "vpminud %%ymm13, %%ymm0, %%ymm13\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm0\n\t"
        "vpminud %%ymm10, %%ymm2, %%ymm10\n\t"
        "vpminud %%ymm3, %%ymm12, %%ymm3\n\t"
        "vpminud %%ymm11, %%ymm9, %%ymm11\n\t"
        "vpminud %%ymm0, %%ymm7, %%ymm0\n\t"
        "vbroadcastss 104(%[y]), %%ymm7\n\t"
        "vpmulld 736(%[a]), %%ymm8, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm12\n\t"
        "vpsubd %%ymm15, %%ymm10, %%ymm2\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpminud %%ymm12, %%ymm1, %%ymm12\n\t"
        "vpmulld 704(%[a]), %%ymm8, %%ymm8\n\t"
        "vpminud %%ymm2, %%ymm10, %%ymm2\n\t"
        "vbroadcastss 72(%[y]), %%ymm10\n\t"
        "vpblendd $170, %%ymm5, %%ymm6, %%ymm5\n\t"
        "vmovdqa %%ymm2, 512(%[a])\n\t"
        "vbroadcastss 108(%[y]), %%ymm2\n\t"
        "vpmuludq 704(%[a]), %%ymm4, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm12, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpmuludq 708(%[a]), %%ymm4, %%ymm4\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm5, %%ymm9, %%ymm5\n\t"
        "vpblendd $170, %%ymm4, %%ymm6, %%ymm4\n\t"
        "vbroadcastss 76(%[y]), %%ymm6\n\t"
        "vpsubd %%ymm15, %%ymm3, %%ymm9\n\t"
        "vpaddd %%ymm5, %%ymm12, %%ymm12\n\t"
        "vpsubd %%ymm5, %%ymm1, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpminud %%ymm9, %%ymm3, %%ymm9\n\t"
        "vpsrlq $32, %%ymm12, %%ymm3\n\t"
        "vpmuludq %%ymm7, %%ymm12, %%ymm1\n\t"
        "vmovdqa %%ymm9, 544(%[a])\n\t"
        "vpmuludq %%ymm7, %%ymm3, %%ymm7\n\t"
        "vpmulld %%ymm10, %%ymm12, %%ymm10\n\t"
        "vpsrlq $32, %%ymm5, %%ymm12\n\t"
        "vpsubd %%ymm15, %%ymm11, %%ymm3\n\t"
        "vpmuludq %%ymm2, %%ymm12, %%ymm12\n\t"
        "vpsubd %%ymm4, %%ymm8, %%ymm4\n\t"
        "vpminud %%ymm3, %%ymm11, %%ymm3\n\t"
        "vpmuludq %%ymm2, %%ymm5, %%ymm2\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpaddd %%ymm4, %%ymm13, %%ymm11\n\t"
        "vpsubd %%ymm4, %%ymm13, %%ymm4\n\t"
        "vpsubd %%ymm15, %%ymm0, %%ymm13\n\t"
        "vmovdqa %%ymm3, 576(%[a])\n\t"
        "vpblendd $170, %%ymm7, %%ymm1, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm1\n\t"
        "vpaddd %%ymm14, %%ymm4, %%ymm3\n\t"
        "vpminud %%ymm13, %%ymm0, %%ymm13\n\t"
        "vmovdqa 800(%[a]), %%ymm0\n\t"
        "vpsrlq $32, %%ymm2, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpminud %%ymm1, %%ymm11, %%ymm1\n\t"
        "vpminud %%ymm3, %%ymm4, %%ymm3\n\t"
        "vmovdqa %%ymm13, 608(%[a])\n\t"
        "vbroadcastss 56(%[x]), %%ymm13\n\t"
        "vmovdqa 768(%[a]), %%ymm4\n\t"
        "vbroadcastss 24(%[x]), %%ymm11\n\t"
        "vpblendd $170, %%ymm12, %%ymm2, %%ymm12\n\t"
        "vpmulld %%ymm6, %%ymm5, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm12, %%ymm12\n\t"
        "vpsubd %%ymm7, %%ymm10, %%ymm7\n\t"
        "vpaddd %%ymm7, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm7, %%ymm5, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm10\n\t"
        "vpsubd %%ymm12, %%ymm6, %%ymm12\n\t"
        "vpminud %%ymm5, %%ymm1, %%ymm5\n\t"
        "vpminud %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpaddd %%ymm12, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm12, %%ymm2, %%ymm12\n\t"
        "vpsubd %%ymm15, %%ymm5, %%ymm2\n\t"
        "vpsubd %%ymm15, %%ymm10, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm12, %%ymm8\n\t"
        "vpminud %%ymm2, %%ymm5, %%ymm2\n\t"
        "vpmuludq 864(%[a]), %%ymm13, %%ymm5\n\t"
        "vpmuludq 868(%[a]), %%ymm13, %%ymm9\n\t"
        "vpminud %%ymm1, %%ymm0, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm0\n\t"
        "vmovdqa %%ymm2, 640(%[a])\n\t"
        "vpminud %%ymm0, %%ymm4, %%ymm0\n\t"
        "vpminud %%ymm6, %%ymm3, %%ymm6\n\t"
        "vpminud %%ymm8, %%ymm12, %%ymm8\n\t"
        "vpminud %%ymm7, %%ymm10, %%ymm7\n\t"
        "vbroadcastss 112(%[y]), %%ymm10\n\t"
        "vbroadcastss 80(%[y]), %%ymm12\n\t"
        "vbroadcastss 116(%[y]), %%ymm3\n\t"
        "vpmulld 864(%[a]), %%ymm11, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm2\n\t"
        "vmovdqa %%ymm7, 672(%[a])\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpmulld 832(%[a]), %%ymm11, %%ymm11\n\t"
        "vpmuludq 832(%[a]), %%ymm13, %%ymm7\n\t"
        "vpblendd $170, %%ymm9, %%ymm5, %%ymm9\n\t"
        "vpmuludq 836(%[a]), %%ymm13, %%ymm13\n\t"
        "vbroadcastss 84(%[y]), %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpblendd $170, %%ymm13, %%ymm7, %%ymm13\n\t"
        "vpsubd %%ymm15, %%ymm6, %%ymm7\n\t"
        "vpsubd %%ymm9, %%ymm4, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm13, %%ymm13\n\t"
        "vpminud %%ymm7, %%ymm6, %%ymm7\n\t"
        "vpsubd %%ymm15, %%ymm8, %%ymm6\n\t"
        "vpaddd %%ymm9, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm9, %%ymm2, %%ymm9\n\t"
        "vpminud %%ymm6, %%ymm8, %%ymm6\n\t"
        "vmovdqa %%ymm7, 704(%[a])\n\t"
        "vpsrlq $32, %%ymm1, %%ymm7\n\t"
        "vpmuludq %%ymm10, %%ymm1, %%ymm8\n\t"
        "vpsrlq $32, %%ymm9, %%ymm2\n\t"
        "vpmuludq %%ymm3, %%ymm9, %%ymm4\n\t"
        "vmovdqa %%ymm6, 736(%[a])\n\t"
        "vpmuludq %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpmuludq %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpsubd %%ymm13, %%ymm11, %%ymm13\n\t"
        "vpaddd %%ymm13, %%ymm0, %%ymm11\n\t"
        "vpsubd %%ymm13, %%ymm0, %%ymm13\n\t"
        "vpmulld %%ymm12, %%ymm1, %%ymm12\n\t"
        "vpmulld %%ymm5, %%ymm9, %%ymm5\n\t"
        "vmovdqa 896(%[a]), %%ymm9\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm1\n\t"
        "vpaddd %%ymm14, %%ymm13, %%ymm0\n\t"
        "vbroadcastss 60(%[x]), %%ymm2\n\t"
        "vmovdqa 928(%[a]), %%ymm7\n\t"
        "vpblendd $170, %%ymm10, %%ymm8, %%ymm10\n\t"
        "vpblendd $170, %%ymm3, %%ymm4, %%ymm3\n\t"
        "vpminud %%ymm1, %%ymm11, %%ymm1\n\t"
        "vpminud %%ymm0, %%ymm13, %%ymm0\n\t"
        "vbroadcastss 28(%[x]), %%ymm13\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm4\n\t"
        "vpsubd %%ymm10, %%ymm12, %%ymm10\n\t"
        "vpsubd %%ymm3, %%ymm5, %%ymm3\n\t"
        "vpaddd %%ymm10, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm10, %%ymm11, %%ymm10\n\t"
        "vpaddd %%ymm3, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm3, %%ymm4, %%ymm3\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm11\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm12\n\t"
        "vpmuludq 992(%[a]), %%ymm2, %%ymm8\n\t"
        "vpmuludq 996(%[a]), %%ymm2, %%ymm6\n\t"
        "vpminud %%ymm4, %%ymm9, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm9\n\t"
        "vpminud %%ymm11, %%ymm1, %%ymm11\n\t"
        "vpminud %%ymm5, %%ymm10, %%ymm5\n\t"
        "vpminud %%ymm12, %%ymm0, %%ymm12\n\t"
        "vpminud %%ymm9, %%ymm3, %%ymm9\n\t"
        "vbroadcastss 120(%[y]), %%ymm3\n\t"
        "vpmulld 992(%[a]), %%ymm13, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm10\n\t"
        "vpsubd %%ymm15, %%ymm11, %%ymm1\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vpminud %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpmulld 960(%[a]), %%ymm13, %%ymm13\n\t"
        "vpminud %%ymm1, %%ymm11, %%ymm1\n\t"
        "vbroadcastss 88(%[y]), %%ymm11\n\t"
        "vpblendd $170, %%ymm6, %%ymm8, %%ymm6\n\t"
        "vmovdqa %%ymm1, 768(%[a])\n\t"
        "vbroadcastss 124(%[y]), %%ymm1\n\t"
        "vpmuludq 960(%[a]), %%ymm2, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpmuludq 964(%[a]), %%ymm2, %%ymm2\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpblendd $170, %%ymm2, %%ymm8, %%ymm2\n\t"
        "vbroadcastss 92(%[y]), %%ymm8\n\t"
        "vpsubd %%ymm15, %%ymm5, %%ymm0\n\t"
        "vpaddd %%ymm6, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm6, %%ymm7, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpminud %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpsrlq $32, %%ymm10, %%ymm5\n\t"
        "vpmuludq %%ymm3, %%ymm10, %%ymm7\n\t"
        "vmovdqa %%ymm0, 800(%[a])\n\t"
        "vpmuludq %%ymm3, %%ymm5, %%ymm3\n\t"
        "vpmulld %%ymm11, %%ymm10, %%ymm11\n\t"
        "vpsrlq $32, %%ymm6, %%ymm10\n\t"
        "vpsubd %%ymm15, %%ymm12, %%ymm5\n\t"
        "vpmuludq %%ymm1, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm2, %%ymm13, %%ymm2\n\t"
        "vpminud %%ymm5, %%ymm12, %%ymm5\n\t"
        "vpmuludq %%ymm1, %%ymm6, %%ymm1\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpaddd %%ymm2, %%ymm4, %%ymm12\n\t"
        "vpsubd %%ymm2, %%ymm4, %%ymm2\n\t"
        "vpsubd %%ymm15, %%ymm9, %%ymm4\n\t"
        "vmovdqa %%ymm5, 832(%[a])\n\t"
        "vpblendd $170, %%ymm3, %%ymm7, %%ymm3\n\t"
        "vpsubd %%ymm14, %%ymm12, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm5\n\t"
        "vpminud %%ymm4, %%ymm9, %%ymm4\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpminud %%ymm7, %%ymm12, %%ymm7\n\t"
        "vpminud %%ymm5, %%ymm2, %%ymm5\n\t"
        "vmovdqa %%ymm4, 864(%[a])\n\t"
        "vpblendd $170, %%ymm10, %%ymm1, %%ymm10\n\t"
        "vpmulld %%ymm8, %%ymm6, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm5, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm3, %%ymm11, %%ymm3\n\t"
        "vpaddd %%ymm3, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm3, %%ymm6, %%ymm3\n\t"
        "vpsubd %%ymm10, %%ymm8, %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm6\n\t"
        "vpaddd %%ymm10, %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm10, %%ymm1, %%ymm10\n\t"
        "vpminud %%ymm8, %%ymm7, %%ymm8\n\t"
        "vpminud %%ymm6, %%ymm3, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm3\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm7\n\t"
        "vpsubd %%ymm15, %%ymm8, %%ymm1\n\t"
        "vpsubd %%ymm15, %%ymm6, %%ymm11\n\t"
        "vpminud %%ymm3, %%ymm5, %%ymm3\n\t"
        "vpminud %%ymm7, %%ymm10, %%ymm7\n\t"
        "vpminud %%ymm1, %%ymm8, %%ymm1\n\t"
        "vpminud %%ymm11, %%ymm6, %%ymm11\n\t"
        "vpsubd %%ymm15, %%ymm3, %%ymm6\n\t"
        "vpsubd %%ymm15, %%ymm7, %%ymm8\n\t"
        "vmovdqa %%ymm1, 896(%[a])\n\t"
        "vpminud %%ymm6, %%ymm3, %%ymm6\n\t"
        "vpminud %%ymm8, %%ymm7, %%ymm8\n\t"
        "vmovdqa %%ymm11, 928(%[a])\n\t"
        "vmovdqa %%ymm6, 960(%[a])\n\t"
        "vmovdqa %%ymm8, 992(%[a])\n\t"
        "add $1024, %[a]\n\t"
        "add $64, %[x]\n\t"
        "add $128, %[y]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a), [x] "+r"(x), [y] "+r"(y)
        : [end] "r"(end), [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// Inverse radix-4 butterflies at h = 1 of the count groups at from, into a; values < 2P.
// count and k multiples of 8; x, y: slots k and 2k of the inverse table. from may be a.
[[gnu::noinline]] inline void inverse_bottom(Vec* a, std::size_t count, const std::uint32_t* x, const std::uint32_t* y, const Vec* from) {
    Vec* const end = a + 4 * count;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vmovdqa (%[from]), %%ymm0\n\t"
        "vmovdqa 64(%[from]), %%ymm1\n\t"
        "vbroadcastss 32(%[y]), %%ymm2\n\t"
        "vbroadcastss 36(%[y]), %%ymm3\n\t"
        "vbroadcastss (%[y]), %%ymm4\n\t"
        "vbroadcastss 4(%[y]), %%ymm5\n\t"
        "vbroadcastss 32(%[x]), %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm7\n\t"
        "vpaddd 32(%[from]), %%ymm0, %%ymm0\n\t"
        "vpsubd 32(%[from]), %%ymm7, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm9\n\t"
        "vpaddd 96(%[from]), %%ymm1, %%ymm1\n\t"
        "vpsrlq $32, %%ymm7, %%ymm10\n\t"
        "vpmuludq %%ymm2, %%ymm7, %%ymm11\n\t"
        "vpsubd 96(%[from]), %%ymm8, %%ymm8\n\t"
        "vpminud %%ymm9, %%ymm0, %%ymm9\n\t"
        "vbroadcastss (%[x]), %%ymm0\n\t"
        "vpmuludq %%ymm2, %%ymm10, %%ymm2\n\t"
        "vpsrlq $32, %%ymm8, %%ymm10\n\t"
        "vpmuludq %%ymm3, %%ymm8, %%ymm12\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm13\n\t"
        "vpmuludq %%ymm3, %%ymm10, %%ymm3\n\t"
        "vpmulld %%ymm4, %%ymm7, %%ymm4\n\t"
        "vpminud %%ymm13, %%ymm1, %%ymm13\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm1\n\t"
        "vmovdqa 128(%[from]), %%ymm7\n\t"
        "vpsrlq $32, %%ymm11, %%ymm11\n\t"
        "vpmulld %%ymm5, %%ymm8, %%ymm5\n\t"
        "vpsubd %%ymm13, %%ymm1, %%ymm1\n\t"
        "vpaddd %%ymm13, %%ymm9, %%ymm13\n\t"
        "vmovdqa 192(%[from]), %%ymm9\n\t"
        "vpblendd $170, %%ymm2, %%ymm11, %%ymm2\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vpsrlq $32, %%ymm1, %%ymm11\n\t"
        "vpmuludq %%ymm6, %%ymm1, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpblendd $170, %%ymm3, %%ymm12, %%ymm3\n\t"
        "vpmuludq %%ymm6, %%ymm11, %%ymm11\n\t"
        "vbroadcastss 40(%[y]), %%ymm12\n\t"
        "vpsubd %%ymm14, %%ymm13, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpminud %%ymm10, %%ymm13, %%ymm10\n\t"
        "vbroadcastss 8(%[y]), %%ymm13\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vmovdqa %%ymm10, (%[a])\n\t"
        "vpsubd %%ymm2, %%ymm4, %%ymm2\n\t"
        "vpblendd $170, %%ymm11, %%ymm8, %%ymm11\n\t"
        "vpmulld %%ymm0, %%ymm1, %%ymm1\n\t"
        "vbroadcastss 44(%[y]), %%ymm8\n\t"
        "vpsubd %%ymm3, %%ymm5, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vbroadcastss 12(%[y]), %%ymm4\n\t"
        "vpsubd %%ymm3, %%ymm5, %%ymm5\n\t"
        "vpaddd %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm2\n\t"
        "vpaddd 160(%[from]), %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm5, %%ymm10\n\t"
        "vpmulld %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpsubd 160(%[from]), %%ymm2, %%ymm2\n\t"
        "vpmuludq %%ymm6, %%ymm5, %%ymm5\n\t"
        "vpmuludq %%ymm6, %%ymm10, %%ymm6\n\t"
        "vpsubd %%ymm11, %%ymm1, %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm1\n\t"
        "vpsrlq $32, %%ymm2, %%ymm10\n\t"
        "vpaddd 224(%[from]), %%ymm9, %%ymm9\n\t"
        "vmovdqa %%ymm11, 64(%[a])\n\t"
        "vpsubd 224(%[from]), %%ymm1, %%ymm1\n\t"
        "vpmuludq %%ymm12, %%ymm10, %%ymm10\n\t"
        "vpmulld %%ymm13, %%ymm2, %%ymm13\n\t"
        "vbroadcastss 36(%[x]), %%ymm11\n\t"
        "vpmuludq %%ymm12, %%ymm2, %%ymm12\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpsrlq $32, %%ymm1, %%ymm2\n\t"
        "vpblendd $170, %%ymm6, %%ymm5, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm5\n\t"
        "vpmuludq %%ymm8, %%ymm2, %%ymm2\n\t"
        "vpminud %%ymm5, %%ymm7, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm7\n\t"
        "vpmuludq %%ymm8, %%ymm1, %%ymm8\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vpmulld %%ymm4, %%ymm1, %%ymm4\n\t"
        "vpminud %%ymm7, %%ymm9, %%ymm7\n\t"
        "vbroadcastss 4(%[x]), %%ymm9\n\t"
        "vpblendd $170, %%ymm10, %%ymm12, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm5, %%ymm12\n\t"
        "vpaddd %%ymm7, %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm7, %%ymm12, %%ymm7\n\t"
        "vpminud %%ymm1, %%ymm3, %%ymm1\n\t"
        "vpsubd %%ymm6, %%ymm0, %%ymm6\n\t"
        "vmovdqa 256(%[from]), %%ymm0\n\t"
        "vmovdqa 320(%[from]), %%ymm3\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm7, %%ymm12\n\t"
        "vmovdqa %%ymm1, 32(%[a])\n\t"
        "vpblendd $170, %%ymm2, %%ymm8, %%ymm2\n\t"
        "vpmuludq %%ymm11, %%ymm12, %%ymm12\n\t"
        "vmovdqa %%ymm6, 96(%[a])\n\t"
        "vpmuludq %%ymm11, %%ymm7, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm10, %%ymm13, %%ymm10\n\t"
        "vpminud %%ymm8, %%ymm5, %%ymm8\n\t"
        "vbroadcastss 48(%[y]), %%ymm5\n\t"
        "vbroadcastss 16(%[y]), %%ymm13\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm1\n\t"
        "vmovdqa %%ymm8, 128(%[a])\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm2, %%ymm4, %%ymm2\n\t"
        "vpblendd $170, %%ymm12, %%ymm6, %%ymm12\n\t"
        "vpmulld %%ymm9, %%ymm7, %%ymm7\n\t"
        "vbroadcastss 52(%[y]), %%ymm6\n\t"
        "vpsubd %%ymm2, %%ymm1, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm12, %%ymm12\n\t"
        "vpaddd %%ymm2, %%ymm10, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm10\n\t"
        "vbroadcastss 20(%[y]), %%ymm4\n\t"
        "vpaddd 288(%[from]), %%ymm0, %%ymm0\n\t"
        "vpsrlq $32, %%ymm1, %%ymm8\n\t"
        "vpmulld %%ymm9, %%ymm1, %%ymm9\n\t"
        "vpsubd 288(%[from]), %%ymm10, %%ymm10\n\t"
        "vpmuludq %%ymm11, %%ymm1, %%ymm1\n\t"
        "vpmuludq %%ymm11, %%ymm8, %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm8\n\t"
        "vpsubd 352(%[from]), %%ymm8, %%ymm8\n\t"
        "vpaddd 352(%[from]), %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm12, %%ymm7, %%ymm12\n\t"
        "vpsrlq $32, %%ymm10, %%ymm7\n\t"
        "vpmuludq %%ymm5, %%ymm7, %%ymm7\n\t"
        "vmovdqa %%ymm12, 192(%[a])\n\t"
        "vpmuludq %%ymm5, %%ymm10, %%ymm5\n\t"
        "vpsrlq $32, %%ymm8, %%ymm12\n\t"
        "vpmulld %%ymm13, %%ymm10, %%ymm13\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vbroadcastss 40(%[x]), %%ymm10\n\t"
        "vpblendd $170, %%ymm11, %%ymm1, %%ymm11\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm1\n\t"
        "vpmuludq %%ymm6, %%ymm12, %%ymm12\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpminud %%ymm1, %%ymm0, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vbroadcastss 8(%[x]), %%ymm0\n\t"
        "vpmuludq %%ymm6, %%ymm8, %%ymm6\n\t"
        "vpblendd $170, %%ymm7, %%ymm5, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpmulld %%ymm4, %%ymm8, %%ymm4\n\t"
        "vpminud %%ymm5, %%ymm3, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm3\n\t"
        "vpsubd %%ymm5, %%ymm3, %%ymm3\n\t"
        "vpaddd %%ymm5, %%ymm1, %%ymm5\n\t"
        "vpsubd %%ymm11, %%ymm9, %%ymm11\n\t"
        "vmovdqa 384(%[from]), %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm1\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpminud %%ymm1, %%ymm2, %%ymm1\n\t"
        "vmovdqa %%ymm11, 224(%[a])\n\t"
        "vmovdqa 448(%[from]), %%ymm11\n\t"
        "vpsrlq $32, %%ymm3, %%ymm2\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm8\n\t"
        "vpblendd $170, %%ymm12, %%ymm6, %%ymm12\n\t"
        "vpsubd %%ymm7, %%ymm13, %%ymm7\n\t"
        "vpminud %%ymm8, %%ymm5, %%ymm8\n\t"
        "vmovdqa %%ymm1, 160(%[a])\n\t"
        "vbroadcastss 56(%[y]), %%ymm1\n\t"
        "vbroadcastss 24(%[y]), %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm12, %%ymm12\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm13\n\t"
        "vpmuludq %%ymm10, %%ymm3, %%ymm6\n\t"
        "vmovdqa %%ymm8, 256(%[a])\n\t"
        "vpmuludq %%ymm10, %%ymm2, %%ymm2\n\t"
        "vpmulld %%ymm0, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm12, %%ymm4, %%ymm12\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vbroadcastss 60(%[y]), %%ymm4\n\t"
        "vpsubd %%ymm12, %%ymm13, %%ymm13\n\t"
        "vpblendd $170, %%ymm2, %%ymm6, %%ymm2\n\t"
        "vpaddd %%ymm12, %%ymm7, %%ymm12\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm7\n\t"
        "vbroadcastss 28(%[y]), %%ymm6\n\t"
        "vpaddd 416(%[from]), %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm13, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpsubd 416(%[from]), %%ymm7, %%ymm7\n\t"
        "vpmuludq %%ymm10, %%ymm8, %%ymm8\n\t"
        "vpmulld %%ymm0, %%ymm13, %%ymm0\n\t"
        "vpmuludq %%ymm10, %%ymm13, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm11, %%ymm13\n\t"
        "vpaddd 480(%[from]), %%ymm11, %%ymm11\n\t"
        "vpsubd 480(%[from]), %%ymm13, %%ymm13\n\t"
        "vpmulld %%ymm5, %%ymm7, %%ymm5\n\t"
        "vpsubd %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpsrlq $32, %%ymm7, %%ymm3\n\t"
        "vpmuludq %%ymm1, %%ymm7, %%ymm7\n\t"
        "vpmuludq %%ymm1, %%ymm3, %%ymm1\n\t"
        "vmovdqa %%ymm2, 320(%[a])\n\t"
        "vpsrlq $32, %%ymm13, %%ymm2\n\t"
        "vbroadcastss 44(%[x]), %%ymm3\n\t"
        "vpsrlq $32, %%ymm10, %%ymm10\n\t"
        "vpmuludq %%ymm4, %%ymm2, %%ymm2\n\t"
        "vpblendd $170, %%ymm8, %%ymm10, %%ymm8\n\t"
        "vpmuludq %%ymm4, %%ymm13, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm10\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpminud %%ymm10, %%ymm9, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm9\n\t"
        "vpblendd $170, %%ymm1, %%ymm7, %%ymm1\n\t"
        "vpmulld %%ymm6, %%ymm13, %%ymm6\n\t"
        "vpminud %%ymm9, %%ymm11, %%ymm9\n\t"
        "vbroadcastss 12(%[x]), %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm13\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm9, %%ymm13, %%ymm13\n\t"
        "vpaddd %%ymm9, %%ymm10, %%ymm9\n\t"
        "vmovdqa 512(%[from]), %%ymm10\n\t"
        "vpblendd $170, %%ymm2, %%ymm4, %%ymm2\n\t"
        "vpsrlq $32, %%ymm13, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm12, %%ymm7\n\t"
        "vpsubd %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpminud %%ymm7, %%ymm12, %%ymm7\n\t"
        "vmovdqa %%ymm8, 352(%[a])\n\t"
        "vmovdqa 576(%[from]), %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm12\n\t"
        "vpsubd %%ymm1, %%ymm5, %%ymm1\n\t"
        "vpmuludq %%ymm3, %%ymm4, %%ymm4\n\t"
        "vpminud %%ymm12, %%ymm9, %%ymm12\n\t"
        "vmovdqa %%ymm7, 288(%[a])\n\t"
        "vbroadcastss 96(%[y]), %%ymm7\n\t"
        "vpmuludq %%ymm3, %%ymm13, %%ymm9\n\t"
        "vbroadcastss 64(%[y]), %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm0\n\t"
        "vmovdqa %%ymm12, 384(%[a])\n\t"
        "vpsubd %%ymm2, %%ymm6, %%ymm2\n\t"
        "vbroadcastss 100(%[y]), %%ymm6\n\t"
        "vpsubd %%ymm2, %%ymm0, %%ymm0\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpaddd %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpsrlq $32, %%ymm0, %%ymm1\n\t"
        "vpmuludq %%ymm3, %%ymm0, %%ymm12\n\t"
        "vpblendd $170, %%ymm4, %%ymm9, %%ymm4\n\t"
        "vpmulld %%ymm11, %%ymm13, %%ymm13\n\t"
        "vpmuludq %%ymm3, %%ymm1, %%ymm3\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vbroadcastss 68(%[y]), %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm9\n\t"
        "vpmulld %%ymm11, %%ymm0, %%ymm11\n\t"
        "vpminud %%ymm9, %%ymm2, %%ymm9\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm2\n\t"
        "vpaddd 544(%[from]), %%ymm10, %%ymm10\n\t"
        "vpsubd 544(%[from]), %%ymm2, %%ymm2\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vmovdqa %%ymm9, 416(%[a])\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm0\n\t"
        "vpsubd 608(%[from]), %%ymm9, %%ymm9\n\t"
        "vpaddd 608(%[from]), %%ymm8, %%ymm8\n\t"
        "vpminud %%ymm0, %%ymm10, %%ymm0\n\t"
        "vpblendd $170, %%ymm3, %%ymm12, %%ymm3\n\t"
        "vpsrlq $32, %%ymm2, %%ymm12\n\t"
        "vpmuludq %%ymm7, %%ymm2, %%ymm10\n\t"
        "vpmulld %%ymm5, %%ymm2, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm8, %%ymm2\n\t"
        "vpmuludq %%ymm7, %%ymm12, %%ymm7\n\t"
        "vpminud %%ymm2, %%ymm8, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm4, %%ymm13, %%ymm4\n\t"
        "vbroadcastss 48(%[x]), %%ymm13\n\t"
        "vbroadcastss 16(%[x]), %%ymm8\n\t"
        "vmovdqa %%ymm4, 448(%[a])\n\t"
        "vpsrlq $32, %%ymm9, %%ymm4\n\t"
        "vpmuludq %%ymm6, %%ymm9, %%ymm12\n\t"
        "vpmuludq %%ymm6, %%ymm4, %%ymm6\n\t"
        "vpsrlq $32, %%ymm10, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm4\n\t"
        "vpaddd %%ymm2, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm7, %%ymm10, %%ymm7\n\t"
        "vpmulld %%ymm1, %%ymm9, %%ymm1\n\t"
        "vpsubd %%ymm2, %%ymm4, %%ymm2\n\t"
        "vpsubd %%ymm3, %%ymm11, %%ymm3\n\t"
        "vmovdqa 640(%[from]), %%ymm11\n\t"
        "vmovdqa 704(%[from]), %%ymm4\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm2, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm10\n\t"
        "vmovdqa %%ymm3, 480(%[a])\n\t"
        "vpblendd $170, %%ymm6, %%ymm12, %%ymm6\n\t"
        "vpminud %%ymm10, %%ymm0, %%ymm10\n\t"
        "vbroadcastss 104(%[y]), %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vmovdqa %%ymm10, 512(%[a])\n\t"
        "vbroadcastss 72(%[y]), %%ymm10\n\t"
        "vpsubd %%ymm7, %%ymm5, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm5\n\t"
        "vpmuludq %%ymm13, %%ymm2, %%ymm12\n\t"
        "vpmuludq %%ymm13, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm6, %%ymm1, %%ymm6\n\t"
        "vpmulld %%ymm8, %%ymm2, %%ymm2\n\t"
        "vbroadcastss 108(%[y]), %%ymm1\n\t"
        "vpsubd %%ymm6, %%ymm5, %%ymm5\n\t"
        "vpaddd %%ymm6, %%ymm7, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm11, %%ymm7\n\t"
        "vpaddd 672(%[from]), %%ymm11, %%ymm11\n\t"
        "vpsrlq $32, %%ymm5, %%ymm3\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vpsubd 672(%[from]), %%ymm7, %%ymm7\n\t"
        "vpmuludq %%ymm13, %%ymm3, %%ymm3\n\t"
        "vpblendd $170, %%ymm9, %%ymm12, %%ymm9\n\t"
        "vpmulld %%ymm8, %%ymm5, %%ymm8\n\t"
        "vbroadcastss 76(%[y]), %%ymm12\n\t"
        "vpmuludq %%ymm13, %%ymm5, %%ymm13\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpaddd %%ymm14, %%ymm4, %%ymm5\n\t"
        "vpaddd 736(%[from]), %%ymm4, %%ymm4\n\t"
        "vpsubd 736(%[from]), %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpsrlq $32, %%ymm13, %%ymm13\n\t"
        "vpsubd %%ymm9, %%ymm2, %%ymm9\n\t"
        "vpsrlq $32, %%ymm7, %%ymm2\n\t"
        "vpmuludq %%ymm0, %%ymm7, %%ymm7\n\t"
        "vpmuludq %%ymm0, %%ymm2, %%ymm0\n\t"
        "vpblendd $170, %%ymm3, %%ymm13, %%ymm3\n\t"
        "vmovdqa %%ymm9, 576(%[a])\n\t"
        "vpsrlq $32, %%ymm5, %%ymm9\n\t"
        "vbroadcastss 52(%[x]), %%ymm13\n\t"
        "vpsubd %%ymm14, %%ymm11, %%ymm2\n\t"
        "vpmuludq %%ymm1, %%ymm9, %%ymm9\n\t"
        "vpminud %%ymm2, %%ymm11, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm11\n\t"
        "vpmuludq %%ymm1, %%ymm5, %%ymm1\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpminud %%ymm11, %%ymm4, %%ymm11\n\t"
        "vbroadcastss 20(%[x]), %%ymm4\n\t"
        "vpblendd $170, %%ymm0, %%ymm7, %%ymm0\n\t"
        "vpmulld %%ymm12, %%ymm5, %%ymm12\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm5\n\t"
        "vpaddd %%ymm11, %%ymm2, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm11, %%ymm5, %%ymm11\n\t"
        "vpsubd %%ymm3, %%ymm8, %%ymm3\n\t"
        "vmovdqa 768(%[from]), %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm5\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpminud %%ymm5, %%ymm6, %%ymm5\n\t"
        "vmovdqa %%ymm3, 608(%[a])\n\t"
        "vmovdqa 832(%[from]), %%ymm3\n\t"
        "vpsrlq $32, %%ymm11, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm7\n\t"
        "vpblendd $170, %%ymm9, %%ymm1, %%ymm9\n\t"
        "vpminud %%ymm7, %%ymm2, %%ymm7\n\t"
        "vmovdqa %%ymm5, 544(%[a])\n\t"
        "vbroadcastss 112(%[y]), %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm0, %%ymm10, %%ymm0\n\t"
        "vmovdqa %%ymm7, 640(%[a])\n\t"
        "vbroadcastss 80(%[y]), %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm10\n\t"
        "vpmuludq %%ymm13, %%ymm11, %%ymm2\n\t"
        "vpmuludq %%ymm13, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm9, %%ymm12, %%ymm9\n\t"
        "vpmulld %%ymm4, %%ymm11, %%ymm11\n\t"
        "vbroadcastss 116(%[y]), %%ymm12\n\t"
        "vpsubd %%ymm9, %%ymm10, %%ymm10\n\t"
        "vpsrlq $32, %%ymm2, %%ymm2\n\t"
        "vpaddd %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm0\n\t"
        "vbroadcastss 84(%[y]), %%ymm1\n\t"
        "vpaddd 800(%[from]), %%ymm8, %%ymm8\n\t"
        "vpblendd $170, %%ymm6, %%ymm2, %%ymm6\n\t"
        "vpmulld %%ymm4, %%ymm10, %%ymm4\n\t"
        "vpsubd 800(%[from]), %%ymm0, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm2\n\t"
        "vpaddd 864(%[from]), %%ymm3, %%ymm3\n\t"
        "vpsubd 864(%[from]), %%ymm2, %%ymm2\n\t"
        "vpmulld %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpsubd %%ymm6, %%ymm11, %%ymm6\n\t"
        "vpsrlq $32, %%ymm0, %%ymm11\n\t"
        "vpmuludq %%ymm5, %%ymm0, %%ymm0\n\t"
        "vpmuludq %%ymm5, %%ymm11, %%ymm5\n\t"
        "vmovdqa %%ymm6, 704(%[a])\n\t"
        "vpsrlq $32, %%ymm2, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm8, %%ymm11\n\t"
        "vpminud %%ymm11, %%ymm8, %%ymm11\n\t"
        "vbroadcastss 56(%[x]), %%ymm8\n\t"
        "vpmuludq %%ymm12, %%ymm6, %%ymm6\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpmuludq %%ymm12, %%ymm2, %%ymm12\n\t"
        "vpblendd $170, %%ymm5, %%ymm0, %%ymm5\n\t"
        "vpmulld %%ymm1, %%ymm2, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm2\n\t"
        "vbroadcastss 24(%[x]), %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpminud %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm11, %%ymm3\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vpsubd %%ymm2, %%ymm3, %%ymm3\n\t"
        "vpaddd %%ymm2, %%ymm11, %%ymm2\n\t"
        "vpsrlq $32, %%ymm10, %%ymm11\n\t"
        "vpblendd $170, %%ymm6, %%ymm12, %%ymm6\n\t"
        "vpmuludq %%ymm13, %%ymm10, %%ymm10\n\t"
        "vpmuludq %%ymm13, %%ymm11, %%ymm13\n\t"
        "vpsrlq $32, %%ymm3, %%ymm11\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm5, %%ymm7, %%ymm5\n\t"
        "vmovdqa 896(%[from]), %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm12\n\t"
        "vpminud %%ymm12, %%ymm9, %%ymm12\n\t"
        "vmovdqa 960(%[from]), %%ymm9\n\t"
        "vpmuludq %%ymm8, %%ymm11, %%ymm11\n\t"
        "vpsrlq $32, %%ymm10, %%ymm10\n\t"
        "vmovdqa %%ymm12, 672(%[a])\n\t"
        "vpaddd %%ymm14, %%ymm5, %%ymm12\n\t"
        "vpsubd %%ymm6, %%ymm1, %%ymm6\n\t"
        "vpblendd $170, %%ymm13, %%ymm10, %%ymm13\n\t"
        "vbroadcastss 120(%[y]), %%ymm10\n\t"
        "vpmuludq %%ymm8, %%ymm3, %%ymm1\n\t"
        "vpsubd %%ymm6, %%ymm12, %%ymm12\n\t"
        "vpmulld %%ymm15, %%ymm13, %%ymm13\n\t"
        "vpmulld %%ymm0, %%ymm3, %%ymm3\n\t"
        "vpaddd %%ymm6, %%ymm5, %%ymm6\n\t"
        "vbroadcastss 88(%[y]), %%ymm5\n\t"
        "vpmulld %%ymm0, %%ymm12, %%ymm0\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm11, %%ymm1, %%ymm11\n\t"
        "vpsubd %%ymm13, %%ymm4, %%ymm13\n\t"
        "vbroadcastss 124(%[y]), %%ymm4\n\t"
        "vpsrlq $32, %%ymm12, %%ymm1\n\t"
        "vpmuludq %%ymm8, %%ymm12, %%ymm12\n\t"
        "vpmuludq %%ymm8, %%ymm1, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vmovdqa %%ymm13, 736(%[a])\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm13\n\t"
        "vbroadcastss 92(%[y]), %%ymm1\n\t"
        "vpaddd 928(%[from]), %%ymm7, %%ymm7\n\t"
        "vpsubd 928(%[from]), %%ymm13, %%ymm13\n\t"
        "vpsrlq $32, %%ymm12, %%ymm12\n\t"
        "vpblendd $170, %%ymm8, %%ymm12, %%ymm8\n\t"
        "vpsubd %%ymm11, %%ymm3, %%ymm11\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm3\n\t"
        "vpsrlq $32, %%ymm13, %%ymm12\n\t"
        "vpsubd 992(%[from]), %%ymm3, %%ymm3\n\t"
        "vpmuludq %%ymm10, %%ymm12, %%ymm12\n\t"
        "vpmulld %%ymm5, %%ymm13, %%ymm5\n\t"
        "vpaddd 992(%[from]), %%ymm9, %%ymm9\n\t"
        "vmovdqa %%ymm11, 832(%[a])\n\t"
        "vpmuludq %%ymm10, %%ymm13, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm3, %%ymm13\n\t"
        "vbroadcastss 60(%[x]), %%ymm11\n\t"
        "vpmuludq %%ymm4, %%ymm13, %%ymm13\n\t"
        "vpmuludq %%ymm4, %%ymm3, %%ymm4\n\t"
        "vpsrlq $32, %%ymm10, %%ymm10\n\t"
        "vpmulld %%ymm1, %%ymm3, %%ymm1\n\t"
        "vpsubd %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm0\n\t"
        "vbroadcastss 28(%[x]), %%ymm3\n\t"
        "vpblendd $170, %%ymm12, %%ymm10, %%ymm12\n\t"
        "vpminud %%ymm0, %%ymm7, %%ymm0\n\t"
        "vmovdqa %%ymm8, 864(%[a])\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm7\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm12, %%ymm12\n\t"
        "vpminud %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpminud %%ymm7, %%ymm2, %%ymm7\n\t"
        "vpblendd $170, %%ymm13, %%ymm4, %%ymm13\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm4\n\t"
        "vpaddd %%ymm8, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm2\n\t"
        "vmovdqa %%ymm7, 768(%[a])\n\t"
        "vpmulld %%ymm15, %%ymm13, %%ymm13\n\t"
        "vpsubd %%ymm8, %%ymm4, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm4\n\t"
        "vpminud %%ymm2, %%ymm6, %%ymm2\n\t"
        "vpsubd %%ymm12, %%ymm5, %%ymm12\n\t"
        "vpsrlq $32, %%ymm8, %%ymm5\n\t"
        "vpmuludq %%ymm11, %%ymm8, %%ymm6\n\t"
        "vpminud %%ymm4, %%ymm0, %%ymm4\n\t"
        "vmovdqa %%ymm2, 800(%[a])\n\t"
        "vpaddd %%ymm14, %%ymm12, %%ymm2\n\t"
        "vpmuludq %%ymm11, %%ymm5, %%ymm5\n\t"
        "vmovdqa %%ymm4, 896(%[a])\n\t"
        "vpsubd %%ymm13, %%ymm1, %%ymm13\n\t"
        "vpsubd %%ymm13, %%ymm2, %%ymm2\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm3, %%ymm8, %%ymm8\n\t"
        "vpaddd %%ymm13, %%ymm12, %%ymm13\n\t"
        "vpsrlq $32, %%ymm2, %%ymm12\n\t"
        "vpmuludq %%ymm11, %%ymm2, %%ymm1\n\t"
        "vpblendd $170, %%ymm5, %%ymm6, %%ymm5\n\t"
        "vpmulld %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpmuludq %%ymm11, %%ymm12, %%ymm11\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm14, %%ymm13, %%ymm12\n\t"
        "vpminud %%ymm12, %%ymm13, %%ymm12\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vmovdqa %%ymm12, 928(%[a])\n\t"
        "vpblendd $170, %%ymm11, %%ymm1, %%ymm11\n\t"
        "vpsubd %%ymm5, %%ymm8, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm11, %%ymm11\n\t"
        "vmovdqa %%ymm5, 960(%[a])\n\t"
        "vpsubd %%ymm11, %%ymm3, %%ymm11\n\t"
        "vmovdqa %%ymm11, 992(%[a])\n\t"
        "add $1024, %[a]\n\t"
        "add $1024, %[from]\n\t"
        "add $64, %[x]\n\t"
        "add $128, %[y]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a), [x] "+r"(x), [y] "+r"(y), [from] "+r"(from)
        : [end] "r"(end), [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// Forward radix-4 butterflies, values < 4P, on the columns j < h of one group with (j & width) == 0 (inputs
// a[j + t h], t < 4). width >= 2 a power of two, h a multiple of 2 width; x, y as for
// lib/ntt's kernels (slots k and 2k).
[[gnu::noinline]] inline void forward_columns(Vec* a, std::size_t h, std::size_t width, const std::uint32_t* x, const std::uint32_t* y) {
    alignas(32) Vec w[3];  // twiddle values x, y, z; their quotients stay in ymm11-13
    Vec* const end = a + h;
    Vec* stop;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss (%[x]), %%ymm0\n\t"
        "vmovdqa %%ymm0, (%[w])\n\t"
        "vbroadcastss 32(%[x]), %%ymm11\n\t"
        "vbroadcastss (%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 32(%[w])\n\t"
        "vbroadcastss 32(%[y]), %%ymm12\n\t"
        "vbroadcastss 4(%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 64(%[w])\n\t"
        "vbroadcastss 36(%[y]), %%ymm13\n\t"
        "1:\n\t"
        "lea (%[a],%[width]), %[stop]\n\t"
        ".p2align 5\n\t"
        "2:\n\t"
        "vmovdqa (%[a],%[h3]), %%ymm0\n\t"
        "vmovdqa 32(%[a],%[h3]), %%ymm1\n\t"
        "vmovdqa (%[a],%[h]), %%ymm2\n\t"
        "vmovdqa 32(%[a],%[h]), %%ymm3\n\t"
        "vpmuludq (%[a],%[h3]), %%ymm11, %%ymm4\n\t"
        "vpmuludq 32(%[a],%[h3]), %%ymm11, %%ymm5\n\t"
        "vpmuludq 4(%[a],%[h3]), %%ymm11, %%ymm6\n\t"
        "vpmuludq 36(%[a],%[h3]), %%ymm11, %%ymm7\n\t"
        "vmovdqa (%[a],%[h],2), %%ymm8\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vmovdqa 32(%[a],%[h],2), %%ymm9\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpblendd $170, %%ymm6, %%ymm4, %%ymm6\n\t"
        "vpblendd $170, %%ymm7, %%ymm5, %%ymm7\n\t"
        "vmovdqa (%[a]), %%ymm5\n\t"
        "vpmulld (%[w]), %%ymm0, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vmovdqa 32(%[a]), %%ymm4\n\t"
        "vpmulld (%[w]), %%ymm1, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm10\n\t"
        "vpminud %%ymm10, %%ymm2, %%ymm10\n\t"
        "vpmuludq (%[a],%[h],2), %%ymm11, %%ymm2\n\t"
        "vpsubd %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm0\n\t"
        "vpminud %%ymm0, %%ymm3, %%ymm0\n\t"
        "vpsubd %%ymm7, %%ymm1, %%ymm7\n\t"
        "vpmuludq 32(%[a],%[h],2), %%ymm11, %%ymm1\n\t"
        "vpmuludq 4(%[a],%[h],2), %%ymm11, %%ymm3\n\t"
        "vpsrlq $32, %%ymm2, %%ymm2\n\t"
        "vpmulld (%[w]), %%ymm8, %%ymm8\n\t"
        "vpmulld (%[w]), %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpmuludq 36(%[a],%[h],2), %%ymm11, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpblendd $170, %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm1\n\t"
        "vpaddd %%ymm6, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm6, %%ymm1, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm3, %%ymm8, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm8\n\t"
        "vpaddd %%ymm7, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm7, %%ymm8, %%ymm7\n\t"
        "vpsrlq $32, %%ymm10, %%ymm8\n\t"
        "vpmuludq %%ymm12, %%ymm10, %%ymm1\n\t"
        "vpmuludq %%ymm12, %%ymm8, %%ymm8\n\t"
        "vpmulld 32(%[w]), %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm2, %%ymm9, %%ymm2\n\t"
        "vpsrlq $32, %%ymm6, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm8, %%ymm1, %%ymm8\n\t"
        "vpmuludq %%ymm13, %%ymm6, %%ymm1\n\t"
        "vpmulld 64(%[w]), %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm9, %%ymm1, %%ymm9\n\t"
        "vpsubd %%ymm8, %%ymm10, %%ymm8\n\t"
        "vpsrlq $32, %%ymm0, %%ymm10\n\t"
        "vpmuludq %%ymm12, %%ymm0, %%ymm1\n\t"
        "vpmuludq %%ymm12, %%ymm10, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpmulld 32(%[w]), %%ymm0, %%ymm0\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm10, %%ymm1, %%ymm10\n\t"
        "vpsubd %%ymm9, %%ymm6, %%ymm9\n\t"
        "vpsrlq $32, %%ymm7, %%ymm6\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm1\n\t"
        "vpmuludq %%ymm13, %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpmulld 64(%[w]), %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm6, %%ymm1, %%ymm6\n\t"
        "vpsubd %%ymm10, %%ymm0, %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm1\n\t"
        "vpminud %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpminud %%ymm1, %%ymm4, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpaddd %%ymm3, %%ymm0, %%ymm4\n\t"
        "vpsubd %%ymm3, %%ymm0, %%ymm3\n\t"
        "vpaddd %%ymm2, %%ymm1, %%ymm0\n\t"
        "vpsubd %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm1\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm5\n\t"
        "vpminud %%ymm1, %%ymm4, %%ymm1\n\t"
        "vpminud %%ymm5, %%ymm3, %%ymm5\n\t"
        "vpsubd %%ymm6, %%ymm7, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm3\n\t"
        "vpminud %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm5, %%ymm4\n\t"
        "vpminud %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpaddd %%ymm8, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpaddd %%ymm9, %%ymm5, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm2\n\t"
        "vpsubd %%ymm9, %%ymm4, %%ymm9\n\t"
        "vpaddd %%ymm10, %%ymm7, %%ymm7\n\t"
        "vmovdqa %%ymm1, (%[a])\n\t"
        "vpsubd %%ymm10, %%ymm0, %%ymm10\n\t"
        "vpaddd %%ymm6, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm6, %%ymm2, %%ymm6\n\t"
        "vmovdqa %%ymm8, (%[a],%[h])\n\t"
        "vmovdqa %%ymm5, (%[a],%[h],2)\n\t"
        "vmovdqa %%ymm9, (%[a],%[h3])\n\t"
        "vmovdqa %%ymm7, 32(%[a])\n\t"
        "vmovdqa %%ymm10, 32(%[a],%[h])\n\t"
        "vmovdqa %%ymm3, 32(%[a],%[h],2)\n\t"
        "vmovdqa %%ymm6, 32(%[a],%[h3])\n\t"
        "add $64, %[a]\n\t"
        "cmp %[stop], %[a]\n\t"
        "jne 2b\n\t"
        "add %[width], %[a]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a), [stop] "=&r"(stop)
        : [end] "r"(end), [h] "r"(32 * h), [h3] "r"(96 * h), [width] "r"(32 * width), [y] "r"(y), [x] "r"(x), [w] "r"(w),
          [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// Forward radix-4 butterflies, values < 4P, on the columns j < h of one group with j even (inputs a[j + t h],
// t < 4). h a multiple of 4; x, y as for lib/ntt's kernels (slots k and 2k).
[[gnu::noinline]] inline void forward_even_columns(Vec* a, std::size_t h, const std::uint32_t* x, const std::uint32_t* y) {
    alignas(32) Vec w[3];  // twiddle values x, y, z; their quotients stay in ymm11-13
    Vec* const end = a + h;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss (%[x]), %%ymm0\n\t"
        "vmovdqa %%ymm0, (%[w])\n\t"
        "vbroadcastss 32(%[x]), %%ymm11\n\t"
        "vbroadcastss (%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 32(%[w])\n\t"
        "vbroadcastss 32(%[y]), %%ymm12\n\t"
        "vbroadcastss 4(%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 64(%[w])\n\t"
        "vbroadcastss 36(%[y]), %%ymm13\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vmovdqa (%[a],%[h3]), %%ymm0\n\t"
        "vmovdqa 64(%[a],%[h3]), %%ymm1\n\t"
        "vmovdqa (%[a],%[h]), %%ymm2\n\t"
        "vmovdqa 64(%[a],%[h]), %%ymm3\n\t"
        "vpmuludq (%[a],%[h3]), %%ymm11, %%ymm4\n\t"
        "vpmuludq 64(%[a],%[h3]), %%ymm11, %%ymm5\n\t"
        "vpmuludq 4(%[a],%[h3]), %%ymm11, %%ymm6\n\t"
        "vpmuludq 68(%[a],%[h3]), %%ymm11, %%ymm7\n\t"
        "vmovdqa (%[a],%[h],2), %%ymm8\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vmovdqa 64(%[a],%[h],2), %%ymm9\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpblendd $170, %%ymm6, %%ymm4, %%ymm6\n\t"
        "vpblendd $170, %%ymm7, %%ymm5, %%ymm7\n\t"
        "vmovdqa (%[a]), %%ymm5\n\t"
        "vpmulld (%[w]), %%ymm0, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vmovdqa 64(%[a]), %%ymm4\n\t"
        "vpmulld (%[w]), %%ymm1, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm10\n\t"
        "vpminud %%ymm10, %%ymm2, %%ymm10\n\t"
        "vpmuludq (%[a],%[h],2), %%ymm11, %%ymm2\n\t"
        "vpsubd %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm0\n\t"
        "vpminud %%ymm0, %%ymm3, %%ymm0\n\t"
        "vpsubd %%ymm7, %%ymm1, %%ymm7\n\t"
        "vpmuludq 64(%[a],%[h],2), %%ymm11, %%ymm1\n\t"
        "vpmuludq 4(%[a],%[h],2), %%ymm11, %%ymm3\n\t"
        "vpsrlq $32, %%ymm2, %%ymm2\n\t"
        "vpmulld (%[w]), %%ymm8, %%ymm8\n\t"
        "vpmulld (%[w]), %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpmuludq 68(%[a],%[h],2), %%ymm11, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpblendd $170, %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm1\n\t"
        "vpaddd %%ymm6, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm6, %%ymm1, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm3, %%ymm8, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm8\n\t"
        "vpaddd %%ymm7, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm7, %%ymm8, %%ymm7\n\t"
        "vpsrlq $32, %%ymm10, %%ymm8\n\t"
        "vpmuludq %%ymm12, %%ymm10, %%ymm1\n\t"
        "vpmuludq %%ymm12, %%ymm8, %%ymm8\n\t"
        "vpmulld 32(%[w]), %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm2, %%ymm9, %%ymm2\n\t"
        "vpsrlq $32, %%ymm6, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm8, %%ymm1, %%ymm8\n\t"
        "vpmuludq %%ymm13, %%ymm6, %%ymm1\n\t"
        "vpmulld 64(%[w]), %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm9, %%ymm1, %%ymm9\n\t"
        "vpsubd %%ymm8, %%ymm10, %%ymm8\n\t"
        "vpsrlq $32, %%ymm0, %%ymm10\n\t"
        "vpmuludq %%ymm12, %%ymm0, %%ymm1\n\t"
        "vpmuludq %%ymm12, %%ymm10, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpmulld 32(%[w]), %%ymm0, %%ymm0\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm10, %%ymm1, %%ymm10\n\t"
        "vpsubd %%ymm9, %%ymm6, %%ymm9\n\t"
        "vpsrlq $32, %%ymm7, %%ymm6\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm1\n\t"
        "vpmuludq %%ymm13, %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpmulld 64(%[w]), %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm1, %%ymm1\n\t"
        "vpblendd $170, %%ymm6, %%ymm1, %%ymm6\n\t"
        "vpsubd %%ymm10, %%ymm0, %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm0\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm1\n\t"
        "vpminud %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpminud %%ymm1, %%ymm4, %%ymm1\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpaddd %%ymm3, %%ymm0, %%ymm4\n\t"
        "vpsubd %%ymm3, %%ymm0, %%ymm3\n\t"
        "vpaddd %%ymm2, %%ymm1, %%ymm0\n\t"
        "vpsubd %%ymm2, %%ymm1, %%ymm2\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm1\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm5\n\t"
        "vpminud %%ymm1, %%ymm4, %%ymm1\n\t"
        "vpminud %%ymm5, %%ymm3, %%ymm5\n\t"
        "vpsubd %%ymm6, %%ymm7, %%ymm6\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm3\n\t"
        "vpminud %%ymm7, %%ymm0, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm5, %%ymm4\n\t"
        "vpminud %%ymm3, %%ymm2, %%ymm3\n\t"
        "vpaddd %%ymm8, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpaddd %%ymm9, %%ymm5, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm2\n\t"
        "vpsubd %%ymm9, %%ymm4, %%ymm9\n\t"
        "vpaddd %%ymm10, %%ymm7, %%ymm7\n\t"
        "vmovdqa %%ymm1, (%[a])\n\t"
        "vpsubd %%ymm10, %%ymm0, %%ymm10\n\t"
        "vpaddd %%ymm6, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm6, %%ymm2, %%ymm6\n\t"
        "vmovdqa %%ymm8, (%[a],%[h])\n\t"
        "vmovdqa %%ymm5, (%[a],%[h],2)\n\t"
        "vmovdqa %%ymm9, (%[a],%[h3])\n\t"
        "vmovdqa %%ymm7, 64(%[a])\n\t"
        "vmovdqa %%ymm10, 64(%[a],%[h])\n\t"
        "vmovdqa %%ymm3, 64(%[a],%[h],2)\n\t"
        "vmovdqa %%ymm6, 64(%[a],%[h3])\n\t"
        "add $128, %[a]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a)
        : [end] "r"(end), [h] "r"(32 * h), [h3] "r"(96 * h), [y] "r"(y), [x] "r"(x), [w] "r"(w),
          [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// Inverse radix-4 butterflies, values < 2P, on the columns j < h of one group with (j & width) == 0 (inputs
// a[j + t h], t < 4). width >= 2 a power of two, h a multiple of 2 width; x, y as for
// lib/ntt's kernels (slots k and 2k).
[[gnu::noinline]] inline void inverse_columns(Vec* a, std::size_t h, std::size_t width, const std::uint32_t* x, const std::uint32_t* y) {
    alignas(32) Vec w[3];  // twiddle values x, y, z; their quotients stay in ymm11-13
    Vec* const end = a + h;
    Vec* stop;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss (%[x]), %%ymm0\n\t"
        "vmovdqa %%ymm0, (%[w])\n\t"
        "vbroadcastss 32(%[x]), %%ymm11\n\t"
        "vbroadcastss (%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 32(%[w])\n\t"
        "vbroadcastss 32(%[y]), %%ymm12\n\t"
        "vbroadcastss 4(%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 64(%[w])\n\t"
        "vbroadcastss 36(%[y]), %%ymm13\n\t"
        "1:\n\t"
        "lea (%[a],%[width]), %[stop]\n\t"
        ".p2align 5\n\t"
        "2:\n\t"
        "vmovdqa (%[a]), %%ymm0\n\t"
        "vmovdqa 32(%[a]), %%ymm1\n\t"
        "vmovdqa (%[a],%[h],2), %%ymm2\n\t"
        "vmovdqa 32(%[a],%[h],2), %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm4\n\t"
        "vpaddd (%[a],%[h]), %%ymm0, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm5\n\t"
        "vpsubd (%[a],%[h]), %%ymm4, %%ymm4\n\t"
        "vpaddd 32(%[a],%[h]), %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm7\n\t"
        "vpsubd 32(%[a],%[h]), %%ymm5, %%ymm5\n\t"
        "vpsrlq $32, %%ymm4, %%ymm8\n\t"
        "vpmuludq %%ymm12, %%ymm4, %%ymm9\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm10\n\t"
        "vpsubd (%[a],%[h3]), %%ymm7, %%ymm7\n\t"
        "vpmuludq %%ymm12, %%ymm8, %%ymm8\n\t"
        "vpmulld 32(%[w]), %%ymm4, %%ymm4\n\t"
        "vpsubd 32(%[a],%[h3]), %%ymm10, %%ymm10\n\t"
        "vpaddd (%[a],%[h3]), %%ymm2, %%ymm2\n\t"
        "vpminud %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpsrlq $32, %%ymm5, %%ymm0\n\t"
        "vpmuludq %%ymm12, %%ymm0, %%ymm0\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpaddd 32(%[a],%[h3]), %%ymm3, %%ymm3\n\t"
        "vpblendd $170, %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpmuludq %%ymm12, %%ymm5, %%ymm9\n\t"
        "vpmulld 32(%[w]), %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpblendd $170, %%ymm0, %%ymm9, %%ymm0\n\t"
        "vpsubd %%ymm8, %%ymm4, %%ymm8\n\t"
        "vpsrlq $32, %%ymm7, %%ymm4\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm4, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm0, %%ymm0\n\t"
        "vpmulld 64(%[w]), %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpblendd $170, %%ymm4, %%ymm9, %%ymm4\n\t"
        "vpsubd %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpsrlq $32, %%ymm10, %%ymm5\n\t"
        "vpmuludq %%ymm13, %%ymm10, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpmulld 64(%[w]), %%ymm10, %%ymm10\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpblendd $170, %%ymm5, %%ymm9, %%ymm5\n\t"
        "vpsubd %%ymm4, %%ymm7, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpminud %%ymm7, %%ymm1, %%ymm7\n\t"
        "vpminud %%ymm9, %%ymm2, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm6, %%ymm1\n\t"
        "vpminud %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm3\n\t"
        "vpaddd %%ymm9, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm9, %%ymm1, %%ymm9\n\t"
        "vpsubd %%ymm2, %%ymm3, %%ymm3\n\t"
        "vpaddd %%ymm2, %%ymm7, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm7\n\t"
        "vpsubd %%ymm5, %%ymm10, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm10\n\t"
        "vpsubd %%ymm4, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm9, %%ymm1\n\t"
        "vpsubd %%ymm5, %%ymm10, %%ymm10\n\t"
        "vpmuludq %%ymm11, %%ymm1, %%ymm1\n\t"
        "vpaddd %%ymm4, %%ymm8, %%ymm4\n\t"
        "vpaddd %%ymm5, %%ymm0, %%ymm5\n\t"
        "vpmuludq %%ymm11, %%ymm9, %%ymm0\n\t"
        "vpsrlq $32, %%ymm7, %%ymm8\n\t"
        "vpmulld (%[w]), %%ymm9, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm1, %%ymm0, %%ymm1\n\t"
        "vpmuludq %%ymm11, %%ymm7, %%ymm0\n\t"
        "vpmulld (%[w]), %%ymm7, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpsubd %%ymm1, %%ymm9, %%ymm1\n\t"
        "vpsrlq $32, %%ymm3, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm3, %%ymm0\n\t"
        "vpmuludq %%ymm11, %%ymm9, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vmovdqa %%ymm1, (%[a],%[h],2)\n\t"
        "vpsrlq $32, %%ymm10, %%ymm1\n\t"
        "vpmuludq %%ymm11, %%ymm1, %%ymm1\n\t"
        "vpmulld (%[w]), %%ymm3, %%ymm3\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpsubd %%ymm8, %%ymm7, %%ymm8\n\t"
        "vpmuludq %%ymm11, %%ymm10, %%ymm7\n\t"
        "vpmulld (%[w]), %%ymm10, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm0\n\t"
        "vmovdqa %%ymm8, (%[a],%[h3])\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm8\n\t"
        "vpminud %%ymm0, %%ymm6, %%ymm0\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm6\n\t"
        "vpminud %%ymm8, %%ymm4, %%ymm8\n\t"
        "vmovdqa %%ymm0, (%[a])\n\t"
        "vpblendd $170, %%ymm1, %%ymm7, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm7\n\t"
        "vpminud %%ymm6, %%ymm2, %%ymm6\n\t"
        "vpsubd %%ymm9, %%ymm3, %%ymm9\n\t"
        "vmovdqa %%ymm8, (%[a],%[h])\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpminud %%ymm7, %%ymm5, %%ymm7\n\t"
        "vmovdqa %%ymm6, 32(%[a])\n\t"
        "vmovdqa %%ymm7, 32(%[a],%[h])\n\t"
        "vmovdqa %%ymm9, 32(%[a],%[h],2)\n\t"
        "vpsubd %%ymm1, %%ymm10, %%ymm1\n\t"
        "vmovdqa %%ymm1, 32(%[a],%[h3])\n\t"
        "add $64, %[a]\n\t"
        "cmp %[stop], %[a]\n\t"
        "jne 2b\n\t"
        "add %[width], %[a]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a), [stop] "=&r"(stop)
        : [end] "r"(end), [h] "r"(32 * h), [h3] "r"(96 * h), [width] "r"(32 * width), [y] "r"(y), [x] "r"(x), [w] "r"(w),
          [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// Inverse radix-4 butterflies, values < 2P, on the columns j < h of one group with j even (inputs a[j + t h],
// t < 4). h a multiple of 4; x, y as for lib/ntt's kernels (slots k and 2k).
[[gnu::noinline]] inline void inverse_even_columns(Vec* a, std::size_t h, const std::uint32_t* x, const std::uint32_t* y) {
    alignas(32) Vec w[3];  // twiddle values x, y, z; their quotients stay in ymm11-13
    Vec* const end = a + h;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss (%[x]), %%ymm0\n\t"
        "vmovdqa %%ymm0, (%[w])\n\t"
        "vbroadcastss 32(%[x]), %%ymm11\n\t"
        "vbroadcastss (%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 32(%[w])\n\t"
        "vbroadcastss 32(%[y]), %%ymm12\n\t"
        "vbroadcastss 4(%[y]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 64(%[w])\n\t"
        "vbroadcastss 36(%[y]), %%ymm13\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vmovdqa (%[a]), %%ymm0\n\t"
        "vmovdqa 64(%[a]), %%ymm1\n\t"
        "vmovdqa (%[a],%[h],2), %%ymm2\n\t"
        "vmovdqa 64(%[a],%[h],2), %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm4\n\t"
        "vpaddd (%[a],%[h]), %%ymm0, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm5\n\t"
        "vpsubd (%[a],%[h]), %%ymm4, %%ymm4\n\t"
        "vpaddd 64(%[a],%[h]), %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm7\n\t"
        "vpsubd 64(%[a],%[h]), %%ymm5, %%ymm5\n\t"
        "vpsrlq $32, %%ymm4, %%ymm8\n\t"
        "vpmuludq %%ymm12, %%ymm4, %%ymm9\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm10\n\t"
        "vpsubd (%[a],%[h3]), %%ymm7, %%ymm7\n\t"
        "vpmuludq %%ymm12, %%ymm8, %%ymm8\n\t"
        "vpmulld 32(%[w]), %%ymm4, %%ymm4\n\t"
        "vpsubd 64(%[a],%[h3]), %%ymm10, %%ymm10\n\t"
        "vpaddd (%[a],%[h3]), %%ymm2, %%ymm2\n\t"
        "vpminud %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpsrlq $32, %%ymm5, %%ymm0\n\t"
        "vpmuludq %%ymm12, %%ymm0, %%ymm0\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpaddd 64(%[a],%[h3]), %%ymm3, %%ymm3\n\t"
        "vpblendd $170, %%ymm8, %%ymm9, %%ymm8\n\t"
        "vpmuludq %%ymm12, %%ymm5, %%ymm9\n\t"
        "vpmulld 32(%[w]), %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpblendd $170, %%ymm0, %%ymm9, %%ymm0\n\t"
        "vpsubd %%ymm8, %%ymm4, %%ymm8\n\t"
        "vpsrlq $32, %%ymm7, %%ymm4\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm4, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm0, %%ymm0\n\t"
        "vpmulld 64(%[w]), %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpblendd $170, %%ymm4, %%ymm9, %%ymm4\n\t"
        "vpsubd %%ymm0, %%ymm5, %%ymm0\n\t"
        "vpsrlq $32, %%ymm10, %%ymm5\n\t"
        "vpmuludq %%ymm13, %%ymm10, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpmulld 64(%[w]), %%ymm10, %%ymm10\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpblendd $170, %%ymm5, %%ymm9, %%ymm5\n\t"
        "vpsubd %%ymm4, %%ymm7, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpminud %%ymm7, %%ymm1, %%ymm7\n\t"
        "vpminud %%ymm9, %%ymm2, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm3, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm6, %%ymm1\n\t"
        "vpminud %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm3\n\t"
        "vpaddd %%ymm9, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm9, %%ymm1, %%ymm9\n\t"
        "vpsubd %%ymm2, %%ymm3, %%ymm3\n\t"
        "vpaddd %%ymm2, %%ymm7, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm7\n\t"
        "vpsubd %%ymm5, %%ymm10, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm10\n\t"
        "vpsubd %%ymm4, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm9, %%ymm1\n\t"
        "vpsubd %%ymm5, %%ymm10, %%ymm10\n\t"
        "vpmuludq %%ymm11, %%ymm1, %%ymm1\n\t"
        "vpaddd %%ymm4, %%ymm8, %%ymm4\n\t"
        "vpaddd %%ymm5, %%ymm0, %%ymm5\n\t"
        "vpmuludq %%ymm11, %%ymm9, %%ymm0\n\t"
        "vpsrlq $32, %%ymm7, %%ymm8\n\t"
        "vpmulld (%[w]), %%ymm9, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm8, %%ymm8\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm1, %%ymm0, %%ymm1\n\t"
        "vpmuludq %%ymm11, %%ymm7, %%ymm0\n\t"
        "vpmulld (%[w]), %%ymm7, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm8, %%ymm0, %%ymm8\n\t"
        "vpsubd %%ymm1, %%ymm9, %%ymm1\n\t"
        "vpsrlq $32, %%ymm3, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm3, %%ymm0\n\t"
        "vpmuludq %%ymm11, %%ymm9, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vmovdqa %%ymm1, (%[a],%[h],2)\n\t"
        "vpsrlq $32, %%ymm10, %%ymm1\n\t"
        "vpmuludq %%ymm11, %%ymm1, %%ymm1\n\t"
        "vpmulld (%[w]), %%ymm3, %%ymm3\n\t"
        "vpsrlq $32, %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpsubd %%ymm8, %%ymm7, %%ymm8\n\t"
        "vpmuludq %%ymm11, %%ymm10, %%ymm7\n\t"
        "vpmulld (%[w]), %%ymm10, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm0\n\t"
        "vmovdqa %%ymm8, (%[a],%[h3])\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm8\n\t"
        "vpminud %%ymm0, %%ymm6, %%ymm0\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm2, %%ymm6\n\t"
        "vpminud %%ymm8, %%ymm4, %%ymm8\n\t"
        "vmovdqa %%ymm0, (%[a])\n\t"
        "vpblendd $170, %%ymm1, %%ymm7, %%ymm1\n\t"
        "vpsubd %%ymm14, %%ymm5, %%ymm7\n\t"
        "vpminud %%ymm6, %%ymm2, %%ymm6\n\t"
        "vpsubd %%ymm9, %%ymm3, %%ymm9\n\t"
        "vmovdqa %%ymm8, (%[a],%[h])\n\t"
        "vpmulld %%ymm15, %%ymm1, %%ymm1\n\t"
        "vpminud %%ymm7, %%ymm5, %%ymm7\n\t"
        "vmovdqa %%ymm6, 64(%[a])\n\t"
        "vmovdqa %%ymm7, 64(%[a],%[h])\n\t"
        "vmovdqa %%ymm9, 64(%[a],%[h],2)\n\t"
        "vpsubd %%ymm1, %%ymm10, %%ymm1\n\t"
        "vmovdqa %%ymm1, 64(%[a],%[h3])\n\t"
        "add $128, %[a]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a)
        : [end] "r"(end), [h] "r"(32 * h), [h3] "r"(96 * h), [y] "r"(y), [x] "r"(x), [w] "r"(w),
          [P] "m"(kP), [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

}  // namespace poly::kernels

namespace poly {

inline constexpr std::uint32_t kModulus = ntt::kModulus;

// The half of a transform's output that is computed; the other half is left unspecified.
enum class Half { kBoth, kLower, kUpper };

// One anonymous mapping in transparent huge pages, handed out as zero-filled spans that meet the
// transforms' requirements. Each span starts 64 bytes after the previous one ends, so equal
// offsets in two spans fall in different cache sets.
class Arena {
public:
    // Room for spans whose sizes, each rounded up to a multiple of 8, sum to at most words - 16 per span.
    explicit Arena(std::size_t words) {
        constexpr std::size_t kHuge = std::size_t(1) << 21;
        bytes_ = (words * sizeof(std::uint32_t) + kHuge - 1) / kHuge * kHuge + kHuge;
        region_ = ::mmap(nullptr, bytes_, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (region_ == MAP_FAILED) std::abort();
        const std::uintptr_t aligned = (reinterpret_cast<std::uintptr_t>(region_) + kHuge - 1) & ~(kHuge - 1);
        next_ = reinterpret_cast<std::uint32_t*>(aligned);
        end_ = next_ + (bytes_ - kHuge) / sizeof(std::uint32_t);
#ifdef MADV_HUGEPAGE
        ::madvise(next_, bytes_ - kHuge, MADV_HUGEPAGE);
#endif
    }

    ~Arena() { ::munmap(region_, bytes_); }

    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;

    // Words a span of size n uses.
    static constexpr std::size_t footprint(std::size_t n) { return (n + 7) / 8 * 8 + 16; }

    std::span<std::uint32_t> take(std::size_t n) {
        if (std::size_t(end_ - next_) < footprint(n)) std::abort();
        std::uint32_t* const start = next_;
        next_ += footprint(n);
        return {start, n};
    }

private:
    void* region_;
    std::size_t bytes_;
    std::uint32_t *next_, *end_;
};

namespace detail {

using ntt::detail::add;
using ntt::detail::broadcast;
using ntt::detail::diff;
using ntt::detail::Factor;
using ntt::detail::kP;
using ntt::detail::kR;
using ntt::detail::reduce;
using ntt::detail::slot;
using ntt::detail::Vec;

inline Vec load(const std::uint32_t* p) { return _mm256_load_si256(reinterpret_cast<const Vec*>(p)); }
inline void store(std::uint32_t* p, Vec x) { _mm256_store_si256(reinterpret_cast<Vec*>(p), x); }

inline Vec low(Vec x) { return reduce(x, 2 * kP); }                // [0, 4P) -> [0, 2P)
inline Vec canonical(Vec x) { return reduce(reduce(x, 2 * kP), kP); }  // [0, 4P) -> [0, P)
// x - y mod 2P in [0, 2P) for x, y < 2P.
inline Vec low_difference(Vec x, Vec y) {
    const Vec t = _mm256_sub_epi32(x, y);
    return _mm256_min_epu32(t, _mm256_add_epi32(t, broadcast(2 * kP)));
}
// x - y mod P for canonical x, y.
inline Vec difference(Vec x, Vec y) { return reduce(_mm256_sub_epi32(add(x, broadcast(kP)), y), kP); }

// x w mod P in [0, 2P), any x < 2^32, w the same in every lane: the odd lanes use the even lanes'
// quotient. Factors that differ by lane are Factors, not a Factor with its fields overwritten.
inline Vec times(Vec x, const Factor& w) { return ntt::detail::multiply(x, w); }

// A factor per lane and its Shoup quotients.
struct Factors {
    Vec w, q;
};

// x w mod P in [0, 2P), any x < 2^32, w per lane.
inline Vec times(Vec x, const Factors& w) {
    const Vec even = _mm256_srli_epi64(_mm256_mul_epu32(x, w.q), 32);
    const Vec odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(w.q, 32));
    const Vec q = _mm256_blend_epi32(even, odd, 0xAA);
    return _mm256_sub_epi32(_mm256_mullo_epi32(x, w.w), _mm256_mullo_epi32(q, broadcast(kP)));
}

// (n / 8)^-1 mod P for n = 2^lg, 3 <= lg <= kMaxLog: undoes a transform's factor n / 8. Row 1:
// times 2^32, which also undoes the 2^-32 of leaf products.
inline constexpr auto kInverseScales = [] {
    std::array<std::array<std::uint32_t, ntt::kMaxLog + 1>, 2> s{};
    for (int lg = 3; lg <= ntt::kMaxLog; ++lg) {
        s[0][lg] = ntt::detail::power(std::uint32_t(1) << (lg - 3), kP - 2);
        s[1][lg] = ntt::detail::multiply_mod(s[0][lg], kR);
    }
    return s;
}();

// Entry k of a twiddle table with its Shoup quotient.
inline Factor entry(const std::uint32_t* table, std::size_t k) {
    const std::uint32_t* e = table + slot(k);
    return Factor(e[0], e[8]);
}

// Entries k .. k + 7 of a twiddle table, one per lane, k a multiple of 8.
inline Factors entries(const std::uint32_t* table, std::size_t k) {
    const std::uint32_t* e = table + slot(k);
    return {load(e), load(e + 8)};
}

// w_p and its quotient; the quotient of P - w is ~quotient(w).
inline Factor leaf_weight(const std::uint32_t* roots, std::size_t p) {
    const std::uint32_t* e = roots + slot(p >> 1);
    return p & 1 ? Factor(kP - e[0], ~e[8]) : Factor(e[0], e[8]);
}

// The radix-4 group at h = 1 of 4 vectors: a polynomial mod x^32 - r[g]^2 whose outputs are the
// leaves 4g .. 4g + 3. x, y, z: entries g, 2g, 2g + 1 of the table (or of the inverse table).
struct Group {
    Factor x, y, z;
    [[gnu::always_inline]] Group(const std::uint32_t* table, std::size_t g)
        : x(entry(table, g)), y(entry(table, 2 * g)), z(entry(table, 2 * g + 1)) {}
};

// Forward butterfly, inputs and outputs < 4P. The butterflies and Group are always inlined: in a
// large program GCC's unit growth limit left them as calls in the bottoms (pow: power() 3% slower,
// lib/poly/notes.md).
[[gnu::always_inline]] inline void forward_h1(Vec (&f)[4], const Group& w) {
    const Vec a = low(f[0]), b = low(f[1]), c = times(f[2], w.x), d = times(f[3], w.x);
    const Vec ac = low(add(a, c)), amc = low_difference(a, c);
    const Vec bd = times(add(b, d), w.y), bmd = times(diff(b, d), w.z);
    f[0] = add(ac, bd), f[1] = diff(ac, bd), f[2] = add(amc, bmd), f[3] = diff(amc, bmd);
}

// Inverse butterfly with inverse twiddles, inputs and outputs < 2P; outputs 4 times the input
// polynomial's coefficients.
[[gnu::always_inline]] inline void inverse_h1(Vec (&f)[4], const Group& w) {
    const Vec ab = low(add(f[0], f[1])), cd = low(add(f[2], f[3]));
    const Vec amb = times(diff(f[0], f[1]), w.y), cmd = times(diff(f[2], f[3]), w.z);
    f[0] = low(add(ab, cd)), f[1] = low(add(amb, cmd));
    f[2] = times(diff(ab, cd), w.x), f[3] = times(diff(amb, cmd), w.x);
}

// window = [w a, a] for a leaf a mod (x^8 - w): x^i a mod (x^8 - w) is window[8 - i, 16 - i).
struct alignas(64) Window {
    std::uint32_t word[17];  // the window at 9 reads word 16 into an unused lane
};

inline void fill_window(Window& window, Vec a, const Factor& w) {
    store(window.word + 8, a);
    store(window.word, reduce(times(a, w), kP));
}

// The windows of leaves 4g .. 4g + 3 from canonical a: weights y, -y, z, -z (y, z: entries 2g,
// 2g + 1 of roots). The odd leaves' w a is 2P - y a (or z a), in (0, P] after the reduction.
[[gnu::always_inline]] inline void fill_windows(Window (&window)[4], const Vec (&a)[4], const std::uint32_t* roots,
                                                std::size_t g) {
    const Factor y = entry(roots, 2 * g), z = entry(roots, 2 * g + 1);
#pragma GCC unroll 4
    for (int t = 0; t < 4; ++t) {
        store(window[t].word + 8, a[t]);
        const Vec wa = times(a[t], t < 2 ? y : z);
        store(window[t].word, reduce(t % 2 ? _mm256_sub_epi32(broadcast(2 * kP), wa) : wa, kP));
    }
}

// a b mod (x^8 - w) / 2^32 in [0, 2P) for a as a window (words <= P) and canonical b. Even
// outputs 2m are the sums over windows k = 8 .. 1 times b[8 - k], odd outputs over k = 9 .. 2
// times b[9 - k]. Step i = 0 .. 7 broadcasts b[i], multiplies it with windows 9 - i (odd) and
// 8 - i (even), then adds step i - 1's products. Each output is a sum of 8 products < P^2, plus
// the Montgomery term < 2^32 P: below 2^64. Assembly keeps this order; GCC's schedule of the same
// intrinsics was 2-5% slower in the bottoms below (lib/poly/notes.md).
[[gnu::always_inline]] inline Vec leaf_product(const Window& window, const std::uint32_t* b) {
    const Vec ni = broadcast(ntt::kernels::kNI), p = broadcast(kP), p2 = broadcast(2 * kP);
    Vec even, odd, bi, t0, t1, t2, t3;
    asm("vpbroadcastd (%[b]), %[bi]\n\t"
        "vpmuludq 36(%[w]), %[bi], %[odd]\n\t"
        "vpmuludq 32(%[w]), %[bi], %[even]\n\t"
        "vpbroadcastd 4(%[b]), %[bi]\n\t"
        "vpmuludq 32(%[w]), %[bi], %[t0]\n\t"
        "vpmuludq 28(%[w]), %[bi], %[t1]\n\t"
        "vpbroadcastd 8(%[b]), %[bi]\n\t"
        "vpmuludq 28(%[w]), %[bi], %[t2]\n\t"
        "vpmuludq 24(%[w]), %[bi], %[t3]\n\t"
        "vpaddq %[t0], %[odd], %[odd]\n\t"
        "vpaddq %[t1], %[even], %[even]\n\t"
        "vpbroadcastd 12(%[b]), %[bi]\n\t"
        "vpmuludq 24(%[w]), %[bi], %[t0]\n\t"
        "vpmuludq 20(%[w]), %[bi], %[t1]\n\t"
        "vpaddq %[t2], %[odd], %[odd]\n\t"
        "vpaddq %[t3], %[even], %[even]\n\t"
        "vpbroadcastd 16(%[b]), %[bi]\n\t"
        "vpmuludq 20(%[w]), %[bi], %[t2]\n\t"
        "vpmuludq 16(%[w]), %[bi], %[t3]\n\t"
        "vpaddq %[t0], %[odd], %[odd]\n\t"
        "vpaddq %[t1], %[even], %[even]\n\t"
        "vpbroadcastd 20(%[b]), %[bi]\n\t"
        "vpmuludq 16(%[w]), %[bi], %[t0]\n\t"
        "vpmuludq 12(%[w]), %[bi], %[t1]\n\t"
        "vpaddq %[t2], %[odd], %[odd]\n\t"
        "vpaddq %[t3], %[even], %[even]\n\t"
        "vpbroadcastd 24(%[b]), %[bi]\n\t"
        "vpmuludq 12(%[w]), %[bi], %[t2]\n\t"
        "vpmuludq 8(%[w]), %[bi], %[t3]\n\t"
        "vpaddq %[t0], %[odd], %[odd]\n\t"
        "vpaddq %[t1], %[even], %[even]\n\t"
        "vpbroadcastd 28(%[b]), %[bi]\n\t"
        "vpmuludq 8(%[w]), %[bi], %[t0]\n\t"
        "vpmuludq 4(%[w]), %[bi], %[t1]\n\t"
        "vpaddq %[t2], %[odd], %[odd]\n\t"
        "vpaddq %[t3], %[even], %[even]\n\t"
        "vpaddq %[t0], %[odd], %[odd]\n\t"
        "vpaddq %[t1], %[even], %[even]\n\t"
        // Montgomery: (s + (s / -P mod 2^32) P) / 2^32 in [0, 3P), then [0, 2P).
        "vpmuludq %[ni], %[even], %[t0]\n\t"
        "vpmuludq %[ni], %[odd], %[t1]\n\t"
        "vpmuludq %[p], %[t0], %[t0]\n\t"
        "vpmuludq %[p], %[t1], %[t1]\n\t"
        "vpaddq %[t0], %[even], %[even]\n\t"
        "vpaddq %[t1], %[odd], %[odd]\n\t"
        "vpsrlq $32, %[even], %[even]\n\t"
        "vpblendd $0xaa, %[odd], %[even], %[even]\n\t"
        "vpsubd %[p2], %[even], %[t0]\n\t"
        "vpminud %[t0], %[even], %[even]"
        : [even] "=&x"(even), [odd] "=&x"(odd), [bi] "=&x"(bi), [t0] "=&x"(t0), [t1] "=&x"(t1), [t2] "=&x"(t2),
          [t3] "=&x"(t3)
        : [w] "r"(window.word), [b] "r"(b), [ni] "x"(ni), [p] "x"(p), [p2] "x"(p2),
          "m"(*reinterpret_cast<const std::uint32_t(*)[17]>(window.word)),
          "m"(*reinterpret_cast<const std::uint32_t(*)[8]>(b)));
    return even;
}

// The bottom of a subtree: count groups at h = 1 (4 vectors each, at a), the first with index
// first. Group g holds leaves 4g .. 4g + 3, so another operand's leaves are found by index.
// Forward: forward butterflies, canonical leaves. Counts that are multiples of 8 (first is then
// one too) run in kernels.hpp's loop.
struct ForwardBottom {
    static constexpr bool kForward = true, kInverse = false;
    const std::uint32_t* roots;

    void operator()(std::uint32_t* a, std::size_t count, std::size_t first) const {
        if (count % 8 == 0)
            return kernels::forward_bottom(reinterpret_cast<Vec*>(a), count, roots + slot(first), roots + slot(2 * first));
        for (std::size_t j = 0; j < count; ++j, a += 32) {
            const Group w(roots, first + j);
            Vec f[4] = {load(a), load(a + 8), load(a + 16), load(a + 24)};
            forward_h1(f, w);
#pragma GCC unroll 4
            for (int t = 0; t < 4; ++t) store(a + 8 * t, canonical(f[t]));
        }
    }
};

// Inverse: inverse butterflies of the leaves of in (read by index; in may be the output).
struct InverseBottom {
    static constexpr bool kForward = false, kInverse = true;
    const std::uint32_t* inverse_roots;
    const std::uint32_t* in;

    void operator()(std::uint32_t* a, std::size_t count, std::size_t first) const {
        const std::uint32_t* from = in + 32 * first;
        if (count % 8 == 0)
            return kernels::inverse_bottom(reinterpret_cast<Vec*>(a), count, inverse_roots + slot(first),
                                           inverse_roots + slot(2 * first), reinterpret_cast<const Vec*>(from));
        for (std::size_t j = 0; j < count; ++j, a += 32, from += 32) {
            const Group w(inverse_roots, first + j);
            Vec f[4] = {load(from), load(from + 8), load(from + 16), load(from + 24)};
            inverse_h1(f, w);
            for (int t = 0; t < 4; ++t) store(a + 8 * t, f[t]);
        }
    }
};

// Product: forward butterflies of a, leaf products with b (a transform; each product carries a
// factor 2^-32 that the final scale undoes), inverse butterflies. The windows of group j + 1 are
// written before the products of group j read those of group j. prepare and finish are inlined
// and unrolled (as calls with rolled loops they cost 4-9% of the products, lib/poly/notes.md).
struct ProductBottom {
    static constexpr bool kForward = true, kInverse = true;
    const std::uint32_t* roots;
    const std::uint32_t* inverse_roots;
    const std::uint32_t* b;

    [[gnu::always_inline]] void prepare(const std::uint32_t* a, std::size_t g, Window (&window)[4]) const {
        Vec f[4] = {load(a), load(a + 8), load(a + 16), load(a + 24)};
        forward_h1(f, Group(roots, g));
#pragma GCC unroll 4
        for (int t = 0; t < 4; ++t) f[t] = canonical(f[t]);
        fill_windows(window, f, roots, g);
    }

    [[gnu::always_inline]] void finish(std::uint32_t* a, std::size_t g, const Window (&window)[4]) const {
        Vec f[4];
#pragma GCC unroll 4
        for (int t = 0; t < 4; ++t) f[t] = leaf_product(window[t], b + 8 * (4 * g + t));
        inverse_h1(f, Group(inverse_roots, g));
        for (int t = 0; t < 4; ++t) store(a + 8 * t, f[t]);
    }

    void operator()(std::uint32_t* a, std::size_t count, std::size_t first) const {
        Window window[2][4];
        prepare(a, first, window[0]);
        for (std::size_t j = 0; j < count; ++j, a += 32) {
            if (j + 1 < count) prepare(a + 32, first + j + 1, window[(j + 1) & 1]);
            finish(a, first + j, window[j & 1]);
        }
    }
};

// Inverse of a product of two transforms: leaf products of a and b (both read by index; either
// may be the output), then inverse butterflies as in ProductBottom.
struct InverseProductBottom {
    static constexpr bool kForward = false, kInverse = true;
    ProductBottom product;  // holds b
    const std::uint32_t* a;

    [[gnu::always_inline]] void prepare(std::size_t g, Window (&window)[4]) const {
        const std::uint32_t* leaves = a + 32 * g;
        const Vec f[4] = {load(leaves), load(leaves + 8), load(leaves + 16), load(leaves + 24)};
        fill_windows(window, f, product.roots, g);
    }

    void operator()(std::uint32_t* out, std::size_t count, std::size_t first) const {
        Window window[2][4];
        prepare(first, window[0]);
        for (std::size_t j = 0; j < count; ++j, out += 32) {
            if (j + 1 < count) prepare(first + j + 1, window[(j + 1) & 1]);
            product.finish(out, first + j, window[j & 1]);
        }
    }
};

// The same for a sum of K products: leaf products of each pair, reduced and added. (A separate
// type: folding K = 1 into it changed the code of exp's products, 7% slower on lc-intel.)
template <std::size_t K>
struct InverseProductSumBottom {
    static constexpr bool kForward = false, kInverse = true;
    std::array<InverseProductBottom, K> terms;

    void prepare(std::size_t g, Window (&window)[K][4]) const {
        for (std::size_t k = 0; k < K; ++k) terms[k].prepare(g, window[k]);
    }

    void operator()(std::uint32_t* out, std::size_t count, std::size_t first) const {
        Window window[2][K][4];
        prepare(first, window[0]);
        for (std::size_t j = 0; j < count; ++j, out += 32) {
            if (j + 1 < count) prepare(first + j + 1, window[(j + 1) & 1]);
            const std::size_t g = first + j;
            Vec f[4];
#pragma GCC unroll 4
            for (std::size_t t = 0; t < 4; ++t) {
                f[t] = leaf_product(window[j & 1][0][t], terms[0].product.b + 8 * (4 * g + t));
                for (std::size_t k = 1; k < K; ++k)
                    f[t] = low(add(f[t], leaf_product(window[j & 1][k][t], terms[k].product.b + 8 * (4 * g + t))));
            }
            inverse_h1(f, Group(terms[0].product.inverse_roots, g));
#pragma GCC unroll 4
            for (std::size_t t = 0; t < 4; ++t) store(out + 8 * t, f[t]);
        }
    }
};

// Forward butterflies, then leaf products with b, canonical: the transform of a product. The
// factor 2^-32 of each leaf product is undone by a Shoup multiplication by 2^32.
struct ForwardProductBottom {
    static constexpr bool kForward = true, kInverse = false;
    ProductBottom product;  // holds b

    void operator()(std::uint32_t* a, std::size_t count, std::size_t first) const {
        const Factor undo_montgomery(kR);
        Window window[2][4];
        product.prepare(a, first, window[0]);
        for (std::size_t j = 0; j < count; ++j, a += 32) {
            if (j + 1 < count) product.prepare(a + 32, first + j + 1, window[(j + 1) & 1]);
            const std::uint32_t* b = product.b + 32 * (first + j);
#pragma GCC unroll 4
            for (int t = 0; t < 4; ++t)
                store(a + 8 * t, reduce(times(leaf_product(window[j & 1][t], b + 8 * t), undo_montgomery), kP));
        }
    }
};

// Depth-first recursion over radix-4 groups, as in lib/ntt: group k at stride h holds 4h vectors
// (a polynomial mod X^4 - r[k]^2, X = x^(8h)); its children are groups 4k + t. Subtrees of at most
// kTile vectors run level by level.
template <class Bottom>
class Recursion {
public:
    Recursion(const std::uint32_t* roots, const std::uint32_t* inverse_roots, const Bottom& bottom)
        : r_(roots), ir_(inverse_roots), bottom_(bottom) {}

    // nv = 4^j >= 4 vectors at a, group k.
    void visit(std::uint32_t* a, std::size_t nv, std::size_t k) const {
        if (nv <= kTile) return tile(a, nv, k);
        const std::size_t h = nv / 4;
        if constexpr (Bottom::kForward) forward(a, h, k);
        for (std::size_t t = 0; t < 4; ++t) visit(a + 8 * t * h, h, 4 * k + t);
        if constexpr (Bottom::kInverse) inverse(a, h, k);
    }

private:
    static constexpr std::size_t kTile = 256;

    // Levels h >= 16 group by group (lib/ntt's kernels), h = 4 in one loop over its groups.
    void tile(std::uint32_t* a, std::size_t nv, std::size_t k) const {
        if constexpr (Bottom::kForward) {
            for (std::size_t h = nv / 4; h >= 16; h /= 4)
                for (std::size_t j = 0, g = k * (nv / (4 * h)); j < nv; j += 4 * h, ++g) forward(a + 8 * j, h, g);
            if (nv >= 16) kernels::forward_h4(vectors(a), nv / 16, r_, k * (nv / 16));
        }
        bottom_(a, nv / 4, k * (nv / 4));
        if constexpr (Bottom::kInverse) {
            if (nv >= 16) kernels::inverse_h4(vectors(a), nv / 16, ir_, k * (nv / 16));
            for (std::size_t h = 16; h < nv; h *= 4)
                for (std::size_t j = 0, g = k * (nv / (4 * h)); j < nv; j += 4 * h, ++g) inverse(a + 8 * j, h, g);
        }
    }

    static Vec* vectors(std::uint32_t* a) { return reinterpret_cast<Vec*>(a); }

    void forward(std::uint32_t* a, std::size_t h, std::size_t k) const {
        if (k == 0) return ntt::kernels::forward_identity(vectors(a), h, r_);
        ntt::kernels::forward(vectors(a), h, r_ + slot(k), r_ + slot(2 * k));
    }

    void inverse(std::uint32_t* a, std::size_t h, std::size_t k) const {
        if (k == 0) return ntt::kernels::inverse_identity(vectors(a), h, ir_);
        ntt::kernels::inverse(vectors(a), h, ir_ + slot(k), ir_ + slot(2 * k));
    }

    const std::uint32_t *r_, *ir_;
    Bottom bottom_;
};

// The input of a forward transform of length n: the polynomial x^shift in[0, size), shift + size
// <= n, in canonical coefficients. Vector v holds coefficients [8v, 8v + 8); those outside
// [shift, shift + size) are zero and not read.
class Source {
public:
    Source(const std::uint32_t* in, std::size_t size, std::size_t shift)
        : in_(in), shift_(shift), end_(shift + size), first_((shift + 7) / 8), first_touched_(shift / 8) {
        count_ = end_ / 8 > first_ ? end_ / 8 - first_ : 0;
        touched_ = (end_ + 7) / 8 - first_touched_;
    }

    Vec operator()(std::size_t v) const {
        if (v - first_ < count_) return _mm256_loadu_si256(reinterpret_cast<const Vec*>(in_ + (8 * v - shift_)));
        if (v - first_touched_ >= touched_) return _mm256_setzero_si256();
        return edge(in_, shift_, end_, v);
    }

    // Whether every vector outside [lo, hi) is zero.
    bool within(std::size_t lo, std::size_t hi) const {
        return touched_ == 0 || (first_touched_ >= lo && first_touched_ + touched_ <= hi);
    }

private:
    // A vector partly inside. Static, so a Source passed by value stays in registers.
    [[gnu::noinline]] static Vec edge(const std::uint32_t* in, std::size_t shift, std::size_t end, std::size_t v) {
        alignas(32) std::uint32_t x[8] = {};
        for (std::size_t i = 8 * v; i < 8 * v + 8; ++i)
            if (i >= shift && i < end) x[i - 8 * v] = in[i - shift];
        return load(x);
    }

    const std::uint32_t* in_;
    std::size_t shift_, end_;
    std::size_t first_, count_;          // vectors [first_, first_ + count_) are inside
    std::size_t first_touched_, touched_;  // vectors outside [first_touched_, first_touched_ + touched_) are zero
};

// Top levels. Forward: canonical inputs, outputs < 4P. Inverse: inputs < 2P, canonical outputs
// times s. Quarters (radix 4) or halves (radix 2) of h vectors each. Written for any input, which
// may also be out itself.

// Radix-4 identity group on the quarters a, b, c, d (a polynomial mod X^4 - 1, X = x^(n/4)):
// outputs (a + c) + (b + d), (a + c) - (b + d), (a - c) + z (b - d), (a - c) - z (b - d), z = r[1].
// Sources in one half skip the zero quarters.
[[gnu::noinline]] inline void forward_top4(Source in, Vec* out, std::size_t h, const std::uint32_t* roots) {
    const Factor z(roots[1], roots[9]);
    const Vec p = broadcast(kP);
    if (in.within(0, 2 * h)) {  // c = d = 0
        for (std::size_t j = 0; j < h; ++j) {
            const Vec a = in(j), b = in(j + h), zb = times(b, z);
            out[j] = add(a, b), out[j + h] = diff(a, b), out[j + 2 * h] = add(a, zb), out[j + 3 * h] = diff(a, zb);
        }
        return;
    }
    if (in.within(2 * h, 4 * h)) {  // a = b = 0
        for (std::size_t j = 0; j < h; ++j) {
            const Vec c = in(j + 2 * h), d = in(j + 3 * h);
            const Vec mc = _mm256_sub_epi32(p, c), zmd = times(_mm256_sub_epi32(p, d), z);
            out[j] = add(c, d), out[j + h] = diff(c, d), out[j + 2 * h] = add(mc, zmd), out[j + 3 * h] = diff(mc, zmd);
        }
        return;
    }
    for (std::size_t j = 0; j < h; ++j) {
        const Vec a = in(j), b = in(j + h), c = in(j + 2 * h), d = in(j + 3 * h);
        const Vec ac = add(a, c), amc = _mm256_sub_epi32(add(a, p), c);  // < 2P
        const Vec bd = add(b, d), zbmd = times(_mm256_sub_epi32(add(b, p), d), z);
        out[j] = add(ac, bd), out[j + h] = diff(ac, bd);
        out[j + 2 * h] = add(amc, zbmd), out[j + 3 * h] = diff(amc, zbmd);
    }
}

// Radix-2 on the halves u, v: outputs u + v, u - v.
[[gnu::noinline]] inline void forward_top2(Source in, Vec* out, std::size_t h) {
    const Vec p = broadcast(kP);
    if (in.within(0, h)) {  // v = 0
        for (std::size_t j = 0; j < h; ++j) out[j] = out[j + h] = in(j);
        return;
    }
    if (in.within(h, 2 * h)) {  // u = 0
        for (std::size_t j = 0; j < h; ++j) {
            const Vec v = in(j + h);
            out[j] = v, out[j + h] = _mm256_sub_epi32(p, v);
        }
        return;
    }
    for (std::size_t j = 0; j < h; ++j) {
        const Vec u = in(j), v = in(j + h);
        out[j] = add(u, v), out[j + h] = _mm256_sub_epi32(add(u, p), v);
    }
}

inline void inverse_top4(Vec* f, std::size_t h, Half output, const std::uint32_t* inverse_roots, const Factor& s) {
    if (output == Half::kBoth) return ntt::detail::inverse_radix4(f, h, inverse_roots, s);
    const Factor z(inverse_roots[1], inverse_roots[9]);
    const auto scale = [&s](Vec x) { return reduce(times(x, s), kP); };
    for (std::size_t j = 0; j < h; ++j) {
        const Vec p0 = f[j], p1 = f[j + h], p2 = f[j + 2 * h], p3 = f[j + 3 * h];
        const Vec ab = low(add(p0, p1)), cd = low(add(p2, p3));
        const Vec amb = low(diff(p0, p1)), cmd = times(diff(p2, p3), z);
        if (output == Half::kLower) {
            f[j] = scale(add(ab, cd)), f[j + h] = scale(add(amb, cmd));
        } else {
            f[j + 2 * h] = scale(diff(ab, cd)), f[j + 3 * h] = scale(diff(amb, cmd));
        }
    }
}

inline void inverse_top2(Vec* f, std::size_t h, Half output, std::uint32_t scale) {
    if (output == Half::kBoth) {
        alignas(32) std::uint32_t s[16] = {};  // table layout: s at entry 1
        s[1] = scale;
        s[9] = ntt::detail::quotient(scale);
        return ntt::kernels::scale_radix2(f, h, s);
    }
    const Factor s(scale);
    for (std::size_t j = 0; j < h; ++j) {
        if (output == Half::kLower) f[j] = reduce(times(add(f[j], f[j + h]), s), kP);
        else f[j + h] = reduce(times(diff(f[j], f[j + h]), s), kP);
    }
}

}  // namespace detail

class Transform {
public:
    static constexpr int kMinLog = 6, kMaxLog = ntt::kMaxLog;

    // Arena words the tables take.
    static constexpr std::size_t words(int lg_max) { return Arena::footprint(2 * ntt::detail::table_words(lg_max)); }

    // Tables for transforms of length up to 2^lg_max, kMinLog <= lg_max <= kMaxLog, from arena.
    Transform(Arena& arena, int lg_max) : lg_max_(lg_max) {
        if (lg_max < kMinLog || lg_max > kMaxLog) std::abort();
        const std::size_t table = ntt::detail::table_words(lg_max), entries = (std::size_t(1) << lg_max) / 16;
        roots_ = arena.take(2 * table).data();
        inverse_roots_ = roots_ + table;
        ntt::detail::build_table(roots_, entries, ntt::detail::kRoots[0]);
        ntt::detail::build_table(inverse_roots_, entries, ntt::detail::kRoots[1]);
    }

    int lg_max() const { return lg_max_; }

    // The tables, for bottoms built outside this class (inverse_with).
    const std::uint32_t* roots() const { return roots_; }
    const std::uint32_t* inverse_roots() const { return inverse_roots_; }

    // out = the transform of x^shift in, of length n = out.size(): coefficients in [0, P), those
    // outside [shift, shift + in.size()) zero (shift + in.size() <= n). in may lie inside out at
    // offset shift (in place); otherwise the two must not overlap.
    void forward(std::span<const std::uint32_t> in, std::size_t shift, std::span<std::uint32_t> out) const {
        run(out, source(in, shift, out.size()), detail::ForwardBottom{roots_}, 0, Half::kBoth);
    }

    // In place: coefficients in [0, P) -> transform.
    void forward(std::span<std::uint32_t> a) const { forward(a, 0, a); }

    // Doubling: out = the upper half of the transform of length 2n of x^shift in, n = out.size(),
    // in as for forward() (needs lg_max >= lg + 1). Its leaves are n/8 .. n/4 - 1: the transform of
    // x^shift in mod (x^n + 1). With forward(in, shift, lower) it gives the transform of length 2n.
    void forward_upper(std::span<const std::uint32_t> in, std::size_t shift, std::span<std::uint32_t> out) const {
        using namespace detail;
        check_length(2 * out.size());
        const Source src = source(in, shift, out.size());
        const detail::Recursion recursion(roots_, inverse_roots_, ForwardBottom{roots_});
        const std::size_t nv = out.size() / 8;
        auto* v = reinterpret_cast<Vec*>(out.data());
        if (std::countr_zero(nv) % 2 == 0) {  // 2n / 8 = 2 * 4^j: group 1 below a radix-2 level
            for (std::size_t j = 0; j < nv; ++j) v[j] = src(j);
            return recursion.visit(out.data(), nv, 1);
        }
        // 2n / 8 = 4^j: groups 2 and 3 below the radix-4 identity group, whose upper quarters are 0.
        const std::size_t h = nv / 2;
        const Factor z(roots_[1], roots_[9]);
        for (std::size_t j = 0; j < h; ++j) {
            const Vec a = src(j), zb = times(src(j + h), z);
            v[j] = add(a, zb), v[j + h] = diff(a, zb);
        }
        recursion.visit(out.data(), h, 2);
        recursion.visit(out.data() + 8 * h, h, 3);
    }

    // out = the coefficients in [0, P) of the transform in, both of length n = out.size(). in may
    // be out; otherwise the two must not overlap.
    void inverse(std::span<const std::uint32_t> in, std::span<std::uint32_t> out, Half output = Half::kBoth) const {
        run(out, detail::Source(nullptr, 0, 0), detail::InverseBottom{inverse_roots_, in.data()}, inverse_scale(out.size(), false),
            output);
    }

    // In place: transform -> coefficients in [0, P).
    void inverse(std::span<std::uint32_t> a, Half output = Half::kBoth) const { inverse(a, a, output); }

    // out = c (x^shift in) b mod (x^n - 1) for b a transform of length n = out.size(), c < P; in
    // as for forward(). Only the output half of out is computed.
    void cyclic_product(std::span<const std::uint32_t> in, std::size_t shift, std::span<std::uint32_t> out,
                        std::span<const std::uint32_t> b, Half output = Half::kBoth, std::uint32_t c = 1) const {
        const std::uint32_t scale = ntt::detail::multiply_mod(inverse_scale(out.size(), true), c);
        run(out, source(in, shift, out.size()), detail::ProductBottom{roots_, inverse_roots_, b.data()}, scale, output);
    }

    // In place: a = a b mod (x^n - 1).
    void cyclic_product(std::span<std::uint32_t> a, std::span<const std::uint32_t> b) const { cyclic_product(a, 0, a, b); }

    // out = the coefficients of a b mod (x^n - 1) for transforms a and b of length n = out.size().
    // Only the output half of out is computed. out may be a or b; otherwise none may overlap.
    void inverse_product(std::span<const std::uint32_t> a, std::span<const std::uint32_t> b, std::span<std::uint32_t> out,
                         Half output = Half::kBoth) const {
        const detail::ProductBottom product{roots_, inverse_roots_, b.data()};
        run(out, detail::Source(nullptr, 0, 0), detail::InverseProductBottom{product, a.data()}, inverse_scale(out.size(), true),
            output);
    }

    // Two transforms of the same length.
    struct Pair {
        std::span<const std::uint32_t> a, b;
    };

    // out = the coefficients of the sum of a b mod (x^n - 1) over 1 to 3 pairs of transforms of
    // length n = out.size(). Only the output half of out is computed. out may be an operand.
    void inverse_product_sum(std::span<const Pair> pairs, std::span<std::uint32_t> out, Half output = Half::kBoth) const {
        switch (pairs.size()) {
            case 1: return inverse_product(pairs[0].a, pairs[0].b, out, output);
            case 2: return inverse_products<2>(pairs, out, output);
            case 3: return inverse_products<3>(pairs, out, output);
            default: std::abort();
        }
    }

    // out = the coefficients of the transform of length n = out.size() whose leaves, times 2^-32
    // (as leaf products carry), bottom(out, count, first) writes for groups first .. first +
    // count - 1 with the inverse butterflies at h = 1 applied (outputs < 2P), as
    // InverseProductBottom does for a b. Only the output half of out is computed.
    template <class Bottom>
    void inverse_with(const Bottom& bottom, std::span<std::uint32_t> out, Half output = Half::kBoth) const {
        run(out, detail::Source(nullptr, 0, 0), bottom, inverse_scale(out.size(), true), output);
    }

    // out = the transform of (x^shift in) b mod (x^n - 1) for b a transform of length
    // n = out.size(); in as for forward(). out and b must not overlap.
    void forward_product(std::span<const std::uint32_t> in, std::size_t shift, std::span<std::uint32_t> out,
                         std::span<const std::uint32_t> b) const {
        const detail::ProductBottom product{roots_, inverse_roots_, b.data()};
        run(out, source(in, shift, out.size()), detail::ForwardProductBottom{product}, 0, Half::kBoth);
    }

    // a = a b, both transforms of the same length.
    void multiply(std::span<std::uint32_t> a, std::span<const std::uint32_t> b) const {
        products(a.data(), a.data(), b.data(), a.size(), [](detail::Vec, detail::Vec p) { return p; });
    }

    // c = c + a b, all transforms of the same length.
    void multiply_add(std::span<std::uint32_t> c, std::span<const std::uint32_t> a,
                      std::span<const std::uint32_t> b) const {
        products(c.data(), a.data(), b.data(), a.size(), [](detail::Vec c, detail::Vec p) { return detail::add(c, p); });
    }

private:
    void check_length(std::size_t n) const {
        const int lg = std::countr_zero(n);
        if (!std::has_single_bit(n) || lg < kMinLog || lg > lg_max_) std::abort();
    }

    // The scale of an inverse transform of length n (kInverseScales), with 2^32 if montgomery.
    std::uint32_t inverse_scale(std::size_t n, bool montgomery) const {
        check_length(n);
        return detail::kInverseScales[montgomery][std::countr_zero(n)];
    }

    template <std::size_t K>
    void inverse_products(std::span<const Pair> pairs, std::span<std::uint32_t> out, Half output) const {
        detail::InverseProductSumBottom<K> bottom{};
        for (std::size_t k = 0; k < K; ++k) bottom.terms[k] = {{roots_, inverse_roots_, pairs[k].b.data()}, pairs[k].a.data()};
        run(out, detail::Source(nullptr, 0, 0), bottom, inverse_scale(out.size(), true), output);
    }

    static detail::Source source(std::span<const std::uint32_t> in, std::size_t shift, std::size_t n) {
        if (shift > n || in.size() > n - shift) std::abort();
        return detail::Source(in.data(), in.size(), shift);
    }

    // Top level, the subtrees, the top level's inverse with the scale (canonical output).
    // n / 8 = 4^j: one radix-4 group; n / 8 = 2 * 4^j: a radix-2 level.
    template <class Bottom>
    void run(std::span<std::uint32_t> a, const detail::Source& in, const Bottom& bottom, std::uint32_t scale,
             Half output) const {
        using namespace detail;
        check_length(a.size());
        const detail::Recursion recursion(roots_, inverse_roots_, bottom);
        const std::size_t nv = a.size() / 8;
        auto* v = reinterpret_cast<Vec*>(a.data());
        if (std::countr_zero(nv) % 2 == 0) {
            const std::size_t h = nv / 4;
            if constexpr (Bottom::kForward) forward_top4(in, v, h, roots_);
            for (std::size_t t = 0; t < 4; ++t) recursion.visit(a.data() + 8 * t * h, h, t);
            if constexpr (Bottom::kInverse) inverse_top4(v, h, output, inverse_roots_, Factor(scale));
        } else {
            const std::size_t h = nv / 2;
            if constexpr (Bottom::kForward) forward_top2(in, v, h);
            recursion.visit(a.data(), h, 0);
            recursion.visit(a.data() + 8 * h, h, 1);
            if constexpr (Bottom::kInverse) inverse_top2(v, h, output, scale);
        }
    }

    // out = combine(out, a b mod P) leaf by leaf, canonical.
    template <class Combine>
    void products(std::uint32_t* out, const std::uint32_t* a, const std::uint32_t* b, std::size_t n, Combine combine) const {
        using namespace detail;
        check_length(n);
        const Factor undo_montgomery(kR);
        Window window[2];
        fill_window(window[0], load(a), leaf_weight(roots_, 0));
        for (std::size_t p = 0; p < n / 8; ++p) {
            if (p + 1 < n / 8) fill_window(window[(p + 1) & 1], load(a + 8 * p + 8), leaf_weight(roots_, p + 1));
            const Vec product = reduce(times(leaf_product(window[p & 1], b + 8 * p), undo_montgomery), kP);
            store(out + 8 * p, canonical(combine(load(out + 8 * p), product)));
        }
    }

    int lg_max_;
    std::uint32_t *roots_, *inverse_roots_;
};

}  // namespace poly

namespace poly {

namespace detail {

inline Vec load_unaligned(const std::uint32_t* p) { return _mm256_loadu_si256(reinterpret_cast<const Vec*>(p)); }
inline void store_unaligned(std::uint32_t* p, Vec x) { _mm256_storeu_si256(reinterpret_cast<Vec*>(p), x); }

// a b / 2^32 mod P in [0, 2P), for a b < 2^32 P (for example a, b < 2P). Each 64-bit sum
// a b + m P stays below 2^33 P.
inline Vec montgomery(Vec a, Vec b) {
    const Vec ni = broadcast(ntt::kernels::kNI), p = broadcast(kP);
    Vec even = _mm256_mul_epu32(a, b);
    Vec odd = _mm256_mul_epu32(_mm256_srli_epi64(a, 32), _mm256_srli_epi64(b, 32));
    even = _mm256_add_epi64(even, _mm256_mul_epu32(_mm256_mul_epu32(even, ni), p));
    odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_mul_epu32(odd, ni), p));
    return _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xAA);
}

// The integers [k, k + 8) times 2^32 mod P, for multiplying by them with montgomery().
class Indices {
public:
    explicit Indices(std::size_t k) {
        alignas(32) std::uint32_t x[8];
        for (std::uint32_t i = 0; i < 8; ++i) x[i] = std::uint32_t((std::uint64_t(k + i) << 32) % kP);
        value_ = load(x);
    }

    Vec value() const { return value_; }
    void next() { value_ = reduce(add(value_, broadcast(kStep)), kP); }  // k += 8

private:
    static constexpr std::uint32_t kStep = std::uint32_t((std::uint64_t(8) << 32) % kP);
    Vec value_;
};

inline std::uint32_t scalar_inverse(std::uint32_t x) { return ntt::detail::power(x, kP - 2); }

// out[i] = a(i) / (first + i) for i < out.size(), where a(i) is lane i % 8 of a(8 (i / 8)), a
// vector in [0, 2P). a(j) may read past the end of out's range (lanes discarded), but not the
// words of out. Montgomery's batch inversion in 4 interleaved vector chains: out first holds
// prefix products of blocks of 32 integers, lane by lane, each with a factor 2^-32 per step;
// the factors cancel in the backward pass. first >= 1, first + out.size() <= P.
template <class A>
void divide_by_index(std::size_t first, std::span<std::uint32_t> out, const A& a) {
    constexpr std::size_t kLanes = 32;
    const std::size_t n = out.size();
    if (n == 0) return;
    const std::size_t blocks = (n + kLanes - 1) / kLanes, last = kLanes * (blocks - 1);
    const Vec one = broadcast(1), step = broadcast(kLanes);
    // The integers of block b: first + 32 b + lane; lanes past n count as 1.
    Vec x[4];
    for (int v = 0; v < 4; ++v)
        x[v] = _mm256_add_epi32(broadcast(std::uint32_t(first + 8 * v)), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7));
    const auto valid = [n](std::size_t at) {  // lanes of the vector at index at that are < n
        const Vec lanes = _mm256_add_epi32(broadcast(std::uint32_t(at)), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7));
        return _mm256_cmpgt_epi32(broadcast(std::uint32_t(n)), lanes);  // n < 2^31
    };
    const auto masked = [&](Vec value, std::size_t at) { return at + 8 <= n ? value : _mm256_blendv_epi8(one, value, valid(at)); };

    Vec prefix[4];
    for (int v = 0; v < 4; ++v) prefix[v] = masked(x[v], 8 * v);
    for (std::size_t b = kLanes; b < n; b += kLanes) {
        for (int v = 0; v < 4; ++v) {
            store_unaligned(out.data() + b - kLanes + 8 * v, prefix[v]);
            x[v] = _mm256_add_epi32(x[v], step);
            prefix[v] = montgomery(prefix[v], masked(x[v], b + 8 * v));
        }
    }

    // inverse[lane] = 2^32 / (prefix product of the last block), by one more batch inversion.
    alignas(32) std::uint32_t total[kLanes], inverse[kLanes];
    for (int v = 0; v < 4; ++v) store(total + 8 * v, canonical(prefix[v]));
    std::uint32_t running = 1;
    for (std::size_t l = 0; l < kLanes; ++l) {
        inverse[l] = running;
        running = ntt::detail::multiply_mod(running, total[l]);
    }
    running = ntt::detail::multiply_mod(scalar_inverse(running), kR);
    for (std::size_t l = kLanes; l-- > 0;) {
        inverse[l] = ntt::detail::multiply_mod(inverse[l], running);
        running = ntt::detail::multiply_mod(running, total[l]);
    }

    // Backward: 1 / x = prefix(b - 1) inverse(b) 2^-32, inverse(b - 1) = inverse(b) x 2^-32.
    // inverse carries an extra 2^32, which the product with a(i) removes.
    Vec inv[4];
    for (int v = 0; v < 4; ++v) inv[v] = load(inverse + 8 * v);
    const auto put = [&](std::size_t at, Vec reciprocal) {
        const Vec q = canonical(montgomery(reciprocal, a(at)));
        if (at + 8 <= n) return store_unaligned(out.data() + at, q);
        _mm256_maskstore_epi32(reinterpret_cast<int*>(out.data() + at), valid(at), q);
    };
    for (std::size_t b = last; b > 0; b -= kLanes) {
        for (int v = 0; v < 4; ++v) {
            const std::size_t at = b + 8 * v;
            if (at < n) put(at, montgomery(load_unaligned(out.data() + at - kLanes), inv[v]));
            inv[v] = montgomery(inv[v], masked(x[v], at));
            x[v] = _mm256_sub_epi32(x[v], step);
        }
    }
    for (int v = 0; v < 4; ++v)
        if (8 * std::size_t(v) < n) put(8 * v, inv[v]);
}

}  // namespace detail

// d[i] = (i + 1) f[i + 1] for i < d.size(), with f[j] = 0 for j >= f.size(). d may start at f
// (in place); otherwise the two must not overlap.
inline void derivative(std::span<const std::uint32_t> f, std::span<std::uint32_t> d) {
    using namespace detail;
    const std::size_t n = d.size(), full = std::min(n, f.size() > 0 ? f.size() - 1 : 0) / 8 * 8;
    Indices index(1);
    for (std::size_t i = 0; i < full; i += 8, index.next())
        store_unaligned(d.data() + i, canonical(montgomery(load_unaligned(f.data() + i + 1), index.value())));
    for (std::size_t i = full; i < n; ++i)
        d[i] = i + 1 < f.size() ? ntt::detail::multiply_mod(std::uint32_t(i + 1), f[i + 1]) : 0;
}

// q[i] = a[i] / (first + i) for i < q.size() = a.size(). first >= 1, first + a.size() <= P.
// a and q must not overlap.
inline void divide_by_index(std::span<const std::uint32_t> a, std::size_t first, std::span<std::uint32_t> q) {
    if (a.size() != q.size() || first == 0 || first + a.size() > kModulus) std::abort();
    const std::size_t n = a.size();
    detail::divide_by_index(first, q, [a, n](std::size_t at) {
        if (at + 8 <= n) return detail::load_unaligned(a.data() + at);
        alignas(32) std::uint32_t rest[8] = {};
        std::copy(a.begin() + at, a.end(), rest);
        return detail::load(rest);
    });
}

}  // namespace poly
// lib/poly/inverse.hpp
// Inverse of a power series modulo 998244353: g = 1 / f mod x^n. Design: lib/poly/notes.md.
//
//   const std::size_t n = ...;
//   poly::Arena arena(poly::Transform::words(poly::inverse_log(n)) + poly::inverse_scratch(n) + ...);
//   poly::Transform t(arena, poly::inverse_log(n));
//   poly::inverse(t, f, g, arena.take(poly::inverse_scratch(n)));  // g.size() == n

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>


namespace poly {

namespace detail {

// Below this many coefficients the inverse is computed directly.
inline constexpr std::size_t kInverseBase = 32;

// g = 1 / f mod x^n, n = g.size() <= kInverseBase, by the recurrence f0 g_i = -sum f_j g_(i-j).
inline void inverse_direct(std::span<const std::uint32_t> f, std::span<std::uint32_t> g) {
    using ntt::detail::multiply_mod;
    const std::uint32_t inv0 = ntt::detail::power(f[0], kP - 2);
    g[0] = inv0;
    for (std::size_t i = 1; i < g.size(); ++i) {
        std::uint64_t sum = 0;  // fewer than kInverseBase terms < P
        for (std::size_t j = 1; j <= std::min(i, f.size() - 1); ++j) {
            sum += std::uint64_t(f[j]) * g[i - j] % kP;
        }
        g[i] = multiply_mod(std::uint32_t(sum % kP ? kP - sum % kP : 0), inv0);
    }
}

}  // namespace detail

// Transform length the inverse uses for n coefficients: the Transform needs lg_max >= this.
inline int inverse_log(std::size_t n) {
    return std::max(Transform::kMinLog, int(std::bit_width(std::max<std::size_t>(n, 2) - 1)));
}

// Scratch words for inverse() of n coefficients.
inline std::size_t inverse_scratch(std::size_t n) { return 2 * Arena::footprint(std::size_t(1) << inverse_log(n)); }

// One Newton step: to = (1 / f)[k, k + to.size()) from g = 1 / f mod x^k, to.size() <= k, with
// transforms of length 2k (t: lg_max >= log2(2k)):
//   e = f g mod (x^2k - 1), whose coefficients [k, 2k) are those of f g;
//   to = -(x^k e[k, 2k) g mod (x^2k - 1))[k, k + to.size()).
// 5 transforms of length 2k (g's is used twice). gt, work: 2k words each, 32-byte aligned. f may
// start at work (f is then overwritten); to may start at work[k] (no copy is made then). Otherwise
// none may overlap. (Writing the transform's output half straight into to was slower on lc-intel
// than this copy: lib/poly/notes.md.)
inline void inverse_step(const Transform& t, std::span<const std::uint32_t> f, std::span<const std::uint32_t> g,
                         std::span<std::uint32_t> to, std::span<std::uint32_t> gt, std::span<std::uint32_t> work) {
    const std::size_t k = g.size();
    t.forward(g, 0, gt);
    t.cyclic_product(f.first(std::min(2 * k, f.size())), 0, work, gt, Half::kUpper);
    t.cyclic_product(work.subspan(k), k, work, gt, Half::kUpper, detail::kP - 1);
    if (to.data() != work.data() + k) std::copy_n(work.begin() + std::ptrdiff_t(k), to.size(), to.begin());
}

// g = 1 / f mod x^n for n = g.size() >= 1. f[0] != 0; coefficients of f past f.size() are zero.
// scratch: inverse_scratch(n) words, 32-byte aligned (from an Arena). t: lg_max >= inverse_log(n).
// Newton steps from kInverseBase, each doubling the known prefix of g.
inline void inverse(const Transform& t, std::span<const std::uint32_t> f, std::span<std::uint32_t> g,
                    std::span<std::uint32_t> scratch) {
    const std::size_t n = g.size();
    std::size_t k = std::min(n, detail::kInverseBase);
    detail::inverse_direct(f, g.first(k));
    for (; k < n; k *= 2) {
        const std::size_t len = 2 * k;
        inverse_step(t, f, g.first(k), g.subspan(k, std::min(k, n - k)), scratch.first(len),
                     scratch.subspan(Arena::footprint(len), len));
    }
}

}  // namespace poly
// lib/poly/product_tree.hpp
// Products of many polynomials modulo 998244353 by product trees, with transform doubling.
// x86-64 with AVX2. Design: lib/poly/notes.md (Product tree).
//
//   poly::Arena arena(poly::TreeTransform::words(lg) + ...);
//   const poly::TreeTransform t(arena, lg);  // transforms of 2^3 .. 2^lg words
//   poly::ProductTree<poly::LaneLayout, Slots> lanes(t, slots, arena.take(words));
//   const auto root = lanes.root();          // 8 products, one per lane
//   poly::ProductTree<poly::StandardLayout, Items> top(t, items, arena.take(words));
//   const auto product = top.root();         // one product
//
// Coefficients are in Montgomery form (x 2^32 mod P) throughout: products of transforms then
// need no correction (leaf products and pointwise products both carry 2^-32).
//
// Layouts. Standard: a polynomial is its coefficients, the transforms are Transform's (n / 8
// leaves mod x^8 - w_p). Lanes: 8 polynomials side by side, word 8 j + l = coefficient j of
// polynomial l; the same transforms of 8 m words then act on each lane as a transform of length
// m with leaves of one coefficient (X = x^8 in Transform's terms is x here), so products are
// pointwise.
//
// Tree: leaves 0 .. count - 1, each one polynomial (a slot of 8 in lanes) of degree >= 1. A node
// covers leaves [lo, hi) and is split where the prefix sums of degree(k) come closest to halves.
// Its length L is a power of two >= its degree (>= 8 in the standard layout): its product p comes
// from the children's transforms of length L as p mod (x^L - 1); if deg p = L, p[L] is the
// product of the leading coefficients and p[0] is corrected by it. The transform of length L' > L
// that the parent needs is that of length L (kept) and transforms of p mod (x^m + 1) for
// m = L .. L' / 2 (forward_upper), from the coefficients of p. Per node of length L: one product
// pass, one inverse, one forward of length L. In lanes, nodes of degree <= 32 are multiplied out
// by schoolbook (64-bit sums, one Montgomery step per coefficient), then transformed.
//
// Nodes are computed depth first; scratch is a stack (ProductTree::scratch_words).

#include <immintrin.h>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>


namespace poly {

namespace detail {

inline Vec add_mod(Vec x, Vec y) { return reduce(add(x, y), kP); }                                      // x, y < P
inline Vec subtract_mod(Vec x, Vec y) { return reduce(_mm256_sub_epi32(add(x, broadcast(kP)), y), kP); }  // x, y < P

// x 2^32 mod P in [0, P), for x < 2^32.
inline Vec to_montgomery(Vec x) { return reduce(times(x, Factor(kR)), kP); }

// Block k of m vectors is a polynomial mod (X^m - r[k]^2), split into blocks 2k, 2k + 1 by
// X^(m/2) = +-r[k]: Transform's radix-2 steps, for transforms of 1, 2, 4 vectors (8 .. 32 words).
inline void forward_small(Vec* f, std::size_t m, std::size_t k, const std::uint32_t* roots) {
    if (m == 1) return;
    const std::size_t h = m / 2;
    const Factor s = entry(roots, k);
    for (std::size_t j = 0; j < h; ++j) {
        const Vec lo = f[j], hi = reduce(times(f[j + h], s), kP);
        f[j] = add_mod(lo, hi), f[j + h] = subtract_mod(lo, hi);
    }
    forward_small(f, h, 2 * k, roots);
    forward_small(f + h, h, 2 * k + 1, roots);
}

// Inverse steps; the output is m times the input polynomial, canonical.
inline void inverse_small(Vec* f, std::size_t m, std::size_t k, const std::uint32_t* inverse_roots) {
    if (m == 1) return;
    const std::size_t h = m / 2;
    inverse_small(f, h, 2 * k, inverse_roots);
    inverse_small(f + h, h, 2 * k + 1, inverse_roots);
    const Factor s = entry(inverse_roots, k);
    for (std::size_t j = 0; j < h; ++j) {
        const Vec a = f[j], b = f[j + h];
        f[j] = add_mod(a, b), f[j + h] = reduce(times(_mm256_sub_epi32(add(a, broadcast(kP)), b), s), kP);
    }
}

// r[i] = word i of each of r[0 .. 8): an 8 x 8 transpose.
inline void transpose8(Vec (&r)[8]) {
    Vec t[8], u[8];
    for (int i = 0; i < 8; i += 2) t[i] = _mm256_unpacklo_epi32(r[i], r[i + 1]), t[i + 1] = _mm256_unpackhi_epi32(r[i], r[i + 1]);
    for (int i = 0; i < 8; i += 4)
        for (int k = 0; k < 2; ++k)
            u[i + 2 * k] = _mm256_unpacklo_epi64(t[i + k], t[i + k + 2]), u[i + 2 * k + 1] = _mm256_unpackhi_epi64(t[i + k], t[i + k + 2]);
    for (int i = 0; i < 4; ++i)
        r[i] = _mm256_permute2x128_si256(u[i], u[i + 4], 0x20), r[i + 4] = _mm256_permute2x128_si256(u[i], u[i + 4], 0x31);
}

// Montgomery product of scalars: x y / 2^32 mod P.
inline std::uint32_t montgomery_scalar(std::uint32_t x, std::uint32_t y) {
    constexpr std::uint32_t kInverseR = ntt::detail::power(kR, kP - 2);
    return ntt::detail::multiply_mod(ntt::detail::multiply_mod(x, y), kInverseR);
}

// Lanes: c = a b for polynomials of degrees m and k (m + k <= 32), m + 1 and k + 1 vectors in
// Montgomery form; c canonical. Coefficient sums of up to 17 products < P^2 in 64-bit lanes. Up to
// 12 products: one Montgomery step (< 3.8P). More: first 2^32 h + l -> h 2^32 + l mod P (< 2^62),
// then the step (< 2P + 1).
[[gnu::always_inline]] inline void multiply_lanes(const std::uint32_t* a, std::size_t m, const std::uint32_t* b, std::size_t k,
                                                  std::uint32_t* c) {
    const Vec ni = broadcast(ntt::kernels::kNI), p = broadcast(kP), r = broadcast(kR);
    Vec x[33], xo[33], y[33], yo[33];  // odd lanes moved to the even ones
#pragma GCC unroll 33
    for (std::size_t i = 0; i <= m; ++i) x[i] = load(a + 8 * i), xo[i] = _mm256_srli_epi64(x[i], 32);
#pragma GCC unroll 33
    for (std::size_t j = 0; j <= k; ++j) y[j] = load(b + 8 * j), yo[j] = _mm256_srli_epi64(y[j], 32);
    const auto fold = [r](Vec s) { return _mm256_add_epi64(_mm256_mul_epu32(_mm256_srli_epi64(s, 32), r), _mm256_blend_epi32(s, _mm256_setzero_si256(), 0xAA)); };
#pragma GCC unroll 65
    for (std::size_t t = 0; t <= m + k; ++t) {
        Vec even = _mm256_setzero_si256(), odd = _mm256_setzero_si256();
        const std::size_t first = t > k ? t - k : 0, last = std::min(t, m);
#pragma GCC unroll 17
        for (std::size_t i = first; i <= last; ++i) {
            even = _mm256_add_epi64(even, _mm256_mul_epu32(x[i], y[t - i]));
            odd = _mm256_add_epi64(odd, _mm256_mul_epu32(xo[i], yo[t - i]));
        }
        if (last - first >= 12) even = fold(even), odd = fold(odd);
        even = _mm256_add_epi64(even, _mm256_mul_epu32(_mm256_mul_epu32(even, ni), p));
        odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_mul_epu32(odd, ni), p));
        store(c + 8 * t, canonical(_mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xAA)));
    }
}

// multiply_lanes for m = k = 1, 2, 4, 8, 16 unrolled; others by the loops.
inline void multiply_lanes_any(const std::uint32_t* a, std::size_t m, const std::uint32_t* b, std::size_t k, std::uint32_t* c) {
    if (m == k) {
        switch (m) {
            case 1: return multiply_lanes(a, 1, b, 1, c);
            case 2: return multiply_lanes(a, 2, b, 2, c);
            case 4: return multiply_lanes(a, 4, b, 4, c);
            case 8: return multiply_lanes(a, 8, b, 8, c);
            case 16: return multiply_lanes(a, 16, b, 16, c);
        }
    }
    multiply_lanes(a, m, b, k, c);
}

// LIFO allocation from one span: spans as Arena's (32-byte aligned, 16 words after each).
class Stack {
public:
    explicit Stack(std::span<std::uint32_t> memory) : base_(memory.data()), size_(memory.size()) {}

    std::size_t mark() const { return top_; }
    void release(std::size_t mark) { top_ = mark; }

    std::uint32_t* take(std::size_t n) {
        const std::size_t need = Arena::footprint(n);
        if (top_ + need > size_) std::abort();
        std::uint32_t* const p = base_ + top_;
        top_ += need;
        return p;
    }

private:
    std::uint32_t* base_;
    std::size_t size_, top_ = 0;
};

}  // namespace detail

// Twiddle tables and transforms of 2^3 .. 2^lg_max words on the caller's spans, as Transform's
// (same leaves w_p), with cached scales; 8, 16 and 32 words by radix-2 steps.
class TreeTransform {
public:
    static constexpr std::size_t words(int lg_max) {
        return Arena::footprint(2 * ntt::detail::table_words(std::max(lg_max, Transform::kMinLog)));
    }

    TreeTransform(Arena& arena, int lg_max) : lg_max_(lg_max) {
        if (lg_max < 3 || lg_max > Transform::kMaxLog) std::abort();
        const int lg = std::max(lg_max, Transform::kMinLog);
        const std::size_t table = ntt::detail::table_words(lg), entries = (std::size_t(1) << lg) / 16;
        roots_ = arena.take(2 * table).data();
        inverse_roots_ = roots_ + table;
        ntt::detail::build_table(roots_, entries, ntt::detail::kRoots[0]);
        ntt::detail::build_table(inverse_roots_, entries, ntt::detail::kRoots[1]);
        for (int k = 3; k <= lg_max; ++k) leaf_scale_[k] = ntt::detail::power(std::uint32_t(1) << (k - 3), detail::kP - 2);
    }

    int lg_max() const { return lg_max_; }

    // out = the transform of x^shift in, n = out.size() words, as Transform::forward.
    void forward(std::span<const std::uint32_t> in, std::size_t shift, std::span<std::uint32_t> out) const {
        using namespace detail;
        const Source src = source(in, shift, out.size());
        if (out.size() < 64) return small(src, out, 0);
        run(out, src, ForwardBottom{roots_}, 0);
    }

    // out = the upper half of the transform of 2n words of x^shift in, n = out.size(), as
    // Transform::forward_upper.
    void forward_upper(std::span<const std::uint32_t> in, std::size_t shift, std::span<std::uint32_t> out) const {
        using namespace detail;
        check_length(2 * out.size());
        const Source src = source(in, shift, out.size());
        if (out.size() < 64) return small(src, out, 1);
        const Recursion recursion(roots_, inverse_roots_, ForwardBottom{roots_});
        const std::size_t nv = out.size() / 8;
        auto* v = reinterpret_cast<Vec*>(out.data());
        if (std::countr_zero(nv) % 2 == 0) {  // group 1 below a radix-2 level
            for (std::size_t j = 0; j < nv; ++j) v[j] = src(j);
            return recursion.visit(out.data(), nv, 1);
        }
        const std::size_t h = nv / 2;  // groups 2 and 3 below the radix-4 identity group
        const Factor z(roots_[1], roots_[9]);
        for (std::size_t j = 0; j < h; ++j) {
            const Vec a = src(j), zb = times(src(j + h), z);
            v[j] = add(a, zb), v[j + h] = diff(a, zb);
        }
        recursion.visit(out.data(), h, 2);
        recursion.visit(out.data() + 8 * h, h, 3);
    }

    // out = c times the coefficients of the transform in (n = out.size() words, c < P). in may
    // be out; otherwise they must not overlap.
    void inverse(std::span<const std::uint32_t> in, std::span<std::uint32_t> out, std::uint32_t c = 1) const {
        using namespace detail;
        check_length(out.size());
        if (out.size() < 64) {
            const std::size_t nv = out.size() / 8;
            Vec f[4];
            for (std::size_t j = 0; j < nv; ++j) f[j] = load(in.data() + 8 * j);
            inverse_small(f, nv, 0, inverse_roots_);
            const Factor s(scale(out.size(), c));
            for (std::size_t j = 0; j < nv; ++j) store(out.data() + 8 * j, reduce(times(f[j], s), kP));
            return;
        }
        run(out, Source(nullptr, 0, 0), InverseBottom{inverse_roots_, in.data()}, scale(out.size(), c));
    }

    // The inverse of forward_upper: out = c times the coefficients of a mod (x^n + 1) (canonical,
    // c < P) from in, the upper half of a's transform of length 2n (n = out.size() words). in may
    // be out; otherwise they must not overlap.
    void inverse_upper(std::span<const std::uint32_t> in, std::span<std::uint32_t> out, std::uint32_t c = 1) const {
        using namespace detail;
        check_length(2 * out.size());
        const std::size_t nv = out.size() / 8;
        auto* v = reinterpret_cast<Vec*>(out.data());
        const Factor s(scale(out.size(), c));
        if (out.size() < 64) {
            Vec f[4];
            for (std::size_t j = 0; j < nv; ++j) f[j] = load(in.data() + 8 * j);
            inverse_small(f, nv, 1, inverse_roots_);
            for (std::size_t j = 0; j < nv; ++j) v[j] = reduce(times(f[j], s), kP);
            return;
        }
        // The bottom reads leaves by their index in the transform of length 2n: in is its upper half.
        const Recursion recursion(roots_, inverse_roots_, InverseBottom{inverse_roots_, in.data() - out.size()});
        if (std::countr_zero(nv) % 2 == 0) {  // group 1: groups 4 .. 7 below its radix-4 butterfly
            const std::size_t h = nv / 4;
            for (std::size_t t = 0; t < 4; ++t) recursion.visit(out.data() + 8 * t * h, h, 4 + t);
            const Group w(inverse_roots_, 1);
            for (std::size_t j = 0; j < h; ++j) {
                Vec f[4] = {v[j], v[j + h], v[j + 2 * h], v[j + 3 * h]};
                inverse_h1(f, w);
                for (std::size_t t = 0; t < 4; ++t) v[j + t * h] = reduce(times(f[t], s), kP);
            }
            return;
        }
        // Groups 2 and 3 (moduli x^(n/2) -+ z, z^2 = -1), then u + w and (u - w) / z.
        const std::size_t h = nv / 2;
        recursion.visit(out.data(), h, 2);
        recursion.visit(out.data() + 8 * h, h, 3);
        const Factor sz(ntt::detail::multiply_mod(scale(out.size(), c), inverse_roots_[1]));
        for (std::size_t j = 0; j < h; ++j) {
            const Vec u = v[j], w = v[j + h];
            v[j] = reduce(times(add(u, w), s), kP), v[j + h] = reduce(times(diff(u, w), sz), kP);
        }
    }

    // Standard layout: out = a b leaf by leaf (canonical, times 2^-32), n = out.size() words.
    // out may be a or b.
    void leaf_products(const std::uint32_t* a, const std::uint32_t* b, std::span<std::uint32_t> out) const {
        using namespace detail;
        const std::size_t leaves = out.size() / 8;
        Window window[2];
        fill_window(window[0], load(a), leaf_weight(roots_, 0));
        for (std::size_t p = 0; p < leaves; ++p) {
            if (p + 1 < leaves) fill_window(window[(p + 1) & 1], load(a + 8 * p + 8), leaf_weight(roots_, p + 1));
            store(out.data() + 8 * p, reduce(leaf_product(window[p & 1], b + 8 * p), kP));
        }
    }

    // out (8 n words) = the lanes transform of the 8 polynomials whose standard transforms (n words
    // each, 8 <= n <= 2^(lg_max - 3)) are at in + l stride. Leaf p of a standard transform is the
    // polynomial mod (x^8 - w_p), whose roots are w_(8p) .. w_(8p+7); word 8 q + l of a lanes
    // transform is polynomial l at w_q. Per 8 vectors: an 8 x 8 transpose, the radix-2 step from
    // x^8 - w_p to x^4 - w_(2p), x^4 - w_(2p+1) (w_(2p) = r[p] = -w_(2p+1)), then the radix-4
    // groups 2p and 2p + 1 at h = 1, as the transforms' bottoms.
    void standard_to_lanes(const std::uint32_t* in, std::size_t stride, std::size_t n, std::uint32_t* out) const {
        using namespace detail;
        for (std::size_t p = 0; p < n / 8; ++p) {
            Vec f[8];
            for (std::size_t l = 0; l < 8; ++l) f[l] = load(in + l * stride + 8 * p);
            transpose8(f);
            const Factor z = entry(roots_, p);
            Vec lo[4], hi[4];
            for (std::size_t t = 0; t < 4; ++t) {
                const Vec zb = times(f[t + 4], z);
                lo[t] = add(f[t], zb), hi[t] = diff(f[t], zb);  // < 3P
            }
            forward_h1(lo, Group(roots_, 2 * p));  // < 4P
            forward_h1(hi, Group(roots_, 2 * p + 1));
            for (std::size_t t = 0; t < 4; ++t) store(out + 64 * p + 8 * t, canonical(lo[t])), store(out + 64 * p + 32 + 8 * t, canonical(hi[t]));
        }
    }

    // Standard layout: out = a b + c d leaf by leaf (canonical, times 2^-32), n = out.size()
    // words. out may be an operand.
    void leaf_product_sums(const std::uint32_t* a, const std::uint32_t* b, const std::uint32_t* c, const std::uint32_t* d,
                           std::span<std::uint32_t> out) const {
        using namespace detail;
        const std::size_t leaves = out.size() / 8;
        Window window[2][2];
        fill_window(window[0][0], load(a), leaf_weight(roots_, 0));
        fill_window(window[0][1], load(c), leaf_weight(roots_, 0));
        for (std::size_t p = 0; p < leaves; ++p) {
            if (p + 1 < leaves) {
                const Factor w = leaf_weight(roots_, p + 1);
                fill_window(window[(p + 1) & 1][0], load(a + 8 * p + 8), w);
                fill_window(window[(p + 1) & 1][1], load(c + 8 * p + 8), w);
            }
            const Vec ab = leaf_product(window[p & 1][0], b + 8 * p), cd = leaf_product(window[p & 1][1], d + 8 * p);  // < 2P each
            store(out.data() + 8 * p, canonical(add(ab, cd)));
        }
    }

    // Lanes: out = a b / 2^32 word by word (canonical). out may be a or b.
    static void pointwise_products(const std::uint32_t* a, const std::uint32_t* b, std::span<std::uint32_t> out) {
        using namespace detail;
        for (std::size_t i = 0; i < out.size(); i += 8) store(out.data() + i, reduce(montgomery(load(a + i), load(b + i)), kP));
    }

    // Lanes: out = (a b + c d) / 2^32 word by word (canonical), operands canonical: a b + c d +
    // (Montgomery term) < 2 P^2 + 2^32 P, so the quotient is below 1.47 P. out may be an operand.
    static void pointwise_product_sums(const std::uint32_t* a, const std::uint32_t* b, const std::uint32_t* c, const std::uint32_t* d,
                                       std::span<std::uint32_t> out) {
        using namespace detail;
        const Vec ni = broadcast(ntt::kernels::kNI), p = broadcast(kP);
        for (std::size_t i = 0; i < out.size(); i += 8) {
            const Vec x = load(a + i), y = load(b + i), z = load(c + i), w = load(d + i);
            Vec even = _mm256_add_epi64(_mm256_mul_epu32(x, y), _mm256_mul_epu32(z, w));
            Vec odd = _mm256_add_epi64(_mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32)),
                                       _mm256_mul_epu32(_mm256_srli_epi64(z, 32), _mm256_srli_epi64(w, 32)));
            even = _mm256_add_epi64(even, _mm256_mul_epu32(_mm256_mul_epu32(even, ni), p));
            odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_mul_epu32(odd, ni), p));
            store(out.data() + i, reduce(_mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xAA), kP));
        }
    }

private:
    // The inverse's scale for n words, times c.
    std::uint32_t scale(std::size_t n, std::uint32_t c) const { return ntt::detail::multiply_mod(leaf_scale_[std::countr_zero(n)], c); }

    void check_length(std::size_t n) const {
        if (!std::has_single_bit(n) || n < 8 || std::countr_zero(n) > lg_max_) std::abort();
    }

    detail::Source source(std::span<const std::uint32_t> in, std::size_t shift, std::size_t n) const {
        check_length(n);
        if (shift > n || in.size() > n - shift) std::abort();
        return detail::Source(in.data(), in.size(), shift);
    }

    // Transforms of 1, 2 or 4 vectors: block (block = 0) or its upper neighbour (block = 1).
    void small(const detail::Source& src, std::span<std::uint32_t> out, std::size_t block) const {
        using namespace detail;
        const std::size_t nv = out.size() / 8;
        Vec f[4];
        for (std::size_t j = 0; j < nv; ++j) f[j] = src(j);
        forward_small(f, nv, block, roots_);
        for (std::size_t j = 0; j < nv; ++j) store(out.data() + 8 * j, f[j]);
    }

    // Top level, subtrees, the inverse top level with the scale (as Transform's run).
    template <class Bottom>
    void run(std::span<std::uint32_t> a, const detail::Source& in, const Bottom& bottom, std::uint32_t scale) const {
        using namespace detail;
        const Recursion recursion(roots_, inverse_roots_, bottom);
        const std::size_t nv = a.size() / 8;
        auto* v = reinterpret_cast<Vec*>(a.data());
        if (std::countr_zero(nv) % 2 == 0) {
            const std::size_t h = nv / 4;
            if constexpr (Bottom::kForward) forward_top4(in, v, h, roots_);
            for (std::size_t t = 0; t < 4; ++t) recursion.visit(a.data() + 8 * t * h, h, t);
            if constexpr (Bottom::kInverse) inverse_top4(v, h, Half::kBoth, inverse_roots_, Factor(scale));
        } else {
            const std::size_t h = nv / 2;
            if constexpr (Bottom::kForward) forward_top2(in, v, h);
            recursion.visit(a.data(), h, 0);
            recursion.visit(a.data() + 8 * h, h, 1);
            if constexpr (Bottom::kInverse) inverse_top2(v, h, Half::kBoth, scale);
        }
    }

    int lg_max_;
    std::uint32_t *roots_, *inverse_roots_;
    std::uint32_t leaf_scale_[Transform::kMaxLog + 1] = {};  // (2^k / 8)^-1: the inverse's scale for 2^k words
};

// Lanes: 8 polynomials per node, degrees and leading coefficients as vectors (one per lane).
struct LaneLayout {
    static constexpr std::size_t kWords = 8;  // words per coefficient
    static constexpr std::uint32_t kBase = 32;  // nodes up to this degree by schoolbook
    using Value = detail::Vec;
    struct Node {
        Value degree, lead;
    };

    static void multiply(const std::uint32_t* a, std::size_t m, const std::uint32_t* b, std::size_t k, std::uint32_t* c) {
        detail::multiply_lanes_any(a, m, b, k, c);
    }

    static std::size_t length(std::uint32_t degree) { return std::bit_ceil(std::max<std::uint32_t>(degree, 1)); }

    static void product(const TreeTransform&, const std::uint32_t* a, const std::uint32_t* b, std::span<std::uint32_t> out) {
        TreeTransform::pointwise_products(a, b, out);
    }

    // The leading coefficients: lane l of c[degree_l].
    static Value lead(const std::uint32_t* c, Value degree) {
        const Value index = _mm256_add_epi32(_mm256_slli_epi32(degree, 3), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7));
        return _mm256_i32gather_epi32(reinterpret_cast<const int*>(c), index, 4);
    }

    static Value sum(Value x, Value y) { return _mm256_add_epi32(x, y); }
    static Value lead_product(Value x, Value y) { return detail::reduce(detail::montgomery(x, y), detail::kP); }

    // The leading coefficient where the degree is length, else 0.
    static Value top(Value degree, Value lead, std::size_t length) {
        return _mm256_and_si256(_mm256_cmpeq_epi32(degree, detail::broadcast(std::uint32_t(length))), lead);
    }

    static void subtract(std::uint32_t* c, Value x) { detail::store(c, detail::subtract_mod(detail::load(c), x)); }
    static void add(std::uint32_t* c, Value x) { detail::store(c, detail::add_mod(detail::load(c), x)); }
    static void put(std::uint32_t* c, Value x) { detail::store(c, x); }
};

// Standard: one polynomial per node.
struct StandardLayout {
    static constexpr std::size_t kWords = 1;
    static constexpr std::uint32_t kBase = 0;
    using Value = std::uint32_t;
    struct Node {
        Value degree, lead;
    };

    static void multiply(const std::uint32_t*, std::size_t, const std::uint32_t*, std::size_t, std::uint32_t*) {}

    static std::size_t length(std::uint32_t degree) { return std::max<std::size_t>(8, std::bit_ceil(degree)); }

    static void product(const TreeTransform& t, const std::uint32_t* a, const std::uint32_t* b, std::span<std::uint32_t> out) {
        t.leaf_products(a, b, out);
    }

    static Value lead(const std::uint32_t* c, Value degree) { return c[degree]; }

    static Value sum(Value x, Value y) { return x + y; }
    static Value lead_product(Value x, Value y) { return detail::montgomery_scalar(x, y); }
    static Value top(Value degree, Value lead, std::size_t length) { return degree == length ? lead : 0; }
    static void subtract(std::uint32_t* c, Value x) { *c = *c >= x ? *c - x : *c + detail::kP - x; }  // c, x < P
    static void add(std::uint32_t* c, Value x) { *c = *c + x >= detail::kP ? *c + x - detail::kP : *c + x; }
    static void put(std::uint32_t* c, Value x) { *c = x; }
};

// Does nothing with the nodes' transforms.
struct DropTransforms {
    void operator()(std::size_t, std::size_t, std::span<const std::uint32_t>) const {}
};

// The product tree over the leaves of a Leaves source:
//   std::size_t count() const;                 // leaves, >= 1
//   std::uint32_t degree(std::size_t k) const;  // degree of leaf k, >= 1 (lanes: the largest)
//   Layout::Node load(std::size_t k, std::uint32_t* c) const;
//       // writes the degree(k) + 1 coefficients of leaf k at c (kWords words each, Montgomery
//       // form, zero past a lane's degree) and returns its degrees and leading coefficients.
// Keep(lo, hi, transform) sees each node but the root once its transform (at its parent's
// length, Layout::kWords * length words) is final: transforms for later reuse. A Keep with
//   std::uint32_t* place(std::size_t lo, std::size_t mid, std::size_t hi, std::size_t words);
// instead gives the room where the children of node [lo, hi), split at mid, are built: the left
// one's transform (words words) at the result, the right one's Arena::footprint(words) words
// later. Its operator() is not called. A Keep with
//   std::uint32_t* place_right(std::size_t lo, std::size_t mid, std::size_t hi, std::size_t words);
// keeps the right children only: the room for the right child of node [lo, hi); the left one is
// built in the scratch (or in the unused upper part of its parent's room), as without a Keep. Its
// operator() is not called either. A Keep with root(transform) also sees the root's product
// transform (length words), which stays in the scratch.
template <class Layout, class Leaves, class Keep = DropTransforms>
class ProductTree {
public:
    using Value = typename Layout::Value;
    using Node = typename Layout::Node;
    static constexpr bool kPlaces = requires(Keep k, std::size_t i) { k.place(i, i, i, i); };
    static constexpr bool kPlacesRight = requires(Keep k, std::size_t i) { k.place_right(i, i, i, i); };
    static constexpr bool kSeesNodes = !kPlaces && !kPlacesRight;
    struct Root {
        std::span<std::uint32_t> coefficients;  // Layout::kWords * (length + 1) words, Montgomery form
        Node node;
        std::size_t length;  // coefficients past a lane's degree are zero
    };

    // Scratch words for count leaves whose degrees sum to total (lanes: the largest lane's sum).
    static std::size_t scratch_words(std::size_t count, std::size_t total) {
        return Arena::footprint(count + 1) + 8 * Arena::footprint(Layout::kWords * (Layout::length(std::uint32_t(total)) + 1)) + 4096;
    }

    ProductTree(const TreeTransform& t, const Leaves& leaves, std::span<std::uint32_t> scratch, Keep keep = {})
        : t_(t), leaves_(leaves), keep_(keep), stack_(scratch), count_(leaves.count()), prefix_(stack_.take(count_ + 1)) {
        prefix_[0] = 0;
        for (std::size_t k = 0; k < count_; ++k) prefix_[k + 1] = prefix_[k] + leaves.degree(k);
    }

    // The product of all leaves. Its coefficients live in the scratch.
    Root root() {
        const std::size_t count = count_, length = Layout::length(degree(0, count));
        constexpr std::size_t w = Layout::kWords;
        std::uint32_t* const c = stack_.take(w * (length + 1));
        if (count == 1 || degree(0, count) <= Layout::kBase) {
            std::fill_n(c, w * (length + 1), 0);
            return {{c, w * (length + 1)}, coefficients(0, count, c), length};
        }
        std::uint32_t* const a = stack_.take(w * length);
        const std::size_t mid = split(0, count);
        std::uint32_t *left_out = a, *right_out = c;
        if constexpr (kPlaces) left_out = keep_.place(0, mid, count, w * length), right_out = left_out + Arena::footprint(w * length);
        if constexpr (kPlacesRight) right_out = keep_.place_right(0, mid, count, w * length);
        const Node left = build(0, mid, left_out, length), right = build(mid, count, right_out, length);
        Layout::product(t_, left_out, right_out, {a, w * length});
        if constexpr (requires { keep_.root(std::span<const std::uint32_t>{}); }) keep_.root(std::span<const std::uint32_t>(a, w * length));
        t_.inverse({a, w * length}, {c, w * length});
        const Node node{Layout::sum(left.degree, right.degree), Layout::lead_product(left.lead, right.lead)};
        const Value top = Layout::top(node.degree, node.lead, length);
        Layout::subtract(c, top);
        Layout::put(c + w * length, top);
        return {{c, w * (length + 1)}, node, length};
    }

    // The leaf where node [lo, hi) splits.
    std::size_t split(std::size_t lo, std::size_t hi) const {
        const std::uint32_t target = prefix_[lo] + (prefix_[hi] - prefix_[lo]) / 2;
        std::size_t mid = std::size_t(std::lower_bound(prefix_ + lo + 1, prefix_ + hi - 1, target) - prefix_);  // in [lo + 1, hi - 1]
        if (mid > lo + 1 && prefix_[mid] >= target && target - prefix_[mid - 1] < prefix_[mid] - target) --mid;
        return mid;
    }

    std::uint32_t degree(std::size_t lo, std::size_t hi) const { return prefix_[hi] - prefix_[lo]; }

private:
    // The degree(lo, hi) + 1 coefficients of node [lo, hi) at c: a leaf, or a node of degree <=
    // Layout::kBase, multiplied out in consecutive pairs, level by level (any order gives the product).
    Node coefficients(std::size_t lo, std::size_t hi, std::uint32_t* c) const {
        if (hi - lo == 1) return leaves_.load(lo, c);
        constexpr std::size_t w = Layout::kWords, kMax = std::max<std::size_t>(Layout::kBase, 1);  // leaves have degree >= 1
        struct Part {
            std::uint32_t* c;
            std::size_t degree;
        };
        Part part[kMax];
        alignas(32) std::uint32_t memory[2][w * 2 * kMax];  // a level's coefficients: degree + parts <= 2 kBase
        std::size_t count = hi - lo;
        std::uint32_t* to = memory[0];
        Value degree{};
        for (std::size_t k = 0; k < count; ++k) {
            const Value d = leaves_.load(lo + k, to).degree;
            degree = k ? Layout::sum(degree, d) : d;
            part[k] = {to, leaves_.degree(lo + k)};
            to += w * (part[k].degree + 1);
        }
        for (std::size_t level = 1; count > 1; ++level) {
            to = count == 2 ? c : memory[level & 1];
            std::size_t next = 0;
            for (std::size_t k = 0; k + 1 < count; k += 2) {
                const Part &a = part[k], &b = part[k + 1];
                Layout::multiply(a.c, a.degree, b.c, b.degree, to);
                part[next++] = {to, a.degree + b.degree};
                to += w * (a.degree + b.degree + 1);
            }
            if (count % 2) {  // the odd one moves up as it is
                const Part& a = part[count - 1];
                std::copy_n(a.c, w * (a.degree + 1), to);
                part[next++] = {to, a.degree};
            }
            count = next;
        }
        return {degree, Layout::lead(c, degree)};
    }

    // out = the transform of node [lo, hi) of out_length coefficients (>= its length).
    Node build(std::size_t lo, std::size_t hi, std::uint32_t* out, std::size_t out_length) {
        constexpr std::size_t w = Layout::kWords;
        if (hi - lo == 1 || degree(lo, hi) <= Layout::kBase) {  // out_length > degree: not the root
            const Node node = coefficients(lo, hi, out);
            t_.forward({out, w * (degree(lo, hi) + 1)}, 0, {out, w * out_length});
            if constexpr (kSeesNodes) keep_(lo, hi, std::span<const std::uint32_t>(out, w * out_length));
            return node;
        }
        const std::size_t length = Layout::length(degree(lo, hi)), words = w * length, mark = stack_.mark();
        std::uint32_t *a, *b, *c;  // the children's transforms; c: p's coefficients
        std::size_t mid;
        if constexpr (kPlaces) {
            mid = split(lo, hi);
            a = keep_.place(lo, mid, hi, words), b = a + Arena::footprint(words), c = stack_.take(words + w);
        } else if constexpr (kPlacesRight) {
            a = out_length >= 2 * length ? out + words : stack_.take(words);
            mid = split(lo, hi);
            b = keep_.place_right(lo, mid, hi, words), c = stack_.take(words + w);
        } else {
            a = out_length >= 2 * length ? out + words : stack_.take(words);
            b = c = stack_.take(words + w);
            mid = split(lo, hi);
        }
        const Node left = build(lo, mid, a, length), right = build(mid, hi, b, length);
        const Node node{Layout::sum(left.degree, right.degree), Layout::lead_product(left.lead, right.lead)};
        Layout::product(t_, a, b, {out, words});  // separate passes: 1 cycle per vector faster than fused
        if (out_length > length) {
            // c = p mod (x^L - 1) = p + top (1 - x^L), top = p[L] or 0; first p mod (x^L + 1).
            t_.inverse({out, words}, {c, words});
            const Value top = Layout::top(node.degree, node.lead, length);
            Layout::subtract(c, top);
            Layout::subtract(c, top);
            t_.forward_upper({c, words}, 0, {out + words, words});
            Layout::add(c, top);
            Layout::put(c + words, top);
            for (std::size_t m = 2 * length; m < out_length; m *= 2) t_.forward_upper({c, words + w}, 0, {out + w * m, w * m});
        }
        stack_.release(mark);
        if constexpr (kSeesNodes) keep_(lo, hi, std::span<const std::uint32_t>(out, w * out_length));
        return node;
    }

    const TreeTransform& t_;
    const Leaves& leaves_;
    Keep keep_;
    detail::Stack stack_;
    std::size_t count_;
    std::uint32_t* prefix_;  // prefix_[k] = degree(0) + ... + degree(k - 1)
};

// Lane l of the vectors c[0 .. size[l]) into out[l][0 .. size[l]) for each lane, size[l] <= count
// (c holds count vectors). out[l] has room for size[l] rounded up to a multiple of 8.
inline void lane_columns(const std::uint32_t* c, std::size_t count, const std::uint32_t (&size)[8],
                         std::uint32_t* const (&out)[8]) {
    using namespace detail;
    const std::size_t longest = *std::max_element(size, size + 8);
    for (std::size_t j = 0; j < longest; j += 8) {
        Vec r[8];
        for (std::size_t i = 0; i < 8; ++i) r[i] = j + i < count ? load(c + 8 * (j + i)) : _mm256_setzero_si256();
        transpose8(r);  // r[l] = lane l of the vectors j .. j + 7
        for (int l = 0; l < 8; ++l)
            if (j < size[l]) store_unaligned(out[l] + j, r[l]);
    }
}

}  // namespace poly

namespace poly {

namespace detail {

// Lanes: the words (canonical) of sums of terms products < P^2 / 2^32, the even lanes' in even,
// the odd lanes' in odd (64 bits each). Up to 12 terms: one Montgomery step (< 3.8P). Up to 17:
// first 2^32 h + l -> h (2^32 mod P) + l (< 2^62), then the step (< 2P + 1). As multiply_lanes.
[[gnu::always_inline]] inline Vec montgomery_sums(Vec even, Vec odd, std::size_t terms) {
    const Vec ni = broadcast(ntt::kernels::kNI), p = broadcast(kP), r = broadcast(kR);
    const auto fold = [r](Vec s) { return _mm256_add_epi64(_mm256_mul_epu32(_mm256_srli_epi64(s, 32), r), _mm256_blend_epi32(s, _mm256_setzero_si256(), 0xAA)); };
    if (terms > 12) even = fold(even), odd = fold(odd);
    even = _mm256_add_epi64(even, _mm256_mul_epu32(_mm256_mul_epu32(even, ni), p));
    odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_mul_epu32(odd, ni), p));
    return canonical(_mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xAA));
}

// Lanes: out[t] = sum_(j <= K) w[K + t - j] q[j] / 2^32 for t < C, the middle product of w (K + C
// vectors, canonical) and q (K + 1 vectors, canonical, Montgomery form), K <= 16; out canonical.
// Blocks of B outputs, their sums in registers; the odd lanes of w and q shifted once.
template <std::size_t K, std::size_t C, std::size_t B>
[[gnu::always_inline]] inline void middle_lanes(const std::uint32_t* w, const std::uint32_t* q, std::uint32_t* out) {
    static_assert(K <= 16);
    Vec wo[K + C], qo[K + 1];  // odd lanes moved to the even ones
#pragma GCC unroll 32
    for (std::size_t i = 0; i < K + C; ++i) wo[i] = _mm256_srli_epi64(load(w + 8 * i), 32);
#pragma GCC unroll 17
    for (std::size_t j = 0; j <= K; ++j) qo[j] = _mm256_srli_epi64(load(q + 8 * j), 32);
    for (std::size_t t0 = 0; t0 < C; t0 += B) {
        Vec even[B], odd[B];
#pragma GCC unroll 8
        for (std::size_t s = 0; s < B; ++s) even[s] = odd[s] = _mm256_setzero_si256();
#pragma GCC unroll 17
        for (std::size_t j = 0; j <= K; ++j) {
            const Vec y = load(q + 8 * j);
#pragma GCC unroll 8
            for (std::size_t s = 0; s < B && t0 + s < C; ++s) {
                even[s] = _mm256_add_epi64(even[s], _mm256_mul_epu32(load(w + 8 * (K + t0 + s - j)), y));
                odd[s] = _mm256_add_epi64(odd[s], _mm256_mul_epu32(wo[K + t0 + s - j], qo[j]));
            }
        }
#pragma GCC unroll 8
        for (std::size_t s = 0; s < B && t0 + s < C; ++s) store(out + 8 * (t0 + s), montgomery_sums(even[s], odd[s], K + 1));
    }
}

// The same for any k <= 16 and count, by loops. Not inlined: GCC's unrolled code for k = count = 16
// took 2.7 times as long (lib/poly/notes.md).
[[gnu::noinline]] inline void middle_lanes(const std::uint32_t* w, std::size_t k, const std::uint32_t* q, std::size_t count,
                                           std::uint32_t* out) {
    for (std::size_t t = 0; t < count; ++t) {
        Vec even = _mm256_setzero_si256(), odd = _mm256_setzero_si256();
        for (std::size_t j = 0; j <= k; ++j) {
            const Vec x = load(w + 8 * (k + t - j)), y = load(q + 8 * j);
            even = _mm256_add_epi64(even, _mm256_mul_epu32(x, y));
            odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32)));
        }
        store(out + 8 * t, montgomery_sums(even, odd, k + 1));
    }
}

// Lanes: slot k holds the factors 1 - a x of points[8k .. 8k + 8) (canonical), Montgomery form.
struct PointSlots {
    const std::uint32_t* points;
    std::size_t slots;

    std::size_t count() const { return slots; }
    std::uint32_t degree(std::size_t) const { return 1; }

    LaneLayout::Node load(std::size_t k, std::uint32_t* c) const {
        const Vec lead = to_montgomery(_mm256_sub_epi32(broadcast(kP), detail::load(points + 8 * k)));  // P - a in (0, P]
        store(c, broadcast(kR));
        store(c + 8, lead);
        return {broadcast(1), lead};
    }
};

// The 8 lane products as the top tree's leaves: lane l at c + l stride, degree + 1 coefficients.
struct LaneProducts {
    const std::uint32_t* c;
    std::size_t stride;
    std::uint32_t lane_degree;

    std::size_t count() const { return 8; }
    std::uint32_t degree(std::size_t) const { return lane_degree; }

    StandardLayout::Node load(std::size_t k, std::uint32_t* out) const {
        std::copy_n(c + k * stride, lane_degree + 1, out);
        return {lane_degree, out[lane_degree]};
    }
};

// A product tree's node transforms (its Keep): the tree builds each node's children in the room
// place() gives, one pair after another; pair(mid) finds those of the node split at mid. Also
// the root's product transform (in the tree's scratch).
class TransformStore {
public:
    struct Keeper {
        TransformStore* store;
        std::uint32_t* place(std::size_t, std::size_t mid, std::size_t, std::size_t words) const { return store->place(mid, words); }
        void root(std::span<const std::uint32_t> transform) const { store->root_ = transform; }
    };

    void reset(std::span<std::uint32_t> words, std::span<std::uint32_t> index) { words_ = words, used_ = 0, pair_ = index.data(); }

    std::uint32_t* place(std::size_t mid, std::size_t words) {
        const std::size_t need = 2 * Arena::footprint(words);
        if (used_ + need > words_.size()) std::abort();
        pair_[mid] = std::uint32_t(used_);
        used_ += need;
        return words_.data() + pair_[mid];
    }

    // The left child's transform; the right child's follows Arena::footprint(words) words later.
    const std::uint32_t* pair(std::size_t mid) const { return words_.data() + pair_[mid]; }

    std::span<const std::uint32_t> root() const { return root_; }

private:
    std::span<const std::uint32_t> root_;
    std::span<std::uint32_t> words_;
    std::size_t used_ = 0;
    std::uint32_t* pair_ = nullptr;  // by split point: count words
};

// Words of the transforms a tree keeps at node [lo, hi) and below: the same recursion as
// ProductTree::build.
template <class Layout, class Tree>
std::size_t kept_words(const Tree& tree, std::size_t lo, std::size_t hi) {
    if (hi - lo == 1 || tree.degree(lo, hi) <= Layout::kBase) return 0;
    const std::size_t mid = tree.split(lo, hi), words = Layout::kWords * Layout::length(tree.degree(lo, hi));
    return 2 * Arena::footprint(words) + kept_words<Layout>(tree, lo, mid) + kept_words<Layout>(tree, mid, hi);
}

// Lanes, one level of a perfect tree of nodes of degree d = D: the products of nodes pairs (2i,
// 2i + 1) of children (d + 1 vectors each) into out (2d + 1 vectors each).
template <std::size_t D>
void product_level(const std::uint32_t* children, std::uint32_t* out, std::size_t nodes) {
    for (std::size_t i = 0; i < nodes; ++i)
        multiply_lanes(children + 8 * (D + 1) * (2 * i), D, children + 8 * (D + 1) * (2 * i + 1), D, out + 8 * (2 * D + 1) * i);
}

// Output block sizes of middle_lanes<D, D, B> by D, fastest on lc-amd (lib/poly/notes.md); 0: the
// loops of the runtime middle_lanes.
constexpr std::size_t middle_block(std::size_t d) { return d >= 16 ? 0 : d == 8 ? 3 : d == 4 ? 4 : 2; }

// The windows of the nodes of degree D (D vectors each) from their parents' (2D vectors each):
// node i's from parent i / 2 and the product of its sibling i ^ 1 (D + 1 vectors each).
template <std::size_t D>
void middle_level(const std::uint32_t* parents, const std::uint32_t* products, std::uint32_t* out, std::size_t nodes) {
    for (std::size_t i = 0; i < nodes; ++i) {
        const std::uint32_t *w = parents + 16 * D * (i / 2), *q = products + 8 * (D + 1) * (i ^ 1);
        if constexpr (middle_block(D) == 0) middle_lanes(w, D, q, D, out + 8 * D * i);
        else middle_lanes<D, D, middle_block(D)>(w, q, out + 8 * D * i);
    }
}

// f.template operator()<D>() for d = D in 1, 2, 4, 8, 16.
template <class F>
void with_degree(std::size_t d, F&& f) {
    switch (d) {
        case 1: return f.template operator()<1>();
        case 2: return f.template operator()<2>();
        case 4: return f.template operator()<4>();
        case 8: return f.template operator()<8>();
        case 16: return f.template operator()<16>();
        default: std::abort();
    }
}

// The descent below a lane node of degree <= LaneLayout::kBase: slots [lo, hi) of degree 1 with
// the node's window w (hi - lo vectors). The products of every node but the top one come first
// (schoolbook, multiply_lanes), then the middle products down to single slots, whose windows are
// the values: values[8k, 8k + 8) for slot k. A power of two of slots runs level by level; other
// counts split nodes at the middle, recursively.
class BaseDescent {
public:
    BaseDescent(const PointSlots& slots, std::uint32_t* values) : slots_(slots), values_(values) {}

    void run(std::size_t lo, std::size_t hi, const std::uint32_t* w) {
        const std::size_t count = hi - lo;
        if (count == 1) return store(values_ + 8 * lo, load(w));
        if (std::has_single_bit(count)) return run_levels(lo, count, w);
        free_ = memory_;
        build(1, lo, hi);
        descend(1, lo, hi, w);
    }

private:
    // count = 2^k slots: products of degree 1 (the slots), 2, .. count / 2, level by level; then
    // windows of degree count / 2, .. 1 (into values), alternating between two buffers.
    void run_levels(std::size_t lo, std::size_t count, const std::uint32_t* w) {
        const std::uint32_t* products[6];
        std::uint32_t* at = memory_;
        for (std::size_t k = 0; k < count; ++k) slots_.load(lo + k, at + 16 * k);
        products[0] = at;
        at += 16 * count;
        for (std::size_t d = 1, j = 1; 2 * d < count; d *= 2, ++j) {
            with_degree(d, [&]<std::size_t D>() {
                if constexpr (D <= LaneLayout::kBase / 4) product_level<D>(products[j - 1], at, count / (2 * D));  // 2D < count <= kBase
            });
            products[j] = at;
            at += 8 * (2 * d + 1) * (count / (2 * d));
        }
        std::uint32_t* const windows[2] = {at, at + 8 * count};
        const std::uint32_t* parents = w;
        for (std::size_t d = count / 2, j = std::countr_zero(count) - 1;; d /= 2, --j) {
            std::uint32_t* const out = d == 1 ? values_ + 8 * lo : windows[j & 1];
            with_degree(d, [&]<std::size_t D>() { middle_level<D>(parents, products[j], out, count / D); });
            if (d == 1) return;
            parents = out;
        }
    }

    // The product of node v = [lo, hi) and of its descendants (heap order: children 2v, 2v + 1);
    // the top node's own product is not needed.
    const std::uint32_t* build(std::size_t v, std::size_t lo, std::size_t hi) {
        std::uint32_t* const c = free_;
        if (hi - lo == 1) {
            slots_.load(lo, c);
            free_ += 16;
            return c;
        }
        const std::size_t mid = lo + (hi - lo) / 2;
        product_[2 * v] = build(2 * v, lo, mid);
        product_[2 * v + 1] = build(2 * v + 1, mid, hi);
        if (v == 1) return nullptr;
        std::uint32_t* const out = free_;
        multiply_lanes_any(product_[2 * v], mid - lo, product_[2 * v + 1], hi - mid, out);
        free_ += 8 * (hi - lo + 1);
        return out;
    }

    void descend(std::size_t v, std::size_t lo, std::size_t hi, const std::uint32_t* w) {
        if (hi - lo == 1) return store(values_ + 8 * lo, load(w));
        const std::size_t mid = lo + (hi - lo) / 2;
        std::uint32_t* const left = free_;
        std::uint32_t* const right = left + 8 * (mid - lo);
        free_ = right + 8 * (hi - mid);
        middle_lanes(w, hi - mid, product_[2 * v + 1], mid - lo, left);
        middle_lanes(w, mid - lo, product_[2 * v], hi - mid, right);
        descend(2 * v, lo, mid, left);
        descend(2 * v + 1, mid, hi, right);
        free_ = left;
    }

    // Products: at most 2 vectors per slot and deg + 1 per node below the top (<= 222 vectors for 32
    // slots); windows: at most 2 * 32 vectors.
    alignas(32) std::uint32_t memory_[8 * 320];
    const std::uint32_t* product_[64];
    std::uint32_t* free_ = memory_;
    const PointSlots& slots_;
    std::uint32_t* values_;
};

}  // namespace detail

// The product tree of Q = prod (1 - a_i x) over points a_i, padded with zeros to a multiple of 8,
// with every node's transform kept for descend() and for derived trees (interpolation.hpp).
class PointTree {
public:
    // Arena words a PointTree for m >= 1 points takes, with its tables.
    static std::size_t words(std::size_t m) {
        const std::size_t m8 = (m + 7) / 8 * 8, count = m8 / 8, levels = std::bit_width(count) + 1;
        const std::size_t top_length = StandardLayout::length(std::uint32_t(m8));
        const std::size_t kept_lanes = levels * (32 * count + 64 * (count / 32 + 1));  // 2 nodes of 8 L < 16 s words per inner node
        const std::size_t kept_top = 14 * Arena::footprint(top_length);  // 2 + 4 + 8 nodes, lengths <= the root's
        return TreeTransform::words(log_length(m8)) + Arena::footprint(m8) + Arena::footprint(LaneTree::scratch_words(count, count)) +
               Arena::footprint(kept_lanes) + Arena::footprint(count) +
               Arena::footprint(8 * ((count + 8) / 8 * 8)) + Arena::footprint(TopTree::scratch_words(8, m8)) +
               Arena::footprint(kept_top) + Arena::footprint(8);
    }

    // Scratch words descend() takes for m points.
    static std::size_t descend_words(std::size_t m) {
        const std::size_t m8 = (m + 7) / 8 * 8;
        const std::size_t lane_length = LaneLayout::length(std::uint32_t(m8 / 8)), top_length = StandardLayout::length(std::uint32_t(m8));
        return 2 * Arena::footprint(8 * std::max<std::size_t>(8, lane_length)) + 5 * Arena::footprint(top_length) +
               4 * Arena::footprint(8 * lane_length) + 4096;
    }

    PointTree(Arena& arena, std::span<const std::uint32_t> points)
        : m8_((points.size() + 7) / 8 * 8), count_(m8_ / 8), t_(arena, log_length(m8_)) {
        using namespace detail;
        std::uint32_t* const padded = arena.take(m8_).data();
        std::copy(points.begin(), points.end(), padded);  // the rest stays zero
        slots_ = {padded, count_};

        lanes_.emplace(t_, slots_, arena.take(LaneTree::scratch_words(count_, count_)), TransformStore::Keeper{&lane_store_});
        lane_store_.reset(arena.take(kept_words<LaneLayout>(*lanes_, 0, count_)), arena.take(count_));
        const LaneTree::Root lane_root = lanes_->root();

        const std::size_t stride = (count_ + 8) / 8 * 8;  // count + 1 coefficients, rounded up
        std::uint32_t* const columns = arena.take(8 * stride).data();
        const std::uint32_t size = std::uint32_t(count_ + 1);
        const std::uint32_t sizes[8] = {size, size, size, size, size, size, size, size};
        std::uint32_t* const out[8] = {columns, columns + stride, columns + 2 * stride, columns + 3 * stride,
                                       columns + 4 * stride, columns + 5 * stride, columns + 6 * stride, columns + 7 * stride};
        lane_columns(lane_root.coefficients.data(), lane_root.length + 1, sizes, out);
        lane_products_ = {columns, stride, std::uint32_t(count_)};

        top_.emplace(t_, lane_products_, arena.take(TopTree::scratch_words(8, m8_)), TransformStore::Keeper{&top_store_});
        top_store_.reset(arena.take(kept_words<StandardLayout>(*top_, 0, 8)), arena.take(8));
        product_ = top_->root().coefficients.first(m8_ + 1);
    }

    PointTree(const PointTree&) = delete;
    PointTree& operator=(const PointTree&) = delete;

    // Points with padding: a multiple of 8.
    std::size_t size() const { return m8_; }

    // Q = prod (1 - a_i x) over size() points: size() + 1 coefficients in Montgomery form.
    std::span<const std::uint32_t> product() const { return product_; }

    // The transform of Q mod (x^L - 1), L = StandardLayout::length(size()), Montgomery form.
    std::span<const std::uint32_t> product_transform() const { return top_store_.root(); }

    // values[i] = c [x^(m8 - 1)] w(x) prod_(j != i) (1 - a_j x) for i < m8 = size(), w (canonical) of
    // m8 coefficients: the window of the root. values (m8 words) canonical. scratch:
    // descend_words(m) words from an Arena.
    void descend(std::span<const std::uint32_t> w, std::span<std::uint32_t> values, std::uint32_t c, std::span<std::uint32_t> scratch) {
        using namespace detail;
        Stack stack(scratch);
        const std::size_t lane_length = LaneLayout::length(std::uint32_t(count_));
        const LaneState root = lane_state(w, c, stack);
        BaseDescent base(slots_, values.data());
        if (count_ <= LaneLayout::kBase) return base.run(0, count_, root.state + 8 * (lane_length - count_));
        descend_lanes(0, count_, root.state, root.u, stack, base);
    }

protected:
    using LaneTree = ProductTree<LaneLayout, detail::PointSlots, detail::TransformStore::Keeper>;
    using TopTree = ProductTree<StandardLayout, detail::LaneProducts, detail::TransformStore::Keeper>;

    // Largest transform: the top tree's root, or 8 lanes of the lane tree's root.
    static int log_length(std::size_t m8) {
        const std::size_t lanes = 8 * LaneLayout::length(std::uint32_t(m8 / 8)), top = StandardLayout::length(std::uint32_t(m8));
        return std::countr_zero(std::max(lanes, top));
    }

    // The descent's state at node v of length L: f_v times the transform of W'_v = x^(L - s_v) W_v
    // + (terms below x^(L - s_v)), the window right-aligned; f_v = 2^(halvings above v), and
    // u = 1 / f_v is passed down. A child x with sibling y: p = state times y's stored transform is
    // f_v times that of X = W'_v Q_y mod (x^L - 1), whose top s_x coefficients are W_x (the terms
    // below stay below: s_x + s_y <= L).

    // In place: p's first half becomes 2 f_v times the transform of X[L/2, L) of length L/2:
    // P_lo - T(X mod (x^(L/2) + 1)), the second term the forward of inverse_upper(P_hi, -1).
    void halve(std::uint32_t* p, std::size_t words) const {
        using namespace detail;
        const std::size_t h = words / 2;
        t_.inverse_upper({p + h, h}, {p + h, h}, kP - 1);
        t_.forward({p + h, h}, 0, {p + h, h});
        for (std::size_t i = 0; i < h; i += 8) store(p + i, add_mod(load(p + i), load(p + h + i)));
    }

    // In place: p becomes the coefficients of X, for u = 1 / f_v: with A = inverse(P_lo, u / 2)
    // = (X_lo + X_hi) / 2 and B = inverse_upper(P_hi, -u / 2) = -(X_lo - X_hi) / 2, X_lo = A - B
    // and X_hi = A + B. A single vector (n = 8, standard layout) is its own transform.
    void coefficients(std::uint32_t* p, std::size_t words, std::uint32_t u) const {
        using namespace detail;
        if (words == 8) return t_.inverse({p, 8}, {p, 8}, u);
        const std::size_t h = words / 2;
        const std::uint32_t c = half(u);  // nonzero
        t_.inverse({p, h}, {p, h}, c);
        t_.inverse_upper({p + h, h}, {p + h, h}, kP - c);
        for (std::size_t i = 0; i < h; i += 8) {
            const Vec a = load(p + i), b = load(p + h + i);
            store(p + i, subtract_mod(a, b)), store(p + h + i, add_mod(a, b));
        }
    }

    // The lane tree's root from the root's window w (m8 coefficients) times c, by the descent
    // through the top tree, in 8 max(8, lane_length) words from the stack (the rest of the
    // descent's scratch is released). Above kBase slots: its state (a lanes transform: the top
    // leaves' windows halved, then converted) and u. Else the windows' coefficients, lane l's
    // right-aligned in lane_length, word 8 i + l (lanes layout), and u = 1.
    struct LaneState {
        std::uint32_t* state;
        std::uint32_t u;
    };

    LaneState lane_state(std::span<const std::uint32_t> w, std::uint32_t c, detail::Stack& stack) {
        using namespace detail;
        const std::size_t lane_length = LaneLayout::length(std::uint32_t(count_)), stride = std::max<std::size_t>(8, lane_length);
        const bool transform = count_ > LaneLayout::kBase;  // then the leaves' parents have length 2 lane_length
        std::uint32_t* const lanes = stack.take(8 * stride);
        const std::size_t mark = stack.mark();
        std::uint32_t* const columns = stack.take(8 * stride);  // the leaves' windows or transforms, leaf l at l stride
        if (!transform) std::fill_n(columns, 8 * stride, 0);
        const std::size_t length = StandardLayout::length(std::uint32_t(m8_));
        std::uint32_t* const root = stack.take(length);
        t_.forward(w, length - m8_, {root, length});
        std::uint32_t u = 1;
        descend_top(0, 8, root, c, stack, columns, lane_length, stride, transform ? &u : nullptr);  // c as the inverse of a factor
        if (transform) {
            t_.standard_to_lanes(columns, stride, lane_length, lanes);
        } else {
            for (std::size_t j = 0; j < stride; j += 8) {
                Vec r[8];
                for (std::size_t l = 0; l < 8; ++l) r[l] = load(columns + l * stride + j);
                transpose8(r);
                for (std::size_t i = 0; i < 8; ++i) store(lanes + 8 * (j + i), r[i]);
            }
        }
        stack.release(mark);
        return {lanes, u};
    }

    // Node [lo, hi) of the top tree with state s and u = 1 / f_v; the leaves' windows,
    // right-aligned in lane_length coefficients, into columns; or with leaf_u, the transforms of
    // length lane_length of the leaves' halved states, their u into leaf_u (the same for all).
    void descend_top(std::size_t lo, std::size_t hi, const std::uint32_t* s, std::uint32_t u, detail::Stack& stack,
                     std::uint32_t* columns, std::size_t lane_length, std::size_t stride, std::uint32_t* leaf_u) {
        const TopTree& tree = *top_;
        const std::size_t length = StandardLayout::length(tree.degree(lo, hi)), mid = tree.split(lo, hi);
        const std::size_t sides[2][2] = {{lo, mid}, {mid, hi}};
        for (int side = 0; side < 2; ++side) {
            const std::size_t xlo = sides[side][0], xhi = sides[side][1], inner = StandardLayout::length(tree.degree(xlo, xhi));
            const std::size_t mark = stack.mark();
            std::uint32_t* const p = stack.take(length);
            t_.leaf_products(s, top_store_.pair(mid) + (1 - side) * Arena::footprint(length), {p, length});
            if (xhi - xlo == 1 && leaf_u) {
                halve(p, length);
                std::copy_n(p, lane_length, columns + xlo * stride);
                *leaf_u = half(u);
            } else if (xhi - xlo == 1) {
                coefficients(p, length, u);
                std::copy_n(p + length - lane_length, lane_length, columns + xlo * stride);
            } else if (2 * inner == length) {
                halve(p, length);
                descend_top(xlo, xhi, p, half(u), stack, columns, lane_length, stride, leaf_u);
            } else {
                coefficients(p, length, u);
                std::uint32_t* const q = stack.take(inner);
                t_.forward({p + length - inner, inner}, 0, {q, inner});
                descend_top(xlo, xhi, q, 1, stack, columns, lane_length, stride, leaf_u);
            }
            stack.release(mark);
        }
    }

    // Node [lo, hi) of the lane tree with state s (8 lanes) and u = 1 / f_v.
    void descend_lanes(std::size_t lo, std::size_t hi, const std::uint32_t* s, std::uint32_t u, detail::Stack& stack,
                       detail::BaseDescent& base) {
        const LaneTree& tree = *lanes_;
        const std::size_t words = 8 * LaneLayout::length(std::uint32_t(tree.degree(lo, hi))), mid = tree.split(lo, hi);
        const std::size_t sides[2][2] = {{lo, mid}, {mid, hi}};
        for (int side = 0; side < 2; ++side) {
            const std::size_t xlo = sides[side][0], xhi = sides[side][1], degree = tree.degree(xlo, xhi);
            const std::size_t inner = 8 * LaneLayout::length(std::uint32_t(degree)), mark = stack.mark();
            std::uint32_t* const p = stack.take(words);
            TreeTransform::pointwise_products(s, lane_store_.pair(mid) + (1 - side) * Arena::footprint(words), {p, words});
            if (xhi - xlo == 1 || degree <= LaneLayout::kBase) {
                coefficients(p, words, u);
                base.run(xlo, xhi, p + words - 8 * degree);
            } else if (2 * inner == words) {
                halve(p, words);
                descend_lanes(xlo, xhi, p, half(u), stack, base);
            } else {
                coefficients(p, words, u);
                std::uint32_t* const q = stack.take(inner);
                t_.forward({p + words - inner, inner}, 0, {q, inner});
                descend_lanes(xlo, xhi, q, 1, stack, base);
            }
            stack.release(mark);
        }
    }

    static std::uint32_t half(std::uint32_t u) { return ntt::detail::multiply_mod(u, (detail::kP + 1) / 2); }

    std::size_t m8_, count_;
    TreeTransform t_;
    detail::PointSlots slots_{};
    detail::LaneProducts lane_products_{};
    detail::TransformStore lane_store_, top_store_;
    std::optional<LaneTree> lanes_;
    std::optional<TopTree> top_;
    std::span<const std::uint32_t> product_;
};

namespace detail {

// Below this many products n m, evaluate() uses Horner's rule.
inline constexpr std::size_t kDirectEvaluation = std::size_t(1) << 22;

// values[i] = f(points[i]) by Horner's rule, 32 points per step (4 chains of 8 lanes).
inline void evaluate_direct(std::span<const std::uint32_t> f, std::span<const std::uint32_t> points, std::span<std::uint32_t> values) {
    constexpr std::size_t kChains = 4;
    const Factor to_r(kR);
    for (std::size_t i = 0; i < points.size(); i += 8 * kChains) {
        alignas(32) std::uint32_t x[8 * kChains] = {}, v[8 * kChains];
        const std::size_t here = std::min<std::size_t>(8 * kChains, points.size() - i);
        std::copy_n(points.begin() + std::ptrdiff_t(i), here, x);
        Vec xm[kChains], acc[kChains];
        for (std::size_t c = 0; c < kChains; ++c) xm[c] = reduce(times(load(x + 8 * c), to_r), kP), acc[c] = _mm256_setzero_si256();
        for (std::size_t j = f.size(); j-- > 0;) {
            const Vec fj = broadcast(f[j]);
            for (std::size_t c = 0; c < kChains; ++c) acc[c] = reduce(add(montgomery(acc[c], xm[c]), fj), 2 * kP);  // < 2P
        }
        for (std::size_t c = 0; c < kChains; ++c) store(v + 8 * c, reduce(acc[c], kP));
        std::copy_n(v, here, values.begin() + std::ptrdiff_t(i));
    }
}

// The root's division for n coefficients and m8 points: K = max(n, m8) quotient coefficients in
// halves of k = ceil(K / 2) and K - k; products exact in a cyclic length L >= max(2k - 1, K).
struct Division {
    std::size_t big, k, length;

    Division(std::size_t n, std::size_t m8)
        : big(std::max(n, m8)), k((big + 1) / 2), length(std::max<std::size_t>(64, std::bit_ceil(std::max(2 * k - 1, big)))) {}

    int log() const { return std::max(inverse_log(k), std::countr_zero(length)); }

    // Scratch words of divide().
    std::size_t scratch_words() const {
        return Arena::footprint(big) + Arena::footprint(k) + Arena::footprint(inverse_scratch(k)) + 3 * Arena::footprint(length);
    }
};

// D = G / Q mod x^K for G = x^(K - n) rev(f) and q (m8 + 1 coefficients) = 2^32 Q, Q[0] = 1:
// D / 2^32 into d (K words), by Karp and Markstein's division: h = 1 / q mod x^k, q0 = G h mod
// x^k, r = (G - q q0)[k, K), q1 = h r mod x^(K - k), D = q0 + x^k q1. qt: the transform of q mod
// (x^L - 1) if its length is the division's L, else computed here. t: lg_max >= s.log();
// scratch: s.scratch_words() words from an Arena.
inline void divide(const Transform& t, const Division& s, std::span<const std::uint32_t> f, std::span<const std::uint32_t> q,
                   std::span<const std::uint32_t> qt, std::span<std::uint32_t> d, std::span<std::uint32_t> scratch) {
    const std::size_t big = s.big, k = s.k, rest = big - k, n = s.length;
    Stack stack(scratch);
    const std::span<std::uint32_t> g{stack.take(big), big}, h{stack.take(k), k};
    std::fill_n(g.begin(), big - f.size(), 0);
    std::reverse_copy(f.begin(), f.end(), g.begin() + std::ptrdiff_t(big - f.size()));
    inverse(t, q, h, {stack.take(inverse_scratch(k)), inverse_scratch(k)});
    const std::span<std::uint32_t> a{stack.take(n), n}, b{stack.take(n), n}, th{stack.take(n), n};
    const auto lower = [n](std::size_t size) { return size <= n / 2 ? Half::kLower : Half::kBoth; };
    t.forward(g.first(k), 0, a);
    t.forward(h, 0, th);
    t.inverse_product(a, th, a, lower(k));
    std::copy_n(a.begin(), k, d.begin());  // q0
    t.forward(d.first(k), 0, a);
    if (qt.size() != n) {
        const std::size_t terms = std::min(q.size(), n);  // q mod (x^L - 1): deg q <= K <= L
        std::copy_n(q.begin(), terms, b.begin());
        if (q.size() > n) b[0] = std::uint32_t((std::uint64_t(b[0]) + q[n]) % kP);
        t.forward(b.first(terms), 0, b);
        qt = b;
    }
    t.inverse_product(qt, a, a, k >= n / 2 ? Half::kUpper : Half::kBoth);  // (q q0)[k, K)
    for (std::size_t i = 0; i < rest; ++i) b[i] = g[k + i] >= a[k + i] ? g[k + i] - a[k + i] : g[k + i] + kP - a[k + i];
    t.cyclic_product(b.first(rest), 0, a, th, lower(rest));
    std::copy_n(a.begin(), rest, d.begin() + std::ptrdiff_t(k));  // q1
}

}  // namespace detail

namespace detail {

// Arena words evaluate_tree() takes for n coefficients and m points.
inline std::size_t evaluate_tree_words(std::size_t n, std::size_t m) {
    const std::size_t m8 = (m + 7) / 8 * 8;
    const Division sizes(n, m8);
    return PointTree::words(m) + Transform::words(sizes.log()) + Arena::footprint(sizes.big) +
           Arena::footprint(std::max(sizes.scratch_words(), PointTree::descend_words(m))) + Arena::footprint(m8);
}

// evaluate() by the tree, for any sizes: the root's window is (G / Q)[K - m8, K). The division
// and the descent share their scratch. The values go straight into a 32-byte aligned values when
// m is a multiple of 8.
inline void evaluate_tree(Arena& arena, std::span<const std::uint32_t> f, std::span<const std::uint32_t> points,
                          std::span<std::uint32_t> values) {
    const std::size_t m = points.size();
    PointTree tree(arena, points);
    const std::size_t m8 = tree.size();
    const Division sizes(f.size(), m8);
    const Transform t(arena, sizes.log());
    const std::span<std::uint32_t> d = arena.take(sizes.big);
    const std::span<std::uint32_t> scratch = arena.take(std::max(sizes.scratch_words(), PointTree::descend_words(m)));
    divide(t, sizes, f, tree.product(), tree.product_transform(), d, scratch);
    const bool direct = m8 == m && reinterpret_cast<std::uintptr_t>(values.data()) % 32 == 0;
    const std::span<std::uint32_t> all = direct ? values : arena.take(m8);
    tree.descend(d.subspan(sizes.big - m8, m8), all, kR, scratch);  // d carries 2^-32
    if (!direct) std::copy_n(all.begin(), m, values.begin());
}

}  // namespace detail

// Arena words evaluate() takes for n coefficients and m points.
inline std::size_t evaluate_words(std::size_t n, std::size_t m) {
    return n * m <= detail::kDirectEvaluation ? 0 : detail::evaluate_tree_words(n, m);
}

// values[i] = f(points[i]) for i < m = points.size() = values.size(), f of n = f.size() >= 1
// coefficients, all canonical. arena: evaluate_words(n, m) words.
inline void evaluate(Arena& arena, std::span<const std::uint32_t> f, std::span<const std::uint32_t> points,
                     std::span<std::uint32_t> values) {
    if (f.size() * points.size() <= detail::kDirectEvaluation) return detail::evaluate_direct(f, points, values);
    detail::evaluate_tree(arena, f, points, values);
}

}  // namespace poly

namespace poly {

namespace detail {

// The windows of the nodes of degree D (D vectors each) from their parents' (2D vectors each):
// left child 2i by the middle product with its sibling's product (D + 1 vectors), right child
// 2i + 1 the lower half of the parent's window.
template <std::size_t D>
void newton_level(const std::uint32_t* parents, const std::uint32_t* products, std::uint32_t* out, std::size_t pairs) {
    for (std::size_t i = 0; i < pairs; ++i) {
        const std::uint32_t *w = parents + 16 * D * i, *q = products + 8 * (D + 1) * (2 * i + 1);
        if constexpr (middle_block(D) == 0) middle_lanes(w, D, q, D, out + 16 * D * i);
        else middle_lanes<D, D, middle_block(D)>(w, q, out + 16 * D * i);
        std::copy_n(w, 8 * D, out + 16 * D * i + 8 * D);
    }
}

// The descent below a lane node of degree <= LaneLayout::kBase, slots [lo, hi), from the node's
// window w (hi - lo vectors): the windows of single slots into values[8k, 8k + 8) for slot k. As
// BaseDescent: products first (schoolbook), then the windows; a power of two of slots level by
// level, other counts split at the middle, recursively.
class NewtonBase {
public:
    NewtonBase(const PointSlots& slots, std::uint32_t* values) : slots_(slots), values_(values) {}

    void run(std::size_t lo, std::size_t hi, const std::uint32_t* w) {
        const std::size_t count = hi - lo;
        if (count == 1) return store(values_ + 8 * lo, load(w));
        if (std::has_single_bit(count)) return run_levels(lo, count, w);
        free_ = memory_;
        build(1, lo, hi);
        descend(1, lo, hi, w);
    }

private:
    // count = 2^k slots: products of degree 1 (the slots), 2, .. count / 2, level by level, but
    // node 0's (no right child needs it); then windows of degree count / 2, .. 1 (into values).
    void run_levels(std::size_t lo, std::size_t count, const std::uint32_t* w) {
        const std::uint32_t* products[6];
        std::uint32_t* at = memory_;
        for (std::size_t k = 0; k < count; ++k) slots_.load(lo + k, at + 16 * k);
        products[0] = at;
        at += 16 * count;
        for (std::size_t d = 1, j = 1; 2 * d < count; d *= 2, ++j) {
            with_degree(d, [&]<std::size_t D>() {
                if constexpr (D <= LaneLayout::kBase / 4)  // 2D < count <= kBase
                    product_level<D>(products[j - 1] + 16 * (D + 1), at + 8 * (2 * D + 1), count / (2 * D) - 1);
            });
            products[j] = at;
            at += 8 * (2 * d + 1) * (count / (2 * d));
        }
        std::uint32_t* const windows[2] = {at, at + 8 * count};
        const std::uint32_t* parents = w;
        for (std::size_t d = count / 2, j = std::countr_zero(count) - 1;; d /= 2, --j) {
            std::uint32_t* const out = d == 1 ? values_ + 8 * lo : windows[j & 1];
            with_degree(d, [&]<std::size_t D>() { newton_level<D>(parents, products[j], out, count / (2 * D)); });
            if (d == 1) return;
            parents = out;
        }
    }

    // The products of node v = [lo, hi) and of its descendants (heap order), as BaseDescent's.
    const std::uint32_t* build(std::size_t v, std::size_t lo, std::size_t hi) {
        std::uint32_t* const c = free_;
        if (hi - lo == 1) {
            slots_.load(lo, c);
            free_ += 16;
            return c;
        }
        const std::size_t mid = lo + (hi - lo) / 2;
        product_[2 * v] = build(2 * v, lo, mid);
        product_[2 * v + 1] = build(2 * v + 1, mid, hi);
        if (v == 1) return nullptr;
        std::uint32_t* const out = free_;
        multiply_lanes_any(product_[2 * v], mid - lo, product_[2 * v + 1], hi - mid, out);
        free_ += 8 * (hi - lo + 1);
        return out;
    }

    void descend(std::size_t v, std::size_t lo, std::size_t hi, const std::uint32_t* w) {
        if (hi - lo == 1) return store(values_ + 8 * lo, load(w));
        const std::size_t mid = lo + (hi - lo) / 2;
        std::uint32_t* const left = free_;
        free_ = left + 8 * (mid - lo);
        middle_lanes(w, hi - mid, product_[2 * v + 1], mid - lo, left);
        descend(2 * v, lo, mid, left);
        descend(2 * v + 1, mid, hi, w);
        free_ = left;
    }

    // Products: as BaseDescent's (<= 222 vectors for 32 slots); windows: at most 2 * 32 vectors.
    alignas(32) std::uint32_t memory_[8 * 320];
    const std::uint32_t* product_[64];
    std::uint32_t* free_ = memory_;
    const PointSlots& slots_;
    std::uint32_t* values_;
};

// A product tree's right children's transforms (its Keep, ProductTree's place_right): each in the
// room place() gives, found by its parent's split point. Also the root's product transform (in the
// tree's scratch).
class RightStore {
public:
    struct Keeper {
        RightStore* store;
        std::uint32_t* place_right(std::size_t, std::size_t mid, std::size_t, std::size_t words) const { return store->place(mid, words); }
        void root(std::span<const std::uint32_t> transform) const { store->root_ = transform; }
    };

    void reset(std::span<std::uint32_t> words, std::span<std::uint32_t> index) { words_ = words, used_ = 0, at_ = index.data(); }

    std::uint32_t* place(std::size_t mid, std::size_t words) {
        const std::size_t need = Arena::footprint(words);
        if (used_ + need > words_.size()) std::abort();
        at_[mid] = std::uint32_t(used_);
        used_ += need;
        return words_.data() + at_[mid];
    }

    // The transform of the right child of the node split at mid.
    const std::uint32_t* right(std::size_t mid) const { return words_.data() + at_[mid]; }

    std::span<const std::uint32_t> root() const { return root_; }

private:
    std::span<const std::uint32_t> root_;
    std::span<std::uint32_t> words_;
    std::size_t used_ = 0;
    std::uint32_t* at_ = nullptr;  // by split point: offsets in words_
};

// Words of the right children's transforms a tree keeps at node [lo, hi) and below: the same
// recursion as ProductTree::build.
template <class Layout, class Tree>
std::size_t right_words(const Tree& tree, std::size_t lo, std::size_t hi) {
    if (hi - lo == 1 || tree.degree(lo, hi) <= Layout::kBase) return 0;
    const std::size_t mid = tree.split(lo, hi), words = Layout::kWords * Layout::length(tree.degree(lo, hi));
    return Arena::footprint(words) + right_words<Layout>(tree, lo, mid) + right_words<Layout>(tree, mid, hi);
}

// The descent's state at node v of length L is f_v times the transform of a polynomial X whose
// coefficients [L - s_v, L) are v's window; u = 1 / f_v is passed down.

// In place: p's first half becomes 2 f_v times the transform of length L/2 of X[L/2, L):
// P_lo - T(X mod (x^(L/2) + 1)), the second term the forward of inverse_upper(P_hi, -1).
inline void halve_upper(const TreeTransform& t, std::uint32_t* p, std::size_t words) {
    const std::size_t h = words / 2;
    t.inverse_upper({p + h, h}, {p + h, h}, kP - 1);
    t.forward({p + h, h}, 0, {p + h, h});
    for (std::size_t i = 0; i < h; i += 8) store(p + i, add_mod(load(p + i), load(p + h + i)));
}

// In place: p's first half becomes 2 f_v times the transform of length L/2 of X mod x^(L/2):
// P_lo + T(X mod (x^(L/2) + 1)).
inline void halve_lower(const TreeTransform& t, std::uint32_t* p, std::size_t words) {
    const std::size_t h = words / 2;
    t.inverse_upper({p + h, h}, {p + h, h}, 1);
    t.forward({p + h, h}, 0, {p + h, h});
    for (std::size_t i = 0; i < h; i += 8) store(p + i, add_mod(load(p + i), load(p + h + i)));
}

inline std::uint32_t half(std::uint32_t u) { return ntt::detail::multiply_mod(u, (kP + 1) / 2); }

// In place: p becomes the coefficients of u f_v X: with A = inverse(P_lo, u / 2) and
// B = inverse_upper(P_hi, -u / 2), X_lo = A - B and X_hi = A + B (as PointTree::coefficients). A
// single vector (n = 8, standard layout) is its own transform.
inline void to_coefficients(const TreeTransform& t, std::uint32_t* p, std::size_t words, std::uint32_t u) {
    if (words == 8) return t.inverse({p, 8}, {p, 8}, u);
    const std::size_t h = words / 2;
    const std::uint32_t c = half(u);  // nonzero
    t.inverse({p, h}, {p, h}, c);
    t.inverse_upper({p + h, h}, {p + h, h}, kP - c);
    for (std::size_t i = 0; i < h; i += 8) {
        const Vec a = load(p + i), b = load(p + h + i);
        store(p + i, subtract_mod(a, b)), store(p + h + i, add_mod(a, b));
    }
}

// a[i] = 2 a[i] mod P for i < n (canonical).
inline void double_mod(std::uint32_t* a, std::size_t n) {
    std::size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        const Vec x = load_unaligned(a + i);
        store_unaligned(a + i, add_mod(x, x));
    }
    for (; i < n; ++i) a[i] = a[i] >= kP - a[i] ? a[i] - (kP - a[i]) : 2 * a[i];
}

}  // namespace detail

// The product trees of Q = prod (1 - a_i x) over points a_i in lane order (lane l holds points
// [l C, (l + 1) C)), padded with zeros to m8 = 8 C, with the right children's transforms kept, and
// the Newton descent.
//
// Memory: the scratch is [X][Y]. X holds the two trees' split tables, then their stacks (the lane
// tree's, then the top tree's, which ends with Q and its transform). Y holds the lane products for
// the top tree, then is free for the caller's division (division_scratch()); descend() uses X's
// stack part and Y.
class NewtonTree {
public:
    // Arena words a NewtonTree for n >= 1 points takes, with at least reserve words of
    // division_scratch().
    static std::size_t words(std::size_t n, std::size_t reserve) {
        const Sizes z(n, reserve);
        const std::size_t levels = std::bit_width(z.count) + 1;
        const std::size_t kept_lanes = levels * (16 * z.count + 16 * (z.count / 32 + 2));  // right children: 8 L <= 16 s words each
        const std::size_t kept_top = 7 * Arena::footprint(z.top_length);
        return TreeTransform::words(log_length(z.m8)) + Arena::footprint(z.m8) + Arena::footprint(z.x) + Arena::footprint(z.y) +
               Arena::footprint(kept_lanes) + Arena::footprint(z.count) + Arena::footprint(kept_top) + Arena::footprint(8);
    }

    // Points with padding for n points: 8 C for C slots per lane, C rounded up to a power of two
    // above 0.65 of it. The transforms then keep their lengths (nodes of more than half their
    // length), and every node takes the halving paths: faster above 0.65 (lib/poly/notes.md).
    static std::size_t padded_size(std::size_t n) {
        const std::size_t count = (n + 7) / 8, full = std::bit_ceil(count);
        return 8 * (20 * count > 13 * full ? full : count);
    }

    NewtonTree(Arena& arena, std::span<const std::uint32_t> points, std::size_t reserve)
        : m8_(padded_size(points.size())), count_(m8_ / 8), t_(arena, log_length(m8_)) {
        using namespace detail;
        const Sizes z(points.size(), reserve);
        points_ = arena.take(m8_);
        lane_order(points, points_);
        slots_ = {points_.data(), count_};
        const std::span<std::uint32_t> x = arena.take(z.x);
        y_ = arena.take(z.y);
        stack_ = x.subspan(z.lane_prefix + z.top_prefix);

        lanes_.emplace(t_, slots_, x, RightStore::Keeper{&lane_store_});
        lane_store_.reset(arena.take(right_words<LaneLayout>(*lanes_, 0, count_)), arena.take(count_));
        const LaneTree::Root lane_root = lanes_->root();

        const std::size_t stride = z.stride;
        std::uint32_t* const columns = y_.data();
        const std::uint32_t size = std::uint32_t(count_ + 1);
        const std::uint32_t sizes[8] = {size, size, size, size, size, size, size, size};
        std::uint32_t* const out[8] = {columns, columns + stride, columns + 2 * stride, columns + 3 * stride,
                                       columns + 4 * stride, columns + 5 * stride, columns + 6 * stride, columns + 7 * stride};
        lane_columns(lane_root.coefficients.data(), lane_root.length + 1, sizes, out);
        lane_products_ = {columns, stride, std::uint32_t(count_)};

        top_.emplace(t_, lane_products_, x.subspan(z.lane_prefix), RightStore::Keeper{&top_store_});
        top_store_.reset(arena.take(right_words<StandardLayout>(*top_, 0, 8)), arena.take(8));
        product_ = top_->root().coefficients.first(m8_ + 1);
    }

    NewtonTree(const NewtonTree&) = delete;
    NewtonTree& operator=(const NewtonTree&) = delete;

    // Points with padding: a multiple of 8.
    std::size_t size() const { return m8_; }

    // Q = prod (1 - a_i x) over size() points: size() + 1 coefficients in Montgomery form; and
    // its transform mod (x^L - 1), L = StandardLayout::length(size()). Valid until descend().
    std::span<const std::uint32_t> product() const { return product_; }
    std::span<const std::uint32_t> product_transform() const { return top_store_.root(); }

    // Scratch free until descend(): at least reserve words.
    std::span<std::uint32_t> division_scratch() const { return y_; }

    // values (size() words, canonical, word 8 k + l for point l C + k) = c times the points'
    // windows, from the root's window w (size() coefficients, canonical; overwritten). values may
    // be w.
    void descend(std::span<std::uint32_t> w, std::span<std::uint32_t> values, std::uint32_t c) {
        using namespace detail;
        Stack stack({stack_.data(), std::size_t(y_.data() + y_.size() - stack_.data())});  // X's stacks, then Y
        const std::size_t lane_length = LaneLayout::length(std::uint32_t(count_));
        const RootState root = root_state(w, c, stack);
        NewtonBase base(slots_, values.data());
        if (count_ <= LaneLayout::kBase) return base.run(0, count_, root.state + 8 * (lane_length - count_));
        lanes(0, count_, root.state, root.u, stack, base);
    }

    // out[l C + k] = values[8 k + l] for l C + k < out.size(): from lane order.
    void natural_order(const std::uint32_t* values, std::span<std::uint32_t> out) const {
        using namespace detail;
        const std::size_t n = out.size();
        for (std::size_t k = 0; k < count_; k += 8) {
            Vec r[8];
            for (std::size_t i = 0; i < 8; ++i) r[i] = k + i < count_ ? load(values + 8 * (k + i)) : _mm256_setzero_si256();
            transpose8(r);  // r[l]: points l C + k .. l C + k + 7
            for (std::size_t l = 0; l < 8; ++l) {
                const std::size_t first = l * count_ + k, here = std::min({std::size_t(8), count_ - k, n > first ? n - first : 0});
                if (here == 8) {
                    store_unaligned(out.data() + first, r[l]);
                } else {
                    alignas(32) std::uint32_t t[8];
                    store(t, r[l]);
                    std::copy_n(t, here, out.begin() + std::ptrdiff_t(first));
                }
            }
        }
    }

private:
    using LaneTree = ProductTree<LaneLayout, detail::PointSlots, detail::RightStore::Keeper>;
    using TopTree = ProductTree<StandardLayout, detail::LaneProducts, detail::RightStore::Keeper>;

    // Words of the scratch's parts for n points: X (split tables, then stacks for the build and
    // the descent), Y (the lane products, then the caller's reserve and the rest of the descent).
    struct Sizes {
        std::size_t m8, count, lane_length, top_length, stride, lane_prefix, top_prefix, x, y;  // stride: of the lane products

        Sizes(std::size_t n, std::size_t reserve)
            : m8(padded_size(n)),
              count(m8 / 8),
              lane_length(LaneLayout::length(std::uint32_t(count))),
              top_length(StandardLayout::length(std::uint32_t(m8))),
              stride((count + 8) / 8 * 8),
              lane_prefix(Arena::footprint(count + 1)),
              top_prefix(Arena::footprint(8 + 1)) {
            // A build's stack: the root's coefficients and transform, then one coefficient buffer
            // per level below (each left child is built in its parent's room): < 3 root lengths.
            const std::size_t lane_stack = 3 * Arena::footprint(8 * (lane_length + 1)) + 2048;
            const std::size_t top_stack = 3 * Arena::footprint(top_length + 1) + 2048;
            const std::size_t stack = std::max(lane_stack, top_prefix + top_stack);
            // The descent: the lane root's state and the top leaves (8 max(8, lane_length) words
            // each), the top root's state, products of the top levels (< 2 top lengths) and their
            // right children (< 1); in the lane tree, products (< 2 lane roots) and right children
            // (< 1).
            const std::size_t descent = 2 * Arena::footprint(8 * std::max<std::size_t>(8, lane_length)) +
                                        4 * Arena::footprint(top_length) + 3 * Arena::footprint(8 * lane_length) + 4096;
            x = lane_prefix + stack;
            y = std::max({8 * stride, reserve, descent > stack - top_prefix ? descent - (stack - top_prefix) : 0});
        }
    };

    // Largest transform: the top tree's root, or 8 lanes of the lane tree's root.
    static int log_length(std::size_t m8) {
        const std::size_t lanes = 8 * LaneLayout::length(std::uint32_t(m8 / 8)), top = StandardLayout::length(std::uint32_t(m8));
        return std::countr_zero(std::max(lanes, top));
    }

    // out[8 k + l] = point l C + k (0 past the points): PointTree's order, point 8 k + l in slot k
    // of lane l.
    static void lane_order(std::span<const std::uint32_t> points, std::span<std::uint32_t> out) {
        using namespace detail;
        const std::size_t n = points.size(), count = out.size() / 8;
        for (std::size_t k = 0; k < count; k += 8) {
            Vec r[8];
            for (std::size_t l = 0; l < 8; ++l) {
                const std::size_t first = l * count + k, here = std::min({std::size_t(8), count - k, n > first ? n - first : 0});
                if (here == 8) {
                    r[l] = load_unaligned(points.data() + first);
                } else {
                    alignas(32) std::uint32_t t[8] = {};
                    std::copy_n(points.begin() + std::ptrdiff_t(first), here, t);
                    r[l] = load(t);
                }
            }
            transpose8(r);  // r[i]: slot k + i of each lane
            for (std::size_t i = 0; i < 8 && k + i < count; ++i) store(out.data() + 8 * (k + i), r[i]);
        }
    }

    struct RootState {
        std::uint32_t* state;
        std::uint32_t u;
    };

    // The lane tree's root state from the root's window w (overwritten), as PointTree::lane_state
    // with the Newton descent through the top tree.
    RootState root_state(std::span<std::uint32_t> w, std::uint32_t c, detail::Stack& stack) {
        using namespace detail;
        const std::size_t lane_length = LaneLayout::length(std::uint32_t(count_)), stride = std::max<std::size_t>(8, lane_length);
        const bool transform = count_ > LaneLayout::kBase;
        std::uint32_t* const lanes = stack.take(8 * stride);
        const std::size_t mark = stack.mark();
        std::uint32_t* const columns = stack.take(8 * stride);
        if (!transform) std::fill_n(columns, 8 * stride, 0);
        const std::size_t length = StandardLayout::length(std::uint32_t(m8_));
        std::uint32_t* const root = stack.take(length);
        t_.forward(w, length - m8_, {root, length});
        std::uint32_t u = 1;
        top(0, 8, root, w.data(), c, stack, columns, lane_length, stride, transform ? &u : nullptr);
        if (transform) {
            t_.standard_to_lanes(columns, stride, lane_length, lanes);
        } else {
            for (std::size_t j = 0; j < stride; j += 8) {
                Vec r[8];
                for (std::size_t l = 0; l < 8; ++l) r[l] = load(columns + l * stride + j);
                transpose8(r);
                for (std::size_t i = 0; i < 8; ++i) store(lanes + 8 * (j + i), r[i]);
            }
        }
        stack.release(mark);
        return {lanes, u};
    }

    // Node [lo, hi) of the top tree with state s (overwritten) and u = 1 / f_v, as
    // PointTree::descend_top: the leaves' windows (right-aligned in lane_length) into columns, or
    // with leaf_u their transforms of length lane_length times 2^3 / c, 1 / that into leaf_u. window:
    // the coefficients of s's window if known (overwritten), else null; the right children's
    // windows are prefixes of it, so their states need one forward each.
    void top(std::size_t lo, std::size_t hi, std::uint32_t* s, std::uint32_t* window, std::uint32_t u, detail::Stack& stack,
             std::uint32_t* columns, std::size_t lane_length, std::size_t stride, std::uint32_t* leaf_u) {
        using namespace detail;
        const TopTree& tree = *top_;
        const std::size_t length = StandardLayout::length(tree.degree(lo, hi)), mid = tree.split(lo, hi);
        {
            const std::size_t inner = StandardLayout::length(tree.degree(lo, mid)), mark = stack.mark();
            std::uint32_t* const p = stack.take(length);
            t_.leaf_products(s, top_store_.right(mid), {p, length});
            if (mid - lo == 1 && leaf_u) {
                halve_upper(t_, p, length);
                std::copy_n(p, lane_length, columns + lo * stride);
                *leaf_u = half(u);
            } else if (mid - lo == 1) {
                to_coefficients(t_, p, length, u);
                std::copy_n(p + length - lane_length, lane_length, columns + lo * stride);
            } else if (2 * inner == length) {
                halve_upper(t_, p, length);
                top(lo, mid, p, nullptr, half(u), stack, columns, lane_length, stride, leaf_u);
            } else {
                to_coefficients(t_, p, length, u);
                std::uint32_t* const q = stack.take(inner);
                t_.forward({p + length - inner, inner}, 0, {q, inner});
                top(lo, mid, q, nullptr, 1, stack, columns, lane_length, stride, leaf_u);
            }
            stack.release(mark);
        }
        // The right child's window W_v[0, s_r) is at [L - s_v, L - s_l) in s's polynomial.
        const std::size_t sv = tree.degree(lo, hi), sl = tree.degree(lo, mid), sr = sv - sl, inner = StandardLayout::length(std::uint32_t(sr));
        const bool leaf = hi - mid == 1;
        if (leaf && !leaf_u) {
            to_coefficients(t_, s, length, u);
            std::copy_n(s + length - sv, sr, columns + mid * stride + lane_length - sr);
            return;
        }
        // The child's state carries 2 f_v, as a halving gives.
        std::uint32_t* out = leaf ? columns + mid * stride : nullptr;
        if (!window && 2 * sl == length && 2 * inner == length) {
            halve_lower(t_, s, length);
            if (leaf) std::copy_n(s, lane_length, out);
            else out = s;
        } else {
            if (window) {
                double_mod(window, sr);
            } else {
                to_coefficients(t_, s, length, 2);
                window = s + length - sv;
            }
            if (!leaf) out = stack.take(inner);
            t_.forward({window, sr}, inner - sr, {out, inner});
        }
        if (!leaf) return top(mid, hi, out, window, half(u), stack, columns, lane_length, stride, leaf_u);
        *leaf_u = half(u);
    }

    // Node [lo, hi) of the lane tree, of degree > kBase, with state s (overwritten) and u = 1 / f_v.
    void lanes(std::size_t lo, std::size_t hi, std::uint32_t* s, std::uint32_t u, detail::Stack& stack, detail::NewtonBase& base) {
        using namespace detail;
        const LaneTree& tree = *lanes_;
        const std::size_t words = 8 * LaneLayout::length(std::uint32_t(tree.degree(lo, hi))), mid = tree.split(lo, hi);
        {
            const std::size_t degree = tree.degree(lo, mid), inner = 8 * LaneLayout::length(std::uint32_t(degree)), mark = stack.mark();
            std::uint32_t* const p = stack.take(words);
            TreeTransform::pointwise_products(s, lane_store_.right(mid), {p, words});
            if (mid - lo == 1 || degree <= LaneLayout::kBase) {
                to_coefficients(t_, p, words, u);
                base.run(lo, mid, p + words - 8 * degree);
            } else if (2 * inner == words) {
                halve_upper(t_, p, words);
                lanes(lo, mid, p, half(u), stack, base);
            } else {
                to_coefficients(t_, p, words, u);
                std::uint32_t* const q = stack.take(inner);
                t_.forward({p + words - inner, inner}, 0, {q, inner});
                lanes(lo, mid, q, 1, stack, base);
            }
            stack.release(mark);
        }
        const std::size_t sv = tree.degree(lo, hi), sl = tree.degree(lo, mid), sr = sv - sl, inner = 8 * LaneLayout::length(std::uint32_t(sr));
        if (sr <= LaneLayout::kBase) {
            to_coefficients(t_, s, words, u);
            return base.run(mid, hi, s + words - 8 * sv);
        }
        if (16 * sl == words && 2 * inner == words) {
            halve_lower(t_, s, words);
            return lanes(mid, hi, s, half(u), stack, base);
        }
        to_coefficients(t_, s, words, 2);
        std::uint32_t* const q = stack.take(inner);
        t_.forward({s + words - 8 * sv, 8 * sr}, inner - 8 * sr, {q, inner});
        lanes(mid, hi, q, half(u), stack, base);
    }

    std::size_t m8_, count_;
    TreeTransform t_;
    std::span<std::uint32_t> points_, y_, stack_;  // stack_: X past the split tables
    detail::PointSlots slots_{};
    detail::LaneProducts lane_products_{};
    detail::RightStore lane_store_, top_store_;
    std::optional<LaneTree> lanes_;
    std::optional<TopTree> top_;
    std::span<const std::uint32_t> product_;
};

// Arena words to_newton() takes for n points.
inline std::size_t to_newton_words(std::size_t n) {
    const std::size_t m8 = NewtonTree::padded_size(n);
    const detail::Division sizes(n, m8);
    return NewtonTree::words(n, sizes.scratch_words()) + Transform::words(sizes.log()) + Arena::footprint(m8);
}

// c with f = sum_k c_k prod_(i < k) (x - points[i]), for n = f.size() = points.size() = c.size()
// >= 1, all canonical. arena: to_newton_words(n) words.
inline void to_newton(Arena& arena, std::span<const std::uint32_t> f, std::span<const std::uint32_t> points, std::span<std::uint32_t> c) {
    const std::size_t n = points.size(), m8 = NewtonTree::padded_size(n);
    const detail::Division sizes(n, m8);  // K = m8
    NewtonTree tree(arena, points, sizes.scratch_words());
    const Transform t(arena, sizes.log());
    const std::span<std::uint32_t> d = arena.take(m8);
    detail::divide(t, sizes, f, tree.product(), tree.product_transform(), d, tree.division_scratch());  // F / Q mod x^m8, times 2^-32
    tree.descend(d, d, detail::kR);
    tree.natural_order(d.data(), c);
}

}  // namespace poly

struct Solver {
  std::size_t n;
  std::vector<std::uint32_t> f, p, b;

  Solver(const std::vector<i64>& a, const std::vector<i64>& pp) : n(a.size()), f(n), p(n), b(n) {
    for (std::size_t i = 0; i < n; ++i) f[i] = std::uint32_t(a[i]), p[i] = std::uint32_t(pp[i]);
  }

  void run() {
    if (n == 0) return;
    poly::Arena arena(poly::to_newton_words(n));
    poly::to_newton(arena, f, p, b);
  }

  std::vector<i64> answer() const {
    std::vector<i64> out(n);
    for (std::size_t i = 0; i < n; ++i) out[i] = b[i];
    return out;
  }
};

#else  // sol/correct.cpp の写し (非 x86)
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <type_traits>
#include <vector>

#ifdef _MSC_VER
#include <intrin.h>
#endif

#if __cplusplus >= 202002L
#include <bit>
#endif

namespace atcoder {

namespace internal {

#if __cplusplus >= 202002L

using std::bit_ceil;

#else

// @return same with std::bit::bit_ceil
unsigned int bit_ceil(unsigned int n) {
    unsigned int x = 1;
    while (x < (unsigned int)(n)) x *= 2;
    return x;
}

#endif

// @param n `1 <= n`
// @return same with std::bit::countr_zero
int countr_zero(unsigned int n) {
#ifdef _MSC_VER
    unsigned long index;
    _BitScanForward(&index, n);
    return index;
#else
    return __builtin_ctz(n);
#endif
}

// @param n `1 <= n`
// @return same with std::bit::countr_zero
constexpr int countr_zero_constexpr(unsigned int n) {
    int x = 0;
    while (!(n & (1 << x))) x++;
    return x;
}

}  // namespace internal

}  // namespace atcoder

#include <cassert>
#include <numeric>
#include <type_traits>

#ifdef _MSC_VER
#include <intrin.h>
#endif

#include <utility>

#ifdef _MSC_VER
#include <intrin.h>
#endif

namespace atcoder {

namespace internal {

constexpr long long safe_mod(long long x, long long m) {
  x %= m;
  if (x < 0) x += m;
  return x;
}

struct barrett {
  unsigned int _m;
  unsigned long long im;

  explicit barrett(unsigned int m)
      : _m(m), im((unsigned long long)(-1) / m + 1) {}

  unsigned int umod() const { return _m; }

  unsigned int mul(unsigned int a, unsigned int b) const {
    unsigned long long z = a;
    z *= b;
#ifdef _MSC_VER
    unsigned long long x;
    _umul128(z, im, &x);
#else
    unsigned long long x
        = (unsigned long long)(((unsigned __int128)(z)*im) >> 64);
#endif
    unsigned int v = (unsigned int)(z - x * _m);
    if (_m <= v) v += _m;
    return v;
  }
};

constexpr long long pow_mod_constexpr(long long x, long long n, int m) {
  if (m == 1) return 0;
  unsigned int _m = (unsigned int)(m);
  unsigned long long r = 1;
  unsigned long long y = safe_mod(x, m);
  while (n) {
    if (n & 1) r = (r * y) % _m;
    y = (y * y) % _m;
    n >>= 1;
  }
  return r;
}

constexpr bool is_prime_constexpr(int n) {
  if (n <= 1) return false;
  if (n == 2 || n == 7 || n == 61) return true;
  if (n % 2 == 0) return false;
  long long d = n - 1;
  while (d % 2 == 0) d /= 2;
  constexpr long long bases[3] = {2, 7, 61};
  for (long long a: bases) {
    long long t = d;
    long long y = pow_mod_constexpr(a, t, n);
    while (t != n - 1 && y != 1 && y != n - 1) {
      y = y * y % n;
      t <<= 1;
    }
    if (y != n - 1 && t % 2 == 0) { return false; }
  }
  return true;
}
template <int n>
constexpr bool is_prime = is_prime_constexpr(n);

constexpr std::pair<long long, long long> inv_gcd(long long a, long long b) {
  a = safe_mod(a, b);
  if (a == 0) return {b, 0};

  long long s = b, t = a;
  long long m0 = 0, m1 = 1;

  while (t) {
    long long u = s / t;
    s -= t * u;
    m0 -= m1 * u; // |m1 * u| <= |m1| * s <= b

    auto tmp = s;
    s = t;
    t = tmp;
    tmp = m0;
    m0 = m1;
    m1 = tmp;
  }
  if (m0 < 0) m0 += b / s;
  return {s, m0};
}

constexpr int primitive_root_constexpr(int m) {
  if (m == 2) return 1;
  if (m == 167772161) return 3;
  if (m == 469762049) return 3;
  if (m == 754974721) return 11;
  if (m == 998244353) return 3;
  int divs[20] = {};
  divs[0] = 2;
  int cnt = 1;
  int x = (m - 1) / 2;
  while (x % 2 == 0) x /= 2;
  for (int i = 3; (long long)(i)*i <= x; i += 2) {
    if (x % i == 0) {
      divs[cnt++] = i;
      while (x % i == 0) { x /= i; }
    }
  }
  if (x > 1) { divs[cnt++] = x; }
  for (int g = 2;; g++) {
    bool ok = true;
    for (int i = 0; i < cnt; i++) {
      if (pow_mod_constexpr(g, (m - 1) / divs[i], m) == 1) {
        ok = false;
        break;
      }
    }
    if (ok) return g;
  }
}
template <int m>
constexpr int primitive_root = primitive_root_constexpr(m);

unsigned long long floor_sum_unsigned(unsigned long long n,
                                      unsigned long long m,
                                      unsigned long long a,
                                      unsigned long long b) {
  unsigned long long ans = 0;
  while (true) {
    if (a >= m) {
      ans += n * (n - 1) / 2 * (a / m);
      a %= m;
    }
    if (b >= m) {
      ans += n * (b / m);
      b %= m;
    }

    unsigned long long y_max = a * n + b;
    if (y_max < m) break;
    n = (unsigned long long)(y_max / m);
    b = (unsigned long long)(y_max % m);
    std::swap(m, a);
  }
  return ans;
}

} // namespace internal

} // namespace atcoder

#include <cassert>
#include <numeric>
#include <type_traits>

namespace atcoder {

namespace internal {

#ifndef _MSC_VER
template <class T>
using is_signed_int128 =
    typename std::conditional<std::is_same<T, __int128_t>::value
                                  || std::is_same<T, __int128>::value,
                              std::true_type, std::false_type>::type;

template <class T>
using is_unsigned_int128 =
    typename std::conditional<std::is_same<T, __uint128_t>::value
                                  || std::is_same<T, unsigned __int128>::value,
                              std::true_type, std::false_type>::type;

template <class T>
using make_unsigned_int128 =
    typename std::conditional<std::is_same<T, __int128_t>::value, __uint128_t,
                              unsigned __int128>;

template <class T>
using is_integral =
    typename std::conditional<std::is_integral<T>::value
                                  || is_signed_int128<T>::value
                                  || is_unsigned_int128<T>::value,
                              std::true_type, std::false_type>::type;

template <class T>
using is_signed_int =
    typename std::conditional<(is_integral<T>::value
                               && std::is_signed<T>::value)
                                  || is_signed_int128<T>::value,
                              std::true_type, std::false_type>::type;

template <class T>
using is_unsigned_int =
    typename std::conditional<(is_integral<T>::value
                               && std::is_unsigned<T>::value)
                                  || is_unsigned_int128<T>::value,
                              std::true_type, std::false_type>::type;

template <class T>
using to_unsigned = typename std::conditional<
    is_signed_int128<T>::value, make_unsigned_int128<T>,
    typename std::conditional<std::is_signed<T>::value, std::make_unsigned<T>,
                              std::common_type<T> >::type>::type;

#else

template <class T>
using is_integral = typename std::is_integral<T>;

template <class T>
using is_signed_int =
    typename std::conditional<is_integral<T>::value && std::is_signed<T>::value,
                              std::true_type, std::false_type>::type;

template <class T>
using is_unsigned_int =
    typename std::conditional<is_integral<T>::value
                                  && std::is_unsigned<T>::value,
                              std::true_type, std::false_type>::type;

template <class T>
using to_unsigned =
    typename std::conditional<is_signed_int<T>::value, std::make_unsigned<T>,
                              std::common_type<T> >::type;

#endif

template <class T>
using is_signed_int_t = std::enable_if_t<is_signed_int<T>::value>;

template <class T>
using is_unsigned_int_t = std::enable_if_t<is_unsigned_int<T>::value>;

template <class T>
using to_unsigned_t = typename to_unsigned<T>::type;

} // namespace internal

} // namespace atcoder

namespace atcoder {

namespace internal {

struct modint_base {};
struct static_modint_base : modint_base {};

template <class T>
using is_modint = std::is_base_of<modint_base, T>;
template <class T>
using is_modint_t = std::enable_if_t<is_modint<T>::value>;

} // namespace internal

template <int m, std::enable_if_t<(1 <= m)> * = nullptr>
struct static_modint : internal::static_modint_base {
  using mint = static_modint;

public:
  static constexpr int mod() { return m; }
  static mint raw(int v) {
    mint x;
    x._v = v;
    return x;
  }

  static_modint() : _v(0) {}
  template <class T, internal::is_signed_int_t<T> * = nullptr>
  static_modint(T v) {
    long long x = (long long)(v % (long long)(umod()));
    if (x < 0) x += umod();
    _v = (unsigned int)(x);
  }
  template <class T, internal::is_unsigned_int_t<T> * = nullptr>
  static_modint(T v) {
    _v = (unsigned int)(v % umod());
  }

  unsigned int val() const { return _v; }

  mint &operator++() {
    _v++;
    if (_v == umod()) _v = 0;
    return *this;
  }
  mint &operator--() {
    if (_v == 0) _v = umod();
    _v--;
    return *this;
  }
  mint operator++(int) {
    mint result = *this;
    ++*this;
    return result;
  }
  mint operator--(int) {
    mint result = *this;
    --*this;
    return result;
  }

  mint &operator+=(const mint &rhs) {
    _v += rhs._v;
    if (_v >= umod()) _v -= umod();
    return *this;
  }
  mint &operator-=(const mint &rhs) {
    _v -= rhs._v;
    if (_v >= umod()) _v += umod();
    return *this;
  }
  mint &operator*=(const mint &rhs) {
    unsigned long long z = _v;
    z *= rhs._v;
    _v = (unsigned int)(z % umod());
    return *this;
  }
  mint &operator/=(const mint &rhs) { return *this = *this * rhs.inv(); }

  mint operator+() const { return *this; }
  mint operator-() const { return mint() - *this; }

  mint pow(long long n) const {
    assert(0 <= n);
    mint x = *this, r = 1;
    while (n) {
      if (n & 1) r *= x;
      x *= x;
      n >>= 1;
    }
    return r;
  }
  mint inv() const {
    if (prime) {
      assert(_v);
      return pow(umod() - 2);
    } else {
      auto eg = internal::inv_gcd(_v, m);
      assert(eg.first == 1);
      return eg.second;
    }
  }

  friend mint operator+(const mint &lhs, const mint &rhs) {
    return mint(lhs) += rhs;
  }
  friend mint operator-(const mint &lhs, const mint &rhs) {
    return mint(lhs) -= rhs;
  }
  friend mint operator*(const mint &lhs, const mint &rhs) {
    return mint(lhs) *= rhs;
  }
  friend mint operator/(const mint &lhs, const mint &rhs) {
    return mint(lhs) /= rhs;
  }
  friend bool operator==(const mint &lhs, const mint &rhs) {
    return lhs._v == rhs._v;
  }
  friend bool operator!=(const mint &lhs, const mint &rhs) {
    return lhs._v != rhs._v;
  }

private:
  unsigned int _v;
  static constexpr unsigned int umod() { return m; }
  static constexpr bool prime = internal::is_prime<m>;
};

template <int id>
struct dynamic_modint : internal::modint_base {
  using mint = dynamic_modint;

public:
  static int mod() { return (int)(bt.umod()); }
  static void set_mod(int m) {
    assert(1 <= m);
    bt = internal::barrett(m);
  }
  static mint raw(int v) {
    mint x;
    x._v = v;
    return x;
  }

  dynamic_modint() : _v(0) {}
  template <class T, internal::is_signed_int_t<T> * = nullptr>
  dynamic_modint(T v) {
    long long x = (long long)(v % (long long)(mod()));
    if (x < 0) x += mod();
    _v = (unsigned int)(x);
  }
  template <class T, internal::is_unsigned_int_t<T> * = nullptr>
  dynamic_modint(T v) {
    _v = (unsigned int)(v % mod());
  }

  unsigned int val() const { return _v; }

  mint &operator++() {
    _v++;
    if (_v == umod()) _v = 0;
    return *this;
  }
  mint &operator--() {
    if (_v == 0) _v = umod();
    _v--;
    return *this;
  }
  mint operator++(int) {
    mint result = *this;
    ++*this;
    return result;
  }
  mint operator--(int) {
    mint result = *this;
    --*this;
    return result;
  }

  mint &operator+=(const mint &rhs) {
    _v += rhs._v;
    if (_v >= umod()) _v -= umod();
    return *this;
  }
  mint &operator-=(const mint &rhs) {
    _v += mod() - rhs._v;
    if (_v >= umod()) _v -= umod();
    return *this;
  }
  mint &operator*=(const mint &rhs) {
    _v = bt.mul(_v, rhs._v);
    return *this;
  }
  mint &operator/=(const mint &rhs) { return *this = *this * rhs.inv(); }

  mint operator+() const { return *this; }
  mint operator-() const { return mint() - *this; }

  mint pow(long long n) const {
    assert(0 <= n);
    mint x = *this, r = 1;
    while (n) {
      if (n & 1) r *= x;
      x *= x;
      n >>= 1;
    }
    return r;
  }
  mint inv() const {
    auto eg = internal::inv_gcd(_v, mod());
    assert(eg.first == 1);
    return eg.second;
  }

  friend mint operator+(const mint &lhs, const mint &rhs) {
    return mint(lhs) += rhs;
  }
  friend mint operator-(const mint &lhs, const mint &rhs) {
    return mint(lhs) -= rhs;
  }
  friend mint operator*(const mint &lhs, const mint &rhs) {
    return mint(lhs) *= rhs;
  }
  friend mint operator/(const mint &lhs, const mint &rhs) {
    return mint(lhs) /= rhs;
  }
  friend bool operator==(const mint &lhs, const mint &rhs) {
    return lhs._v == rhs._v;
  }
  friend bool operator!=(const mint &lhs, const mint &rhs) {
    return lhs._v != rhs._v;
  }

private:
  unsigned int _v;
  static internal::barrett bt;
  static unsigned int umod() { return bt.umod(); }
};
template <int id>
internal::barrett dynamic_modint<id>::bt(998244353);

using modint998244353 = static_modint<998244353>;
using modint1000000007 = static_modint<1000000007>;
using modint = dynamic_modint<-1>;

namespace internal {

template <class T>
using is_static_modint = std::is_base_of<internal::static_modint_base, T>;

template <class T>
using is_static_modint_t = std::enable_if_t<is_static_modint<T>::value>;

template <class>
struct is_dynamic_modint : public std::false_type {};
template <int id>
struct is_dynamic_modint<dynamic_modint<id> > : public std::true_type {};

template <class T>
using is_dynamic_modint_t = std::enable_if_t<is_dynamic_modint<T>::value>;

} // namespace internal

} // namespace atcoder


namespace atcoder {

namespace internal {

template <class mint,
          int g = internal::primitive_root<mint::mod()>,
          internal::is_static_modint_t<mint>* = nullptr>
struct fft_info {
    static constexpr int rank2 = countr_zero_constexpr(mint::mod() - 1);
    std::array<mint, rank2 + 1> root;   // root[i]^(2^i) == 1
    std::array<mint, rank2 + 1> iroot;  // root[i] * iroot[i] == 1

    std::array<mint, std::max(0, rank2 - 2 + 1)> rate2;
    std::array<mint, std::max(0, rank2 - 2 + 1)> irate2;

    std::array<mint, std::max(0, rank2 - 3 + 1)> rate3;
    std::array<mint, std::max(0, rank2 - 3 + 1)> irate3;

    fft_info() {
        root[rank2] = mint(g).pow((mint::mod() - 1) >> rank2);
        iroot[rank2] = root[rank2].inv();
        for (int i = rank2 - 1; i >= 0; i--) {
            root[i] = root[i + 1] * root[i + 1];
            iroot[i] = iroot[i + 1] * iroot[i + 1];
        }

        {
            mint prod = 1, iprod = 1;
            for (int i = 0; i <= rank2 - 2; i++) {
                rate2[i] = root[i + 2] * prod;
                irate2[i] = iroot[i + 2] * iprod;
                prod *= iroot[i + 2];
                iprod *= root[i + 2];
            }
        }
        {
            mint prod = 1, iprod = 1;
            for (int i = 0; i <= rank2 - 3; i++) {
                rate3[i] = root[i + 3] * prod;
                irate3[i] = iroot[i + 3] * iprod;
                prod *= iroot[i + 3];
                iprod *= root[i + 3];
            }
        }
    }
};

template <class mint, internal::is_static_modint_t<mint>* = nullptr>
void butterfly(std::vector<mint>& a) {
    int n = int(a.size());
    int h = internal::countr_zero((unsigned int)n);

    static const fft_info<mint> info;

    int len = 0;  // a[i, i+(n>>len), i+2*(n>>len), ..] is transformed
    while (len < h) {
        if (h - len == 1) {
            int p = 1 << (h - len - 1);
            mint rot = 1;
            for (int s = 0; s < (1 << len); s++) {
                int offset = s << (h - len);
                for (int i = 0; i < p; i++) {
                    auto l = a[i + offset];
                    auto r = a[i + offset + p] * rot;
                    a[i + offset] = l + r;
                    a[i + offset + p] = l - r;
                }
                if (s + 1 != (1 << len))
                    rot *= info.rate2[countr_zero(~(unsigned int)(s))];
            }
            len++;
        } else {
            // 4-base
            int p = 1 << (h - len - 2);
            mint rot = 1, imag = info.root[2];
            for (int s = 0; s < (1 << len); s++) {
                mint rot2 = rot * rot;
                mint rot3 = rot2 * rot;
                int offset = s << (h - len);
                for (int i = 0; i < p; i++) {
                    auto mod2 = 1ULL * mint::mod() * mint::mod();
                    auto a0 = 1ULL * a[i + offset].val();
                    auto a1 = 1ULL * a[i + offset + p].val() * rot.val();
                    auto a2 = 1ULL * a[i + offset + 2 * p].val() * rot2.val();
                    auto a3 = 1ULL * a[i + offset + 3 * p].val() * rot3.val();
                    auto a1na3imag =
                        1ULL * mint(a1 + mod2 - a3).val() * imag.val();
                    auto na2 = mod2 - a2;
                    a[i + offset] = a0 + a2 + a1 + a3;
                    a[i + offset + 1 * p] = a0 + a2 + (2 * mod2 - (a1 + a3));
                    a[i + offset + 2 * p] = a0 + na2 + a1na3imag;
                    a[i + offset + 3 * p] = a0 + na2 + (mod2 - a1na3imag);
                }
                if (s + 1 != (1 << len))
                    rot *= info.rate3[countr_zero(~(unsigned int)(s))];
            }
            len += 2;
        }
    }
}

template <class mint, internal::is_static_modint_t<mint>* = nullptr>
void butterfly_inv(std::vector<mint>& a) {
    int n = int(a.size());
    int h = internal::countr_zero((unsigned int)n);

    static const fft_info<mint> info;

    int len = h;  // a[i, i+(n>>len), i+2*(n>>len), ..] is transformed
    while (len) {
        if (len == 1) {
            int p = 1 << (h - len);
            mint irot = 1;
            for (int s = 0; s < (1 << (len - 1)); s++) {
                int offset = s << (h - len + 1);
                for (int i = 0; i < p; i++) {
                    auto l = a[i + offset];
                    auto r = a[i + offset + p];
                    a[i + offset] = l + r;
                    a[i + offset + p] =
                        (unsigned long long)(mint::mod() + l.val() - r.val()) *
                        irot.val();
                    ;
                }
                if (s + 1 != (1 << (len - 1)))
                    irot *= info.irate2[countr_zero(~(unsigned int)(s))];
            }
            len--;
        } else {
            // 4-base
            int p = 1 << (h - len);
            mint irot = 1, iimag = info.iroot[2];
            for (int s = 0; s < (1 << (len - 2)); s++) {
                mint irot2 = irot * irot;
                mint irot3 = irot2 * irot;
                int offset = s << (h - len + 2);
                for (int i = 0; i < p; i++) {
                    auto a0 = 1ULL * a[i + offset + 0 * p].val();
                    auto a1 = 1ULL * a[i + offset + 1 * p].val();
                    auto a2 = 1ULL * a[i + offset + 2 * p].val();
                    auto a3 = 1ULL * a[i + offset + 3 * p].val();

                    auto a2na3iimag =
                        1ULL *
                        mint((mint::mod() + a2 - a3) * iimag.val()).val();

                    a[i + offset] = a0 + a1 + a2 + a3;
                    a[i + offset + 1 * p] =
                        (a0 + (mint::mod() - a1) + a2na3iimag) * irot.val();
                    a[i + offset + 2 * p] =
                        (a0 + a1 + (mint::mod() - a2) + (mint::mod() - a3)) *
                        irot2.val();
                    a[i + offset + 3 * p] =
                        (a0 + (mint::mod() - a1) + (mint::mod() - a2na3iimag)) *
                        irot3.val();
                }
                if (s + 1 != (1 << (len - 2)))
                    irot *= info.irate3[countr_zero(~(unsigned int)(s))];
            }
            len -= 2;
        }
    }
}

template <class mint, internal::is_static_modint_t<mint>* = nullptr>
std::vector<mint> convolution_naive(const std::vector<mint>& a,
                                    const std::vector<mint>& b) {
    int n = int(a.size()), m = int(b.size());
    std::vector<mint> ans(n + m - 1);
    if (n < m) {
        for (int j = 0; j < m; j++) {
            for (int i = 0; i < n; i++) {
                ans[i + j] += a[i] * b[j];
            }
        }
    } else {
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < m; j++) {
                ans[i + j] += a[i] * b[j];
            }
        }
    }
    return ans;
}

template <class mint, internal::is_static_modint_t<mint>* = nullptr>
std::vector<mint> convolution_fft(std::vector<mint> a, std::vector<mint> b) {
    int n = int(a.size()), m = int(b.size());
    int z = (int)internal::bit_ceil((unsigned int)(n + m - 1));
    a.resize(z);
    internal::butterfly(a);
    b.resize(z);
    internal::butterfly(b);
    for (int i = 0; i < z; i++) {
        a[i] *= b[i];
    }
    internal::butterfly_inv(a);
    a.resize(n + m - 1);
    mint iz = mint(z).inv();
    for (int i = 0; i < n + m - 1; i++) a[i] *= iz;
    return a;
}

}  // namespace internal

template <class mint, internal::is_static_modint_t<mint>* = nullptr>
std::vector<mint> convolution(std::vector<mint>&& a, std::vector<mint>&& b) {
    int n = int(a.size()), m = int(b.size());
    if (!n || !m) return {};

    int z = (int)internal::bit_ceil((unsigned int)(n + m - 1));
    assert((mint::mod() - 1) % z == 0);

    if (std::min(n, m) <= 60) return convolution_naive(a, b);
    return internal::convolution_fft(a, b);
}
template <class mint, internal::is_static_modint_t<mint>* = nullptr>
std::vector<mint> convolution(const std::vector<mint>& a,
                              const std::vector<mint>& b) {
    int n = int(a.size()), m = int(b.size());
    if (!n || !m) return {};

    int z = (int)internal::bit_ceil((unsigned int)(n + m - 1));
    assert((mint::mod() - 1) % z == 0);

    if (std::min(n, m) <= 60) return convolution_naive(a, b);
    return internal::convolution_fft(a, b);
}

template <unsigned int mod = 998244353,
          class T,
          std::enable_if_t<internal::is_integral<T>::value>* = nullptr>
std::vector<T> convolution(const std::vector<T>& a, const std::vector<T>& b) {
    int n = int(a.size()), m = int(b.size());
    if (!n || !m) return {};

    using mint = static_modint<mod>;

    int z = (int)internal::bit_ceil((unsigned int)(n + m - 1));
    assert((mint::mod() - 1) % z == 0);

    std::vector<mint> a2(n), b2(m);
    for (int i = 0; i < n; i++) {
        a2[i] = mint(a[i]);
    }
    for (int i = 0; i < m; i++) {
        b2[i] = mint(b[i]);
    }
    auto c2 = convolution(std::move(a2), std::move(b2));
    std::vector<T> c(n + m - 1);
    for (int i = 0; i < n + m - 1; i++) {
        c[i] = c2[i].val();
    }
    return c;
}

std::vector<long long> convolution_ll(const std::vector<long long>& a,
                                      const std::vector<long long>& b) {
    int n = int(a.size()), m = int(b.size());
    if (!n || !m) return {};

    static constexpr unsigned long long MOD1 = 754974721;  // 2^24
    static constexpr unsigned long long MOD2 = 167772161;  // 2^25
    static constexpr unsigned long long MOD3 = 469762049;  // 2^26
    static constexpr unsigned long long M2M3 = MOD2 * MOD3;
    static constexpr unsigned long long M1M3 = MOD1 * MOD3;
    static constexpr unsigned long long M1M2 = MOD1 * MOD2;
    static constexpr unsigned long long M1M2M3 = MOD1 * MOD2 * MOD3;

    static constexpr unsigned long long i1 =
        internal::inv_gcd(MOD2 * MOD3, MOD1).second;
    static constexpr unsigned long long i2 =
        internal::inv_gcd(MOD1 * MOD3, MOD2).second;
    static constexpr unsigned long long i3 =
        internal::inv_gcd(MOD1 * MOD2, MOD3).second;
        
    static constexpr int MAX_AB_BIT = 24;
    static_assert(MOD1 % (1ull << MAX_AB_BIT) == 1, "MOD1 isn't enough to support an array length of 2^24.");
    static_assert(MOD2 % (1ull << MAX_AB_BIT) == 1, "MOD2 isn't enough to support an array length of 2^24.");
    static_assert(MOD3 % (1ull << MAX_AB_BIT) == 1, "MOD3 isn't enough to support an array length of 2^24.");
    assert(n + m - 1 <= (1 << MAX_AB_BIT));

    auto c1 = convolution<MOD1>(a, b);
    auto c2 = convolution<MOD2>(a, b);
    auto c3 = convolution<MOD3>(a, b);

    std::vector<long long> c(n + m - 1);
    for (int i = 0; i < n + m - 1; i++) {
        unsigned long long x = 0;
        x += (c1[i] * i1) % MOD1 * M2M3;
        x += (c2[i] * i2) % MOD2 * M1M3;
        x += (c3[i] * i3) % MOD3 * M1M2;
        // B = 2^63, -B <= x, r(real value) < B
        // (x, x - M, x - 2M, or x - 3M) = r (mod 2B)
        // r = c1[i] (mod MOD1)
        // focus on MOD1
        // r = x, x - M', x - 2M', x - 3M' (M' = M % 2^64) (mod 2B)
        // r = x,
        //     x - M' + (0 or 2B),
        //     x - 2M' + (0, 2B or 4B),
        //     x - 3M' + (0, 2B, 4B or 6B) (without mod!)
        // (r - x) = 0, (0)
        //           - M' + (0 or 2B), (1)
        //           -2M' + (0 or 2B or 4B), (2)
        //           -3M' + (0 or 2B or 4B or 6B) (3) (mod MOD1)
        // we checked that
        //   ((1) mod MOD1) mod 5 = 2
        //   ((2) mod MOD1) mod 5 = 3
        //   ((3) mod MOD1) mod 5 = 4
        long long diff =
            c1[i] - internal::safe_mod((long long)(x), (long long)(MOD1));
        if (diff < 0) diff += MOD1;
        static constexpr unsigned long long offset[5] = {
            0, 0, M1M2M3, 2 * M1M2M3, 3 * M1M2M3};
        x -= offset[diff % 5];
        c[i] = x;
    }

    return c;
}

}  // namespace atcoder



namespace poly {

using Mint = atcoder::modint998244353;
using Poly = std::vector<Mint>;

Poly add(Poly f, Poly g) {
    if (f.size() < g.size()) {
        std::swap(f, g);
    }
    for (int i = 0; i < (int)g.size(); ++i) {
        f[i] += g[i];
    }
    return f;
}

Poly sub(Poly f, Poly g) {
    if (f.size() < g.size()) {
        std::swap(f, g);
    }
    for (int i = 0; i < (int)g.size(); ++i) {
        f[i] -= g[i];
    }
    return f;
}

Poly mul(const Poly &f, const Poly &g) {
    return atcoder::convolution(f, g);
}

void dft(Poly &f) {
    atcoder::internal::butterfly(f);
}

void idft(Poly &f) {
    atcoder::internal::butterfly_inv(f);
    Mint inv = Mint::raw(f.size()).inv();
    for (Mint &cf : f) {
        cf *= inv;
    }
}

} // namespace poly
// ============

namespace poly {

Poly fps_inv(const Poly &f, int sz = -1) {
    assert(!f.empty() && f[0] != Mint());
    if (sz == -1) {
        sz = (int)f.size();
    }
    assert(sz >= 0);
    Poly g(1, f[0].inv());
    while ((int)g.size() < sz) {
        Poly fg;
        if (2 * g.size() <= f.size()) {
            fg = Poly(f.begin(), f.begin() + 2 * g.size());
        } else {
            fg = f;
            fg.resize(2 * g.size());
        }
        dft(fg);
        Poly dft_g = g;
        dft_g.resize(2 * g.size());
        dft(dft_g);
        for (int i = 0; i < (int)dft_g.size(); ++i) {
            fg[i] *= dft_g[i];
        }
        idft(fg);
        std::fill(fg.begin(), fg.begin() + g.size(), Mint());
        dft(fg);
        for (int i = 0; i < (int)dft_g.size(); ++i) {
            fg[i] *= dft_g[i];
        }
        idft(fg);
        g.resize(2 * g.size());
        for (int i = (int)g.size() / 2; i < (int)g.size(); ++i) {
            g[i] = -fg[i];
        }
    }
    g.resize(sz);
    return g;
}

} // namespace poly
// ============

namespace poly {

std::vector<Mint> monomial_to_newton(int n, Poly f, std::vector<Mint> p) {
    assert(n == (int)f.size() && n == (int)p.size());
    int s = 1;
    while (s < n) {
        s *= 2;
    }
    f.resize(s, Mint());
    p.resize(s, Mint());
    std::vector<Poly> prod(2 * s);
    for (int i = 0; i < s; ++i) {
        prod[s + i].resize(2);
        prod[s + i][0] = -p[i];
        prod[s + i][1] = Mint(1);
    }
    for (int i = s - 1; i > 0; --i) {
        prod[i] = mul(prod[2 * i], prod[2 * i + 1]);
    }
    std::reverse(f.begin(), f.end());
    Poly pr = prod[1];
    std::reverse(pr.begin(), pr.end());
    Poly g = mul(f, fps_inv(pr, s));
    g.resize(s);
    std::reverse(g.begin(), g.end());
    std::vector<Poly> h(2 * s);
    h[1] = g;
    for (int i = 1; i < s; ++i) {
        int sz = (int)prod[2 * i + 1].size() - 1;
        Poly p = mul(h[i], prod[2 * i + 1]);
        h[2 * i] = Poly(p.begin() + sz, p.begin() + 2 * sz);
        h[2 * i + 1] = Poly(h[i].begin() + sz, h[i].end());
    }
    std::vector<Mint> ans(s);
    for (int i = 0; i < s; ++i) {
        ans[i] = h[s + i][0];
    }
    ans.resize(n);
    return ans;
}

} // namespace poly

struct Solver {
  int n;
  poly::Poly f, p, b;

  Solver(const std::vector<i64>& a, const std::vector<i64>& pp) : n(int(a.size())), f(n), p(n) {
    for (int i = 0; i < n; ++i) f[i] = poly::Mint::raw((unsigned)a[i]), p[i] = poly::Mint::raw((unsigned)pp[i]);
  }

  void run() {
    if (n != 0) b = poly::monomial_to_newton(n, f, p);
  }

  std::vector<i64> answer() const {
    std::vector<i64> out(n);
    for (int i = 0; i < n; ++i) out[i] = b[i].val();
    return out;
  }
};

#endif
