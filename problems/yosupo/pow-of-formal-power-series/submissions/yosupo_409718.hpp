#pragma once
// Pow of Formal Power Series の Library Checker の最速。
//
// https://judge.yosupo.jp/submission/409718 (Aiyiyi、cpp、ケースの最大 23 ms、37 ケース) の写し。
// 方式: f = x^k u (u[0] != 0) として f^M = x^{kM} u[0]^M u^M、u^M = exp((M mod P) log u)。
// log 側は 4 ブロックまでの分割除法、exp 側は Newton 法で、分割除法が作った d_0、d_1、d_2 の
// 変換を exp の最後の段の q (q = e x f'/f) の変換に作り替えて渡す (QTransforms)。
// x86-64 の AVX2 を使う。
// 変えた所:
//   - 入出力 (同梱の io と fields) を外し、base.cpp の Solver の口にした。入力の変換は
//     構築子、計算は run() に置く。
//   - 元の solve() の隣にあった f^M をその場で書き換える power(Arena&, span, u64) は残し、
//     Solver の run() から呼ぶ。arena の確保と Transform の構築はその中 (= run()) で行う。
//   - 出力用のテキスト領域 (fields) は落とした。
//   - x86 以外と SIMDe のビルドではこの枝を組めないので、#else に sol/correct.cpp の写しを置いた
//     (exp と log と逆数、反復の FFT)。arm でも答えは同じ。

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

#include <immintrin.h>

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
#include <type_traits>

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

#include <algorithm>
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

// Forward radix-8 top level of a transform of 8q vectors, in place, for a source in the lower half (a[j + t q], t < 4),
// canonical; the other half is not read. The radix-2 level and the first radix-4 group of each
// half: group 0 of the lower, group 1 of the upper. Outputs a[j + t q], t < 8, < 4P. q even;
// table: the twiddle table.
[[gnu::noinline]] inline void forward_top8_lower(Vec* a, std::size_t q, const std::uint32_t* table) {
    alignas(32) Vec w[3];  // twiddle values of entries 1, 2, 3; their quotients stay in ymm11-13
    Vec* b = a + 4 * q;
    Vec* const end = a + q;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss 4(%[t]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 0(%[w])\n\t"
        "vbroadcastss 36(%[t]), %%ymm11\n\t"
        "vbroadcastss 8(%[t]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 32(%[w])\n\t"
        "vbroadcastss 40(%[t]), %%ymm12\n\t"
        "vbroadcastss 12(%[t]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 64(%[w])\n\t"
        "vbroadcastss 44(%[t]), %%ymm13\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vmovdqa (%[a],%[h3]), %%ymm0\n\t"
        "vmovdqa (%[a],%[h],2), %%ymm1\n\t"
        "vmovdqa (%[a],%[h]), %%ymm2\n\t"
        "vmovdqa (%[a]), %%ymm3\n\t"
        "vpsrlq $32, %%ymm1, %%ymm4\n\t"
        "vpmuludq %%ymm11, %%ymm1, %%ymm5\n\t"
        "vpmuludq %%ymm11, %%ymm4, %%ymm4\n\t"
        "vpaddd %%ymm15, %%ymm2, %%ymm6\n\t"
        "vpmulld (%[w]), %%ymm1, %%ymm7\n\t"
        "vpaddd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vpsrlq $32, %%ymm0, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm0, %%ymm10\n\t"
        "vpsubd %%ymm0, %%ymm6, %%ymm6\n\t"
        "vpmuludq %%ymm11, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpmulld (%[w]), %%ymm0, %%ymm0\n\t"
        "vpblendd $170, %%ymm4, %%ymm5, %%ymm4\n\t"
        "vpsrlq $32, %%ymm6, %%ymm5\n\t"
        "vpsrlq $32, %%ymm10, %%ymm10\n\t"
        "vpmuludq %%ymm11, %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpblendd $170, %%ymm9, %%ymm10, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm6, %%ymm10\n\t"
        "vpmulld (%[w]), %%ymm6, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm4, %%ymm7, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm7\n\t"
        "vpsrlq $32, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm4, %%ymm7, %%ymm7\n\t"
        "vpaddd %%ymm4, %%ymm3, %%ymm4\n\t"
        "vpsubd %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpblendd $170, %%ymm5, %%ymm10, %%ymm5\n\t"
        "vpaddd %%ymm15, %%ymm3, %%ymm10\n\t"
        "vpsubd %%ymm14, %%ymm4, %%ymm0\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpaddd %%ymm1, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm1, %%ymm10, %%ymm1\n\t"
        "vpminud %%ymm0, %%ymm4, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm4\n\t"
        "vpaddd %%ymm9, %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm14, %%ymm7, %%ymm10\n\t"
        "vpsubd %%ymm9, %%ymm4, %%ymm9\n\t"
        "vpminud %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpsrlq $32, %%ymm2, %%ymm7\n\t"
        "vpmuludq %%ymm12, %%ymm2, %%ymm4\n\t"
        "vpmuludq %%ymm12, %%ymm7, %%ymm7\n\t"
        "vpmulld 32(%[w]), %%ymm2, %%ymm2\n\t"
        "vpsubd %%ymm5, %%ymm6, %%ymm5\n\t"
        "vpsrlq $32, %%ymm9, %%ymm6\n\t"
        "vpmuludq %%ymm13, %%ymm6, %%ymm6\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpblendd $170, %%ymm7, %%ymm4, %%ymm7\n\t"
        "vpmuludq %%ymm13, %%ymm9, %%ymm4\n\t"
        "vpmulld 64(%[w]), %%ymm9, %%ymm9\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpblendd $170, %%ymm6, %%ymm4, %%ymm6\n\t"
        "vpsubd %%ymm7, %%ymm2, %%ymm7\n\t"
        "vmovdqa 32(%[a],%[h3]), %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm4\n\t"
        "vpaddd %%ymm8, %%ymm3, %%ymm3\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm8, %%ymm4, %%ymm8\n\t"
        "vmovdqa %%ymm3, (%[a])\n\t"
        "vmovdqa 32(%[a],%[h],2), %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm4\n\t"
        "vpaddd %%ymm5, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm5, %%ymm4, %%ymm5\n\t"
        "vmovdqa %%ymm8, (%[a],%[h])\n\t"
        "vmovdqa 32(%[a],%[h]), %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm4\n\t"
        "vpaddd %%ymm7, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm7, %%ymm4, %%ymm7\n\t"
        "vmovdqa %%ymm1, (%[a],%[h],2)\n\t"
        "vmovdqa 32(%[a]), %%ymm1\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm4\n\t"
        "vpsubd %%ymm6, %%ymm9, %%ymm6\n\t"
        "vmovdqa %%ymm5, (%[a],%[h3])\n\t"
        "vpaddd %%ymm6, %%ymm10, %%ymm10\n\t"
        "vpsubd %%ymm6, %%ymm4, %%ymm6\n\t"
        "vmovdqa %%ymm0, (%[b])\n\t"
        "vmovdqa %%ymm7, (%[b],%[h])\n\t"
        "vmovdqa %%ymm10, (%[b],%[h],2)\n\t"
        "vmovdqa %%ymm6, (%[b],%[h3])\n\t"
        "vpsrlq $32, %%ymm3, %%ymm6\n\t"
        "vpmuludq %%ymm11, %%ymm3, %%ymm10\n\t"
        "vpmuludq %%ymm11, %%ymm6, %%ymm6\n\t"
        "vpaddd %%ymm15, %%ymm8, %%ymm7\n\t"
        "vpmulld (%[w]), %%ymm3, %%ymm0\n\t"
        "vpaddd %%ymm2, %%ymm8, %%ymm4\n\t"
        "vpsrlq $32, %%ymm2, %%ymm5\n\t"
        "vpmuludq %%ymm11, %%ymm2, %%ymm9\n\t"
        "vpsubd %%ymm2, %%ymm7, %%ymm7\n\t"
        "vpmuludq %%ymm11, %%ymm5, %%ymm5\n\t"
        "vpsrlq $32, %%ymm10, %%ymm10\n\t"
        "vpmulld (%[w]), %%ymm2, %%ymm2\n\t"
        "vpblendd $170, %%ymm6, %%ymm10, %%ymm6\n\t"
        "vpsrlq $32, %%ymm7, %%ymm10\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm10, %%ymm10\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpblendd $170, %%ymm5, %%ymm9, %%ymm5\n\t"
        "vpmuludq %%ymm11, %%ymm7, %%ymm9\n\t"
        "vpmulld (%[w]), %%ymm7, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm6, %%ymm0, %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm0\n\t"
        "vpsrlq $32, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm6, %%ymm0, %%ymm0\n\t"
        "vpaddd %%ymm6, %%ymm1, %%ymm6\n\t"
        "vpsubd %%ymm5, %%ymm2, %%ymm5\n\t"
        "vpblendd $170, %%ymm10, %%ymm9, %%ymm10\n\t"
        "vpaddd %%ymm15, %%ymm1, %%ymm9\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm10, %%ymm10\n\t"
        "vpaddd %%ymm3, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm3, %%ymm9, %%ymm3\n\t"
        "vpminud %%ymm2, %%ymm6, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm6\n\t"
        "vpaddd %%ymm5, %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm14, %%ymm0, %%ymm9\n\t"
        "vpsubd %%ymm5, %%ymm6, %%ymm5\n\t"
        "vpminud %%ymm9, %%ymm0, %%ymm9\n\t"
        "vpsrlq $32, %%ymm8, %%ymm0\n\t"
        "vpmuludq %%ymm12, %%ymm8, %%ymm6\n\t"
        "vpmuludq %%ymm12, %%ymm0, %%ymm0\n\t"
        "vpmulld 32(%[w]), %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm10, %%ymm7, %%ymm10\n\t"
        "vpsrlq $32, %%ymm5, %%ymm7\n\t"
        "vpmuludq %%ymm13, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpblendd $170, %%ymm0, %%ymm6, %%ymm0\n\t"
        "vpmuludq %%ymm13, %%ymm5, %%ymm6\n\t"
        "vpmulld 64(%[w]), %%ymm5, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm0, %%ymm0\n\t"
        "vpsrlq $32, %%ymm6, %%ymm6\n\t"
        "vpblendd $170, %%ymm7, %%ymm6, %%ymm7\n\t"
        "vpsubd %%ymm0, %%ymm8, %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm6\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpaddd %%ymm4, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm4, %%ymm8, %%ymm4\n\t"
        "vpaddd %%ymm10, %%ymm3, %%ymm3\n\t"
        "vpaddd %%ymm14, %%ymm2, %%ymm8\n\t"
        "vpsubd %%ymm10, %%ymm6, %%ymm10\n\t"
        "vpaddd %%ymm0, %%ymm2, %%ymm2\n\t"
        "vmovdqa %%ymm1, 32(%[a])\n\t"
        "vpaddd %%ymm14, %%ymm9, %%ymm1\n\t"
        "vpsubd %%ymm0, %%ymm8, %%ymm0\n\t"
        "vmovdqa %%ymm4, 32(%[a],%[h])\n\t"
        "vpsubd %%ymm7, %%ymm5, %%ymm7\n\t"
        "vmovdqa %%ymm3, 32(%[a],%[h],2)\n\t"
        "vpaddd %%ymm7, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm7, %%ymm1, %%ymm7\n\t"
        "vmovdqa %%ymm10, 32(%[a],%[h3])\n\t"
        "vmovdqa %%ymm2, 32(%[b])\n\t"
        "vmovdqa %%ymm0, 32(%[b],%[h])\n\t"
        "vmovdqa %%ymm9, 32(%[b],%[h],2)\n\t"
        "vmovdqa %%ymm7, 32(%[b],%[h3])\n\t"
        "add $64, %[a]\n\t"
        "add $64, %[b]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a), [b] "+r"(b)
        : [end] "r"(end), [h] "r"(32 * q), [h3] "r"(96 * q), [t] "r"(table), [w] "r"(w), [P] "m"(kP),
          [P2] "m"(k2P)
        : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "memory", "cc");
}

// Forward radix-8 top level of a transform of 8q vectors, in place, for a source in the upper half (a[j + (4 + t) q], t < 4),
// canonical; the other half is not read. The radix-2 level and the first radix-4 group of each
// half: group 0 of the lower, group 1 of the upper. Outputs a[j + t q], t < 8, < 4P. q even;
// table: the twiddle table.
[[gnu::noinline]] inline void forward_top8_upper(Vec* a, std::size_t q, const std::uint32_t* table) {
    alignas(32) Vec w[3];  // twiddle values of entries 1, 2, 3; their quotients stay in ymm11-13
    Vec* b = a + 4 * q;
    Vec* const end = a + q;
    asm volatile(
        "vpbroadcastd %[P], %%ymm15\n\t"
        "vpbroadcastd %[P2], %%ymm14\n\t"
        "vbroadcastss 4(%[t]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 0(%[w])\n\t"
        "vbroadcastss 36(%[t]), %%ymm11\n\t"
        "vbroadcastss 8(%[t]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 32(%[w])\n\t"
        "vbroadcastss 40(%[t]), %%ymm12\n\t"
        "vbroadcastss 12(%[t]), %%ymm0\n\t"
        "vmovdqa %%ymm0, 64(%[w])\n\t"
        "vbroadcastss 44(%[t]), %%ymm13\n\t"
        ".p2align 5\n\t"
        "1:\n\t"
        "vmovdqa (%[b],%[h3]), %%ymm0\n\t"
        "vmovdqa (%[b],%[h],2), %%ymm1\n\t"
        "vmovdqa (%[b],%[h]), %%ymm2\n\t"
        "vmovdqa (%[b]), %%ymm3\n\t"
        "vpsubd %%ymm0, %%ymm15, %%ymm4\n\t"
        "vpsubd %%ymm1, %%ymm15, %%ymm5\n\t"
        "vpsrlq $32, %%ymm5, %%ymm6\n\t"
        "vpmuludq %%ymm11, %%ymm5, %%ymm7\n\t"
        "vpsubd %%ymm2, %%ymm15, %%ymm8\n\t"
        "vpaddd %%ymm15, %%ymm2, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm6, %%ymm6\n\t"
        "vpsubd %%ymm0, %%ymm9, %%ymm9\n\t"
        "vpmulld (%[w]), %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm3, %%ymm15, %%ymm10\n\t"
        "vpaddd %%ymm0, %%ymm2, %%ymm0\n\t"
        "vpsrlq $32, %%ymm4, %%ymm2\n\t"
        "vpmuludq %%ymm11, %%ymm2, %%ymm2\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpblendd $170, %%ymm6, %%ymm7, %%ymm6\n\t"
        "vpmuludq %%ymm11, %%ymm4, %%ymm7\n\t"
        "vpmulld (%[w]), %%ymm4, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm6, %%ymm6\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpblendd $170, %%ymm2, %%ymm7, %%ymm2\n\t"
        "vpsubd %%ymm6, %%ymm5, %%ymm6\n\t"
        "vpsrlq $32, %%ymm9, %%ymm5\n\t"
        "vpmuludq %%ymm11, %%ymm9, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpmuludq %%ymm11, %%ymm5, %%ymm5\n\t"
        "vpmulld (%[w]), %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm2, %%ymm4, %%ymm2\n\t"
        "vpblendd $170, %%ymm5, %%ymm7, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm7\n\t"
        "vpaddd %%ymm6, %%ymm10, %%ymm10\n\t"
        "vpaddd %%ymm2, %%ymm8, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm6, %%ymm7, %%ymm6\n\t"
        "vpaddd %%ymm15, %%ymm3, %%ymm7\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm8\n\t"
        "vpaddd %%ymm1, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm1, %%ymm7, %%ymm1\n\t"
        "vpsrlq $32, %%ymm4, %%ymm7\n\t"
        "vpsubd %%ymm2, %%ymm8, %%ymm2\n\t"
        "vpmuludq %%ymm12, %%ymm7, %%ymm7\n\t"
        "vpmuludq %%ymm12, %%ymm4, %%ymm8\n\t"
        "vpmulld 32(%[w]), %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm5, %%ymm9, %%ymm5\n\t"
        "vpsrlq $32, %%ymm2, %%ymm9\n\t"
        "vpmuludq %%ymm13, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vpblendd $170, %%ymm7, %%ymm8, %%ymm7\n\t"
        "vpmuludq %%ymm13, %%ymm2, %%ymm8\n\t"
        "vpmulld 64(%[w]), %%ymm2, %%ymm2\n\t"
        "vpmulld %%ymm15, %%ymm7, %%ymm7\n\t"
        "vpsrlq $32, %%ymm8, %%ymm8\n\t"
        "vpblendd $170, %%ymm9, %%ymm8, %%ymm9\n\t"
        "vpsubd %%ymm7, %%ymm4, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm10, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm6, %%ymm8\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpminud %%ymm4, %%ymm10, %%ymm4\n\t"
        "vpminud %%ymm8, %%ymm6, %%ymm8\n\t"
        "vmovdqa 32(%[b],%[h3]), %%ymm6\n\t"
        "vpaddd %%ymm14, %%ymm3, %%ymm10\n\t"
        "vpaddd %%ymm0, %%ymm3, %%ymm3\n\t"
        "vpsubd %%ymm0, %%ymm10, %%ymm0\n\t"
        "vmovdqa 32(%[b],%[h],2), %%ymm10\n\t"
        "vmovdqa %%ymm3, (%[a])\n\t"
        "vmovdqa 32(%[b],%[h]), %%ymm3\n\t"
        "vpsubd %%ymm9, %%ymm2, %%ymm9\n\t"
        "vmovdqa %%ymm0, (%[a],%[h])\n\t"
        "vmovdqa 32(%[b]), %%ymm0\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm2\n\t"
        "vpaddd %%ymm5, %%ymm1, %%ymm1\n\t"
        "vpsubd %%ymm5, %%ymm2, %%ymm5\n\t"
        "vmovdqa %%ymm1, (%[a],%[h],2)\n\t"
        "vpaddd %%ymm14, %%ymm4, %%ymm1\n\t"
        "vpaddd %%ymm14, %%ymm8, %%ymm2\n\t"
        "vpaddd %%ymm7, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm7, %%ymm1, %%ymm7\n\t"
        "vpaddd %%ymm9, %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm9, %%ymm2, %%ymm9\n\t"
        "vmovdqa %%ymm5, (%[a],%[h3])\n\t"
        "vmovdqa %%ymm4, (%[b])\n\t"
        "vmovdqa %%ymm7, (%[b],%[h])\n\t"
        "vpsubd %%ymm6, %%ymm15, %%ymm7\n\t"
        "vmovdqa %%ymm8, (%[b],%[h],2)\n\t"
        "vpsubd %%ymm10, %%ymm15, %%ymm8\n\t"
        "vmovdqa %%ymm9, (%[b],%[h3])\n\t"
        "vpsrlq $32, %%ymm8, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm8, %%ymm4\n\t"
        "vpsubd %%ymm3, %%ymm15, %%ymm5\n\t"
        "vpaddd %%ymm15, %%ymm3, %%ymm2\n\t"
        "vpmuludq %%ymm11, %%ymm9, %%ymm9\n\t"
        "vpsubd %%ymm6, %%ymm2, %%ymm2\n\t"
        "vpmulld (%[w]), %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm0, %%ymm15, %%ymm1\n\t"
        "vpaddd %%ymm6, %%ymm3, %%ymm6\n\t"
        "vpsrlq $32, %%ymm7, %%ymm3\n\t"
        "vpmuludq %%ymm11, %%ymm3, %%ymm3\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpblendd $170, %%ymm9, %%ymm4, %%ymm9\n\t"
        "vpmuludq %%ymm11, %%ymm7, %%ymm4\n\t"
        "vpmulld (%[w]), %%ymm7, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm9, %%ymm9\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpblendd $170, %%ymm3, %%ymm4, %%ymm3\n\t"
        "vpsubd %%ymm9, %%ymm8, %%ymm9\n\t"
        "vpsrlq $32, %%ymm2, %%ymm8\n\t"
        "vpmuludq %%ymm11, %%ymm2, %%ymm4\n\t"
        "vpmulld %%ymm15, %%ymm3, %%ymm3\n\t"
        "vpmuludq %%ymm11, %%ymm8, %%ymm8\n\t"
        "vpmulld (%[w]), %%ymm2, %%ymm2\n\t"
        "vpsrlq $32, %%ymm4, %%ymm4\n\t"
        "vpsubd %%ymm3, %%ymm7, %%ymm3\n\t"
        "vpblendd $170, %%ymm8, %%ymm4, %%ymm8\n\t"
        "vpaddd %%ymm14, %%ymm1, %%ymm4\n\t"
        "vpaddd %%ymm9, %%ymm1, %%ymm1\n\t"
        "vpaddd %%ymm3, %%ymm5, %%ymm7\n\t"
        "vpmulld %%ymm15, %%ymm8, %%ymm8\n\t"
        "vpsubd %%ymm9, %%ymm4, %%ymm9\n\t"
        "vpaddd %%ymm15, %%ymm0, %%ymm4\n\t"
        "vpaddd %%ymm14, %%ymm5, %%ymm5\n\t"
        "vpaddd %%ymm10, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm10, %%ymm4, %%ymm10\n\t"
        "vpsrlq $32, %%ymm7, %%ymm4\n\t"
        "vpsubd %%ymm3, %%ymm5, %%ymm3\n\t"
        "vpmuludq %%ymm12, %%ymm4, %%ymm4\n\t"
        "vpmuludq %%ymm12, %%ymm7, %%ymm5\n\t"
        "vpmulld 32(%[w]), %%ymm7, %%ymm7\n\t"
        "vpsubd %%ymm8, %%ymm2, %%ymm8\n\t"
        "vpsrlq $32, %%ymm3, %%ymm2\n\t"
        "vpmuludq %%ymm13, %%ymm2, %%ymm2\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpblendd $170, %%ymm4, %%ymm5, %%ymm4\n\t"
        "vpmuludq %%ymm13, %%ymm3, %%ymm5\n\t"
        "vpmulld 64(%[w]), %%ymm3, %%ymm3\n\t"
        "vpmulld %%ymm15, %%ymm4, %%ymm4\n\t"
        "vpsrlq $32, %%ymm5, %%ymm5\n\t"
        "vpblendd $170, %%ymm2, %%ymm5, %%ymm2\n\t"
        "vpsubd %%ymm4, %%ymm7, %%ymm4\n\t"
        "vpsubd %%ymm14, %%ymm1, %%ymm7\n\t"
        "vpsubd %%ymm14, %%ymm9, %%ymm5\n\t"
        "vpmulld %%ymm15, %%ymm2, %%ymm2\n\t"
        "vpminud %%ymm7, %%ymm1, %%ymm7\n\t"
        "vpminud %%ymm5, %%ymm9, %%ymm5\n\t"
        "vpaddd %%ymm14, %%ymm0, %%ymm9\n\t"
        "vpaddd %%ymm14, %%ymm10, %%ymm1\n\t"
        "vpaddd %%ymm6, %%ymm0, %%ymm0\n\t"
        "vpsubd %%ymm6, %%ymm9, %%ymm6\n\t"
        "vpaddd %%ymm8, %%ymm10, %%ymm10\n\t"
        "vpaddd %%ymm14, %%ymm7, %%ymm9\n\t"
        "vpsubd %%ymm8, %%ymm1, %%ymm8\n\t"
        "vpaddd %%ymm4, %%ymm7, %%ymm7\n\t"
        "vmovdqa %%ymm0, 32(%[a])\n\t"
        "vpsubd %%ymm2, %%ymm3, %%ymm2\n\t"
        "vpaddd %%ymm14, %%ymm5, %%ymm3\n\t"
        "vpsubd %%ymm4, %%ymm9, %%ymm4\n\t"
        "vmovdqa %%ymm6, 32(%[a],%[h])\n\t"
        "vpaddd %%ymm2, %%ymm5, %%ymm5\n\t"
        "vpsubd %%ymm2, %%ymm3, %%ymm2\n\t"
        "vmovdqa %%ymm10, 32(%[a],%[h],2)\n\t"
        "vmovdqa %%ymm8, 32(%[a],%[h3])\n\t"
        "vmovdqa %%ymm7, 32(%[b])\n\t"
        "vmovdqa %%ymm4, 32(%[b],%[h])\n\t"
        "vmovdqa %%ymm5, 32(%[b],%[h],2)\n\t"
        "vmovdqa %%ymm2, 32(%[b],%[h3])\n\t"
        "add $64, %[a]\n\t"
        "add $64, %[b]\n\t"
        "cmp %[end], %[a]\n\t"
        "jne 1b\n\t"
        : [a] "+r"(a), [b] "+r"(b)
        : [end] "r"(end), [h] "r"(32 * q), [h3] "r"(96 * q), [t] "r"(table), [w] "r"(w), [P] "m"(kP),
          [P2] "m"(k2P)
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

    // Whether a transform of nv = 2 * 4^j vectors has halves larger than a tile: its forward top
    // level may be radix 8 (forward_top8), which also runs the halves' first levels.
    static constexpr bool radix8(std::size_t nv) { return nv / 2 > kTile; }

    // visit() of group k of nv > kTile vectors without its forward level (forward_top8 ran it).
    void below(std::uint32_t* a, std::size_t nv, std::size_t k) const {
        const std::size_t h = nv / 4;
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

    // Whether the source lies in out at offset shift.
    bool in_place(const std::uint32_t* out) const { return in_ == out + shift_; }

    // Zeroes out[lo, hi) outside [shift, shift + size).
    void zero_outside(std::uint32_t* out, std::size_t lo, std::size_t hi) const {
        const std::size_t begin = std::clamp(shift_, lo, hi), end = std::clamp(end_, begin, hi);
        std::fill(out + lo, out + begin, 0);
        std::fill(out + end, out + hi, 0);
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

// Radix 8 (kernels::forward_top8_*) on the nv = 2 * 4^j vectors at a, for a source in place and
// in one half, which is zeroed outside the source first: the radix-2 level and the halves' first
// levels in one pass instead of three (25 against 45 us at 2^18, lib/poly/notes.md). Returns
// false (and does nothing) for other sources: out of place, its 12 streams 2^k vectors apart ran
// up to 10 times slower at some offsets of the source.
inline bool forward_top8(const Source& in, std::uint32_t* a, std::size_t nv, const std::uint32_t* roots) {
    const bool lower = in.within(0, nv / 2);
    if (!in.in_place(a) || !(lower || in.within(nv / 2, nv))) return false;
    const std::size_t half = 4 * nv;  // words
    in.zero_outside(a, lower ? 0 : half, lower ? half : 2 * half);
    auto* v = reinterpret_cast<Vec*>(a);
    if (lower) kernels::forward_top8_lower(v, nv / 8, roots);
    else kernels::forward_top8_upper(v, nv / 8, roots);
    return true;
}

// The forward top level of a transform of nv = 2 * 4^j vectors at a from in (if the bottom has
// one) and the subtrees of its halves; the inverse top level is the caller's.
template <class Bottom>
void radix2_halves(const Recursion<Bottom>& recursion, const Source& in, std::uint32_t* a, std::size_t nv,
                   const std::uint32_t* roots) {
    const std::size_t h = nv / 2;
    if constexpr (Bottom::kForward) {
        if (recursion.radix8(nv) && forward_top8(in, a, nv, roots)) {
            recursion.below(a, h, 0);
            recursion.below(a + 8 * h, h, 1);
            return;
        }
        forward_top2(in, reinterpret_cast<Vec*>(a), h);
    }
    recursion.visit(a, h, 0);
    recursion.visit(a + 8 * h, h, 1);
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
    // n / 8 = 4^j: one radix-4 group; n / 8 = 2 * 4^j: a radix-2 level, forward in larger
    // transforms radix 8 with the halves' first levels where it applies (radix2_halves).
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
            radix2_halves(recursion, in, a.data(), nv, roots_);
            if constexpr (Bottom::kInverse) inverse_top2(v, nv / 2, output, scale);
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

namespace poly {

namespace detail {

// Coefficients computed directly before the Newton steps; the first step uses transforms of
// length kExpBase.
inline constexpr std::size_t kExpBase = 64;

// g = exp(f) mod x^n, n = g.size() <= kExpBase, from q = x f': n g_n = sum_k q[k] g[n - k].
inline void exp_direct(std::span<const std::uint32_t> q, std::span<std::uint32_t> g) {
    using ntt::detail::multiply_mod;
    std::uint32_t inv[kExpBase] = {0, 1};  // inv[i] = 1 / i
    for (std::size_t i = 2; i < g.size(); ++i) inv[i] = multiply_mod(kP - kP / std::uint32_t(i), inv[kP % i]);
    g[0] = 1;
    for (std::size_t i = 1; i < g.size(); ++i) {
        std::uint64_t sum = 0;  // fewer than kExpBase terms < P
        for (std::size_t k = 1; k <= i; ++k) sum += std::uint64_t(q[k]) * g[i - k] % kP;
        g[i] = multiply_mod(std::uint32_t(sum % kP), inv[i]);
    }
}

// out[i] = (first + i) a[i] for i < out.size() = a.size(); out may be a (in place).
inline void multiply_by_index(std::span<const std::uint32_t> a, std::size_t first, std::span<std::uint32_t> out) {
    const std::size_t n = out.size(), full = n / 8 * 8;
    Indices index(first);
    for (std::size_t i = 0; i < full; i += 8, index.next())
        store_unaligned(out.data() + i, canonical(montgomery(load_unaligned(a.data() + i), index.value())));
    for (std::size_t i = full; i < n; ++i) out[i] = ntt::detail::multiply_mod(std::uint32_t((first + i) % kP), a[i]);
}

// Words of the larger scratch buffers: a power of two >= n, at least 2 kExpBase.
inline std::size_t exp_length(std::size_t n) {
    return std::size_t(1) << std::max(Transform::kMinLog + 1, int(std::bit_width(std::max<std::size_t>(n, 2) - 1)));
}

}  // namespace detail

// Transform length exp uses for n coefficients: the Transform needs lg_max >= this. The last
// step's transforms have length exp_length(n) / 2, as do the full steps' doublings.
inline int exp_log(std::size_t n) { return std::countr_zero(detail::exp_length(n)) - 1; }

namespace detail {

// Transforms of length m = exp_length(n) / 2 of q mod x^m (low) and of q[m, 3m/2) (block2) that a
// caller of exp_newton already has; empty if not. exp has none (NoQTransforms).
struct QTransforms {
    std::span<const std::uint32_t> low, block2;
};
struct NoQTransforms {};

// A product as Transform's run() computes it (the forward top level of in if the bottom has one,
// the subtrees, the inverse top level times scale), its output half written to `to` (at most n/2
// words, any alignment) instead of out's: the caller needs no copy. out (n words) is the work span.
template <class Bottom>
void product_to(const Transform& t, std::span<std::uint32_t> out, const Source& in, const Bottom& bottom,
                std::uint32_t scale, Half output, std::span<std::uint32_t> to) {
    const std::size_t nv = out.size() / 8;
    auto* v = reinterpret_cast<Vec*>(out.data());
    const Recursion recursion(t.roots(), t.inverse_roots(), bottom);
    const Factor s(scale);
    const auto put = [to, &s](std::size_t j, Vec x) {  // vector j of the half; lanes past to.size() dropped
        const Vec y = reduce(times(x, s), kP);
        if (8 * j + 8 <= to.size()) return store_unaligned(to.data() + 8 * j, y);
        if (8 * j >= to.size()) return;
        const Vec lanes = _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
        const Vec mask = _mm256_cmpgt_epi32(broadcast(std::uint32_t(to.size() - 8 * j)), lanes);
        _mm256_maskstore_epi32(reinterpret_cast<int*>(to.data() + 8 * j), mask, y);
    };
    const bool lower = output == Half::kLower;
    if (std::countr_zero(nv) % 2 == 0) {
        const std::size_t h = nv / 4;
        if constexpr (Bottom::kForward) forward_top4(in, v, h, t.roots());
        for (std::size_t q = 0; q < 4; ++q) recursion.visit(out.data() + 8 * q * h, h, q);
        const Factor z(t.inverse_roots()[1], t.inverse_roots()[9]);
        for (std::size_t j = 0; j < h; ++j) {
            const Vec ab = low(add(v[j], v[j + h])), cd = low(add(v[j + 2 * h], v[j + 3 * h]));
            const Vec amb = low(diff(v[j], v[j + h])), cmd = times(diff(v[j + 2 * h], v[j + 3 * h]), z);
            put(j, lower ? add(ab, cd) : diff(ab, cd));
            put(j + h, lower ? add(amb, cmd) : diff(amb, cmd));
        }
    } else {
        const std::size_t h = nv / 2;
        radix2_halves(recursion, in, out.data(), nv, t.roots());
        for (std::size_t j = 0; j < h; ++j) put(j, lower ? add(v[j], v[j + h]) : diff(v[j], v[j + h]));
    }
}

// The last Newton step of exp_newton() below, from g mod x^m to g mod x^n, m < n <= 2m, with
// transforms of length m only, in blocks of B = m/2 coefficients: g_k = g[kB, kB + B), q_k
// likewise (q = x f'). From the previous step: H = T_m(h0), h0 = 1 / g mod x^B, and G0 = T_m(g0)
// (computed here when there was no previous step). For G = g mod x^(kB), k >= 1,
// g = G exp(f - log G), so g_k = g0 (f - log G)[kB, kB + B) mod x^B. As x (f - log G)' =
// (q G - x G') / G and x G' = q G mod x^(kB), the coefficients of x (f - log G)' from kB on are
// those of (q G) h0:
//   t = ((q mod x^(kB)) G)[kB, kB + B) h0 mod x^B + q_k   (q_k G h0 = q_k mod x^B)
//   g_k = g0 (t / (kB + i)) mod x^B.
// Block 2 from r = (q mod x^m)(g mod x^m) mod (x^m - 1) = x G' + (q G)[m, 2m), G = g mod x^m:
//   t = r[0, B) h0 mod x^B - q_0 + q_2   (x G' h0 = q mod x^B).
// Block 3: (q G)[3B, 4B), G = g mod x^(3B), is (q_1 g_1)[B, 2B) = r[B, 2B) - x G'[B, 2B) plus
//   the upper half of ((q_0 + x^B q_1) g_2 + q_2 (g_0 + x^B g_1)) mod (x^m - 1).
// 14 transforms and 7 leaf products of length m (a full step: 16 and 7); 7 and 3 when n - m <= B.
// q as for exp_newton: q mod x^m in lo (overwritten here), the rest in g[m, n) until g_2 and g_3
// replace it. Spans: gt = [G0, T_m(g)] and w of 2m words, work of m words; ht holds H.
// given (a QTransforms) may hold T_m(q mod x^m) and T_m(q_2).
template <class Given>
[[gnu::always_inline]] inline void exp_last_step(const Transform& t, std::span<std::uint32_t> lo, std::span<std::uint32_t> g,
                                                 std::size_t m, bool first, std::span<std::uint32_t> gt,
                                                 std::span<const std::uint32_t> ht, std::span<std::uint32_t> w,
                                                 std::span<std::uint32_t> work, const Given& given) {
    const std::size_t n = g.size(), half = m / 2, rest = n - m, count = std::min(rest, half);
    const bool upper = rest > half;  // block 3
    const std::span<std::uint32_t> g0t = gt.first(m), glt = gt.subspan(m, m), own = w.first(m), r = w.subspan(m, m);
    std::span<const std::uint32_t> qt = own, q2t = lo;
    bool given_low = false, given_block2 = false;
    if constexpr (std::is_same_v<Given, QTransforms>) {
        given_low = !given.low.empty(), given_block2 = !given.block2.empty();
        if (given_low) qt = given.low;
        if (given_block2) q2t = given.block2;
    }
    const auto q = [g, n](std::size_t i) {  // q[i, i + 8) for m <= i < n, from g; zero from n on
        if (i + 8 <= n) return load_unaligned(g.data() + i);
        alignas(32) std::uint32_t x[8] = {};
        std::copy(g.begin() + std::ptrdiff_t(i), g.end(), x);
        return load(x);
    };
    if (first) t.forward(g.first(half), 0, g0t);
    t.forward(g.first(m), 0, glt);
    if (given_low) {
        t.inverse_product(qt, glt, r, upper ? Half::kBoth : Half::kLower);
    } else if (upper) {  // T_m(q mod x^m) in own, again for block 3
        t.forward(lo, 0, own);
        t.inverse_product(own, glt, r);
    } else {
        t.cyclic_product(lo, 0, r, glt, Half::kLower);
    }
    // Block 2: s at r[0, count), then g_2.
    t.forward(r.first(half), 0, work);
    t.inverse_product(ht, work, work, Half::kLower);
    detail::divide_by_index(m, r.first(count), [&](std::size_t i) {
        const Vec x = reduce(add(load(work.data() + i), q(m + i)), kP);
        return add(x, _mm256_sub_epi32(broadcast(kP), load(lo.data() + i)));
    });
    if (upper && !given_block2) t.forward(g.subspan(m, half), 0, lo);  // T_m(q_2): q mod x^m is no longer read
    t.forward(r.first(count), 0, work);
    const std::uint32_t scale = kInverseScales[1][std::countr_zero(m)];
    const Source none(nullptr, 0, 0);
    product_to(t, work, none, InverseProductBottom{{t.roots(), t.inverse_roots(), work.data()}, g0t.data()}, scale,
               Half::kLower, g.subspan(m, count));
    if (!upper) return;
    // Block 3: (q G)[3B, 4B) at r[B, 2B), s at r[0, rest - B), then g_3.
    t.forward(g.subspan(m, half), 0, work);
    const Transform::Pair pairs[] = {{work, qt}, {q2t, glt}};
    t.inverse_product_sum(pairs, work, Half::kUpper);
    Indices index(half);
    for (std::size_t i = half; i < m; i += 8, index.next()) {
        const Vec xg = montgomery(load_unaligned(g.data() + i), index.value());  // x G' < 2P
        const Vec sum = add(load(r.data() + i), load(work.data() + i));
        store(r.data() + i, canonical(_mm256_sub_epi32(add(sum, broadcast(2 * kP)), xg)));
    }
    t.forward(r.subspan(half, half), 0, own);
    t.inverse_product(ht, own, own, Half::kLower);
    detail::divide_by_index(m + half, r.first(rest - half),
                            [&](std::size_t i) { return add(load(own.data() + i), q(m + half + i)); });
    t.forward(r.first(rest - half), 0, own);
    product_to(t, own, none, InverseProductBottom{{t.roots(), t.inverse_roots(), own.data()}, g0t.data()}, scale,
               Half::kLower, g.subspan(m + half, rest - half));
}

// The Newton steps of exp() below, from g mod x^kExpBase (given) to g mod x^n, n = g.size() >
// kExpBase, for x g' = q g: q[i] is lo[i] below m = lo.size() = exp_length(n) / 2 and g[i] from
// m on (g's coefficients replace it); lo is overwritten. Each step is invariant under scaling g,
// so g[0] may be any nonzero constant. scratch: exp_newton_scratch(n). given: transforms for the
// last step (exp_last_step), outside the scratch.
template <class Given = NoQTransforms>
[[gnu::always_inline]] inline void exp_newton(const Transform& t, std::span<std::uint32_t> lo, std::span<std::uint32_t> g,
                                              std::span<std::uint32_t> scratch, const Given& given = {}) {
    const std::size_t n = g.size(), len = 2 * lo.size();
    const auto take = [&scratch](std::size_t words) {
        const std::span<std::uint32_t> s = scratch.first(words);
        scratch = scratch.subspan(Arena::footprint(words));
        return s;
    };
    const std::span<std::uint32_t> h = take(len / 2), gt = take(len), ht = take(len / 2), w = take(len);
    std::size_t m = kExpBase;
    inverse_direct(g, h.first(m / 2));
    t.forward(h.first(m / 2), 0, ht.first(m));
    for (; 2 * m < n; m *= 2) {
        const std::size_t half = m / 2;
        const std::span<std::uint32_t> g_low = gt.first(m), h_low = ht.first(m), w_low = w.first(m);
        t.forward(g.first(m), 0, g_low);
        // h[m/2, m) = -(h e mod x^(m/2)), e = (g h)[m/2, m)
        t.inverse_product(g_low, h_low, w_low, Half::kUpper);
        const std::uint32_t negated = ntt::detail::multiply_mod(kInverseScales[1][std::countr_zero(m)], kP - 1);
        product_to(t, w_low, Source(w_low.data() + half, half, half), ProductBottom{t.roots(), t.inverse_roots(), h_low.data()},
                   negated, Half::kUpper, h.subspan(half, half));
        // T_m(r) = T_m(q mod x^m) G_lo at w[0, m), r at gt[m, 2m) until G's upper half goes there
        t.forward_product(lo.first(m), 0, w_low, g_low);
        t.inverse(w_low, gt.subspan(m, m));
        // t = h r mod x^m from T_2m(r) = [T_m(r), its upper half] and T_2m(h)
        t.forward(h.first(m), 0, ht.first(2 * m));
        t.forward_upper(gt.subspan(m, m), 0, w.subspan(m, m));
        t.inverse_product(w.first(2 * m), ht.first(2 * m), w.first(2 * m), Half::kLower);
        // s at w[m, 2m), then g s mod x^m there
        detail::divide_by_index(m, w.subspan(m, m), [&](std::size_t i) {
            const Vec x = reduce(add(load(w.data() + i), load(lo.data() + m + i)), kP);
            return add(x, _mm256_sub_epi32(broadcast(kP), load(lo.data() + i)));
        });
        t.forward_upper(g.first(m), 0, gt.subspan(m, m));
        product_to(t, w.first(2 * m), Source(w.data() + m, m, m), ProductBottom{t.roots(), t.inverse_roots(), gt.data()},
                   kInverseScales[1][std::countr_zero(2 * m)], Half::kUpper, g.subspan(m, m));
    }
    exp_last_step(t, lo, g, m, m == kExpBase, gt, ht, w, h, given);
}

inline std::size_t exp_newton_scratch(std::size_t n) {
    const std::size_t len = exp_length(n);
    return 2 * Arena::footprint(len) + 2 * Arena::footprint(len / 2);
}

}  // namespace detail

// Scratch words for exp() of n coefficients.
inline std::size_t exp_scratch(std::size_t n) {
    return Arena::footprint(detail::exp_length(n) / 2) + detail::exp_newton_scratch(n);
}

// g = exp(f) mod x^n for n = g.size() >= 1. f[0] = 0; coefficients of f past f.size() are zero.
// g may be f (f is read first). scratch: exp_scratch(n) words, 32-byte aligned (from an Arena).
// t: lg_max >= exp_log(n).
//
// Newton steps double the known prefix g = exp(f) mod x^m, keeping h = 1 / g mod x^(m/2) and
// its transform of length m. With q = x f' (so x g' = q g) and Q = q mod x^m, by transforms of
// length m and 2m:
//   h = h - x^(m/2) (h (g h)[m/2, m) mod x^(m/2))   now h = 1 / g mod x^m
//   r = Q g mod (x^m - 1)                          = (Q g)[m, 2m) + x g'
//   t = h r mod x^m                                = h (Q g)[m, 2m) + Q
//   s = (f - log g)[m, 2m) = (q[m, 2m) + t - Q) / (m + i)
//   g[m, 2m) = g s mod x^m
// since x g'/g = Q - x^m h (Q g)[m, 2m) mod x^(2m). T_m(r) = T_m(Q) T_m(g) is the lower half of
// T_2m(r). Per step: 8 transforms of length 2m and 3.5 leaf products of that length. The last
// step works in blocks of m/2 (detail::exp_last_step). q is kept below exp_length(n) / 2 in the
// scratch and from there on in g, which the last step fills only after reading it.
inline void exp(const Transform& t, std::span<const std::uint32_t> f, std::span<std::uint32_t> g,
                std::span<std::uint32_t> scratch) {
    using namespace detail;
    const std::size_t n = g.size(), m = exp_length(n) / 2, size = std::min(f.size(), n), below = std::min(size, m);
    const std::span<std::uint32_t> lo = scratch.first(m);
    multiply_by_index(f.first(below), 0, lo.first(below));
    std::fill(lo.begin() + std::ptrdiff_t(below), lo.end(), 0);
    if (size > m) multiply_by_index(f.subspan(m, size - m), m, g.subspan(m, size - m));  // in place if g is f
    if (n > std::max(size, m)) std::fill(g.begin() + std::ptrdiff_t(std::max(size, m)), g.end(), 0);
    exp_direct(lo, g.first(std::min(n, kExpBase)));
    if (n > kExpBase) exp_newton(t, lo, g, scratch.subspan(Arena::footprint(m)));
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

// A log_derivative callback for the blocks' transforms that ignores them.
struct IgnoreTransforms {
    void operator()(std::size_t, std::span<const std::uint32_t>) const {}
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
// > first + q.size(). transformed(j, T(q_j)) receives the transform of length 2k of each block
// but the last, valid until the next block starts (T(q_0) until the end).
// scratch: log_derivative_scratch(n) words; t: lg_max >= log_derivative_log(n).
template <class Sink, class Transformed = IgnoreTransforms>
[[gnu::always_inline]] inline void log_derivative(const Transform& t, std::span<const std::uint32_t> f, std::size_t n,
                                                  std::span<std::uint32_t> scratch, const Sink& sink,
                                                  const Transformed& transformed = {}) {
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
        if (j + 1 < blocks) {
            t.forward(work.first(k), 0, work);
            transformed(j, std::span<const std::uint32_t>(work));
        }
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

namespace detail {

// out = e x (a + s b) + (alpha + s beta) for transforms a, b of length n = out.size() >= 128
// (b only if kSum) and alpha, beta <= P, where s = x^(n/2) is 1 on the lower half of the leaves
// and -1 on the upper half. Leaf p of x a is (w_p a_7, a_0, .., a_6): per 8 leaves, the lanes 7
// are gathered into one vector for their products with w_p. out may be a or b.
template <bool kSum>
void times_x(const std::uint32_t* roots, const std::uint32_t* a, const std::uint32_t* b, std::uint32_t e,
             std::uint32_t alpha, std::uint32_t beta, std::span<std::uint32_t> out) {
    const std::size_t leaves = out.size() / 8;
    const Factor scale(e);
    const Vec rotate = _mm256_setr_epi32(7, 0, 1, 2, 3, 4, 5, 6), odd = _mm256_setr_epi32(0, -1, 0, -1, 0, -1, 0, -1);
    const std::uint32_t constants[2] = {(alpha + beta) % kP, (alpha + kP - beta) % kP};
    for (std::size_t p = 0; p < leaves; p += 8) {
        const bool upper = p >= leaves / 2;
        // w_p for leaves p .. p + 7: r[p/2 + i] for even p, -r[p/2 + i] (quotient ~q) for odd p
        const Factors r = entries(roots, p / 16 * 8);
        const Vec pick = p % 16 ? _mm256_setr_epi32(4, 4, 5, 5, 6, 6, 7, 7) : _mm256_setr_epi32(0, 0, 1, 1, 2, 2, 3, 3);
        const Vec rw = _mm256_permutevar8x32_epi32(r.w, pick), rq = _mm256_permutevar8x32_epi32(r.q, pick);
        const Factors w{_mm256_blend_epi32(rw, _mm256_sub_epi32(broadcast(kP), rw), 0xAA), _mm256_xor_si256(rq, odd)};
        Vec y[8];  // e (a + s b), canonical
#pragma GCC unroll 8
        for (std::size_t i = 0; i < 8; ++i) {
            Vec c = load(a + 8 * (p + i));
            if constexpr (kSum) c = upper ? difference(c, load(b + 8 * (p + i))) : reduce(add(c, load(b + 8 * (p + i))), kP);
            y[i] = reduce(times(c, scale), kP);
        }
        // lane i of z: lane 7 of y[i] times w_(p+i), plus the constant
        const Vec t01 = _mm256_unpackhi_epi32(y[0], y[1]), t23 = _mm256_unpackhi_epi32(y[2], y[3]);
        const Vec t45 = _mm256_unpackhi_epi32(y[4], y[5]), t67 = _mm256_unpackhi_epi32(y[6], y[7]);
        const Vec u03 = _mm256_unpackhi_epi64(t01, t23), u47 = _mm256_unpackhi_epi64(t45, t67);
        const Vec z = canonical(add(times(_mm256_permute2x128_si256(u03, u47, 0x31), w), broadcast(constants[upper])));
        const Vec zh = _mm256_permute2x128_si256(z, z, 0x11);
        const Vec lane0[8] = {z,  _mm256_srli_si256(z, 4),  _mm256_srli_si256(z, 8),  _mm256_srli_si256(z, 12),
                              zh, _mm256_srli_si256(zh, 4), _mm256_srli_si256(zh, 8), _mm256_srli_si256(zh, 12)};
#pragma GCC unroll 8
        for (std::size_t i = 0; i < 8; ++i)
            store(out.data() + 8 * (p + i), _mm256_blend_epi32(_mm256_permutevar8x32_epi32(y[i], rotate), lane0[i], 1));
    }
}

}  // namespace detail

// Transform length power uses for n coefficients: the Transform needs lg_max >= this.
inline int power_log(std::size_t n) { return std::max(detail::log_derivative_log(n), exp_log(n)); }

// Scratch words for power() of n coefficients.
inline std::size_t power_scratch(std::size_t n) {
    return 3 * Arena::footprint(detail::exp_length(n) / 2) +
           std::max(detail::log_derivative_scratch(n), detail::exp_newton_scratch(n));
}

// g = c exp(e log(f / f[0])) mod x^n for n = g.size() >= 1, f[0] != 0, e and c residues.
// Coefficients of f past f.size() are zero. g may be f; otherwise the two must not overlap.
// scratch: power_scratch(n) words, 32-byte aligned (from an Arena). t: lg_max >= power_log(n).
//
// g solves x g' = q g with q = e x f'/f and g[0] = c: f'/f by the blocked division of log, then
// the Newton steps of exp, which do not depend on the scale of g. q is kept as exp_newton takes
// it: below m = exp_length(n) / 2 in the scratch, from m on in g, where log_derivative no longer
// reads f. When the division's blocks d_j of f'/f have k = m/2 coefficients, the last step's
// transforms of length m of q mod x^m and of q[m, m + k) come from the division's T(d_0), T(d_1)
// and T(d_2): q mod x^m = e x (d_0 + x^k d_1) - q[m] x^m and q[m, m + k) = q[m] + e x d_2 -
// q[m + k] x^k, with x^m = 1 on every leaf.
inline void power(const Transform& t, std::span<const std::uint32_t> f, std::uint32_t e, std::uint32_t c,
                  std::span<std::uint32_t> g, std::span<std::uint32_t> scratch) {
    using namespace detail;
    const std::size_t n = g.size(), m = exp_length(n) / 2, k = m / 2, stride = Arena::footprint(m);
    if (f.empty() || f[0] == 0) std::abort();
    const std::span<std::uint32_t> lo = scratch.first(m), rest = scratch.subspan(3 * stride);
    const auto q = [&](std::size_t i) { return i < m ? lo.data() + i : g.data() + i; };
    const Factor factor(e);
    // T_m(q mod x^m) and T_m(q[m, m + k)), if the division has the transforms they come from
    const bool reuse = m >= 128 && log_block(n) == k && log_blocks(n) >= 3;
    const bool block2 = reuse && log_blocks(n) == 4 && n - m > k;
    const std::span<std::uint32_t> qt = scratch.subspan(stride, reuse ? m : 0);
    const std::span<std::uint32_t> q2t = scratch.subspan(2 * stride, block2 ? m : 0);
    const std::uint32_t* d0t = nullptr;
    lo[0] = 0;
    if (n >= 2)
        log_derivative(
            t, f, n, rest,
            [&](std::size_t first, std::span<const std::uint32_t> d) {  // q[first + 1 + i] = e d[i]
                std::size_t i = 0;
                for (; i + 8 <= d.size(); i += 8) {
                    const std::size_t at = first + 1 + i;
                    const Vec x = reduce(times(load(d.data() + i), factor), kP);
                    if (at + 8 <= m || at >= m) {
                        store_unaligned(q(at), x);
                    } else {
                        alignas(32) std::uint32_t words[8];
                        store(words, x);
                        for (std::size_t j = 0; j < 8; ++j) *q(at + j) = words[j];
                    }
                }
                for (; i < d.size(); ++i) *q(first + 1 + i) = ntt::detail::multiply_mod(d[i], e);
            },
            [&](std::size_t j, std::span<const std::uint32_t> dt) {  // dt = T(d_j)
                if (j == 0) d0t = dt.data();
                if (j == 1 && reuse) times_x<true>(t.roots(), d0t, dt.data(), e, kP - *q(m), 0, qt);
                if (j == 2 && block2) times_x<false>(t.roots(), dt.data(), nullptr, e, *q(m), kP - *q(m + k), q2t);
            });
    const std::span<std::uint32_t> start = g.first(std::min(n, kExpBase));
    exp_direct(lo, start);
    for (std::uint32_t& x : start) x = ntt::detail::multiply_mod(x, c);
    if (n > kExpBase) exp_newton(t, lo, g, rest, QTransforms{qt, q2t});
}

}  // namespace poly

namespace {
constexpr std::uint32_t kP = poly::kModulus;

// b = f^M mod x^n in place of f (n = b.size()).
void power(poly::Arena& arena, std::span<std::uint32_t> b, std::uint64_t m) {
    const std::size_t n = b.size();
    const std::size_t k = std::size_t(std::find_if(b.begin(), b.end(), [](std::uint32_t x) { return x != 0; }) - b.begin());
    if (m == 0 || k == n || (k > 0 && m > (n - 1) / k)) {  // f^M = 1, or f^M = 0 mod x^n
        std::fill(b.begin(), b.end(), 0);
        if (m == 0) b[0] = 1;
        return;
    }
    const std::size_t shift = k * m, size = n - shift;
    const std::span<std::uint32_t> u = b.subspan(k, size);
    const poly::Transform transform(arena, poly::power_log(size));
    const std::uint32_t c = ntt::detail::power(u[0], std::uint32_t(m % (kP - 1)));
    poly::power(transform, u, std::uint32_t(m % kP), c, u, arena.take(poly::power_scratch(size)));
    if (shift == k) return;  // M = 1 or k = 0: u is in place
    std::copy_backward(u.begin(), u.end(), b.end());  // to b[shift, n)
    std::fill_n(b.begin(), shift, 0);
}
}  // namespace


struct Solver {
  std::size_t n;
  std::unique_ptr<poly::Arena> input;
  std::span<std::uint32_t> b, out;
  std::unique_ptr<poly::Arena> arena;

  Solver(const std::vector<i64>& a, i64 m) : n(a.size()), exp(m) {
    input = std::make_unique<poly::Arena>(poly::Arena::footprint(n));
    b = input->take(n);
    for (std::size_t i = 0; i < n; ++i) b[i] = std::uint32_t(a[i]);
  }

  void run() {
    const int lg = poly::power_log(n);
    arena = std::make_unique<poly::Arena>(poly::Transform::words(lg) + poly::power_scratch(n));
    power(*arena, b, std::uint64_t(exp));
    out = b;
  }

  std::vector<i64> answer() const {
    std::vector<i64> r(n);
    for (std::size_t i = 0; i < n; ++i) r[i] = out[i];
    return r;
  }

  i64 exp;
};

#else  // sol/correct.cpp の写し (非 x86)
#include <string>
#include <iostream>
#include <vector>
#include <cassert>
#include <random>

constexpr long long p=998244353;

long long ADD(long long a,long long b) {
  return a+b>=p?a+b-p:a+b;
}

std::vector<long long> trim(std::vector<long long> a,int n) {
  std::vector<long long> b(n,0);
  for (int i=0;i<std::min(n,(int)a.size());++i) b[i]=a[i];
  return b;
}

std::vector<long long> shift(std::vector<long long> a,int shift) {
  std::vector<long long> b(a.size(),0);
  for (int i=0;i<(int)a.size();++i) b[i]=(0<=i-shift&&i-shift<(int)a.size())?a[i-shift]:0;
  return b;
}

long long pow_mod(long long a,long long n) {
  return n==0?1:(pow_mod(a*a%p,n/2)*(n%2==1?a:1))%p;
}

long long inv(long long a) {
  return pow_mod(a,p-2);
}

std::vector<long long> add(std::vector<long long> a,std::vector<long long> b) {
  int n=std::max(a.size(),b.size());
  std::vector<long long> c(n);
  a.resize(n);b.resize(n);
  for (int i=0;i<n;++i) c[i]=ADD(a[i],b[i]);
  return c;
}

std::vector<long long> subtract(std::vector<long long> a,std::vector<long long> b) {
  int n=std::max(a.size(),b.size());
  std::vector<long long> c(n);
  a.resize(n);b.resize(n);
  for (int i=0;i<n;++i) c[i]=ADD(a[i],p-b[i]);
  return c;
}

void fft(std::vector<long long> &a,long long g) {
  int n=a.size();
  g=pow_mod(g,(p-1)/n);
  {
    int i=0;
    for (int j=0;j<n;++j) {
      if (i>j) std::swap(a[i],a[j]);
      for (int k=n/2;k>(i^=k);k/=2) ;
    }
  }
  for (int len=1;len<=n/2;len*=2) {
    long mul=pow_mod(g,n/(2*len));
    for (int src=0;src<n;src+=2*len) {
      long long x=1;
      for (int pos=src;pos<src+len;++pos) {
        long long A=a[pos];
        long long B=a[pos+len]*x%p;
        a[pos]=ADD(A,B);
        a[pos+len]=ADD(A,p-B);
        x=x*mul%p;
      }
    }
  }
}

std::vector<long long> mul(std::vector<long long> a,std::vector<long long> b) {
  long long g=3;
  int n=1;
  while (n<(int)(a.size()+b.size()-1)) n*=2;
  a.resize(n);
  b.resize(n);
  fft(a,g);
  fft(b,g);
  long long inv_n=inv(n);
  for (int i=0;i<n;++i) a[i]=a[i]*b[i]%p*inv_n%p;
  fft(a,inv(g));
  return a;
}

std::vector<long long> mul(std::vector<long long> a,long long b) {
  int n=a.size();
  std::vector<long long> c(n);
  for (int i=0;i<n;++i) c[i]=a[i]*b%p;
  return c;
}

std::vector<long long> inv(std::vector<long long> a) {
  int n=a.size();
  std::vector<long long> b={inv(a[0])};
  for (int len=1;len<n;len*=2) {
    b=subtract(mul(b,2),trim(mul(mul(b,b),trim(a,2*len)),2*len));
  }
  return b;
}

std::vector<long long> differentiate(std::vector<long long> a) {
  int n=a.size();
  std::vector<long long> b(n,0);
  for (int i=0;i+1<n;++i) b[i]=(i+1)*a[i+1]%p;
  return b;
}

std::vector<long long> integrate(std::vector<long long> a) {
  int n=a.size();
  std::vector<long long> b(n,0);
  for (int i=1;i<n;++i) b[i]=inv(i)*a[i-1]%p;
  return b;
}

std::vector<long long> log(std::vector<long long> a) {
  assert(a[0]==1);
  return integrate(mul(differentiate(a),inv(a)));
}

std::vector<long long> exp(std::vector<long long> a) {
  assert(a[0]==0);
  int n=a.size();
  std::vector<long long> b={1};
  for (int len=1;len<n;len*=2) {
    std::vector<long long> tmp=subtract(trim(a,2*len),log(trim(b,2*len)));
    ++tmp[0];
    b=trim(mul(b,tmp),2*len);
  }
  return b;
}

std::vector<long long> pow(std::vector<long long> a, long long n) {
  if(n==0){
    fill(a.begin(), a.end(), 0);
    a[0] = 1;
    return a;
  }
  long long s=0;
  long long sz = a.size();
  while (s<sz && a[s]==0) ++s;
  if (s==sz) return a;

  // s * n >= a.size()
  if((n > 0) && (s >= (sz + n - 1) / n)){
    fill(a.begin(), a.end(), 0);
    return a;
  }

  a=shift(a,-s);
  long long b=inv(a[0]);
  for (int i=0;i<sz;++i) a[i]=b*a[i]%p;
  a=log(a);
  for (int i=0;i<sz;++i) a[i]=n%p*a[i]%p;
  a=exp(a);
  b=pow_mod(inv(b),n%(p-1));
  for (int i=0;i<sz;++i) a[i]=b*a[i]%p;
  a=shift(a,s*n);
  return a;
}

std::vector<long long> pow_exact(std::vector<long long> a,int n) {
  std::vector<long long> b={1};
  for (int i=0;i<n;++i) b=trim(mul(b,a),a.size());
  return b;
}

void verify() {
  std::random_device seed_gen;
  std::mt19937_64 engine(seed_gen());
  for (int t=0;t<100000;++t) {
    int n=engine()%100+1;
    int k=engine()%100+1;;
    std::vector<long long> a(n);
    for (int i=0;i<n;++i) a[i]=engine()%p;
    std::vector<long long> u=pow(a,k);
    std::vector<long long> v=pow_exact(a,k);
    for (int i=0;i<n;++i) {
      assert(u[i]==v[i]);
    }
    std::cout << "case" << t << ":passed" << std::endl;
  }
}


struct Solver {
  int n;
  i64 exp;
  std::vector<long long> a;
  std::vector<long long> out;

  Solver(const std::vector<i64>& src, i64 m) : n(int(src.size())), exp(m), a(src.begin(), src.end()) {}

  void run() { out = pow(a, exp); }

  std::vector<i64> answer() const {
    std::vector<i64> r(n, 0);  // 元の main と同じく先頭 n 項だけ返す
    for (int i = 0; i < n && i < int(out.size()); ++i) r[i] = out[i];
    return r;
  }
};

#endif
