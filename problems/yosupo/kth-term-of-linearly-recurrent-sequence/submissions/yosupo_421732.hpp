#pragma once
// Kth term of Linearly Recurrent Sequence の Library Checker の C++ の最速。
//
// https://judge.yosupo.jp/submission/421732 (cpp20、ケースの最大 56 ms、20 ケース) の写し。
// 作者は一覧に出ない。全体の最速は Rust の 425726 (51 ms) なので、C++ の最速を写した
// (C++ の 2 番手は 66 ms で、sounansya の 412916 と 411752 が同点)。
// 方式: Bostan–Mori。P / Q の係数を長さ 2H の NTT の上で掛け (2H の前半と後半に同じ列を入れて
// 1 回の変換で 2 本を兼ねる)、偶数・奇数の次数を残す操作を k を 1 ビットずつ進めながら
// 点ごとの積と 1/2 段の middle で回す。次数の半分が変換の長さを切ったら長さを落としてやり直す。
// d <= 32 は学校式、k <= 256 は級数の漸化式で出し、最後の 2 倍の係数は反復回数で掛ける。
// Montgomery の剰余で計算し、AVX2 は関数ごとの target("avx2") 属性で付け、実行時に
// __builtin_cpu_supports("avx2") で分ける。x86 以外はファイル内のスカラーの経路を回す。
// 変えた所:
//   - 入出力 (read_numbers などと main) を外し、base.cpp の Solver の口にした。入力の数値を
//     読む変換は構築子、計算は run() に置く。Montgomery への変換 (vec_to_mont) は元の main と
//     同じく run() の中で行う。
//   - 根の表を作る ntt_init とメモリの確保 (6 * cap 語) は、元の main と同じく run() の中で行う。
//     静的な変数はゼロ初期化だけで、C++ の静的な構築子は走らない。
//   - このファイルは x86 以外でもスカラーの経路で組めて同じ答えになるので、#else は置いていない。
//   - std::__lg、using namespace std、#pragma GCC target は元から無い。

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#define RESTRICT __restrict__
#elif defined(__cplusplus)
#define RESTRICT
#else
#define RESTRICT restrict
#endif

#define MOD 998244353u
#define MONT_NINV 998244351u
#define MONT_ONE 301989884u
#define MONT_R2 932051910u
#define MONT_TWO_MOD (2u * MOD)
#define MOD_PRIMITIVE_ROOT 3u
#define MOD_MAX_LOG 23

typedef uint32_t mint;

static inline uint32_t mont_reduce_lazy(uint64_t t) {
    uint32_t m = (uint32_t)t * MONT_NINV;
    return (uint32_t)((t + (uint64_t)m * MOD) >> 32);
}

static inline uint32_t mont_reduce(uint64_t t) {
    uint32_t r = mont_reduce_lazy(t);
    return r >= MOD ? r - MOD : r;
}

static inline uint32_t mont_mul_lazy(uint32_t a, uint32_t b) {
    return mont_reduce_lazy((uint64_t)a * b);
}

static inline mint mont_mul(mint a, mint b) {
    return mont_reduce((uint64_t)a * b);
}

static inline mint mont_add(mint a, mint b) {
    uint32_t s = a + b;
    return s >= MOD ? s - MOD : s;
}

static inline mint mont_sub(mint a, mint b) {
    return a >= b ? a - b : a + MOD - b;
}

static inline mint mont_neg(mint a) {
    return a == 0 ? 0 : MOD - a;
}

static inline mint mont_from(uint32_t x) {
    return mont_reduce((uint64_t)x * MONT_R2);
}

static inline uint32_t mont_to(mint a) {
    return mont_reduce((uint64_t)a);
}

static inline mint mont_pow(mint a, uint64_t e) {
    mint r = MONT_ONE, x = a;
    while (e) {
        if (e & 1) {
            r = mont_mul(r, x);
        }
        x = mont_mul(x, x);
        e >>= 1;
    }
    return r;
}

static inline mint mont_inv(mint a) {
    return mont_pow(a, MOD - 2);
}

#define MONT_CONST(x) ((mint)(((uint64_t)(x) << 32) % MOD))

#if (defined(__x86_64__) || defined(__i386__)) && defined(__GNUC__)
#define NTT_HAVE_AVX2 1
#include <immintrin.h>
#endif

#define NTT_MAX_LOG 18
#define NTT_MAX_LEN (1u << NTT_MAX_LOG)

static mint ntt_rt[NTT_MAX_LEN];
static mint ntt_irt[NTT_MAX_LEN];
static mint ntt_inv_pow2[MOD_MAX_LOG + 1];
static int ntt_table_log = 0;
static int ntt_inv_ready = 0;
static int ntt_use_avx2 __attribute__((unused)) = 0;

static inline int ceil_log2_u32(uint32_t n) { return n <= 1 ? 0 : 32 - __builtin_clz(n - 1); }


#define BLK_LOG 12
#define BLK (1u << BLK_LOG)

static void fwd_scalar_(mint *RESTRICT a, int lg, const mint *RESTRICT tab, int mode) {
    const uint32_t n = 1u << lg;
    uint32_t h = n >> 1, blocks = 1;
    if (mode == 1) {
        h >>= 1;
        blocks <<= 1;
    }
    for (; h >= 1; h >>= 1, blocks <<= 1) {
        for (uint32_t b = 0; b < blocks; ++b) {
            const uint32_t c = (mode == 2 && blocks == 1) ? MONT_ONE : tab[blocks + b];
            uint32_t *RESTRICT p = a + (size_t)b * 2 * h;
            uint32_t *RESTRICT q = p + h;
            for (uint32_t j = 0; j < h; ++j) {
                uint32_t x = p[j];
                if (x >= MONT_TWO_MOD) {
                    x -= MONT_TWO_MOD;
                }
                uint32_t y = mont_mul_lazy(q[j], c);
                p[j] = x + y;
                q[j] = x - y + MONT_TWO_MOD;
            }
        }
    }
    for (uint32_t i = 0; i < n; ++i) {
        uint32_t r = a[i];
        a[i] = r >= MONT_TWO_MOD ? r - MONT_TWO_MOD : r;
    }
}

static void inv_pre_scalar_(const mint *src, mint *RESTRICT dst, int lg) {
    const uint32_t n = 1u << lg;
    if (src != dst) {
        memcpy(dst, src, (size_t)n * sizeof *dst);
    }
    uint32_t blocks = n >> 1;
    for (uint32_t h = 1; h < (n >> 1); h <<= 1, blocks >>= 1) {
        for (uint32_t b = 0; b < blocks; ++b) {
            const uint32_t c = ntt_irt[blocks + b];
            uint32_t *RESTRICT p = dst + (size_t)b * 2 * h;
            uint32_t *RESTRICT q = p + h;
            for (uint32_t j = 0; j < h; ++j) {
                uint32_t x = p[j], y = q[j];
                uint32_t u = x + y;
                if (u >= MONT_TWO_MOD) {
                    u -= MONT_TWO_MOD;
                }
                p[j] = u;
                q[j] = mont_mul_lazy(x - y + MONT_TWO_MOD, c);
            }
        }
    }
}

static void inv_last_scalar_(mint *RESTRICT a, int lg) {
    const uint32_t n = 1u << lg, h = n >> 1;
    const uint32_t inv_n = ntt_inv_pow2[lg];
    for (uint32_t j = 0; j < h; ++j) {
        uint32_t x = a[j], y = a[j + h];
        uint32_t u = x + y;
        if (u >= MONT_TWO_MOD) {
            u -= MONT_TWO_MOD;
        }
        uint32_t v = x - y + MONT_TWO_MOD;
        u = mont_mul_lazy(u, inv_n);
        v = mont_mul_lazy(v, inv_n);
        a[j] = u >= MOD ? u - MOD : u;
        a[j + h] = v >= MOD ? v - MOD : v;
    }
}

static void middle_scalar_(mint *RESTRICT a, uint32_t H, mint s, mint sc, uint32_t i0) {
    const uint32_t h = H >> 1;
    for (uint32_t j = 0; j < h; ++j) {
        uint32_t x = a[j], y = a[j + h];
        uint32_t p1 = mont_mul_lazy(x + y, s);
        if (j < i0) {
            uint32_t p2 = mont_mul_lazy(x - y + MONT_TWO_MOD, sc);
            a[j] = p1 + p2;
            a[j + h] = p1 - p2 + MONT_TWO_MOD;
        }
        else {
            a[j] = p1;
            a[j + h] = p1;
        }
    }
}

#ifdef NTT_HAVE_AVX2
#define NTT_AVX2_INLINE static inline __attribute__((target("avx2"), always_inline))
#define NTT_AVX2_FUNC static __attribute__((target("avx2")))
#define LD(p) _mm256_loadu_si256((const __m256i *)(p))
#define ST(p, v) _mm256_storeu_si256((__m256i *)(p), (v))
#define BC(x) _mm256_set1_epi32((int)(x))

NTT_AVX2_INLINE __m256i v_mulbc(__m256i a, __m256i c) {
    const __m256i vp = _mm256_set1_epi32((int)MOD);
    const __m256i vninv = _mm256_set1_epi32((int)MONT_NINV);
    __m256i a_odd = _mm256_srli_epi64(a, 32);
    __m256i t_e = _mm256_mul_epu32(a, c);
    __m256i t_o = _mm256_mul_epu32(a_odd, c);
    __m256i m_e = _mm256_mul_epu32(t_e, vninv);
    __m256i m_o = _mm256_mul_epu32(t_o, vninv);
    __m256i r_e = _mm256_add_epi64(t_e, _mm256_mul_epu32(m_e, vp));
    __m256i r_o = _mm256_add_epi64(t_o, _mm256_mul_epu32(m_o, vp));
    r_e = _mm256_srli_epi64(r_e, 32);
    return _mm256_blend_epi32(r_e, r_o, 0xAA);
}

NTT_AVX2_INLINE __m256i v_mul(__m256i a, __m256i b) {
    const __m256i vp = _mm256_set1_epi32((int)MOD);
    const __m256i vninv = _mm256_set1_epi32((int)MONT_NINV);
    __m256i a_odd = _mm256_srli_epi64(a, 32);
    __m256i b_odd = _mm256_srli_epi64(b, 32);
    __m256i t_e = _mm256_mul_epu32(a, b);
    __m256i t_o = _mm256_mul_epu32(a_odd, b_odd);
    __m256i m_e = _mm256_mul_epu32(t_e, vninv);
    __m256i m_o = _mm256_mul_epu32(t_o, vninv);
    __m256i r_e = _mm256_add_epi64(t_e, _mm256_mul_epu32(m_e, vp));
    __m256i r_o = _mm256_add_epi64(t_o, _mm256_mul_epu32(m_o, vp));
    r_e = _mm256_srli_epi64(r_e, 32);
    return _mm256_blend_epi32(r_e, r_o, 0xAA);
}

NTT_AVX2_INLINE __m256i v_csub(__m256i x, __m256i m) {
    return _mm256_min_epu32(x, _mm256_sub_epi32(x, m));
}

NTT_AVX2_INLINE void v_fwd_bf(__m256i *x, __m256i *y, __m256i c, __m256i v2p) {
    __m256i xr = v_csub(*x, v2p);
    __m256i t = v_mul(*y, c);
    *x = _mm256_add_epi32(xr, t);
    *y = _mm256_add_epi32(_mm256_sub_epi32(xr, t), v2p);
}

NTT_AVX2_INLINE void v_inv_bf(__m256i *x, __m256i *y, __m256i c, __m256i v2p) {
    __m256i u = v_csub(_mm256_add_epi32(*x, *y), v2p);
    __m256i v = v_mul(_mm256_add_epi32(_mm256_sub_epi32(*x, *y), v2p), c);
    *x = u;
    *y = v;
}

#define SHUF_PS(a, b, imm) _mm256_castps_si256(_mm256_shuffle_ps(_mm256_castsi256_ps(a), _mm256_castsi256_ps(b), (imm)))

NTT_AVX2_INLINE void fwd_r2(mint *RESTRICT a, uint32_t h, const mint *RESTRICT tw, uint32_t nb) {
    const __m256i v2p = BC(MONT_TWO_MOD);
    for (uint32_t b = 0; b < nb; ++b) {
        const __m256i c = BC(tw[b]);
        mint *RESTRICT p = a + (size_t)b * 2 * h;
        mint *RESTRICT q = p + h;
        for (uint32_t j = 0; j < h; j += 8) {
            __m256i x = v_csub(LD(p + j), v2p);
            __m256i y = v_mulbc(LD(q + j), c);
            ST(p + j, _mm256_add_epi32(x, y));
            ST(q + j, _mm256_add_epi32(_mm256_sub_epi32(x, y), v2p));
        }
    }
}

NTT_AVX2_INLINE void fwd_r2_one(mint *RESTRICT a, uint32_t h) {
    const __m256i v2p = BC(MONT_TWO_MOD);
    mint *RESTRICT q = a + h;
    for (uint32_t j = 0; j < h; j += 8) {
        __m256i x = LD(a + j), y = LD(q + j);
        ST(a + j, _mm256_add_epi32(x, y));
        ST(q + j, _mm256_add_epi32(_mm256_sub_epi32(x, y), v2p));
    }
}

NTT_AVX2_INLINE void fwd_r4(mint *RESTRICT a, uint32_t q, const mint *RESTRICT tw1, const mint *RESTRICT tw2, uint32_t nb) {
    const __m256i v2p = BC(MONT_TWO_MOD);
    for (uint32_t b = 0; b < nb; ++b) {
        const __m256i c = BC(tw1[b]), c1 = BC(tw2[2 * b]), c2 = BC(tw2[2 * b + 1]);
        mint *RESTRICT p0 = a + (size_t)b * 4 * q;
        mint *RESTRICT p1 = p0 + q;
        mint *RESTRICT p2 = p1 + q;
        mint *RESTRICT p3 = p2 + q;
        for (uint32_t j = 0; j < q; j += 8) {
            __m256i a0 = v_csub(LD(p0 + j), v2p);
            __m256i a1 = v_csub(LD(p1 + j), v2p);
            __m256i t2 = v_mulbc(LD(p2 + j), c);
            __m256i t3 = v_mulbc(LD(p3 + j), c);
            __m256i x0 = v_csub(_mm256_add_epi32(a0, t2), v2p);
            __m256i x2 = v_csub(_mm256_add_epi32(_mm256_sub_epi32(a0, t2), v2p), v2p);
            __m256i x1 = _mm256_add_epi32(a1, t3);
            __m256i x3 = _mm256_add_epi32(_mm256_sub_epi32(a1, t3), v2p);
            __m256i u1 = v_mulbc(x1, c1);
            __m256i u3 = v_mulbc(x3, c2);
            ST(p0 + j, _mm256_add_epi32(x0, u1));
            ST(p1 + j, _mm256_add_epi32(_mm256_sub_epi32(x0, u1), v2p));
            ST(p2 + j, _mm256_add_epi32(x2, u3));
            ST(p3 + j, _mm256_add_epi32(_mm256_sub_epi32(x2, u3), v2p));
        }
    }
}

NTT_AVX2_INLINE void fwd_tail(mint *RESTRICT a, uint32_t cnt, const mint *r4, const mint *r2, const mint *r1) {
    const __m256i v2p = BC(MONT_TWO_MOD);
    const __m256i idx4 = _mm256_setr_epi32(0, 0, 0, 0, 1, 1, 1, 1);
    const __m256i idx2 = _mm256_setr_epi32(0, 0, 1, 1, 2, 2, 3, 3);
    const __m256i idx1 = _mm256_setr_epi32(0, 2, 1, 3, 4, 6, 5, 7);
    for (uint32_t B = 0; B < (cnt >> 3); B += 2) {
        __m256i v0 = LD(a + 8 * (size_t)B);
        __m256i v1 = LD(a + 8 * (size_t)B + 8);

        __m256i x = _mm256_permute2x128_si256(v0, v1, 0x20), y = _mm256_permute2x128_si256(v0, v1, 0x31);
        __m256i c = _mm256_permutevar8x32_epi32(_mm256_castsi128_si256(_mm_loadl_epi64((const __m128i *)(r4 + B))), idx4);
        v_fwd_bf(&x, &y, c, v2p);

        __m256i x2 = _mm256_unpacklo_epi64(x, y), y2 = _mm256_unpackhi_epi64(x, y);
        c = _mm256_permutevar8x32_epi32(_mm256_castsi128_si256(_mm_loadu_si128((const __m128i *)(r2 + 2 * (size_t)B))), idx2);
        v_fwd_bf(&x2, &y2, c, v2p);

        __m256i x3 = SHUF_PS(x2, y2, 0x88), y3 = SHUF_PS(x2, y2, 0xDD);
        c = _mm256_permutevar8x32_epi32(LD(r1 + 4 * (size_t)B), idx1);
        v_fwd_bf(&x3, &y3, c, v2p);

        x3 = v_csub(x3, v2p);
        y3 = v_csub(y3, v2p);

        __m256i lo = _mm256_unpacklo_epi32(x3, y3);
        __m256i hi = _mm256_unpackhi_epi32(x3, y3);
        __m256i l1 = _mm256_unpacklo_epi64(lo, hi);
        __m256i l2 = _mm256_unpackhi_epi64(lo, hi);
        ST(a + 8 * (size_t)B, _mm256_permute2x128_si256(l1, l2, 0x20));
        ST(a + 8 * (size_t)B + 8, _mm256_permute2x128_si256(l1, l2, 0x31));
    }
}

NTT_AVX2_FUNC void fwd_avx2_(mint *RESTRICT a, int lg, const mint *RESTRICT tab, int mode) {
    const uint32_t n = 1u << lg;
    uint32_t h = n >> 1, G = 1;
    if (mode == 2) {
        fwd_r2_one(a, h);
        h >>= 1;
        G <<= 1;
    }
    else if (mode == 1) {
        h >>= 1;
        G <<= 1;
    }
    while ((h << 1) > BLK && h >= 16) {
        fwd_r4(a, h >> 1, tab + G, tab + 2 * G, G);
        h >>= 2;
        G <<= 2;
    }
    const uint32_t sz = h << 1;
    for (uint32_t bb = 0; bb < G; ++bb) {
        mint *RESTRICT s = a + (size_t)bb * sz;
        uint32_t hh = h, gb = G, b0 = bb, cnt = 1;
        while (hh >= 8) {
            fwd_r2(s, hh, tab + gb + b0, cnt);
            hh >>= 1;
            gb <<= 1;
            b0 <<= 1;
            cnt <<= 1;
        }
        const uint32_t g0 = (uint32_t)(((size_t)bb * sz) >> 3);
        fwd_tail(s, sz, tab + (n >> 3) + g0, tab + (n >> 2) + 2 * g0, tab + (n >> 1) + 4 * g0);
    }
}

NTT_AVX2_INLINE void inv_head(const mint *src, mint *dst, uint32_t cnt, const mint *r4, const mint *r2, const mint *r1) {
    const __m256i v2p = BC(MONT_TWO_MOD);
    const __m256i idx4 = _mm256_setr_epi32(0, 0, 0, 0, 1, 1, 1, 1);
    const __m256i idx2 = _mm256_setr_epi32(0, 0, 1, 1, 2, 2, 3, 3);
    const __m256i idx1 = _mm256_setr_epi32(0, 2, 1, 3, 4, 6, 5, 7);
    for (uint32_t B = 0; B < (cnt >> 3); B += 2) {
        __m256i v0 = LD(src + 8 * (size_t)B);
        __m256i v1 = LD(src + 8 * (size_t)B + 8);

        __m256i l1 = _mm256_permute2x128_si256(v0, v1, 0x20), l2 = _mm256_permute2x128_si256(v0, v1, 0x31);
        __m256i lo = _mm256_unpacklo_epi64(l1, l2), hi = _mm256_unpackhi_epi64(l1, l2);
        __m256i x3 = SHUF_PS(lo, hi, 0x88), y3 = SHUF_PS(lo, hi, 0xDD);
        __m256i c = _mm256_permutevar8x32_epi32(LD(r1 + 4 * (size_t)B), idx1);
        v_inv_bf(&x3, &y3, c, v2p);

        __m256i x2 = _mm256_unpacklo_epi32(x3, y3), y2 = _mm256_unpackhi_epi32(x3, y3);
        c = _mm256_permutevar8x32_epi32(_mm256_castsi128_si256(_mm_loadu_si128((const __m128i *)(r2 + 2 * (size_t)B))), idx2);
        v_inv_bf(&x2, &y2, c, v2p);

        __m256i x = _mm256_unpacklo_epi64(x2, y2), y = _mm256_unpackhi_epi64(x2, y2);
        c = _mm256_permutevar8x32_epi32(_mm256_castsi128_si256(_mm_loadl_epi64((const __m128i *)(r4 + B))), idx4);
        v_inv_bf(&x, &y, c, v2p);
        ST(dst + 8 * (size_t)B, _mm256_permute2x128_si256(x, y, 0x20));
        ST(dst + 8 * (size_t)B + 8, _mm256_permute2x128_si256(x, y, 0x31));
    }
}

NTT_AVX2_INLINE void inv_r2(mint *RESTRICT a, uint32_t h, const mint *RESTRICT tw, uint32_t nb) {
    const __m256i v2p = BC(MONT_TWO_MOD);
    for (uint32_t b = 0; b < nb; ++b) {
        const __m256i c = BC(tw[b]);
        mint *RESTRICT p = a + (size_t)b * 2 * h;
        mint *RESTRICT q = p + h;
        for (uint32_t j = 0; j < h; j += 8) {
            __m256i x = LD(p + j), y = LD(q + j);
            ST(p + j, v_csub(_mm256_add_epi32(x, y), v2p));
            ST(q + j, v_mulbc(_mm256_add_epi32(_mm256_sub_epi32(x, y), v2p), c));
        }
    }
}

NTT_AVX2_INLINE void inv_r4(mint *RESTRICT a, uint32_t h, const mint *RESTRICT tw1, const mint *RESTRICT tw2, uint32_t nb) {
    const __m256i v2p = BC(MONT_TWO_MOD);
    for (uint32_t b = 0; b < nb; ++b) {
        const __m256i ca = BC(tw1[2 * b]), cb = BC(tw1[2 * b + 1]), cc = BC(tw2[b]);
        mint *RESTRICT p0 = a + (size_t)b * 4 * h;
        mint *RESTRICT p1 = p0 + h;
        mint *RESTRICT p2 = p1 + h;
        mint *RESTRICT p3 = p2 + h;
        for (uint32_t j = 0; j < h; j += 8) {
            __m256i a0 = LD(p0 + j), a1 = LD(p1 + j), a2 = LD(p2 + j), a3 = LD(p3 + j);
            __m256i u0 = v_csub(_mm256_add_epi32(a0, a1), v2p);
            __m256i v0 = v_mulbc(_mm256_add_epi32(_mm256_sub_epi32(a0, a1), v2p), ca);
            __m256i u1 = v_csub(_mm256_add_epi32(a2, a3), v2p);
            __m256i v1 = v_mulbc(_mm256_add_epi32(_mm256_sub_epi32(a2, a3), v2p), cb);
            ST(p0 + j, v_csub(_mm256_add_epi32(u0, u1), v2p));
            ST(p1 + j, v_csub(_mm256_add_epi32(v0, v1), v2p));
            ST(p2 + j, v_mulbc(_mm256_add_epi32(_mm256_sub_epi32(u0, u1), v2p), cc));
            ST(p3 + j, v_mulbc(_mm256_add_epi32(_mm256_sub_epi32(v0, v1), v2p), cc));
        }
    }
}

NTT_AVX2_FUNC void inv_pre_avx2_(const mint *src, mint *dst, int lg) {
    const uint32_t n = 1u << lg;
    const uint32_t sz = n < BLK ? n : BLK;
    const uint32_t hlim = n >> 2;
    for (uint32_t off = 0; off < n; off += sz) {
        mint *RESTRICT d = dst + off;
        const uint32_t g0 = off >> 3;
        inv_head(src + off, d, sz, ntt_irt + (n >> 3) + g0, ntt_irt + (n >> 2) + 2 * g0, ntt_irt + (n >> 1) + 4 * g0);
        const uint32_t bb = off / sz;
        for (uint32_t h = 8; h <= (sz >> 1) && h <= hlim; h <<= 1) {
            const uint32_t blocks = n / (2 * h), nb = sz / (2 * h);
            inv_r2(d, h, ntt_irt + blocks + bb * nb, nb);
        }
    }
    uint32_t h = sz;
    while (h <= hlim) {
        if ((h << 1) <= hlim) {
            const uint32_t blocks4 = n / (4 * h);
            inv_r4(dst, h, ntt_irt + 2 * blocks4, ntt_irt + blocks4, blocks4);
            h <<= 2;
        }
        else {
            const uint32_t blocks = n / (2 * h);
            inv_r2(dst, h, ntt_irt + blocks, blocks);
            h <<= 1;
        }
    }
}

NTT_AVX2_FUNC void inv_last_avx2_(mint *RESTRICT a, int lg) {
    const uint32_t n = 1u << lg, h = n >> 1;
    const __m256i v2p = BC(MONT_TWO_MOD), vp = BC(MOD), vinv = BC(ntt_inv_pow2[lg]);
    mint *RESTRICT q = a + h;
    for (uint32_t j = 0; j < h; j += 8) {
        __m256i x = LD(a + j), y = LD(q + j);
        __m256i u = v_csub(_mm256_add_epi32(x, y), v2p);
        __m256i d = _mm256_add_epi32(_mm256_sub_epi32(x, y), v2p);
        ST(a + j, v_csub(v_mulbc(u, vinv), vp));
        ST(q + j, v_csub(v_mulbc(d, vinv), vp));
    }
}

NTT_AVX2_FUNC void middle_avx2_(mint *RESTRICT a, uint32_t H, mint s, mint sc, uint32_t i0) {
    const uint32_t h = H >> 1;
    const __m256i v2p = BC(MONT_TWO_MOD), vs = BC(s), vsc = BC(sc);
    mint *RESTRICT q = a + h;
    uint32_t j = 0;
    for (; j < i0; j += 8) {
        __m256i x = LD(a + j), y = LD(q + j);
        __m256i p1 = v_mulbc(_mm256_add_epi32(x, y), vs);
        __m256i p2 = v_mulbc(_mm256_add_epi32(_mm256_sub_epi32(x, y), v2p), vsc);
        ST(a + j, _mm256_add_epi32(p1, p2));
        ST(q + j, _mm256_add_epi32(_mm256_sub_epi32(p1, p2), v2p));
    }
    for (; j < h; j += 8) {
        __m256i p1 = v_mulbc(_mm256_add_epi32(LD(a + j), LD(q + j)), vs);
        ST(a + j, p1);
        ST(q + j, p1);
    }
}
#endif

static inline void ntt_fwd(mint *a, int lg, const mint *tab, int mode) {
#ifdef NTT_HAVE_AVX2
    if (ntt_use_avx2 && lg >= 5) {
        fwd_avx2_(a, lg, tab, mode);
        return;
    }
#endif
    fwd_scalar_(a, lg, tab, mode);
}

static inline void ntt_inv_pre(const mint *src, mint *dst, int lg) {
#ifdef NTT_HAVE_AVX2
    if (ntt_use_avx2 && lg >= 5) {
        inv_pre_avx2_(src, dst, lg);
        return;
    }
#endif
    inv_pre_scalar_(src, dst, lg);
}

static inline void ntt_inv_last(mint *a, int lg) {
#ifdef NTT_HAVE_AVX2
    if (ntt_use_avx2 && lg >= 5) {
        inv_last_avx2_(a, lg);
        return;
    }
#endif
    inv_last_scalar_(a, lg);
}

static inline void ntt_middle(mint *a, uint32_t H, mint s, mint sc, uint32_t i0) {
#ifdef NTT_HAVE_AVX2
    if (ntt_use_avx2 && H >= 16) {
        i0 = (i0 + 7u) & ~7u;
        if (i0 > (H >> 1)) {
            i0 = H >> 1;
        }
        middle_avx2_(a, H, s, sc, i0);
        return;
    }
#endif
    middle_scalar_(a, H, s, sc, i0);
}

static inline void ntt_inverse_full(const mint *src, mint *dst, int lg) {
    if (lg == 0) {
        if (src != dst) {
            dst[0] = src[0];
        }
        return;
    }
    ntt_inv_pre(src, dst, lg);
    ntt_inv_last(dst, lg);
}

#ifdef NTT_HAVE_AVX2
NTT_AVX2_FUNC void scale_table_avx2_(mint *RESTRICT dst, const mint *RESTRICT src, uint32_t n, mint f) {
    const __m256i vf = BC(f), vp = BC(MOD);
    for (uint32_t i = 0; i < n; i += 8) {
        ST(dst + i, v_csub(v_mulbc(LD(src + i), vf), vp));
    }
}
#endif

static void scale_table(mint *dst, const mint *src, uint32_t n, mint f) {
    uint32_t i = 0;

#ifdef NTT_HAVE_AVX2
    if (ntt_use_avx2) {
        i = n & ~7u;
        scale_table_avx2_(dst, src, i, f);
    }
#endif

    for (; i < n; ++i) {
        dst[i] = mont_mul(src[i], f);
    }
}

static void build_shifted_table(mint *tab, int lgH) {
    const uint32_t H = 1u << lgH;
    const mint zeta = mont_pow(MONT_CONST(MOD_PRIMITIVE_ROOT), (uint64_t)(MOD - 1) >> (lgH + 1));
    for (int l = 0; l < lgH; ++l) {
        const uint32_t blocks = 1u << l;
        scale_table(tab + blocks, ntt_rt + blocks, blocks, mont_pow(zeta, H >> (l + 1)));
    }
}

#ifdef NTT_HAVE_AVX2
NTT_AVX2_FUNC void init_level_avx2_(mint *RESTRICT t, uint32_t half, mint w) {
    const __m256i vw = BC(w), vp = BC(MOD);
    for (uint32_t b = 0; b < half; b += 8) {
        __m256i x = LD(t + half + b);
        ST(t + 2 * half + b, x);
        ST(t + 3 * half + b, v_csub(v_mulbc(x, vw), vp));
    }
}
#endif

static void init_level(mint *t, uint32_t half, mint w) {

#ifdef NTT_HAVE_AVX2
    if (ntt_use_avx2 && half >= 8) {
        init_level_avx2_(t, half, w);
        return;
    }
#endif

    for (uint32_t b = 0; b < half; ++b) {
        t[2 * half + b] = t[half + b];
        t[3 * half + b] = mont_mul(t[half + b], w);
    }
}

static void ntt_init(int lg) {
    if (!ntt_inv_ready) {
        mint inv2 = mont_from((MOD + 1) / 2);
        ntt_inv_pow2[0] = MONT_ONE;
        for (int k = 1; k <= MOD_MAX_LOG; ++k) {
            ntt_inv_pow2[k] = mont_mul(ntt_inv_pow2[k - 1], inv2);
        }
        ntt_inv_ready = 1;

#ifdef NTT_HAVE_AVX2
        __builtin_cpu_init();
        ntt_use_avx2 = __builtin_cpu_supports("avx2") ? 1 : 0;
#endif

    }
    if (lg <= ntt_table_log) {
        return;
    }
    
    for (int s = ntt_table_log; s < lg; ++s) {
        if (s == 0) {
            ntt_rt[1] = MONT_ONE;
            ntt_irt[1] = MONT_ONE;
            continue;
        }
        const mint w = mont_pow(MONT_CONST(MOD_PRIMITIVE_ROOT), (uint64_t)(MOD - 1) >> (s + 1));
        init_level(ntt_rt, 1u << (s - 1), w);
        init_level(ntt_irt, 1u << (s - 1), mont_inv(w));
    }
    ntt_table_log = lg;
}

static void bm_pointwise_scalar_(mint *RESTRICT A, mint *RESTRICT B, const mint *RESTRICT tw, uint32_t H, int odd) {
    for (uint32_t t = 0; t < H; ++t) {
        const mint a0 = A[2 * t], a1 = A[2 * t + 1], b0 = B[2 * t], b1 = B[2 * t + 1];
        const uint32_t w0 = mont_mul_lazy(a0, b1);
        const uint32_t w1 = mont_mul_lazy(a1, b0);
        if (odd) {
            A[t] = mont_mul_lazy(w0 - w1 + MONT_TWO_MOD, tw[t]);
        }
        else {
            uint32_t s = w0 + w1;
            A[t] = s >= MONT_TWO_MOD ? s - MONT_TWO_MOD : s;
        }
        B[t] = mont_mul_lazy(b0, b1);
    }
}

#ifdef NTT_HAVE_AVX2

NTT_AVX2_INLINE __m256i v_redc64(__m256i t) {
    const __m256i vp = _mm256_set1_epi32((int)MOD);
    const __m256i vninv = _mm256_set1_epi32((int)MONT_NINV);
    return _mm256_add_epi64(t, _mm256_mul_epu32(_mm256_mul_epu32(t, vninv), vp));
}

NTT_AVX2_FUNC void bm_pointwise2_avx2_(mint *RESTRICT A, mint *RESTRICT B, const mint *RESTRICT tw, uint32_t H, int odd) {
    const __m256i v2p = _mm256_set1_epi32((int)MONT_TWO_MOD);
    const __m256i vK = _mm256_set1_epi64x((long long)(4ull * MOD * MOD));
    for (uint32_t t = 0; t < H; t += 8) {
        __m256i al = _mm256_loadu_si256((const __m256i *)(A + 2 * t));
        __m256i ah = _mm256_loadu_si256((const __m256i *)(A + 2 * t + 8));
        __m256i bl = _mm256_loadu_si256((const __m256i *)(B + 2 * t));
        __m256i bh = _mm256_loadu_si256((const __m256i *)(B + 2 * t + 8));
        __m256i als = _mm256_srli_epi64(al, 32), ahs = _mm256_srli_epi64(ah, 32);
        __m256i bls = _mm256_srli_epi64(bl, 32), bhs = _mm256_srli_epi64(bh, 32);
        __m256i p1l = _mm256_mul_epu32(al, bls), p2l = _mm256_mul_epu32(als, bl);
        __m256i p1h = _mm256_mul_epu32(ah, bhs), p2h = _mm256_mul_epu32(ahs, bh);
        __m256i ta_l, ta_h;
        if (odd) {
            ta_l = _mm256_add_epi64(p1l, _mm256_sub_epi64(vK, p2l));
            ta_h = _mm256_add_epi64(p1h, _mm256_sub_epi64(vK, p2h));
        }
        else {
            ta_l = _mm256_add_epi64(p1l, p2l);
            ta_h = _mm256_add_epi64(p1h, p2h);
        }
        __m256i pa = _mm256_permute4x64_epi64(SHUF_PS(v_redc64(ta_l), v_redc64(ta_h), 0xDD), 0xD8);
        __m256i pb = _mm256_permute4x64_epi64(
            SHUF_PS(v_redc64(_mm256_mul_epu32(bl, bls)), v_redc64(_mm256_mul_epu32(bh, bhs)), 0xDD), 0xD8);
        if (odd) {
            pa = v_mul(pa, _mm256_loadu_si256((const __m256i *)(tw + t)));
        }
        else {
            pa = v_csub(pa, v2p);
        }
        _mm256_storeu_si256((__m256i *)(A + t), pa);
        _mm256_storeu_si256((__m256i *)(B + t), pb);
    }
}

#endif

static inline void bm_pointwise(mint *A, mint *B, const mint *tw, uint32_t H, int odd) {
#ifdef NTT_HAVE_AVX2
    if (ntt_use_avx2 && (H & 7u) == 0) {
        bm_pointwise2_avx2_(A, B, tw, H, odd);
        return;
    }
#endif
    bm_pointwise_scalar_(A, B, tw, H, odd);
}


#ifdef NTT_HAVE_AVX2
NTT_AVX2_FUNC void vec_mul_lazy_avx2_(mint *RESTRICT a, const mint *RESTRICT b, uint32_t n) {
    for (uint32_t i = 0; i < n; i += 8) {
        ST(a + i, v_mul(LD(a + i), LD(b + i)));
    }
}

NTT_AVX2_FUNC uint64_t vec_sum_avx2_(const mint *a, uint32_t n) {
    __m256i lo = _mm256_setzero_si256(), hi = _mm256_setzero_si256();
    const __m256i zero = _mm256_setzero_si256();
    for (uint32_t i = 0; i < n; i += 8) {
        __m256i x = LD(a + i);
        lo = _mm256_add_epi64(lo, _mm256_unpacklo_epi32(x, zero));
        hi = _mm256_add_epi64(hi, _mm256_unpackhi_epi32(x, zero));
    }
    lo = _mm256_add_epi64(lo, hi);
    uint64_t t[4];
    _mm256_storeu_si256((__m256i *)t, lo);
    return t[0] + t[1] + t[2] + t[3];
}

NTT_AVX2_FUNC void vec_to_mont_avx2_(mint *a, uint32_t n, int neg) {
    const __m256i vr2 = BC(MONT_R2), vp = BC(MOD);
    for (uint32_t i = 0; i < n; i += 8) {
        __m256i x = v_csub(v_mulbc(LD(a + i), vr2), vp);
        if (neg) {
            x = v_csub(_mm256_sub_epi32(vp, x), vp);
        }
        ST(a + i, x);
    }
}

NTT_AVX2_FUNC void vec_combine_avx2_(mint *RESTRICT a, const mint *RESTRICT hi, const mint *RESTRICT tw, uint32_t n, mint inv2) {
    const __m256i v2p = BC(MONT_TWO_MOD), vi = BC(inv2);
    for (uint32_t i = 0; i < n; i += 8) {
        __m256i s = _mm256_add_epi32(v_mulbc(LD(a + i), vi), v_mul(LD(hi + i), LD(tw + i)));
        ST(a + i, v_csub(s, v2p));
    }
}
#endif

static void vec_mul_lazy(mint *a, const mint *b, uint32_t n) {
    uint32_t i = 0;

#ifdef NTT_HAVE_AVX2
    if (ntt_use_avx2) {
        i = n & ~7u;
        vec_mul_lazy_avx2_(a, b, i);
    }
#endif

    for (; i < n; ++i) {
        a[i] = mont_mul_lazy(a[i], b[i]);
    }
}

static uint64_t vec_sum(const mint *a, uint32_t n) {
    uint64_t s = 0;
    uint32_t i = 0;

#ifdef NTT_HAVE_AVX2
    if (ntt_use_avx2) {
        i = n & ~7u;
        s = vec_sum_avx2_(a, i);
    }
#endif

    for (; i < n; ++i) {
        s += a[i];
    }

    return s;
}

static void vec_to_mont(mint *a, uint32_t n, int neg) {
    uint32_t i = 0;

#ifdef NTT_HAVE_AVX2
    if (ntt_use_avx2) {
        i = n & ~7u;
        vec_to_mont_avx2_(a, i, neg);
    }
#endif

    for (; i < n; ++i) {
        mint x = mont_from(a[i]);
        a[i] = neg ? mont_neg(x) : x;
    }
}

static void vec_combine(mint *a, const mint *hi, const mint *tw, uint32_t n, mint inv2) {
    uint32_t i = 0;

#ifdef NTT_HAVE_AVX2
    if (ntt_use_avx2) {
        i = n & ~7u;
        vec_combine_avx2_(a, hi, tw, i, inv2);
    }
#endif

    for (; i < n; ++i) {
        uint32_t s = mont_mul_lazy(a[i], inv2) + mont_mul_lazy(hi[i], tw[i]);
        a[i] = s >= MONT_TWO_MOD ? s - MONT_TWO_MOD : s;
    }
}

#define CONV_ACC_LIMIT (8ull * MOD * MOD)
#define CONV_ACC_HALF (4ull * MOD * MOD)

static void conv_naive(const mint *a, int na, const mint *b, int nb, mint *out) {
    const int nout = na + nb - 1;
    for (int k = 0; k < nout; ++k) {
        int lo = k - (nb - 1);
        if (lo < 0) {
            lo = 0;
        }
        int hi = k < na - 1 ? k : na - 1;
        uint64_t acc = 0;
        for (int i = lo; i <= hi; ++i) {
            acc += (uint64_t)a[i] * b[k - i];
            if (acc >= CONV_ACC_LIMIT) {
                acc -= CONV_ACC_LIMIT;
            }
        }
        if (acc >= CONV_ACC_HALF) {
            acc -= CONV_ACC_HALF;
        }
        out[k] = mont_reduce(acc);
    }
}

#define SMALL_D 32
#define BASE_K 256

static mint naive_bm(mint *P, mint *Q, int d, uint64_t k) {
    mint qm[SMALL_D + 1] = {0}, U[2 * SMALL_D + 2], V[2 * SMALL_D + 2];
    while (k > 0) {
        for (int i = 0; i <= d; ++i) {
            qm[i] = (i & 1) ? mont_neg(Q[i]) : Q[i];
        }
        conv_naive(P, d + 1, qm, d + 1, U);
        conv_naive(Q, d + 1, qm, d + 1, V);
        const int par = (int)(k & 1);
        for (int i = 0; i <= d; ++i) {
            P[i] = (2 * i + par <= 2 * d) ? U[2 * i + par] : 0;
            Q[i] = V[2 * i];
        }
        k >>= 1;
    }
    return mont_mul(P[0], mont_inv(Q[0]));
}

static mint base_series(const mint *P, const mint *Q, int d, int K) {
    mint g[BASE_K + 1];
    for (int n = 0; n <= K; ++n) {
        const int lim = n < d ? n : d;
        uint64_t acc = 0;
        for (int i = 1; i <= lim; ++i) {
            acc += (uint64_t)Q[i] * g[n - i];
            if (acc >= CONV_ACC_LIMIT) {
                acc -= CONV_ACC_LIMIT;
            }
        }
        if (acc >= CONV_ACC_HALF) {
            acc -= CONV_ACC_HALF;
        }
        g[n] = mont_sub(n <= d ? P[n] : 0, mont_reduce(acc));
    }
    return g[K];
}


static void pow_table(mint *tab, uint32_t n, mint base, mint first) {
    tab[0] = first;
    for (uint32_t len = 1; len < n; len <<= 1) {
        scale_table(tab + len, tab, len, mont_pow(base, len));
    }
}

static void build_tw(mint *tw, int lgH) {
    const uint32_t H = 1u << lgH, hh = H >> 1;
    const mint iw = mont_inv(mont_pow(MONT_CONST(MOD_PRIMITIVE_ROOT), (uint64_t)(MOD - 1) >> (lgH + 1)));
    memcpy(tw, ntt_irt + hh, (size_t)hh * sizeof *tw);
    scale_table(tw + hh, ntt_irt + hh, hh, iw);
}

static void eval_both(mint *X, const mint *src, uint32_t m, int lgH, const mint *rts) {
    const uint32_t H = 1u << lgH;
    if (src != X) {
        memcpy(X, src, (size_t)m * sizeof *X);
    }
    memset(X + m, 0, (size_t)(H - m) * sizeof *X);
    memcpy(X + H, X, (size_t)H * sizeof *X);
    ntt_fwd(X, lgH, ntt_rt, 2);
    ntt_fwd(X + H, lgH, rts, 0);
}

static uint32_t lr_solve(mint *A, mint *B, mint *rts, mint *tw, int d, uint64_t k) {
    if (d <= SMALL_D) {
        mint P[SMALL_D + 1];
        mint Q[SMALL_D + 1];
        mint full[2 * SMALL_D + 2];
        conv_naive(A, d, B, d + 1, full);
        memcpy(P, full, (size_t)d * sizeof *P);
        P[d] = 0;
        memcpy(Q, B, (size_t)(d + 1) * sizeof *Q);
        return mont_to(naive_bm(P, Q, d, k));
    }

    int lgH = ceil_log2_u32((uint32_t)d + 1);
    uint32_t H = 1u << lgH;
    ntt_init(lgH);
    build_shifted_table(rts, lgH);

    eval_both(B, B, (uint32_t)d + 1, lgH, rts);
    eval_both(A, A, (uint32_t)d, lgH, rts);
    vec_mul_lazy(A, B, 2 * H);
    ntt_inverse_full(A, A, lgH);
    ntt_inverse_full(A + H, A + H, lgH);
    {
        const mint inv2 = mont_from((MOD + 1) / 2);
        const mint zeta_inv = mont_inv(mont_pow(MONT_CONST(MOD_PRIMITIVE_ROOT), (uint64_t)(MOD - 1) >> (lgH + 1)));
        pow_table(tw, H, zeta_inv, inv2);
        vec_combine(A, A + H, tw, (uint32_t)d, inv2);
    }
    eval_both(A, A, (uint32_t)d, lgH, rts);

    int iters = 0;
    mint ans = 0;
    const mint *Pc = 0;
    const mint *Qc = 0;
    for (int first = 1;; first = 0) {
        if (!first) {
            if (k < (uint64_t)d) {
                d = (int)k;
            }
            if (k <= BASE_K) {
                ans = base_series(Pc, Qc, d, (int)k);
                break;
            }
            lgH = ceil_log2_u32((uint32_t)d + 1);
            H = 1u << lgH;
            build_shifted_table(rts, lgH);
            eval_both(A, Pc, (uint32_t)d + 1, lgH, rts);
            eval_both(B, Qc, (uint32_t)d + 1, lgH, rts);
        }
        build_tw(tw, lgH);
        const mint sc_inv = ntt_inv_pow2[lgH];
        const mint sc_mid = mont_mul(sc_inv, rts[1]);
        int restart = 0;
        for (;;) {
            bm_pointwise(A, B, tw, H, (int)(k & 1));
            ++iters;
            k >>= 1;
            if (k == 0) {
                ans = mont_mul((mint)(vec_sum(A, H) % MOD), mont_inv(mont_from(H)));
                break;
            }
            const int d2 = k < (uint64_t)d ? (int)k : d;
            if (ceil_log2_u32((uint32_t)d2 + 1) < lgH) {
                ntt_inverse_full(A, A + H, lgH);
                ntt_inverse_full(B, B + H, lgH);
                Pc = A + H;
                Qc = B + H;
                d = d2;
                restart = 1;
                break;
            }
            const uint32_t i0 = (uint32_t)(d + 1) > (H >> 1) ? (uint32_t)(d + 1) - (H >> 1) : 0;
            ntt_inv_pre(A, A + H, lgH);
            ntt_middle(A + H, H, sc_inv, sc_mid, i0);
            ntt_fwd(A + H, lgH, rts, 1);
            ntt_inv_pre(B, B + H, lgH);
            ntt_middle(B + H, H, sc_inv, sc_mid, i0);
            ntt_fwd(B + H, lgH, rts, 1);
        }
        if (!restart) {
            break;
        }
    }
    ans = mont_mul(ans, mont_pow(mont_from((MOD + 1) / 2), (uint64_t)iters));
    return mont_to(ans);
}


struct Solver {
  int d;
  u64 k;
  std::vector<std::uint32_t> a_raw, c_raw;
  bool early = false;
  std::uint32_t early_val = 0;
  i64 result = 0;

  Solver(const std::vector<i64>& a, const std::vector<i64>& c, u64 kk) : d(int(a.size())), k(kk) {
    if (k < (u64)d) {
      early = true;
      early_val = std::uint32_t(a[std::size_t(k)]);
      return;
    }
    a_raw.resize(d);
    c_raw.resize(d);
    for (int i = 0; i < d; ++i) {
      a_raw[i] = std::uint32_t(a[i]);
      c_raw[i] = std::uint32_t(c[i]);
    }
  }

  void run() {
    ntt_init(0);
    uint32_t cap = 64;
    while (cap < (uint32_t)d + 1) cap <<= 1;
    std::unique_ptr<mint[]> arena(new mint[std::size_t(6) * cap]);
    if (early) {
      result = early_val;
      return;
    }
    mint* A = arena.get();
    mint* B = A + 2 * std::size_t(cap);
    mint* rts = B + 2 * std::size_t(cap);
    mint* tw = rts + cap;
    for (int i = 0; i < d; ++i) A[i] = a_raw[i];
    for (int i = 0; i < d; ++i) B[1 + i] = c_raw[i];
    vec_to_mont(A, (uint32_t)d, 0);
    vec_to_mont(B + 1, (uint32_t)d, 1);
    B[0] = MONT_ONE;
    result = i64(lr_solve(A, B, rts, tw, d, k));
  }

  i64 value() const { return result; }
};
