#pragma once
// Division of Polynomials の Library Checker の最速。
//
// https://judge.yosupo.jp/submission/409561 (Aiyiyi、cpp、ケースの最大 12 ms、35 ケース) の写し。
// 方式: d = m - 1、F = rev(f)、G = rev(g) として rev(q) = F / G mod x^k を求める。
// 商をブロック長 s のブロックに分け、費用模型 (kTransformNs など) で s と余りの求め方
// (学校式、巡回積、分割、tail の積) を選ぶ。d < s のとき残余は前のブロックの末尾 d 項との
// 巡回積 (tails)、そうでないときは G の窓 W_t の変換を貯めて使う。長さ k d が 4096 以下なら
// 学校式。x86-64 の AVX2 を使う。
// 変えた所:
//   - 入出力 (同梱の io と fields) を外し、base.cpp の Solver の口にした。入力の変換は
//     構築子、計算は run() に置く。
//   - 元の solve() と同じく、入力 f、g と出力 q、r を入力用の Arena に取り、計算の scratch を
//     別の Arena (divide_words) に取る。
//   - 根の表と Shoup の商の表を作る Transform の構築は、元の solve() と同じく run() の中で行う。
//   - 余り r の末尾の 0 を削った長さ v は、元の solve() と同じく run() の終わりで数える。
//   - x86 以外と SIMDe のビルドではこの枝を組めないので、#else に sol/correct.cpp の写しを置いた
//     (NTT の FormalPowerSeries の商と余り)。arm でも答えは同じ。

#if (defined(__x86_64__) || defined(__i386__)) && !defined(USE_SIMDE)
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <immintrin.h>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <sys/mman.h>
#include <type_traits>
#include <utility>
#include <vector>

// lib/poly/division.hpp
// Division with remainder of polynomials modulo 998244353: f = q g + r with deg r < deg g.
// x86-64 with AVX2. Design: lib/poly/notes.md (Division).
//
//   poly::Arena arena(poly::divide_words(n, m));
//   poly::divide(arena, f, g, q, r);  // f: n coefficients, g: m >= 1 with g[m - 1] != 0,
//                                     // q: quotient_size(n, m), r: remainder_size(n, m)
//
// With d = m - 1, k = n - d, F = rev(f) and G = rev(g) (G[0] = g[d]): rev(q) = F / G mod x^k and
// rev(r) = (F - G rev(q))[k, n).
// - Quotient in blocks of s coefficients, F padded in front to a multiple of s: with
//   h = 1 / G mod x^s, Q_j = h R_j mod x^s for the residual R_j = (F - G Q)[js, js + s) of the
//   blocks before. If d < s, R_j is F's block minus (G T)[d, 2d) in its first d coefficients, T
//   the last d coefficients of Q_(j-1): a cyclic product of length >= 2d ("tails"). Else
//   R_j = F_j - sum_t (W_t Q_(j-t))[s, 2s) over the windows W_t = G[(t-1)s, (t+1)s), from stored
//   transforms of length 2s (as log.hpp's blocks).
// - Remainder: r = f - q g mod x^d. The coefficients of q g past d are f's, so q g mod (x^L - 1)
//   for any L >= d gives it; for L < d < 2L, (q g)[L, d) comes from a middle product with the
//   same transform of q. With tails, rev(r) = (F - G Q)[k, n) is one more tail product. For a
//   short quotient, directly.
// - s and the remainder's method minimize a cost model of the transforms.

#include <immintrin.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>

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

namespace poly {

// Coefficients of the quotient and of the remainder of f (n coefficients) by g (m >= 1).
inline std::size_t quotient_size(std::size_t n, std::size_t m) { return n >= m ? n - m + 1 : 0; }
inline std::size_t remainder_size(std::size_t n, std::size_t m) { return std::min(n, m - 1); }

namespace detail {

// Window products per residual: InverseProductSumBottom<K> for K up to this.
inline constexpr std::size_t kDivisionTerms = 8;

// Long division when k d is at most this.
inline constexpr std::size_t kLongDivision = std::size_t(1) << 12;

// The remainder may be computed directly for quotients of up to this many coefficients.
inline constexpr std::size_t kDirectRemainder = 64;

// Cost model, ns per coefficient on lc-amd: a forward or inverse transform of length 2^lg, a leaf
// product, a term of the direct remainder, a word of a fold.
inline constexpr std::array<double, 26> kTransformNs = {0,    0,    0,    0,    0,    0,    0.45, 0.48, 0.51,
                                                        0.55, 0.6,  0.65, 0.7,  0.76, 0.81, 0.88, 0.95, 1.02,
                                                        1.09, 1.17, 1.23, 1.3,  1.37, 1.44, 1.51, 1.58};
inline constexpr double kLeafProductNs = 0.92, kDirectTermNs = 0.04, kFoldNs = 0.25;

inline std::size_t transform_length(std::size_t n) { return std::max<std::size_t>(64, std::bit_ceil(n)); }

inline double transform_ns(std::size_t len) { return kTransformNs[std::countr_zero(len)] * double(len); }
inline double cyclic_ns(std::size_t len) { return 2 * transform_ns(len) + kLeafProductNs * double(len); }

// inverse() of n coefficients.
inline double inverse_ns(std::size_t n) {
    double ns = 0;
    for (std::size_t k = kInverseBase; k < n; k *= 2) ns += transform_ns(2 * k) + 2 * cyclic_ns(2 * k);
    return ns;
}

// The quotient's k coefficients in `blocks` blocks of s after pad zeros, transforms of length 2s.
// tails (d < s): residuals from Q_(j-1)'s last d coefficients by cyclic products of length tail;
// else from `windows` stored window transforms W_t.
struct QuotientPlan {
    std::size_t s = 0, blocks = 0, pad = 0, windows = 0, tail = 0;
    bool tails = false;
    double ns = std::numeric_limits<double>::infinity();

    QuotientPlan() = default;

    QuotientPlan(std::size_t k, std::size_t d, std::size_t block)
        : s(block), blocks((k + block - 1) / block), pad(blocks * block - k), tail(transform_length(2 * d)),
          tails(d < block) {
        const std::size_t len = 2 * s;
        ns = inverse_ns(precision(k)) + transform_ns(len) + double(blocks) * cyclic_ns(len);
        if (blocks == 1) return;
        if (tails) {
            ns += transform_ns(tail) + double(blocks - 1) * cyclic_ns(tail);
            return;
        }
        const std::size_t reach = d / s + 1;  // nonzero windows
        windows = std::min(reach, blocks - 1);
        if (windows > kDivisionTerms) {
            ns = std::numeric_limits<double>::infinity();
            return;
        }
        double terms = 0;
        for (std::size_t j = 1; j < blocks; ++j) terms += double(std::min(j, reach));
        ns += double(windows + 2 * (blocks - 1)) * transform_ns(len) + terms * kLeafProductNs * double(len);
    }

    // Coefficients of h: one block needs k only.
    std::size_t precision(std::size_t k) const { return blocks == 1 ? k : s; }
};

// The remainder: directly (k <= kDirectRemainder); from q g mod (x^L - 1) for L >= d (kWrap);
// for d = L + e with 0 < e <= L - k + 1, from q g mod (x^L - 1) and (q g)[L, d) by a middle
// product, both with the transform of q of length L (kSplit); with tails, rev(r) =
// (F - G Q)[k, n) from one more tail product (kTail).
enum class Remainder { kDirect, kWrap, kSplit, kTail };

struct RemainderPlan {
    Remainder method;
    std::size_t length = 0;  // of kWrap's and kSplit's transforms
    double ns = std::numeric_limits<double>::infinity();

    RemainderPlan(Remainder how, std::size_t n, std::size_t k, std::size_t d, const QuotientPlan& quotient) : method(how) {
        const std::size_t wrap = transform_length(d);
        switch (how) {
            case Remainder::kDirect:
                if (k <= kDirectRemainder) ns = double(k) * double(d) * kDirectTermNs;
                break;
            case Remainder::kWrap:
                length = wrap;
                ns = cyclic_ns(length) + transform_ns(length) + double(n + k) * kFoldNs;
                break;
            case Remainder::kSplit:
                length = wrap / 2;
                if (length >= 64 && d > length && k + (d - length) <= length + 1)
                    ns = transform_ns(length) + 2 * cyclic_ns(length) + double(n + d) * kFoldNs;
                break;
            case Remainder::kTail:  // T(G) for the tails is there if blocks > 1
                if (!quotient.tails) break;
                ns = (quotient.blocks == 1 ? transform_ns(quotient.tail) : 0) + cyclic_ns(quotient.tail) + double(d) * kFoldNs;
                break;
        }
    }

    std::size_t buffers() const { return method == Remainder::kWrap ? 2 : method == Remainder::kSplit ? 3 : 0; }
};

// The cheapest plan for n and m >= 1 with n >= m, or a given one (tests).
struct DivisionPlan {
    std::size_t n, m, k, d;
    bool long_division;
    QuotientPlan quotient;
    RemainderPlan remainder;
    int lg = Transform::kMinLog;

    DivisionPlan(std::size_t n_, std::size_t m_)
        : n(n_), m(m_), k(quotient_size(n_, m_)), d(m_ - 1), long_division(k * d <= kLongDivision),
          remainder(Remainder::kWrap, n, k, d, quotient) {
        if (long_division) return;
        double best = std::numeric_limits<double>::infinity();
        for (std::size_t s = 32;; s *= 2) {  // up to one block
            const QuotientPlan p(k, d, s);
            for (Remainder how : {Remainder::kDirect, Remainder::kWrap, Remainder::kSplit, Remainder::kTail}) {
                const RemainderPlan r(how, n, k, d, p);
                if (p.ns + r.ns < best) best = p.ns + r.ns, quotient = p, remainder = r;
            }
            if (s >= k || 4 * s > (std::size_t(1) << Transform::kMaxLog)) break;
        }
        set_log();
    }

    // Blocks of s and a given remainder method.
    DivisionPlan(std::size_t n_, std::size_t m_, std::size_t s, Remainder how)
        : n(n_), m(m_), k(quotient_size(n_, m_)), d(m_ - 1), long_division(false), quotient(k, d, s),
          remainder(how, n, k, d, quotient) {
        set_log();
    }

    // Whether tail products run (and the transform of G for them is computed).
    bool tails() const { return quotient.tails && (quotient.blocks > 1 || remainder.method == Remainder::kTail); }

    void set_log() { lg = std::countr_zero(std::max({2 * quotient.s, tails() ? quotient.tail : 0, remainder.length})); }

    // Coefficients of G read: by the inverse, the windows, the tails.
    std::size_t divisor() const {
        const QuotientPlan& p = quotient;
        return tails() ? m : std::min(m, std::max(p.precision(k), (p.windows + 1) * p.s));
    }

    // Scratch words of the quotient: G, T(h), then the inverse's scratch or (later) the blocks
    // and the tails' transforms or the windows.
    std::size_t quotient_words() const {
        const QuotientPlan& p = quotient;
        const std::size_t len = 2 * p.s;
        std::size_t later = Arena::footprint(p.blocks * p.s + p.s);
        if (tails()) later += 2 * Arena::footprint(p.tail);
        if (p.windows) later += (2 * p.windows + 1) * Arena::footprint(len);
        return Arena::footprint(divisor()) + Arena::footprint(len) + std::max(inverse_scratch(p.precision(k)), later);
    }

    // Scratch words: the quotient's, then the remainder's in the same place.
    std::size_t scratch() const { return std::max(quotient_words(), remainder.buffers() * Arena::footprint(remainder.length)); }

    // Arena words of divide().
    std::size_t words() const {
        return long_division ? Arena::footprint(n) : Transform::words(lg) + Arena::footprint(scratch());
    }
};

// Consecutive spans of a scratch span, each placed as Arena::take places them.
class Bump {
public:
    explicit Bump(std::span<std::uint32_t> memory) : memory_(memory) {}

    std::span<std::uint32_t> take(std::size_t n) {
        const std::span<std::uint32_t> s = memory_.subspan(used_, n);
        used_ += Arena::footprint(n);
        return s;
    }

    std::span<std::uint32_t> rest() const { return memory_.subspan(used_); }

private:
    std::span<std::uint32_t> memory_;
    std::size_t used_ = 0;
};

// 64-bit lanes s < 2^32 P (even lanes from even, odd from odd) -> s / 2^32 mod P in [0, 2P).
inline Vec montgomery_reduce(Vec even, Vec odd) {
    const Vec ni = broadcast(ntt::kernels::kNI), p = broadcast(kP);
    even = _mm256_add_epi64(even, _mm256_mul_epu32(_mm256_mul_epu32(even, ni), p));
    odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_mul_epu32(odd, ni), p));
    return _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xAA);
}

inline Vec load_any(const std::uint32_t* p) { return _mm256_loadu_si256(reinterpret_cast<const Vec*>(p)); }
inline void store_any(std::uint32_t* p, Vec x) { _mm256_storeu_si256(reinterpret_cast<Vec*>(p), x); }
inline Vec reversed(Vec x) { return _mm256_permutevar8x32_epi32(x, _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0)); }

// out[i] = a[i] - b[i] mod P for i < count, canonical inputs.
inline void subtract(const std::uint32_t* a, const std::uint32_t* b, std::uint32_t* out, std::size_t count) {
    std::size_t i = 0;
    for (; i + 8 <= count; i += 8) store_any(out + i, difference(load_any(a + i), load_any(b + i)));
    for (; i < count; ++i) out[i] = (a[i] + kP - b[i]) % kP;
}

// out[i] = a[top - i] - sub[i] mod P for i < count (no subtraction if sub is null), where
// a[p] = 0 outside [0, a.size()). Canonical inputs.
inline void reverse_difference(std::span<const std::uint32_t> a, std::ptrdiff_t top, std::uint32_t* out, std::size_t count,
                               const std::uint32_t* sub = nullptr) {
    const std::ptrdiff_t size = std::ptrdiff_t(a.size());
    const auto value = [&](std::size_t i) {
        const std::ptrdiff_t p = top - std::ptrdiff_t(i);
        const std::uint32_t x = p >= 0 && p < size ? a[std::size_t(p)] : 0;
        return sub ? (x + kP - sub[i]) % kP : x;
    };
    std::size_t i = top >= size ? std::min(count, std::size_t(top - size + 1)) : 0;  // a[top - i] = 0 below i
    if (sub) {
        for (std::size_t j = 0; j < i; ++j) out[j] = value(j);
    } else {
        std::fill_n(out, i, 0);
    }
    for (; i + 8 <= count && top - std::ptrdiff_t(i) >= 7; i += 8) {
        const Vec x = reversed(load_any(a.data() + (top - std::ptrdiff_t(i) - 7)));
        store_any(out + i, sub ? difference(x, load_any(sub + i)) : x);
    }
    for (; i < count; ++i) out[i] = value(i);
}

// out[j] = sum over t of a[j + t out.size()] mod P.
inline void fold(std::span<const std::uint32_t> a, std::span<std::uint32_t> out) {
    const std::size_t len = out.size();
    std::fill(out.begin(), out.end(), 0);
    for (std::size_t from = 0; from < a.size(); from += len) {
        const std::size_t count = std::min(len, a.size() - from), full = count / 8 * 8;
        const std::uint32_t* x = a.data() + from;
        for (std::size_t j = 0; j < full; j += 8) {
            store(out.data() + j, reduce(add(load(out.data() + j), load_any(x + j)), kP));
        }
        for (std::size_t j = full; j < count; ++j) out[j] = (out[j] + x[j]) % kP;
    }
}

// Long division: q and r from f and g, rest: n words of scratch.
inline void long_division(std::span<const std::uint32_t> f, std::span<const std::uint32_t> g, std::span<std::uint32_t> q,
                          std::span<std::uint32_t> r, std::span<std::uint32_t> rest) {
    using ntt::detail::multiply_mod;
    const std::size_t d = g.size() - 1;
    std::copy(f.begin(), f.end(), rest.begin());
    const std::uint32_t lead = ntt::detail::power(g[d], kP - 2);
    for (std::size_t i = q.size(); i-- > 0;) {
        const std::uint32_t c = multiply_mod(rest[i + d], lead);
        q[i] = c;
        for (std::size_t t = 0; t < d; ++t) rest[i + t] = (rest[i + t] + kP - multiply_mod(c, g[t])) % kP;
    }
    std::copy_n(rest.begin(), r.size(), r.begin());
}

// r[j] = f[j] - sum_i q[i] g[j - i] for j < d = r.size() and k = q.size() <= kDirectRemainder.
// Terms in groups of 4 (4 P^2 < 2^32 P), q times 2^32 for the Montgomery reduction.
inline void remainder_direct(std::span<const std::uint32_t> f, std::span<const std::uint32_t> g,
                             std::span<const std::uint32_t> q, std::span<std::uint32_t> r) {
    const std::size_t d = r.size(), k = q.size();
    Vec factor[kDirectRemainder];
    for (std::size_t i = 0; i < k; ++i) factor[i] = _mm256_set1_epi64x(std::int64_t((std::uint64_t(q[i]) << 32) % kP));
    const auto scalar = [&](std::size_t j) {
        std::uint64_t sum = 0;
        for (std::size_t i = 0; i <= std::min(j, k - 1); ++i) sum = (sum + std::uint64_t(q[i]) * g[j - i]) % kP;
        r[j] = std::uint32_t((f[j] + kP - sum) % kP);
    };
    std::size_t j = 0;
    for (; j < std::min(d, k); ++j) scalar(j);
    for (; j + 8 <= d; j += 8) {  // g[j - i + 7] <= g[d - 1]
        Vec total = load_any(f.data() + j);  // in [0, 2P)
        for (std::size_t i = 0; i < k; i += 4) {
            Vec even = _mm256_setzero_si256(), odd = _mm256_setzero_si256();
            for (std::size_t t = i; t < std::min(k, i + 4); ++t) {
                const Vec x = load_any(g.data() + (j - t));
                even = _mm256_add_epi64(even, _mm256_mul_epu32(x, factor[t]));
                odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_srli_epi64(x, 32), factor[t]));
            }
            total = reduce(_mm256_sub_epi32(add(total, broadcast(2 * kP)), montgomery_reduce(even, odd)), 2 * kP);
        }
        store_any(r.data() + j, reduce(total, kP));
    }
    for (; j < d; ++j) scalar(j);
}

// r = f - q g mod x^d from c = q g mod (x^L - 1), L = a.size() = b.size() >= d: for j < d,
// c[j] = (q g)[j] + f[j + L] + f[j + 2L] + ...
inline void remainder_wrap(const Transform& t, std::span<const std::uint32_t> f, std::span<const std::uint32_t> g,
                           std::span<const std::uint32_t> q, std::span<std::uint32_t> r, std::span<std::uint32_t> a,
                           std::span<std::uint32_t> b) {
    const std::size_t len = a.size();
    if (q.size() <= len) {
        t.forward(q, 0, a);
    } else {
        fold(q, a);
        t.forward(a);
    }
    std::span<const std::uint32_t> gl = g;
    if (g.size() > len) {  // g.size() = len + 1
        std::copy_n(g.begin(), len, b.begin());
        b[0] = (b[0] + g[len]) % kP;
        gl = b;
    }
    t.cyclic_product(gl, 0, b, a);
    fold(f, a);
    subtract(a.data(), b.data(), r.data(), r.size());
}

// The same for d = L + e, L = a.size(), 0 < e and k + e <= L + 1 (k = q.size()): with
// c = q g mod (x^L - 1), for j < L
//   r[j] = (f[j] + f[j + L] + ...) - c[j] - (j < e ? r[L + j] : 0),
// and r[L + i] = f[L + i] - (q g)[L + i], the coefficients [k - 1, k - 1 + e) of q g[L - k + 1, d)
// (exact mod x^L - 1).
inline void remainder_split(const Transform& t, std::span<const std::uint32_t> f, std::span<const std::uint32_t> g,
                            std::span<const std::uint32_t> q, std::span<std::uint32_t> r, std::span<std::uint32_t> a,
                            std::span<std::uint32_t> b, std::span<std::uint32_t> c) {
    const std::size_t len = a.size(), k = q.size(), e = r.size() - len;
    t.forward(q, 0, a);
    t.cyclic_product(g.subspan(len + 1 - k, k + e - 1), 0, c, a);
    subtract(f.data() + len, c.data() + (k - 1), r.data() + len, e);
    fold(g, b);
    t.cyclic_product(b, a);
    fold(f, c);
    subtract(c.data(), b.data(), r.data(), len);
    subtract(r.data(), r.data() + len, r.data(), e);
}

// out = the upper half of sum_k a_k b_k mod (x^n - 1), K <= kDivisionTerms pairs of transforms.
template <std::size_t K>
void residual_sum(const Transform& t, std::span<const Transform::Pair> pairs, std::span<std::uint32_t> out) {
    InverseProductSumBottom<K> bottom{};
    for (std::size_t i = 0; i < K; ++i)
        bottom.terms[i] = {{t.roots(), t.inverse_roots(), pairs[i].b.data()}, pairs[i].a.data()};
    t.inverse_with(bottom, out, Half::kUpper);
}

inline void residual_sum(const Transform& t, std::span<const Transform::Pair> pairs, std::span<std::uint32_t> out) {
    switch (pairs.size()) {
        case 1:
        case 2:
        case 3: return t.inverse_product_sum(pairs, out, Half::kUpper);
        case 4: return residual_sum<4>(t, pairs, out);
        case 5: return residual_sum<5>(t, pairs, out);
        case 6: return residual_sum<6>(t, pairs, out);
        case 7: return residual_sum<7>(t, pairs, out);
        case 8: return residual_sum<8>(t, pairs, out);
        default: std::abort();
    }
}

// out[j] = a[j] - b[count - 1 - j] mod P for j < count, canonical inputs.
inline void subtract_reversed(const std::uint32_t* a, const std::uint32_t* b, std::uint32_t* out, std::size_t count) {
    std::size_t j = 0;
    for (; j + 8 <= count; j += 8) store_any(out + j, difference(load_any(a + j), reversed(load_any(b + count - 8 - j))));
    for (; j < count; ++j) out[j] = (a[j] + kP - b[count - 1 - j]) % kP;
}

// q from Q = x^pad F / G mod x^(blocks s), F = rev(f), block by block (q = rev(Q) without the
// pad); with kTail also r. scratch: plan.quotient_words() words.
inline void divide_blocks(const Transform& t, const DivisionPlan& plan, std::span<const std::uint32_t> f,
                          std::span<const std::uint32_t> g, std::span<std::uint32_t> q, std::span<std::uint32_t> r,
                          std::span<std::uint32_t> scratch) {
    const QuotientPlan& p = plan.quotient;
    const std::size_t k = q.size(), s = p.s, len = 2 * s, d = plan.d;
    const std::ptrdiff_t top = std::ptrdiff_t(f.size() - 1 + p.pad);  // F_j[i] = f[top - js - i]
    Bump bump(scratch);
    const std::span<std::uint32_t> G = bump.take(plan.divisor()), ht = bump.take(len);
    std::reverse_copy(g.end() - std::ptrdiff_t(G.size()), g.end(), G.begin());
    const std::size_t precision = p.precision(k);
    inverse(t, G.first(std::min(G.size(), precision)), ht.first(precision), bump.rest());
    t.forward(ht.first(precision), 0, ht);

    const std::span<std::uint32_t> qs = bump.take(p.blocks * s + s);
    std::span<std::uint32_t> gt, mp, work;
    std::array<std::span<std::uint32_t>, kDivisionTerms> windows{}, ring{};
    if (plan.tails()) {
        gt = bump.take(p.tail), mp = bump.take(p.tail);
        t.forward(G, 0, gt);
    }
    if (p.windows) {
        work = bump.take(len);
        for (std::size_t i = 0; i < p.windows; ++i) {
            windows[i] = bump.take(len), ring[i] = bump.take(len);
            t.forward(G.subspan(i * s, std::min(len, G.size() - i * s)), 0, windows[i]);
        }
    }
    // (G T)[d, 2d) for the last d coefficients T of block j - 1, at the top of mp: x^(tail - 2d) T G
    // has degree < tail.
    const auto tail_product = [&](std::size_t j) {
        t.cyclic_product(qs.subspan(j * s - d, d), p.tail - 2 * d, mp, gt, Half::kUpper);
        return mp.data() + (p.tail - d);
    };
    for (std::size_t j = 0; j < p.blocks; ++j) {
        std::uint32_t* const block = qs.data() + j * s;
        const std::ptrdiff_t from = top - std::ptrdiff_t(j * s);
        if (j == 0) {
            reverse_difference(f, from, block, s);
        } else if (p.tails) {
            reverse_difference(f, from, block, d, tail_product(j));
            reverse_difference(f, from - std::ptrdiff_t(d), block + d, s - d);
        } else {
            const std::size_t terms = std::min(j, d / s + 1);
            std::array<Transform::Pair, kDivisionTerms> pairs;
            for (std::size_t i = 0; i < terms; ++i) pairs[i] = {windows[i], ring[(j - 1 - i) % p.windows]};
            residual_sum(t, std::span<const Transform::Pair>(pairs.data(), terms), work);
            reverse_difference(f, from, block, s, work.data() + s);
        }
        t.cyclic_product(qs.subspan(j * s, s), 0, qs.subspan(j * s, len), ht, Half::kLower);
        if (p.windows && j + 1 < p.blocks) t.forward(qs.subspan(j * s, s), 0, ring[j % p.windows]);
        // q[i] = Q[blocks s - 1 - i]: block j, without its pad, is q[(blocks - 1 - j) s, ...)
        reverse_difference(qs.first((j + 1) * s), std::ptrdiff_t((j + 1) * s - 1), q.data() + (p.blocks - 1 - j) * s,
                           j == 0 ? s - p.pad : s);
    }
    // rev(r) = (F - G Q)[blocks s, blocks s + d) and F[blocks s + i] = f[d - 1 - i]
    if (plan.remainder.method == Remainder::kTail) subtract_reversed(f.data(), tail_product(p.blocks), r.data(), d);
}

inline void divide(Arena& arena, const DivisionPlan& plan, std::span<const std::uint32_t> f, std::span<const std::uint32_t> g,
                   std::span<std::uint32_t> q, std::span<std::uint32_t> r) {
    if (plan.long_division) return long_division(f, g, q, r, arena.take(f.size()));
    const Transform t(arena, plan.lg);
    const std::span<std::uint32_t> scratch = arena.take(plan.scratch());
    divide_blocks(t, plan, f, g, q, r, scratch);
    Bump bump(scratch);
    const std::size_t len = plan.remainder.length;
    switch (plan.remainder.method) {
        case Remainder::kDirect: return remainder_direct(f, g, q, r);
        case Remainder::kWrap: return remainder_wrap(t, f, g, q, r, bump.take(len), bump.take(len));
        case Remainder::kSplit: return remainder_split(t, f, g, q, r, bump.take(len), bump.take(len), bump.take(len));
        case Remainder::kTail: return;
    }
}

}  // namespace detail

// Arena words divide() takes for n coefficients of f and m of g.
inline std::size_t divide_words(std::size_t n, std::size_t m) { return detail::DivisionPlan(n, m).words(); }

// q, r with f = q g + r and deg r < d = m - 1, for f of n = f.size() coefficients and g of
// m = g.size() >= 1, g[m - 1] != 0, all canonical. q: quotient_size(n, m) words (n - d if n > d,
// else 0); r: remainder_size(n, m) words (min(n, d); r = f if n <= d). None may overlap.
// arena: divide_words(n, m) words.
inline void divide(Arena& arena, std::span<const std::uint32_t> f, std::span<const std::uint32_t> g,
                   std::span<std::uint32_t> q, std::span<std::uint32_t> r) {
    const detail::DivisionPlan plan(f.size(), g.size());
    if (plan.k == 0) {
        std::copy(f.begin(), f.end(), r.begin());
        return;
    }
    detail::divide(arena, plan, f, g, q, r);
}

}  // namespace poly


struct Solver {
  std::size_t n, m, k, size;
  std::unique_ptr<poly::Arena> input;
  std::span<std::uint32_t> f, g, q, r;
  std::unique_ptr<poly::Arena> arena;
  std::size_t v = 0;

  Solver(const std::vector<i64>& a, const std::vector<i64>& b) : n(a.size()), m(b.size()) {
    k = poly::quotient_size(n, m);
    size = poly::remainder_size(n, m);
    input = std::make_unique<poly::Arena>(poly::Arena::footprint(n) + poly::Arena::footprint(m) +
                                          poly::Arena::footprint(k) + poly::Arena::footprint(size));
    f = input->take(n), g = input->take(m), q = input->take(k), r = input->take(size);
    for (std::size_t i = 0; i < n; ++i) f[i] = std::uint32_t(a[i]);
    for (std::size_t i = 0; i < m; ++i) g[i] = std::uint32_t(b[i]);
  }

  void run() {
    arena = std::make_unique<poly::Arena>(poly::divide_words(n, m));
    poly::divide(*arena, f, g, q, r);
    v = size;  // deg r + 1
    while (v > 0 && r[v - 1] == 0) --v;
  }

  std::vector<i64> quotient() const { return conv(q); }
  std::vector<i64> remainder() const { return conv(r.first(v)); }

 private:
  static std::vector<i64> conv(std::span<const std::uint32_t> s) {
    std::vector<i64> w(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) w[i] = s[i];
    return w;
  }
};

#else  // sol/correct.cpp の写し (非 x86)
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace std;

template <uint32_t mod>
struct LazyMontgomeryModInt {
  using mint = LazyMontgomeryModInt;
  using i32 = int32_t;
  using u32 = uint32_t;
  using u64 = uint64_t;

  static constexpr u32 get_r() {
    u32 ret = mod;
    for (i32 i = 0; i < 4; ++i) ret *= 2 - mod * ret;
    return ret;
  }

  static constexpr u32 r = get_r();
  static constexpr u32 n2 = -u64(mod) % mod;
  static_assert(r * mod == 1, "invalid, r * mod != 1");
  static_assert(mod < (1 << 30), "invalid, mod >= 2 ^ 30");
  static_assert((mod & 1) == 1, "invalid, mod % 2 == 0");

  u32 a;

  constexpr LazyMontgomeryModInt() : a(0) {}
  constexpr LazyMontgomeryModInt(const int64_t &b)
      : a(reduce(u64(b % mod + mod) * n2)){};

  static constexpr u32 reduce(const u64 &b) {
    return (b + u64(u32(b) * u32(-r)) * mod) >> 32;
  }

  constexpr mint &operator+=(const mint &b) {
    if (i32(a += b.a - 2 * mod) < 0) a += 2 * mod;
    return *this;
  }

  constexpr mint &operator-=(const mint &b) {
    if (i32(a -= b.a) < 0) a += 2 * mod;
    return *this;
  }

  constexpr mint &operator*=(const mint &b) {
    a = reduce(u64(a) * b.a);
    return *this;
  }

  constexpr mint &operator/=(const mint &b) {
    *this *= b.inverse();
    return *this;
  }

  constexpr mint operator+(const mint &b) const { return mint(*this) += b; }
  constexpr mint operator-(const mint &b) const { return mint(*this) -= b; }
  constexpr mint operator*(const mint &b) const { return mint(*this) *= b; }
  constexpr mint operator/(const mint &b) const { return mint(*this) /= b; }
  constexpr bool operator==(const mint &b) const {
    return (a >= mod ? a - mod : a) == (b.a >= mod ? b.a - mod : b.a);
  }
  constexpr bool operator!=(const mint &b) const {
    return (a >= mod ? a - mod : a) != (b.a >= mod ? b.a - mod : b.a);
  }
  constexpr mint operator-() const { return mint() - mint(*this); }

  constexpr mint pow(u64 n) const {
    mint ret(1), mul(*this);
    while (n > 0) {
      if (n & 1) ret *= mul;
      mul *= mul;
      n >>= 1;
    }
    return ret;
  }

  constexpr mint inverse() const { return pow(mod - 2); }

  friend ostream &operator<<(ostream &os, const mint &b) {
    return os << b.get();
  }

  friend istream &operator>>(istream &is, mint &b) {
    int64_t t;
    is >> t;
    b = LazyMontgomeryModInt<mod>(t);
    return (is);
  }

  constexpr u32 get() const {
    u32 ret = reduce(a);
    return ret >= mod ? ret - mod : ret;
  }

  static constexpr u32 get_mod() { return mod; }
};
//

template <typename mint>
struct NTT {
  static constexpr uint32_t get_pr() {
    uint32_t _mod = mint::get_mod();
    using u64 = uint64_t;
    u64 ds[32] = {};
    int idx = 0;
    u64 m = _mod - 1;
    for (u64 i = 2; i * i <= m; ++i) {
      if (m % i == 0) {
        ds[idx++] = i;
        while (m % i == 0) m /= i;
      }
    }
    if (m != 1) ds[idx++] = m;

    uint32_t _pr = 2;
    while (1) {
      int flg = 1;
      for (int i = 0; i < idx; ++i) {
        u64 a = _pr, b = (_mod - 1) / ds[i], r = 1;
        while (b) {
          if (b & 1) r = r * a % _mod;
          a = a * a % _mod;
          b >>= 1;
        }
        if (r == 1) {
          flg = 0;
          break;
        }
      }
      if (flg == 1) break;
      ++_pr;
    }
    return _pr;
  };

  static constexpr uint32_t mod = mint::get_mod();
  static constexpr uint32_t pr = get_pr();
  static constexpr int level = __builtin_ctzll(mod - 1);
  mint dw[level], dy[level];

  void setwy(int k) {
    mint w[level], y[level];
    w[k - 1] = mint(pr).pow((mod - 1) / (1 << k));
    y[k - 1] = w[k - 1].inverse();
    for (int i = k - 2; i > 0; --i)
      w[i] = w[i + 1] * w[i + 1], y[i] = y[i + 1] * y[i + 1];
    dw[1] = w[1], dy[1] = y[1], dw[2] = w[2], dy[2] = y[2];
    for (int i = 3; i < k; ++i) {
      dw[i] = dw[i - 1] * y[i - 2] * w[i];
      dy[i] = dy[i - 1] * w[i - 2] * y[i];
    }
  }

  NTT() { setwy(level); }

  void fft4(vector<mint> &a, int k) {
    if ((int)a.size() <= 1) return;
    if (k == 1) {
      mint a1 = a[1];
      a[1] = a[0] - a[1];
      a[0] = a[0] + a1;
      return;
    }
    if (k & 1) {
      int v = 1 << (k - 1);
      for (int j = 0; j < v; ++j) {
        mint ajv = a[j + v];
        a[j + v] = a[j] - ajv;
        a[j] += ajv;
      }
    }
    int u = 1 << (2 + (k & 1));
    int v = 1 << (k - 2 - (k & 1));
    mint one = mint(1);
    mint imag = dw[1];
    while (v) {
      // jh = 0
      {
        int j0 = 0;
        int j1 = v;
        int j2 = j1 + v;
        int j3 = j2 + v;
        for (; j0 < v; ++j0, ++j1, ++j2, ++j3) {
          mint t0 = a[j0], t1 = a[j1], t2 = a[j2], t3 = a[j3];
          mint t0p2 = t0 + t2, t1p3 = t1 + t3;
          mint t0m2 = t0 - t2, t1m3 = (t1 - t3) * imag;
          a[j0] = t0p2 + t1p3, a[j1] = t0p2 - t1p3;
          a[j2] = t0m2 + t1m3, a[j3] = t0m2 - t1m3;
        }
      }
      // jh >= 1
      mint ww = one, xx = one * dw[2], wx = one;
      for (int jh = 4; jh < u;) {
        ww = xx * xx, wx = ww * xx;
        int j0 = jh * v;
        int je = j0 + v;
        int j2 = je + v;
        for (; j0 < je; ++j0, ++j2) {
          mint t0 = a[j0], t1 = a[j0 + v] * xx, t2 = a[j2] * ww,
               t3 = a[j2 + v] * wx;
          mint t0p2 = t0 + t2, t1p3 = t1 + t3;
          mint t0m2 = t0 - t2, t1m3 = (t1 - t3) * imag;
          a[j0] = t0p2 + t1p3, a[j0 + v] = t0p2 - t1p3;
          a[j2] = t0m2 + t1m3, a[j2 + v] = t0m2 - t1m3;
        }
        xx *= dw[__builtin_ctzll((jh += 4))];
      }
      u <<= 2;
      v >>= 2;
    }
  }

  void ifft4(vector<mint> &a, int k) {
    if ((int)a.size() <= 1) return;
    if (k == 1) {
      mint a1 = a[1];
      a[1] = a[0] - a[1];
      a[0] = a[0] + a1;
      return;
    }
    int u = 1 << (k - 2);
    int v = 1;
    mint one = mint(1);
    mint imag = dy[1];
    while (u) {
      // jh = 0
      {
        int j0 = 0;
        int j1 = v;
        int j2 = v + v;
        int j3 = j2 + v;
        for (; j0 < v; ++j0, ++j1, ++j2, ++j3) {
          mint t0 = a[j0], t1 = a[j1], t2 = a[j2], t3 = a[j3];
          mint t0p1 = t0 + t1, t2p3 = t2 + t3;
          mint t0m1 = t0 - t1, t2m3 = (t2 - t3) * imag;
          a[j0] = t0p1 + t2p3, a[j2] = t0p1 - t2p3;
          a[j1] = t0m1 + t2m3, a[j3] = t0m1 - t2m3;
        }
      }
      // jh >= 1
      mint ww = one, xx = one * dy[2], yy = one;
      u <<= 2;
      for (int jh = 4; jh < u;) {
        ww = xx * xx, yy = xx * imag;
        int j0 = jh * v;
        int je = j0 + v;
        int j2 = je + v;
        for (; j0 < je; ++j0, ++j2) {
          mint t0 = a[j0], t1 = a[j0 + v], t2 = a[j2], t3 = a[j2 + v];
          mint t0p1 = t0 + t1, t2p3 = t2 + t3;
          mint t0m1 = (t0 - t1) * xx, t2m3 = (t2 - t3) * yy;
          a[j0] = t0p1 + t2p3, a[j2] = (t0p1 - t2p3) * ww;
          a[j0 + v] = t0m1 + t2m3, a[j2 + v] = (t0m1 - t2m3) * ww;
        }
        xx *= dy[__builtin_ctzll(jh += 4)];
      }
      u >>= 4;
      v <<= 2;
    }
    if (k & 1) {
      u = 1 << (k - 1);
      for (int j = 0; j < u; ++j) {
        mint ajv = a[j] - a[j + u];
        a[j] += a[j + u];
        a[j + u] = ajv;
      }
    }
  }

  void ntt(vector<mint> &a) {
    if ((int)a.size() <= 1) return;
    fft4(a, __builtin_ctz(a.size()));
  }

  void intt(vector<mint> &a) {
    if ((int)a.size() <= 1) return;
    ifft4(a, __builtin_ctz(a.size()));
    mint iv = mint(a.size()).inverse();
    for (auto &x : a) x *= iv;
  }

  vector<mint> multiply(const vector<mint> &a, const vector<mint> &b) {
    int l = a.size() + b.size() - 1;
    if (min<int>(a.size(), b.size()) <= 40) {
      vector<mint> s(l);
      for (int i = 0; i < (int)a.size(); ++i)
        for (int j = 0; j < (int)b.size(); ++j) s[i + j] += a[i] * b[j];
      return s;
    }
    int k = 2, M = 4;
    while (M < l) M <<= 1, ++k;
    setwy(k);
    vector<mint> s(M), t(M);
    for (int i = 0; i < (int)a.size(); ++i) s[i] = a[i];
    for (int i = 0; i < (int)b.size(); ++i) t[i] = b[i];
    fft4(s, k);
    fft4(t, k);
    for (int i = 0; i < M; ++i) s[i] *= t[i];
    ifft4(s, k);
    s.resize(l);
    mint invm = mint(M).inverse();
    for (int i = 0; i < l; ++i) s[i] *= invm;
    return s;
  }

  void ntt_doubling(vector<mint> &a) {
    int M = (int)a.size();
    auto b = a;
    intt(b);
    mint r = 1, zeta = mint(pr).pow((mint::get_mod() - 1) / (M << 1));
    for (int i = 0; i < M; i++) b[i] *= r, r *= zeta;
    ntt(b);
    copy(begin(b), end(b), back_inserter(a));
  }
};

template <typename mint>
struct FormalPowerSeries : vector<mint> {
  using vector<mint>::vector;
  using FPS = FormalPowerSeries;

  FPS &operator+=(const FPS &r) {
    if (r.size() > this->size()) this->resize(r.size());
    for (int i = 0; i < (int)r.size(); i++) (*this)[i] += r[i];
    return *this;
  }

  FPS &operator+=(const mint &r) {
    if (this->empty()) this->resize(1);
    (*this)[0] += r;
    return *this;
  }

  FPS &operator-=(const FPS &r) {
    if (r.size() > this->size()) this->resize(r.size());
    for (int i = 0; i < (int)r.size(); i++) (*this)[i] -= r[i];
    return *this;
  }

  FPS &operator-=(const mint &r) {
    if (this->empty()) this->resize(1);
    (*this)[0] -= r;
    return *this;
  }

  FPS &operator*=(const mint &v) {
    for (int k = 0; k < (int)this->size(); k++) (*this)[k] *= v;
    return *this;
  }

  FPS &operator/=(const FPS &r) {
    if (this->size() < r.size()) {
      this->clear();
      return *this;
    }
    int n = this->size() - r.size() + 1;
    if ((int)r.size() <= 64) {
      FPS f(*this), g(r);
      g.shrink();
      mint coeff = g.back().inverse();
      for (auto &x : g) x *= coeff;
      int deg = (int)f.size() - (int)g.size() + 1;
      int gs = g.size();
      FPS quo(deg);
      for (int i = deg - 1; i >= 0; i--) {
        quo[i] = f[i + gs - 1];
        for (int j = 0; j < gs; j++) f[i + j] -= quo[i] * g[j];
      }
      *this = quo * coeff;
      this->resize(n, mint(0));
      return *this;
    }
    return *this = ((*this).rev().pre(n) * r.rev().inv(n)).pre(n).rev();
  }

  FPS &operator%=(const FPS &r) {
    *this -= *this / r * r;
    shrink();
    return *this;
  }

  FPS operator+(const FPS &r) const { return FPS(*this) += r; }
  FPS operator+(const mint &v) const { return FPS(*this) += v; }
  FPS operator-(const FPS &r) const { return FPS(*this) -= r; }
  FPS operator-(const mint &v) const { return FPS(*this) -= v; }
  FPS operator*(const FPS &r) const { return FPS(*this) *= r; }
  FPS operator*(const mint &v) const { return FPS(*this) *= v; }
  FPS operator/(const FPS &r) const { return FPS(*this) /= r; }
  FPS operator%(const FPS &r) const { return FPS(*this) %= r; }
  FPS operator-() const {
    FPS ret(this->size());
    for (int i = 0; i < (int)this->size(); i++) ret[i] = -(*this)[i];
    return ret;
  }

  void shrink() {
    while (this->size() && this->back() == mint(0)) this->pop_back();
  }

  FPS rev() const {
    FPS ret(*this);
    reverse(begin(ret), end(ret));
    return ret;
  }

  FPS dot(FPS r) const {
    FPS ret(min(this->size(), r.size()));
    for (int i = 0; i < (int)ret.size(); i++) ret[i] = (*this)[i] * r[i];
    return ret;
  }

  FPS pre(int sz) const {
    return FPS(begin(*this), begin(*this) + min((int)this->size(), sz));
  }

  FPS operator>>(int sz) const {
    if ((int)this->size() <= sz) return {};
    FPS ret(*this);
    ret.erase(ret.begin(), ret.begin() + sz);
    return ret;
  }

  FPS operator<<(int sz) const {
    FPS ret(*this);
    ret.insert(ret.begin(), sz, mint(0));
    return ret;
  }

  FPS diff() const {
    const int n = (int)this->size();
    FPS ret(max(0, n - 1));
    mint one(1), coeff(1);
    for (int i = 1; i < n; i++) {
      ret[i - 1] = (*this)[i] * coeff;
      coeff += one;
    }
    return ret;
  }

  FPS integral() const {
    const int n = (int)this->size();
    FPS ret(n + 1);
    ret[0] = mint(0);
    if (n > 0) ret[1] = mint(1);
    auto mod = mint::get_mod();
    for (int i = 2; i <= n; i++) ret[i] = (-ret[mod % i]) * (mod / i);
    for (int i = 0; i < n; i++) ret[i + 1] *= (*this)[i];
    return ret;
  }

  mint eval(mint x) const {
    mint r = 0, w = 1;
    for (auto &v : *this) r += w * v, w *= x;
    return r;
  }

  FPS log(int deg = -1) const {
    assert((*this)[0] == mint(1));
    if (deg == -1) deg = (int)this->size();
    return (this->diff() * this->inv(deg)).pre(deg - 1).integral();
  }

  FPS pow(int64_t k, int deg = -1) const {
    const int n = (int)this->size();
    if (deg == -1) deg = n;
    for (int i = 0; i < n; i++) {
      if ((*this)[i] != mint(0)) {
        if (i * k > deg) return FPS(deg, mint(0));
        mint rev = mint(1) / (*this)[i];
        FPS ret =
            (((*this * rev) >> i).log(deg) * k).exp(deg) * ((*this)[i].pow(k));
        ret = (ret << (i * k)).pre(deg);
        if ((int)ret.size() < deg) ret.resize(deg, mint(0));
        return ret;
      }
    }
    return FPS(deg, mint(0));
  }

  static void *ntt_ptr;
  static void set_fft();
  FPS &operator*=(const FPS &r);
  void ntt();
  void intt();
  void ntt_doubling();
  static int ntt_pr();
  FPS inv(int deg = -1) const;
  FPS exp(int deg = -1) const;
};
template <typename mint>
void *FormalPowerSeries<mint>::ntt_ptr = nullptr;

template <typename mint>
void FormalPowerSeries<mint>::set_fft() {
  if (!ntt_ptr) ntt_ptr = new NTT<mint>;
}

template <typename mint>
FormalPowerSeries<mint> &FormalPowerSeries<mint>::operator*=(
    const FormalPowerSeries<mint> &r) {
  if (this->empty() || r.empty()) {
    this->clear();
    return *this;
  }
  set_fft();
  auto ret = static_cast<NTT<mint> *>(ntt_ptr)->multiply(*this, r);
  return *this = FormalPowerSeries<mint>(ret.begin(), ret.end());
}

template <typename mint>
void FormalPowerSeries<mint>::ntt() {
  set_fft();
  static_cast<NTT<mint> *>(ntt_ptr)->ntt(*this);
}

template <typename mint>
void FormalPowerSeries<mint>::intt() {
  set_fft();
  static_cast<NTT<mint> *>(ntt_ptr)->intt(*this);
}

template <typename mint>
void FormalPowerSeries<mint>::ntt_doubling() {
  set_fft();
  static_cast<NTT<mint> *>(ntt_ptr)->ntt_doubling(*this);
}

template <typename mint>
int FormalPowerSeries<mint>::ntt_pr() {
  set_fft();
  return static_cast<NTT<mint> *>(ntt_ptr)->pr;
}

template <typename mint>
FormalPowerSeries<mint> FormalPowerSeries<mint>::inv(int deg) const {
  assert((*this)[0] != mint(0));
  if (deg == -1) deg = (int)this->size();
  FormalPowerSeries<mint> res(deg);
  res[0] = {mint(1) / (*this)[0]};
  for (int d = 1; d < deg; d <<= 1) {
    FormalPowerSeries<mint> f(2 * d), g(2 * d);
    for (int j = 0; j < min((int)this->size(), 2 * d); j++) f[j] = (*this)[j];
    for (int j = 0; j < d; j++) g[j] = res[j];
    f.ntt();
    g.ntt();
    for (int j = 0; j < 2 * d; j++) f[j] *= g[j];
    f.intt();
    for (int j = 0; j < d; j++) f[j] = 0;
    f.ntt();
    for (int j = 0; j < 2 * d; j++) f[j] *= g[j];
    f.intt();
    for (int j = d; j < min(2 * d, deg); j++) res[j] = -f[j];
  }
  return res.pre(deg);
}

template <typename mint>
FormalPowerSeries<mint> FormalPowerSeries<mint>::exp(int deg) const {
  using fps = FormalPowerSeries<mint>;
  assert((*this).size() == 0 || (*this)[0] == mint(0));
  if (deg == -1) deg = this->size();

  fps inv;
  inv.reserve(deg + 1);
  inv.push_back(mint(0));
  inv.push_back(mint(1));

  auto inplace_integral = [&](fps &F) -> void {
    const int n = (int)F.size();
    auto mod = mint::get_mod();
    while ((int)inv.size() <= n) {
      int i = inv.size();
      inv.push_back((-inv[mod % i]) * (mod / i));
    }
    F.insert(begin(F), mint(0));
    for (int i = 1; i <= n; i++) F[i] *= inv[i];
  };

  auto inplace_diff = [](fps &F) -> void {
    if (F.empty()) return;
    F.erase(begin(F));
    mint coeff = 1, one = 1;
    for (int i = 0; i < (int)F.size(); i++) {
      F[i] *= coeff;
      coeff += one;
    }
  };

  fps b{1, 1 < (int)this->size() ? (*this)[1] : 0}, c{1}, z1, z2{1, 1};
  for (int m = 2; m < deg; m *= 2) {
    auto y = b;
    y.resize(2 * m);
    y.ntt();
    z1 = z2;
    fps z(m);
    for (int i = 0; i < m; ++i) z[i] = y[i] * z1[i];
    z.intt();
    fill(begin(z), begin(z) + m / 2, mint(0));
    z.ntt();
    for (int i = 0; i < m; ++i) z[i] *= -z1[i];
    z.intt();
    c.insert(end(c), begin(z) + m / 2, end(z));
    z2 = c;
    z2.resize(2 * m);
    z2.ntt();
    fps x(begin(*this), begin(*this) + min<int>(this->size(), m));
    x.resize(m);
    inplace_diff(x);
    x.push_back(mint(0));
    x.ntt();
    for (int i = 0; i < m; ++i) x[i] *= y[i];
    x.intt();
    x -= b.diff();
    x.resize(2 * m);
    for (int i = 0; i < m - 1; ++i) x[m + i] = x[i], x[i] = mint(0);
    x.ntt();
    for (int i = 0; i < 2 * m; ++i) x[i] *= z2[i];
    x.intt();
    x.pop_back();
    inplace_integral(x);
    for (int i = m; i < min<int>(this->size(), 2 * m); ++i) x[i] += (*this)[i];
    fill(begin(x), begin(x) + m, mint(0));
    x.ntt();
    for (int i = 0; i < 2 * m; ++i) x[i] *= y[i];
    x.intt();
    b.insert(end(b), begin(x) + m, end(x));
  }
  return fps{begin(b), begin(b) + deg};
}


struct Solver {
  using mint = LazyMontgomeryModInt<998244353>;
  using fps = FormalPowerSeries<mint>;
  int n, m;
  fps f, g, q, r;

  Solver(const std::vector<i64>& a, const std::vector<i64>& b)
      : n(int(a.size())), m(int(b.size())), f(n), g(m) {
    for (int i = 0; i < n; ++i) f[i] = a[i];
    for (int i = 0; i < m; ++i) g[i] = b[i];
  }

  void run() {
    q = f / g;
    r = f - g * q;
    r.shrink();
  }

  std::vector<i64> quotient() const { return conv(q); }
  std::vector<i64> remainder() const { return conv(r); }

 private:
  template <class F>
  static std::vector<i64> conv(const F& v) {
    std::vector<i64> w(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) w[i] = v[i].get();
    return w;
  }
};

#endif
