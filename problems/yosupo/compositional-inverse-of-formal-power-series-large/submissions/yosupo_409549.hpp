#pragma once
// Compositional Inverse of Formal Power Series (Large) の Library Checker の最速。
//
// https://judge.yosupo.jp/submission/409549 (Aiyiyi、cpp、ケースの最大 33 ms、28 ケース) の写し。
// 全体の最速は Rust の 420321 (33 ms) で、同じ時間なので C++ の最速を写した。
// 方式: Lagrange 反転。power projection (合成の転置) で [x^(n-1)] f^k を k = 1..n-1 でまとめて出し、
// (x/g)^(n-1) から g を -1/(n-1) 乗で戻す。x86-64 の AVX2 を使う。
// 変えた所:
//   - 入出力 (同梱の io と fields) を外し、base.cpp の Solver の口にした。入力の変換は
//     構築子、計算は run() に置く。
//   - x86 以外と SIMDe のビルドではこの枝を組めないので、#else に sol/correct.cpp の写しを置いた
//     (noshi91 の Lagrange 反転と Bostan–Mori、O(N log^2 N)、スカラー)。arm でも答えは同じ。
//   - .preinit_array で io より先に走らせる仕掛け (lib/run/early.hpp) は、io を外したので落とした。
//   - fields が使っていた出力用の領域を、フラットな f と g の 2 本にした。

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
// lib/poly/compositional_inverse.hpp
// Compositional inverse of a power series modulo 998244353: g with f(g) = g(f) = x mod x^n, for
// f[0] = 0 and f[1] != 0, by Lagrange inversion from power projection. x86-64 with AVX2.
// Design: lib/poly/notes.md (Compositional inverse).
//
//   const std::size_t n = ...;
//   const int lg = poly::compositional_inverse_log(n);
//   poly::Arena arena(poly::Transform::words(lg) + poly::compositional_inverse_scratch(n) + ...);
//   poly::Transform t(arena, lg);
//   poly::compositional_inverse(t, f, g, arena.take(poly::compositional_inverse_scratch(n)));  // g.size() == n
//
// Lagrange: (n - 1) [x^(n-1)] f^k = k [x^(n-1-k)] (x / g)^(n-1) for 0 < k < n. power_projection
// gives a[k] = [x^(n-1)] f^k, so H = sum_(j < n-1) a[n-1-j] / (n-1-j) x^j = (x / g)^(n-1) / (n - 1)
// mod x^(n-1), and g / x = (H / H[0])^(-1 / (n-1)) / f[1] mod x^(n-1) (power, which divides by H[0]).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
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
// lib/poly/pow.hpp
// Powers of a power series modulo 998244353: g = c (f / f[0])^e mod x^n, that is
// c exp(e log(f / f[0])), for any residue e. Design: lib/poly/notes.md.
//
//   const std::size_t n = ...;
//   poly::Arena arena(poly::Transform::words(poly::power_log(n)) + poly::power_scratch(n) + ...);
//   poly::Transform t(arena, poly::power_log(n));
//   poly::power(t, f, e, c, g, arena.take(poly::power_scratch(n)));  // g.size() == n; g may be f
//
// For an integer M >= 0 and n <= P, f^M = power(f, M mod P, f[0]^M): (f / f[0])^M has constant
// term 1, so it depends on M mod P only. A square root of f is power(f, 1 / 2, sqrt(f[0])).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>

// lib/poly/exp.hpp
// Exponential of a power series modulo 998244353: g = exp(f) mod x^n, f[0] = 0.
// Design: lib/poly/notes.md.
//
//   const std::size_t n = ...;
//   poly::Arena arena(poly::Transform::words(poly::exp_log(n)) + poly::exp_scratch(n) + ...);
//   poly::Transform t(arena, poly::exp_log(n));
//   poly::exp(t, f, g, arena.take(poly::exp_scratch(n)));  // g.size() == n; g may be f

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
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

namespace detail {

// Coefficients computed directly before the Newton steps; the first step uses transforms of
// length kExpBase.
inline constexpr std::size_t kExpBase = 64;

// g = exp(f) mod x^n, n = g.size() <= kExpBase, from d = f': n g_n = sum_k d[k - 1] g[n - k].
inline void exp_direct(std::span<const std::uint32_t> d, std::span<std::uint32_t> g) {
    using ntt::detail::multiply_mod;
    std::uint32_t inv[kExpBase] = {0, 1};  // inv[i] = 1 / i
    for (std::size_t i = 2; i < g.size(); ++i) inv[i] = multiply_mod(kP - kP / std::uint32_t(i), inv[kP % i]);
    g[0] = 1;
    for (std::size_t i = 1; i < g.size(); ++i) {
        std::uint64_t sum = 0;  // fewer than kExpBase terms < P
        for (std::size_t k = 1; k <= i; ++k) sum += std::uint64_t(d[k - 1]) * g[i - k] % kP;
        g[i] = multiply_mod(std::uint32_t(sum % kP), inv[i]);
    }
}

}  // namespace detail

namespace detail {

// Words of d = f' and of the larger scratch buffers: a power of two >= n, at least 2 kExpBase.
inline std::size_t exp_length(std::size_t n) {
    return std::size_t(1) << std::max(Transform::kMinLog + 1, int(std::bit_width(std::max<std::size_t>(n, 2) - 1)));
}

}  // namespace detail

// Transform length exp uses for n coefficients: the Transform needs lg_max >= this. The last
// step's transforms have length exp_length(n) / 2, as do the full steps' doublings.
inline int exp_log(std::size_t n) { return std::countr_zero(detail::exp_length(n)) - 1; }

namespace detail {

// The last Newton step of exp_newton() below, from g mod x^m to g mod x^n, m < n <= 2m, with
// transforms of length m only. From the previous step: H = T_m(h0), h0 = 1 / g mod x^(m/2), and
// G0 = T_m(g0), g0 = g mod x^(m/2) (computed here when there was no previous step). With the
// halves g1 = g[m/2, m), r0 = r mod x^(m/2), r1 = r[m/2, m), s0 and s1 likewise:
//   h = 1 / g mod x^m = h0 - x^(m/2) (h0 e mod x^(m/2)), e = (g h0)[m/2, m)
//   t = h r mod x^m   = h0 r0 + x^(m/2) (h0 (r1 - e r0) mod x^(m/2))
//   g s mod x^m       = g0 s0 + x^(m/2) ((g0 s1 + g1 s0) mod x^(m/2))
// Each product has degree < m - 1, so a cyclic product of length m gives it exactly; the upper
// parts are needed only if n - m > m/2. (g s)[m/2, m) is the upper half of the cyclic product
// g s0 + g0 x^(m/2) s1 (no product reaches x^(3m/2)). 14 transforms and 8 leaf products of
// length m (a full step, as in exp_newton: 16 and 7).
// Spans: gt = [G0, T_m(g)] and w of 2m words, work of m words; ht holds H.
[[gnu::always_inline]] inline void exp_last_step(const Transform& t, std::span<const std::uint32_t> d, std::span<std::uint32_t> g,
                                                 std::size_t m, bool first, Vec d_before, std::span<std::uint32_t> gt,
                                                 std::span<const std::uint32_t> ht, std::span<std::uint32_t> w,
                                                 std::span<std::uint32_t> work) {
    const std::size_t n = g.size(), rest = n - m, half = m / 2;
    const bool upper = rest > half;
    const Half both = upper ? Half::kBoth : Half::kLower;
    const std::span<std::uint32_t> g0t = gt.first(m), glt = gt.subspan(m, m), r = w.first(m), r0t = w.subspan(m, m);
    if (first) t.forward(g.first(half), 0, g0t);
    t.forward(g.first(m), 0, glt);
    if (upper) {  // T_m(e) in work
        t.inverse_product(glt, ht, r, Half::kUpper);
        t.forward(r.subspan(half, half), 0, work);
    }
    t.forward_product(d.first(m - 1), 1, r, glt);
    t.inverse(r, both);
    t.forward(r.first(half), 0, r0t);
    if (upper) {  // h0 (r1 - e r0) mod x^(m/2) at work[0, m/2)
        t.inverse_product(work, r0t, work, Half::kLower);
        for (std::size_t i = 0; i < half; i += 8) store(work.data() + i, difference(load(r.data() + half + i), load(work.data() + i)));
        t.forward(work.first(half), 0, work);
        t.inverse_product(ht, work, work, Half::kLower);
    }
    t.inverse_product(ht, r0t, r0t, both);  // h0 r0
    // s at w[0, rest), from t = h0 r0 + x^(m/2) work[0, m/2) (as in exp_newton)
    detail::divide_by_index(m, w.first(rest), [&](std::size_t i) {
        Vec x = load(r0t.data() + i);
        if (i >= half) x = reduce(add(x, load(work.data() + i - half)), kP);
        x = reduce(add(x, load_unaligned(d.data() + m - 1 + i)), kP);
        return add(x, _mm256_sub_epi32(broadcast(kP), i ? load_unaligned(d.data() + i - 1) : d_before));
    });
    t.forward(w.first(std::min(rest, half)), 0, work);  // T_m(s0)
    if (upper) {  // (g s)[m/2, rest) at r0t[m/2, ..)
        t.forward(w.subspan(half, rest - half), half, r0t);
        const Transform::Pair pairs[] = {{glt, work}, {g0t, r0t}};
        t.inverse_product_sum(pairs, r0t, Half::kUpper);
        std::copy(r0t.begin() + std::ptrdiff_t(half), r0t.begin() + std::ptrdiff_t(rest), g.begin() + std::ptrdiff_t(m + half));
    }
    t.inverse_product(g0t, work, work, Half::kLower);  // (g s)[0, m/2) = (g0 s0)[0, m/2)
    std::copy_n(work.begin(), std::min(rest, half), g.begin() + std::ptrdiff_t(m));
}

// The Newton steps of exp() below, from g mod x^kExpBase (given) to g mod x^n, n = g.size() >
// kExpBase, for g' = d g: d has exp_length(n) words, d[i] = 0 for i >= n - 1. Each step is
// invariant under scaling g, so g[0] may be any nonzero constant. scratch: exp_newton_scratch(n).
[[gnu::always_inline]] inline void exp_newton(const Transform& t, std::span<const std::uint32_t> d, std::span<std::uint32_t> g,
                                              std::span<std::uint32_t> scratch) {
    const std::size_t n = g.size(), len = d.size();
    const auto take = [&scratch](std::size_t words) {
        const std::span<std::uint32_t> s = scratch.first(words);
        scratch = scratch.subspan(Arena::footprint(words));
        return s;
    };
    const std::span<std::uint32_t> h = take(len / 2), gt = take(len), ht = take(len / 2), w = take(len);
    std::size_t m = kExpBase;
    inverse_direct(g, h.first(m / 2));
    t.forward(h.first(m / 2), 0, ht.first(m));
    // d[i - 1] for i = 0 .. 7, with d[-1] = 0
    const Vec d_before = _mm256_blend_epi32(
        _mm256_permutevar8x32_epi32(load(d.data()), _mm256_setr_epi32(0, 0, 1, 2, 3, 4, 5, 6)), _mm256_setzero_si256(), 1);
    for (; 2 * m < n; m *= 2) {
        const std::size_t half = m / 2;
        const std::span<std::uint32_t> g_low = gt.first(m), h_low = ht.first(m), w_low = w.first(m);
        t.forward(g.first(m), 0, g_low);
        // h[m/2, m) = -(h e mod x^(m/2)), e = (g h)[m/2, m)
        t.inverse_product(g_low, h_low, w_low, Half::kUpper);
        t.cyclic_product(w_low.subspan(half), half, w_low, h_low, Half::kUpper, kP - 1);
        std::copy_n(w.begin() + std::ptrdiff_t(half), half, h.begin() + std::ptrdiff_t(half));
        // T_m(r) = T_m(x q) G_lo at w[0, m), r at gt[m, 2m) until G's upper half goes there
        t.forward_product(d.first(m - 1), 1, w_low, g_low);
        t.inverse(w_low, gt.subspan(m, m));
        // t = h r mod x^m from T_2m(r) = [T_m(r), its upper half] and T_2m(h)
        t.forward(h.first(m), 0, ht.first(2 * m));
        t.forward_upper(gt.subspan(m, m), 0, w.subspan(m, m));
        t.inverse_product(w.first(2 * m), ht.first(2 * m), w.first(2 * m), Half::kLower);
        // s at w[m, 2m), then g s mod x^m there
        detail::divide_by_index(m, w.subspan(m, m), [&](std::size_t i) {
            const Vec x = reduce(add(load(w.data() + i), load_unaligned(d.data() + m - 1 + i)), kP);
            return add(x, _mm256_sub_epi32(broadcast(kP), i ? load_unaligned(d.data() + i - 1) : d_before));
        });
        t.forward_upper(g.first(m), 0, gt.subspan(m, m));
        t.cyclic_product(w.subspan(m, m), m, w.first(2 * m), gt.first(2 * m), Half::kUpper);
        std::copy_n(w.begin() + m, m, g.begin() + m);
    }
    exp_last_step(t, d, g, m, m == kExpBase, d_before, gt, ht, w, h);
}

inline std::size_t exp_newton_scratch(std::size_t n) {
    const std::size_t len = exp_length(n);
    return 2 * Arena::footprint(len) + 2 * Arena::footprint(len / 2);
}

}  // namespace detail

// Scratch words for exp() of n coefficients.
inline std::size_t exp_scratch(std::size_t n) {
    return Arena::footprint(detail::exp_length(n)) + detail::exp_newton_scratch(n);
}

// g = exp(f) mod x^n for n = g.size() >= 1. f[0] = 0; coefficients of f past f.size() are zero.
// g may be f (f is read first). scratch: exp_scratch(n) words, 32-byte aligned (from an Arena).
// t: lg_max >= exp_log(n).
//
// Newton steps double the known prefix g = exp(f) mod x^m, keeping h = 1 / g mod x^(m/2) and
// its transform of length m. With d = f' and q = d mod x^(m-1), by transforms of length m and 2m:
//   h = h - x^(m/2) (h (g h)[m/2, m) mod x^(m/2))   now h = 1 / g mod x^m
//   r = x q g mod (x^m - 1)                        = (g q - g') / x^(m-1) + x g'
//   t = h r mod x^m                                = h (g q - g') / x^(m-1) + x q mod x^m
//   s = (f - log g)[m, 2m) = (d[m-1, 2m-1) + t - x q) / (m + i)
//   g[m, 2m) = g s mod x^m
// since g'/g = q - h (g q - g') mod x^(2m-1). T_m(r) = T_m(x q) T_m(g) is the lower half of
// T_2m(r). Per step: 8 transforms of length 2m and 3.5 leaf products of that length.
inline void exp(const Transform& t, std::span<const std::uint32_t> f, std::span<std::uint32_t> g,
                std::span<std::uint32_t> scratch) {
    using namespace detail;
    const std::size_t n = g.size(), len = exp_length(n);
    const std::span<std::uint32_t> d = scratch.first(len);
    derivative(f.first(std::min(f.size(), n)), d);  // d[i] = 0 for i >= n - 1
    exp_direct(d, g.first(std::min(n, kExpBase)));
    if (n > kExpBase) exp_newton(t, d, g, scratch.subspan(Arena::footprint(len)));
}

}  // namespace poly
// lib/poly/log.hpp
// Logarithm of a power series modulo 998244353: g = log(f) mod x^n, f[0] = 1.
// Design: lib/poly/notes.md.
//
//   const std::size_t n = ...;
//   poly::Arena arena(poly::Transform::words(poly::log_log(n)) + poly::log_scratch(n) + ...);
//   poly::Transform t(arena, poly::log_log(n));
//   poly::log(t, f, g, arena.take(poly::log_scratch(n)));  // g.size() == n; g may be f

#include <immintrin.h>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>


namespace poly {

namespace detail {

// Up to this many coefficients the logarithm is computed directly.
inline constexpr std::size_t kLogBase = 64;

// q = f'/f is computed in at most this many blocks.
inline constexpr std::size_t kLogBlocks = 4;

// g = log(f) mod x^n, n = g.size() <= kLogBase, by i g_i = i f_i - sum_(0<k<i) k g_k f_(i-k).
inline void log_direct(std::span<const std::uint32_t> f, std::span<std::uint32_t> g) {
    using ntt::detail::multiply_mod;
    std::uint32_t a[kLogBase] = {}, inv[kLogBase] = {0, 1}, kg[kLogBase] = {};  // a = f, inv[i] = 1 / i, kg[k] = k g_k
    std::copy_n(f.begin(), std::min(f.size(), g.size()), a);
    for (std::size_t i = 2; i < g.size(); ++i) inv[i] = multiply_mod(kP - kP / std::uint32_t(i), inv[kP % i]);
    g[0] = 0;
    for (std::size_t i = 1; i < g.size(); ++i) {
        std::uint64_t sum = multiply_mod(std::uint32_t(i), a[i]);  // fewer than kLogBase terms <= P
        for (std::size_t k = 1; k < i; ++k) sum += kP - std::uint64_t(kg[k]) * a[i - k] % kP;
        kg[i] = std::uint32_t(sum % kP);
        g[i] = multiply_mod(kg[i], inv[i]);
    }
}

// Coefficients per block of q = f'/f (n - 1 of them), a power of two >= 32.
inline std::size_t log_block(std::size_t n) {
    return std::max<std::size_t>(32, std::bit_ceil((n - 1 + kLogBlocks - 1) / kLogBlocks));
}

inline std::size_t log_blocks(std::size_t n) { return (n - 1 + log_block(n) - 1) / log_block(n); }

// out[c] = d[first + c] - out[size + c] for c < count, d = f' (coefficients of f past f.size()
// are zero). out must not overlap f.
inline void subtract_from_derivative(std::span<const std::uint32_t> f, std::size_t first, std::size_t count,
                                     std::uint32_t* out, std::size_t size) {
    const std::size_t inside = f.size() > first + 1 ? std::min(count, f.size() - first - 1) : 0, full = inside / 8 * 8;
    Indices index(first + 1);
    for (std::size_t c = 0; c < full; c += 8, index.next()) {
        const Vec d = canonical(montgomery(load_unaligned(f.data() + first + 1 + c), index.value()));
        store_unaligned(out + c, reduce(_mm256_sub_epi32(add(d, broadcast(kP)), load_unaligned(out + size + c)), kP));
    }
    for (std::size_t c = full; c < count; ++c) {
        const std::uint32_t d = c < inside ? ntt::detail::multiply_mod(std::uint32_t(first + 1 + c), f[first + 1 + c]) : 0;
        out[c] = (d + kP - out[size + c]) % kP;
    }
}

// Block 2 of 4: the residual sum W_2 q_0 + W_1 q_1 and block 3's W_3 q_0 + W_2 q_1 by three leaf
// products instead of four (the 2 x 2 Toeplitz product):
//   m1 = W_2 (q_0 + q_1),  m2 = (W_1 - W_2) q_1,  m3 = (W_3 - W_2) q_0,
//   W_2 q_0 + W_1 q_1 = m1 + m2,  W_3 q_0 + W_2 q_1 = m1 + m3.
// The leaves of m1 + m2 go through the inverse butterflies; those of m1 + m3 (< 2P, with the
// factor 2^-32 of leaf products) replace W_3's. All operands are transforms of the same length;
// the output may be q_1.
struct ToeplitzBottom {
    static constexpr bool kForward = false, kInverse = true;
    const std::uint32_t *roots, *inverse_roots, *w1, *w2, *q0, *q1;
    std::uint32_t* w3;  // W_3's transform, then the leaves of m1 + m3

    // Windows of q_0 + q_1, W_1 - W_2 and W_3 - W_2 for group g.
    [[gnu::always_inline]] void prepare(std::size_t g, Window (&window)[3][4]) const {
        Vec sum[4], d1[4], d3[4];
#pragma GCC unroll 4
        for (std::size_t t = 0; t < 4; ++t) {
            const std::size_t leaf = 8 * (4 * g + t);
            const Vec v2 = load(w2 + leaf);
            sum[t] = reduce(add(load(q0 + leaf), load(q1 + leaf)), kP);
            d1[t] = difference(load(w1 + leaf), v2);
            d3[t] = difference(load(w3 + leaf), v2);
        }
        fill_windows(window[0], sum, roots, g);
        fill_windows(window[1], d1, roots, g);
        fill_windows(window[2], d3, roots, g);
    }

    void operator()(std::uint32_t* out, std::size_t count, std::size_t first) const {
        Window window[2][3][4];
        prepare(first, window[0]);
        for (std::size_t j = 0; j < count; ++j, out += 32) {
            if (j + 1 < count) prepare(first + j + 1, window[(j + 1) & 1]);
            const std::size_t g = first + j;
            const auto& w = window[j & 1];
            Vec f[4];
#pragma GCC unroll 4
            for (std::size_t t = 0; t < 4; ++t) {
                const std::size_t leaf = 8 * (4 * g + t);
                const Vec m1 = leaf_product(w[0][t], w2 + leaf);
                f[t] = low(add(m1, leaf_product(w[1][t], q1 + leaf)));
                store(w3 + leaf, low(add(m1, leaf_product(w[2][t], q0 + leaf))));
            }
            inverse_h1(f, Group(inverse_roots, g));
#pragma GCC unroll 4
            for (std::size_t t = 0; t < 4; ++t) store(out + 8 * t, f[t]);
        }
    }
};

// Block 3 of 4: the residual sum (m1 + m3) + W_1 q_2, the first term as ToeplitzBottom left it.
// The output may be q_2.
struct SideProductBottom {
    static constexpr bool kForward = false, kInverse = true;
    InverseProductBottom term;  // W_1 (a) and q_2 (b)
    const std::uint32_t* side;

    void operator()(std::uint32_t* out, std::size_t count, std::size_t first) const {
        Window window[2][4];
        term.prepare(first, window[0]);
        for (std::size_t j = 0; j < count; ++j, out += 32) {
            if (j + 1 < count) term.prepare(first + j + 1, window[(j + 1) & 1]);
            const std::size_t g = first + j;
            Vec f[4];
#pragma GCC unroll 4
            for (std::size_t t = 0; t < 4; ++t) {
                const std::size_t leaf = 8 * (4 * g + t);
                f[t] = low(add(leaf_product(window[j & 1][t], term.product.b + leaf), load(side + leaf)));
            }
            inverse_h1(f, Group(term.product.inverse_roots, g));
#pragma GCC unroll 4
            for (std::size_t t = 0; t < 4; ++t) store(out + 8 * t, f[t]);
        }
    }
};

// Buffers of length 2k log_derivative uses: T(h), W_1 .. W_(B-1), q_0's, and one for the later
// blocks; at least 3 (for B = 1: the inverse's scratch, 2 buffers, follows T(h)).
inline std::size_t log_buffers(std::size_t n) { return std::max<std::size_t>(log_blocks(n) + 2, 3); }

// q = f'/f mod x^(n-1) for n >= 2, f[0] != 0, in blocks q_j of k coefficients (k = log_block(n))
// from h = 1 / f mod x^k, with transforms of length 2k: for d = f' and Q = q mod x^(jk),
// (d - f Q) is divisible by x^(jk), and
//   q_j = h (d - f Q)[jk, (j+1)k) mod x^k,
//   (f Q)[jk, (j+1)k) = sum_(i<j) (W_(j-i) q_i)[k, 2k),  W_t = f[(t-1)k, (t+1)k).
// The sum is one inverse transform of the products of the stored transforms of W_t and q_i
// (for 4 blocks, those of blocks 2 and 3 by ToeplitzBottom and SideProductBottom).
// Cost for 4 blocks, the inverse to k included: 23 transforms of length 2k and 11 leaf products.
// Blocks j >= 1 share one buffer: the residual (over T(q_(j-1)) for j >= 2), q_j, T(q_j).
// sink(first, q) receives q[first, first + q.size()), block by block, as an aligned span
// readable to the next multiple of 8. After it returns, f is read only at indices
// > first + q.size(). scratch: log_derivative_scratch(n) words; t: lg_max >= log_derivative_log(n).
template <class Sink>
[[gnu::always_inline]] inline void log_derivative(const Transform& t, std::span<const std::uint32_t> f, std::size_t n,
                                                  std::span<std::uint32_t> scratch, const Sink& sink) {
    const std::size_t k = log_block(n), len = 2 * k, blocks = log_blocks(n);
    const auto buffer = [&scratch, len](std::size_t i) { return scratch.subspan(i * Arena::footprint(len), len); };
    const std::span<std::uint32_t> ht = buffer(0), q0 = buffer(blocks);
    const auto window = [&buffer](std::size_t t) { return buffer(t); };

    inverse(t, f, ht.first(k), scratch.subspan(Arena::footprint(len), inverse_scratch(k)));
    t.forward(ht.first(k), 0, ht);
    for (std::size_t s = 1; s < blocks; ++s) {
        const std::size_t from = std::min(f.size(), (s - 1) * k);
        t.forward(f.subspan(from, std::min(f.size() - from, len)), 0, window(s));
    }
    for (std::size_t j = 0; j < blocks; ++j) {
        const std::size_t first = j * k, count = std::min(k, n - 1 - first);
        const std::span<std::uint32_t> work = j == 0 ? q0 : buffer(blocks + 1);
        if (j == 0) {
            derivative(f.first(std::min(f.size(), count + 1)), work.first(count));
        } else {
            if (j == 1) {
                t.inverse_product(window(1), q0, work, Half::kUpper);
            } else if (blocks == 3) {
                const Transform::Pair pairs[2] = {{window(2), q0}, {window(1), work}};
                t.inverse_product_sum(pairs, work, Half::kUpper);
            } else if (j == 2) {
                t.inverse_with(ToeplitzBottom{t.roots(), t.inverse_roots(), window(1).data(), window(2).data(), q0.data(),
                                              work.data(), window(3).data()},
                               work, Half::kUpper);
            } else {
                const InverseProductBottom product{{t.roots(), t.inverse_roots(), work.data()}, window(1).data()};
                t.inverse_with(SideProductBottom{product, window(3).data()}, work, Half::kUpper);
            }
            subtract_from_derivative(f, first, count, work.data(), k);
        }
        t.cyclic_product(work.first(count), 0, work, ht, Half::kLower);
        sink(first, std::span<const std::uint32_t>(work.first(count)));
        if (j + 1 < blocks) t.forward(work.first(k), 0, work);
    }
}

inline int log_derivative_log(std::size_t n) { return std::countr_zero(2 * log_block(n)); }

inline std::size_t log_derivative_scratch(std::size_t n) { return log_buffers(n) * Arena::footprint(2 * log_block(n)); }

}  // namespace detail

// Transform length log uses for n coefficients: the Transform needs lg_max >= this.
inline int log_log(std::size_t n) {
    return n <= detail::kLogBase ? Transform::kMinLog : std::countr_zero(2 * detail::log_block(n));
}

// Scratch words for log() of n coefficients.
inline std::size_t log_scratch(std::size_t n) {
    return n <= detail::kLogBase ? 0 : detail::log_buffers(n) * Arena::footprint(2 * detail::log_block(n));
}

// g = log(f) mod x^n for n = g.size() >= 1. f[0] = 1; coefficients of f past f.size() are zero.
// g may be f; otherwise the two must not overlap. scratch: log_scratch(n) words, 32-byte aligned
// (from an Arena). t: lg_max >= log_log(n).
//
// log f is the integral of q = f'/f mod x^(n-1), computed in up to 4 blocks by
// detail::log_derivative. In place, block q[first, first + c) is integrated into
// g[first + 1, first + c + 1), which log_derivative no longer reads.
inline void log(const Transform& t, std::span<const std::uint32_t> f, std::span<std::uint32_t> g,
                std::span<std::uint32_t> scratch) {
    using namespace detail;
    const std::size_t n = g.size();
    if (n <= kLogBase) return log_direct(f, g);
    log_derivative(t, f, n, scratch, [g](std::size_t first, std::span<const std::uint32_t> q) {
        detail::divide_by_index(first + 1, g.subspan(first + 1, q.size()), [q](std::size_t i) { return load(q.data() + i); });
    });
    g[0] = 0;
}

}  // namespace poly

namespace poly {

// Transform length power uses for n coefficients: the Transform needs lg_max >= this.
inline int power_log(std::size_t n) { return std::max(detail::log_derivative_log(n), exp_log(n)); }

// Scratch words for power() of n coefficients.
inline std::size_t power_scratch(std::size_t n) {
    return Arena::footprint(detail::exp_length(n)) + std::max(detail::log_derivative_scratch(n), detail::exp_newton_scratch(n));
}

// g = c exp(e log(f / f[0])) mod x^n for n = g.size() >= 1, f[0] != 0, e and c residues.
// Coefficients of f past f.size() are zero. g may be f; otherwise the two must not overlap.
// scratch: power_scratch(n) words, 32-byte aligned (from an Arena). t: lg_max >= power_log(n).
//
// g solves g' = d g with d = e f'/f and g[0] = c: d by the blocked division of log, then the
// Newton steps of exp, which do not depend on the scale of g.
inline void power(const Transform& t, std::span<const std::uint32_t> f, std::uint32_t e, std::uint32_t c,
                  std::span<std::uint32_t> g, std::span<std::uint32_t> scratch) {
    using namespace detail;
    const std::size_t n = g.size(), len = exp_length(n);
    if (f.empty() || f[0] == 0) std::abort();
    const std::span<std::uint32_t> d = scratch.first(len), rest = scratch.subspan(Arena::footprint(len));
    const Factor factor(e);
    if (n >= 2)
        log_derivative(t, f, n, rest, [&](std::size_t first, std::span<const std::uint32_t> q) {
            for (std::size_t i = 0; i < q.size(); i += 8) store(d.data() + first + i, reduce(times(load(q.data() + i), factor), kP));
        });
    std::fill(d.begin() + std::ptrdiff_t(n - 1), d.end(), 0);
    const std::span<std::uint32_t> start = g.first(std::min(n, kExpBase));
    exp_direct(d, start);
    for (std::uint32_t& x : start) x = ntt::detail::multiply_mod(x, c);
    if (n > kExpBase) exp_newton(t, d, g, rest);
}

}  // namespace poly
// lib/poly/projection.hpp
// Power projection modulo 998244353: a[k] = [x^(n-1)] g^k for k < n and g[0] = 0, by Kinoshita
// and Li's algorithm: composition.hpp's levels, run forward together with the numerator.
// x86-64 with AVX2. Design: lib/poly/notes.md (Power projection).
//
//   const std::size_t n = ...;
//   poly::Arena arena(poly::Transform::words(poly::projection_log(n)) + poly::projection_scratch(n) + ...);
//   poly::Transform t(arena, poly::projection_log(n));
//   poly::power_projection(t, g, a, arena.take(poly::projection_scratch(n)));  // a.size() == n
//
// With m = 2^T >= n: sum_k a[k] y^k = [x^(m-1)] P_0 / Q_0 for P_0 = x^(m-n) and Q_0 = 1 - y g(x).
// Level s has L = m / 2^s coefficients in x, Q_s of degree Y = 2^s in y and P_s of degree below
// Y, and [x^(L-1)] P_s / Q_s is the same series. With A = P_s(x) Q_s(-x): P_(s+1)(x^2) x = the
// odd part of A mod x^L and Q_(s+1)(x^2) = Q_s(x) Q_s(-x) mod x^L (the denominator is even, and
// L - 1 is odd). At s = T, L = 1 and Q_T(0, y) = 1: a = P_T. Layouts and transforms as
// composition.hpp: Kronecker x = z, y = z^(2L) at length 4m; P_s fills rows 0 .. Y - 1, z below 2m.

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>

// lib/poly/composition.hpp
// Composition of power series modulo 998244353: h = f(g) mod x^n for g[0] = 0, by Kinoshita and
// Li's algorithm (the transpose of power projection). x86-64 with AVX2. Design: lib/poly/notes.md.
//
//   const std::size_t n = ...;
//   poly::Arena arena(poly::Transform::words(poly::compose_log(n)) + poly::compose_scratch(n) + ...);
//   poly::Transform t(arena, poly::compose_log(n));
//   poly::compose(t, f, g, h, arena.take(poly::compose_scratch(n)));  // h.size() == n
//
// The levels (shared with power projection): m = 2^T >= n, Q_0(x, y) = 1 - y g(x), and
// Q_(s+1)(x^2, y) = Q_s(x, y) Q_s(-x, y) mod x^(m / 2^s). Q_s has L = m / 2^s coefficients in x
// and degree Y = 2^s in y; Q_s(x, 0) = Q_s(0, y) = 1. A level 1 < s < T - 2 is stored as the
// transform of length 4m of Q_s by Kronecker substitution x = z, y = z^(2L): x below L, rows
// 0 .. Y of 2Y. A product mod (z^4m - 1) then carries nothing from x into y while the x degree
// stays below 2L, and wraps y mod y^(2Y). Levels 0, 1, T - 2 and T - 1 are one-dimensional (Levels).

#include <immintrin.h>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>


namespace poly {

namespace detail {

// Up to this many coefficients, Horner's rule.
inline constexpr std::size_t kComposeBase = 32;

// m = 2^T for n coefficients: at least 256, so that level 1's inverse transforms (length m) have
// tiles of 16 vectors, as CompositionSumBottom needs.
inline std::size_t compose_length(std::size_t n) { return std::bit_ceil(std::max<std::size_t>(n, 256)); }

// h = f(g) mod x^n by Horner's rule, n = h.size() <= kComposeBase. h = h g + f_i from the top
// coefficient down, so h[k] reads only h[0, k) (g[0] = 0).
inline void compose_direct(std::span<const std::uint32_t> f, std::span<const std::uint32_t> g,
                           std::span<std::uint32_t> h) {
    const std::size_t n = h.size();
    std::fill(h.begin(), h.end(), 0);
    for (std::size_t i = std::min(f.size(), n); i-- > 0;) {
        for (std::size_t k = n; k-- > 1;) {
            std::uint64_t sum = 0;  // fewer than kComposeBase terms < P
            for (std::size_t j = 1; j <= k && j < g.size(); ++j) sum += std::uint64_t(g[j]) * h[k - j] % kP;
            h[k] = std::uint32_t(sum % kP);
        }
        h[0] = f[i];
    }
}

// -2x mod P for x < P.
constexpr std::uint32_t minus_twice(std::uint32_t x) {
    const std::uint32_t y = x ? 2 * kP - 2 * x : 0;  // < 2P
    return y >= kP ? y - kP : y;
}

// -x mod P in [0, P) for x < P.
inline Vec negate(Vec x) {
    return _mm256_min_epu32(_mm256_sub_epi32(broadcast(kP), x), _mm256_sub_epi32(_mm256_setzero_si256(), x));
}

// [x0 x2 x4 x6 y0 y2 y4 y6].
inline Vec even_lanes(Vec x, Vec y) {
    const Vec t = _mm256_castps_si256(_mm256_shuffle_ps(_mm256_castsi256_ps(x), _mm256_castsi256_ps(y), 0x88));
    return _mm256_permute4x64_epi64(t, 0xD8);  // [x0 x2 y0 y2 | x4 x6 y4 y6] -> 64-bit chunks 0, 2, 1, 3
}

// The 8 lanes of x at the even lanes of two vectors, zeros at the odd ones.
inline void spread(Vec x, Vec (&out)[2]) {
    out[0] = _mm256_cvtepu32_epi64(_mm256_castsi256_si128(x));
    out[1] = _mm256_cvtepu32_epi64(_mm256_extracti128_si256(x, 1));
}

// 2x mod P for canonical x.
inline Vec twice_mod(Vec x) { return reduce(add(x, x), kP); }

// Lane j of r[i] <-> lane i of r[j].
inline void transpose(Vec (&r)[8]) {
    Vec t[8], u[8];
#pragma GCC unroll 4
    for (int i = 0; i < 8; i += 2) t[i] = _mm256_unpacklo_epi32(r[i], r[i + 1]), t[i + 1] = _mm256_unpackhi_epi32(r[i], r[i + 1]);
#pragma GCC unroll 2
    for (int i = 0; i < 8; i += 4)
#pragma GCC unroll 2
        for (int j = 0; j < 2; ++j)
            u[i + 2 * j] = _mm256_unpacklo_epi64(t[i + j], t[i + j + 2]), u[i + 2 * j + 1] = _mm256_unpackhi_epi64(t[i + j], t[i + j + 2]);
#pragma GCC unroll 4
    for (int i = 0; i < 4; ++i)
        r[i] = _mm256_permute2x128_si256(u[i], u[i + 4], 0x20), r[i + 4] = _mm256_permute2x128_si256(u[i], u[i + 4], 0x31);
}

// Leaf sums in transposed form (one leaf per lane), over one parity of lanes: each 64-bit lane
// multiplies the low 32 bits (the even lanes as given, the odd lanes after odd_lanes).
inline Vec product(Vec x, Vec y) { return _mm256_mul_epu32(x, y); }
inline Vec twice(Vec x) { return _mm256_add_epi64(x, x); }
inline Vec plus(Vec x, Vec y) { return _mm256_add_epi64(x, y); }
inline Vec minus(Vec x, Vec y) { return _mm256_sub_epi64(x, y); }

// 4 P^2 in each 64-bit lane: the offset of a sum with up to 4 negative terms.
inline Vec offset() { return _mm256_set1_epi64x(static_cast<long long>(4 * std::uint64_t(kP) * kP)); }

// The odd lanes of each vector moved to the even ones.
template <std::size_t N>
[[gnu::always_inline]] inline void odd_lanes(const Vec (&x)[N], Vec (&out)[N]) {
#pragma GCC unroll 8
    for (std::size_t i = 0; i < N; ++i) out[i] = _mm256_srli_epi64(x[i], 32);
}

// x / 2^32 mod P in [0, x / 2^32 + P) per lane, from the 64-bit sums x of the even lanes and of the
// odd lanes, each below 14 P^2 (Montgomery).
inline Vec reduce_sums(Vec even, Vec odd) {
    const Vec ni = broadcast(ntt::kernels::kNI), p = broadcast(kP);
    even = _mm256_add_epi64(even, _mm256_mul_epu32(_mm256_mul_epu32(even, ni), p));
    odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_mul_epu32(odd, ni), p));
    return _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xAA);
}

// c = Q mod (z^8 - t) = e(u) + z o(u), u = z^2 (coefficient k in c[k], canonical), and
// tc[k] = t c[k] for k >= 4 (canonical): sum = e^2 - u o^2 mod (u^4 - t), the leaf of Q(z) Q(-z),
// as 64-bit sums. Each has 4 negative terms, offset by 4 P^2, and stays below 8 P^2.
[[gnu::always_inline]] inline void graeffe_sums(const Vec (&c)[8], const Vec (&tc)[8], Vec (&sum)[4]) {
    const auto x = [&c](int i, int j) { return product(c[i], c[j]); };
    const auto t = [&c, &tc](int i, int j) { return product(c[i], tc[j]); };
    sum[0] = minus(minus(plus(plus(x(0, 0), twice(t(2, 6))), plus(t(4, 4), offset())), twice(t(1, 7))), twice(t(3, 5)));
    sum[1] = minus(minus(plus(plus(twice(x(0, 2)), twice(t(4, 6))), offset()), x(1, 1)), plus(twice(t(3, 7)), t(5, 5)));
    sum[2] = minus(minus(plus(plus(twice(x(0, 4)), x(2, 2)), plus(t(6, 6), offset())), twice(x(1, 3))), twice(t(5, 7)));
    sum[3] = minus(minus(plus(plus(twice(x(0, 6)), twice(x(2, 4))), offset()), twice(x(1, 5))), plus(x(3, 3), t(7, 7)));
}

// The sums over the even lanes, then over the odd lanes, reduced: times 2^-32, in [0, 2P).
[[gnu::always_inline]] inline void graeffe_leaf(const Vec (&c)[8], const Vec (&tc)[8], Vec (&out)[4]) {
    Vec even[4], odd[4], c2[8], tc2[8];
    graeffe_sums(c, tc, even);
    odd_lanes(c, c2), odd_lanes(tc, tc2);
    graeffe_sums(c2, tc2, odd);
#pragma GCC unroll 4
    for (int k = 0; k < 4; ++k) out[k] = low(reduce_sums(even[k], odd[k]));
}

// Leaves 2 (k + i) (or 2 (k + i) + 1 at from + 8) for i < 8 of a transform, transposed: c[j] holds
// coefficient j of the 8 leaves.
[[gnu::always_inline]] inline void load_leaves(const std::uint32_t* from, Vec (&c)[8]) {
#pragma GCC unroll 8
    for (int i = 0; i < 8; ++i) c[i] = load(from + 16 * i);
    transpose(c);
}

// tc[j] = t c[j] for j >= first (canonical), t = s per lane, or -s if kNegative; the rest zero.
template <bool kNegative>
[[gnu::always_inline]] inline void scaled_leaves(const Vec (&c)[8], const Factors& s, int first, Vec (&tc)[8]) {
#pragma GCC unroll 8
    for (int j = 0; j < 8; ++j) {
        const Vec x = reduce(times(c[j], s), kP);
        tc[j] = j < first ? _mm256_setzero_si256() : kNegative ? negate(x) : x;
    }
}

// Leaves k .. k + 7 at out from x mod (u^4 - s) and y mod (u^4 + s): (x + y) + u^4 (x - y) / s,
// twice their CRT, in [0, 2P).
inline void combine_pairs(const Vec (&x)[4], const Vec (&y)[4], const Factors& inverse, std::uint32_t* out) {
    Vec r[8];
#pragma GCC unroll 4
    for (int i = 0; i < 4; ++i) r[i] = low(add(x[i], y[i])), r[i + 4] = times(diff(x[i], y[i]), inverse);
    transpose(r);
#pragma GCC unroll 8
    for (int i = 0; i < 8; ++i) store(out + 8 * i, r[i]);
}

// Twiddle tables for transforms of length 4m. Pair p of their leaves (leaves 2p, 2p + 1) has the
// moduli z^8 -+ s for s = r[p], entry p of roots.
struct Tables {
    std::uint32_t *roots, *inverse_roots;

    static std::size_t words(std::size_t m) { return 2 * Arena::footprint(ntt::detail::table_words(std::countr_zero(m) + 2)); }

    Tables(std::span<std::uint32_t> memory, std::size_t m) {
        roots = memory.data(), inverse_roots = roots + Arena::footprint(ntt::detail::table_words(std::countr_zero(m) + 2));
        ntt::detail::build_table(roots, m / 4, ntt::detail::kRoots[0]);
        ntt::detail::build_table(inverse_roots, m / 4, ntt::detail::kRoots[1]);
    }
};

// s = r[k + lane] and its inverse, for 8 pairs from pair k (a multiple of 8).
struct PairWeights {
    Factors s, inverse;
    PairWeights(const Tables& tables, std::size_t k) : s(entries(tables.roots, k)), inverse(entries(tables.inverse_roots, k)) {}
};

// a = P mod (z^8 - t), c and tc as for graeffe_sums: sum = the even (parity 0) or odd (parity 1)
// part of a(z) c(-z) mod (z^8 - t), as a series in u mod (u^4 - t) (the odd part divided by z):
// sum_k adds (-1)^j a_i c_j over i + j = 2k + parity and (-1)^j a_i tc_j over i + j = 2k + 8 +
// parity (tc[j] for j >= 1 - parity). 8 terms, 4 of them negative (offset by 4 P^2), below 8 P^2.
template <int kParity>
[[gnu::always_inline]] inline void product_sums(const Vec (&a)[8], const Vec (&c)[8], const Vec (&tc)[8],
                                                Vec (&sum)[4]) {
#pragma GCC unroll 4
    for (int k = 0; k < 4; ++k) {
        Vec s = offset();
#pragma GCC unroll 8
        for (int i = 0; i < 8; ++i) {
            const int j = 2 * k + kParity - i, l = j + 8;
            if (j >= 0) s = j % 2 ? minus(s, product(a[i], c[j])) : plus(s, product(a[i], c[j]));
            if (l < 8) s = l % 2 ? minus(s, product(a[i], tc[l])) : plus(s, product(a[i], tc[l]));
        }
        sum[k] = s;
    }
}

// The sums over the even lanes, then over the odd lanes, reduced: times 2^-32, in [0, 2P).
template <int kParity>
[[gnu::always_inline]] inline void product_leaf(const Vec (&a)[8], const Vec (&c)[8], const Vec (&tc)[8],
                                                Vec (&out)[4]) {
    Vec even[4], odd[4], a2[8], c2[8], tc2[8];
    product_sums<kParity>(a, c, tc, even);
    odd_lanes(a, a2), odd_lanes(c, c2), odd_lanes(tc, tc2);
    product_sums<kParity>(a2, c2, tc2, odd);
#pragma GCC unroll 4
    for (int k = 0; k < 4; ++k) out[k] = low(reduce_sums(even[k], odd[k]));
}

// Level 1's products (composition and power projection) for 8 leaf pairs from pair k of the
// transforms of q1, q2 (and p1 if kNumerator) at length m: G(q1), G(q2), E(q1, q2) (and O(p1, q1),
// O(p1, q2)), where G(a) = a(x) a(-x) and E(a, b), O(a, b) are the even and the odd part of
// a(x) b(-x), all series in u = x^2. Leaves k .. k + 7 of transforms of length m/2 at out[i] + 8k,
// times 2^-31.
template <bool kNumerator>
struct FirstLevelProducts {
    static constexpr int kOutputs = kNumerator ? 5 : 3;
    const Tables* tables;
    const std::uint32_t *q1, *q2, *p1;
    std::uint32_t* out[kOutputs];

    [[gnu::flatten]] void pairs(std::size_t k) const {
        const PairWeights weights(*tables, k);
        Vec a[kOutputs][4], b[kOutputs][4];
        leaves<false>(16 * k, weights.s, a);
        leaves<true>(16 * k + 8, weights.s, b);
#pragma GCC unroll 5
        for (int i = 0; i < kOutputs; ++i) combine_pairs(a[i], b[i], weights.inverse, out[i] + 8 * k);
    }

    template <bool kNegative>
    [[gnu::noinline, gnu::flatten]] void leaves(std::size_t at, const Factors& s, Vec (&r)[kOutputs][4]) const {
        Vec c1[8], c2[8], a[8], t1[8], t2[8];
        load_leaves(q1 + at, c1), load_leaves(q2 + at, c2);
        if constexpr (kNumerator) load_leaves(p1 + at, a);
        scaled_leaves<kNegative>(c1, s, kNumerator ? 2 : 4, t1);
        scaled_leaves<kNegative>(c2, s, 1, t2);
        graeffe_leaf(c1, t1, r[0]);
        graeffe_leaf(c2, t2, r[1]);
        product_leaf<0>(c1, c2, t2, r[2]);
        if constexpr (kNumerator) {
            product_leaf<1>(a, c1, t1, r[3]);
            product_leaf<1>(a, c2, t2, r[4]);
        }
    }
};

// The scale of an inverse transform of length 2^lg of LevelBottom's output: (2^lg / 8)^-1 2^31.
inline std::uint32_t graeffe_scale(int lg) {
    return ntt::detail::multiply_mod(kInverseScales[0][lg], std::uint32_t((std::uint64_t(1) << 31) % kP));
}

// The bottom of the forward transform of Q_s (length 4m): forward butterflies (canonical leaves,
// kept as the level), then, unless graeffe is null, the transform of length 2m of
// V = Q_s(x) Q_s(-x) at stride L (2Y rows, wrapped), times 2^-31 (graeffe_scale undoes it). For
// leaves a = Q mod (z^8 - s), b = Q mod (z^8 + s): V mod (u^4 -+ s) = A, B = a(z) a(-z), b(z) b(-z)
// (graeffe_leaf, u = z^2), and leaf k of V's transform is V mod (u^8 - s^2), twice it
// (A + B) + u^4 (A - B) / s. Pairs go 8 at a time (two groups), one per lane, after their leaves
// are read, so graeffe may be the transform itself (each pair writes below the leaves read so far);
// tiles hold at least 16 vectors (4m >= 256).
struct LevelBottom {
    static constexpr bool kForward = true, kInverse = false;
    const Tables* tables;
    std::uint32_t* graeffe;

    void operator()(std::uint32_t* a, std::size_t count, std::size_t first) const {
        ForwardBottom{tables->roots}(a, count, first);
        if (graeffe)
            for (std::size_t i = 0; i < count; i += 4) pairs(a + 32 * i, 2 * (first + i));
    }

    // 8 pairs from leaves at q, the first pair k.
    [[gnu::flatten]] void pairs(const std::uint32_t* q, std::size_t k) const {
        const PairWeights weights(*tables, k);
        Vec va[4], vb[4];
        leaves<false>(q, weights.s, va);
        leaves<true>(q + 8, weights.s, vb);
        combine_pairs(va, vb, weights.inverse, graeffe + 8 * k);
    }

    // V mod (u^4 - t) for t = s (or -s if kNegative) of the 8 leaves at q, times 2^-32.
    template <bool kNegative>
    [[gnu::noinline, gnu::flatten]] static void leaves(const std::uint32_t* q, const Factors& s, Vec (&v)[4]) {
        Vec c[8], tc[8];
        load_leaves(q, c);
        scaled_leaves<kNegative>(c, s, 4, tc);
        graeffe_leaf(c, tc, v);
    }
};

// The bottom of the inverse transform of R = P(z^2) Q_s(-z) (length 4m), from f, the transform of
// length 2m of P, and q, that of Q_s. For leaves 2p, 2p + 1 (moduli z^8 - w, w = +-s, s = r[p]),
// with u = z^2: P(z^2) mod (z^8 - w) = p(u) = lo + w hi, where leaf p of f is
// P mod (u^8 - s^2) = lo + u^4 hi; and with c = Q_s mod (z^8 - w) = ce(u) + z co(u),
// R mod (z^8 - w) = p(u) ce(u) - z p(u) co(u) mod (u^4 - w). Pairs go 8 at a time, one per lane
// (coefficients transposed); tiles hold at least 16 vectors (4m >= 256). Products times 2^-32
// (undone by the scale), then inverse butterflies.
struct CompositionBottom {
    static constexpr bool kForward = false, kInverse = true;
    const Tables* tables;
    const std::uint32_t *f, *q;

    // One parity of lanes, p[i] = p_i and wp[i] = w p_i (canonical), c as above: sum[k] =
    // coefficient 2k + kParity of R mod (z^8 - w) as a 64-bit sum of u^i c_(2j + kParity) over
    // i + j = k (times p_i) and i + j = k + 4 (times w p_i); for kParity = 1 negated, from 4 P^2.
    // Below 4 P^2.
    template <int kParity>
    [[gnu::always_inline]] static void sums(const Vec (&p)[4], const Vec (&wp)[4], const Vec (&c)[8], Vec (&sum)[4]) {
#pragma GCC unroll 4
        for (int k = 0; k < 4; ++k) {
            const Vec first = product(p[0], c[2 * k + kParity]);
            Vec s = kParity ? minus(offset(), first) : first;
#pragma GCC unroll 3
            for (int i = 1; i < 4; ++i) {
                const Vec term = product(i <= k ? p[i] : wp[i], c[2 * ((k - i + 4) % 4) + kParity]);
                s = kParity ? minus(s, term) : plus(s, term);
            }
            sum[k] = s;
        }
    }

    // One leaf per lane, p, wp and c as above: out[k] = coefficient k of R mod (z^8 - w), times
    // 2^-32, in [0, 2P).
    [[gnu::always_inline]] static void leaf(const Vec (&p)[4], const Vec (&wp)[4], const Vec (&c)[8], Vec (&out)[8]) {
        Vec p2[4], wp2[4], c2[8], even[4], odd[4];
        odd_lanes(p, p2), odd_lanes(wp, wp2), odd_lanes(c, c2);
        sums<0>(p, wp, c, even);
        sums<0>(p2, wp2, c2, odd);
#pragma GCC unroll 4
        for (int k = 0; k < 4; ++k) out[2 * k] = reduce_sums(even[k], odd[k]);
        sums<1>(p, wp, c, even);
        sums<1>(p2, wp2, c2, odd);
#pragma GCC unroll 4
        for (int k = 0; k < 4; ++k) out[2 * k + 1] = reduce_sums(even[k], odd[k]);
    }

    // Leaves 2p .. 2p + 15 of R into r.
    [[gnu::flatten]] void products(std::size_t p, Vec (&r)[16]) const {
        Vec x[8], c[8], pa[4], pb[4], spa[4], spb[4], ra[8], rb[8];
#pragma GCC unroll 8
        for (int i = 0; i < 8; ++i) x[i] = load(f + 8 * (p + i));
        transpose(x);
        const Factors s = entries(tables->roots, p);  // r[p + lane]
#pragma GCC unroll 4
        for (int i = 0; i < 4; ++i) {
            const Vec t = times(x[i + 4], s);
            pa[i] = canonical(add(x[i], t)), pb[i] = canonical(diff(x[i], t));
            spa[i] = reduce(times(pa[i], s), kP), spb[i] = negate(reduce(times(pb[i], s), kP));
        }
        load_leaves(q + 16 * p, c);
        leaf(pa, spa, c, ra);
        load_leaves(q + 16 * p + 8, c);
        leaf(pb, spb, c, rb);
        transpose(ra), transpose(rb);
#pragma GCC unroll 8
        for (int i = 0; i < 8; ++i) r[2 * i] = ra[i], r[2 * i + 1] = rb[i];
    }

    // Inverse butterflies of the leaves r of groups g .. g + 3 into out.
    [[gnu::always_inline]] static void finish(const Tables& tables, const Vec (&r)[16], std::size_t g, std::uint32_t* out) {
#pragma GCC unroll 4
        for (int i = 0; i < 4; ++i) {
            Vec f[4] = {r[4 * i], r[4 * i + 1], r[4 * i + 2], r[4 * i + 3]};
            inverse_h1(f, Group(tables.inverse_roots, g + i));
#pragma GCC unroll 4
            for (int t = 0; t < 4; ++t) store(out + 32 * i + 8 * t, f[t]);
        }
    }

    void operator()(std::uint32_t* out, std::size_t count, std::size_t first) const {
        for (std::size_t j = 0; j < count; j += 4, out += 128) {
            Vec r[16];
            products(2 * (first + j), r);
            finish(*tables, r, first + j, out);
        }
    }
};

// The same for R = P1(z^2) Q1(-z) + P2(z^2) Q2(-z): the leaves of both terms, added.
struct CompositionSumBottom {
    static constexpr bool kForward = false, kInverse = true;
    CompositionBottom terms[2];

    void operator()(std::uint32_t* out, std::size_t count, std::size_t first) const {
        for (std::size_t j = 0; j < count; j += 4, out += 128) {
            Vec r[16], r2[16];
            terms[0].products(2 * (first + j), r);
            terms[1].products(2 * (first + j), r2);
#pragma GCC unroll 16
            for (int i = 0; i < 16; ++i) r[i] = low(add(r[i], r2[i]));
            CompositionBottom::finish(*terms[0].tables, r, first + j, out);
        }
    }
};

// Transforms of length a.size() with a bottom, as Transform's: forward in place of a[0, size),
// the rest zero and not read; inverse with output half, times scale.
template <class Bottom>
void forward_with(std::span<std::uint32_t> a, std::size_t size, const Tables& tables, const Bottom& bottom) {
    const Recursion recursion(tables.roots, tables.inverse_roots, bottom);
    const Source in(a.data(), size, 0);
    const std::size_t nv = a.size() / 8;
    auto* v = reinterpret_cast<Vec*>(a.data());
    if (std::countr_zero(nv) % 2 == 0) {
        const std::size_t h = nv / 4;
        forward_top4(in, v, h, tables.roots);
        for (std::size_t t = 0; t < 4; ++t) recursion.visit(a.data() + 8 * t * h, h, t);
    } else {
        const std::size_t h = nv / 2;
        forward_top2(in, v, h);
        recursion.visit(a.data(), h, 0);
        recursion.visit(a.data() + 8 * h, h, 1);
    }
}

template <class Bottom>
void inverse_with(std::span<std::uint32_t> a, const Tables& tables, const Bottom& bottom, std::uint32_t scale, Half output) {
    const Recursion recursion(tables.roots, tables.inverse_roots, bottom);
    const std::size_t nv = a.size() / 8;
    auto* v = reinterpret_cast<Vec*>(a.data());
    if (std::countr_zero(nv) % 2 == 0) {
        const std::size_t h = nv / 4;
        for (std::size_t t = 0; t < 4; ++t) recursion.visit(a.data() + 8 * t * h, h, t);
        inverse_top4(v, h, output, tables.inverse_roots, Factor(scale));
    } else {
        const std::size_t h = nv / 2;
        recursion.visit(a.data(), h, 0);
        recursion.visit(a.data() + 8 * h, h, 1);
        inverse_top2(v, h, output, scale);
    }
}

// Pruned transforms for the Kronecker layouts, in vectors of 8 coefficients. In a forward
// transform, vector bit b of the index (x = L, the padding bit) is zero in the input; the levels
// above b (y) act on each column separately, so they skip the columns with bit b set, and the
// level with bit b has half its inputs. In an inverse transform whose output is used only on the
// columns with bit b clear, the y levels compute those, the level with bit b half its outputs.
// Levels below b are full (Recursion), and so are small groups (kForwardFull, kInverseFull): the
// bottoms take at least 16 vectors, and narrow columns gain little.

// Butterflies j < h of radix-4 group k (inputs at j + t h) on the columns with bit b of j clear:
// kernels.hpp's loops (lib/ntt's butterflies), h >= 4 and h > 2^b.
inline void forward_columns(std::uint32_t* a, std::size_t h, std::size_t b, const std::uint32_t* roots, std::size_t k) {
    Vec* const v = reinterpret_cast<Vec*>(a);
    if (b == 0) return kernels::forward_even_columns(v, h, roots + slot(k), roots + slot(2 * k));
    kernels::forward_columns(v, h, std::size_t(1) << b, roots + slot(k), roots + slot(2 * k));
}

// The same with inverse butterflies.
inline void inverse_columns(std::uint32_t* a, std::size_t h, std::size_t b, const std::uint32_t* inverse_roots,
                            std::size_t k) {
    Vec* const v = reinterpret_cast<Vec*>(a);
    if (b == 0) return kernels::inverse_even_columns(v, h, inverse_roots + slot(k), inverse_roots + slot(2 * k));
    kernels::inverse_columns(v, h, std::size_t(1) << b, inverse_roots + slot(k), inverse_roots + slot(2 * k));
}

// forward_h1 with the inputs at 2h and 3h zero (high = true) or at h and 3h (high = false).
inline void forward_half(std::uint32_t* a, std::size_t h, bool high, const Group& w) {
    for (std::uint32_t* x = a; x < a + 8 * h; x += 8) {
        const Vec u = low(load(x));
        if (high) {
            const Vec b = load(x + 8 * h), yb = times(b, w.y), zb = times(b, w.z);
            store(x, add(u, yb)), store(x + 8 * h, diff(u, yb));
            store(x + 16 * h, add(u, zb)), store(x + 24 * h, diff(u, zb));
        } else {
            const Vec xc = times(load(x + 16 * h), w.x), sum = low(add(u, xc)), difference = low_difference(u, xc);
            store(x, sum), store(x + 8 * h, sum), store(x + 16 * h, difference), store(x + 24 * h, difference);
        }
    }
}

// inverse_h1 computing only the outputs at 0 and h (high = true: 2h and 3h unused) or at 0 and 2h.
inline void inverse_half(std::uint32_t* a, std::size_t h, bool high, const Group& w) {
    for (std::uint32_t* x = a; x < a + 8 * h; x += 8) {
        const Vec f0 = load(x), f1 = load(x + 8 * h), f2 = load(x + 16 * h), f3 = load(x + 24 * h);
        const Vec ab = low(add(f0, f1)), cd = low(add(f2, f3));
        store(x, low(add(ab, cd)));
        if (high) store(x + 8 * h, low(add(times(diff(f0, f1), w.y), times(diff(f2, f3), w.z))));
        else store(x + 16 * h, times(diff(ab, cd), w.x));
    }
}

// The pruned forward and inverse below the top level: group k of nv vectors at a.
template <class Bottom>
class Pruned {
public:
    Pruned(const Tables& tables, const Bottom& bottom, std::size_t b)
        : recursion_(tables.roots, tables.inverse_roots, bottom), tables_(tables), b_(b) {}

    void forward(std::uint32_t* a, std::size_t nv, std::size_t k) const {
        const std::size_t h = nv / 4, low = std::size_t(std::countr_zero(h));
        if (nv <= kForwardFull || low + 1 < b_) return recursion_.visit(a, nv, k);
        if (low > b_) {
            forward_columns(a, h, b_, tables_.roots, k);
            for (std::size_t t = 0; t < 4; ++t) forward(a + 8 * t * h, h, 4 * k + t);
            return;
        }
        forward_half(a, h, low + 1 == b_, Group(tables_.roots, k));
        for (std::size_t t = 0; t < 4; ++t) recursion_.visit(a + 8 * t * h, h, 4 * k + t);
    }

    void inverse(std::uint32_t* a, std::size_t nv, std::size_t k) const {
        const std::size_t h = nv / 4, low = std::size_t(std::countr_zero(h));
        if (nv <= kInverseFull || low + 1 < b_) return recursion_.visit(a, nv, k);
        if (low > b_) {
            for (std::size_t t = 0; t < 4; ++t) inverse(a + 8 * t * h, h, 4 * k + t);
            return inverse_columns(a, h, b_, tables_.inverse_roots, k);
        }
        for (std::size_t t = 0; t < 4; ++t) recursion_.visit(a + 8 * t * h, h, 4 * k + t);
        inverse_half(a, h, low + 1 == b_, Group(tables_.inverse_roots, k));
    }

private:
    static constexpr std::size_t kForwardFull = 64, kInverseFull = 16;  // vectors

    Recursion<Bottom> recursion_;
    const Tables& tables_;
    std::size_t b_;
};

// The forward transform of length a.size() of a[0, size) in place (the rest zero and not read),
// with vector bit b of the index zero in the input; b lies below the top level's bits. The top
// level writes zeros to the skipped columns, which the levels above b then leave alone.
template <class Bottom>
void forward_pruned(std::span<std::uint32_t> a, std::size_t size, std::size_t b, const Tables& tables,
                    const Bottom& bottom) {
    const Pruned<Bottom> pruned(tables, bottom, b);
    const Source in(a.data(), size, 0);
    const std::size_t nv = a.size() / 8, width = std::size_t(1) << b;
    auto* v = reinterpret_cast<Vec*>(a.data());
    const Vec p = broadcast(kP), zero = _mm256_setzero_si256();
    if (std::countr_zero(nv) % 2 == 0) {  // radix-4 identity group, as forward_top4
        const std::size_t h = nv / 4;
        const Factor z(tables.roots[1], tables.roots[9]);
        for (std::size_t c = 0; c < h; c += 2 * width) {
            for (std::size_t j = c; j < c + width; ++j) {
                const Vec x0 = in(j), x1 = in(j + h), x2 = in(j + 2 * h), x3 = in(j + 3 * h);
                const Vec ac = add(x0, x2), amc = _mm256_sub_epi32(add(x0, p), x2);
                const Vec bd = add(x1, x3), zbmd = times(_mm256_sub_epi32(add(x1, p), x3), z);
                v[j] = add(ac, bd), v[j + h] = diff(ac, bd);
                v[j + 2 * h] = add(amc, zbmd), v[j + 3 * h] = diff(amc, zbmd);
            }
            for (std::size_t j = c + width; j < c + 2 * width; ++j)
                v[j] = v[j + h] = v[j + 2 * h] = v[j + 3 * h] = zero;
        }
        for (std::size_t t = 0; t < 4; ++t) pruned.forward(a.data() + 8 * t * h, h, t);
    } else {  // radix 2, as forward_top2
        const std::size_t h = nv / 2;
        for (std::size_t c = 0; c < h; c += 2 * width) {
            for (std::size_t j = c; j < c + width; ++j) {
                const Vec x0 = in(j), x1 = in(j + h);
                v[j] = add(x0, x1), v[j + h] = _mm256_sub_epi32(add(x0, p), x1);
            }
            for (std::size_t j = c + width; j < c + 2 * width; ++j) v[j] = v[j + h] = zero;
        }
        pruned.forward(a.data(), h, 0);
        pruned.forward(a.data() + 8 * h, h, 1);
    }
}

// The inverse transform of length a.size() in place, times scale, canonical on the columns with
// vector bit b clear (the others are left unspecified) of the output half; b lies below the top
// level's bits.
template <class Bottom>
void inverse_pruned(std::span<std::uint32_t> a, std::size_t b, const Tables& tables, const Bottom& bottom,
                    std::uint32_t scale, Half output = Half::kBoth) {
    const Pruned<Bottom> pruned(tables, bottom, b);
    const std::size_t nv = a.size() / 8, width = std::size_t(1) << b;
    auto* v = reinterpret_cast<Vec*>(a.data());
    const Factor s(scale);
    const auto scaled = [&s](Vec x) { return reduce(times(x, s), kP); };
    const bool lower = output != Half::kUpper, upper = output != Half::kLower;
    if (std::countr_zero(nv) % 2 == 0) {  // radix-4 identity group, as inverse_top4
        const std::size_t h = nv / 4;
        for (std::size_t t = 0; t < 4; ++t) pruned.inverse(a.data() + 8 * t * h, h, t);
        const Factor z(tables.inverse_roots[1], tables.inverse_roots[9]);
        for (std::size_t c = 0; c < h; c += 2 * width)
            for (std::size_t j = c; j < c + width; ++j) {
                const Vec x0 = v[j], x1 = v[j + h], x2 = v[j + 2 * h], x3 = v[j + 3 * h];
                const Vec ab = low(add(x0, x1)), cd = low(add(x2, x3));
                const Vec amb = low(diff(x0, x1)), cmd = times(diff(x2, x3), z);
                if (lower) v[j] = scaled(add(ab, cd)), v[j + h] = scaled(add(amb, cmd));
                if (upper) v[j + 2 * h] = scaled(diff(ab, cd)), v[j + 3 * h] = scaled(diff(amb, cmd));
            }
    } else {  // radix 2, as inverse_top2
        const std::size_t h = nv / 2;
        pruned.inverse(a.data(), h, 0);
        pruned.inverse(a.data() + 8 * h, h, 1);
        for (std::size_t c = 0; c < h; c += 2 * width)
            for (std::size_t j = c; j < c + width; ++j) {
                const Vec x0 = v[j], x1 = v[j + h];
                if (lower) v[j] = scaled(add(x0, x1));
                if (upper) v[j + h] = scaled(diff(x0, x1));
            }
    }
}

// Bump allocation of 64-byte aligned spans from scratch, with Arena's gaps: each take uses at
// most words(n) words.
class Carve {
public:
    explicit Carve(std::span<std::uint32_t> scratch) : rest_(scratch) {}

    static constexpr std::size_t words(std::size_t n) { return Arena::footprint(n) + 8; }

    std::span<std::uint32_t> take(std::size_t n) {
        const std::size_t skip = (0 - reinterpret_cast<std::uintptr_t>(rest_.data()) / 4) % 16;  // to 64 bytes
        if (skip + Arena::footprint(n) > rest_.size()) std::abort();
        const std::span<std::uint32_t> s = rest_.subspan(skip, n);
        rest_ = rest_.subspan(skip + Arena::footprint(n));
        return s;
    }

private:
    std::span<std::uint32_t> rest_;
};

// The levels of g and work spans. Level 0 holds the transform of length 2m of g, level 1 those
// of length m of q1 and q2 for Q_1 = 1 + y q1(x) + y^2 q2(x) (first_transform), levels
// 2 .. T - 4 that of length 4m of Q_s, level T - 3 those of length m/4 of (-1)^k q_k for
// Q_(T-3) = sum_(k < 8) x^k q_k(y) (column_transform), level T - 2 those of length m/2 of -q1, q2, -q3 for
// Q_(T-2) = 1 + x q1(y) + x^2 q2(y) + x^3 q3(y), level T - 1 that of length m of -q,
// Q_(T-1) = 1 + x q(y). Each level has a slot of 4m words; temporaries live in slots that are not
// filled yet (forward pass) or no longer read (backward pass).
struct Levels {
    std::size_t m;  // 2^T >= 256
    int lg;         // T
    Tables tables;
    std::span<std::uint32_t> transforms;

    std::span<std::uint32_t> level(int s) const { return transforms.subspan(std::size_t(s) * Arena::footprint(4 * m), 4 * m); }
    // Level 1's transform of q1 (i = 0) or q2 (i = 1).
    std::span<std::uint32_t> first_transform(std::size_t i) const { return level(1).subspan(i * Arena::footprint(m), m); }
    // Level T - 3's transform of c_k, 1 <= k < 8 (third_last_level).
    std::span<std::uint32_t> column_transform(std::size_t k) const {
        return level(lg - 3).subspan((k - 1) * Arena::footprint(m / 4), m / 4);
    }

    static std::size_t scratch(std::size_t m) {
        return Arena::footprint(Tables::words(m)) + Carve::words(std::size_t(std::countr_zero(m)) * Arena::footprint(4 * m));
    }

    Levels(std::size_t size, std::span<std::uint32_t> scratch)
        : m(size), lg(std::countr_zero(size)), tables(scratch.first(Tables::words(size)), size) {
        Carve carve(scratch.subspan(Arena::footprint(Tables::words(size))));
        transforms = carve.take(std::size_t(lg) * Arena::footprint(4 * m));
    }
};

// From v = Q_s(x) Q_s(-x) mod (z^(2m) - 1) at stride L (2Y rows, wrapped: row 0 holds 1 + row 2Y) in
// a[0, 2m), Q_(s+1) at stride L in a[0, (2Y + 1) L): rows 0 .. 2Y, x below L / 2. The rest of each
// row is left as it is: the pruned forward transform does not read it.
inline void next_level(std::span<std::uint32_t> a, std::size_t stride, std::size_t rows) {
    const std::size_t half = stride / 2, top = rows * stride;
    std::copy(a.begin(), a.begin() + std::ptrdiff_t(half), a.begin() + std::ptrdiff_t(top));
    a[top] = a[top] ? a[top] - 1 : kP - 1;
    a[0] = 1;
    std::fill(a.begin() + 1, a.begin() + std::ptrdiff_t(half), 0);
}

// Level 1, one-dimensional in x: Q_1 = 1 + y q1 + y^2 q2 with q1 = -2 ge and q2 = v (v at the
// start of level 3's slot, series of length m/2). Keeps the transforms of q1 and q2 at m as the
// level, and with FirstLevelProducts' G and E (after v in level 3's slot), writes
// Q_2 = Q_1(x) Q_1(-x) mod u^(m/4), u = x^2,
//   Q_2 = 1 + 2y q1e + y^2 (2 q2e + G(q1)) + 2y^3 E(q1, q2) + y^4 G(q2),
// at stride m/2 into level 2 (ae: the even part of a, as a series in u).
inline void first_level(const Transform& t, std::span<const std::uint32_t> g, Levels& levels) {
    const std::size_t m = levels.m, h = m / 2, quarter = m / 4;
    const Tables& tables = levels.tables;
    const std::span<const std::uint32_t> v = levels.level(3).first(h);
    const std::span<std::uint32_t> t1 = levels.first_transform(0), t2 = levels.first_transform(1);
    const std::size_t even = std::max<std::size_t>(std::min(h, (g.size() + 1) / 2), 1);  // q1[j] for 0 < j < even
    std::size_t j = 0;
    for (; j + 8 <= even && 2 * j + 16 <= g.size(); j += 8) {
        const Vec x = even_lanes(_mm256_loadu_si256(reinterpret_cast<const Vec*>(g.data() + 2 * j)),
                                 _mm256_loadu_si256(reinterpret_cast<const Vec*>(g.data() + 2 * j + 8)));
        store(t1.data() + j, negate(twice_mod(x)));
    }
    for (; j < even; ++j) t1[j] = minus_twice(g[2 * j]);
    t1[0] = 0;
    std::fill(t1.begin() + std::ptrdiff_t(even), t1.begin() + std::ptrdiff_t(h), 0);
    const std::span<std::uint32_t> q = levels.level(2);  // Q_2, x below m/4 (the rest is not read)
    for (std::size_t i = 0; i < quarter; i += 8)
        store(q.data() + h + i, twice_mod(even_lanes(load(t1.data() + 2 * i), load(t1.data() + 2 * i + 8))));
    t.forward(t1.first(h), 0, t1);
    t.forward(v, 0, t2);
    std::uint32_t* out[3];  // G(q1), G(q2), E(q1, q2)
    for (std::size_t i = 0; i < 3; ++i) out[i] = levels.level(3).data() + Arena::footprint(m) + i * Arena::footprint(h);
    const FirstLevelProducts<false> products{&tables, t1.data(), t2.data(), nullptr, {out[0], out[1], out[2]}};
    for (std::size_t k = 0; k < m / 16; k += 8) products.pairs(k);
    for (std::uint32_t* x : out)
        inverse_with(std::span<std::uint32_t>(x, h), tables, InverseBottom{tables.inverse_roots, x}, graeffe_scale(levels.lg - 1),
                     Half::kLower);
    q[0] = 1;
    std::fill(q.begin() + 1, q.begin() + std::ptrdiff_t(quarter), 0);
    for (std::size_t i = 0; i < quarter; i += 8) {
        const Vec v2 = twice_mod(even_lanes(load(v.data() + 2 * i), load(v.data() + 2 * i + 8)));
        store(q.data() + 2 * h + i, reduce(add(v2, load(out[0] + i)), kP));
        store(q.data() + 3 * h + i, twice_mod(load(out[2] + i)));
    }
    std::copy_n(out[1], quarter, q.begin() + std::ptrdiff_t(4 * h));
}

// Level 1 of compose, one-dimensional: from P_2 (rows 0 .. 3 at stride m/2 in in[2m, 4m), x below
// m/4), rows 2 and 3 of R = P_2(x^2, y) Q_1(-x, y) (x below m/2) into out[2m, 3m) and out[3m, 4m):
//   R_2 = P2(x^2) + P1(x^2) q1(-x) + P0(x^2) q2(-x),  R_3 = P3(x^2) + P2(x^2) q1(-x) + P1(x^2) q2(-x),
// with Pk row k of P_2. Products of length m from the transforms of P0, P1, P2 at m/2 (in out) and
// of q1, q2 (level 1), by CompositionSumBottom.
inline void first_level_transposed(const Transform& t, const Levels& levels, std::span<const std::uint32_t> in,
                                   std::span<std::uint32_t> out) {
    const std::size_t m = levels.m, h = m / 2, quarter = m / 4;
    const Tables& tables = levels.tables;
    const auto row = [&](std::size_t k) { return in.subspan(2 * m + k * h, quarter); };
    std::span<std::uint32_t> tp[3];
    for (std::size_t k = 0; k < 3; ++k) {
        tp[k] = out.subspan(k * Arena::footprint(h), h);
        t.forward(row(k), 0, tp[k]);
    }
    const std::uint32_t *q1 = levels.first_transform(0).data(), *q2 = levels.first_transform(1).data();
    const auto term = [&](std::size_t k, const std::uint32_t* q) { return CompositionBottom{&tables, tp[k].data(), q}; };
    for (std::size_t r = 2; r < 4; ++r) {
        const std::span<std::uint32_t> result = out.subspan(r * m, m);
        inverse_with(result, tables, CompositionSumBottom{{term(r - 1, q1), term(r - 2, q2)}}, kInverseScales[1][levels.lg],
                     Half::kLower);
        const std::span<const std::uint32_t> add_row = row(r);
        for (std::size_t i = 0; i < quarter; i += 8) {  // result[2i] += add_row[i]
            Vec x[2];
            spread(load(add_row.data() + i), x);
            store(result.data() + 2 * i, reduce(add(load(result.data() + 2 * i), x[0]), kP));
            store(result.data() + 2 * i + 8, reduce(add(load(result.data() + 2 * i + 8), x[1]), kP));
        }
    }
}

// out = the coefficients of the sum of a b mod (y^n - 1) over K pairs of transforms of length
// n = out.size() (Transform::inverse_product_sum, which takes up to 3), output half only.
template <std::size_t K>
void inverse_product_sum(const Tables& tables, const Transform::Pair* pairs, std::span<std::uint32_t> out, Half output) {
    InverseProductSumBottom<K> bottom{};
    for (std::size_t k = 0; k < K; ++k) bottom.terms[k] = {{tables.roots, tables.inverse_roots, pairs[k].b.data()}, pairs[k].a.data()};
    inverse_with(out, tables, bottom, kInverseScales[1][std::countr_zero(out.size())], output);
}

// t = c a for transforms (or coefficients) a, canonical.
inline void multiply_constant(std::span<const std::uint32_t> a, std::uint32_t c, std::span<std::uint32_t> t) {
    const Factor f(c);
    for (std::size_t i = 0; i < a.size(); i += 8) store(t.data() + i, reduce(times(load(a.data() + i), f), kP));
}

// Level T - 3, one-dimensional in y: Q_(T-3) = sum_(k < 8) x^k q_k(y) at stride 16 in level T - 3
// (rows 0 .. m/8; q_0 = 1, q_k(0) = 0). Keeps the transforms of length m/4 of c_k = (-1)^k q_k,
// 0 < k < 8, as the level, and writes c'_k = (-1)^k q'_k for Q_(T-2) = Q_(T-3)(x) Q_(T-3)(-x) mod u^4
// = 1 + u q'_1 + u^2 q'_2 + u^3 q'_3 (u = x^2), coefficients 1 .. m/4, into c[k] (k = 1, 2, 3):
//   c'_1 = c1^2 - 2 c2,  c'_2 = c2^2 - 2 c1 c3 + 2 c4,  c'_3 = c3^2 + 2 c1 c5 - 2 c2 c4 - 2 c6.
// The products have degree <= m/4 and no y^0 term: mod (y^(m/4) - 1), their y^(m/4) lands on y^0.
inline void third_last_level(const Transform& t, const Levels& levels, const std::span<std::uint32_t> (&c)[4]) {
    const std::size_t m = levels.m, quarter = m / 4, eighth = m / 8;
    const std::span<const std::uint32_t> q = levels.level(levels.lg - 3);
    const std::span<std::uint32_t> temporary = levels.level(levels.lg - 1);  // filled after this level
    std::span<std::uint32_t> coefficients[8], tc[8];
    for (std::size_t k = 1; k < 8; ++k) {
        coefficients[k] = temporary.subspan((k - 1) * Arena::footprint(eighth + 1), eighth + 1);
        tc[k] = levels.column_transform(k);
    }
    for (std::size_t r = 0; r < eighth; r += 8) {  // rows r .. r + 7, transposed
        Vec x[8];
#pragma GCC unroll 8
        for (std::size_t i = 0; i < 8; ++i) x[i] = load(q.data() + 16 * (r + i));
        transpose(x);
#pragma GCC unroll 7
        for (std::size_t k = 1; k < 8; ++k) store(coefficients[k].data() + r, k % 2 ? negate(x[k]) : x[k]);
    }
    for (std::size_t k = 1; k < 8; ++k) {
        const std::uint32_t x = q[16 * eighth + k];
        coefficients[k][eighth] = k % 2 && x ? kP - x : x;
    }
    for (std::size_t k = 1; k < 8; ++k) t.forward(coefficients[k], 0, tc[k]);  // over q
    std::span<std::uint32_t> twice[3], square[4];  // 2 c5, -2 c3, -2 c4; the product sums
    const std::span<std::uint32_t> sums = temporary.subspan(7 * Arena::footprint(eighth + 1));
    for (std::size_t i = 0; i < 3; ++i) twice[i] = sums.subspan(i * Arena::footprint(quarter), quarter);
    for (std::size_t k = 1; k < 4; ++k) square[k] = sums.subspan((k + 2) * Arena::footprint(quarter), quarter);
    multiply_constant(tc[5], 2, twice[0]), multiply_constant(tc[3], kP - 2, twice[1]), multiply_constant(tc[4], kP - 2, twice[2]);
    const Transform::Pair first[1] = {{tc[1], tc[1]}}, second[2] = {{tc[2], tc[2]}, {tc[1], twice[1]}},
                          third[3] = {{tc[3], tc[3]}, {tc[1], twice[0]}, {tc[2], twice[2]}};
    t.inverse_product_sum(first, square[1]);
    t.inverse_product_sum(second, square[2]);
    t.inverse_product_sum(third, square[3]);
    const std::uint32_t weight[4] = {0, kP - 2, 2, kP - 2};
    for (std::size_t k = 1; k < 4; ++k) {  // c[k][i] = square[k][i mod m/4] + weight[k] c_2k[i]
        const std::span<const std::uint32_t> linear = coefficients[2 * k];
        const Factor w(weight[k]);
        for (std::size_t i = 0; i < quarter; i += 8) {
            const Vec x = load(square[k].data() + i);
            store(c[k].data() + i, i < eighth ? canonical(add(x, reduce(times(load(linear.data() + i), w), kP))) : x);
        }
        const std::uint64_t last = c[k][eighth] + std::uint64_t(weight[k]) * linear[eighth];
        c[k][eighth] = std::uint32_t(last % kP);
        c[k][quarter] = c[k][0];
        c[k][0] = 0;
        std::fill(c[k].begin() + std::ptrdiff_t(quarter + 1), c[k].end(), 0);
    }
}

// Level T - 3 of compose, one-dimensional in y: from P_(T-2) = sum_(j < 4) x^j P_j(y) (p[j]: m/4
// coefficients each), rows m/8 .. m/4 - 1 of R_c = [c even] P_(c/2) + sum_(2j + k = c, k > 0) P_j c_k
// for c < 8 (products mod (y^(m/4) - 1), c_k as in third_last_level) into out at stride 16 from
// out[2m]: P_(T-3) reversed, level T - 4's input. work: 11 spans of m/4 (the transforms of p and
// the R_c). out must not overlap p or work.
inline void third_last_level_transposed(const Transform& t, const Levels& levels, const std::span<const std::uint32_t> (&p)[4],
                                        std::span<std::uint32_t> work, std::span<std::uint32_t> out) {
    const std::size_t m = levels.m, quarter = m / 4, eighth = m / 8;
    std::span<std::uint32_t> tp[4], r[8];
    for (std::size_t j = 0; j < 4; ++j) {
        tp[j] = work.subspan(j * Arena::footprint(quarter), quarter);
        t.forward(p[j], 0, tp[j]);
    }
    for (std::size_t c = 1; c < 8; ++c) {
        r[c] = work.subspan((c + 3) * Arena::footprint(quarter), quarter);
        Transform::Pair pairs[4];
        std::size_t count = 0;
        for (std::size_t j = 0; j < 4 && 2 * j < c; ++j) pairs[count++] = {tp[j], levels.column_transform(c - 2 * j)};
        if (count < 4) t.inverse_product_sum(std::span(pairs, count), r[c], Half::kUpper);
        else inverse_product_sum<4>(levels.tables, pairs, r[c], Half::kUpper);
    }
    for (std::size_t i = eighth; i < quarter; i += 8) {  // rows i .. i + 7 from the columns
        Vec x[8];
        x[0] = load(p[0].data() + i);
#pragma GCC unroll 7
        for (std::size_t c = 1; c < 8; ++c) x[c] = c % 2 ? load(r[c].data() + i) : canonical(add(load(r[c].data() + i), load(p[c / 2].data() + i)));
        transpose(x);
#pragma GCC unroll 8
        for (std::size_t j = 0; j < 8; ++j) store(out.data() + 2 * m + 16 * (i - eighth + j), x[j]);
    }
}

// The transforms of all levels of g. t: lg_max >= levels.lg + 1.
//  - Level 0, Q_0 = 1 - y g: G = T_2m(g); with u = x^2, g(x) g(-x) = v(u) from G by LevelBottom's
//    pairs, and Q_1 = 1 - 2y ge(u) + y^2 v(u) mod u^(m/2), g = ge(x^2) + x go(x^2).
//  - Level 1: first_level.
//  - Levels 2 .. T - 4: Q_s at stride 2L has x below L (vector bit T - s - 3 zero: pruned forward);
//    Q_(s+1) keeps v at stride L for x below L / 2 (bit T - s - 4: pruned inverse).
//  - Level T - 3: third_last_level gives Q_(T-2) = 1 + x q1 + x^2 q2 + x^3 q3, deg q_k <= m/4.
//    Then Q_(T-1) = 1 + x q with q = 2 q2 - q1^2 (deg <= m/2; q1^2 has no y^0 term, so its
//    y^(m/2) wraps onto y^0).
inline void build_levels(const Transform& t, std::span<const std::uint32_t> g, Levels& levels) {
    const std::size_t m = levels.m;
    const std::span<std::uint32_t> v = levels.level(3).first(m), q0 = levels.level(0).first(2 * m);
    std::fill(q0.begin(), q0.end(), 0);
    std::copy(g.begin() + std::ptrdiff_t(std::min<std::size_t>(g.size(), 1)), g.begin() + std::ptrdiff_t(std::min(g.size(), m)),
              q0.begin() + 1);
    const Tables& tables = levels.tables;
    forward_with(q0, m, tables, LevelBottom{&tables, v.data()});
    inverse_with(v, tables, InverseBottom{tables.inverse_roots, v.data()}, graeffe_scale(levels.lg), Half::kBoth);
    first_level(t, g, levels);
    for (int s = 2; s + 3 < levels.lg; ++s) {  // Q_s: rows 0 .. Y at stride 2L; V in level s + 1
        const std::size_t stride = 2 * (m >> s), pad = std::size_t(levels.lg - s - 3);
        const std::span<std::uint32_t> next = levels.level(s + 1).first(2 * m);
        forward_pruned(levels.level(s), ((std::size_t(1) << s) + 1) * stride, pad, tables, LevelBottom{&tables, next.data()});
        inverse_pruned(next, pad - 1, tables, InverseBottom{tables.inverse_roots, next.data()}, graeffe_scale(levels.lg + 1));
        next_level(levels.level(s + 1), stride / 2, std::size_t(2) << s);
    }
    std::span<std::uint32_t> c[4];  // c[k] = (-1)^k q_k of Q_(T-2)
    for (std::size_t k = 1; k < 4; ++k) c[k] = levels.level(levels.lg - 2).subspan((k - 1) * Arena::footprint(m / 2), m / 2);
    third_last_level(t, levels, c);
    const std::span<std::uint32_t> q = levels.level(levels.lg - 1).first(m);  // -q_(T-1)
    std::fill(q.begin(), q.end(), 0);
    for (std::size_t i = 0; i < m / 4; i += 8) store(q.data() + i, negate(twice_mod(load(c[2].data() + i))));  // c[2][0] = 0
    q[m / 4] = minus_twice(c[2][m / 4]);
    const std::span<std::uint32_t> square = levels.level(levels.lg - 1).subspan(Arena::footprint(m), m / 2);  // q1^2
    for (std::size_t k = 1; k < 4; ++k) t.forward(c[k]);
    t.inverse_product(c[1], c[1], square);
    for (std::size_t i = 0; i < m / 2; i += 8) store(q.data() + i, reduce(add(load(q.data() + i), load(square.data() + i)), kP));
    const std::uint32_t top = q[m / 2] + q[0];  // square's y^(m/2) wrapped onto y^0, where q is zero
    q[m / 2] = top >= kP ? top - kP : top;
    q[0] = 0;
    t.forward(q);
}

}  // namespace detail

// Transform length compose() uses for n coefficients: the Transform needs lg_max >= this.
inline int compose_log(std::size_t n) {
    if (n <= detail::kComposeBase) return Transform::kMinLog;
    return std::countr_zero(detail::compose_length(n)) + 1;
}

// Scratch words for compose() of n coefficients.
inline std::size_t compose_scratch(std::size_t n) {
    if (n <= detail::kComposeBase) return 0;
    return detail::Levels::scratch(detail::compose_length(n));
}

// h = f(g) mod x^n for n = h.size() >= 1 and g[0] = 0 (if g is not empty); coefficients past
// f.size() and g.size() are zero. scratch: compose_scratch(n) words, 32-byte aligned (from an
// Arena). t: lg_max >= compose_log(n). f, g and h must not overlap.
//
// Transposed power projection: with m = 2^T >= n, the transpose of w -> ([x^(m-1)] w g^i)_i maps f
// to h reversed. Level s maps P_(s+1) (L / 2 by 2Y coefficients) to P_s (L by Y):
// P_s[a][b] = sum P_(s+1)[(a + c - 1) / 2][b + e] Q_s(-x)[c][e] over odd a + c. With P_(s+1)
// reversed in x and y (stored at stride L), this is R = P(z^2) Q_s(-z) mod (z^4m - 1): P_s[a][b] =
// R[L - 1 - a][2Y - 1 - b], so rows Y .. 2Y - 1 of R, x below L, are P_s reversed in x and y, the
// input of level s - 1. P_T = f (one row in x); h[k] = P_0[m - 1 - k][0] = R[k][1] at level 0.
// The first two and the last three levels are one-dimensional:
//  - level T - 1: P = f reversed, R = p(y) (1 - x q(y)): rows y in [m/2, m) of p and -p q;
//  - level T - 2: P = p0(y) + x^2 p1(y), R = P Q_(T-2)(-x) mod x^4 by columns;
//  - level T - 3: third_last_level_transposed;
//  - level 1: first_level_transposed;
//  - level 0: P = p0(x) + y p1(x), R's row 1 = p1(x^2) - p0(x^2) g(-x) = h.
// Level s's transforms are pruned (composition.hpp's levels): P_(s+1) at stride L has x below L / 2
// (vector bit T - s - 4 zero), and of R only x below L is used.
inline void compose(const Transform& t, std::span<const std::uint32_t> f, std::span<const std::uint32_t> g,
                    std::span<std::uint32_t> h, std::span<std::uint32_t> scratch) {
    const std::size_t n = h.size();
    if (n <= detail::kComposeBase) return detail::compose_direct(f, g, h);
    detail::Levels levels(detail::compose_length(n), scratch);
    detail::build_levels(t, g, levels);
    const std::size_t m = levels.m;
    const int lg = levels.lg;
    // Level T - 1: columns p0 = p[m/2, m), p1 = (-p q)[m/2, m) of P_(T-2), after level T - 1's
    // transform in its slot.
    const std::span<std::uint32_t> last = levels.level(lg - 1);
    const std::span<std::uint32_t> p = last.subspan(Arena::footprint(m), m), pq = last.subspan(2 * Arena::footprint(m), m);
    {  // p[i] = f[m - 1 - i]
        const std::size_t size = std::min(f.size(), m);
        std::fill(p.begin(), p.end() - std::ptrdiff_t(size), 0);
        std::uint32_t* const to = p.data() + (m - size);
        const detail::Vec reverse = _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0);
        std::size_t j = 0;
        for (; j + 8 <= size; j += 8) {
            const detail::Vec x = _mm256_loadu_si256(reinterpret_cast<const detail::Vec*>(f.data() + size - 8 - j));
            _mm256_storeu_si256(reinterpret_cast<detail::Vec*>(to + j), _mm256_permutevar8x32_epi32(x, reverse));
        }
        for (; j < size; ++j) to[j] = f[size - 1 - j];
    }
    t.cyclic_product(p, 0, pq, last.first(m), Half::kUpper);
    // Level T - 2, length m/2: columns r0 = p0, r1 = -p0 q1, r2 = p1 + p0 q2, r3 = -p1 q1 - p0 q3 of
    // P_(T-2), rows [m/4, m/2): r1 and r2 in the lower halves of p and pq, the transforms t0, t1 of
    // p0, p1 and r3 in level T - 1's slot too. Then level T - 3, its work in level T - 2's slot, its
    // output in the upper half of level T - 3's slot.
    {
        const std::size_t h = m / 2, quarter = m / 4;
        const std::span<std::uint32_t> p0 = p.subspan(h), p1 = pq.subspan(h), t0 = last.first(h), t1 = last.subspan(Arena::footprint(h), h);
        const std::span<std::uint32_t> c = levels.level(lg - 2);
        const auto column = [&](std::size_t k) { return c.subspan((k - 1) * Arena::footprint(h), h); };
        const std::span<std::uint32_t> r1 = p.first(h), r2 = pq.first(h), r3 = last.subspan(3 * Arena::footprint(m), h);
        t.forward(p0, 0, t0);
        t.forward(p1, 0, t1);
        t.inverse_product(t0, column(1), r1, Half::kUpper);
        t.inverse_product(t0, column(2), r2, Half::kUpper);
        const Transform::Pair pairs[2] = {{t1, column(1)}, {t0, column(3)}};
        t.inverse_product_sum(pairs, r3, Half::kUpper);
        for (std::size_t i = quarter; i < h; i += 8)
            detail::store(r2.data() + i, detail::reduce(detail::add(detail::load(p1.data() + i), detail::load(r2.data() + i)), kModulus));
        const std::span<const std::uint32_t> columns[4] = {p0.subspan(quarter), r1.subspan(quarter), r2.subspan(quarter),
                                                           r3.subspan(quarter)};
        detail::third_last_level_transposed(t, levels, columns, levels.level(lg - 2), levels.level(lg - 3));
    }
    // Level s reads P_(s+1) from the upper half of in and writes R to out, a slot no longer read.
    std::span<std::uint32_t> in = levels.level(lg - 3);
    const std::uint32_t scale = detail::kInverseScales[1][lg + 2];
    for (int s = lg - 4; s >= 2; --s) {
        const std::span<std::uint32_t> x = in.subspan(2 * m), out = levels.level(s == lg - 4 ? lg - 2 : s + 1);
        const std::size_t pad = std::size_t(lg - s - 3);
        detail::forward_pruned(x, 2 * m, pad - 1, levels.tables, detail::ForwardBottom{levels.tables.roots});
        detail::inverse_pruned(out, pad, levels.tables, detail::CompositionBottom{&levels.tables, x.data(), levels.level(s).data()},
                               scale, Half::kUpper);
        in = out;
    }
    detail::first_level_transposed(t, levels, in, levels.level(2));
    in = levels.level(2);
    const std::span<std::uint32_t> out = levels.level(1);
    // Level 0: p0 = in[2m, 3m), p1 = in[3m, 4m) (x below m/2).
    const std::span<std::uint32_t> p0 = in.subspan(2 * m, m), r = out.first(2 * m);
    t.forward(p0.first(m / 2), 0, p0);
    detail::inverse_with(r, levels.tables, detail::CompositionBottom{&levels.tables, p0.data(), levels.level(0).data()},
                         detail::kInverseScales[1][levels.lg + 1], Half::kLower);
    std::size_t k = 0;
    for (; k + 16 <= n; k += 16) {  // h[2i] = p1[i] - r[2i], h[2i + 1] = -r[2i + 1]
        detail::Vec a[2];
        detail::spread(detail::load(in.data() + 3 * m + k / 2), a);
        for (std::size_t t = 0; t < 2; ++t)
            _mm256_storeu_si256(reinterpret_cast<detail::Vec*>(h.data() + k + 8 * t), detail::difference(a[t], detail::load(r.data() + k + 8 * t)));
    }
    for (; k < n; ++k) {
        const std::uint32_t a = k % 2 ? 0 : in[3 * m + k / 2];
        h[k] = a >= r[k] ? a - r[k] : a + kModulus - r[k];
    }
}

}  // namespace poly

namespace poly {

namespace detail {

// m = 2^T for n > kComposeBase outputs: at least 512, so that level T - 3's transforms (length
// m/4) have at least 128 words.
inline std::size_t projection_length(std::size_t n) { return std::bit_ceil(std::max<std::size_t>(n, 512)); }

// a[k] = [x^(n-1)] g^k for k < n = a.size() <= kComposeBase, from the powers of g.
inline void projection_direct(std::span<const std::uint32_t> g, std::span<std::uint32_t> a) {
    const std::size_t n = a.size();
    std::uint32_t power[kComposeBase] = {1}, next[kComposeBase];  // g^k mod x^n
    for (std::size_t k = 0; k < n; ++k) {
        a[k] = power[n - 1];
        for (std::size_t i = 0; i < n; ++i) {
            std::uint64_t c = 0;  // fewer than kComposeBase terms < P
            for (std::size_t j = 1; j <= i && j < g.size(); ++j) c += std::uint64_t(g[j]) * power[i - j] % kP;
            next[i] = std::uint32_t(c % kP);
        }
        std::copy_n(next, n, power);
    }
}

// [x1 x3 x5 x7 y1 y3 y5 y7].
inline Vec odd_lanes(Vec x, Vec y) {
    const Vec t = _mm256_castps_si256(_mm256_shuffle_ps(_mm256_castsi256_ps(x), _mm256_castsi256_ps(y), 0xDD));
    return _mm256_permute4x64_epi64(t, 0xD8);
}

// out[j] = op(b[2j + offset]) (kAdd: out[j] + op(...) mod P) for j < out.size(), where b[i] counts
// as 0 outside [lo, hi), hi <= b.size(). op maps canonical lanes to canonical lanes and 0 to 0.
template <bool kAdd, class Op>
void even_terms(std::span<const std::uint32_t> b, std::size_t lo, std::size_t hi, std::ptrdiff_t offset,
                std::span<std::uint32_t> out, const Op& op) {
    const auto scalar = [&op](std::uint32_t x) {
        return std::uint32_t(_mm_cvtsi128_si32(_mm256_castsi256_si128(op(_mm256_set1_epi32(int(x))))));
    };
    const auto put = [&out](std::size_t j, std::uint32_t x) {
        if constexpr (kAdd) out[j] = out[j] + x >= kP ? out[j] + x - kP : out[j] + x;
        else out[j] = x;
    };
    const auto at = [offset](std::size_t j) { return std::ptrdiff_t(2 * j) + offset; };
    const auto first = [&](std::size_t i) {  // the least j with 2j + offset >= i, at most out.size()
        const std::ptrdiff_t d = std::ptrdiff_t(i) - offset;
        return std::min(out.size(), d <= 0 ? std::size_t(0) : std::size_t(d + 1) / 2);
    };
    const std::size_t begin = first(lo), end = std::max(begin, first(hi));
    if constexpr (!kAdd) {
        std::fill(out.begin(), out.begin() + std::ptrdiff_t(begin), 0);
        std::fill(out.begin() + std::ptrdiff_t(end), out.end(), 0);
    }
    std::size_t j = begin;
    for (; j + 8 <= end && std::size_t(at(j)) + 16 <= b.size(); j += 8) {
        const std::uint32_t* from = b.data() + at(j);
        Vec x = op(even_lanes(load_unaligned(from), load_unaligned(from + 8)));
        if constexpr (kAdd) x = reduce(add(load_unaligned(out.data() + j), x), kP);
        store_unaligned(out.data() + j, x);
    }
    for (; j < end; ++j) put(j, scalar(b[std::size_t(at(j))]));
}

// out[i] = x[i] + y[i] mod P for i < out.size() (multiples of 8; aligned spans).
inline void add_into(std::span<const std::uint32_t> x, std::span<const std::uint32_t> y, std::span<std::uint32_t> out) {
    for (std::size_t i = 0; i < out.size(); i += 8) store(out.data() + i, reduce(add(load(x.data() + i), load(y.data() + i)), kP));
}

// The bottom of the forward transform of Q_s (length 4m): forward butterflies, then per pair of
// leaves 2k, 2k + 1 (moduli z^8 -+ s, s = r[k]) the leaves of V = Q_s(x) Q_s(-x) and of
// W = the odd part of P(x) Q_s(-x), from p, P's transform (canonical leaves): mod (u^4 -+ s),
// u = z^2, A and B by graeffe_leaf and product_leaf; leaf k of the transform of length 2m is
// (A + B) + u^4 (A - B) / s, which is twice the CRT of A and B. With the 2^-32 of the products,
// V and W come out times 2^-31, in [0, 2P); their inverse transforms undo it. Leaf k goes to
// v + 8k and w + 8k. Pairs go 8 at a time, one per lane, after their leaves are read, so v may be
// Q's array and w may be p: each writes below the leaves read so far.
struct ProjectionBottom {
    static constexpr bool kForward = true, kInverse = false;
    const Tables* tables;
    const std::uint32_t* p;
    std::uint32_t *v, *w;

    void operator()(std::uint32_t* a, std::size_t count, std::size_t first) const {
        ForwardBottom{tables->roots}(a, count, first);
        for (std::size_t i = 0; i < count; i += 4) pairs(a + 32 * i, 2 * (first + i));
    }

    // 8 pairs from Q's leaves at q, the first pair k (a multiple of 8). Flattened: GCC kept the
    // transposes as calls, with every vector spilled around them.
    [[gnu::flatten]] void pairs(const std::uint32_t* q, std::size_t k) const {
        const PairWeights weights(*tables, k);
        Vec va[4], vb[4], wa[4], wb[4];
        leaves<false>(q, p + 16 * k, weights.s, va, wa);
        leaves<true>(q + 8, p + 16 * k + 8, weights.s, vb, wb);
        combine_pairs(va, vb, weights.inverse, v + 8 * k);
        combine_pairs(wa, wb, weights.inverse, w + 8 * k);
    }

    // V and W mod (u^4 - t) for t = s (or -s if kNegative) of the 8 leaves at q and p, times 2^-32.
    template <bool kNegative>
    [[gnu::noinline, gnu::flatten]] static void leaves(const std::uint32_t* q, const std::uint32_t* p, const Factors& s,
                                                       Vec (&v)[4], Vec (&w)[4]) {
        Vec c[8], a[8], tc[8];
        load_leaves(q, c), load_leaves(p, a);
        scaled_leaves<kNegative>(c, s, 2, tc);
        graeffe_leaf(c, tc, v);
        product_leaf<1>(a, c, tc, w);
    }
};

// The outputs at 0 and h of inverse_h1 on the quarters of h vectors at a (x below L/2 of a block of
// 4h vectors), to out. Inputs and outputs below 2P.
inline void inverse_lower(const std::uint32_t* a, std::size_t h, const Group& w, std::uint32_t* out) {
    for (std::size_t i = 0; i < 8 * h; i += 8) {
        const Vec f0 = load(a + i), f1 = load(a + i + 8 * h), f2 = load(a + i + 16 * h), f3 = load(a + i + 24 * h);
        store(out + i, low(add(low(add(f0, f1)), low(add(f2, f3)))));
        store(out + i + 8 * h, low(add(times(diff(f0, f1), w.y), times(diff(f2, f3), w.z))));
    }
}

// forward_h1 on the quarters of h vectors at a from in (quarters 0 and 1; 2 and 3 are zero).
// Inputs below 4P, outputs below 4P.
inline void forward_lower(const std::uint32_t* in, std::size_t h, const Group& w, std::uint32_t* a) {
    for (std::size_t i = 0; i < 8 * h; i += 8) {
        const Vec u = low(load(in + i)), b = load(in + i + 8 * h), yb = times(b, w.y), zb = times(b, w.z);
        store(a + i, add(u, yb)), store(a + i + 8 * h, diff(u, yb));
        store(a + i + 16 * h, add(u, zb)), store(a + i + 24 * h, diff(u, zb));
    }
}

// From level s to level s + 1 without the y levels of the first half (lib/poly/notes.md, Power
// projection). a: 4m words; a[0, 2m) holds the leaves of level s's V (or W), the transform of
// length 2m at stride L: 2Y blocks of L words, block j the transform of V mod (u^L - w_j) by the
// levels within the block (group j at that size, in the transforms of length 2m and 4m). Level
// s + 1 (stride L, 4Y rows) needs the transform of length 4m of Q = V with x below L/2:
//  - its first half, Q mod (y^2Y - 1): per block, the inverse levels within the block (outputs
//    x < L/2 only, to a copy at a[2m, 4m)) and the forward levels within the block, with bottom;
//  - its second half, Q mod (y^2Y + 1): the inverse y levels of the copies (columns x < L/2) give
//    Q's rows mod (y^2Y - 1); for Q of a denominator, row 0 wraps row 2Y onto the true row 0 = 1, so
//    row 0 becomes 2 - row 0 (fix); then the forward of the upper half, with bottom.
// Against an inverse of length 2m and a forward of length 4m, the first half skips its y levels.
// Factors: the levels within a block multiply by L/8 and the y levels by 2Y (y_scale: (2Y)^-1),
// so the result is (L/8) c times the true transform when the leaves are c times V's.
template <class Bottom>
class Doubling {
public:
    // block = L/8 >= 4 vectors.
    Doubling(std::span<std::uint32_t> a, std::size_t block, const Tables& tables, const Bottom& bottom)
        : a_(a.data()), half_(a.size() / 2), block_(block), b_(std::size_t(std::countr_zero(block)) - 1),
          aligned_(std::countr_zero(block) % 2 == 0), tables_(tables), bottom_(bottom),
          inverse_(tables.roots, tables.inverse_roots, InverseBottom{tables.inverse_roots, a.data()}),
          forward_(tables.roots, tables.inverse_roots, bottom) {}

    // fix: 2c for a denominator whose true row 0 is c (the transform's factor), 0 for a numerator.
    void run(std::uint32_t y_scale, std::uint32_t fix) const {
        std::uint32_t* const copy = a_ + half_;
        const std::size_t nv = half_ / 8, chunk = std::max<std::size_t>(block_, 16);
        for (std::size_t c = 0; c < nv; c += chunk) {
            for (std::size_t j = c / block_; j < (c + chunk) / block_; ++j) {
                inverse_x(a_ + 8 * block_ * j, j, copy + 8 * block_ * j);
                forward_x(copy + 8 * block_ * j, j, a_ + 8 * block_ * j);
            }
            if (block_ < 16) bottom_(a_ + 8 * c, chunk / 4, c / 4);  // blocks of one or two groups of h = 1
        }
        inverse_y(copy, y_scale);
        if (fix) {
            for (std::size_t i = 0; i < 4 * block_; i += 8) store(copy + i, negate(load(copy + i)));
            copy[0] = fix >= kP - copy[0] ? fix - (kP - copy[0]) : fix + copy[0];
        }
        forward_upper();
    }

private:
    // Block j at a: its inverse levels, the outputs x < L/2 to out (below 2P).
    void inverse_x(std::uint32_t* a, std::size_t j, std::uint32_t* out) const {
        if (block_ == 4) {  // one group of h = 1
            inverse_.visit(a, 4, j);
            std::copy_n(a, 16, out);
        } else if (aligned_) {  // a radix-4 group
            const std::size_t h = block_ / 4;
            for (std::size_t t = 0; t < 4; ++t) inverse_.visit(a + 8 * t * h, h, 4 * j + t);
            inverse_lower(a, h, Group(tables_.inverse_roots, j), out);
        } else {  // half of radix-4 group j / 2: a radix-2 level (the lower output needs no twiddle)
            const std::size_t h = block_ / 2;
            inverse_.visit(a, h, 2 * j);
            inverse_.visit(a + 8 * h, h, 2 * j + 1);
            for (std::size_t i = 0; i < 8 * h; i += 8) store(out + i, low(add(load(a + i), load(a + i + 8 * h))));
        }
    }

    // Block j at a: its forward levels from in (x < L/2; the rest zero), with the bottom unless
    // the block holds fewer than 4 groups of h = 1 (run() calls it for 16 vectors).
    void forward_x(const std::uint32_t* in, std::size_t j, std::uint32_t* a) const {
        if (block_ == 4) {
            std::copy_n(in, 16, a);
            std::fill_n(a + 16, 16, 0);
        } else if (aligned_) {
            const std::size_t h = block_ / 4;
            forward_lower(in, h, Group(tables_.roots, j), a);
            if (h == 4) return bottom_(a, 4, 4 * j);
            for (std::size_t t = 0; t < 4; ++t) forward_.visit(a + 8 * t * h, h, 4 * j + t);
        } else {  // radix 2 with a zero upper input: both outputs are the lower input
            const std::size_t h = block_ / 2;
            for (std::size_t i = 0; i < 8 * h; i += 8) {
                const Vec x = load(in + i);
                store(a + i, x), store(a + i + 8 * h, x);
            }
            if (h == 4) return;
            forward_.visit(a, h, 2 * j);
            forward_.visit(a + 8 * h, h, 2 * j + 1);
        }
    }

    // The inverse levels of group k (nv vectors at a) above the blocks, columns x < L/2.
    void above(std::uint32_t* a, std::size_t nv, std::size_t k) const {
        if (nv == block_) return;
        if (nv == 2 * block_) {  // the radix-2 level of radix-4 group k: (u + v, (u - v) x)
            const Factor x = entry(tables_.inverse_roots, k);
            for (std::size_t i = 0; i < 4 * block_; i += 8) {
                const Vec u = load(a + i), v = load(a + i + 8 * block_);
                store(a + i, low(add(u, v))), store(a + i + 8 * block_, times(diff(u, v), x));
            }
            return;
        }
        const std::size_t h = nv / 4;
        for (std::size_t t = 0; t < 4; ++t) above(a + 8 * t * h, h, 4 * k + t);
        inverse_columns(a, h, b_, tables_.inverse_roots, k);
    }

    // The inverse y levels of the transform of length 2m at a (canonical output times scale, as
    // inverse_pruned's top). Pruned forwards run groups of at most 64 vectors unpruned, so for
    // b <= 5 the level holding b (h = 16 or less) reads the other columns too: they are zeroed.
    void inverse_y(std::uint32_t* a, std::uint32_t scale) const {
        const std::size_t nv = half_ / 8, width = std::size_t(1) << b_;
        const bool zero = b_ <= 5;
        Vec* const v = reinterpret_cast<Vec*>(a);
        const Factor s(scale);
        const auto scaled = [&s](Vec x) { return reduce(times(x, s), kP); };
        const Vec z0 = _mm256_setzero_si256();
        if (std::countr_zero(nv) % 2 == 0) {
            const std::size_t h = nv / 4;
            for (std::size_t t = 0; t < 4; ++t) above(a + 8 * t * h, h, t);
            const Factor z(tables_.inverse_roots[1], tables_.inverse_roots[9]);
            for (std::size_t c = 0; c < h; c += 2 * width) {
                for (std::size_t j = c; j < c + width; ++j) {
                    const Vec x0 = v[j], x1 = v[j + h], x2 = v[j + 2 * h], x3 = v[j + 3 * h];
                    const Vec ab = low(add(x0, x1)), cd = low(add(x2, x3));
                    const Vec amb = low(diff(x0, x1)), cmd = times(diff(x2, x3), z);
                    v[j] = scaled(add(ab, cd)), v[j + h] = scaled(add(amb, cmd));
                    v[j + 2 * h] = scaled(diff(ab, cd)), v[j + 3 * h] = scaled(diff(amb, cmd));
                }
                if (zero)
                    for (std::size_t j = c + width; j < c + 2 * width; ++j) v[j] = v[j + h] = v[j + 2 * h] = v[j + 3 * h] = z0;
            }
        } else {
            const std::size_t h = nv / 2;
            above(a, h, 0);
            above(a + 8 * h, h, 1);
            for (std::size_t c = 0; c < h; c += 2 * width) {
                for (std::size_t j = c; j < c + width; ++j) {
                    const Vec x0 = v[j], x1 = v[j + h];
                    v[j] = scaled(add(x0, x1)), v[j + h] = scaled(diff(x0, x1));
                }
                if (zero)
                    for (std::size_t j = c + width; j < c + 2 * width; ++j) v[j] = v[j + h] = z0;
            }
        }
    }

    // The second half of the transform of length 4m from the rows mod (y^2Y + 1) at a[2m, 4m):
    // the top level's outputs of that half (as forward_pruned's top), then pruned forwards.
    void forward_upper() const {
        const std::size_t nv = half_ / 4, width = std::size_t(1) << b_;  // vectors of length 4m
        const Pruned<Bottom> pruned(tables_, bottom_, b_);
        if (std::countr_zero(nv) % 2 == 0) {  // radix-4 identity group: outputs 2, 3 = r0 +- z r1
            const std::size_t h = nv / 4;
            Vec* const v = reinterpret_cast<Vec*>(a_);
            const Factor z(tables_.roots[1], tables_.roots[9]);
            for (std::size_t c = 0; c < h; c += 2 * width)
                for (std::size_t j = c; j < c + width; ++j) {
                    const Vec x = v[2 * h + j], y = times(v[3 * h + j], z);
                    v[2 * h + j] = add(x, y), v[3 * h + j] = diff(x, y);
                }
            pruned.forward(a_ + 16 * h, h, 2);
            pruned.forward(a_ + 24 * h, h, 3);
        } else {  // radix 2: the upper output is the input
            pruned.forward(a_ + 4 * nv, nv / 2, 1);
        }
    }

    std::uint32_t* a_;
    std::size_t half_, block_, b_;
    bool aligned_;
    const Tables& tables_;
    Bottom bottom_;
    Recursion<InverseBottom> inverse_;
    Recursion<Bottom> forward_;
};

// Levels 0 and 1, one-dimensional in x, into q and p (length 4m each), ending in level 2's
// layout (stride m/2: Q_2 rows 0 .. 4, P_2 rows 0 .. 3, x below m/4; the rest of each row is not
// read by the pruned forward transforms).
// Level 0: Q_0 = 1 - y g, P_0 = x^e (e = m - n); LevelBottom on the transform of g at 2m gives
// v = g(x) g(-x) as a series in u = x^2. Level 1, series in x of length m/2:
// Q_1 = 1 + y q1 + y^2 q2 with q1 = -2 ge (g = ge(x^2) + x go(x^2)) and q2 = v, and
// P_1 = p0 + y p1 with p0 = x^d if e = 2d + 1 (else 0) and p1[j] = -(-1)^i g_i for i = 2j + 1 - e
// (the sign is the same for all j).
// With G(a) = a(x) a(-x) and E(a, b), O(a, b) the even part and the odd part (over x) of
// a(x) b(-x), all series in u, and ae, ao the even and odd parts of a:
//   Q_2 = 1 + 2y q1e + y^2 (2 q2e + G(q1)) + 2y^3 E(q1, q2) + y^4 G(q2),
//   P_2 = p0o + y (p1o + O(p0, q1)) + y^2 (O(p1, q1) + O(p0, q2)) + y^3 O(p1, q2), mod u^(m/4).
// O(p0, b) is a shift of b: coefficient i is (-1)^j b[j] for j = 2i + 1 - d. The five products:
// FirstLevelProducts on the transforms of q1, q2, p1 at m, inverses at m/2 (lower half). In units
// of h = m/2: q holds the transforms of q2 and q1 (q[0, 4h)), the coefficients of p1 at q[4h, 5h),
// O(p1, q1), O(p1, q2) at q[5h, 7h) and the coefficients of q1 at q[7h, 8h); p the transform of
// p1 (p[0, 2h)), G(q1), G(q2), E(q1, q2) at p[4h, 7h) and q2 at p[7h, 8h). P_2 goes to p[0, 4h),
// then Q_2 to q[0, 5h).
inline void projection_first_levels(const Transform& t, const Tables& tables, std::span<const std::uint32_t> g,
                                    std::size_t n, std::span<std::uint32_t> q, std::span<std::uint32_t> p) {
    const std::size_t m = q.size() / 4, h = m / 2, quarter = m / 4, e = m - n, size = std::min(n, g.size());
    const auto identity = [](Vec x) { return x; };
    const auto negated = [](Vec x) { return negate(x); };
    const auto doubled = [](Vec x) { return twice_mod(x); };
    const auto minus_twice = [](Vec x) { return negate(twice_mod(x)); };
    const auto row = [h, quarter](std::span<std::uint32_t> a, std::size_t k) { return a.subspan(k * h, quarter); };

    if (size > 0) {
        q[0] = 0;
        std::copy(g.begin() + 1, g.begin() + std::ptrdiff_t(size), q.begin() + 1);
    }
    forward_with(q.first(2 * m), size, tables, LevelBottom{&tables, q.data()});
    inverse_with(q.first(m), tables, InverseBottom{tables.inverse_roots, q.data()}, graeffe_scale(std::countr_zero(m)),
                 Half::kBoth);  // v
    const std::span<std::uint32_t> q2 = p.subspan(7 * h, h), q1 = q.subspan(7 * h, h), p1 = q.subspan(4 * h, h);
    std::copy_n(q.begin(), h, q2.begin());
    even_terms<false>(g, 1, size, 0, q1, minus_twice);
    if (e % 2) even_terms<false>(g, 1, size, 1 - std::ptrdiff_t(e), p1, negated);
    else even_terms<false>(g, 1, size, 1 - std::ptrdiff_t(e), p1, identity);

    const std::span<std::uint32_t> tq2 = q.first(m), tq1 = q.subspan(m, m), tp1 = p.first(m);
    t.forward(tq2.first(h), 0, tq2);
    t.forward(q1, 0, tq1);
    t.forward(p1, 0, tp1);
    std::uint32_t* const g1 = p.data() + 4 * h;
    std::uint32_t* const g2 = p.data() + 5 * h;
    std::uint32_t* const e12 = p.data() + 6 * h;
    std::uint32_t* const o1 = q.data() + 5 * h;
    std::uint32_t* const o2 = q.data() + 6 * h;
    const FirstLevelProducts<true> products{&tables, tq1.data(), tq2.data(), tp1.data(), {g1, g2, e12, o1, o2}};
    for (std::size_t k = 0; k < m / 16; k += 8) products.pairs(k);
    const std::uint32_t scale = graeffe_scale(std::countr_zero(h));
    for (std::uint32_t* out : products.out)
        inverse_with(std::span<std::uint32_t>(out, h), tables, InverseBottom{tables.inverse_roots, out}, scale, Half::kLower);

    std::fill(p.begin(), p.begin() + std::ptrdiff_t(quarter), 0);
    if (e % 2 && (e - 1) / 2 % 2) p[(e - 3) / 4] = 1;
    even_terms<false>(p1, 0, h, 1, row(p, 1), identity);
    std::copy_n(o1, quarter, p.begin() + std::ptrdiff_t(2 * h));
    std::copy_n(o2, quarter, p.begin() + std::ptrdiff_t(3 * h));
    if (e % 2) {  // the shifts O(p0, q1) and O(p0, q2): (-1)^j b[j] for j = 2i + 1 - d
        const std::size_t d = (e - 1) / 2;
        const std::ptrdiff_t offset = 1 - std::ptrdiff_t(d);
        const std::span<const std::uint32_t> b1 = q1, b2 = q2;
        if (d % 2) {
            even_terms<true>(b1, 0, h, offset, row(p, 1), identity);
            even_terms<true>(b2, 0, h, offset, row(p, 2), identity);
        } else {
            even_terms<true>(b1, 0, h, offset, row(p, 1), negated);
            even_terms<true>(b2, 0, h, offset, row(p, 2), negated);
        }
    }

    std::fill(q.begin(), q.begin() + std::ptrdiff_t(quarter), 0);
    q[0] = 1;
    even_terms<false>(q1, 0, h, 0, row(q, 1), doubled);
    even_terms<false>(q2, 0, h, 0, row(q, 2), doubled);
    add_into(row(q, 2), std::span<const std::uint32_t>(g1, quarter), row(q, 2));
    for (std::size_t i = 0; i < quarter; i += 8) store(q.data() + 3 * h + i, twice_mod(load(e12 + i)));
    std::copy_n(g2, quarter, q.begin() + std::ptrdiff_t(4 * h));
}

// Scratch words of projection_last_levels' work span for m.
inline std::size_t projection_work(std::size_t m) {
    const std::size_t eighth = m / 8;
    return std::max(7 * Carve::words(eighth + 1) + 8 * Carve::words(eighth), Carve::words(m) + 2 * Carve::words(m / 2));
}

// Levels T - 3 .. T - 1, one-dimensional in y, from Q_(T-3) (rows 0 .. m/8 at stride 16 in q, x
// below 8) and P_(T-3) (rows 0 .. m/8 - 1 at stride 16 in p), into a. w: projection_work(m) words.
// Level T - 3 (as composition.hpp's third_last_level): Q = sum_(k < 8) x^k q_k(y), q_0 = 1,
// deg q_k <= m/8, and P = sum_(k < 8) x^k p_k(y), deg p_k < m/8. With c_k = (-1)^k q_k, level T - 2
// has c'_k = (-1)^k q'_k for Q' = 1 + x q'_1 + x^2 q'_2 + x^3 q'_3 and P' = sum_(j < 4) x^j p'_j:
//   c'_1 = c1^2 - 2 c2,  c'_2 = c2^2 - 2 c1 c3 + 2 c4,  c'_3 = c3^2 + 2 c1 c5 - 2 c2 c4 - 2 c6,
//   p'_j = sum over a + b = 2j + 1 of p_a c_b (c_0 = 1),
// products of length m/4 (1 + 3 + 5 + 7 for P'). c'_k has degree <= m/4 and no y^0 term: its
// y^(m/4) wraps onto y^0. Levels T - 2 and T - 1: a = r3 + r1 (c'_1^2 - 2 c'_2) for
// r1 = p'_1 + p'_0 c'_1 and r3 = p'_3 + p'_2 c'_1 + p'_1 c'_2 + p'_0 c'_3 (products of length
// m/2), the last product of length m; c'_1^2 has no y^0 term, so its y^(m/2) wraps onto y^0.
// Memory: the columns go to w; the transforms of length m/4 and the twice-scaled ones of c3, c4,
// c5 to q and p, then c' (in q) and p' (in p) after them; the next transforms from the starts of q
// and p (below c' and p'), the rest to w.
inline void projection_last_levels(const Transform& t, const Tables& tables, std::span<std::uint32_t> q,
                                   std::span<std::uint32_t> p, std::span<std::uint32_t> w, std::span<std::uint32_t> a) {
    const std::size_t m = q.size() / 4, eighth = m / 8, quarter = m / 4, h = m / 2;
    std::span<std::uint32_t> c[8], pc[8];  // columns; c[0] unused
    {
        Carve carve(w);
        for (std::size_t k = 1; k < 8; ++k) c[k] = carve.take(eighth + 1);
        for (std::size_t k = 0; k < 8; ++k) pc[k] = carve.take(eighth);
    }
    for (std::size_t r = 0; r < eighth; r += 8) {  // rows r .. r + 7, transposed
        Vec x[8];
#pragma GCC unroll 8
        for (std::size_t i = 0; i < 8; ++i) x[i] = load(q.data() + 16 * (r + i));
        transpose(x);
#pragma GCC unroll 7
        for (std::size_t k = 1; k < 8; ++k) store(c[k].data() + r, k % 2 ? negate(x[k]) : x[k]);
    }
    for (std::size_t k = 1; k < 8; ++k) {
        const std::uint32_t x = q[16 * eighth + k];
        c[k][eighth] = k % 2 && x ? kP - x : x;
    }
    for (std::size_t r = 0; r < eighth; r += 8) {
        Vec x[8];
#pragma GCC unroll 8
        for (std::size_t i = 0; i < 8; ++i) x[i] = load(p.data() + 16 * (r + i));
        transpose(x);
#pragma GCC unroll 8
        for (std::size_t k = 0; k < 8; ++k) store(pc[k].data() + r, x[k]);
    }

    // Level T - 3.
    Carve carve_q(q), carve_p(p);
    std::span<std::uint32_t> tc[8], tp[7], twice[3], cn[4], pn[4];  // cn[k] = c'_k, pn[j] = p'_j
    for (std::size_t k = 1; k < 8; ++k) {
        tc[k] = carve_q.take(quarter);
        t.forward(c[k], 0, tc[k]);
    }
    for (std::size_t k = 0; k < 7; ++k) {
        tp[k] = carve_p.take(quarter);
        t.forward(pc[k], 0, tp[k]);
    }
    for (auto& s : twice) s = carve_q.take(quarter);  // 2 c5, -2 c3, -2 c4
    multiply_constant(tc[5], 2, twice[0]), multiply_constant(tc[3], kP - 2, twice[1]), multiply_constant(tc[4], kP - 2, twice[2]);
    for (std::size_t k = 1; k < 4; ++k) cn[k] = carve_q.take(quarter + 1);
    for (auto& s : pn) s = carve_p.take(quarter);
    {
        const Transform::Pair first[1] = {{tc[1], tc[1]}}, second[2] = {{tc[2], tc[2]}, {tc[1], twice[1]}},
                              third[3] = {{tc[3], tc[3]}, {tc[1], twice[0]}, {tc[2], twice[2]}};
        t.inverse_product_sum(first, cn[1].first(quarter));
        t.inverse_product_sum(second, cn[2].first(quarter));
        t.inverse_product_sum(third, cn[3].first(quarter));
    }
    const std::uint32_t weight[4] = {0, kP - 2, 2, kP - 2};
    for (std::size_t k = 1; k < 4; ++k) {  // c'_k[i] = square[i mod m/4] + weight[k] c_2k[i]
        const std::span<const std::uint32_t> linear = c[2 * k];
        const Factor f(weight[k]);
        for (std::size_t i = 0; i < eighth; i += 8)
            store(cn[k].data() + i, canonical(add(load(cn[k].data() + i), reduce(times(load(linear.data() + i), f), kP))));
        const std::uint64_t last = cn[k][eighth] + std::uint64_t(weight[k]) * linear[eighth];
        cn[k][eighth] = std::uint32_t(last % kP);
        cn[k][quarter] = cn[k][0];
        cn[k][0] = 0;
    }
    {
        Transform::Pair pairs[7];
        for (std::size_t j = 0; j < 4; ++j) {  // p'_j: pairs (p_a, c_b), a + b = 2j + 1, b >= 1
            for (std::size_t b = 1; b <= 2 * j + 1; ++b) pairs[b - 1] = {tp[2 * j + 1 - b], tc[b]};
            const std::span<const Transform::Pair> sum(pairs, 2 * j + 1);
            if (j < 2) t.inverse_product_sum(sum, pn[j]);
            else if (j == 2) inverse_product_sum<5>(tables, pairs, pn[j], Half::kBoth);
            else inverse_product_sum<7>(tables, pairs, pn[j], Half::kBoth);
            add_into(pn[j].first(eighth), pc[2 * j + 1], pn[j].first(eighth));
        }
    }

    // Levels T - 2 and T - 1.
    Carve next_q(q), next_p(p), next_w(w);
    std::span<std::uint32_t> tcn[4], tpn[3];
    for (std::size_t k = 1; k < 4; ++k) {
        tcn[k] = next_q.take(h);
        t.forward(cn[k], 0, tcn[k]);
    }
    for (std::size_t j = 0; j < 3; ++j) {
        tpn[j] = next_p.take(h);
        t.forward(pn[j], 0, tpn[j]);
    }
    const std::span<std::uint32_t> square = next_q.take(h), negative_q = next_w.take(m);  // c'_1^2 - 2 c'_2
    t.inverse_product(tcn[1], tcn[1], square);
    for (std::size_t i = 0; i < h; i += 8) {
        const Vec x = i < quarter ? negate(twice_mod(load(cn[2].data() + i))) : _mm256_setzero_si256();
        store(negative_q.data() + i, reduce(add(x, load(square.data() + i)), kP));
    }
    {  // c'_2 has degree <= m/4: its top term; square's y^(m/2) wrapped onto y^0, where the product is zero
        const std::uint32_t x = negative_q[quarter] + minus_twice(cn[2][quarter]);
        negative_q[quarter] = x >= kP ? x - kP : x;
        negative_q[h] = negative_q[0];
        negative_q[0] = 0;
        std::fill(negative_q.begin() + std::ptrdiff_t(h + 1), negative_q.end(), 0);
    }
    const std::span<std::uint32_t> r1 = next_w.take(h), r3 = next_w.take(h);
    t.inverse_product(tpn[0], tcn[1], r1);
    add_into(r1.first(quarter), pn[1], r1.first(quarter));
    const Transform::Pair pairs[3] = {{tpn[2], tcn[1]}, {tpn[1], tcn[2]}, {tpn[0], tcn[3]}};
    t.inverse_product_sum(pairs, r3);
    add_into(r3.first(quarter), pn[3], r3.first(quarter));
    t.forward(negative_q);
    const std::span<std::uint32_t> product = next_q.take(m);
    t.cyclic_product(r1, 0, product, negative_q);
    std::size_t k = 0;
    for (; k + 8 <= std::min(a.size(), h); k += 8)
        store_unaligned(a.data() + k, reduce(add(load(r3.data() + k), load(product.data() + k)), kP));
    for (; k < a.size(); ++k) {
        const std::uint32_t x = (k < h ? r3[k] : 0) + product[k];
        a[k] = x >= kP ? x - kP : x;
    }
}

}  // namespace detail

// Transform length power_projection() uses for n outputs: the Transform needs lg_max >= this.
inline int projection_log(std::size_t n) {
    if (n <= detail::kComposeBase) return Transform::kMinLog;
    return std::countr_zero(detail::projection_length(n));
}

// Scratch words for power_projection() of n outputs.
inline std::size_t projection_scratch(std::size_t n) {
    using detail::Carve;
    if (n <= detail::kComposeBase) return 0;
    const std::size_t m = detail::projection_length(n);
    return Arena::footprint(detail::Tables::words(m)) + 2 * Carve::words(4 * m) + Carve::words(detail::projection_work(m));
}

// a[k] = [x^(n-1)] g^k for k < n = a.size() >= 1, g[0] = 0 (if g is not empty); coefficients
// past g.size() are zero. scratch: projection_scratch(n) words, 32-byte aligned (from an Arena).
// t: lg_max >= projection_log(n). a must not overlap g.
//
// Levels as above: 0 and 1 (one-dimensional in x, projection_first_levels), 2 .. T - 4 (Kronecker
// layout: transforms of P_s and Q_s at 4m, the second with ProjectionBottom; inverses of V and W
// at 2m), T - 3 .. T - 1 (one-dimensional in y, projection_last_levels).
inline void power_projection(const Transform& t, std::span<const std::uint32_t> g, std::span<std::uint32_t> a,
                             std::span<std::uint32_t> scratch) {
    using namespace detail;
    const std::size_t n = a.size();
    if (n <= kComposeBase) return projection_direct(g, a);
    const std::size_t m = projection_length(n);
    const int lg = std::countr_zero(m);
    const Tables tables(scratch.first(Tables::words(m)), m);
    Carve carve(scratch.subspan(Arena::footprint(Tables::words(m))));
    const std::span<std::uint32_t> q = carve.take(4 * m), p = carve.take(4 * m), w = carve.take(projection_work(m));
    projection_first_levels(t, tables, g, n, q, p);
    const ProjectionBottom bottom{&tables, p.data(), q.data(), p.data()};
    const std::uint32_t half_scale = ntt::detail::power(kP / 2 + 1, 31);  // 2^-31: ProjectionBottom's factor
    std::uint32_t c = 1;  // level s's transforms are c times the true ones
    for (int s = 2; s + 3 < lg; ++s) {
        const std::size_t stride = 2 * (m >> s), rows = std::size_t(1) << s;  // Q_s: rows 0 .. Y; P_s: 0 .. Y - 1
        const std::size_t pad = std::size_t(std::countr_zero(stride / 16));  // vector bit of x = L
        if (s == 2) {
            forward_pruned(p, rows * stride, pad, tables, ForwardBottom{tables.roots});
            forward_pruned(q, (rows + 1) * stride, pad, tables, bottom);
        }
        if (s + 4 < lg) {  // level s + 1 <= T - 4: its transforms by doubling
            const std::size_t block = stride / 16;
            const std::uint32_t next =
                ntt::detail::multiply_mod(ntt::detail::multiply_mod(ntt::detail::multiply_mod(c, c), half_scale), std::uint32_t(block));
            const std::uint32_t y_scale = kInverseScales[0][s + 4];  // (2^(s+1))^-1
            Doubling<ForwardBottom>(p, block, tables, ForwardBottom{tables.roots}).run(y_scale, 0);
            Doubling<ProjectionBottom>(q, block, tables, bottom).run(y_scale, next + next >= kP ? next + next - kP : next + next);
            c = next;
        } else {  // level T - 4: only x < L/2 is kept, the next forwards do not read the rest of each row
            const std::uint32_t inverse_c = ntt::detail::power(c, kP - 2);
            const std::uint32_t scale = ntt::detail::multiply_mod(graeffe_scale(lg + 1), ntt::detail::multiply_mod(inverse_c, inverse_c));
            inverse_pruned(q.first(2 * m), pad - 1, tables, InverseBottom{tables.inverse_roots, q.data()}, scale);
            inverse_pruned(p.first(2 * m), pad - 1, tables, InverseBottom{tables.inverse_roots, p.data()}, scale);
            next_level(q, stride / 2, 2 * rows);
        }
    }
    projection_last_levels(t, tables, q, p, w, a);
}

}  // namespace poly

namespace poly {

// Transform length compositional_inverse() uses for n coefficients: the Transform needs lg_max >= this.
inline int compositional_inverse_log(std::size_t n) {
    return std::max(projection_log(n), power_log(std::max<std::size_t>(n, 2) - 1));
}

// Scratch words for compositional_inverse() of n coefficients.
inline std::size_t compositional_inverse_scratch(std::size_t n) {
    const std::size_t rest = std::max<std::size_t>(n, 2) - 1;
    return Arena::footprint(n) + std::max(projection_scratch(n), Arena::footprint(rest) + power_scratch(rest));
}

// g = the compositional inverse of f mod x^n for n = g.size() >= 1, f[0] = 0 and f[1] != 0;
// coefficients past f.size() are zero. scratch: compositional_inverse_scratch(n) words, 32-byte
// aligned (from an Arena). t: lg_max >= compositional_inverse_log(n). f and g must not overlap.
inline void compositional_inverse(const Transform& t, std::span<const std::uint32_t> f, std::span<std::uint32_t> g,
                                  std::span<std::uint32_t> scratch) {
    const auto reciprocal = [](std::uint32_t x) { return ntt::detail::power(x, kModulus - 2); };
    const std::size_t n = g.size();
    if (f.size() < 2 || f[0] != 0 || f[1] == 0) std::abort();
    g[0] = 0;
    if (n == 1) return;
    const std::span<std::uint32_t> a = scratch.first(n), rest = scratch.subspan(Arena::footprint(n));
    const std::span<std::uint32_t> h = rest.first(n - 1);  // after the projection
    power_projection(t, f, a, rest.first(projection_scratch(n)));
    divide_by_index(a.subspan(1), 1, h);  // a[i + 1] / (i + 1) = H[n - 2 - i]
    std::reverse(h.begin(), h.end());
    const std::uint32_t e = kModulus - reciprocal(std::uint32_t(n - 1)), c = reciprocal(f[1]);
    power(t, h, e, c, g.subspan(1), rest.subspan(Arena::footprint(n - 1), power_scratch(n - 1)));
}

}  // namespace poly

struct Solver {
  int n;
  int lg;
  poly::Arena arena;
  poly::Transform transform;
  std::span<std::uint32_t> f, g, scratch;

  explicit Solver(const std::vector<i64>& a)
      : n(int(a.size())),
        lg(poly::compositional_inverse_log(n)),
        arena(poly::Transform::words(lg) + poly::Arena::footprint(n) + poly::Arena::footprint(n) +
              poly::Arena::footprint(poly::compositional_inverse_scratch(n))),
        transform(arena, lg),
        f(arena.take(n)),
        g(arena.take(n)),
        scratch(arena.take(poly::compositional_inverse_scratch(n))) {
    for (int i = 0; i < n; ++i) f[i] = std::uint32_t(a[i]);
  }

  void run() { poly::compositional_inverse(transform, f, g, scratch); }

  std::vector<i64> answer() const {
    std::vector<i64> out(n);
    for (int i = 0; i < n; ++i) out[i] = g[i];
    return out;
  }
};

#else  // sol/correct.cpp の写し (非 x86)
#include <cstdio>
#include <vector>
#include <cassert>
#include <array>
#include <algorithm>

using namespace std;

using ll = long long;
using u32 = unsigned int;
using u64 = unsigned long long;

using pi = pair<ll, ll>;
template <class T>
using vc = vector<T>;
template <class T>
using vvc = vector<vc<T>>;

#define vv(type, name, h, ...) \
  vector<vector<type>> name(h, vector<type>(__VA_ARGS__))

// https://trap.jp/post/1224/
#define FOR1(a) for (ll _ = 0; _ < ll(a); ++_)
#define FOR2(i, a) for (ll i = 0; i < ll(a); ++i)
#define FOR3(i, a, b) for (ll i = a; i < ll(b); ++i)
#define FOR4(i, a, b, c) for (ll i = a; i < ll(b); i += (c))
#define FOR1_R(a) for (ll i = (a)-1; i >= ll(0); --i)
#define FOR2_R(i, a) for (ll i = (a)-1; i >= ll(0); --i)
#define FOR3_R(i, a, b) for (ll i = (b)-1; i >= ll(a); --i)
#define overload4(a, b, c, d, e, ...) e
#define overload3(a, b, c, d, ...) d
#define FOR(...) overload4(__VA_ARGS__, FOR4, FOR3, FOR2, FOR1)(__VA_ARGS__)
#define FOR_R(...) overload3(__VA_ARGS__, FOR3_R, FOR2_R, FOR1_R)(__VA_ARGS__)

#define all(x) x.begin(), x.end()
#define len(x) ll(x.size())
#define elif else if

#define eb emplace_back
#define mp make_pair
#define mt make_tuple
#define fi first
#define se second

// (0, 1, 2, 3, 4) -> (-1, 0, 1, 1, 2)
int topbit(int x) { return (x == 0 ? -1 : 31 - __builtin_clz(x)); }
int topbit(u32 x) { return (x == 0 ? -1 : 31 - __builtin_clz(x)); }
int topbit(ll x) { return (x == 0 ? -1 : 63 - __builtin_clzll(x)); }
int topbit(u64 x) { return (x == 0 ? -1 : 63 - __builtin_clzll(x)); }

template <typename T>
T floor(T a, T b) {
  return a / b - (a % b && (a ^ b) < 0);
}
template <typename T>
T ceil(T x, T y) {
  return floor(x + y - 1, y);
}

template <typename mint>
mint inv(int n) {
  static const int mod = mint::get_mod();
  static vector<mint> dat = {0, 1};
  assert(0 <= n);
  if (n >= mod) n %= mod;
  while (len(dat) <= n) {
    int k = len(dat);
    int q = (mod + k - 1) / k;
    dat.eb(dat[k * q - mod] * mint::raw(q));
  }
  return dat[n];
}

template <typename mint>
mint fact(int n) {
  static const int mod = mint::get_mod();
  assert(0 <= n && n < mod);
  static vector<mint> dat = {1, 1};
  while (len(dat) <= n) dat.eb(dat[len(dat) - 1] * mint::raw(len(dat)));
  return dat[n];
}

template <typename mint>
mint fact_inv(int n) {
  static vector<mint> dat = {1, 1};
  if (n < 0) return mint(0);
  while (len(dat) <= n) dat.eb(dat[len(dat) - 1] * inv<mint>(len(dat)));
  return dat[n];
}

template <int mod>
struct modint {
  static constexpr u32 umod = u32(mod);
  static_assert(umod < u32(1) << 31);
  u32 val;

  static modint raw(u32 v) {
    modint x;
    x.val = v;
    return x;
  }
  constexpr modint() : val(0) {}
  constexpr modint(u32 x) : val(x % umod) {}
  constexpr modint(u64 x) : val(x % umod) {}
  constexpr modint(int x) : val((x %= mod) < 0 ? x + mod : x){};
  constexpr modint(ll x) : val((x %= mod) < 0 ? x + mod : x){};
  bool operator<(const modint& other) const { return val < other.val; }
  modint& operator+=(const modint& p) {
    if ((val += p.val) >= umod) val -= umod;
    return *this;
  }
  modint& operator-=(const modint& p) {
    if ((val += umod - p.val) >= umod) val -= umod;
    return *this;
  }
  modint& operator*=(const modint& p) {
    val = u64(val) * p.val % umod;
    return *this;
  }
  modint& operator/=(const modint& p) {
    *this *= p.inverse();
    return *this;
  }
  modint operator-() const { return modint::raw(val ? mod - val : u32(0)); }
  modint operator+(const modint& p) const { return modint(*this) += p; }
  modint operator-(const modint& p) const { return modint(*this) -= p; }
  modint operator*(const modint& p) const { return modint(*this) *= p; }
  modint operator/(const modint& p) const { return modint(*this) /= p; }
  bool operator==(const modint& p) const { return val == p.val; }
  bool operator!=(const modint& p) const { return val != p.val; }
  modint inverse() const {
    int a = val, b = mod, u = 1, v = 0, t;
    while (b > 0) {
      t = a / b;
      swap(a -= t * b, b), swap(u -= t * v, v);
    }
    return modint(u);
  }
  modint pow(ll n) const {
    assert(n >= 0);
    modint ret(1), mul(val);
    while (n > 0) {
      if (n & 1) ret *= mul;
      mul *= mul;
      n >>= 1;
    }
    return ret;
  }
  static constexpr int get_mod() { return mod; }
  // (n, r), r は 1 の 2^n 乗根
  static constexpr pair<int, int> ntt_info() {
    if (mod == 998244353) return {23, 31};
    return {-1, -1};
  }
  static constexpr bool can_ntt() { return ntt_info().fi != -1; }
};

using modint998 = modint<998244353>;

template <typename mint>
vc<mint> differentiate(const vc<mint>& f) {
  if (len(f) <= 1) return {};
  vc<mint> g(len(f) - 1);
  FOR(i, len(g)) g[i] = f[i + 1] * mint(i + 1);
  return g;
}

template <class T>
vc<T> convolution_naive(const vc<T>& a, const vc<T>& b) {
  int n = int(a.size()), m = int(b.size());
  if (n > m) return convolution_naive<T>(b, a);
  if (n == 0) return {};
  vc<T> ans(n + m - 1);
  if (n <= 16 && (T::get_mod() < (1 << 30))) {
    for (int k = 0; k < n + m - 1; ++k) {
      int s = max(0, k - m + 1);
      int t = min(n, k + 1);
      u64 sm = 0;
      for (int i = s; i < t; ++i) { sm += u64(a[i].val) * (b[k - i].val); }
      ans[k] = sm;
    }
  } else {
    FOR(i, n) FOR(j, m) ans[i + j] += a[i] * b[j];
  }
  return ans;
}

// 任意の環でできる
template <typename T>
vc<T> convolution_karatsuba(const vc<T>& f, const vc<T>& g) {
  const int thresh = 30;
  if (min(len(f), len(g)) <= thresh) return convolution_naive(f, g);
  int n = max(len(f), len(g));
  int m = ceil(n, 2);
  vc<T> f1, f2, g1, g2;
  if (len(f) < m) f1 = f;
  if (len(f) >= m) f1 = {f.begin(), f.begin() + m};
  if (len(f) >= m) f2 = {f.begin() + m, f.end()};
  if (len(g) < m) g1 = g;
  if (len(g) >= m) g1 = {g.begin(), g.begin() + m};
  if (len(g) >= m) g2 = {g.begin() + m, g.end()};
  vc<T> a = convolution_karatsuba(f1, g1);
  vc<T> b = convolution_karatsuba(f2, g2);
  FOR(i, len(f2)) f1[i] += f2[i];
  FOR(i, len(g2)) g1[i] += g2[i];
  vc<T> c = convolution_karatsuba(f1, g1);
  vc<T> F(len(f) + len(g) - 1);
  assert(2 * m + len(b) <= len(F));
  FOR(i, len(a)) F[i] += a[i], c[i] -= a[i];
  FOR(i, len(b)) F[2 * m + i] += b[i], c[i] -= b[i];
  if (c.back() == T(0)) c.pop_back();
  FOR(i, len(c)) if (c[i] != T(0)) F[m + i] += c[i];
  return F;
}

template <class mint>
void ntt(vector<mint>& a, bool inverse) {
  assert(mint::can_ntt());
  const int rank2 = mint::ntt_info().fi;
  const int mod = mint::get_mod();
  static array<mint, 30> root, iroot;
  static array<mint, 30> rate2, irate2;
  static array<mint, 30> rate3, irate3;

  assert(rank2 != -1 && len(a) <= (1 << max(0, rank2)));

  static bool prepared = 0;
  if (!prepared) {
    prepared = 1;
    root[rank2] = mint::ntt_info().se;
    iroot[rank2] = mint(1) / root[rank2];
    FOR_R(i, rank2) {
      root[i] = root[i + 1] * root[i + 1];
      iroot[i] = iroot[i + 1] * iroot[i + 1];
    }
    mint prod = 1, iprod = 1;
    for (int i = 0; i <= rank2 - 2; i++) {
      rate2[i] = root[i + 2] * prod;
      irate2[i] = iroot[i + 2] * iprod;
      prod *= iroot[i + 2];
      iprod *= root[i + 2];
    }
    prod = 1, iprod = 1;
    for (int i = 0; i <= rank2 - 3; i++) {
      rate3[i] = root[i + 3] * prod;
      irate3[i] = iroot[i + 3] * iprod;
      prod *= iroot[i + 3];
      iprod *= root[i + 3];
    }
  }

  int n = int(a.size());
  int h = topbit(n);
  assert(n == 1 << h);
  if (!inverse) {
    int len = 0;
    while (len < h) {
      if (h - len == 1) {
        int p = 1 << (h - len - 1);
        mint rot = 1;
        FOR(s, 1 << len) {
          int offset = s << (h - len);
          FOR(i, p) {
            auto l = a[i + offset];
            auto r = a[i + offset + p] * rot;
            a[i + offset] = l + r;
            a[i + offset + p] = l - r;
          }
          rot *= rate2[topbit(~s & -~s)];
        }
        len++;
      } else {
        int p = 1 << (h - len - 2);
        mint rot = 1, imag = root[2];
        for (int s = 0; s < (1 << len); s++) {
          mint rot2 = rot * rot;
          mint rot3 = rot2 * rot;
          int offset = s << (h - len);
          for (int i = 0; i < p; i++) {
            u64 mod2 = u64(mod) * mod;
            u64 a0 = a[i + offset].val;
            u64 a1 = u64(a[i + offset + p].val) * rot.val;
            u64 a2 = u64(a[i + offset + 2 * p].val) * rot2.val;
            u64 a3 = u64(a[i + offset + 3 * p].val) * rot3.val;
            u64 a1na3imag = (a1 + mod2 - a3) % mod * imag.val;
            u64 na2 = mod2 - a2;
            a[i + offset] = a0 + a2 + a1 + a3;
            a[i + offset + 1 * p] = a0 + a2 + (2 * mod2 - (a1 + a3));
            a[i + offset + 2 * p] = a0 + na2 + a1na3imag;
            a[i + offset + 3 * p] = a0 + na2 + (mod2 - a1na3imag);
          }
          rot *= rate3[topbit(~s & -~s)];
        }
        len += 2;
      }
    }
  } else {
    mint coef = mint(1) / mint(len(a));
    FOR(i, len(a)) a[i] *= coef;
    int len = h;
    while (len) {
      if (len == 1) {
        int p = 1 << (h - len);
        mint irot = 1;
        FOR(s, 1 << (len - 1)) {
          int offset = s << (h - len + 1);
          FOR(i, p) {
            u64 l = a[i + offset].val;
            u64 r = a[i + offset + p].val;
            a[i + offset] = l + r;
            a[i + offset + p] = (mod + l - r) * irot.val;
          }
          irot *= irate2[topbit(~s & -~s)];
        }
        len--;
      } else {
        int p = 1 << (h - len);
        mint irot = 1, iimag = iroot[2];
        FOR(s, (1 << (len - 2))) {
          mint irot2 = irot * irot;
          mint irot3 = irot2 * irot;
          int offset = s << (h - len + 2);
          for (int i = 0; i < p; i++) {
            u64 a0 = a[i + offset + 0 * p].val;
            u64 a1 = a[i + offset + 1 * p].val;
            u64 a2 = a[i + offset + 2 * p].val;
            u64 a3 = a[i + offset + 3 * p].val;
            u64 x = (mod + a2 - a3) * iimag.val % mod;
            a[i + offset] = a0 + a1 + a2 + a3;
            a[i + offset + 1 * p] = (a0 + mod - a1 + x) * irot.val;
            a[i + offset + 2 * p] = (a0 + a1 + 2 * mod - a2 - a3) * irot2.val;
            a[i + offset + 3 * p] = (a0 + 2 * mod - a1 - x) * irot3.val;
          }
          irot *= irate3[topbit(~s & -~s)];
        }
        len -= 2;
      }
    }
  }
}

template <class mint>
vector<mint> convolution_ntt(vector<mint> a, vector<mint> b) {
  if (a.empty() || b.empty()) return {};
  int n = int(a.size()), m = int(b.size());
  int sz = 1;
  while (sz < n + m - 1) sz *= 2;

  // sz = 2^k のときの高速化。分割統治的なやつで損しまくるので。
  if ((n + m - 3) <= sz / 2) {
    auto a_last = a.back(), b_last = b.back();
    a.pop_back(), b.pop_back();
    auto c = convolution(a, b);
    c.resize(n + m - 1);
    c[n + m - 2] = a_last * b_last;
    FOR(i, len(a)) c[i + len(b)] += a[i] * b_last;
    FOR(i, len(b)) c[i + len(a)] += b[i] * a_last;
    return c;
  }

  a.resize(sz), b.resize(sz);
  bool same = a == b;
  ntt(a, 0);
  if (same) {
    b = a;
  } else {
    ntt(b, 0);
  }
  FOR(i, sz) a[i] *= b[i];
  ntt(a, 1);
  a.resize(n + m - 1);
  return a;
}

template <typename mint>
vc<mint> convolution(const vc<mint>& a, const vc<mint>& b) {
  int n = len(a), m = len(b);
  if (!n || !m) return {};
  if (min(n, m) <= 50) return convolution_karatsuba<mint>(a, b);
  return convolution_ntt(a, b);
}

template <typename T>
vc<vc<T>> convolution2d(vc<vc<T>>& f, vc<vc<T>>& g) {
  auto shape = [&](vc<vc<T>>& f) -> pi {
    ll H = len(f);
    ll W = (H == 0 ? 0 : len(f[0]));
    return {H, W};
  };
  auto [H1, W1] = shape(f);
  auto [H2, W2] = shape(g);
  ll H = H1 + H2 - 1;
  ll W = W1 + W2 - 1;

  vc<T> ff(H1 * W);
  vc<T> gg(H2 * W);
  FOR(x, H1) FOR(y, W1) ff[W * x + y] = f[x][y];
  FOR(x, H2) FOR(y, W2) gg[W * x + y] = g[x][y];
  auto hh = convolution(ff, gg);
  vc<vc<T>> h(H, vc<T>(W));
  FOR(x, H) FOR(y, W) h[x][y] = hh[W * x + y];
  return h;
}

// a^0, ..., a^N
template <typename mint>
vc<mint> powertable_1(mint a, ll N) {
  // table of a^i
  vc<mint> f(N + 1, 1);
  FOR(i, N) f[i + 1] = a * f[i];
  return f;
}

// f(x) -> f(x+c)
template <typename mint>
vc<mint> poly_taylor_shift(vc<mint> f, mint c) {
  ll N = len(f);
  FOR(i, N) f[i] *= fact<mint>(i);
  auto b = powertable_1<mint>(c, N);
  FOR(i, N) b[i] *= fact_inv<mint>(i);
  reverse(all(f));
  f = convolution(f, b);
  f.resize(N);
  reverse(all(f));
  FOR(i, N) f[i] *= fact_inv<mint>(i);
  return f;
}

template <typename mint>
int count_terms(const vc<mint>& f) {
  int t = 0;
  FOR(i, len(f)) if (f[i] != mint(0))++ t;
  return t;
}

template <typename mint>
vc<mint> fps_inv_sparse(const vc<mint>& f) {
  int N = len(f);
  vc<pair<int, mint>> dat;
  FOR(i, 1, N) if (f[i] != mint(0)) dat.eb(i, f[i]);
  vc<mint> g(N);
  mint g0 = mint(1) / f[0];
  g[0] = g0;
  FOR(n, 1, N) {
    mint rhs = 0;
    for (auto&& [k, fk]: dat) {
      if (k > n) break;
      rhs -= fk * g[n - k];
    }
    g[n] = rhs * g0;
  }
  return g;
}

template <typename mint>
vc<mint> fps_inv_dense_ntt(const vc<mint>& F) {
  vc<mint> G = {mint(1) / F[0]};
  ll N = len(F), n = 1;
  G.reserve(N);
  while (n < N) {
    vc<mint> f(2 * n), g(2 * n);
    FOR(i, min(N, 2 * n)) f[i] = F[i];
    FOR(i, n) g[i] = G[i];
    ntt(f, false), ntt(g, false);
    FOR(i, 2 * n) f[i] *= g[i];
    ntt(f, true);
    FOR(i, n) f[i] = 0;
    ntt(f, false);
    FOR(i, 2 * n) f[i] *= g[i];
    ntt(f, true);
    FOR(i, n, min(N, 2 * n)) G.eb(-f[i]);
    n *= 2;
  }
  return G;
}

template <typename mint>
vc<mint> fps_inv_dense(const vc<mint>& F) {
  return fps_inv_dense_ntt(F);
}

template <typename mint>
vc<mint> fps_inv(const vc<mint>& f) {
  assert(f[0] != mint(0));
  int n = count_terms(f);
  int t = (mint::can_ntt() ? 160 : 820);
  return (n <= t ? fps_inv_sparse<mint>(f) : fps_inv_dense<mint>(f));
}

// f/g. f の長さで出力される.
template <typename mint, bool SPARSE = false>
vc<mint> fps_div(vc<mint> f, vc<mint> g) {
  if (SPARSE || count_terms(g) < 200) return fps_div_sparse(f, g);
  int n = len(f);
  g.resize(n);
  g = fps_inv<mint>(g);
  f = convolution(f, g);
  f.resize(n);
  return f;
}

// f/g ただし g は sparse
template <typename mint>
vc<mint> fps_div_sparse(vc<mint> f, vc<mint>& g) {
  if (g[0] != mint(1)) {
    mint cf = g[0].inverse();
    for (auto&& x: f) x *= cf;
    for (auto&& x: g) x *= cf;
  }

  vc<pair<int, mint>> dat;
  FOR(i, 1, len(g)) if (g[i] != mint(0)) dat.eb(i, -g[i]);
  FOR(i, len(f)) {
    for (auto&& [j, x]: dat) {
      if (i >= j) f[i] += x * f[i - j];
    }
  }
  return f;
}

// 不定積分：integrate(f)
// 定積分：integrate(f, L, R)
template <typename mint>
vc<mint> integrate(const vc<mint>& f) {
  vc<mint> g(len(f) + 1);
  FOR3(i, 1, len(g)) g[i] = f[i - 1] * inv<mint>(i);
  return g;
}

// 不定積分：integrate(f)
// 定積分：integrate(f, L, R)
template <typename mint>
mint integrate(const vc<mint>& f, mint L, mint R) {
  mint I = 0;
  mint pow_L = 1, pow_R = 1;
  FOR(i, len(f)) {
    pow_L *= L, pow_R *= R;
    I += inv<mint>(i + 1) * f[i] * (pow_R - pow_L);
  }
  return I;
}

template <typename mint>
vc<mint> fps_exp_sparse(vc<mint>& f) {
  if (len(f) == 0) return {mint(1)};
  assert(f[0] == 0);
  int N = len(f);
  // df を持たせる
  vc<pair<int, mint>> dat;
  FOR(i, 1, N) if (f[i] != mint(0)) dat.eb(i - 1, mint(i) * f[i]);
  vc<mint> F(N);
  F[0] = 1;
  FOR(n, 1, N) {
    mint rhs = 0;
    for (auto&& [k, fk]: dat) {
      if (k > n - 1) break;
      rhs += fk * F[n - 1 - k];
    }
    F[n] = rhs * inv<mint>(n);
  }
  return F;
}

template <typename mint>
vc<mint> fps_exp_dense(vc<mint>& h) {
  const int n = len(h);
  assert(n > 0 && h[0] == mint(0));
  if (mint::can_ntt()) {
    vc<mint>& f = h;
    vc<mint> b = {1, (1 < n ? f[1] : 0)};
    vc<mint> c = {1}, z1, z2 = {1, 1};
    while (len(b) < n) {
      int m = len(b);
      auto y = b;
      y.resize(2 * m);
      ntt(y, 0);
      z1 = z2;
      vc<mint> z(m);
      FOR(i, m) z[i] = y[i] * z1[i];
      ntt(z, 1);
      FOR(i, m / 2) z[i] = 0;
      ntt(z, 0);
      FOR(i, m) z[i] *= -z1[i];
      ntt(z, 1);
      c.insert(c.end(), z.begin() + m / 2, z.end());
      z2 = c;
      z2.resize(2 * m);
      ntt(z2, 0);

      vc<mint> x(f.begin(), f.begin() + m);
      FOR(i, len(x) - 1) x[i] = x[i + 1] * mint(i + 1);
      x.back() = 0;
      ntt(x, 0);
      FOR(i, m) x[i] *= y[i];
      ntt(x, 1);

      FOR(i, m - 1) x[i] -= b[i + 1] * mint(i + 1);

      x.resize(m + m);
      FOR(i, m - 1) x[m + i] = x[i], x[i] = 0;
      ntt(x, 0);
      FOR(i, m + m) x[i] *= z2[i];
      ntt(x, 1);
      FOR_R(i, len(x) - 1) x[i + 1] = x[i] * inv<mint>(i + 1);
      x[0] = 0;

      FOR3(i, m, min(n, m + m)) x[i] += f[i];
      FOR(i, m) x[i] = 0;
      ntt(x, 0);
      FOR(i, m + m) x[i] *= y[i];
      ntt(x, 1);
      b.insert(b.end(), x.begin() + m, x.end());
    }
    b.resize(n);
    return b;
  }

  const int L = len(h);
  assert(L > 0 && h[0] == mint(0));
  int LOG = 0;
  while (1 << LOG < L) ++LOG;
  h.resize(1 << LOG);
  auto dh = differentiate(h);
  vc<mint> f = {1}, g = {1};
  int m = 1;

  vc<mint> p;

  FOR(LOG) {
    p = convolution(f, g);
    p.resize(m);
    p = convolution(p, g);
    p.resize(m);
    g.resize(m);
    FOR(i, m) g[i] += g[i] - p[i];
    p = {dh.begin(), dh.begin() + m - 1};
    p = convolution(f, p);
    p.resize(m + m - 1);
    FOR(i, m + m - 1) p[i] = -p[i];
    FOR(i, m - 1) p[i] += mint(i + 1) * f[i + 1];
    p = convolution(p, g);

    p.resize(m + m - 1);
    FOR(i, m - 1) p[i] += dh[i];
    p = integrate(p);
    FOR(i, m + m) p[i] = h[i] - p[i];
    p[0] += mint(1);
    f = convolution(f, p);
    f.resize(m + m);
    m += m;
  }
  f.resize(L);
  return f;
}

template <typename mint>
vc<mint> fps_exp(vc<mint>& f) {
  int n = count_terms(f);
  int t = (mint::can_ntt() ? 320 : 3000);
  return (n <= t ? fps_exp_sparse<mint>(f) : fps_exp_dense<mint>(f));
}

template <typename mint>
vc<mint> fps_log_dense(const vc<mint>& f) {
  assert(f[0] == mint(1));
  ll N = len(f);
  vc<mint> df = f;
  FOR(i, N) df[i] *= mint(i);
  df.erase(df.begin());
  auto f_inv = fps_inv(f);
  auto g = convolution(df, f_inv);
  g.resize(N - 1);
  g.insert(g.begin(), 0);
  FOR(i, N) g[i] *= inv<mint>(i);
  return g;
}

template <typename mint>
vc<mint> fps_log_sparse(const vc<mint>& f) {
  int N = f.size();
  vc<pair<int, mint>> dat;
  FOR(i, 1, N) if (f[i] != mint(0)) dat.eb(i, f[i]);
  vc<mint> F(N);
  vc<mint> g(N - 1);
  for (int n = 0; n < N - 1; ++n) {
    mint rhs = mint(n + 1) * f[n + 1];
    for (auto&& [i, fi]: dat) {
      if (i > n) break;
      rhs -= fi * g[n - i];
    }
    g[n] = rhs;
    F[n + 1] = rhs * inv<mint>(n + 1);
  }
  return F;
}

template <typename mint>
vc<mint> fps_log(const vc<mint>& f) {
  assert(f[0] == mint(1));
  int n = count_terms(f);
  int t = (mint::can_ntt() ? 200 : 1200);
  return (n <= t ? fps_log_sparse<mint>(f) : fps_log_dense<mint>(f));
}

// fps の k 乗を求める。k >= 0 の前提である。
// 定数項が 1 で、k が mint の場合には、fps_pow_1 を使うこと。
// ・dense な場合： log, exp を使う O(NlogN)
// ・sparse な場合： O(NK)
template <typename mint>
vc<mint> fps_pow(const vc<mint>& f, ll k) {
  assert(0 <= k);
  int n = len(f);
  if (k == 0) {
    vc<mint> g(n);
    g[0] = mint(1);
    return g;
  }
  int d = n;
  FOR_R(i, n) if (f[i] != 0) d = i;
  // d * k >= n
  if (d >= ceil<ll>(n, k)) {
    vc<mint> g(n);
    return g;
  }
  ll off = d * k;
  mint c = f[d];
  mint c_inv = mint(1) / mint(c);
  vc<mint> g(n - off);
  FOR(i, n - off) g[i] = f[d + i] * c_inv;
  g = fps_pow_1(g, mint(k));
  vc<mint> h(n);
  c = c.pow(k);
  FOR(i, len(g)) h[off + i] = g[i] * c;
  return h;
}

template <typename mint>
vc<mint> fps_pow_1_sparse(const vc<mint>& f, mint K) {
  int N = len(f);
  assert(N == 0 || f[0] == mint(1));
  vc<pair<int, mint>> dat;
  FOR(i, 1, N) if (f[i] != mint(0)) dat.eb(i, f[i]);
  vc<mint> g(N);
  g[0] = 1;
  FOR(n, N - 1) {
    mint& x = g[n + 1];
    for (auto&& [d, cf]: dat) {
      if (d > n + 1) break;
      mint t = cf * g[n - d + 1];
      x += t * (K * mint(d) - mint(n - d + 1));
    }
    x *= inv<mint>(n + 1);
  }
  return g;
}

template <typename mint>
vc<mint> fps_pow_1_dense(const vc<mint>& f, mint K) {
  assert(f[0] == mint(1));
  auto log_f = fps_log(f);
  FOR(i, len(f)) log_f[i] *= K;
  return fps_exp_dense(log_f);
}

template <typename mint>
vc<mint> fps_pow_1(const vc<mint>& f, mint K) {
  int n = count_terms(f);
  int t = (mint::can_ntt() ? 100 : 1300);
  return (n <= t ? fps_pow_1_sparse(f, K) : fps_pow_1_dense(f, K));
}

// f^e, sparse, O(NMK)
template <typename mint>
vvc<mint> fps_pow_1_sparse_2d(vvc<mint> f, mint n) {
  assert(f[0][0] == mint(1));
  int N = len(f), M = len(f[0]);
  vv(mint, dp, N, M);
  dp[0] = fps_pow_1_sparse<mint>(f[0], n);

  vc<tuple<int, int, mint>> dat;
  FOR(i, N) FOR(j, M) {
    if ((i > 0 || j > 0) && f[i][j] != mint(0)) dat.eb(i, j, f[i][j]);
  }
  FOR(i, 1, N) {
    FOR(j, M) {
      // F = f^n, f dF = n df F
      // [x^{i-1}y^j]
      mint lhs = 0, rhs = 0;
      for (auto&& [a, b, c]: dat) {
        if (a < i && b <= j) lhs += dp[i - a][j - b] * mint(i - a);
        if (a <= i && b <= j) rhs += dp[i - a][j - b] * c * mint(a);
      }
      dp[i][j] = (n * rhs - lhs) * inv<mint>(i);
    }
  }
  return dp;
}

// https://noshi91.hatenablog.com/entry/2024/03/16/224034
// k を固定して [x^k]f(x)^ig(x) を i=0,1,...,n で求める.
template <typename mint>
vc<mint> coef_of_fps_pows(vc<mint> f, int k, int n, vc<mint> g = {mint(1)}) {
  assert(len(f) == k + 1);
  vv(mint, P, k + 1, 2);
  vv(mint, Q, k + 1, 2);
  Q[0][0] = 1;
  FOR(i, len(g)) if (i <= k) P[i][0] = g[i];
  FOR(i, len(f)) if (i <= k) Q[i][1] = -f[i];
  FOR(i, len(f)) Q[i][1] = -f[i];

  while (k > 0) {
    int H = len(P), W = len(P[0]);
    vvc<mint> R = Q;
    FOR(i, H) {
      if (i % 2 == 0) continue;
      FOR(j, W) { R[i][j] = -R[i][j]; }
    }
    vvc<mint> F = convolution2d<mint>(P, R);
    vvc<mint> G = convolution2d<mint>(Q, R);
    P.resize(k / 2 + 1);
    Q.resize(k / 2 + 1);
    FOR(i, len(P)) P[i] = F[2 * i | (k & 1)];
    FOR(i, len(Q)) Q[i] = G[2 * i];
    k /= 2;
    FOR(i, len(P)) if (len(P[i]) > n + 1) P[i].resize(n + 1);
    FOR(i, len(Q)) if (len(Q[i]) > n + 1) Q[i].resize(n + 1);
  }
  vc<mint> F = P[0], G = Q[0];
  F.resize(n + 1), G.resize(n + 1);
  return fps_div<mint>(F, G);
}

// https://noshi91.hatenablog.com/entry/2024/03/16/224034
// O(Nlog^2N)
template <typename mint>
vc<mint> compositional_inverse(vc<mint> f) {
  /*
  仮定：[x^1]f = c は 0 ではない.
  f を改めて cf と書く. f の逆関数を g とすれば
  g(cf(x)/c)=x なので g(x/c) が求めるもの．よって [x^1]f=1 に帰着.

  f, g は n 次とする. Lagrange inversion formula
  n[x^n]f(x)^i = [x^{n-i}] i(g(x)/x)^{-n}
  左辺を i=1,...,n で求めると (g(x)/x)^{-n} が n-1 次まで求まる.
  [x^1]g=1 に帰着していたので -1/n 乗根がとれて, g(x)/x が n-1 次まで求まる.
  */
  const int n = len(f) - 1;
  if (n == -1) return {};
  assert(f[0] == mint(0));
  if (n == 0) return f;
  assert(f[1] != mint(0));
  mint c = f[1];
  for (auto& x: f) x /= c;

  vc<mint> A = coef_of_fps_pows<mint>(f, n, n);
  vc<mint> g(n);
  FOR(i, 1, n + 1) g[n - i] = mint(n) * A[i] * inv<mint>(i);
  g = fps_pow_1<mint>(g, -inv<mint>(n));
  g.insert(g.begin(), 0);

  mint pow = 1;
  FOR(i, len(g)) g[i] *= pow, pow /= c;
  return g;
}

using mint = modint998;

struct Solver {
  int n;
  vc<mint> f, g;

  explicit Solver(const std::vector<i64>& a) : n(int(a.size())), f(n) {
    for (int i = 0; i < n; ++i) f[i] = a[i];
  }

  void run() { g = compositional_inverse<mint>(f); }

  std::vector<i64> answer() const {
    std::vector<i64> out(n);
    for (int i = 0; i < n; ++i) out[i] = g[i].val;
    return out;
  }
};

#endif
