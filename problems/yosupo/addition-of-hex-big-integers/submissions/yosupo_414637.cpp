// Library Checker の big_integer/addition_of_hex_big_integers の最速の提出の写し。
// 出どころ: https://judge.yosupo.jp/submission/414637 (Ausp3x、ケースの最大 5 ms、LC の 24 ケース)。
// 方式: 2^64 の語を桁とする多倍長整数のライブラリで、16 進の解析と出力は 2 の冪なので線形になる。
// AVX2 を使う核は #ifdef __AVX2__ の中だけにあり、mmap は #ifdef __linux__ の中だけにあるので、arm でも組める。
// 元のソースは 275227 byte。変えた所は次の 3 つ。
//   - <bits/stdc++.h> と ext/pb_ds を、使う標準ヘッダの名指しに変えた。pb_ds は使っていないので落とした。
//   - 入力を pj.hpp の must_scan と read_token に変えた。
//   - 出力を string に溜めて最後に 1 回 fwrite する形に変えた。__int128 の速い経路は元の parseInt<16, lll> と同じ判定 (32 桁まで、桁あふれは InfInt に回す) を pj_io に置いた。
#include "pj.hpp"
#line 1 "src/01-Yosupo/02-Big Integers/07-additionhex.cpp"
// PROBLEM: https://judge.yosupo.jp/problem/addition_of_hex_big_integers
// Status: locally compiled and run against the regenerated judge tests (stage 4, library fast I/O, 2026-11-01); the pre-review stage-4 revision (header 77395952c8b8bd11) was accepted online (#414376, cpp GCC 15.2, 2026-10-31).
// Library driver (01-Core/19-fastio.hpp): FastInput<0> over the whole stdin (mapped on Linux), a 128-bit path when both tokens parse as lll (at most 32 digits) and the sum fits, else InfInt read in base 16, +=, print<16>.
#line 2 "/home/Ausp3x/Documents/CompProg Library/01-Core/01-template.hpp"

// 知彼知己，百战不殆
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cctype>
#include <charconv>
#include <chrono>
#include <cmath>
#include <compare>
#include <complex>
#include <concepts>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <numbers>
#include <numeric>
#include <ostream>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#define fi    first
#define se    second
#define pb    push_back
using uint = uint32_t;
using lng = int64_t;    using ulng = uint64_t;
using lll = __int128_t; using ulll = __uint128_t;
constexpr int INF32 = 0x3f3f3f3f;
constexpr lng INF64 = 0x3f3f3f3f3f3f3f3f;

template<typename T>
constexpr inline bool chmax(T &a, const T &b) { return a < b ? a = b, 1 : 0; }
template<typename T>
constexpr inline bool chmin(T &a, const T &b) { return a > b ? a = b, 1 : 0; }
#line 3 "/home/Ausp3x/Documents/CompProg Library/01-Core/07-infint.hpp"
#ifdef __AVX2__
#include <immintrin.h>
#endif
#ifdef __linux__
#include <sys/mman.h>
#endif

// Word kernels on little-endian base 2^64 words; n, m count words, r never aliases an input unless stated.
namespace infint_detail {
    using W = ulng;
    using WW = ulll;
    static_assert(std::endian::native == std::endian::little);
    constexpr int KARATSUBA = 28, KARATSUBA_SQR = 40, TOOM3 = 128, TOOM3_SQR = 128, TRUNC = 32;
#ifdef __AVX2__
    constexpr int FFT = 96, FFT_SQR = 80, NEWTON_DIV = 160, NEWTON_LONG = 96, CACHED_DIV = 96, CACHED_MOD = 64, SCALED_TREE = 80, CYCLIC_REM = 24, CYCLIC_REM_LOG = 2, UNBALANCED_FFT = 5, UNBALANCED_FFT_BIG = 7, SPECTRUM_MUL = 32, BINARY_GCD = 96, CACHED_RATIO = 4, NTT_WORK = 7;
#else
    constexpr int FFT = 640, FFT_SQR = 512, NEWTON_DIV = 768, NEWTON_LONG = 192, CACHED_DIV = 192, CACHED_MOD = 192, SCALED_TREE = 1 << 30, CYCLIC_REM = 48, CYCLIC_REM_LOG = 16, UNBALANCED_FFT = 32, UNBALANCED_FFT_BIG = 32, SPECTRUM_MUL = 192, BINARY_GCD = 48, CACHED_RATIO = 3, NTT_WORK = 10;
#endif
    constexpr int BURNIKEL = 48, KNUTH_Q = 8, KNUTH_FRESH = 6144, KNUTH_CACHED = 2048, FRESH_DIV = 256, FRESH_CYCLIC = 3, HENSEL = 64, HALFGCD = 2048, RADIX = 64, PRINT_LEAF = 16, MONTGOMERY_POW = 2;
    constexpr size_t HUGE_PAGE = size_t(1) << 21, HUGE_FROM = HUGE_PAGE;
    // T: O(1), M: O(1); quotient words below which Knuth D beats a quotient block of an m-word divisor, with a prepared (cached) or a fresh context
    // (from FRESH_DIV divisor words the fresh one takes the cached gate, which divBlocks applies to every block).
    constexpr int knuthGate(int m, bool cached) { return max(KNUTH_Q, (cached || m >= FRESH_DIV ? KNUTH_CACHED : KNUTH_FRESH) / m); }
    // T: O(1), M: O(1); block words from which the cyclic transform product of an m-word operand beats the linear product: the transform's cost per word grows with log m.
    constexpr int cyclicGate(int m) { return CYCLIC_REM + CYCLIC_REM_LOG * max(0, std::bit_width(uint(m)) - 8); }
    // The scaled remainder tree of the print: leaves of RADIX = 2^SCALED_LEAF blocks, SCALED_GUARD guard words below every fraction.
    constexpr int SCALED_LEAF = std::countr_zero(uint(RADIX)), SCALED_GUARD = 2;

    // T: O(1), M: O(n); storage of n words: from HUGE_FROM bytes up 2 MiB-aligned multiples of 2 MiB advised as transparent huge pages on Linux, 64-byte aligned below.
    inline W *hugeAlloc(size_t n) {
        size_t bytes = max(8 * n, size_t(8)); bool big = bytes >= HUGE_FROM;
        if (big) { bytes = (bytes + HUGE_PAGE - 1) & ~(HUGE_PAGE - 1); }
        W *p = static_cast<W *>(::operator new(bytes, std::align_val_t(big ? HUGE_PAGE : 64)));
#ifdef __linux__
        if (big) { madvise(p, bytes, MADV_HUGEPAGE); }
#endif
        return p;}
    // T: O(1), M: O(1); releases the storage of n words from hugeAlloc.
    inline void hugeFree(W *p, size_t n) { ::operator delete(p, std::align_val_t(8 * n >= HUGE_FROM ? HUGE_PAGE : 64)); }
    // S: O(n), U: O(n) per growth, Q: O(1), M: O(n); a table of T in huge-page storage that grows to the largest size used and lives for the process (roots, transform scratch).
    template<typename T> struct HugeVec {
        T *p = nullptr; int n = 0;
        T &operator[](int i) { return p[i]; }
        void resize(int m) {
            if (m <= n) { return; }
            T *q = reinterpret_cast<T *>(hugeAlloc((size_t(m) * sizeof(T) + 7) / 8));
            if (n) { std::copy(p, p + n, q); hugeFree(reinterpret_cast<W *>(p), (size_t(n) * sizeof(T) + 7) / 8); }
            p = q; n = m;}
    };
    // S: O(1), U: O(1) amortized (a new block maps and doubles), Q: O(1), M: O(peak live words); thread-local bump arena of huge-page blocks: Scratch frames release in LIFO order, blocks double, the largest emptied block stays as the spare.
    struct Arena {
        struct Block { Block *prev; W *beg, *end; };
        Block *cur = nullptr, *spare = nullptr; W *top = nullptr;
        ~Arena() { drop(spare); while (cur) { drop(std::exchange(cur, cur->prev)); } }
        static Block *make(size_t n) { n = max(n, HUGE_PAGE / 8); W *p = hugeAlloc(n); return new Block{nullptr, p, p + n}; }
        static void drop(Block *b) { if (b) { hugeFree(b->beg, size_t(b->end - b->beg)); delete b; } }
        W *alloc(size_t n) {
            if (!cur || size_t(cur->end - top) < n) { push(n); }
            return std::exchange(top, top + n);}
        void push(size_t n) {
            Block *b = spare && size_t(spare->end - spare->beg) >= n ? std::exchange(spare, nullptr) : make(max(n, cur ? 2 * size_t(cur->end - cur->beg) : size_t(0)));
            b->prev = cur; cur = b; top = b->beg;}
        void release(Block *blk, W *mark) {
            while (cur != blk) {
                Block *b = std::exchange(cur, cur->prev);
                if (spare && spare->end - spare->beg >= b->end - b->beg) { drop(b); } else { drop(std::exchange(spare, b)); }}
            top = mark;}
    };
    // T: O(1), M: O(1); the calling thread's arena.
    inline Arena &arena() { thread_local Arena a; return a; }
    constexpr W POISON = 0xABABABABABABABABull;
    // T: O(1), M: O(n); one arena frame of n uninitialized words; INFINT_SCRATCH_HEAP (sanitizer test builds) takes each frame from the heap filled with POISON (and poisons Words' inline words), so a kernel relying on zeroed words fails there.
    struct Scratch {
#ifdef INFINT_SCRATCH_HEAP
        W *p; size_t cap;
        explicit Scratch(size_t n) : p(new W[max(n, size_t(1))]), cap(n) { std::fill(p, p + max(n, size_t(1)), POISON); }
        ~Scratch() { delete[] p; }
#else
        Arena &a; Arena::Block *blk; W *mark, *p; size_t cap;
        explicit Scratch(size_t n) : a(arena()), blk(a.cur), mark(a.top), p(a.alloc(n)), cap(n) {}
        ~Scratch() { a.release(blk, mark); }
#endif
        Scratch(const Scratch &) = delete;
        Scratch &operator=(const Scratch &) = delete;
        operator W *() const { return p; }
    };
    // S: O(1), U: O(n) per resize or copy, Q: O(1), M: O(n) (four words inline); little-endian words, p = buf while at most four are stored: a vector with int sizes whose resize zero-fills and whose setSize leaves new words unset.
    struct Words {
        static constexpr int INLINE = 4;
        W *p = buf; int len = 0, cap = INLINE;
#ifdef INFINT_SCRATCH_HEAP
        static constexpr W FIRST = POISON;
        W buf[INLINE] = {POISON, POISON, POISON, POISON};
#else
        static constexpr W FIRST = 0;
        W buf[INLINE];   // words from len on are never read: no zeroing (scalar builds zero by rep stos); INFINT_SCRATCH_HEAP poisons them
#endif

        // The first inline word is stored (one store): GCC's -Wmaybe-uninitialized cannot tie reads of buf[0] to len.
        Words() { buf[0] = FIRST; }
        Words(const Words &o) { buf[0] = FIRST; assign(o.p, o.len); }
        Words(Words &&o) noexcept { buf[0] = FIRST; take(o); }
        ~Words() { if (p != buf) { release(p, cap); } }
        Words &operator=(const Words &o) { if (this != &o) { assign(o.p, o.len); } return *this; }
        Words &operator=(Words &&o) noexcept { if (this != &o) { if (p != buf) { release(p, cap); } take(o); } return *this; }
        void take(Words &o) {
            len = o.len; cap = o.cap;
            if (o.p != o.buf) { p = o.p; o.p = o.buf; o.cap = INLINE; } else { p = buf; for (int i = 0; i < len; ++i) { buf[i] = o.buf[i]; } }
            o.len = 0;}
        W *data() { return p; }
        const W *data() const { return p; }
        int size() const { return len; }
        bool empty() const { return len == 0; }
        W &operator[](int i) { return p[i]; }
        W operator[](int i) const { return p[i]; }
        W &back() { return p[len - 1]; }
        W back() const { return p[len - 1]; }
        W *begin() { return p; }
        W *end() { return p + len; }
        const W *begin() const { return p; }
        const W *end() const { return p + len; }
        void reserve(int c) { if (c > INLINE && c > cap) { grow(c); } }   // cap >= INLINE: no test for sizes known to fit the inline words
        [[gnu::noinline]] void grow(int c) {
            W *q = 8 * size_t(c) >= HUGE_FROM ? hugeAlloc(size_t(c)) : new W[c];
            for (int i = 0; i < len; ++i) { q[i] = p[i]; }
            if (p != buf) { release(p, cap); }
            p = q; cap = c;}
        static void release(W *q, int c) { if (8 * size_t(c) >= HUGE_FROM) { hugeFree(q, size_t(c)); } else { delete[] q; } }
        void setSize(int n) { reserve(n); len = n; }
        void resize(int n, W v = 0) { reserve(n); if (n > len) { std::fill(p + len, p + n, v); } len = n; }
        void assign(int n, W v) { setSize(n); std::fill(p, p + n, v); }
        void assign(const W *q, int n) { setSize(n); for (int i = 0; i < n; ++i) { p[i] = q[i]; } }
        void push_back(W w) { if (len == cap) { reserve(2 * cap); } p[len++] = w; }
        void pop_back() { --len; }
        void clear() { len = 0; }
        friend bool operator==(const Words &a, const Words &b) { return a.len == b.len && std::equal(a.p, a.p + a.len, b.p); }
    };

    inline void mul(W *r, const W *a, int n, const W *b, int m);
    inline void square(W *r, const W *a, int n);
    inline W divWord(W *q, const W *a, int n, W d);

    // T: O(n), M: O(1); the length of a without leading zero words.
    inline int norm(const W *a, int n) { while (n > 0 && a[n - 1] == 0) { --n; } return n; }
    // T: O(n), M: O(1); three-way comparison of the normalized a (n words) and b (m words).
    inline int cmp(const W *a, int n, const W *b, int m) {
        if (n != m) { return n < m ? -1 : 1; }
        for (int i = n - 1; i >= 0; --i) { if (a[i] != b[i]) { return a[i] < b[i] ? -1 : 1; } }
        return 0;}
    // T: O(n), M: O(1); clears n words.
    inline void zero(W *r, int n) { if (n > 0) { std::fill(r, r + n, 0); } }
    // T: O(n), M: O(1); r = a + b for n >= m; r may alias a or b; returns the carry.
    inline W add(W *r, const W *a, int n, const W *b, int m) {
        unsigned long long c = 0; int i = 0;
        for (; i + 4 <= m; i += 4) {
            r[i] = __builtin_addcll(a[i], b[i], c, &c); r[i + 1] = __builtin_addcll(a[i + 1], b[i + 1], c, &c);
            r[i + 2] = __builtin_addcll(a[i + 2], b[i + 2], c, &c); r[i + 3] = __builtin_addcll(a[i + 3], b[i + 3], c, &c);}
        for (; i < m; ++i) { r[i] = __builtin_addcll(a[i], b[i], c, &c); }
        for (; i < n; ++i) { r[i] = __builtin_addcll(a[i], 0, c, &c); }
        return c;}
    // T: O(n), M: O(1); a += w; returns the carry out of the n words.
    inline W addWord(W *a, int n, W w) {
        for (int i = 0; i < n && w; ++i) { W s = a[i] + w; w = s < w; a[i] = s; }
        return w;}
    // T: O(n), M: O(1); r += b (m <= n words) with no carry out (asserted).
    inline void addInto(W *r, int n, const W *b, int m) { [[maybe_unused]] W c = add(r, r, n, b, m); assert(c == 0); }
    // T: O(n), M: O(1); r = a - b for n >= m; r may alias a or b; returns the borrow.
    inline W sub(W *r, const W *a, int n, const W *b, int m) {
        unsigned long long c = 0; int i = 0;
        for (; i + 4 <= m; i += 4) {
            r[i] = __builtin_subcll(a[i], b[i], c, &c); r[i + 1] = __builtin_subcll(a[i + 1], b[i + 1], c, &c);
            r[i + 2] = __builtin_subcll(a[i + 2], b[i + 2], c, &c); r[i + 3] = __builtin_subcll(a[i + 3], b[i + 3], c, &c);}
        for (; i < m; ++i) { r[i] = __builtin_subcll(a[i], b[i], c, &c); }
        for (; i < n; ++i) { r[i] = __builtin_subcll(a[i], 0, c, &c); }
        return c;}
    // T: O(n), M: O(1); a -= w; returns the borrow out of the n words.
    inline W subWord(W *a, int n, W w) {
        for (int i = 0; i < n && w; ++i) { W s = a[i] - w; w = a[i] < w; a[i] = s; }
        return w;}
    // T: O(n), M: O(1); r -= b (m <= n words) with no borrow out (asserted).
    inline void subFrom(W *r, int n, const W *b, int m) { [[maybe_unused]] W c = sub(r, r, n, b, m); assert(c == 0); }
    // T: O(n), M: O(1); r = a * w; r may alias a; returns the carry word.
    inline W mulWord(W *r, const W *a, int n, W w) {
        W c = 0;
        for (int i = 0; i < n; ++i) { WW t = WW(a[i]) * w + c; r[i] = W(t); c = W(t >> 64); }
        return c;}
    // T: O(n), M: O(1); r += a * w; returns the carry word.
    [[gnu::noinline]] inline W addMul(W *r, const W *a, int n, W w) {
        W c = 0;
        int i = 0;
        for (; i + 2 <= n; i += 2) {
            { WW t = WW(a[i]) * w + r[i] + c; r[i] = W(t); c = W(t >> 64); }
            { WW t = WW(a[i + 1]) * w + r[i + 1] + c; r[i + 1] = W(t); c = W(t >> 64); }}
        for (; i < n; ++i) { WW t = WW(a[i]) * w + r[i] + c; r[i] = W(t); c = W(t >> 64); }
        return c;}
    // T: O(n), M: O(1); r -= a * w; returns the borrow word. Both rows are pair-unrolled and never inlined: inlined into the Knuth D and Hensel loops, GCC spills
    // the 128-bit product of the carry chain, 1.5-2.0x slower at 64-1024 words in both builds.
    [[gnu::noinline]] inline W subMul(W *r, const W *a, int n, W w) {
        W c = 0;
        int i = 0;
        for (; i + 2 <= n; i += 2) {
            { WW t = WW(a[i]) * w + c; W lo = W(t), x = r[i]; r[i] = x - lo; c = W(t >> 64) + (x < lo); }
            { WW t = WW(a[i + 1]) * w + c; W lo = W(t), x = r[i + 1]; r[i + 1] = x - lo; c = W(t >> 64) + (x < lo); }}
        for (; i < n; ++i) { WW t = WW(a[i]) * w + c; W lo = W(t), x = r[i]; r[i] = x - lo; c = W(t >> 64) + (x < lo); }
        return c;}
    // T: O(n), M: O(1); r = a << s for 0 < s < 64 (r may alias a or start above it); returns the bits shifted out.
    inline W shl(W *r, const W *a, int n, int s) {
        W out = a[n - 1] >> (64 - s);
        for (int i = n - 1; i > 0; --i) { r[i] = (a[i] << s) | (a[i - 1] >> (64 - s)); }
        r[0] = a[0] << s;
        return out;}
    // T: O(n), M: O(1); r = a >> s for 0 < s < 64 (r may alias a or start below it); returns the bits shifted out.
    inline W shr(W *r, const W *a, int n, int s) {
        W out = a[0] << (64 - s);
        for (int i = 0; i + 1 < n; ++i) { r[i] = (a[i] >> s) | (a[i + 1] << (64 - s)); }
        r[n - 1] = a[n - 1] >> s;
        return out;}

    // T: O(M(n + m)) word products (the dispatcher's bound), M: O(n + m); r = a * b for any lengths, r zero-filled to n + m words.
    inline void mulAny(W *r, const W *a, int n, const W *b, int m) {
        int la = norm(a, n), lb = norm(b, m);
        zero(r, n + m);
        if (la == 0 || lb == 0) { return; }
        if (la >= lb) { mul(r, a, la, b, lb); }
        else { mul(r, b, lb, a, la); }}
    // T: O(n * m) word products, M: O(1); n >= m >= 1, r has n + m words.
    inline void mulBasecase(W *r, const W *a, int n, const W *b, int m) {
        r[n] = mulWord(r, a, n, b[0]);
        for (int j = 1; j < m; ++j) { r[n + j] = addMul(r + j, a, n, b[j]); }}
    // T: O(n^2 / 2) word products, M: O(1); r has 2n words.
    inline void squareBasecase(W *r, const W *a, int n) {
        std::fill(r, r + 2 * n, 0);
        for (int i = 0; i + 1 < n; ++i) { r[n + i] = addMul(r + 2 * i + 1, a + i + 1, n - i - 1, a[i]); }
        W c = 0;
        for (int i = 0; i < 2 * n; ++i) { W x = r[i]; r[i] = (x << 1) | c; c = x >> 63; }
        for (int i = 0; i < n; ++i) {
            WW sq = WW(a[i]) * a[i];
            WW t = WW(r[2 * i]) + W(sq) + c; r[2 * i] = W(t); c = W(t >> 64);
            t = WW(r[2 * i + 1]) + W(sq >> 64) + c; r[2 * i + 1] = W(t); c = W(t >> 64);}}
    // T: O(n^1.585) word products, M: O(n); n >= m > n / 2, r has n + m words.
    inline void karatsuba(W *r, const W *a, int n, const W *b, int m) {
        int h = n / 2, t = n - h, u = m - h;
        mulAny(r, a, h, b, h); mulAny(r + 2 * h, a + h, t, b + h, u);
        Scratch s(4 * t + 4);
        W *sa = s, *sb = sa + t + 1, *z = sb + t + 1;
        sa[t] = add(sa, a + h, t, a, h);
        std::fill(sb, sb + t + 1, 0);
        if (u >= h) { sb[u] = add(sb, b + h, u, b, h); }
        else { sb[h] = add(sb, b, h, b + h, u); }
        mulAny(z, sa, t + 1, sb, t + 1);
        subFrom(z, 2 * t + 2, r, 2 * h); subFrom(z, 2 * t + 2, r + 2 * h, t + u);
        addInto(r + h, n + m - h, z, norm(z, 2 * t + 2));}
    // T: O(n^1.585) word products, M: O(n); r (2n words) = a^2.
    inline void karatsubaSquare(W *r, const W *a, int n) {
        int h = n / 2, t = n - h;
        mulAny(r, a, h, a, h); mulAny(r + 2 * h, a + h, t, a + h, t);
        Scratch s(3 * t + 3);
        W *sa = s, *z = sa + t + 1;
        sa[t] = add(sa, a + h, t, a, h);
        mulAny(z, sa, t + 1, sa, t + 1);
        subFrom(z, 2 * t + 2, r, 2 * h); subFrom(z, 2 * t + 2, r + 2 * h, 2 * t);
        addInto(r + h, 2 * n - h, z, norm(z, 2 * t + 2));}
    // T: O(k), M: O(1); evaluations at 1, -1 (sign in sm) and 2 of the k, k, k2-word thirds of x; each k + 1 words.
    inline void toomEval(const W *x, int k, int k2, W *p1, W *pm, W *p2, int &sm) {
        W *s = pm;
        std::copy(x, x + k, s); s[k] = add(s, s, k, x + 2 * k, k2);
        p1[k] = s[k] + add(p1, s, k, x + k, k);
        std::copy(x + 2 * k, x + 2 * k + k2, p2); std::fill(p2 + k2, p2 + k, 0);
        p2[k] = shl(p2, p2, k, 1); p2[k] += add(p2, p2, k, x + k, k);
        shl(p2, p2, k + 1, 1); p2[k] += add(p2, p2, k, x, k);
        if (s[k] || cmp(s, k, x + k, k) >= 0) { s[k] -= sub(s, s, k, x + k, k); sm = 1; }
        else { sub(s, x + k, k, s, k); sm = -1; }}
    // T: O(n), M: O(n); bodrato interpolation of r1 = r(1), rm = |r(-1)| with sign sm, r2 = r(2); r holds r(0) in [0, 2k) and r(inf) in [4k, 2n).
    inline void toomInterpolate(W *r, int n, int k, W *r1, W *rm, W *r2, W *t2, int sm) {
        int len = 2 * k + 2, k2 = n - 2 * k;
        std::copy(r1, r1 + len, t2); subFrom(t2, len, r, 2 * k);
        if (sm > 0) { subFrom(r2, len, rm, len); subFrom(r1, len, rm, len); }
        else { addInto(r2, len, rm, len); addInto(r1, len, rm, len); }
        divWord(r2, r2, len, 3); shr(r1, r1, len, 1);
        subFrom(r2, len, t2, len); shr(r2, r2, len, 1);
        Scratch d(2 * k2 + 1); d[2 * k2] = shl(d, r + 4 * k, 2 * k2, 1);
        subFrom(r2, len, d, 2 * k2 + 1);
        subFrom(t2, len, r1, len); subFrom(t2, len, r + 4 * k, 2 * k2);
        subFrom(r1, len, r2, len);
        std::fill(r + 2 * k, r + 4 * k, 0);
        addInto(r + k, 2 * n - k, r1, norm(r1, len));
        addInto(r + 2 * k, 2 * n - 2 * k, t2, norm(t2, len));
        addInto(r + 3 * k, 2 * n - 3 * k, r2, norm(r2, len));}
    // T: O(n^1.465) word products, M: O(n); equal lengths n >= 6, r has 2n words.
    inline void toom3(W *r, const W *a, const W *b, int n) {
        int k = (n + 2) / 3, k2 = n - 2 * k, len = 2 * k + 2;
        Scratch buf(6 * (k + 1) + 4 * len);
        W *p1 = buf, *pm = p1 + k + 1, *p2 = pm + k + 1, *q1 = p2 + k + 1, *qm = q1 + k + 1, *q2 = qm + k + 1;
        W *r1 = q2 + k + 1, *rm = r1 + len, *r2 = rm + len, *t2 = r2 + len;
        int sa, sb;
        toomEval(a, k, k2, p1, pm, p2, sa); toomEval(b, k, k2, q1, qm, q2, sb);
        mulAny(r1, p1, k + 1, q1, k + 1); mulAny(rm, pm, k + 1, qm, k + 1); mulAny(r2, p2, k + 1, q2, k + 1);
        mulAny(r, a, k, b, k); mulAny(r + 4 * k, a + 2 * k, k2, b + 2 * k, k2);
        toomInterpolate(r, n, k, r1, rm, r2, t2, sa * sb);}
    // T: O(n^1.465) word products, M: O(n); r (2n words) = a^2 for n >= 6.
    inline void toom3Square(W *r, const W *a, int n) {
        int k = (n + 2) / 3, k2 = n - 2 * k, len = 2 * k + 2;
        Scratch buf(3 * (k + 1) + 4 * len);
        W *p1 = buf, *pm = p1 + k + 1, *p2 = pm + k + 1, *r1 = p2 + k + 1, *rm = r1 + len, *r2 = rm + len, *t2 = r2 + len;
        int sa;
        toomEval(a, k, k2, p1, pm, p2, sa);
        mulAny(r1, p1, k + 1, p1, k + 1); mulAny(rm, pm, k + 1, pm, k + 1); mulAny(r2, p2, k + 1, p2, k + 1);
        mulAny(r, a, k, a, k); mulAny(r + 4 * k, a + 2 * k, k2, a + 2 * k, k2);
        toomInterpolate(r, n, k, r1, rm, r2, t2, 1);}
    // T: O((n / c) * M(c + m)), M: O(c + m); c-word chunks of a times b, each through the dispatcher.
    [[gnu::noinline]] inline void unbalancedMul(W *r, const W *a, int n, const W *b, int m, int c) {
        std::fill(r, r + n + m, 0);
        Scratch t(size_t(c + m));
        for (int i = 0; i < n; i += c) {
            int len = min(c, n - i);
            mulAny(t, b, m, a + i, len);
            addInto(r + i, m + len, t, norm(t, m + len));}}
    // T: O(n^2 / 2) word products below TRUNC, else one full product, M: O(n); r = a * b mod B^n for n-word a, b.
    inline void truncatedMul(W *r, const W *a, const W *b, int n) {
        if (n < TRUNC) {
            zero(r, n);
            for (int j = 0; j < n; ++j) { addMul(r + j, a, n - j, b[j]); }
            return;}
        Scratch t(2 * size_t(n)); mulAny(t, a, n, b, n);
        std::copy(t.p, t.p + n, r);}

    // T: O(1), M: O(1); limbs of a cyclic limb convolution holding len words of residue of an n-word by m-word product: the power of two at or above 2 max(len, n, m).
    inline int cyclicLimbs(int len, int n, int m) { return int(std::bit_ceil(uint(2 * max({len, n, m})))); }
    // T: NA, M: O(1); a transform plan: r 2^lg complex points, k-bit pieces and the output length len in words (lg = 0: no plan).
    struct FftPlan { int lg, r, k, len; };
    inline void fftRun(W *r, const FftPlan &p, const W *a, int n, const W *b, int m, bool cyclic);
    constexpr uint NTT_PRIMES[3] = {2013265921, 1811939329, 469762049}, NTT_ROOTS[3] = {31, 13, 3};
    constexpr int NTT_MAX_LOG = 26, NTT_MAX_WORDS = 1 << 28;
    // T: O(log(e)), M: O(1); a^e mod p on 32-bit words.
    constexpr uint modPow32(uint a, uint e, uint p) {
        ulng r = 1, b = a % p;
        for (; e; e >>= 1, b = b * b % p) { if (e & 1) { r = r * b % p; } }
        return uint(r);}

    // S: O(n) roots per prime, Q: O(n * log(n)), M: O(n); Montgomery NTT modulo P with 2^k | P - 1 on the block roots rt[B + b] = g^((P - 1) bitrev_B(b) / (2B)):
    // forward from natural order to the block order of the roots, depth-first radix-4 above LEAF, inverse back scaled by 1 / n.
    template<uint P, uint G>
    struct Ntt32 {
        static constexpr uint NINV = []() { uint x = P; for (int i = 0; i < 5; ++i) { x *= 2 - P * x; } return -x; }();
        static constexpr uint R2 = uint((ulll(1) << 64) % P);
        static constexpr uint ONE = uint((ulng(1) << 32) % P);
        static constexpr int LEAF = 1 << 12;

        static constexpr uint red(ulng x) { uint r = uint((x + ulng(uint(x) * NINV) * P) >> 32); return r >= P ? r - P : r; }
        static constexpr uint mul(uint a, uint b) { return red(ulng(a) * b); }
        static constexpr uint from(uint a) { return mul(a, R2); }
        static uint add(uint a, uint b) { uint s = a + b; return s >= P ? s - P : s; }
        static uint sub(uint a, uint b) { return a - b + (a < b ? P : 0); }
        static HugeVec<uint> &roots(bool inverse) { static HugeVec<uint> rt, irt; return inverse ? irt : rt; }
        static void ensure(int n) {
            HugeVec<uint> &rt = roots(false), &irt = roots(true);
            int old = rt.n;
            if (old >= n) { return; }
            rt.resize(n); irt.resize(n);
            for (int lvl = max(old, 1); lvl < n; lvl *= 2) {
                uint w = from(modPow32(G, (P - 1) / uint(2 * lvl), P)), iw = from(modPow32(G, P - 1 - (P - 1) / uint(2 * lvl), P)), cur = ONE, icur = ONE;
                for (int k = 0, rev = 0; k < lvl; ++k) {
                    rt[lvl + rev] = cur; irt[lvl + rev] = icur; cur = mul(cur, w); icur = mul(icur, iw);
                    int bit = lvl >> 1; while (rev & bit) { rev ^= bit; bit >>= 1; } rev ^= bit;}}}
#ifdef __AVX2__
        static __m256i vred(__m256i x0, __m256i x1) {
            __m256i p32 = _mm256_set1_epi32(int(P)), p64 = _mm256_set1_epi64x(lng(P)), ninv = _mm256_set1_epi32(int(NINV));
            __m256i q0 = _mm256_mul_epu32(_mm256_mul_epu32(x0, ninv), p64), q1 = _mm256_mul_epu32(_mm256_mul_epu32(x1, ninv), p64);
            __m256i r0 = _mm256_srli_epi64(_mm256_add_epi64(x0, q0), 32), r1 = _mm256_srli_epi64(_mm256_add_epi64(x1, q1), 32);
            __m256i r = _mm256_blend_epi32(r0, _mm256_slli_epi64(r1, 32), 0xAA);
            return _mm256_min_epu32(r, _mm256_sub_epi32(r, p32));}
        static __m256i vadd(__m256i a, __m256i b) {
            __m256i s = _mm256_add_epi32(a, b);
            return _mm256_min_epu32(s, _mm256_sub_epi32(s, _mm256_set1_epi32(int(P))));}
        static __m256i vsub(__m256i a, __m256i b) {
            __m256i d = _mm256_sub_epi32(a, b);
            return _mm256_min_epu32(d, _mm256_add_epi32(d, _mm256_set1_epi32(int(P))));}
        static __m256i vmul(__m256i a, __m256i b) {
            return vred(_mm256_mul_epu32(a, b), _mm256_mul_epu32(_mm256_srli_epi64(a, 32), _mm256_srli_epi64(b, 32)));}
        static __m256i load(const uint *p) { return _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)); }
        static void store(uint *p, __m256i x) { _mm256_storeu_si256(reinterpret_cast<__m256i *>(p), x); }
        static __m256i swap128(__m256i x) { return _mm256_permute2x128_si256(x, x, 0x01); }
        static __m256i oddRoots(const uint *w) { return _mm256_or_si256(_mm256_slli_epi64(_mm256_cvtepu32_epi64(_mm_loadu_si128(reinterpret_cast<const __m128i *>(w))), 32), _mm256_set1_epi64x(lng(ONE))); }
#endif
        // One radix-2 level of len pairs with the block root w (forward) or its inverse (inverse).
        static void pass2(uint *a, int len, uint w, bool inverse) {
            int j = 0;
#ifdef __AVX2__
            __m256i vw = _mm256_set1_epi32(int(w));
            for (; j + 8 <= len; j += 8) {
                __m256i u = load(a + j), v = load(a + j + len);
                if (inverse) { store(a + j, vadd(u, v)); store(a + j + len, vmul(vsub(u, v), vw)); }
                else { v = vmul(v, vw); store(a + j, vadd(u, v)); store(a + j + len, vsub(u, v)); }}
#endif
            for (; j < len; ++j) {
                uint u = a[j], v = a[j + len];
                if (inverse) { a[j] = add(u, v); a[j + len] = mul(sub(u, v), w); }
                else { v = mul(v, w); a[j] = add(u, v); a[j + len] = sub(u, v); }}}
        // One radix-4 level over 4 len points: block roots s = rt[i], t = rt[2i], it = rt[2i + 1] forward, their inverses backward.
        static void pass4(uint *a, int len, int i, bool inverse) {
            const uint *rt = roots(inverse).p;
            uint s = rt[i], t = rt[2 * i], it = rt[2 * i + 1];
            uint *a0 = a, *a1 = a + len, *a2 = a + 2 * len, *a3 = a + 3 * len;
            int j = 0;
#ifdef __AVX2__
            __m256i vs = _mm256_set1_epi32(int(s)), vt = _mm256_set1_epi32(int(t)), vit = _mm256_set1_epi32(int(it));
            for (; j + 8 <= len; j += 8) {
                __m256i x0 = load(a0 + j), x1 = load(a1 + j), x2 = load(a2 + j), x3 = load(a3 + j);
                if (inverse) {
                    __m256i p0 = vadd(x0, x1), p1 = vmul(vsub(x0, x1), vt), q0 = vadd(x2, x3), q1 = vmul(vsub(x2, x3), vit);
                    store(a0 + j, vadd(p0, q0)); store(a2 + j, vmul(vsub(p0, q0), vs)); store(a1 + j, vadd(p1, q1)); store(a3 + j, vmul(vsub(p1, q1), vs));}
                else {
                    x2 = vmul(x2, vs); x3 = vmul(x3, vs);
                    __m256i p0 = vadd(x0, x2), q0 = vsub(x0, x2), p1 = vmul(vadd(x1, x3), vt), q1 = vmul(vsub(x1, x3), vit);
                    store(a0 + j, vadd(p0, p1)); store(a1 + j, vsub(p0, p1)); store(a2 + j, vadd(q0, q1)); store(a3 + j, vsub(q0, q1));}}
#endif
            for (; j < len; ++j) {
                uint x0 = a0[j], x1 = a1[j], x2 = a2[j], x3 = a3[j];
                if (inverse) {
                    uint p0 = add(x0, x1), p1 = mul(sub(x0, x1), t), q0 = add(x2, x3), q1 = mul(sub(x2, x3), it);
                    a0[j] = add(p0, q0); a2[j] = mul(sub(p0, q0), s); a1[j] = add(p1, q1); a3[j] = mul(sub(p1, q1), s);}
                else {
                    x2 = mul(x2, s); x3 = mul(x3, s);
                    uint p0 = add(x0, x2), q0 = sub(x0, x2), p1 = mul(add(x1, x3), t), q1 = mul(sub(x1, x3), it);
                    a0[j] = add(p0, p1); a1[j] = sub(p0, p1); a2[j] = add(q0, q1); a3[j] = sub(q0, q1);}}}
        // The last three levels of one block of eight points (block root index i): radix-4 over pairs, then the four pairs with rt[4i + q].
        static void tail8(uint *a, int i, bool inverse) {
            const uint *rt = roots(inverse).p;
#ifdef __AVX2__
            __m256i x = load(a), one = _mm256_set1_epi32(int(ONE));
            __m256i vs = _mm256_blend_epi32(one, _mm256_set1_epi32(int(rt[i])), 0xF0);
            __m256i vt = _mm256_blend_epi32(one, _mm256_blend_epi32(_mm256_set1_epi32(int(rt[2 * i])), _mm256_set1_epi32(int(rt[2 * i + 1])), 0xF0), 0xCC);
            __m256i vq = oddRoots(rt + 4 * i);
            if (inverse) {
                __m256i y = _mm256_shuffle_epi32(x, 0xB1);
                x = vmul(_mm256_blend_epi32(vadd(x, y), vsub(y, x), 0xAA), vq);
                y = _mm256_shuffle_epi32(x, 0x4E);
                x = vmul(_mm256_blend_epi32(vadd(x, y), vsub(y, x), 0xCC), vt);
                y = swap128(x);
                store(a, vmul(_mm256_blend_epi32(vadd(x, y), vsub(y, x), 0xF0), vs));
                return;}
            x = vmul(x, vs);
            __m256i y = swap128(x);
            x = vmul(_mm256_blend_epi32(vadd(x, y), vsub(y, x), 0xF0), vt);
            y = _mm256_shuffle_epi32(x, 0x4E);
            x = vmul(_mm256_blend_epi32(vadd(x, y), vsub(y, x), 0xCC), vq);
            y = _mm256_shuffle_epi32(x, 0xB1);
            store(a, _mm256_blend_epi32(vadd(x, y), vsub(y, x), 0xAA));
            return;
#endif
            if (inverse) {
                for (int q = 0; q < 4; ++q) { pass2(a + 2 * q, 1, rt[4 * i + q], true); }
                pass4(a, 2, i, true);
                return;}
            pass4(a, 2, i, false);
            for (int q = 0; q < 4; ++q) { pass2(a + 2 * q, 1, rt[4 * i + q], false); }}
        // Forward DIF to block order (inverse: back), depth-first radix-4 down to LEAF, then the level loop over the leaf; n >= 8, i = the block root index.
        static void transform(uint *a, int n, bool inverse, int i = 1) {
            if (n < 8) {
                for (int size = inverse ? 2 : n; inverse ? size <= n : size >= 2; size = inverse ? 2 * size : size / 2) {
                    for (int b = 0; b < n / size; ++b) { pass2(a + b * size, size / 2, roots(inverse)[i * (n / size) + b], inverse); }}
                return;}
            if (n > LEAF) {
                bool two = (std::countr_zero(uint(n)) - std::countr_zero(uint(LEAF))) % 2 == 1;
                int parts = two ? 2 : 4, len = n / parts;
                if (!inverse) { if (two) { pass2(a, len, roots(false)[i], false); } else { pass4(a, len, i, false); } }
                for (int q = 0; q < parts; ++q) { transform(a + q * len, len, inverse, parts * i + q); }
                if (inverse) { if (two) { pass2(a, len, roots(true)[i], true); } else { pass4(a, len, i, true); } }
                return;}
            int top = n, base = i;
            if (std::countr_zero(uint(n)) % 2 == 0) { top = n / 2; base = 2 * i; }
            if (inverse) {
                for (int b = 0; b < n / 8; ++b) { tail8(a + 8 * b, base * (top / 8) + b, true); }
                for (int size = 32; size <= top; size *= 4) { for (int b = 0; b < n / size; ++b) { pass4(a + b * size, size / 4, base * (top / size) + b, true); } }
                if (top < n) { pass2(a, n / 2, roots(true)[i], true); }
                return;}
            if (top < n) { pass2(a, n / 2, roots(false)[i], false); }
            for (int size = top; size > 8; size /= 4) { for (int b = 0; b < n / size; ++b) { pass4(a + b * size, size / 4, base * (top / size) + b, false); } }
            for (int b = 0; b < n / 8; ++b) { tail8(a + 8 * b, base * (top / 8) + b, false); }}
        static void run(uint *a, int n, bool inverse) {
            ensure(n);
            transform(a, n, inverse);
            if (!inverse) { return; }
            uint inv = from(P - (P - 1) / uint(n));
            int i = 0;
#ifdef __AVX2__
            __m256i vi = _mm256_set1_epi32(int(inv));
            for (; i + 8 <= n; i += 8) { store(a + i, vmul(load(a + i), vi)); }
#endif
            for (; i < n; ++i) { a[i] = mul(a[i], inv); }}
        // Pointwise c = a * b (b may equal a) on transformed data.
        static void dot(uint *a, const uint *b, int n) {
            int i = 0;
#ifdef __AVX2__
            __m256i r2 = _mm256_set1_epi32(int(R2));
            for (; i + 8 <= n; i += 8) { store(a + i, vmul(load(a + i), vmul(load(b + i), r2))); }
#endif
            for (; i < n; ++i) { a[i] = mul(mul(a[i], R2), b[i]); }}
    };

    // T: O(len * log(len)), M: O(len); three-prime CRT: lo + hi * 2^64 holds each limb coefficient of the length-len cyclic
    // limb convolution (len a power of two in [8, 2^26], coefficients below 2^89).
    inline void ntt3Cyclic(W *lo, W *hi, const uint *a, int n, const uint *b, int m, int len) {
        using E0 = Ntt32<NTT_PRIMES[0], NTT_ROOTS[0]>;
        using E1 = Ntt32<NTT_PRIMES[1], NTT_ROOTS[1]>;
        using E2 = Ntt32<NTT_PRIMES[2], NTT_ROOTS[2]>;
        constexpr uint P0 = NTT_PRIMES[0], P1 = NTT_PRIMES[1], P2 = NTT_PRIMES[2];
        constexpr ulng P01 = ulng(P0) * P1;
        constexpr uint I0_1 = E1::from(modPow32(P0, P1 - 2, P1)), I01_2 = E2::from(modPow32(uint(P01 % P2), P2 - 2, P2)), P0_2 = E2::from(P0 % P2);
        static HugeVec<uint> buf;
        bool same = a == b && n == m;
        buf.resize((same ? 3 : 6) * len);
        uint *x[3] = {buf.p, buf.p + len, buf.p + 2 * len}, *y[3] = {buf.p + 3 * len, buf.p + 4 * len, buf.p + 5 * len};
        auto split = [&](uint **v, const uint *src, int cnt) {
            for (int i = 0; i < cnt; ++i) { uint w = src[i]; v[0][i] = w % P0; v[1][i] = w % P1; v[2][i] = w % P2; }
            for (int k = 0; k < 3; ++k) { std::fill(v[k] + cnt, v[k] + len, 0); }};
        split(x, a, n);
        if (!same) { split(y, b, m); }
        E0::run(x[0], len, false); E1::run(x[1], len, false); E2::run(x[2], len, false);
        if (!same) { E0::run(y[0], len, false); E1::run(y[1], len, false); E2::run(y[2], len, false); }
        E0::dot(x[0], (same ? x : y)[0], len); E1::dot(x[1], (same ? x : y)[1], len); E2::dot(x[2], (same ? x : y)[2], len);
        E0::run(x[0], len, true); E1::run(x[1], len, true); E2::run(x[2], len, true);
        for (int i = 0; i < len; ++i) {
            uint v0 = x[0][i], v1 = E1::mul(E1::sub(x[1][i], v0 >= P1 ? v0 - P1 : v0), I0_1);
            ulng t = v0 + ulng(v1) * P0;
            uint t2 = E2::add(v0 % P2, E2::mul(v1, P0_2)), v2 = E2::mul(E2::sub(x[2][i], t2), I01_2);
            ulll e = t + ulll(v2) * P01;
            lo[i] = W(e); hi[i] = W(e >> 64);}}

    // S: O(len) roots, Q: O(len * log(len)), M: O(len); NTT modulo 2^64 - 2^32 + 1 on 16-bit pieces, length <= 2^32: four-lane AVX2 butterflies from 32 x 32 partial products, or scalar.
    struct Ntt64 {
        static constexpr ulng P = 18446744069414584321ULL, G = 7;
        static ulng red(ulll x) {
            ulng l = ulng(x), hl = uint(x >> 64), hh = ulng(x >> 96);
            ulll c = ulll(l) + (ulll(hl) << 32); ulng s = hl + hh;
            c += (c < s) * ulll(P); c -= s;
            ulng r = ulng(c) + 0xFFFFFFFFULL * ulng(c >> 64);
            return r >= P ? r - P : r;}
        static ulng mul(ulng a, ulng b) { return red(ulll(a) * b); }
        static ulng power(ulng a, ulng e) {
            ulng r = 1;
            for (; e; e >>= 1, a = mul(a, a)) { if (e & 1) { r = mul(r, a); } }
            return r;}
        static HugeVec<ulng> &roots() { static HugeVec<ulng> w; return w; }
        static void ensure(int n) {
            HugeVec<ulng> &w = roots();
            if (w.n == 0) { w.resize(2); w[0] = 0; w[1] = 1; }
            if (w.n >= n) { return; }
            int m = w.n; w.resize(n);
            for (int len = m; len < n; len *= 2) {
                ulng w0 = power(G, (P - 1) / ulng(2 * len));
                for (int i = len / 2; i < len; ++i) { w[2 * i] = w[i]; w[2 * i + 1] = mul(w[i], w0); }}}
#ifdef __AVX2__
        static __m256i load(const ulng *p) { return _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)); }
        static void store(ulng *p, __m256i x) { _mm256_storeu_si256(reinterpret_cast<__m256i *>(p), x); }
        static __m256i vgt(__m256i a, __m256i b) { __m256i s = _mm256_set1_epi64x(lng(1) << 63); return _mm256_cmpgt_epi64(_mm256_xor_si256(a, s), _mm256_xor_si256(b, s)); }
        // Lanes a + b in [0, P) for a < 2^64 and b < P, and a - b in [0, P) for a, b < P: a wrap of 2^64 is 2^32 - 1 mod P, so a wrapped sum gains it, a borrowed difference loses it, then one subtraction of P.
        static __m256i vadd(__m256i a, __m256i b) {
            __m256i s = _mm256_add_epi64(a, b);
            s = _mm256_add_epi64(s, _mm256_and_si256(vgt(a, s), _mm256_set1_epi64x(lng(uint(-1)))));
            return _mm256_sub_epi64(s, _mm256_and_si256(vgt(s, _mm256_set1_epi64x(lng(P - 1))), _mm256_set1_epi64x(lng(P))));}
        static __m256i vsub(__m256i a, __m256i b) { __m256i d = _mm256_sub_epi64(a, b); return _mm256_sub_epi64(d, _mm256_and_si256(vgt(b, a), _mm256_set1_epi64x(lng(uint(-1))))); }
        // a b mod P from the four 32 x 32 partial products: the 128-bit value l + hl 2^64 + hh 2^96 is l - hh + hl (2^32 - 1) mod P.
        static __m256i vmul(__m256i a, __m256i b) {
            __m256i m = _mm256_set1_epi64x(lng(uint(-1))), ah = _mm256_srli_epi64(a, 32), bh = _mm256_srli_epi64(b, 32);
            __m256i p00 = _mm256_mul_epu32(a, b), p01 = _mm256_mul_epu32(a, bh), p10 = _mm256_mul_epu32(ah, b), p11 = _mm256_mul_epu32(ah, bh);
            __m256i t = _mm256_add_epi64(_mm256_add_epi64(_mm256_srli_epi64(p00, 32), _mm256_and_si256(p01, m)), _mm256_and_si256(p10, m));
            __m256i l = _mm256_or_si256(_mm256_and_si256(p00, m), _mm256_slli_epi64(t, 32));
            __m256i h = _mm256_add_epi64(_mm256_add_epi64(p11, _mm256_srli_epi64(t, 32)), _mm256_add_epi64(_mm256_srli_epi64(p01, 32), _mm256_srli_epi64(p10, 32)));
            __m256i hl = _mm256_and_si256(h, m);
            return vadd(vsub(l, _mm256_srli_epi64(h, 32)), _mm256_sub_epi64(_mm256_slli_epi64(hl, 32), hl));}
        struct Fly { __m256i s, d; };
        static Fly fly(__m256i u, __m256i v, __m256i w, bool dit) {
            if (dit) { v = vmul(v, w); return {vadd(u, v), vsub(u, v)}; }
            return {vadd(u, v), vmul(vsub(u, v), w)};}
#endif
        // One radix-2 level of butterflies at distance len over n points with the roots w[0, len): DIF (the difference times the root) forward, DIT (the root first) in the inverse.
        static void level(ulng *a, int n, int len, const ulng *w, bool dit) {
#ifdef __AVX2__
            if (len >= 4) {
                for (int i = 0; i < n; i += 2 * len) {
                    for (int j = 0; j < len; j += 4) {
                        auto [s, d] = fly(load(a + i + j), load(a + i + j + len), load(w + j), dit);
                        store(a + i + j, s); store(a + i + j + len, d);}}
                return;}
            if (n >= 4) {
                bool two = len == 2;
                __m256i rw = two ? _mm256_setr_epi64x(lng(w[0]), lng(w[1]), lng(w[0]), lng(w[1])) : _mm256_set1_epi64x(lng(w[0]));
                for (int i = 0; i < n; i += 4) {
                    __m256i x = load(a + i), u, v;
                    if (two) { u = _mm256_permute4x64_epi64(x, 0x44); v = _mm256_permute4x64_epi64(x, 0xEE); }
                    else { u = _mm256_permute4x64_epi64(x, 0xA0); v = _mm256_permute4x64_epi64(x, 0xF5); }
                    auto [s, d] = fly(u, v, rw, dit);
                    store(a + i, two ? _mm256_blend_epi32(s, d, 0xF0) : _mm256_blend_epi32(s, d, 0xCC));}
                return;}
#endif
            for (int i = 0; i < n; i += 2 * len) {
                for (int j = 0; j < len; ++j) {
                    ulng u = a[i + j], v = dit ? mul(a[i + j + len], w[j]) : a[i + j + len], s = u + v, d = u - v + (u < v) * P;
                    a[i + j] = s - ((s < u) | (s >= P)) * P; a[i + j + len] = dit ? d : mul(d, w[j]);}}}
        // In place: the forward DIF to bit-reversed order; the inverse is the DIT with the same roots, then the index reversal i -> n - i and the 1 / n scale.
        static void transform(ulng *a, int n, bool inverse) {
            ensure(n);
            const ulng *w = roots().p;
            if (!inverse) { for (int len = n / 2; len > 0; len /= 2) { level(a, n, len, w + len, false); } return; }
            for (int len = 1; len < n; len *= 2) { level(a, n, len, w + len, true); }
            ulng inv = P - (P - 1) / ulng(n);
            a[0] = mul(a[0], inv);
            for (int i = 1, j = n - 1; i <= j; ++i, --j) { ulng x = mul(a[i], inv); a[i] = mul(a[j], inv); a[j] = x; }}
        // x[i] = x[i] y[i] mod P (y may be x).
        static void dot(ulng *x, const ulng *y, int n) {
            int i = 0;
#ifdef __AVX2__
            for (; i + 4 <= n; i += 4) { store(x + i, vmul(load(x + i), load(y + i))); }
#endif
            for (; i < n; ++i) { x[i] = mul(x[i], y[i]); }}
    };
    // T: O(len * log(len)), M: O(len); the Goldilocks NTT on 16-bit pieces, the two pieces of each limb coefficient recombined as lo + hi 2^64.
    inline void ntt64Cyclic(W *lo, W *hi, const uint *a, int n, const uint *b, int m, int len) {
        static HugeVec<ulng> buf;
        bool same = a == b && n == m;
        int pieces = 2 * len;
        buf.resize(same ? pieces : 2 * pieces);
        ulng *x = buf.p, *y = buf.p + pieces;
        for (int i = 0; i < n; ++i) { x[2 * i] = a[i] & 0xFFFF; x[2 * i + 1] = a[i] >> 16; }
        std::fill(x + 2 * n, x + pieces, 0);
        Ntt64::transform(x, pieces, false);
        if (same) { Ntt64::dot(x, x, pieces); }
        else {
            for (int i = 0; i < m; ++i) { y[2 * i] = b[i] & 0xFFFF; y[2 * i + 1] = b[i] >> 16; }
            std::fill(y + 2 * m, y + pieces, 0);
            Ntt64::transform(y, pieces, false);
            Ntt64::dot(x, y, pieces);}
        Ntt64::transform(x, pieces, true);
        for (int i = 0; i < len; ++i) {
            ulll e = x[2 * i] + (ulll(x[2 * i + 1]) << 16);
            lo[i] = W(e); hi[i] = W(e >> 64);}}

    // Rounding model of the double FFT: u = 2^-53; a complex product errs by at most RHO |ab| under any FMA contraction, a stored root by MU,
    // a radix-3 or radix-5 column stage by EPS[r] of its output norm.
    constexpr double FFT_U = 0x1p-53, FFT_RHO = (1 + 1.4142135623730951) * FFT_U * (1 + FFT_U), FFT_MU = 1.02 * FFT_U, FFT_TAU = FFT_MU + FFT_RHO + FFT_MU * FFT_RHO;
    constexpr double FFT_EPS[6] = {0, 0, 0, 7 * FFT_U, 0, 16 * FFT_U};
    constexpr int FFT_MIN_LOG = 3, FFT_MAX_LOG = 24, FFT_MIN_K = 8, FFT_MAX_K = 20, FFT_LEAF = 1 << 11;
    // T: O(lg), M: O(1); worst-case error of the packed real convolution through r 2^lg complex points relative to |x| |y|: F^2 (1 + rho) (1 + 2 Sigma) - 1 with the
    // forward factor F = (1+u)^(lg+2) (1+tau)^t (1+eps_r), the inverse factor Sigma = (1+u)^(lg+3) (1+tau)^t (1+eps_r) - 1, t = lg - 1 (r = 1) or lg + 1, and two more u for the inexact 1 / r scale.
    constexpr double fftPhi(int lg, int r) {
        auto mulIn = [](double &acc, double t) { acc += t + acc * t; };
        int t = r == 1 ? lg - 1 : lg + 1;
        double f = 0;
        for (int i = 0; i < lg + 2; ++i) { mulIn(f, FFT_U); }
        for (int i = 0; i < t; ++i) { mulIn(f, FFT_TAU); }
        mulIn(f, FFT_EPS[r]);
        double sigma = f, acc = f;
        mulIn(sigma, FFT_U); mulIn(acc, f); mulIn(acc, FFT_RHO); mulIn(acc, 2 * sigma);
        if (r > 1) { mulIn(acc, FFT_U); mulIn(acc, FFT_U); }
        return acc;}
    constexpr std::array<std::array<double, FFT_MAX_LOG + 1>, 6> FFT_PHI = []() {
        std::array<std::array<double, FFT_MAX_LOG + 1>, 6> t{};
        for (int r : {1, 3, 5}) { for (int i = FFT_MIN_LOG; i <= FFT_MAX_LOG; ++i) { t[size_t(r)][size_t(i)] = fftPhi(i, r); } }
        return t;}();

    // S: O(n) roots, Q: O(n * log(n)), M: O(n); complex FFT of r 2^lg points on split re/im arrays: a radix-r column stage (r = 3, 5), then each of the r chunks with its
    // block roots tw[B + b] = exp(i pi (q + r bitrev_B(b)) / (r B)) forward from natural order to the roots' block order, depth-first radix-4 above the leaf; inverse back, scaled by r 2^lg.
    struct Fft {
        // Table t: 0 the roots of chunk 0 (every r), 1 and 2 the chunks q = 1, 2 of radix 3, 3 to 6 the chunks q = 1 to 4 of radix 5; entry 0 holds -i times root index 1 and entry i >= 1 root index 2i, so an odd index i is i times entry (i - 1) / 2 throughout.
        static HugeVec<double> &table(bool imag, int t = 0) { static HugeVec<double> w[2][7]; return w[imag][t]; }
        static int tableId(int r, int q) { return q == 0 ? 0 : r == 3 ? q : 2 + q; }
        // The root of index i >= 1 from the half table (hr, hi): entry i / 2 at an even index, i times entry (i - 1) / 2 at an odd one.
        static void root(int i, const double *hr, const double *hi, double &wr, double &wi) {
            double a = hr[i >> 1], b = hi[i >> 1];
            bool odd = i & 1;
            wr = odd ? -b : a; wi = odd ? a : b;}
        // The root indices [1, 2n) of the r tables of chunks of n points (the levels B <= n, the last one being the 2n-th roots dot needs) as n entries each; chunk r - q mirrors chunk q.
        static void ensure(int n, int r) {
            for (int q = 0; 2 * q < r; ++q) {
                int t = tableId(r, q), tm = q ? tableId(r, r - q) : 0;
                HugeVec<double> &wr = table(false, t), &wi = table(true, t);
                int old = wr.n;
                if (old >= n) { continue; }
                wr.resize(n); wi.resize(n);
                if (q) { table(false, tm).resize(n); table(true, tm).resize(n); }
                double *mr = q ? table(false, tm).p : nullptr, *mi = q ? table(true, tm).p : nullptr;
                if (old == 0) {
                    long double a = std::numbers::pi_v<long double> * q / r;
                    wr.p[0] = double(std::sin(a)); wi.p[0] = -double(std::cos(a));
                    if (q) { mr[0] = wr.p[0]; mi[0] = -wi.p[0]; }}
                for (int lvl = 2 * max(old, 1); lvl < 2 * n; lvl *= 2) { level(wr.p + lvl / 2, wi.p + lvl / 2, lvl, r, q, mr ? mr + lvl / 2 : nullptr, mi ? mi + lvl / 2 : nullptr); }}}
        // The even entries of the 2^12-th roots in block order, exp(i pi bitrev_11(j) / 2^12) for j < 2^11, as double-doubles (a prefix serves every level g <= 12), grown on demand from long double trig.
        static double *coarse(int g) {
            static std::array<double, 4 << 11> c; static int have = 0;
            if (have >= 1 << (g - 1)) { return c.data(); }
            have = 1 << (g - 1);
            for (int j = 0, k = 0; j < have; ++j) {
                long double a = std::numbers::pi_v<long double> * k / (2 * have), x = std::cos(a), y = std::sin(a);
                c[j] = double(x); c[2048 + j] = double(x - c[j]); c[4096 + j] = double(y); c[6144 + j] = double(y - c[4096 + j]);
                int bit = have >> 1; while (k & bit) { k ^= bit; bit >>= 1; } k ^= bit;}
            return c.data();}
        // Level lvl >= 2 of chunk q of radix r, even entries b: exp(i pi (q + r bitrev(b)) / (r lvl)) as a coarse root times a fine one (the 2^h angles below pi / 2^g shifted by the chunk's
        // offset; long double trig split into double-doubles), multiplied in double-double and rounded once; (mr, mi) mirror chunk r - q as i conj in reverse (an odd entry is i times the even one before it).
        static void level(double *wr, double *wi, int lvl, int r, int q, double *mr, double *mi) {
            int bits = std::countr_zero(uint(lvl)), h = bits / 2, g = bits - h, cnt = 1 << (g - 1);
            const double *cr = coarse(g), *cl = cr + 2048, *ci = cr + 4096, *cil = cr + 6144;
            Scratch s(size_t(4) << h);
            double *fr = reinterpret_cast<double *>(s.p), *fl = fr + (1 << h), *fi = fl + (1 << h), *fil = fi + (1 << h);
            for (int j = 0; j < 1 << h; ++j) {
                long double a = std::numbers::pi_v<long double> * ((q + r * j) / static_cast<long double>(r * lvl)), x = std::cos(a), y = std::sin(a);
                fr[j] = double(x); fl[j] = double(x - fr[j]); fi[j] = double(y); fil[j] = double(y - fi[j]);}
            for (int blk = 0, kl = 0; blk < 1 << h; ++blk) {
                int at = blk * cnt, j = 0;
                double *outr = wr + at, *outi = wi + at, *mirr = mr ? mr + lvl / 2 - 1 - at : nullptr, *miri = mi ? mi + lvl / 2 - 1 - at : nullptr;
#if defined(__AVX2__) && defined(__FMA__)
                V ar = _mm256_set1_pd(fr[kl]), al = _mm256_set1_pd(fl[kl]), ai = _mm256_set1_pd(fi[kl]), ail = _mm256_set1_pd(fil[kl]), zero = _mm256_setzero_pd();
                auto dd = [](V xh, V xl, V yh, V yl, V &ph, V &pl) { ph = _mm256_mul_pd(xh, yh); pl = _mm256_fmsub_pd(xh, yh, ph); pl = _mm256_fmadd_pd(xh, yl, pl); pl = _mm256_fmadd_pd(xl, yh, pl); };
                auto sum = [](V x, V y, V xl, V yl) {
                    V t = _mm256_add_pd(x, y), bb = _mm256_sub_pd(t, x), e = _mm256_add_pd(_mm256_sub_pd(x, _mm256_sub_pd(t, bb)), _mm256_sub_pd(y, bb));
                    return _mm256_add_pd(t, _mm256_add_pd(e, _mm256_add_pd(xl, yl)));};
                for (; j + 4 <= cnt; j += 4) {
                    V br = ld(cr + j), bl = ld(cl + j), bi = ld(ci + j), bil = ld(cil + j), p1, e1, p2, e2;
                    dd(ar, al, br, bl, p1, e1); dd(ai, ail, bi, bil, p2, e2);
                    V re = sum(p1, _mm256_sub_pd(zero, p2), e1, _mm256_sub_pd(zero, e2));
                    dd(ar, al, bi, bil, p1, e1); dd(ai, ail, br, bl, p2, e2);
                    V im = sum(p1, p2, e1, e2);
                    st(outr + j, re); st(outi + j, im);
                    if (mr) { st(mirr - j - 3, rev(im)); st(miri - j - 3, rev(re)); }}
#endif
                long double xr = fr[kl] + static_cast<long double>(fl[kl]), xi = fi[kl] + static_cast<long double>(fil[kl]);
                for (; j < cnt; ++j) {
                    long double yr = cr[j] + static_cast<long double>(cl[j]), yi = ci[j] + static_cast<long double>(cil[j]);
                    outr[j] = double(xr * yr - xi * yi); outi[j] = double(xr * yi + xi * yr);
                    if (mr) { mirr[-j] = outi[j]; miri[-j] = outr[j]; }}
                int bit = (1 << h) >> 1; while (kl & bit) { kl ^= bit; bit >>= 1; } kl ^= bit;}
            if (q == 0) { wr[0] = 1; wi[0] = 0; }}
#if defined(__AVX2__) && defined(__FMA__)
        using V = __m256d;
        static V ld(const double *p) { return _mm256_loadu_pd(p); }
        static void st(double *p, V x) { _mm256_storeu_pd(p, x); }
        static V rev(V x) { return _mm256_permute4x64_pd(x, 0x1B); }
        static V swap128(V x) { return _mm256_permute2f128_pd(x, x, 0x01); }
        static void cmul(V ar, V ai, V br, V bi, V &rr, V &ri) { rr = _mm256_fmsub_pd(ar, br, _mm256_mul_pd(ai, bi)); ri = _mm256_fmadd_pd(ar, bi, _mm256_mul_pd(ai, br)); }
#endif
        // One radix-2 level of len pairs with the block root (wr, wi): forward (u, v) -> (u + w v, u - w v), inverse (p, q) -> (p + q, (p - q) conj(w)).
        static void pass2(double *re, double *im, int len, double wr, double wi, bool inverse) {
            int j = 0;
            if (inverse) { wi = -wi; }
#if defined(__AVX2__) && defined(__FMA__)
            V bwr = _mm256_set1_pd(wr), bwi = _mm256_set1_pd(wi);
            for (; j + 4 <= len; j += 4) {
                V ur = ld(re + j), ui = ld(im + j), xr = ld(re + j + len), xi = ld(im + j + len), pr, pi;
                if (inverse) {
                    cmul(_mm256_sub_pd(ur, xr), _mm256_sub_pd(ui, xi), bwr, bwi, pr, pi);
                    st(re + j, _mm256_add_pd(ur, xr)); st(im + j, _mm256_add_pd(ui, xi)); st(re + j + len, pr); st(im + j + len, pi);}
                else {
                    cmul(xr, xi, bwr, bwi, pr, pi);
                    st(re + j, _mm256_add_pd(ur, pr)); st(im + j, _mm256_add_pd(ui, pi)); st(re + j + len, _mm256_sub_pd(ur, pr)); st(im + j + len, _mm256_sub_pd(ui, pi));}}
#endif
            for (; j < len; ++j) {
                double ur = re[j], ui = im[j], xr = re[j + len], xi = im[j + len];
                if (inverse) {
                    double dr = ur - xr, di = ui - xi;
                    re[j] = ur + xr; im[j] = ui + xi; re[j + len] = dr * wr - di * wi; im[j + len] = dr * wi + di * wr;}
                else {
                    double vr = xr * wr - xi * wi, vi = xr * wi + xi * wr;
                    re[j] = ur + vr; im[j] = ui + vi; re[j + len] = ur - vr; im[j + len] = ui - vi;}}}
        // One radix-4 level over 4 len points with the block roots s = tw[i], t = tw[2i] (and i t); the inverse uses their conjugates in reverse.
        static void pass4(double *re, double *im, int len, int i, bool inverse, const double *twr, const double *twi) {
            double sr, si, tr = twr[i], ti = twi[i];
            root(i, twr, twi, sr, si);
            if (inverse) { si = -si; ti = -ti; }
            double *r0 = re, *r1 = re + len, *r2 = re + 2 * len, *r3 = re + 3 * len, *i0 = im, *i1 = im + len, *i2 = im + 2 * len, *i3 = im + 3 * len;
            int j = 0;
#if defined(__AVX2__) && defined(__FMA__)
            V vsr = _mm256_set1_pd(sr), vsi = _mm256_set1_pd(si), vtr = _mm256_set1_pd(tr), vti = _mm256_set1_pd(ti);
            for (; j + 4 <= len; j += 4) {
                V a0r = ld(r0 + j), a0i = ld(i0 + j), a1r = ld(r1 + j), a1i = ld(i1 + j), a2r = ld(r2 + j), a2i = ld(i2 + j), a3r = ld(r3 + j), a3i = ld(i3 + j);
                if (inverse) {
                    V p0r = _mm256_add_pd(a0r, a1r), p0i = _mm256_add_pd(a0i, a1i), q0r = _mm256_add_pd(a2r, a3r), q0i = _mm256_add_pd(a2i, a3i), p1r, p1i, q1r, q1i;
                    cmul(_mm256_sub_pd(a0r, a1r), _mm256_sub_pd(a0i, a1i), vtr, vti, p1r, p1i);
                    cmul(_mm256_sub_pd(a2i, a3i), _mm256_sub_pd(a3r, a2r), vtr, vti, q1r, q1i);
                    V d2r, d2i, d3r, d3i;
                    cmul(_mm256_sub_pd(p0r, q0r), _mm256_sub_pd(p0i, q0i), vsr, vsi, d2r, d2i);
                    cmul(_mm256_sub_pd(p1r, q1r), _mm256_sub_pd(p1i, q1i), vsr, vsi, d3r, d3i);
                    st(r0 + j, _mm256_add_pd(p0r, q0r)); st(i0 + j, _mm256_add_pd(p0i, q0i)); st(r1 + j, _mm256_add_pd(p1r, q1r)); st(i1 + j, _mm256_add_pd(p1i, q1i));
                    st(r2 + j, d2r); st(i2 + j, d2i); st(r3 + j, d3r); st(i3 + j, d3i);}
                else {
                    V s2r, s2i, s3r, s3i;
                    cmul(a2r, a2i, vsr, vsi, s2r, s2i); cmul(a3r, a3i, vsr, vsi, s3r, s3i);
                    V p0r = _mm256_add_pd(a0r, s2r), p0i = _mm256_add_pd(a0i, s2i), q0r = _mm256_sub_pd(a0r, s2r), q0i = _mm256_sub_pd(a0i, s2i);
                    V p1r, p1i, q1r, q1i;
                    cmul(_mm256_add_pd(a1r, s3r), _mm256_add_pd(a1i, s3i), vtr, vti, p1r, p1i);
                    cmul(_mm256_sub_pd(a1r, s3r), _mm256_sub_pd(a1i, s3i), vtr, vti, q1r, q1i);
                    st(r0 + j, _mm256_add_pd(p0r, p1r)); st(i0 + j, _mm256_add_pd(p0i, p1i)); st(r1 + j, _mm256_sub_pd(p0r, p1r)); st(i1 + j, _mm256_sub_pd(p0i, p1i));
                    st(r2 + j, _mm256_sub_pd(q0r, q1i)); st(i2 + j, _mm256_add_pd(q0i, q1r)); st(r3 + j, _mm256_add_pd(q0r, q1i)); st(i3 + j, _mm256_sub_pd(q0i, q1r));}}
#endif
            for (; j < len; ++j) {
                double a0r = r0[j], a0i = i0[j], a1r = r1[j], a1i = i1[j], a2r = r2[j], a2i = i2[j], a3r = r3[j], a3i = i3[j];
                if (inverse) {
                    double p0r = a0r + a1r, p0i = a0i + a1i, dr = a0r - a1r, di = a0i - a1i, p1r = dr * tr - di * ti, p1i = dr * ti + di * tr;
                    double q0r = a2r + a3r, q0i = a2i + a3i, er = a2i - a3i, ei = a3r - a2r, q1r = er * tr - ei * ti, q1i = er * ti + ei * tr;
                    double d2r = p0r - q0r, d2i = p0i - q0i, d3r = p1r - q1r, d3i = p1i - q1i;
                    r0[j] = p0r + q0r; i0[j] = p0i + q0i; r1[j] = p1r + q1r; i1[j] = p1i + q1i;
                    r2[j] = d2r * sr - d2i * si; i2[j] = d2r * si + d2i * sr; r3[j] = d3r * sr - d3i * si; i3[j] = d3r * si + d3i * sr;}
                else {
                    double s2r = a2r * sr - a2i * si, s2i = a2r * si + a2i * sr, s3r = a3r * sr - a3i * si, s3i = a3r * si + a3i * sr;
                    double p0r = a0r + s2r, p0i = a0i + s2i, q0r = a0r - s2r, q0i = a0i - s2i, ur = a1r + s3r, ui = a1i + s3i, vr = a1r - s3r, vi = a1i - s3i;
                    double p1r = ur * tr - ui * ti, p1i = ur * ti + ui * tr, q1r = vr * tr - vi * ti, q1i = vr * ti + vi * tr;
                    r0[j] = p0r + p1r; i0[j] = p0i + p1i; r1[j] = p0r - p1r; i1[j] = p0i - p1i;
                    r2[j] = q0r - q1i; i2[j] = q0i + q1r; r3[j] = q0r + q1i; i3[j] = q0i - q1r;}}}
        // The forward top level of chunk 0 (roots 1) when the upper two quarters are zero: pass4 with s2 = s3 = 0 and t = 1, so p0 = q0 = a0 and p1 = q1 = a1.
        static void pass4Top(double *re, double *im, int len) {
            double *r0 = re, *r1 = re + len, *r2 = re + 2 * len, *r3 = re + 3 * len, *i0 = im, *i1 = im + len, *i2 = im + 2 * len, *i3 = im + 3 * len;
            int j = 0;
#if defined(__AVX2__) && defined(__FMA__)
            for (; j + 4 <= len; j += 4) {
                V a0r = ld(r0 + j), a0i = ld(i0 + j), a1r = ld(r1 + j), a1i = ld(i1 + j);
                st(r0 + j, _mm256_add_pd(a0r, a1r)); st(i0 + j, _mm256_add_pd(a0i, a1i)); st(r1 + j, _mm256_sub_pd(a0r, a1r)); st(i1 + j, _mm256_sub_pd(a0i, a1i));
                st(r2 + j, _mm256_sub_pd(a0r, a1i)); st(i2 + j, _mm256_add_pd(a0i, a1r)); st(r3 + j, _mm256_add_pd(a0r, a1i)); st(i3 + j, _mm256_sub_pd(a0i, a1r));}
#endif
            for (; j < len; ++j) {
                double a0r = r0[j], a0i = i0[j], a1r = r1[j], a1i = i1[j];
                r0[j] = a0r + a1r; i0[j] = a0i + a1i; r1[j] = a0r - a1r; i1[j] = a0i - a1i;
                r2[j] = a0r - a1i; i2[j] = a0i + a1r; r3[j] = a0r + a1i; i3[j] = a0i - a1r;}}
        // The last three levels of one block of eight points (block root index i): radix-4 over pairs, then the four pairs with the roots 4i + q; inlined by force,
        // since GCC 16 leaves the AVX2 form out of line (Docs/07-infint.md, Benchmarks).
        [[gnu::always_inline]] static void tail8(double *re, double *im, int i, bool inverse, const double *twr, const double *twi) {
#if defined(__AVX2__) && defined(__FMA__)
            double sg = inverse ? -1.0 : 1.0, s0r, s0i;
            root(i, twr, twi, s0r, s0i);
            V sr = _mm256_set1_pd(s0r), si = _mm256_set1_pd(sg * s0i), tr = _mm256_setr_pd(1, 1, twr[i], twr[i]), ti = _mm256_setr_pd(0, 0, sg * twi[i], sg * twi[i]);
            __m128d lr = _mm_loadu_pd(twr + 2 * i), li = _mm_loadu_pd(twi + 2 * i);   // the even roots 4i and 4i + 2 in the order (0, 2, 1, 3); 4i + 1 and 4i + 3 are i times them
            V qr = _mm256_insertf128_pd(_mm256_castpd128_pd256(lr), _mm_sub_pd(_mm_setzero_pd(), li), 1), qi = _mm256_mul_pd(_mm256_set1_pd(sg), _mm256_insertf128_pd(_mm256_castpd128_pd256(li), lr, 1));
            V hi = _mm256_setr_pd(1, 1, -1, -1), x0r = ld(re), x0i = ld(im), x1r = ld(re + 4), x1i = ld(im + 4);
            if (inverse) {
                V er = _mm256_unpacklo_pd(x0r, x1r), ei = _mm256_unpacklo_pd(x0i, x1i), fr = _mm256_unpackhi_pd(x0r, x1r), fi = _mm256_unpackhi_pd(x0i, x1i), dr, di;
                cmul(_mm256_sub_pd(er, fr), _mm256_sub_pd(ei, fi), qr, qi, dr, di);
                V gr = _mm256_add_pd(er, fr), gi = _mm256_add_pd(ei, fi);
                x0r = _mm256_unpacklo_pd(gr, dr); x0i = _mm256_unpacklo_pd(gi, di); x1r = _mm256_unpackhi_pd(gr, dr); x1i = _mm256_unpackhi_pd(gi, di);
                V y0r = swap128(x0r), y0i = swap128(x0i), y1r = swap128(x1r), y1i = swap128(x1i), pr, pi, qqr, qqi, ar, ai;
                cmul(_mm256_fmadd_pd(x0r, hi, y0r), _mm256_fmadd_pd(x0i, hi, y0i), tr, ti, pr, pi);
                V cr = _mm256_blend_pd(_mm256_add_pd(x1r, y1r), _mm256_sub_pd(y1i, x1i), 0xC), ci = _mm256_blend_pd(_mm256_add_pd(x1i, y1i), _mm256_sub_pd(x1r, y1r), 0xC);
                cmul(cr, ci, tr, ti, qqr, qqi);
                cmul(_mm256_sub_pd(pr, qqr), _mm256_sub_pd(pi, qqi), sr, si, ar, ai);
                st(re, _mm256_add_pd(pr, qqr)); st(im, _mm256_add_pd(pi, qqi)); st(re + 4, ar); st(im + 4, ai);
                return;}
            V s1r, s1i, tpr, tpi, tqr, tqi;
            cmul(x1r, x1i, sr, si, s1r, s1i);
            cmul(_mm256_add_pd(x0r, s1r), _mm256_add_pd(x0i, s1i), tr, ti, tpr, tpi); cmul(_mm256_sub_pd(x0r, s1r), _mm256_sub_pd(x0i, s1i), tr, ti, tqr, tqi);
            V ypr = swap128(tpr), ypi = swap128(tpi), yqr = swap128(tqr), yqi = swap128(tqi), nhi = _mm256_setr_pd(-1, -1, 1, 1);
            x0r = _mm256_fmadd_pd(tpr, hi, ypr); x0i = _mm256_fmadd_pd(tpi, hi, ypi);
            x1r = _mm256_fmadd_pd(_mm256_blend_pd(yqi, tqi, 0xC), nhi, _mm256_blend_pd(tqr, yqr, 0xC)); x1i = _mm256_fmadd_pd(_mm256_blend_pd(yqr, tqr, 0xC), hi, _mm256_blend_pd(tqi, yqi, 0xC));
            V er = _mm256_unpacklo_pd(x0r, x1r), ei = _mm256_unpacklo_pd(x0i, x1i), fr = _mm256_unpackhi_pd(x0r, x1r), fi = _mm256_unpackhi_pd(x0i, x1i), wr, wi;
            cmul(fr, fi, qr, qi, wr, wi);
            V ar = _mm256_add_pd(er, wr), ai = _mm256_add_pd(ei, wi), br = _mm256_sub_pd(er, wr), bi = _mm256_sub_pd(ei, wi);
            st(re, _mm256_unpacklo_pd(ar, br)); st(im, _mm256_unpacklo_pd(ai, bi)); st(re + 4, _mm256_unpackhi_pd(ar, br)); st(im + 4, _mm256_unpackhi_pd(ai, bi));
            return;
#endif
            // The last level on the pairs (2q, 2q + 1) with the roots 4i + q: entry 2i + q / 2, times i at odd q, which the butterfly absorbs.
            auto last = [&](int q) {
                double ur = twr[2 * i + q / 2], ui = inverse ? -twi[2 * i + q / 2] : twi[2 * i + q / 2], *x = re + 2 * q, *y = im + 2 * q;
                double dr = inverse ? x[0] - x[1] : x[1], di = inverse ? y[0] - y[1] : y[1], pr = dr * ur - di * ui, pi = dr * ui + di * ur;
                if (inverse) { x[0] += x[1]; y[0] += y[1]; x[1] = q & 1 ? pi : pr; y[1] = q & 1 ? -pr : pi; return; }
                double vr = q & 1 ? -pi : pr, vi = q & 1 ? pr : pi;
                x[1] = x[0] - vr; y[1] = y[0] - vi; x[0] += vr; y[0] += vi;};
            if (inverse) { last(0); last(1); last(2); last(3); pass4(re, im, 2, i, true, twr, twi); return; }
            pass4(re, im, 2, i, false, twr, twi);
            last(0); last(1); last(2); last(3);}
        // Radix-3 and radix-5 DFTs of one column (x_q <- sum_p w^(p q) x_p, w = exp(2 i pi / r)) on scalars or vectors; s and sg carry the sign of the sines (-1 inverts).
        template<typename T> static void col3(T &x0r, T &x0i, T &x1r, T &x1i, T &x2r, T &x2i, double s) {
            T ar = x1r + x2r, ai = x1i + x2i, dr = (x1r - x2r) * s, di = (x1i - x2i) * s, mr = x0r - 0.5 * ar, mi = x0i - 0.5 * ai;
            x0r = x0r + ar; x0i = x0i + ai; x1r = mr - di; x1i = mi + dr; x2r = mr + di; x2i = mi - dr;}
        template<typename T> static void col5(T &x0r, T &x0i, T &x1r, T &x1i, T &x2r, T &x2i, T &x3r, T &x3i, T &x4r, T &x4i, double sg) {
            const double c1 = 0.30901699437494742410, c2 = -0.80901699437494742410, s1 = sg * 0.95105651629515357212, s2 = sg * 0.58778525229247312917;
            T a1r = x1r + x4r, a1i = x1i + x4i, a2r = x2r + x3r, a2i = x2i + x3i, d1r = x1r - x4r, d1i = x1i - x4i, d2r = x2r - x3r, d2i = x2i - x3i;
            T m1r = x0r + c1 * a1r + c2 * a2r, m1i = x0i + c1 * a1i + c2 * a2i, m2r = x0r + c2 * a1r + c1 * a2r, m2i = x0i + c2 * a1i + c1 * a2i;
            T t1r = s1 * d1r + s2 * d2r, t1i = s1 * d1i + s2 * d2i, t2r = s2 * d1r - s1 * d2r, t2i = s2 * d1i - s1 * d2i;
            x0r = x0r + a1r + a2r; x0i = x0i + a1i + a2i;
            x1r = m1r - t1i; x1i = m1i + t1r; x4r = m1r + t1i; x4i = m1i - t1r; x2r = m2r - t2i; x2i = m2i + t2r; x3r = m2r + t2i; x3i = m2i - t2r;}
        // The radix-r column stage over the r chunks of len points (r = 3 or 5), conjugate roots when inverse.
        static void column(double *re, double *im, int len, int r, bool inverse) {
            double sg = inverse ? -1.0 : 1.0, s3 = sg * 0.86602540378443864676;
            int j = 0;
#if defined(__AVX2__) && defined(__FMA__)
            for (; j + 4 <= len; j += 4) {
                V x[10];
                for (int q = 0; q < r; ++q) { x[2 * q] = ld(re + q * len + j); x[2 * q + 1] = ld(im + q * len + j); }
                if (r == 3) { col3(x[0], x[1], x[2], x[3], x[4], x[5], s3); } else { col5(x[0], x[1], x[2], x[3], x[4], x[5], x[6], x[7], x[8], x[9], sg); }
                for (int q = 0; q < r; ++q) { st(re + q * len + j, x[2 * q]); st(im + q * len + j, x[2 * q + 1]); }}
#endif
            for (; j < len; ++j) {
                double *r1 = re + len + j, *i1 = im + len + j, *r2 = re + 2 * len + j, *i2 = im + 2 * len + j;
                if (r == 3) { col3(re[j], im[j], *r1, *i1, *r2, *i2, s3); }
                else { col5(re[j], im[j], *r1, *i1, *r2, *i2, re[3 * len + j], im[3 * len + j], re[4 * len + j], im[4 * len + j], sg); }}}
        // Forward to block order (inverse: back) with the roots (twr, twi): depth-first radix-4 down to a leaf of 2^11 or 2^10 points by the parity of the levels
        // above, then the level loop over the leaf; n >= 8, i = the block root index; zh: the forward top level of chunk 0 over zero upper quarters (n > FFT_LEAF).
        static void transform(double *re, double *im, int n, bool inverse, const double *twr, const double *twi, int i = 1, bool zh = false) {
            int lz = std::countr_zero(uint(n)), leaf = (lz - std::countr_zero(uint(FFT_LEAF))) & 1 ? FFT_LEAF / 2 : FFT_LEAF;
            if (n > leaf) {
                int len = n / 4;
                if (!inverse) { if (zh) { pass4Top(re, im, len); } else { pass4(re, im, len, i, false, twr, twi); } }
                for (int q = 0; q < 4; ++q) { transform(re + q * len, im + q * len, len, inverse, twr, twi, 4 * i + q); }
                if (inverse) { pass4(re, im, len, i, true, twr, twi); }
                return;}
            int top = n, base = i;
            if (lz % 2 == 0) { top = n / 2; base = 2 * i; }
            double wr = 0, wi = 0;
            if (top < n) { root(i, twr, twi, wr, wi); }
            if (inverse) {
                for (int b = 0; b < n / 8; ++b) { tail8(re + 8 * b, im + 8 * b, base * (top / 8) + b, true, twr, twi); }
                for (int size = 32; size <= top; size *= 4) { for (int b = 0; b < n / size; ++b) { pass4(re + b * size, im + b * size, size / 4, base * (top / size) + b, true, twr, twi); } }
                if (top < n) { pass2(re, im, n / 2, wr, wi, true); }
                return;}
            if (top < n) { pass2(re, im, n / 2, wr, wi, false); }
            for (int size = top; size > 8; size /= 4) { for (int b = 0; b < n / size; ++b) { pass4(re + b * size, im + b * size, size / 4, base * (top / size) + b, false, twr, twi); } }
            for (int b = 0; b < n / 8; ++b) { tail8(re + 8 * b, im + 8 * b, base * (top / 8) + b, false, twr, twi); }}
        // The convolution step of the conjugate positions p and q (frequencies k and M - k) with the 2M-th root w of k: Z'_p and Z'_q of the product of the packed real sequences.
        static void one(double *xr, double *xi, const double *yr, const double *yi, int p, int q, double wr, double wi) {
            double er = xr[p] + xr[q], ei = xi[p] - xi[q], o_r = xi[p] + xi[q], o_i = xr[q] - xr[p];
            double ror = wr * o_r - wi * o_i, roi = wr * o_i + wi * o_r;
            double xpr = er + ror, xpi = ei + roi, xmr = er - ror, xmi = ei - roi, ypr = xpr, ypi = xpi, ymr = xmr, ymi = xmi;
            if (yr != xr) {
                double fr = yr[p] + yr[q], fi = yi[p] - yi[q], g_r = yi[p] + yi[q], g_i = yr[q] - yr[p];
                double rgr = wr * g_r - wi * g_i, rgi = wr * g_i + wi * g_r;
                ypr = fr + rgr; ypi = fi + rgi; ymr = fr - rgr; ymi = fi - rgi;}
            double cpr = xpr * ypr - xpi * ypi, cpi = xpr * ypi + xpi * ypr, cmr = xmr * ymr - xmi * ymi, cmi = xmr * ymi + xmi * ymr;
            double epr = cpr + cmr, epi = cpi + cmi, ddr = cpr - cmr, ddi = cpi - cmi;
            double opr = ddr * wr + ddi * wi, opi = ddi * wr - ddr * wi;
            xr[p] = epr - opi; xi[p] = epi + opr; xr[q] = epr + opi; xi[q] = opr - epi;}
        // The len pairs (p + j, q - j) with the roots of index base + j, base even, from the half table (hr, hi) at base / 2: the even entries, i times the one before at odd j.
        static void pairs(double *xr, double *xi, const double *yr, const double *yi, int p, int q, int len, const double *hr, const double *hi) {
            int j = 0;
#if defined(__AVX2__) && defined(__FMA__)
            V neg = _mm256_set1_pd(-1.0), flip = _mm256_setr_pd(0.0, -0.0, 0.0, -0.0);
            for (; j + 4 <= len; j += 4, p += 4, q -= 4) {
                V hv = _mm256_insertf128_pd(_mm256_castpd128_pd256(_mm_loadu_pd(hr + j / 2)), _mm_loadu_pd(hi + j / 2), 1);
                V vwr = _mm256_xor_pd(_mm256_permute4x64_pd(hv, 0xD8), flip), vwi = _mm256_permute4x64_pd(hv, 0x72);
                V xpr0 = ld(xr + p), xpi0 = ld(xi + p), xqr0 = rev(ld(xr + q - 3)), xqi0 = rev(ld(xi + q - 3));
                V er = _mm256_add_pd(xpr0, xqr0), ei = _mm256_sub_pd(xpi0, xqi0), o_r = _mm256_add_pd(xpi0, xqi0), o_i = _mm256_sub_pd(xqr0, xpr0), ror, roi;
                cmul(o_r, o_i, vwr, vwi, ror, roi);
                V xpr = _mm256_add_pd(er, ror), xpi = _mm256_add_pd(ei, roi), xmr = _mm256_sub_pd(er, ror), xmi = _mm256_sub_pd(ei, roi), ypr = xpr, ypi = xpi, ymr = xmr, ymi = xmi;
                if (yr != xr) {
                    V ypr0 = ld(yr + p), ypi0 = ld(yi + p), yqr0 = rev(ld(yr + q - 3)), yqi0 = rev(ld(yi + q - 3));
                    V fr = _mm256_add_pd(ypr0, yqr0), fi = _mm256_sub_pd(ypi0, yqi0), g_r = _mm256_add_pd(ypi0, yqi0), g_i = _mm256_sub_pd(yqr0, ypr0), rgr, rgi;
                    cmul(g_r, g_i, vwr, vwi, rgr, rgi);
                    ypr = _mm256_add_pd(fr, rgr); ypi = _mm256_add_pd(fi, rgi); ymr = _mm256_sub_pd(fr, rgr); ymi = _mm256_sub_pd(fi, rgi);}
                V cpr, cpi, cmr, cmi, opr, opi;
                cmul(xpr, xpi, ypr, ypi, cpr, cpi); cmul(xmr, xmi, ymr, ymi, cmr, cmi);
                V epr = _mm256_add_pd(cpr, cmr), epi = _mm256_add_pd(cpi, cmi);
                cmul(_mm256_sub_pd(cpr, cmr), _mm256_sub_pd(cpi, cmi), vwr, _mm256_mul_pd(vwi, neg), opr, opi);
                st(xr + p, _mm256_sub_pd(epr, opi)); st(xi + p, _mm256_add_pd(epi, opr));
                st(xr + q - 3, rev(_mm256_add_pd(epr, opi))); st(xi + q - 3, rev(_mm256_sub_pd(opr, epi)));}
#endif
            for (; j + 2 <= len; j += 2, p += 2, q -= 2) { one(xr, xi, yr, yi, p, q, hr[j >> 1], hi[j >> 1]); one(xr, xi, yr, yi, p + 1, q - 1, -hi[j >> 1], hr[j >> 1]); }
            if (j < len) { one(xr, xi, yr, yi, p, q, hr[j >> 1], hi[j >> 1]); }}
        // Packed real convolution step on the block-ordered spectra of r chunks of n points: x <- 8 Z' of the product of the real sequences packed in x and y (y may be x);
        // chunk 0 pairs p in [h, 3h/2) with 3h - 1 - p, chunk q mirrors chunk r - q.
        static void dot(double *xr, double *xi, const double *yr, const double *yi, int n, int r) {
            const double *wr = table(false).p + n / 2, *wi = table(true).p + n / 2;
            one(xr, xi, yr, yi, 0, 0, 1.0, 0.0); one(xr, xi, yr, yi, 1, 1, 0.0, 1.0);
            for (int h = 2; h < n; h *= 2) { pairs(xr, xi, yr, yi, h, 2 * h - 1, h / 2, wr + h / 2, wi + h / 2); }
            for (int q = 1; 2 * q < r; ++q) { pairs(xr, xi, yr, yi, q * n, (r - q + 1) * n - 1, n, table(false, tableId(r, q)).p + n / 2, table(true, tableId(r, q)).p + n / 2); }}
    };

    // T: O(1), M: O(1); Phi^2 2^(4k - 4) of a plan of r 2^l points with k-bit pieces, the power of two built from its bits (exact): nx and ny pieces round exactly when nx ny times it is at most 0.2401.
    inline double fftScale(int l, int r, int k) { double phi = FFT_PHI[size_t(r)][size_t(l)]; return phi * phi * std::bit_cast<double>(ulng(1019 + 4 * k) << 52); }
    // T: O(1) (at most 22 * 3 * 13 candidates), M: O(1); plan of an n-word by m-word product: the smallest r 2^lg-point FFT (r in {1, 3, 5}) and the widest k-bit pieces that the bound admits (sqrt(nx ny) 2^(2k - 2) Phi <= 0.49
    // for the piece counts nx, ny), covering the n + m words of the product or, cyclic, want >= max(n, m) words of residue; lg = 0 when none fits.
    inline FftPlan fftPlan(int n, int m, int want, bool cyclic) {
        assert(n >= 1 && m >= 1 && (!cyclic || want >= max(n, m)));
        int lo = cyclic ? 5 : FFT_MIN_LOG;
        for (int lg = max(lo, std::bit_width(ulng(cyclic ? want : lng(n) + m)) - 1); lg <= FFT_MAX_LOG; ++lg) {   // below, 3 2^lg points hold fewer than 64 / 20 pieces per word
            for (int r : {1, 5, 3}) {
                int l = lg - (r == 5 ? 2 : r == 3 ? 1 : 0);
                if (l < lo) { continue; }
                lng pts = lng(2 * r) << l;
                for (int k = FFT_MAX_K; k >= FFT_MIN_K; --k) {
                    lng nx = (64LL * n + k - 1) / k + 1, ny = (64LL * m + k - 1) / k + 1;
                    if (double(nx) * double(ny) * fftScale(l, r, k) > 0.2401) { continue; }
                    if (cyclic ? k * pts < 64LL * want : nx + ny - 1 > pts) { break; }
                    return {l, r, k, cyclic ? int(k * pts / 64) : n + m};}}}
        return {0, 0, 0, 0};}
    // T: O(n), M: O(1); balanced k-bit pieces x_j = d_j + b_(j-1) - 2^k b_j of the digits d_j of a, b_j = [d_j >= 2^(k-1)] (so |x_j| <= 2^(k-1) without a carry chain) and the
    // top piece b_last, even pieces into re and odd into im (n2 each, the rest zero up to n2, or up to n2 / 2 when lower and the pieces fit there; a top piece at 2 n2 folds into x_0); returns the piece count.
    inline int fftSplit(double *re, double *im, int n2, const W *a, int n, int k, bool lower) {
        W mask = (W(1) << k) - 1, half = W(1) << (k - 1);
        int pieces = int((64LL * n + k - 1) / k), j = 0;
        lng bprev = 0;
#ifdef __AVX2__
        // Eight pieces per step, the even ones in one vector and the odd ones in another; each lane gathers its digit from the two words it spans (all within the four loaded)
        __m256i lane = _mm256_setr_epi64x(0, 2 * k, 4 * k, 6 * k), vk = _mm256_set1_epi64x(k), vmask = _mm256_set1_epi64x(lng(mask)), vhalf = _mm256_set1_epi64x(lng(half) - 1);
        __m256i kbit = _mm256_set1_epi64x(lng(1) << k), one = _mm256_set1_epi64x(1), two = _mm256_set1_epi32(2), sixtyfour = _mm256_set1_epi64x(64), magic = _mm256_set1_epi64x(0x4338000000000000LL);
        __m256d dmagic = _mm256_set1_pd(0x1.8p52);
        auto digits = [&](__m256i sv, __m256i words) {
            __m256i idx = _mm256_srli_epi64(sv, 6), sh = _mm256_and_si256(sv, _mm256_set1_epi64x(63));
            __m256i idx2 = _mm256_add_epi32(_mm256_slli_epi32(_mm256_shuffle_epi32(idx, 0xA0), 1), _mm256_setr_epi32(0, 1, 0, 1, 0, 1, 0, 1));
            __m256i lo = _mm256_permutevar8x32_epi32(words, idx2), hi = _mm256_permutevar8x32_epi32(words, _mm256_add_epi32(idx2, two));
            return _mm256_and_si256(_mm256_or_si256(_mm256_srlv_epi64(lo, sh), _mm256_sllv_epi64(hi, _mm256_sub_epi64(sixtyfour, sh))), vmask);};
        auto toDouble = [&](__m256i v) { return _mm256_sub_pd(_mm256_castsi256_pd(_mm256_add_epi64(v, magic)), dmagic); };
        for (; j + 8 <= pieces && (lng(k) * j >> 6) + 4 <= n; j += 8) {
            lng o = lng(k) * j; int w0 = int(o >> 6);
            __m256i sv = _mm256_add_epi64(_mm256_set1_epi64x(o - 64 * lng(w0)), lane), words = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(a + w0));
            __m256i de = digits(sv, words), dodd = digits(_mm256_add_epi64(sv, vk), words), be = _mm256_cmpgt_epi64(de, vhalf), bo = _mm256_cmpgt_epi64(dodd, vhalf);
            __m256i bup = _mm256_blend_epi32(_mm256_permute4x64_epi64(bo, 0x90), _mm256_set1_epi64x(-bprev), 0x03);
            __m256i ve = _mm256_sub_epi64(_mm256_add_epi64(de, _mm256_and_si256(bup, one)), _mm256_and_si256(be, kbit));
            __m256i vo = _mm256_sub_epi64(_mm256_add_epi64(dodd, _mm256_and_si256(be, one)), _mm256_and_si256(bo, kbit));
            _mm256_storeu_pd(re + (j >> 1), toDouble(ve)); _mm256_storeu_pd(im + (j >> 1), toDouble(vo));
            bprev = -lng(_mm256_extract_epi64(bo, 3));}
#endif
        for (; j < pieces; ++j) {
            lng o = lng(k) * j; int w = int(o >> 6), s = int(o & 63);
            W d = (a[w] >> s) | (((w + 1 < n ? a[w + 1] : 0) << 1) << (63 - s)), b = (d & mask) >= half;
            (j & 1 ? im : re)[j >> 1] = double(lng(d & mask) + bprev - lng(b << k));
            bprev = lng(b);}
        if (j == 2 * n2) { re[0] += double(bprev); }
        else { (j & 1 ? im : re)[j >> 1] = double(bprev); ++j; }
        int fill = lower && j <= n2 ? n2 / 2 : n2;   // the transform's top level overwrites the zero upper half
        std::fill(re + (j + 1) / 2, re + fill, 0.0); std::fill(im + j / 2, im + fill, 0.0);
        return j;}
    // T: O(len + pieces), M: O(1); words of the sum of the rounded coefficients c_j 2^(k j): the len words of an exact product (the pieces above them cancel), or the fold of all pieces of a cyclic residue.
    inline void fftMerge(W *r, int len, const double *re, const double *im, int pieces, int k, double scale, bool cyclic) {
        int last = cyclic ? pieces : min(pieces, int((64LL * len + k - 1) / k)), w = 0, s = 0, j = 0;
        W mask = (W(1) << k) - 1, buf = 0; lng carry = 0;
        // c_j + carry as a k-bit digit and the next carry, the digits packed from bit s of word w; |c_j| < 2^51, so the bits of c_j + 1.5 2^52 are those of 1.5 2^52 plus the rounded value
        auto put = [&](lng c) {
            c += carry; W d = W(c) & mask; carry = c >> k;
            buf |= d << s;
            if ((s += k) >= 64) { r[w++] = buf; s -= 64; buf = s ? d >> (k - s) : 0; }};
        auto piece = [&](double v) { return std::bit_cast<lng>(v * scale + 0x1.8p52) - 0x4338000000000000LL; };
#ifdef __AVX2__
        __m256d vs = _mm256_set1_pd(scale), magic = _mm256_set1_pd(0x1.8p52); __m256i bits = _mm256_set1_epi64x(0x4338000000000000LL);
        for (; j + 8 <= last; j += 8) {
            lng e[4], o[4];
            _mm256_storeu_si256(reinterpret_cast<__m256i *>(e), _mm256_sub_epi64(_mm256_castpd_si256(_mm256_add_pd(_mm256_mul_pd(_mm256_loadu_pd(re + j / 2), vs), magic)), bits));
            _mm256_storeu_si256(reinterpret_cast<__m256i *>(o), _mm256_sub_epi64(_mm256_castpd_si256(_mm256_add_pd(_mm256_mul_pd(_mm256_loadu_pd(im + j / 2), vs), magic)), bits));
            for (int q = 0; q < 4; ++q) { put(e[q]); put(o[q]); }}
#endif
        for (; j + 1 < last; j += 2) { put(piece(re[j >> 1])); put(piece(im[j >> 1])); }
        if (last & 1) { put(piece(re[last >> 1])); }
        lll t = lll(buf) + (lll(carry) << s);
        while (w < len) { r[w++] = W(t); t >>= 64; }
        if (!cyclic) { return; }
        lng top = lng(t);   // the cyclic pieces end at word len, so t is the carry alone
        if (top >= 0) { for (W c = addWord(r, len, W(top)); c; c = addWord(r, len, c)) {} }
        else if (subWord(r, len, W(-top))) { subWord(r, len, 1); }}
    // T: O(1), M: O(N) for the largest plan; the two process-wide piece buffers of the transient operands.
    inline HugeVec<double> &fftBuf(bool second) { static HugeVec<double> x, y; return second ? y : x; }
    // T: O(N * log(N)) for the N pieces of the plan, M: O(1); the forward transform of a (n words) under p into re and im (r 2^lg doubles each, caller-owned); returns the piece count.
    inline int fftForward(double *re, double *im, const FftPlan &p, const W *a, int n) {
        int len = 1 << p.lg;
        Fft::ensure(len, p.r);
        bool lower = p.r == 1 && len > FFT_LEAF;
        int pieces = fftSplit(re, im, p.r * len, a, n, p.k, lower);
        if (p.r > 1) { Fft::column(re, im, len, p.r, false); }
        for (int q = 0; q < p.r; ++q) { int t = Fft::tableId(p.r, q); Fft::transform(re + q * len, im + q * len, len, false, Fft::table(false, t).p, Fft::table(true, t).p, 1, lower && pieces <= len); }
        return pieces;}
    // T: O(N * log(N)), M: O(1); r (len words) from the spectra x (destroyed) and y: the exact product of pieces = nx + ny - 1 coefficients, or, cyclic, a representative in [0, B^len) of it mod (B^len - 1).
    inline void fftProduct(W *r, int len, const FftPlan &p, double *xr, double *xi, const double *yr, const double *yi, int pieces, bool cyclic) {
        int n = 1 << p.lg;
        Fft::dot(xr, xi, yr, yi, n, p.r);
        for (int q = 0; q < p.r; ++q) { int t = Fft::tableId(p.r, q); Fft::transform(xr + q * n, xi + q * n, n, true, Fft::table(false, t).p, Fft::table(true, t).p); }
        if (p.r > 1) { Fft::column(xr, xi, n, p.r, true); }
        fftMerge(r, len, xr, xi, pieces, p.k, std::ldexp(1.0, -(p.lg + 3)) / p.r, cyclic);}
    // T: O(N * log(N)) for the N pieces of the plan, M: O(N); r = a * b (n + m words) or, cyclic, p.len words holding a representative in [0, B^len) of a * b mod (B^len - 1).
    inline void fftRun(W *r, const FftPlan &p, const W *a, int n, const W *b, int m, bool cyclic) {
        int n2 = p.r << p.lg;
        bool same = a == b && n == m;
        HugeVec<double> &bx = fftBuf(false), &by = fftBuf(true);
        bx.resize(2 * n2);
        if (!same) { by.resize(2 * n2); }
        double *xr = bx.p, *xi = xr + n2, *yr = same ? xr : by.p, *yi = yr + n2;
        int nx = fftForward(xr, xi, p, a, n), ny = same ? nx : fftForward(yr, yi, p, b, m);
        fftProduct(r, p.len, p, xr, xi, yr, yi, cyclic ? 2 * n2 : nx + ny - 1, cyclic);}
    // S: O(N * log(N)) for the plan's N pieces (take), U: NA, Q: NA, M: O(N) in caller storage; the forward transform of an n-word operand under plan p, kept (re then im, r 2^lg doubles each) for repeated products with operands of at most cap words.
    struct Spectrum {
        FftPlan p{}; double *re = nullptr, *im = nullptr; int n = 0, cap = 0, pieces = 0;
        static int words(const FftPlan &q) { return q.lg ? 2 * (q.r << q.lg) : 0; }
        void take(W *buf, const FftPlan &q, const W *a, int len, int other) { p = q; re = reinterpret_cast<double *>(buf); im = re + (q.r << q.lg); n = len; cap = other; pieces = fftForward(re, im, p, a, len); }
    };
    // T: O(N * log(N)), M: O(1); r = a (n <= s.cap words) times the operand of s: n + s.n words, or, cyclic, s.p.len words of a representative of the residue as fftRun.
    inline void fftWith(W *r, const Spectrum &s, const W *a, int n, bool cyclic) {
        assert(n <= s.cap);
        int n2 = s.p.r << s.p.lg;
        HugeVec<double> &bx = fftBuf(false);
        bx.resize(2 * n2);
        int nx = fftForward(bx.p, bx.p + n2, s.p, a, n);
        fftProduct(r, cyclic ? s.p.len : n + s.n, s.p, bx.p, bx.p + n2, s.re, s.im, cyclic ? 2 * n2 : nx + s.pieces - 1, cyclic);}

    // T: O(len * log(len)), M: O(len); cyclic limb convolution of cyclicLimbs(len, n, m) limbs of the limb images of a and b (words) through the exact NTTs; lo and hi (that many words each) hold lo + hi * 2^64 per limb.
    inline void nttCyclic(W *lo, W *hi, const W *a, int n, const W *b, int m, int len) {
        static HugeVec<uint> la, lb;
        bool same = a == b && n == m;
        la.resize(2 * n);
        for (int i = 0; i < n; ++i) { la[2 * i] = uint(a[i]); la[2 * i + 1] = uint(a[i] >> 32); }
        if (!same) {
            lb.resize(2 * m);
            for (int i = 0; i < m; ++i) { lb[2 * i] = uint(b[i]); lb[2 * i + 1] = uint(b[i] >> 32); }}
        int limbs = cyclicLimbs(len, n, m);
        const uint *pa = la.p, *pb = same ? la.p : lb.p;
        int na = 2 * n, nb = same ? 2 * n : 2 * m;
        if (limbs <= (1 << NTT_MAX_LOG)) { ntt3Cyclic(lo, hi, pa, na, pb, nb, limbs); return; }
        ntt64Cyclic(lo, hi, pa, na, pb, nb, limbs);}
    // T: O((n + m) * log(n + m)), M: O(n + m); r (n + m words) = a * b: the double FFT while its bound is exact, else the NTTs' limb convolution.
    inline void transformMul(W *r, const W *a, int n, const W *b, int m) {
        FftPlan p = fftPlan(n, m, n + m, false);
        if (p.lg) { fftRun(r, p, a, n, b, m, false); return; }
        int limbs = cyclicLimbs(n + m, n, m);
        Scratch s(2 * size_t(limbs));
        W *lo = s, *hi = lo + limbs;
        nttCyclic(lo, hi, a, n, b, m, n + m);
        WW carry = 0;
        for (int i = 0; i < n + m; ++i) {
            WW c0 = lo[2 * i] + (WW(hi[2 * i]) << 64) + carry;
            W low = uint(c0); carry = c0 >> 32;
            WW c1 = lo[2 * i + 1] + (WW(hi[2 * i + 1]) << 64) + carry;
            r[i] = low | (W(uint(c1)) << 32); carry = c1 >> 32;}}

    // T: NA, M: O(1); a cyclic product plan: the FFT plan (lg > 0) or the NTT limb count, and the residue length len in words.
    struct CyclicPlan { FftPlan p; int limbs, len; };
    // T: O(1), M: O(1); the plan of a * b mod (B^len - 1) for n- and m-word operands with len >= max(want, n, m): the FFT plan while its bound holds, else the NTTs' limb count.
    inline CyclicPlan cyclicPlan(int n, int m, int want) {
        want = max({want, n, m});
        FftPlan p = fftPlan(n, m, want, true);
        if (p.lg) { return {p, 0, p.len}; }
        int limbs = cyclicLimbs(want, n, m);
        return {p, limbs, limbs / 2};}
    // T: O(len), M: O(1); r (len words) becomes the canonical residue in [0, B^len - 1): the all-ones representative of 0 is cleared.
    inline void canonical(W *r, int len) { if (std::all_of(r, r + len, [](W w) { return w == ~W(0); })) { zero(r, len); } }
    // T: O(len * log(len)), M: O(len); r (c.len words) = the canonical residue of a * b mod (B^len - 1): the plan's FFT, else the NTTs' limb convolution carried with its wrap.
    inline void mulCyclic(W *r, const CyclicPlan &c, const W *a, int n, const W *b, int m) {
        if (c.p.lg) { fftRun(r, c.p, a, n, b, m, true); canonical(r, c.len); return; }
        Scratch s(2 * size_t(c.limbs));
        W *lo = s, *hi = lo + c.limbs;
        nttCyclic(lo, hi, a, n, b, m, c.len);
        WW carry = 0;
        for (int i = 0; i < c.len; ++i) {
            WW c0 = lo[2 * i] + (WW(hi[2 * i]) << 64) + carry;
            W low = uint(c0); carry = c0 >> 32;
            WW c1 = lo[2 * i + 1] + (WW(hi[2 * i + 1]) << 64) + carry;
            r[i] = low | (W(uint(c1)) << 32); carry = c1 >> 32;}
        for (W w = W(carry); w; w = addWord(r, c.len, w)) {}
        canonical(r, c.len);}
    // T: O(n), M: O(1); r (len words) = the canonical residue of a (n words) mod (B^len - 1): the sum of its len-word chunks with the wrapped carries.
    inline void foldMod1(W *r, int len, const W *a, int n) {
        int k = min(n, len);
        std::copy(a, a + k, r); zero(r + k, len - k);
        for (int i = len; i < n; i += len) {
            for (W c = add(r, r, len, a + i, min(len, n - i)); c; c = addWord(r, len, c)) {}}
        canonical(r, len);}
    // T: O(len), M: O(1); r = a - b mod (B^len - 1), canonical for canonical a and b (r may alias a).
    inline void subMod1(W *r, const W *a, const W *b, int len) { if (sub(r, a, len, b, len)) { subWord(r, len, 1); } }

    // S: O(len), Q: O(len) per ring operation and O(cnt * len * log(cnt)) per transform, M: O(len); Z/(2^N + 1) for N = 64 len: an element is
    // len + 1 words valued in [0, 2^N]; r may alias a.
    struct Fermat {
        int len; Scratch t;
        explicit Fermat(int l) : len(l), t(size_t(2 * l) + 2) {}
        void add(W *r, const W *a, const W *b) const {
            infint_detail::add(r, a, len + 1, b, len + 1);
            if (r[len] && (r[len] == 2 || norm(r, len))) { W hi = r[len] - 1; r[len] = hi - subWord(r, len, 1); }}
        void sub(W *r, const W *a, const W *b) const { if (infint_detail::sub(r, a, len + 1, b, len + 1)) { r[len] += 1 + addWord(r, len, 1); } }
        void neg(W *r) const {
            if (r[len]) { r[len] = 0; r[0] = 1; return; }
            if (!norm(r, len)) { return; }
            for (int i = 0; i < len; ++i) { r[i] = ~r[i]; }
            r[len] = addWord(r, len, 2);}
        // r = a * 2^s for 0 <= s < 2N: the bits shifted past N come back negated.
        void shift(W *r, const W *a, int s) {
            bool flip = s >= 64 * len; if (flip) { s -= 64 * len; }
            int ws = s / 64, bs = s % 64;
            zero(t, ws);
            if (bs) { t[ws + len + 1] = shl(t + ws, a, len + 1, bs); } else { std::copy(a, a + len + 1, t + ws); t[ws + len + 1] = 0; }
            r[len] = 0;
            if (infint_detail::sub(r, t, len, t + len, min(ws + 2, len))) { r[len] = addWord(r, len, 1); }
            if (flip) { neg(r); }}
        // r = p mod (2^N + 1) for the 2 len + 2 word product p of two elements.
        void reduce(W *r, const W *p) const {
            std::copy(p, p + len, r);
            if (p[2 * len]) { r[len] = addWord(r, len, 1); return; }
            r[len] = 0;
            if (infint_detail::sub(r, r, len, p + len, len)) { r[len] = addWord(r, len, 1); }}
        // Forward (natural to bit-reversed order) or inverse (back, scaled by 1 / cnt) transform of cnt elements with the root 2^(2N / cnt).
        void transform(W *x, int cnt, bool inverse) {
            int e = len + 1, n2 = 128 * len; Scratch u(size_t(len) + 1);
            for (int span = inverse ? 2 : cnt; inverse ? span <= cnt : span >= 2; span = inverse ? 2 * span : span / 2) {
                int half = span / 2, step = n2 / span;
                for (int i = 0; i < cnt; i += span) {
                    for (int j = 0; j < half; ++j) {
                        W *p = x + size_t(i + j) * e, *q = p + size_t(half) * e;
                        if (inverse) { shift(u, q, j ? n2 - j * step : 0); sub(q, p, u); add(p, p, u); }
                        else { sub(u, p, q); add(p, p, q); shift(q, u, j * step); }}}}
            if (inverse) { for (int i = 0; i < cnt; ++i) { shift(x + size_t(i) * e, x + size_t(i) * e, n2 - std::countr_zero(uint(cnt))); } }}
    };
    // T: O(n * log(n)) word operations with the pointwise products through the transforms (O(n * log(n) * log(log(n))) bit operations recursively), M: O(n + m): 2^k pieces of p words,
    // k = (bit_width(n + m) + 1) / 2, convolved over a Fermat ring; n >= m >= 1, n + m <= 2^30, r has n + m words and may alias a or b.
    inline void schonhageStrassen(W *r, const W *a, int n, const W *b, int m) {
        int k = (std::bit_width(uint(n + m)) + 1) / 2, cnt = 1 << k, p = (n + m) / cnt + 1, q = max(1, cnt >> 7), len = (2 * p + q) / q * q, e = len + 1;
        Fermat f(len);
        bool same = a == b && n == m;
        size_t all = size_t(cnt) * e;
        Scratch s((same ? 1 : 2) * all + 2 * size_t(e));
        W *A = s, *B = same ? A : A + all, *t = B + all;
        auto split = [&](W *v, const W *x, int sz) {
            std::fill(v, v + all, 0);
            for (int i = 0; i * p < sz; ++i) { std::copy(x + i * p, x + min(sz, (i + 1) * p), v + size_t(i) * e); }
            f.transform(v, cnt, false);};
        split(A, a, n);
        if (!same) { split(B, b, m); }
        for (int i = 0; i < cnt; ++i) { mulAny(t, A + size_t(i) * e, e, B + size_t(i) * e, e); f.reduce(A + size_t(i) * e, t); }
        f.transform(A, cnt, true);
        zero(r, n + m);
        for (int j = 0; j * p < n + m; ++j) { const W *c = A + size_t(j) * e; addInto(r + j * p, min(len + 1, n + m - j * p), c, norm(c, len)); }}

    // T: O(1), M: O(1); transform work of a product of len words: the smallest r 2^lg >= len (r in {1, 3, 5}) times the log of that length.
    inline ulng transformWork(int len) {
        ulng p = std::bit_ceil(uint(len)), m = 5 * p / 8 >= ulng(len) ? 5 * p / 8 : 3 * p / 4 >= ulng(len) ? 3 * p / 4 : p;
        return m * std::bit_width(p);}
    // T: O(1), M: O(1); true when a transform product of len words beats direct n x m word products: 2 n m (3 n m with a kept spectrum, one transform of three saved) reaches UNBALANCED_FFT transformWork units, UNBALANCED_FFT_BIG from 2^16 words.
    inline bool transformWins(int n, int m, int len, bool kept) { return len <= NTT_MAX_WORDS && (kept ? 3 : 2) * ulng(n) * ulng(m) >= ulng(len < (1 << 16) ? UNBALANCED_FFT : UNBALANCED_FFT_BIG) * transformWork(len); }
    constexpr int SPECTRUM_RATIO = 16, FFT_CALL = 2000;
    constexpr double SPECTRUM_PENALTY = 1.1;
    // T: O(1), M: O(1); the modeled cost of one transform under p (lg = 0: none, unbounded): r 2^lg points times lg + log2(r) + 1, plus FFT_CALL per call.
    inline double planWork(const FftPlan &p) { return p.lg ? double(p.r << p.lg) * (p.lg + (p.r == 5 ? 3.32 : p.r == 3 ? 2.58 : 1.0)) + FFT_CALL : 1e300; }
    // T: O(1), M: O(1); the modeled cost of transformMul's NTT on limbs (cyclicLimbs) in planWork units: NTT_WORK per limb and level of the three-prime NTT once its root tables cover limbs, else
    // unbounded: building them made every measured first call 1.6-2.4x slower than the chunks, and they never cover the Goldilocks NTT's lengths above 2^NTT_MAX_LOG.
    inline double nttWork(int limbs) { return limbs <= Ntt32<NTT_PRIMES[0], NTT_ROOTS[0]>::roots(false).n ? double(NTT_WORK) * limbs * std::countr_zero(uint(limbs)) : 1e300; }
    // T: O(FFT_MAX_K), M: O(1); the plan of r 2^l points with the pieces that hold the largest chunk c of words exactly in a product with m words (c = 0: none).
    inline FftPlan chunkPlan(int l, int r, int m, int &c) {
        FftPlan p{0, 0, 0, 0}; c = 0;
        lng pts = lng(2 * r) << l;
        for (int k = FFT_MAX_K; k >= FFT_MIN_K; --k) {
            lng ny = (64LL * m + k - 1) / k + 1, cap = pts - ny + 1;
            double sc = fftScale(l, r, k), lim = 0.2401 / (double(ny) * sc);
            lng nx = lim >= double(cap) ? cap : lng(lim);
            while (nx > 1 && double(nx) * double(ny) * sc > 0.2401) { --nx; }
            if (nx > 1 && (nx - 1) * k / 64 > c) { c = int(min((nx - 1) * k / 64, lng(1) << 30)); p = {l, r, k, c + m}; }
            if (nx == cap) { break; }}   // the piece count binds: narrower pieces only shrink the chunk
        return p;}
    // T: O(FFT_MAX_K) per candidate plan, M: O(1); for an n-word by m-word product (n >= m), the one-transform plan p and n, or the chunk c < n of a and the plan p of chunk products against
    // the kept spectrum of b, whichever planWork prices lower (the chunks weighted by SPECTRUM_PENALTY; without a one-transform plan, against nttWork); the chunk plans span four sizes from the first that holds m words.
    inline int spectrumChunk(int n, int m, FftPlan &p) {
        p = fftPlan(n, m, n + m, false);
        int chunk = n, top = p.lg ? p.lg : FFT_MAX_LOG; bool seen = false;
        double best = p.lg ? 3 * planWork(p) : nttWork(cyclicLimbs(n + m, n, m));
        for (int l = max(FFT_MIN_LOG, std::bit_width(uint(m)) - 2); l <= top; ++l) {   // below, 10 2^l points hold fewer than 2 m words of 20-bit pieces
            for (int r : {1, 3, 5}) {
                lng most = (lng(2 * r) << l) * FFT_MAX_K / 64 - m;   // no chunk outgrows pieces of FFT_MAX_K bits: once top is set, a bound at best skips the plan search
                if (most < m || (seen && SPECTRUM_PENALTY * (2.0 * double((n + most - 1) / most) + 1) * planWork({l, r, 0, 0}) >= best)) { continue; }
                int c; FftPlan q = chunkPlan(l, r, m, c);
                if (c < m || c >= n) { continue; }
                top = min(top, l + 3); seen = true;
                double w = SPECTRUM_PENALTY * (2.0 * ((n + c - 1) / c) + 1) * planWork(q);
                if (w < best) { best = w; p = q; chunk = c; }}}
        return chunk;}
    // T: O((n / c + 1) * N * log(N)) for the N points of p, M: O(N + c + m); r = a * b (n + m words, n > c >= m) as chunks of c words of a against the spectrum of b kept under p (which holds c + m words).
    inline void spectrumMul(W *r, const W *a, int n, const W *b, int m, const FftPlan &p, int c) {
        Scratch sb(size_t(Spectrum::words(p))), t(size_t(c + m));
        Spectrum s; s.take(sb, p, b, m, c);
        zero(r, n + m);
        for (int i = 0; i < n; i += c) {
            int len = min(c, n - i);
            fftWith(t, s, a + i, len, false);
            addInto(r + i, len + m, t, norm(t, len + m));}}
    // T: O((n / c + 1) * N * log(N)) for the N points of the chosen plan and its chunk c, M: O(N + c + m); mul's transform branch for n >= m: kept-spectrum chunks or one transform,
    // false (r untouched) when m < FFT and no chunking beats one transform.
    [[gnu::noinline]] inline bool fftMul(W *r, const W *a, int n, const W *b, int m) {
        FftPlan p; int c = spectrumChunk(n, m, p);
        if (c < n) { spectrumMul(r, a, n, b, m, p, c); return true; }
        if (m < FFT) { return false; }
        if (p.lg) { fftRun(r, p, a, n, b, m, false); }
        else { transformMul(r, a, n, b, m); }
        return true;}
    // T: O(M(n)) word products by size: basecase, Karatsuba, Toom-3, transforms, M: O(n + m) workspace; n >= m >= 1, r has n + m words.
    inline void mul(W *r, const W *a, int n, const W *b, int m) {
        if (m == 1) { r[n] = mulWord(r, a, n, b[0]); return; }
        if (a == b && n == m) { square(r, a, n); return; }
        if (m < KARATSUBA) { mulBasecase(r, a, n, b, m); return; }
        if ((m >= FFT || (m >= SPECTRUM_MUL && n >= SPECTRUM_RATIO * m)) && n + m <= NTT_MAX_WORDS && fftMul(r, a, n, b, m)) { return; }
        if (n >= 2 * m) {
            if (n + m >= 2 * FFT && transformWins(n, m, n + m, false)) { transformMul(r, a, n, b, m); return; }
            unbalancedMul(r, a, n, b, m, m); return;}
        if (m >= TOOM3 && n == m) { toom3(r, a, b, n); return; }
        karatsuba(r, a, n, b, m);}
    // T: O(M(n)) word products by size: basecase, Karatsuba, Toom-3, transforms, M: O(n) workspace; n >= 1, r has 2n words.
    inline void square(W *r, const W *a, int n) {
        if (n < KARATSUBA_SQR) { squareBasecase(r, a, n); return; }
        if (n >= FFT_SQR && 2 * n <= NTT_MAX_WORDS) { transformMul(r, a, n, a, n); return; }
        if (n >= TOOM3_SQR) { toom3Square(r, a, n); return; }
        karatsubaSquare(r, a, n);}

    // T: O(1), M: O(1); moller-Granlund reciprocal of a normalized divisor (top bit set).
    inline W invWord(W d) { return W(((WW(~d) << 64) | ~W(0)) / d); }
    // T: O(1), M: O(1); the inverse of the odd b modulo 2^64.
    inline W invMod64(W b) {
        W x = b;
        for (int i = 0; i < 6; ++i) { x *= 2 - b * x; }
        return x;}
    // T: O(1), M: O(1); q = (u1:u0) / d, returns the remainder; d normalized, u1 < d, v = invWord(d).
    inline W div2by1(W &q, W u1, W u0, W d, W v) {
        WW t = WW(v) * u1 + ((WW(u1) << 64) | u0);
        W q1 = W(t >> 64) + 1, q0 = W(t), r = u0 - q1 * d;
        W m = W(0) - W(r > q0);   // the likely correction by a mask: GCC branches on it, mispredicted about half the time
        q1 += m; r += m & d;
        if (r >= d) { ++q1; r -= d; }
        q = q1;
        return r;}
    // T: O(n), M: O(1); q = a / d (q may alias a), returns a % d, for d = dn >> s given its normalized dn and v = invWord(dn).
    inline W divNorm(W *q, const W *a, int n, W dn, W v, int s) {
        W r = 0;
        if (s == 0) {
            for (int i = n - 1; i >= 0; --i) { r = div2by1(q[i], r, a[i], dn, v); }
            return r;}
        r = a[n - 1] >> (64 - s);
        for (int i = n - 1; i >= 0; --i) {
            W u = (a[i] << s) | (i ? a[i - 1] >> (64 - s) : 0);
            r = div2by1(q[i], r, u, dn, v);}
        return r >> s;}
    // T: O(n), M: O(1); q = a / d (q may alias a), returns a % d; d != 0.
    inline W divWord(W *q, const W *a, int n, W d) {
        if (d == 0) { d = 1; }
        int s = std::countl_zero(d);
        return divNorm(q, a, n, d << s, invWord(d << s), s);}
    // T: O(n), M: O(1); a % d for d != 0.
    inline W remWord(const W *a, int n, W d) {
        if (d == 0) { d = 1; }
        int s = std::countl_zero(d);
        W dn = d << s, v = invWord(dn), r = 0, q;
        if (s == 0) {
            for (int i = n - 1; i >= 0; --i) { r = div2by1(q, r, a[i], dn, v); }
            return r;}
        r = a[n - 1] >> (64 - s);
        for (int i = n - 1; i >= 0; --i) { r = div2by1(q, r, (a[i] << s) | (i ? a[i - 1] >> (64 - s) : 0), dn, v); }
        return r >> s;}

    // T: O((n - m) * m) word products, M: O(1); Knuth D in place on the dividend u (n + 1 words, u[n] = 0, destroyed): q (n - m + 1 words), r (m words) for normalized b of m >= 2 words.
    inline void divKnuth(W *q, W *r, W *u, int n, const W *b, int m) {
        W dt = b[m - 1], ds = b[m - 2], v = invWord(dt);
        for (int j = n - m; j >= 0; --j) {
            W qh, rh; bool refine = true;
            if (u[j + m] >= dt) { qh = ~W(0); rh = u[j + m - 1] + dt; refine = rh >= dt; }
            else { rh = div2by1(qh, u[j + m], u[j + m - 1], dt, v); }
            while (refine && WW(qh) * ds > ((WW(rh) << 64) | u[j + m - 2])) { --qh; rh += dt; refine = rh >= dt; }
            W borrow = subMul(u + j, b, m, qh), top = u[j + m];
            u[j + m] = top - borrow;
            if (top < borrow) { --qh; u[j + m] += add(u + j, u + j, m, b, m); }
            q[j] = qh;}
        std::copy(u, u + m, r);}
    // T: O((n - m) * m) word products, M: O(n); Knuth D: q (n - m + 1 words), r (m words, may alias a) for normalized b of m >= 2 words.
    inline void divBasecase(W *q, W *r, const W *a, int n, const W *b, int m) {
        Scratch u(size_t(n) + 1);
        std::copy(a, a + n, u.p); u[n] = 0;
        divKnuth(q, r, u, n, b, m);}
    inline void div2n1n(W *q, W *r, const W *a, const W *b, int n);
    // T: O(M(n) * log(n)), M: O(n); burnikel-Ziegler 3n/2n step: a (3n words) < b * B^n, b (2n words) normalized; q n words, r 2n words.
    inline void div3n2n(W *q, W *r, const W *a, const W *b, int n) {
        Scratch s(5 * size_t(n) + 1);
        W *rr = s, *d = rr + 3 * n + 1;
        std::copy(a, a + n, rr); zero(rr + 2 * n, n + 1);
        if (cmp(a + 2 * n, n, b + n, n) < 0) { div2n1n(q, rr + n, a + n, b + n, n); }
        else {
            std::fill(q, q + n, ~W(0));
            std::copy(a + n, a + 3 * n, rr + n);
            subFrom(rr + 2 * n, n, b + n, n); addInto(rr + n, 2 * n + 1, b + n, n);}
        mulAny(d, q, n, b, n);
        W borrow = sub(rr, rr, 3 * n + 1, d, 2 * n);
        while (borrow) { subWord(q, n, 1); borrow -= add(rr, rr, 3 * n + 1, b, 2 * n); }
        std::copy(rr, rr + 2 * n, r);}
    // T: O(M(n) * log(n)), M: O(n); a (2n words) < b * B^n, b (n words) normalized; q n words, r n words.
    inline void div2n1n(W *q, W *r, const W *a, const W *b, int n) {
        if ((n & 1) || n <= BURNIKEL) {
            Scratch qq(size_t(n) + 1);
            divBasecase(qq, r, a, 2 * n, b, n);
            std::copy(qq.p, qq.p + n, q);
            return;}
        int k = n / 2;
        Scratch t(3 * size_t(k));
        div3n2n(q + k, t + k, a + k, b, k);
        std::copy(a, a + k, t.p);
        div3n2n(q, r, t, b, k);}
    // T: O(M(m) * log(m) * n / m), M: O(n); recursive division for normalized b of m words, n >= m.
    inline void divBurnikelZiegler(W *q, W *r, const W *a, int n, const W *b, int m) {
        int k = 0;
        while ((m + (1 << k) - 1) >> k > BURNIKEL) { ++k; }
        int bs = (m + (1 << k) - 1) >> k, blk = bs << k, pad = blk - m, na = n + pad, chunks = (na + blk - 1) / blk + 1;
        Scratch s(size_t(blk) + na + 2 * size_t(blk) + size_t(chunks) * blk);
        W *bb = s, *aa = bb + blk, *z = aa + na, *qq = z + 2 * blk;
        zero(bb, blk); zero(aa, na); zero(z, 2 * blk);
        std::copy(b, b + m, bb + pad); std::copy(a, a + n, aa + pad);
        if (na != (chunks - 1) * blk || cmp(aa + na - blk, blk, bb, blk) < 0) { --chunks; }
        zero(qq, chunks * blk);
        for (int c = chunks - 1; c >= 0; --c) {
            int lo = c * blk, hi = min(lo + blk, na);
            std::copy(aa + lo, aa + hi, z); std::fill(z + (hi - lo), z + blk, 0);
            if (c == chunks - 1) { std::copy(z, z + blk, z + blk); continue; }
            div2n1n(qq + lo, z + blk, z, bb, blk);}
        std::copy(qq, qq + (n - m + 1), q);
        std::copy(z + blk + pad, z + 2 * blk, r);}

    // T: O(M(m)), M: O(m); v (m words) with B^m + v <= floor(B^(2m) / d) <= B^m + v + 1 for normalized d of m words: Knuth D on B^(2m) - 1 below BURNIKEL words, else Newton on the
    // top h = m / 2 + 1 words: xh = B^h + vh - 4, e = B^(m + h) - xh d in [0, 6 B^m) from a cyclic product, x = xh B^l + (xh (e >> (h - 2) words)) >> (h + 2) words, both products sharing xh's spectrum.
    inline void invert(W *v, const W *d, int m) {
        if (m < BURNIKEL) {
            Scratch s(4 * size_t(m) + 1);
            W *num = s, *q = num + 2 * m, *rem = q + m + 1;
            std::fill(num, num + 2 * m, ~W(0));
            if (m == 1) { divWord(q, num, 2, d[0]); }
            else { divBasecase(q, rem, num, 2 * m, d, m); }
            std::copy(q, q + m, v);
            return;}
        int h = m / 2 + 1, l = m - h;
        bool fft = m >= FFT;
        CyclicPlan c = fft ? cyclicPlan(m, h + 1, m + 3) : CyclicPlan{{0, 0, 0, 0}, 0, m + h + 1};
        int len = c.len;
        Scratch s(size_t(h) + 1 + 2 * size_t(len) + size_t(Spectrum::words(c.p)));
        W *xh = s, *e = xh + h + 1, *t = e + len;
        invert(xh, d + l, h); xh[h] = 1; subWord(xh, h + 1, 4);
        if (fft) {
            Spectrum sx;
            if (c.p.lg) { sx.take(t + len, c.p, xh, h + 1, m); fftWith(e, sx, d, m, true); canonical(e, len); }
            else { mulCyclic(e, c, xh, h + 1, d, m); }
            zero(t, len); t[(m + h) % len] = 1;
            subMod1(e, t, e, len);
            if (c.p.lg) { fftWith(t, sx, e + (h - 2), l + 3, true); canonical(t, len); }
            else { mulCyclic(t, c, xh, h + 1, e + (h - 2), l + 3); }}
        else {
            mulAny(t, d, m, xh, h + 1);
            zero(e, len); e[m + h] = 1; subFrom(e, len, t, len);
            mulAny(t, xh, h + 1, e + (h - 2), l + 3);}
        assert(norm(e, len) <= m + 1 && e[m] < 6);
        zero(e, l); std::copy(xh, xh + h + 1, e + l);
        addInto(e, m + 1, t + h + 2, l + 1);
        if (e[m] == 1) { std::copy(e, e + m, v); }
        else { std::fill(v, v + m, e[m] ? ~W(0) : W(0)); }}
    // T: O(M(m)), M: O(m); x (m + 1 words) = floor(B^(2m) / d) exactly for normalized d of m words: invert, then the residue B^(2m) - d x settles the unit.
    inline void invertExact(W *x, const W *d, int m) {
        invert(x, d, m); x[m] = 1;
        CyclicPlan c = m >= FFT ? cyclicPlan(m, m + 1, m + 2) : CyclicPlan{{0, 0, 0, 0}, 0, 2 * m + 1};
        Scratch s(2 * size_t(c.len));
        W *e = s, *t = e + c.len;
        if (c.p.lg || c.limbs) { mulCyclic(e, c, d, m, x, m + 1); }
        else { mulAny(e, d, m, x, m + 1); }
        zero(t, c.len); t[(2 * m) % c.len] = 1;
        subMod1(e, t, e, c.len);
        if (cmp(e, norm(e, c.len), d, m) >= 0) { addWord(x, m + 1, 1); }}
    // S: O(M(m)) (prepare), U: NA, Q: O(M(m)) per quotient block (divBlocks), M: O(m + N) words (the inverse and two spectra of N doubles); a divisor b (m words) prepared for quotient blocks of at most blk <= m words: d = b << shift normalized,
    // v (blk words) with B^blk + v within one of floor(B^(m + blk) / d) on either side (one-sided below from blk >= m - 1) from the inverse of the top min(m, blk + 1) words, the spectrum of v (linear, from FFT words) and, with cyclic, of d (cyclic, len > m words, from cyclicGate(m) block words).
    struct Divisor {
        const W *d = nullptr; W *v = nullptr; int m = 0, blk = 0, shift = 0; Spectrum sv, sd; CyclicPlan cr{};
        static FftPlan quotientPlan(int blk) { return blk >= FFT ? fftPlan(blk, blk, 2 * blk, false) : FftPlan{0, 0, 0, 0}; }
        static CyclicPlan remainderPlan(int m, int blk) { return blk >= cyclicGate(m) ? cyclicPlan(m, blk, m + 1) : CyclicPlan{{0, 0, 0, 0}, 0, 0}; }
        static size_t words(int m, int blk) { return size_t(m) + blk + Spectrum::words(quotientPlan(blk)) + Spectrum::words(remainderPlan(m, blk).p); }
        void prepare(W *buf, const W *b, int mw, int bw, bool cyclic = true) {
            assert(bw >= 1 && bw <= mw);
            m = mw; blk = bw; shift = std::countl_zero(b[m - 1]);
            W *dn = buf; d = dn; v = dn + m;
            if (shift) { shl(dn, b, m, shift); } else { std::copy(b, b + m, dn); }
            int k = min(m, blk + 1);
            Scratch x{size_t(k)};
            invert(x, dn + m - k, k);
            std::copy(x.p + (k - blk), x.p + k, v);
            FftPlan pq = quotientPlan(blk);
            W *p = v + blk;
            if (pq.lg) { sv.take(p, pq, v, blk, blk); p += Spectrum::words(pq); }
            cr = cyclic ? remainderPlan(m, blk) : CyclicPlan{{0, 0, 0, 0}, 0, 0};
            if (cr.p.lg) { sd.take(p, cr.p, dn, m, blk); }}
    };
    // T: O((M(blk) + M(m)) * (n - m) / blk + m) word products (M(m) cyclic), M: O(m + blk); q (n - m + 1 words), r (m words, null allowed) of a (n words) by dv's normalized d (m words), n >= m: blocks of at most blk quotient
    // words from the top, each estimated through v (q in [q_hat - 1, q_hat + 4]) and settled by the residue (Knuth D below knuthGate(m, true) words, spectra from cyclicGate words); exact: d odd, d | a, quotient word q0: the last block is settled 2-adically, r is zero.
    inline void divBlocks(W *q, W *r, const W *a, int n, const Divisor &dv, bool exact = false, W q0 = 0) {
        int m = dv.m, blk = dv.blk, qn = n - m;
        const W *d = dv.d;
        bool cyc = dv.cr.len > 0;
        int len = cyc ? dv.cr.len : m + blk, pl = max({2 * blk, len, m + blk});
        Scratch s(size_t(m) + blk + size_t(blk) + 1 + size_t(pl) + (cyc ? size_t(len) : 0));
        W *rem = s, *qe = rem + m + blk, *prod = qe + blk + 1, *res = prod + pl;
        std::copy(a + qn, a + n, rem);
        q[qn] = cmp(rem, m, d, m) >= 0;
        if (q[qn]) { subFrom(rem, m, d, m); }
        for (int pos = qn, t = qn ? (qn - 1) % blk + 1 : 0; pos > 0; pos -= t, t = blk) {
            std::copy_backward(rem, rem + m, rem + m + t); std::copy(a + pos - t, a + pos, rem);
            if (t < knuthGate(m, true)) { divBasecase(qe, rem, rem, m + t, d, m); std::copy(qe, qe + t, q + pos - t); continue; }
            const W *top = rem + m;
            if (dv.sv.p.lg && t >= cyclicGate(blk)) { fftWith(prod, dv.sv, top, t, false); }
            else { mulAny(prod, top, t, dv.v, blk); }
            if (add(qe, prod + blk, t, top, t)) { std::fill(qe, qe + t, ~W(0)); }
            if (exact && pos == t) {
                W delta = q0 - qe[0];
                assert(delta <= 4);
                addWord(qe, t, delta);
                std::copy(qe, qe + t, q + pos - t);
                zero(rem, m);
                break;}
            if (cyc && t >= cyclicGate(m)) {
                foldMod1(res, len, rem, m + t);
                if (dv.cr.p.lg) { fftWith(prod, dv.sd, qe, t, true); canonical(prod, len); }
                else { mulCyclic(prod, dv.cr, qe, t, d, m); }
                subMod1(res, res, prod, len);
                while (res[m] > 4) { addWord(res, len, 1); add(res, res, len, d, m); subWord(qe, t, 1); }
                while (cmp(res, norm(res, m + 1), d, m) >= 0) { subFrom(res, m + 1, d, m); addWord(qe, t, 1); }
                std::copy(res, res + m, rem);}
            else {
                mulAny(prod, d, m, qe, t);
                if (sub(rem, rem, m + t, prod, m + t)) { do { subWord(qe, t, 1); } while (!add(rem, rem, m + t, d, m)); }
                while (cmp(rem, norm(rem, m + t), d, m) >= 0) { subFrom(rem, m + t, d, m); addWord(qe, t, 1); }}
            std::copy(qe, qe + t, q + pos - t);}
        if (r) { std::copy(rem, rem + m, r); }}
    // T: O((n - m) * m) word products by Knuth D (divisors below BURNIKEL or quotients below knuthGate words), O(M(m) log(m) n / m) by Burnikel-Ziegler (quotients of at least m / 2 words, divisors below NEWTON_DIV, or NEWTON_LONG from 4m quotient words),
    // else O(M(n)) by the blocks of a fresh Divisor (cyclic remainders from FFT divisor words or FRESH_CYCLIC cyclicGate(m) quotient words), M: O(n + m); q (n - m + 1 words) and r (m words) may be null; b of m >= 1 words, b[m - 1] != 0, n >= m; dv: b prepared by the caller; exact: b odd, b | a.
    inline void divRem(W *q, W *r, const W *a, int n, const W *b, int m, const Divisor *dv = nullptr, bool exact = false) {
        Scratch s(3 * size_t(n) + 5);
        W *an = s, *bn = an + n + 2, *qt = bn + m, *qq = qt + n - m + 2;
        if (!q) { q = qq; }
        if (!r) { r = qq + (n - m + 1); }
        if (m == 1) { r[0] = divWord(q, a, n, b[0]); return; }
        int sh = dv ? dv->shift : std::countl_zero(b[m - 1]);
        if (sh) { an[n] = shl(an, a, n, sh); shl(bn, b, m, sh); }
        else { std::copy(a, a + n, an); an[n] = 0; std::copy(b, b + m, bn); }
        an[n + 1] = 0;
        int na = an[n] ? n + 1 : n, qn = na - m;
        assert(!exact || (b[0] & 1));
        W q0 = exact ? a[0] * invMod64(b[0]) : 0;
        bool cached = dv && CACHED_RATIO * qn >= m;   // below m / CACHED_RATIO quotient words a fresh block of qn words beats dv's m-word estimates
        if (m < BURNIKEL || qn < knuthGate(m, cached)) { divKnuth(qt, r, an, na, bn, m); }
        else if (cached) { divBlocks(qt, r, an, na, *dv, exact, q0); }
        else if (2 * qn >= m && m < (qn >= 4 * m ? NEWTON_LONG : NEWTON_DIV)) { divBurnikelZiegler(qt, r, an, na, bn, m); }
        else {
            int nb = qn > m ? (qn + m - 1) / m : 3 * qn > m ? 2 : 1, blk = (qn + nb - 1) / nb;
            Divisor d;
            Scratch ctx(Divisor::words(m, blk));
            d.prepare(ctx, b, m, blk, m >= FFT || nb * blk >= FRESH_CYCLIC * cyclicGate(m));
            divBlocks(qt, r, an, na, d, exact, q0);}
        std::copy(qt, qt + (n - m + 1), q);
        if (sh) { shr(r, r, m, sh); }}

    // T: O(k * m) word products, M: O(n); q (k = n - m + 1 words) = a / b for odd b dividing a, word by word through the 2-adic inverse of b[0].
    inline void divExactHensel(W *q, const W *a, int n, const W *b, int m) {
        int k = n - m + 1;
        if (m == 1) { divWord(q, a, n, b[0]); return; }
        W inv0 = invMod64(b[0]);
        Scratch u(size_t(n) + 0);
        std::copy(a, a + n, u.p);
        for (int i = 0; i < k; ++i) {
            W qi = u[i] * inv0; q[i] = qi;
            int len = min(m, n - i);
            W borrow = subMul(u + i, b, len, qi);
            if (i + len < n) { subWord(u + i + len, n - i - len, borrow); }}}
    // T: O(n * b) word operations for b-bit operands (at most b subtract-and-shift steps), M: O(n); binary GCD of a (n words) and b (m words), both nonzero, result in a; returns its length.
    inline int gcdBinary(W *a, int n, W *b, int m) {
        W *out = a;
        auto ctz = [](const W *x, int len) { int c = 0; while (x[c] == 0 && c + 1 < len) { ++c; } return 64 * c + std::countr_zero(x[c]); };
        auto shiftRight = [](W *x, int &len, int bits) {
            int w = bits / 64, s = bits % 64;
            if (w) { std::copy(x + w, x + len, x); len -= w; }
            if (s) { shr(x, x, len, s); }
            len = norm(x, len);};
        int za = ctz(a, n), zb = ctz(b, m), z = min(za, zb);
        shiftRight(a, n, za); shiftRight(b, m, zb);
        while (m) {
            if (cmp(a, n, b, m) < 0) { std::swap(a, b); std::swap(n, m); }
            sub(a, a, n, b, m); n = norm(a, n);
            if (n) { shiftRight(a, n, ctz(a, n)); }
            else { std::swap(a, b); std::swap(n, m); break; }}
        int w = z / 64, s = z % 64;
        Scratch res(size_t(n) + w + 1);
        zero(res, w); std::copy(a, a + n, res + w);
        res[w + n] = s ? shl(res + w, res + w, n, s) : 0;
        n = norm(res, n + w + 1);
        std::copy(res.p, res.p + n, out);
        return n;}
} // namespace infint_detail
template<int N> struct UInt;

// T: O(n) words per linear operation, M: O(n); sign-magnitude base 2^64 words n (no leading zeros, zero is {} or {0}, four words inline) plus a signed infinity.
struct InfInt {
    using W = infint_detail::W;
    using WW = infint_detail::WW;
    using Words = infint_detail::Words;
    static constexpr const char *DIGITS = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ", *DIGITS_LOWER = "0123456789abcdefghijklmnopqrstuvwxyz";
    static constexpr char DIGITS2[201] = "00010203040506070809101112131415161718192021222324252627282930313233343536373839404142434445464748495051525354555657585960616263646566676869707172737475767778798081828384858687888990919293949596979899";
    static constexpr array<uint8_t, 256> DIGIT_VALUE = []() {
        array<uint8_t, 256> v{}; v.fill(255);
        for (int i = 0; i < 36; ++i) { v[size_t(DIGITS[i])] = uint8_t(i); if (i >= 10) { v[size_t(DIGITS[i] + 32)] = uint8_t(i); } }
        return v;}();
    static constexpr array<W, 20> POW10 = []() { array<W, 20> p{1}; for (size_t i = 1; i < 20; ++i) { p[i] = 10 * p[i - 1]; } return p; }();
    template<typename T> static constexpr bool isScalar = std::is_integral_v<T> && sizeof(T) <= 8 && !std::same_as<std::remove_cv_t<T>, bool>;
    template<typename T> static constexpr bool isIntegral = std::is_integral_v<T> || std::same_as<T, lll> || std::same_as<T, ulll>;

    int sgn = 1; bool is_inf = false;
    Words n;
    InfInt(const InfInt &) = default;
    InfInt &operator=(const InfInt &) = default;
    InfInt(InfInt &&o) noexcept : sgn(o.sgn), is_inf(o.is_inf), n(std::move(o.n)) { o.sgn = 1; o.is_inf = false; }   // a moved-from value is zero
    InfInt &operator=(InfInt &&o) noexcept {
        if (this != &o) { sgn = o.sgn; is_inf = o.is_inf; n = std::move(o.n); o.sgn = 1; o.is_inf = false; }
        return *this;}

    InfInt() {}
    template<typename T> requires isIntegral<T> InfInt(T x) { *this = x; }
    InfInt(string_view s, uint base = 10) { bool ok = read(s, base); assert(ok); (void)ok; }
    // T: O(M(n) * log(n)), M: O(n); digits most significant first, each below base in [2, 2^32); sign -1 or 1.
    InfInt(const vector<uint> &digits, uint base = 10, int sign = 1) {
        assert(base >= 2 && (sign == 1 || sign == -1) && std::ranges::all_of(digits, [&](uint d) { return d < base; }));
        fromDigits(int(digits.size()), base, [&](int i) { return digits[size_t(i)]; });
        trim(); sgn = isNil() ? 1 : sign;}
    template<int N> InfInt(const UInt<N> &u) { n.assign(u.w.data(), N); trim(); }
    template<typename T> requires isIntegral<T> InfInt &operator=(T x) {
        using U = std::conditional_t<(sizeof(T) > 8), ulll, ulng>;
        bool neg = false;
        if constexpr (std::is_signed_v<T> || std::same_as<T, lll>) { neg = x < 0; }
        U u = neg ? U(0) - U(x) : U(x);
        is_inf = false; sgn = 1 - 2 * neg;
        if constexpr (sizeof(T) > 8) { W hi = W(u >> 64); n.setSize(1 + (hi != 0)); n[1] = hi; }   // the inline capacity holds two words
        else { n.setSize(1); }
        n[0] = W(u);
        return *this;}
    // T: O(n), M: O(n); little-endian magnitude limbs (base 2^32 or 2^64) with a sign.
    static InfInt fromLimbs(const vector<uint> &limbs, int sign = 1) {
        assert(sign == 1 || sign == -1);
        InfInt r; r.n.setSize(int(limbs.size() + 1) / 2);
        for (int i = 0; i < r.n.size(); ++i) { r.n[i] = limbs[size_t(2 * i)] | (size_t(2 * i) + 1 < limbs.size() ? W(limbs[size_t(2 * i) + 1]) << 32 : 0); }
        r.trim(); r.sgn = r.isNil() ? 1 : sign;
        return r;}
    static InfInt fromLimbs(const vector<ulng> &limbs, int sign = 1) {
        assert(sign == 1 || sign == -1);
        InfInt r; r.n.assign(limbs.data(), int(limbs.size())); r.trim(); r.sgn = r.isNil() ? 1 : sign;
        return r;}
    // T: O(b / w), M: O(b / w); the integer part of a non-NaN double, infinities to the sentinel.
    static InfInt fromDouble(double d) {
        assert(!std::isnan(d));
        InfInt r;
        if (std::isinf(d)) { r.is_inf = true; r.sgn = d < 0 ? -1 : 1; return r; }
        d = std::trunc(d);
        if (d == 0) { return r; }
        int e; double f = std::frexp(std::fabs(d), &e);
        r = ulng(std::ldexp(f, 53));
        if (e >= 53) { r <<= e - 53; }
        else { r >>= 53 - e; }
        r.sgn = d < 0 ? -1 : 1;
        return r;}
    template<typename R> static ulng draw64(R &rng) {
        static_assert(R::min() == 0 && (R::max() == 0xFFFFFFFFu || R::max() == ~ulng(0)), "sample needs a 32- or 64-bit full-range generator");
        if constexpr (R::max() == ~ulng(0)) { return ulng(rng()); }
        else { return (ulng(rng()) << 32) | ulng(rng()); }}
    template<typename R> static InfInt randomBits(int bits, R &rng) {
        InfInt r;
        if (bits <= 0) { return r; }
        r.n.setSize((bits + 63) / 64);
        for (W &x : r.n) { x = draw64(rng); }
        r.n.back() &= (W(2) << ((bits - 1) % 64)) - 1;
        return r;}
    // T: O(b / w) expected, M: O(b / w); uniform on [0, bound) for finite bound > 0 (rejection sampling) and a value of exactly bits bits; rng is
    // std::mt19937, std::mt19937_64 or another generator with min() 0 and max() 2^32 - 1 or 2^64 - 1.
    template<typename R> friend InfInt sample(const InfInt &bound, R &rng) {
        assert(!bound.is_inf && bound.sgn == 1 && !bound.isNil());
        if (bound.is_inf || bound.sgn == -1 || bound.isNil()) { return 0; }
        int bits = bitLength(bound);
        while (true) {
            InfInt r = randomBits(bits, rng); r.trim();
            if (r < bound) { return r; }}}
    template<typename R> static InfInt sampleBits(int bits, R &rng) {
        InfInt r = randomBits(bits, rng);
        if (bits > 0) { r.n.back() |= W(1) << ((bits - 1) % 64); }
        return r;}

    // T: O(1), M: O(1)
    bool isNil() const { return !is_inf && (n.empty() || (n.size() == 1 && n[0] == 0)); }
    explicit operator bool() const { return !isNil(); }
    void trim() {
        if (is_inf) { n.clear(); return; }
        int k = infint_detail::norm(n.data(), n.size());   // a shrink, so no reserve: GCC then inlines trim whole
        n.len = max(k, 1);
        if (!k) { n[0] = 0; sgn = 1; }}
    ulng low64() const { return n.empty() ? 0 : n[0]; }
    bool fitsWord() const { return n.size() <= 1; }
    // T: O(1), M: O(1); for one or two words, the second (zero for one) by a mask: a branch on the size would be mispredicted.
    W high2() const { return n[n.size() - 1] & (W(0) - W(n.size() == 2)); }
    // T: O(1), M: O(1); the one- or two-word magnitude signed by s.
    lll low2(int s) const { lll m = s >> 1; return (lll(ulll(high2()) << 64 | n[0]) ^ m) - m; }
    // Bits [i, i + 64) of the magnitude.
    ulng bitsFrom(int i) const {
        int q = i / 64, r = i % 64;
        if (q >= n.size()) { return 0; }
        return (n[q] >> r) | (r && q + 1 < n.size() ? n[q + 1] << (64 - r) : 0);}
    // The magnitude's low k bits as a value.
    InfInt lowBits(int k) const {
        InfInt r; int len = min(n.size(), (k + 63) / 64);
        r.n.assign(n.data(), len);
        if (k % 64 && len == (k + 63) / 64) { r.n.back() &= (W(1) << (k % 64)) - 1; }
        r.trim();
        return r;}
    // T: O(1), M: O(1); finite values convert modulo 2^64 (two's complement), infinity saturates.
    explicit operator lng() const {
        if (is_inf) { return sgn == 1 ? LLONG_MAX : LLONG_MIN; }
        return lng(sgn == 1 ? low64() : ulng(0) - low64());}
    explicit operator ulng() const {
        if (is_inf) { return sgn == 1 ? ULLONG_MAX : 0; }
        return sgn == 1 ? low64() : ulng(0) - low64();}
    // T: O(1), M: O(1); true iff the value is representable in T (integral through 128 bits), then stores it.
    template<typename T> requires isIntegral<T> bool tryCast(T &out) const {
        if (is_inf || n.size() > 2) { return false; }
        ulll mag = n.size() == 2 ? (ulll(n[1]) << 64) | n[0] : low64();
        if constexpr (std::is_signed_v<T> || std::same_as<T, lll>) {
            ulll lim = ulll(std::numeric_limits<T>::max());
            if (mag > lim + (sgn == -1)) { return false; }
            out = sgn == -1 ? T(-lll(mag - 1) - 1) : T(mag);}
        else {
            if ((sgn == -1 && mag) || mag > ulll(std::numeric_limits<T>::max())) { return false; }
            out = T(mag);}
        return true;}
    // T: O(n), M: O(1); correctly rounded (nearest even) conversion, overflow and the sentinel give +-infinity.
    double toDouble() const {
        if (is_inf) { return sgn * std::numeric_limits<double>::infinity(); }
        if (isNil()) { return 0.0; }
        int shift = max(0, bitLength(*this) - 64);
        ulng m = bitsFrom(shift);
        if (shift) {
            bool sticky = shift % 64 && (n[shift / 64] & ((W(1) << (shift % 64)) - 1));
            for (int i = 0; i < shift / 64 && !sticky; ++i) { sticky = n[i] != 0; }
            m |= sticky;}
        return sgn * std::ldexp(double(m), shift);}
    template<typename T = uint> vector<T> toLimbs() const {
        assert(!is_inf);
        if constexpr (std::same_as<T, uint>) {
            vector<uint> v(2 * size_t(n.size()));
            if (!n.empty()) { std::memcpy(v.data(), n.data(), 8 * size_t(n.size())); }
            while (v.size() > 1 && v.back() == 0) { v.pop_back(); }
            return v.empty() ? vector<uint>{0} : v;}
        else {
            static_assert(std::same_as<T, ulng>);
            return n.empty() ? vector<ulng>{0} : vector<ulng>(n.begin(), n.end());}}

    // S: O(M(n) * log(n)) powers for n words, U: NA, Q: O(1), M: O(n); radix conversion: blocks of DIGITS digits in base BP = base^DIGITS, cached powers BP^(2^j), each from CACHED_DIV words a prepared Divisor (blk = m) and from FFT words a spectrum for the parse;
    // for the scaled remainder tree per level the split's cyclic plan with the kept spectrum of the power below and per top level the inverse of its power with two spectra.
    struct Radix {
        W bp, inv; int digits, shift; vector<vector<W>> pow, ctx, spec; vector<infint_detail::Divisor> div; vector<infint_detail::Spectrum> mulSpec;
        struct Tree { int frac = 0; infint_detail::CyclicPlan plan{}; infint_detail::Spectrum spec; vector<W> buf; };
        struct Root { int frac = 0; infint_detail::FftPlan plan{}; infint_detail::CyclicPlan rem{}; infint_detail::Spectrum inv, mod; vector<W> buf; };
        vector<Tree> split; vector<Root> root;
    };
    static Radix &radix(uint base) {
        static array<Radix, 37> text;   // the text bases without hashing, the digit bases of toDigits / fromDigits in a map
        static unordered_map<uint, Radix> other;
        base = max(base, 2u);
        Radix &r = base <= 36 ? text[base] : other[base];
        if (r.digits == 0) {
            r.bp = base; r.digits = 1;
            while (r.bp <= ~W(0) / base) { r.bp *= base; ++r.digits; }
            r.shift = std::countl_zero(r.bp); r.inv = infint_detail::invWord(r.bp << r.shift);
            r.pow.push_back({r.bp});}
        return r;}
    static const vector<W> &radixPow(Radix &r, int j) {
        while (int(r.pow.size()) <= j) {
            const vector<W> &p = r.pow.back(); vector<W> sq(2 * p.size());
            infint_detail::square(sq.data(), p.data(), int(p.size()));
            sq.resize(size_t(infint_detail::norm(sq.data(), int(sq.size()))));
            r.pow.push_back(std::move(sq));}
        return r.pow[size_t(j)];}
    // The level-j power as a prepared divisor (null below CACHED_DIV words) and as a spectrum for the parse's products (null below FFT words), both kept for the process.
    static const infint_detail::Divisor *radixDiv(Radix &r, int j) {
        const vector<W> &p = radixPow(r, j); int m = int(p.size());
        if (m < infint_detail::CACHED_DIV) { return nullptr; }
        if (int(r.div.size()) <= j) { r.div.resize(size_t(j) + 1); r.ctx.resize(size_t(j) + 1); }
        if (!r.div[size_t(j)].d) {
            r.ctx[size_t(j)].resize(infint_detail::Divisor::words(m, m));
            r.div[size_t(j)].prepare(r.ctx[size_t(j)].data(), p.data(), m, m);}
        return &r.div[size_t(j)];}
    static const infint_detail::Spectrum *radixSpec(Radix &r, int j) {
        const vector<W> &p = radixPow(r, j); int m = int(p.size());
        infint_detail::FftPlan q = m >= infint_detail::FFT ? infint_detail::fftPlan(m, m, 2 * m, false) : infint_detail::FftPlan{0, 0, 0, 0};
        if (!q.lg) { return nullptr; }
        if (int(r.mulSpec.size()) <= j) { r.mulSpec.resize(size_t(j) + 1); r.spec.resize(size_t(j) + 1); }
        infint_detail::Spectrum &s = r.mulSpec[size_t(j)];
        if (!s.re) { r.spec[size_t(j)].resize(size_t(infint_detail::Spectrum::words(q))); s.take(r.spec[size_t(j)].data(), q, p.data(), m, m); }
        return &s;}
    // T: O(M(n) * log(n)), M: O(n); little-endian blocks to words at out (room for cnt + 1), returns the length.
    static int fromBlocks(W *out, const W *blk, int cnt, Radix &r) {
        if (cnt <= infint_detail::RADIX) {
            int len = 0;
            for (int i = cnt - 1; i >= 0; --i) {
                W c = infint_detail::mulWord(out, out, len, r.bp);
                if (c) { out[len++] = c; }
                c = infint_detail::addWord(out, len, blk[i]);
                if (c) { out[len++] = c; }}
            return len;}
        int j = 31 - std::countl_zero(uint(cnt - 1)), h = 1 << j;
        infint_detail::Scratch s(size_t(cnt) + 2);
        W *lo = s, *hi = lo + h + 1;
        int ll = fromBlocks(lo, blk, h, r), lh = fromBlocks(hi, blk + h, cnt - h, r);
        const vector<W> &p = radixPow(r, j); int m = int(p.size());
        const infint_detail::Spectrum *sp = lh && infint_detail::transformWins(lh, m, 2 * m, true) ? radixSpec(r, j) : nullptr;
        infint_detail::zero(out, cnt + 1);
        if (sp) { infint_detail::fftWith(out, *sp, hi, lh, false); }
        else if (lh) { infint_detail::mulAny(out, hi, lh, p.data(), m); }
        infint_detail::addInto(out, cnt + 1, lo, ll);
        return infint_detail::norm(out, cnt + 1);}
    // T: O(M(n) * log(n)), M: O(n); the value of the cnt little-endian blocks, inline when it fits the inline words (fromBlocks' basecase,
    // taken up to RADIX blocks, writes at most cnt words).
    void setBlocks(const W *blk, int cnt, Radix &r) {
        if (cnt <= Words::INLINE + 1) { W tmp[Words::INLINE + 1] = {}; n.assign(tmp, fromBlocks(tmp, blk, cnt, r)); }
        else { n.setSize(cnt + 1); n.setSize(fromBlocks(n.data(), blk, cnt, r)); }}
    template<typename G> void fromDigits(int len, uint base, const G &get) {
        Radix &r = radix(base);
        int cnt = (len + r.digits - 1) / r.digits;
        infint_detail::Scratch blk(size_t(max(cnt, 1)));
        for (int b = 0; b < cnt; ++b) {
            int hi = len - b * r.digits, lo = max(hi - r.digits, 0); W v = 0;
            for (int i = lo; i < hi; ++i) { v = v * base + get(i); }
            blk[b] = v;}
        setBlocks(blk, cnt, r);}
    // T: O(M(n) * log(n)), M: O(n); the len words at v (destroyed) to little-endian blocks appended at out + cnt, padded to 2^(j + 1) blocks when pad.
    static void toBlocks(W *out, int &cnt, W *v, int len, int j, bool pad, Radix &r) {
        len = infint_detail::norm(v, len);
        if (j < 0 || len <= infint_detail::PRINT_LEAF) {
            int start = cnt;
            while (len) { out[cnt++] = infint_detail::divNorm(v, v, len, r.bp << r.shift, r.inv, r.shift); len = infint_detail::norm(v, len); }
            if (pad) { int end = start + (2 << max(j, 0)); infint_detail::zero(out + cnt, end - cnt); cnt = end; }
            return;}
        const vector<W> &p = radixPow(r, j); int m = int(p.size()), lq = max(len - m + 1, 1);
        infint_detail::Scratch s(size_t(lq) + m);
        W *q = s, *rem = q + lq;
        if (len < m) { q[0] = 0; std::copy(v, v + len, rem); infint_detail::zero(rem + len, m - len); }
        else { infint_detail::divRem(q, rem, v, len, p.data(), m, radixDiv(r, j)); }
        toBlocks(out, cnt, rem, m, j - 1, true, r);
        toBlocks(out, cnt, q, lq, j - 1, pad, r);}
    // The fraction words of a level-i node of the scaled remainder tree: the leaf power's words plus SCALED_GUARD, plus the words of every power from level SCALED_LEAF below i, so that a split by p_(i-1) scales the error by less than one.
    static int radixFrac(Radix &r, int i) {
        int f = int(radixPow(r, infint_detail::SCALED_LEAF).size()) + infint_detail::SCALED_GUARD;
        for (int k = infint_detail::SCALED_LEAF; k < i; ++k) { f += int(radixPow(r, k).size()); }
        return f;}
    // Level i > SCALED_LEAF of the tree: the cyclic plan (len > frac(i)) of a fraction times p_(i-1) and, with an FFT plan, the kept spectrum of p_(i-1); kept for the process.
    static Radix::Tree &radixSplit(Radix &r, int i) {
        if (int(r.split.size()) <= i) { r.split.resize(size_t(i) + 1); }
        Radix::Tree &t = r.split[size_t(i)];
        if (!t.frac) {
            const vector<W> &p = radixPow(r, i - 1); int m = int(p.size());
            t.frac = radixFrac(r, i); t.plan = infint_detail::cyclicPlan(t.frac, m, t.frac + 1);
            if (t.plan.p.lg) { t.buf.resize(size_t(infint_detail::Spectrum::words(t.plan.p))); t.spec.take(t.buf.data(), t.plan.p, p.data(), m, t.frac); }}
        return t;}
    // The top level j of a tree: buf starts with inv (frac(j) + 2 words), the reciprocal of p_j (m words) normalized and padded to frac(j) + 1 words, shifted back, so inv is within 2^64 below B^(m + frac(j) + 1) / p_j,
    // then its spectrum for operands of up to m + 1 words (plan, when an FFT plan exists) and the cyclic spectrum of p_j for remainders (rem, len > m); kept for the process.
    static Radix::Root &radixRoot(Radix &r, int j) {
        if (int(r.root.size()) <= j) { r.root.resize(size_t(j) + 1); }
        Radix::Root &t = r.root[size_t(j)];
        if (!t.frac) {
            const vector<W> &p = radixPow(r, j); int m = int(p.size()), f = radixFrac(r, j), k = f + 1, s = std::countl_zero(p.back());
            infint_detail::Scratch d(2 * size_t(k) + 1);
            W *x = d + k;
            infint_detail::zero(d, k - m);
            if (s) { infint_detail::shl(d + (k - m), p.data(), m, s); } else { std::copy(p.begin(), p.end(), d.p + (k - m)); }
            infint_detail::invert(x, d, k); x[k] = 1;
            t.frac = f; t.plan = infint_detail::fftPlan(m + 1, k + 1, m + k + 2, false); t.rem = infint_detail::cyclicPlan(m, m, m + 1);
            t.buf.resize(size_t(k) + 1 + size_t(infint_detail::Spectrum::words(t.plan)) + size_t(infint_detail::Spectrum::words(t.rem.p)));
            if (s) { infint_detail::shl(t.buf.data(), x, k + 1, s); } else { std::copy(x, x + k + 1, t.buf.data()); }
            W *b = t.buf.data() + k + 1;
            if (t.plan.lg) { t.inv.take(b, t.plan, t.buf.data(), k + 1, m + 1); b += infint_detail::Spectrum::words(t.plan); }
            if (t.rem.p.lg) { t.mod.take(b, t.rem.p, p.data(), m, m); }}
        return t;}
    // T: O(M(L) log(L)) for L = 2^i blocks, M: O(1) beyond the caller's buffers; the 2^i blocks at out of the level-i fraction fr (frac(i) words of frac(N / (BP^offset p_i)), within 2 + top - i units either way): leaves
    // extract RADIX blocks as integer parts of x BP, ... and settle a residue within 2^-120 of an integer by the block below; a node splits into the low child's words [m, frac(i)) of F p_(i-1) mod B^len - 1 and the high child's top words of fr.
    static void scaledTree(W *out, const W *fr, int i, W *lo, W *prod, W below, Radix &r) {
        if (i == infint_detail::SCALED_LEAF) {
            int f = radixFrac(r, i);
            std::copy(fr, fr + f, prod);
            for (int k = infint_detail::RADIX - 1; k >= 0; --k) { out[k] = infint_detail::mulWord(prod, prod, f, r.bp); }
            W hi = prod[f - 1], next = prod[f - 2];
            if (hi == ~W(0) && next >= ~W(0) - 255 && below == 0) { for (int k = 0; k < infint_detail::RADIX && ++out[k] == r.bp; ++k) { out[k] = 0; } }
            else if (hi == 0 && next < 256 && below == r.bp - 1) { for (int k = 0; k < infint_detail::RADIX && out[k]-- == 0; ++k) { out[k] = r.bp - 1; } }
            return;}
        Radix::Tree &t = radixSplit(r, i); const vector<W> &p = radixPow(r, i - 1); int m = int(p.size()), half = 1 << (i - 1), fl = t.frac - m;
        if (t.plan.p.lg) { infint_detail::fftWith(prod, t.spec, fr, t.frac, true); } else { infint_detail::mulCyclic(prod, t.plan, fr, t.frac, p.data(), m); }
        std::copy(prod + m, prod + t.frac, lo);
        scaledTree(out, lo, i - 1, lo + fl, prod, below, r);
        scaledTree(out + half, fr + m, i - 1, lo + fl, prod, out[half - 1], r);}
    // T: O(M(n) log(n)), M: O(n); the 2^(j + 1) blocks at out of the len-word magnitude w in [p_j, p_(j + 1)), p_j of m words, by the scaled remainder tree (Bernstein): one Barrett split w = Q p_j + R, Q from the
    // top m + 1 words of w times inv (within two below, settled by the cyclic remainder), then the trees of R and Q from their fractions, the words [m + 1, m + 1 + frac(j)) of R inv and Q inv; a Q below p_(j-1) by the division tree.
    static void scaledBlocks(W *out, const W *w, int len, int j, Radix &r) {
        Radix::Root &rt = radixRoot(r, j); const vector<W> &p = radixPow(r, j);
        int m = int(p.size()), f = rt.frac, il = f + 2, nt = min(len, m + 1), k = len - nt, qn = len + 1 - m, qm = min(qn, m), rl = rt.rem.len, pw = m + il + 1;
        size_t lo = 0, pl = size_t(radixFrac(r, infint_detail::SCALED_LEAF));
        for (int i = infint_detail::SCALED_LEAF + 1; i <= j; ++i) { Radix::Tree &t = radixSplit(r, i); lo += size_t(t.frac - int(radixPow(r, i - 1).size())); pl = max(pl, size_t(t.plan.len)); }
        infint_detail::Scratch s(2 * size_t(pw) + size_t(m) + 1 + 2 * size_t(rl) + lo + pl);
        W *bq = s, *br = bq + pw, *q = br + pw, *res = q + m + 1, *prod = res + rl, *lob = prod + rl, *pb = lob + lo;
        auto times = [&](W *dst, const W *a, int n) {
            if (rt.plan.lg) { infint_detail::fftWith(dst, rt.inv, a, n, false); } else { infint_detail::mulAny(dst, a, n, rt.buf.data(), il); }
            infint_detail::zero(dst + n + il, pw - n - il);};
        times(bq, w + k, nt);
        std::copy(bq + (m + f + 1 - k), bq + (nt + il), q);
        infint_detail::foldMod1(res, rl, w, len);
        if (rt.rem.p.lg) { infint_detail::fftWith(prod, rt.mod, q, qm, true); infint_detail::canonical(prod, rl); } else { infint_detail::mulCyclic(prod, rt.rem, q, qm, p.data(), m); }
        infint_detail::subMod1(res, res, prod, rl);
        while (infint_detail::cmp(res, infint_detail::norm(res, rl), p.data(), m) >= 0) { infint_detail::subFrom(res, rl, p.data(), m); infint_detail::addWord(q, qn, 1); }
        times(br, res, m);
        scaledTree(out, br + m + 1, j, lob, pb, 0, r);
        const vector<W> &h = radixPow(r, j - 1);
        if (infint_detail::cmp(q, infint_detail::norm(q, qn), h.data(), int(h.size())) < 0) { int c = 0; toBlocks(out + (1 << j), c, q, qn, j - 1, true, r); return; }
        times(bq, q, qm);
        scaledTree(out + (1 << j), bq + m + 1, j, lob, pb, 0, r);}
    // Little-endian blocks of the len-word magnitude w into out (room for 4 len + 4); returns the count without leading zero blocks: the scaled remainder tree from SCALED_TREE words, else the division tree.
    static int toBlocks(W *out, const W *w, int len, Radix &r) {
        infint_detail::Scratch v(size_t(max(len, 1)));
        std::copy(w, w + len, v.p);
        len = infint_detail::norm(v, len);
        int j = -1, cnt = 0;
        if (len > infint_detail::PRINT_LEAF) {
            while (true) {
                const vector<W> &p = radixPow(r, j + 1);
                if (infint_detail::cmp(v, len, p.data(), int(p.size())) < 0) { break; }
                ++j;}}
        if (len >= infint_detail::SCALED_TREE && j >= infint_detail::SCALED_LEAF) { scaledBlocks(out, v, len, j, r); cnt = 2 << j; }
        else { toBlocks(out, cnt, v, len, j, false, r); }
        while (cnt && out[cnt - 1] == 0) { --cnt; }
        return cnt;}

    static ulng dec8(ulng v) {
        v = (v & 0x0F0F0F0F0F0F0F0FULL) * 2561 >> 8;
        v = (v & 0x00FF00FF00FF00FFULL) * 6553601 >> 16;
        return (v & 0x0000FFFF0000FFFFULL) * 42949672960001ULL >> 32;}
    // All eight bytes are decimal digits (each high nibble 3, and still 3 after adding 6).
    static bool decWord(ulng w) { return ((w & 0xF0F0F0F0F0F0F0F0ULL) | (((w + 0x0606060606060606ULL) & 0xF0F0F0F0F0F0F0F0ULL) >> 4)) == 0x3333333333333333ULL; }
    // All eight bytes are hex digits: none above 0x7F and each '0'-'9' or, with bit 5 set, 'a'-'f'.
    static bool hexWord(ulng w) {
        constexpr ulng H = 0x8080808080808080ULL, L = 0x0101010101010101ULL;
        auto ge = [](ulng x, ulng k) { return ((x | H) - k * L) & H; };   // top bit of each byte: byte >= k (bytes below 0x80)
        ulng f = w | 0x2020202020202020ULL;
        return !(w & H) && ((ge(w, '0') & ~ge(w, '9' + 1)) | (ge(f, 'a') & ~ge(f, 'f' + 1))) == H;}
    // The value of the eight hex digits in w (most significant first in memory), given hexWord(w).
    static uint hex8(ulng w) {
        w = (w & 0x0F0F0F0F0F0F0F0FULL) + 9 * ((w & 0x4040404040404040ULL) >> 6);
        w = ((w << 4) | (w >> 8)) & 0x00FF00FF00FF00FFULL;
        w = ((w << 8) | (w >> 16)) & 0x0000FFFF0000FFFFULL;
        return uint((w << 16) | (w >> 32));}
    // The len (1-8) bytes at s right-aligned in an eight-byte group (memory order) under '0' padding, from in-bounds loads only (two overlapping, or the first, middle and last byte).
    static ulng group8(const char *s, int len) {
        ulng pad = len == 8 ? 0 : 0x3030303030303030ULL >> (8 * len), g;
        if (len >= 4) { uint a, b; std::memcpy(&a, s, 4); std::memcpy(&b, s + len - 4, 4); g = ulng(a) << (8 * (8 - len)) | ulng(b) << 32; }
        else { g = ulng(uint8_t(s[0])) << (8 * (8 - len)) | ulng(uint8_t(s[len / 2])) << (8 * (8 - len + len / 2)) | ulng(uint8_t(s[len - 1])) << 56; }
        return g | pad;}
    // The value of the len (1-19) decimal digits at s and true, or false when a byte is not a digit.
    static pair<W, bool> dec19(const char *s, int len) {
        if (len <= 8) { ulng g = group8(s, len); return {dec8(g), decWord(g)}; }
        int b = max(len - 16, 0);
        ulng lo = group8(s + len - 8, 8), mid = group8(s + b, len - 8 - b), v = dec8(mid) * 100000000 + dec8(lo);
        if (!b) { return {v, decWord(mid) & decWord(lo)}; }
        ulng top = group8(s, b);
        return {v + dec8(top) * 10000000000000000ULL, decWord(top) & decWord(mid) & decWord(lo)};}
    // The value of the len (1-16) hex digits at s (either case) and true, or false when a byte is not a hex digit (returned in registers: no address-taken local).
    static pair<W, bool> hex16(const char *s, int len) {
#ifdef __AVX2__
        // A byte above ' ' is a hex digit exactly when its value d prints back as the byte with bit 5 set (checked over all bytes).
        __m128i x = len == 16 ? _mm_loadu_si128(reinterpret_cast<const __m128i *>(s)) : _mm_set_epi64x(lng(group8(s + max(len - 8, 0), min(len, 8))), lng(len > 8 ? group8(s, len - 8) : 0x3030303030303030ULL));
        __m128i d = _mm_add_epi8(_mm_and_si128(x, _mm_set1_epi8(0x0F)), _mm_and_si128(_mm_cmpgt_epi8(x, _mm_set1_epi8('9')), _mm_set1_epi8(9)));
        __m128i back = _mm_shuffle_epi8(_mm_setr_epi8('0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'), d);
        __m128i ok = _mm_and_si128(_mm_cmpeq_epi8(back, _mm_or_si128(x, _mm_set1_epi8(0x20))), _mm_cmpgt_epi8(x, _mm_set1_epi8(' ')));
        d = _mm_maddubs_epi16(d, _mm_set1_epi16(0x0110));
        W v = __builtin_bswap64(ulng(_mm_cvtsi128_si64(_mm_packus_epi16(d, d)))); bool valid = _mm_movemask_epi8(ok) == 0xFFFF;
#else
        ulng lo = group8(s + max(len - 8, 0), min(len, 8)), hi = len > 8 ? group8(s, len - 8) : 0x3030303030303030ULL;
        W v = ulng(hex8(hi)) << 32 | hex8(lo); bool valid = hexWord(lo) & hexWord(hi);
#endif
        return {v, valid};}
    // The eight decimal digits of v < 10^8 as bytes in memory order, most significant first: 4 + 4, 2 + 2 and 1 + 1 digits split in lanes by exact reciprocal products.
    static ulng dec8Chars(uint v) {
        ulng x = v / 10000 | ulng(v % 10000) << 32;
        ulng q = (x * 10486 >> 20) & 0x0000007F0000007FULL; x = q | (x - 100 * q) << 16;
        q = (x * 103 >> 10) & 0x000F000F000F000FULL; x = q | (x - 10 * q) << 8;
        return x + 0x3030303030303030ULL;}
    // The eight hex digits of v as bytes in memory order, most significant first; alpha is 'A' - '9' - 1 or 'a' - '9' - 1.
    static ulng hex8Chars(uint v, int alpha) {
        ulng w = v;
        w = (w | (w << 16)) & 0x0000FFFF0000FFFFULL;
        w = (w | (w << 8)) & 0x00FF00FF00FF00FFULL;
        w = (w | (w << 4)) & 0x0F0F0F0F0F0F0F0FULL;
        return __builtin_bswap64((w + 0x3030303030303030ULL) + ulng(alpha) * (((w + 0x3636363636363636ULL) & 0x4040404040404040ULL) >> 6));}
    // The last cnt (1-8) bytes of the eight-byte group g (memory order) at o, by in-bounds stores only.
    static void putTail(char *o, int cnt, ulng g) {
        if (cnt >= 4) { uint a = uint(g >> (8 * (8 - cnt))), b = uint(g >> 32); std::memcpy(o, &a, 4); std::memcpy(o + cnt - 4, &b, 4); return; }
        o[0] = char(g >> (8 * (8 - cnt))); o[cnt / 2] = char(g >> (8 * (8 - cnt + cnt / 2))); o[cnt - 1] = char(g >> 56);}
    // The 16 hex digits of v at o (uppercase unless lower); returns the end.
    static char *hex16Chars(char *o, W v, bool lower) {
#ifdef __AVX2__
        __m128i x = _mm_cvtsi64_si128(lng(__builtin_bswap64(v))), m = _mm_set1_epi8(0x0F);
        x = _mm_unpacklo_epi8(_mm_and_si128(_mm_srli_epi16(x, 4), m), _mm_and_si128(x, m));
        __m128i dig = lower ? _mm_setr_epi8('0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f') : _mm_setr_epi8('0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F');
        _mm_storeu_si128(reinterpret_cast<__m128i *>(o), _mm_shuffle_epi8(dig, x));
#else
        ulng hi = hex8Chars(uint(v >> 32), lower ? 39 : 7), lo = hex8Chars(uint(v), lower ? 39 : 7);
        std::memcpy(o, &hi, 8); std::memcpy(o + 8, &lo, 8);
#endif
        return o + 16;}
    // The cnt hex digits of the normalized k-word magnitude w at o (uppercase unless lower), by in-bounds stores only: the top word's 1-16 digits, then 16 per lower word.
    static void writeHex(char *o, int cnt, const W *w, int k, bool lower) {
        int d = cnt - 16 * (k - 1);
#ifdef __AVX2__
        char g[16]; hex16Chars(g, w[k - 1], lower);   // the top word's groups from one vector conversion, kept in registers
        ulng hi, lo; std::memcpy(&hi, g, 8); std::memcpy(&lo, g + 8, 8);
#else
        ulng lo = hex8Chars(uint(w[k - 1]), lower ? 39 : 7), hi = d > 8 ? hex8Chars(uint(w[k - 1] >> 32), lower ? 39 : 7) : 0;
#endif
        if (d <= 8) { putTail(o, d, lo); }
        else { putTail(o, d - 8, hi); std::memcpy(o + d - 8, &lo, 8); }
        for (int i = k - 2; i >= 0; --i, d += 16) { hex16Chars(o + d, w[i], lower); }}
    // The decimal digits of v at o without leading zeros (one digit for zero); returns the end.
    static char *writeDec(char *o, ulng v) {
        auto lead = [&](uint x) { ulng g = dec8Chars(x); int d = max(1, 8 - std::countr_zero(g ^ 0x3030303030303030ULL) / 8); putTail(o, d, g); o += d; };
        if (v < 100000000) { lead(uint(v)); return o; }
        ulng hi = v / 100000000, lo = dec8Chars(uint(v % 100000000));
        if (hi < 100000000) { lead(uint(hi)); }
        else { lead(uint(hi / 100000000)); ulng mid = dec8Chars(uint(hi % 100000000)); std::memcpy(o, &mid, 8); o += 8; }
        std::memcpy(o, &lo, 8); return o + 8;}
#ifdef __AVX2__
    // The 16 decimal digits of hi * 10^8 + lo (both below 10^8) as bytes, most significant first: 32-bit lanes x / 10^4 and x % 10^4, then
    // 16-bit lanes / 100 and % 100, then bytes / 10 and % 10, by multiply-shift reciprocals.
    static __m128i dec16Chars(W hi, W lo) {
        __m128i x = _mm_set_epi64x(lng(lo), lng(hi)), q4 = _mm_srli_epi64(_mm_mul_epu32(x, _mm_set1_epi64x(0xD1B71759)), 45);
        __m128i y = _mm_or_si128(q4, _mm_slli_epi64(_mm_sub_epi64(x, _mm_mul_epu32(q4, _mm_set1_epi64x(10000))), 32));
        __m128i h = _mm_srli_epi16(_mm_mulhi_epu16(y, _mm_set1_epi32(5243)), 3);
        __m128i z = _mm_or_si128(h, _mm_slli_epi32(_mm_sub_epi16(y, _mm_mullo_epi16(h, _mm_set1_epi32(100))), 16));
        __m128i d = _mm_srli_epi16(_mm_mullo_epi16(z, _mm_set1_epi16(103)), 10);
        return _mm_add_epi8(_mm_or_si128(d, _mm_slli_epi16(_mm_sub_epi16(z, _mm_mullo_epi16(d, _mm_set1_epi16(10))), 8)), _mm_set1_epi8('0'));}
#endif
    // The decimal digits of v at o without leading zeros (one digit for zero), 24 bytes of room: below 100 a table pair, below 10^8 one group, else no
    // branch on the length, the digits shifted by the leading zeros (AVX2: the top four by one store, the low sixteen by a byte shuffle); returns the end.
    static char *writeDec24(char *o, ulng v) {
        if (v < 100) { std::memcpy(o, DIGITS2 + 2 * v + (v < 10), 2); return o + 1 + (v >= 10); }
        int t = std::bit_width(v) * 1233 >> 12, len = t + (v >= POW10[size_t(t)]) + !v;
        if (v < 100000000) { ulng g = dec8Chars(uint(v)); int z = std::countr_zero((g ^ 0x3030303030303030ULL) | 1ULL << 56) >> 3; g >>= 8 * z; std::memcpy(o, &g, 8); return o + 8 - z; }
        ulng r = v % 10000000000000000ULL;
#ifdef __AVX2__
        alignas(32) static constexpr char SHIFT[32] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
        int z = 20 - len;   // leading zeros of the 20 digits
        uint top = uint(dec8Chars(uint(v / 10000000000000000ULL)) >> 32) >> (8 * min(z, 3));   // the top four digits from the first nonzero one
        std::memcpy(o, &top, 4);
        _mm_storeu_si128(reinterpret_cast<__m128i *>(o + max(4 - z, 0)), _mm_shuffle_epi8(dec16Chars(r / 100000000, r % 100000000), _mm_loadu_si128(reinterpret_cast<const __m128i *>(SHIFT + max(z - 4, 0)))));
#else
        W g[5] = {dec8Chars(uint(v / 10000000000000000ULL)), dec8Chars(uint(r / 100000000)), dec8Chars(uint(r % 100000000)), 0, 0};
        int z = 24 - len, s = 8 * (z & 7);
        const W *a = g + z / 8;   // the words from the first digit's, indexed rather than selected: a selection compiles to branches
        W w0 = W((ulll(a[1]) << 64 | a[0]) >> s), w1 = W((ulll(a[2]) << 64 | a[1]) >> s), w2 = a[2] >> s;
        std::memcpy(o, &w0, 8); std::memcpy(o + 8, &w1, 8); std::memcpy(o + 16, &w2, 8);   // three stores: a 16-byte store built through memory would block forwarding
#endif
        return o + len;}
    // The 19 decimal digits of v < 10^19 at o, leading zeros included: 3 digits, then 16 (vector lanes with AVX2); returns the end.
    static char *dec19Chars(char *o, W v) {
        W q = v / 10000000000000000ULL, r = v - q * 10000000000000000ULL, hi = r / 100000000, lo = r % 100000000;
        o[0] = char('0' + q / 100); o[1] = char('0' + q / 10 % 10); o[2] = char('0' + q % 10);
#ifdef __AVX2__
        _mm_storeu_si128(reinterpret_cast<__m128i *>(o + 3), dec16Chars(hi, lo));
#else
        ulng a = dec8Chars(uint(hi)), c = dec8Chars(uint(lo));
        std::memcpy(o + 3, &a, 8); std::memcpy(o + 11, &c, 8);
#endif
        return o + 19;}
    // The decimal digits of the two-word magnitude hi:lo (hi > 0) at o, 44 bytes of room: below 10^38 one Moller-Granlund step at 10^19, else the top digit first.
    static char *writeDec2(char *o, W hi, W lo) {
        constexpr W E19 = 10000000000000000000ULL, INV = W(((WW(~E19) << 64) | ~W(0)) / E19);
        constexpr WW E38 = WW(E19) * E19;
        WW v = WW(hi) << 64 | lo;
        bool full = v >= E38;
        if (full) { int t = 1 + (v >= 2 * E38) + (v >= 3 * E38); *o++ = char('0' + t); v -= WW(t) * E38; }
        W q, r = infint_detail::div2by1(q, W(v >> 64), W(v), E19, INV);
        if (full) { o = dec19Chars(o, q); }
        else { o = writeDec24(o, q); }
        return dec19Chars(o, r);}
    // The decimal text of cnt >= 2 little-endian 19-digit blocks at o: the top block without leading zeros, then each lower one padded to 19 digits.
    [[gnu::noinline]] static void writeDecBlocks(char *o, const W *blk, int cnt) {
        o = writeDec(o, blk[cnt - 1]);
        for (int b = cnt - 2; b >= 0; --b, o += 19) { dec19Chars(o, blk[b]); }}

    // T: O(L), M: O(1); the words of a digit string in base 2^bits or-ed into the zeroed w (L bits / 64 + 1 words); false when a character is not a digit of the base.
    static bool parsePow2(W *w, string_view s, int bits) {
        int len = int(s.size()), i = 0;
        if (bits == 4) {
            if (int top = len % 8, j = len - top; top) {   // the top 1-7 digits as one group padded with '0'
                ulng cur = group8(s.data(), top);
                if (!hexWord(cur)) { return false; }
                w[j / 16] |= W(hex8(cur)) << (32 * (j / 8 % 2));}
#ifdef __AVX2__
            __m256i m0f = _mm256_set1_epi8(0x0F), v9 = _mm256_set1_epi8('9'), w16 = _mm256_set1_epi16(0x0110), w256 = _mm256_set1_epi32(0x00010100);
            __m256i rev = _mm256_setr_epi32(6, 4, 2, 0, 0, 0, 0, 0), ok = _mm256_set1_epi8(-1), zero = _mm256_setzero_si256();
            for (; i + 32 <= len; i += 32) {
                __m256i x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(s.data() + len - i - 32));
                __m256i dig = _mm256_cmpeq_epi8(_mm256_subs_epu8(_mm256_sub_epi8(x, _mm256_set1_epi8('0')), _mm256_set1_epi8(9)), zero);
                __m256i alp = _mm256_cmpeq_epi8(_mm256_subs_epu8(_mm256_sub_epi8(_mm256_or_si256(x, _mm256_set1_epi8(0x20)), _mm256_set1_epi8('a')), _mm256_set1_epi8(5)), zero);
                ok = _mm256_and_si256(ok, _mm256_or_si256(dig, alp));
                x = _mm256_add_epi8(_mm256_and_si256(x, m0f), _mm256_and_si256(_mm256_cmpgt_epi8(x, v9), _mm256_set1_epi8(9)));
                x = _mm256_madd_epi16(_mm256_maddubs_epi16(x, w16), w256);
                __m256i y = _mm256_permutevar8x32_epi32(_mm256_or_si256(_mm256_slli_epi32(x, 16), _mm256_srli_epi64(x, 32)), rev);
                _mm_storeu_si128(reinterpret_cast<__m128i *>(w + i / 16), _mm256_castsi256_si128(y));}
            if (_mm256_movemask_epi8(ok) != -1) { return false; }
#endif
            for (; i + 8 <= len; i += 8) {
                ulng cur; std::memcpy(&cur, s.data() + len - i - 8, 8);
                if (!hexWord(cur)) { return false; }
                w[i / 16] |= W(hex8(cur)) << (32 * (i / 8 % 2));}
            return true;}
        for (; i < len; ++i) {
            uint d = DIGIT_VALUE[size_t(uint8_t(s[size_t(len - i - 1)]))]; int bit = i * bits;
            if (d >> bits) { return false; }
            w[bit / 64] |= W(d) << (bit % 64);
            if (bit % 64 + bits > 64) { w[bit / 64 + 1] |= W(d) >> (64 - bit % 64); }}
        return true;}
    // T: O(L) for power-of-two bases, O(M(L) * log(L)) otherwise, M: O(L / w); optional sign, digits of base 2-36 (either case) or, in bases up
    // to 23, "inf"; false and no change when malformed.
    bool read(string_view s, uint base = 10) {
        assert(base >= 2 && base <= 36);
        int sign = 1;
        if (!s.empty() && (s[0] == '+' || s[0] == '-')) { sign = s[0] == '-' ? -1 : 1; s.remove_prefix(1); }
        int len = int(s.size());
        auto done = [&](W lo, W hi) { int k = hi ? 2 : lo != 0; is_inf = false; n.setSize(k); n.data()[0] = lo; n.data()[1] = hi; sgn = k ? sign : 1; return true; };
        if (base == 16 && len >= 1 && len <= 32) {   // short tokens: one or two words from in-bounds groups
            auto [lo, ok] = hex16(s.data() + max(len - 16, 0), min(len, 16));
            if (ok && len <= 16) { return done(lo, 0); }
            if (ok) { auto [hi, top] = hex16(s.data(), len - 16); if (top) { return done(lo, hi); } }}
        if (base == 10 && len >= 1 && len <= 19) { auto [v, ok] = dec19(s.data(), len); if (ok) { return done(v, 0); } }
        return readRest(s, std::clamp(base, 2u, 36u), sign);}
    // The rest of read after the sign, out of line so the short tokens above need no frame: "inf", leading zeros, power-of-two bases, one word, decimal blocks, fromDigits.
    [[gnu::noinline]] bool readRest(string_view s, uint base, int sign) {
        if (s.empty()) { return false; }
        if (base <= 23 && s.size() == 3 && (s[0] | 32) == 'i' && (s[1] | 32) == 'n' && (s[2] | 32) == 'f') { sgn = sign; is_inf = true; n.clear(); return true; }
        while (s.size() > 1 && s[0] == '0') { s.remove_prefix(1); }
        int len = int(s.size());
        if (std::has_single_bit(base)) {
            int bits = std::countr_zero(base), words = int((size_t(len) * size_t(bits) + 63) / 64);
            if (words <= Words::INLINE + 1) {   // a top digit below base / 2 can leave the fifth word zero
                W tmp[Words::INLINE + 1] = {};
                if (!parsePow2(tmp, s, bits)) { return false; }
                is_inf = false; n.assign(tmp, infint_detail::norm(tmp, words));}
            else {
                Words v; v.assign(words, 0);
                if (!parsePow2(v.data(), s, bits)) { return false; }
                is_inf = false; n = std::move(v);}}
        else if (base == 10) {   // 19-digit blocks from the end, each checked by three in-bounds groups, the top block of 1-19 digits by dec19
            int cnt = (len + 18) / 19;
            auto [top, ok] = dec19(s.data(), len - 19 * (cnt - 1));
            infint_detail::Scratch blk(size_t(cnt) + 0);
            for (int b = 0; b + 1 < cnt; ++b) {
                const char *p = s.data() + len - 19 * (b + 1);
                ulng x, y, z; std::memcpy(&x, p, 8); std::memcpy(&y, p + 8, 8); std::memcpy(&z, p + 11, 8);
                ok &= decWord(x) & decWord(y) & decWord(z);
                blk[b] = (dec8(x) * 100000000 + dec8(y)) * 1000 + ulng(p[16] - '0') * 100 + ulng(p[17] - '0') * 10 + ulng(p[18] - '0');}
            if (!ok) { return false; }
            is_inf = false; blk[cnt - 1] = top;
            setBlocks(blk, cnt, radix(10));}
        else {
            if (std::any_of(s.begin(), s.end(), [&](char c) { return DIGIT_VALUE[size_t(uint8_t(c))] >= base; })) { return false; }
            is_inf = false;
            if (len <= 12) {   // one word
                W v = 0;
                for (char c : s) { v = v * base + DIGIT_VALUE[size_t(uint8_t(c))]; }
                n.setSize(1); n[0] = v;}
            else { fromDigits(len, base, [&](int i) { return uint(DIGIT_VALUE[size_t(uint8_t(s[size_t(i)]))]); }); }}
        trim(); sgn = isNil() ? 1 : sign;
        return true;}
    // The cnt digits of the magnitude w in base 2^bits, most significant first, at out.
    static void writePow2(char *out, int cnt, const W *w, int len, int bits, bool lower) {
        if (bits == 4) {
            int i = 0;
#ifdef __AVX2__
            char alpha = lower ? 39 : 7;   // 'a' - '9' - 1 or 'A' - '9' - 1
            __m256i m16 = _mm256_set1_epi64x(0x0000FFFF0000FFFFLL), m8 = _mm256_set1_epi64x(0x00FF00FF00FF00FFLL), m4 = _mm256_set1_epi64x(0x0F0F0F0F0F0F0F0FLL);
            __m256i rev = _mm256_setr_epi8(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
            for (; i + 32 < cnt; i += 32) {
                __m256i cur = _mm256_cvtepu32_epi64(_mm_loadu_si128(reinterpret_cast<const __m128i *>(w + i / 16)));
                cur = _mm256_and_si256(_mm256_or_si256(cur, _mm256_slli_epi64(cur, 16)), m16);
                cur = _mm256_and_si256(_mm256_or_si256(cur, _mm256_slli_epi64(cur, 8)), m8);
                cur = _mm256_and_si256(_mm256_or_si256(cur, _mm256_slli_epi64(cur, 4)), m4);
                __m256i alp = _mm256_cmpgt_epi8(cur, _mm256_set1_epi8(9));
                cur = _mm256_add_epi8(_mm256_add_epi8(cur, _mm256_set1_epi8('0')), _mm256_and_si256(alp, _mm256_set1_epi8(alpha)));
                cur = _mm256_shuffle_epi8(cur, rev); cur = _mm256_permute2x128_si256(cur, cur, 1);
                _mm256_storeu_si256(reinterpret_cast<__m256i *>(out + cnt - i - 32), cur);}
#endif
            writeHex(out, cnt - i, w + i / 16, (cnt - i + 15) / 16, lower);   // the top 1-32 digits, all of them without AVX2
            return;}
        const char *dig = lower ? DIGITS_LOWER : DIGITS;
        for (int i = 0; i < cnt; ++i) {
            int bit = i * bits; W d = w[bit / 64] >> (bit % 64);
            if (bit % 64 + bits > 64 && bit / 64 + 1 < len) { d |= w[bit / 64 + 1] << (64 - bit % 64); }
            out[cnt - 1 - i] = dig[d & ((W(1) << bits) - 1)];}}
    // The digits of a magnitude of bits bits at k (1-5) bits per digit, by constant divisors (a runtime k would cost a division).
    static int pow2Digits(int bits, int k) {
        switch (k) {
            case 1: return bits;
            case 2: return (bits + 1) / 2;
            case 3: return (bits + 2) / 3;
            case 4: return (bits + 3) / 4;
            default: return (bits + 4) / 5;}}
    // T: O(1), M: O(1); an upper bound on the length toChars writes in base 2-36, sign included.
    int charsBound(uint base = 10) const {
        assert(base >= 2 && base <= 36);
        if (is_inf) { return 4; }
        return pow2Digits(max(bitLength(*this), 1), std::bit_width(std::clamp(base, 2u, 36u)) - 1) + 1;}
    // T: O(L) for power-of-two bases and one-word values, O(M(L) * log(L)) otherwise, M: O(L / w); the text of toString into [first, last): the end
    // pointer, or last with errc::value_too_large and nothing written when the room is short.
    std::to_chars_result toChars(char *first, char *last, uint base = 10, bool lower = false) const {
        assert(base >= 2 && base <= 36);
        int k = n.size(), neg = sgn == -1;
        if (base == 16 && !is_inf && uint(k - 1) < 2 && last - first > 32) {   // one or two words (zero as one zero word) with room for two whole groups: the top word shifted to its first digit, then the low word (past the end for one word)
            int top = 16 - (std::countl_zero(n[k - 1] | 1) >> 2);
            *first = '-'; first += neg;
            hex16Chars(first, n[k - 1] << (64 - 4 * top), lower); hex16Chars(first + top, n[0], lower);
            return {first + top + 16 * (k - 1), std::errc()};}
        if (base == 10 && !is_inf && k == 1 && last - first > 20) {   // one word with room for 20 digits and a sign, by writeDec24 when 24 bytes remain (the base first: a size test first would be mispredicted in other bases)
            *first = '-'; first += neg;
            return {last - first >= 24 ? writeDec24(first, n[0]) : writeDec(first, n[0]), std::errc()};}
        if (base == 10 && !is_inf && k == 2 && last - first > 44) {   // two words with room for 44 bytes and a sign
            *first = '-'; first += neg;
            return {writeDec2(first, n[1], n[0]), std::errc()};}
        if (base == 16 && !is_inf && uint(k - 1) < 4 && n[k - 1]) {   // one to four words in the exact room (the one-zero-word zero excluded)
            int cnt = 16 * k - (std::countl_zero(n[k - 1]) >> 2);
            if (last - first < cnt + neg) { return {last, std::errc::value_too_large}; }
            *first = '-'; first += neg;
            writeHex(first, cnt, n.data(), k, lower);
            return {first + cnt, std::errc()};}
        return toCharsRest(first, last, std::clamp(base, 2u, 36u), lower);}
    // The rest of toChars, out of line so the short values above need no frame: the sentinel, zero, power-of-two bases, one word, the radix blocks.
    [[gnu::noinline]] std::to_chars_result toCharsRest(char *first, char *last, uint base, bool lower) const {
        auto put = [&](const char *s, int len) -> std::to_chars_result {
            if (last - first < len) { return {last, std::errc::value_too_large}; }
            std::memcpy(first, s, size_t(len));
            return {first + len, std::errc()};};
        if (is_inf) { return sgn == -1 ? put("-inf", 4) : put("inf", 3); }
        if (isNil()) { return put("0", 1); }
        int neg = sgn == -1;
        const char *dig = lower ? DIGITS_LOWER : DIGITS;
        if (std::has_single_bit(base)) {
            int b = std::countr_zero(base), cnt = pow2Digits(bitLength(*this), b);
            if (last - first < cnt + neg) { return {last, std::errc::value_too_large}; }
            if (neg) { *first++ = '-'; }
            writePow2(first, cnt, n.data(), n.size(), b, lower);
            return {first + cnt, std::errc()};}
        if (n.size() == 1) {   // one word
            char buf[65]; W v = n[0]; int len = 0;
            buf[0] = '-';
            if (base == 10) { len = int(writeDec(buf + 1, v) - buf - 1); }
            else { for (; v; v /= base) { buf[1 + len++] = dig[v % base]; } std::reverse(buf + 1, buf + 1 + len); }
            return put(buf + 1 - neg, len + neg);}
        Radix &r = radix(base);
        lng bits = bitLength(*this) - 1, least = (base == 10 ? bits * 1233 >> 12 : bits * r.digits / (64 - r.shift)) + 1;   // digits of 2^bits at least (log10(2) > 1233 / 2^12, base^digits < 2^(64 - shift))
        if (last - first < least + neg) { return {last, std::errc::value_too_large}; }   // short without a conversion
        infint_detail::Scratch blk(4 * size_t(n.size()) + 4);
        int cnt = toBlocks(blk, n.data(), n.size(), r), top = 0;
        if (base == 10) { W v = blk[cnt - 1]; int t = std::bit_width(v) * 1233 >> 12; top = t + (v >= POW10[size_t(t)]); }   // log10(2) ~ 1233 / 2^12, one power to settle
        else { for (W v = blk[cnt - 1]; v; v /= base) { ++top; } }
        int len = top + (cnt - 1) * r.digits;
        if (last - first < len + neg) { return {last, std::errc::value_too_large}; }
        if (neg) { *first++ = '-'; }
        char *end = first + len;
        if (base == 10) { writeDecBlocks(first, blk, cnt); return {end, std::errc()}; }
        char *o = end;
        for (int b = 0; b + 1 < cnt; ++b) {
            W v = blk[b];
            for (int d = 0; d < r.digits; ++d) { *--o = dig[v % base]; v /= base; }}
        for (W v = blk[cnt - 1]; v; v /= base) { *--o = dig[v % base]; }
        return {end, std::errc()};}
    // T: as toChars, M: O(L); uppercase digits unless lower, "-" for negatives, "0" for zero, "inf" / "-inf" for the sentinel.
    string toString(uint base = 10, bool lower = false) const {
        string out(size_t(charsBound(base)), '\0');
        out.resize(size_t(toChars(out.data(), out.data() + out.size(), base, lower).ptr - out.data()));
        return out;}
    // T: O(M(L) * log(L)), M: O(n + out); digits most significant first in base [2, 2^32), {0} for zero.
    vector<uint> toDigits(uint base) const {
        assert(!is_inf && base >= 2);
        base = max(base, 2u);
        if (isNil()) { return {0}; }
        Radix &r = radix(base);
        infint_detail::Scratch blk(4 * size_t(n.size()) + 4);
        int cnt = toBlocks(blk, n.data(), n.size(), r);
        vector<uint> out(size_t(cnt) * size_t(r.digits));
        size_t o = out.size();
        for (int b = 0; b < cnt; ++b) { W v = blk[b]; for (int d = 0; d < r.digits; ++d) { out[--o] = uint(v % base); v /= base; } }
        size_t z = 0;
        while (z + 1 < out.size() && out[z] == 0) { ++z; }
        out.erase(out.begin(), out.begin() + ptrdiff_t(z));
        return out;}

    // Magnitude helpers on words: |this| += |o|, |this| -= |o| (|this| >= |o|), |this| = |o| - |this| (|o| > |this|); o may be *this.
    void addMag(const InfInt &o) {
        int k = max(n.size(), o.n.size());
        if (n.cap <= k) { Words r; r.setSize(k + 1); r[k] = addInto(r.data(), *this, o); if (!r[k]) { r.pop_back(); } n = std::move(r); return; }
        if (n.size() < k) { n.resize(k); }
        W c = infint_detail::add(n.data(), n.data(), k, o.n.data(), o.n.size());
        if (c) { n.push_back(c); }}
    void subMag(const InfInt &o) { infint_detail::sub(n.data(), n.data(), n.size(), o.n.data(), o.n.size()); trim(); }
    void rsubMag(const InfInt &o) {
        int k = n.size(); n.resize(o.n.size());
        infint_detail::sub(n.data(), o.n.data(), o.n.size(), n.data(), k);
        trim();}
    // r (k = max words) = |a| + |b|, returns the carry.
    static W addInto(W *r, const InfInt &a, const InfInt &b) {
        const InfInt &x = a.n.size() >= b.n.size() ? a : b, &y = a.n.size() >= b.n.size() ? b : a;
        return infint_detail::add(r, x.n.data(), x.n.size(), y.n.data(), y.n.size());}
    // a + sb * |b| in one pass over the words; the sentinel and zero cases go through the compound forms.
    static InfInt combine(const InfInt &a, const InfInt &b, int sb) {
        if (small2(a, b)) { return a.low2(a.sgn) + b.low2(sb); }
        if (a.is_inf || b.is_inf || a.isNil() || b.isNil()) { InfInt r = a; if (sb == b.sgn) { r += b; } else { r -= b; } return r; }
        InfInt r;
        if (a.sgn == sb) {
            int k = max(a.n.size(), b.n.size());
            r.n.setSize(k + 1); r.sgn = a.sgn;
            r.n[k] = addInto(r.n.data(), a, b);
            if (!r.n[k]) { r.n.pop_back(); }
            return r;}
        auto c = magCmp(a, b);
        if (c == 0) { return 0; }
        const InfInt &x = c > 0 ? a : b, &y = c > 0 ? b : a;
        r.n.setSize(x.n.size()); r.sgn = c > 0 ? a.sgn : sb;
        infint_detail::sub(r.n.data(), x.n.data(), x.n.size(), y.n.data(), y.n.size());
        r.trim();
        return r;}
    // One or two words each (the sentinel has none) below 2^126: their sum and difference fit 128 bits.
    static bool small2(const InfInt &a, const InfInt &b) { return uint(a.n.size() - 1) < 2 && uint(b.n.size() - 1) < 2 && !((a.high2() | b.high2()) >> 62); }
    // inf + x = inf, inf + (-inf) = 0.
    InfInt &operator+=(const InfInt &o) {
        if (small2(*this, o)) { return *this = low2(sgn) + o.low2(o.sgn); }   // the exact sum in 128 bits
        if (is_inf || o.is_inf) {
            if (is_inf && o.is_inf && sgn != o.sgn) { return *this = 0; }
            if (o.is_inf) { sgn = o.sgn; is_inf = true; }
            n.clear();
            return *this;}
        if (o.isNil()) { return *this; }
        if (isNil()) { return *this = o; }
        if (sgn == o.sgn) { addMag(o); return *this; }
        auto c = magCmp(*this, o);
        if (c == 0) { return *this = 0; }
        if (c > 0) { subMag(o); }
        else { rsubMag(o); sgn = o.sgn; }
        return *this;}
    InfInt &operator-=(const InfInt &o) {
        if (small2(*this, o)) { return *this = low2(sgn) - o.low2(o.sgn); }
        if (this == &o) { return *this = 0; }
        if (is_inf || o.is_inf) {
            if (is_inf && o.is_inf && sgn == o.sgn) { return *this = 0; }
            if (o.is_inf) { sgn = -o.sgn; is_inf = true; }
            n.clear();
            return *this;}
        if (o.isNil()) { return *this; }
        if (isNil()) { *this = o; sgn = -sgn; trim(); return *this; }
        if (sgn != o.sgn) { addMag(o); return *this; }
        auto c = magCmp(*this, o);
        if (c == 0) { return *this = 0; }
        if (c > 0) { subMag(o); }
        else { rsubMag(o); sgn = -sgn; }
        return *this;}
    InfInt &operator++() {
        if (is_inf) { return *this; }
        if (sgn == -1) { sgn = 1; --*this; sgn = isNil() ? 1 : -1; return *this; }
        if (infint_detail::addWord(n.data(), n.size(), 1)) { n.push_back(1); }
        return *this;}
    InfInt &operator--() {
        if (is_inf) { return *this; }
        if (isNil()) { n.assign(1, 1); sgn = -1; return *this; }
        if (sgn == -1) { sgn = 1; ++*this; sgn = -1; return *this; }
        infint_detail::subWord(n.data(), n.size(), 1);
        trim();
        return *this;}
    InfInt operator++(int) { InfInt r = *this; ++*this; return r; }
    InfInt operator--(int) { InfInt r = *this; --*this; return r; }

    template<typename T> requires isScalar<T> static pair<int, ulng> sgnMag(T x) {
        if constexpr (std::is_signed_v<T>) { if (x < 0) { return {-1, ulng(0) - ulng(x)}; } }
        return {1, ulng(x)};}
    // T: O(n), M: O(n); inf * 0 = 0.
    template<typename T> requires isScalar<T> InfInt &operator*=(T o) {
        auto [os, u] = sgnMag(o);
        if (isNil() || u == 0) { return *this = 0; }
        sgn *= os;
        if (is_inf || u == 1) { return *this; }
        if (std::has_single_bit(u)) { return *this <<= std::countr_zero(u); }
        W c = infint_detail::mulWord(n.data(), n.data(), n.size(), u);
        if (c) { n.push_back(c); }
        return *this;}
    // T: O(M(n)), M: O(n); squares when both operands are the same object or equal.
    InfInt &operator*=(const InfInt &o) {
        if (n.size() == 1 && o.n.size() == 1) {   // one word each, a zero stored as one zero word included
            ulll p = ulll(n[0]) * o.n[0];
            sgn = p ? sgn * o.sgn : 1; n[0] = W(p);
            if (W hi = W(p >> 64)) { n.push_back(hi); }
            return *this;}
        if (isNil() || o.isNil()) { return *this = 0; }
        if (is_inf || o.is_inf) { sgn *= o.sgn; is_inf = true; n.clear(); return *this; }
        if (o.fitsWord()) { int os = o.sgn; *this *= o.n[0]; sgn *= os; return *this; }
        if (fitsWord()) { W u = n[0]; int s = sgn; *this = o; *this *= u; sgn *= s; return *this; }
        int s = sgn * o.sgn, k = n.size(), m = o.n.size();
        Words r; r.setSize(k + m);
        if (this == &o || n == o.n) { infint_detail::square(r.data(), n.data(), k); }
        else if (k >= m) { infint_detail::mul(r.data(), n.data(), k, o.n.data(), m); }
        else { infint_detail::mul(r.data(), o.n.data(), m, n.data(), k); }
        n = std::move(r); trim(); sgn = s;
        return *this;}
    // T: O(n), M: O(1); truncating; inf / x = inf, x / inf = 0.
    template<typename T> requires isScalar<T> InfInt &operator/=(T o) {
        auto [os, u] = sgnMag(o);
        assert(u != 0);
        if (is_inf) { sgn *= os; return *this; }
        if (isNil()) { return *this; }
        int s = sgn * os;
        if (std::has_single_bit(u)) { sgn = 1; *this >>= std::countr_zero(u); }
        else { infint_detail::divWord(n.data(), n.data(), n.size(), u); trim(); }
        sgn = isNil() ? 1 : s;
        return *this;}
    // T: O(n), M: O(1); the remainder keeps the dividend's sign; inf % x = 0, x % inf = x.
    template<typename T> requires isScalar<T> InfInt &operator%=(T o) {
        ulng u = sgnMag(o).second;
        assert(u != 0);
        if (is_inf || isNil()) { return *this = 0; }
        int s = sgn;
        W r = std::has_single_bit(u) ? n[0] & (u - 1) : infint_detail::remWord(n.data(), n.size(), u);
        *this = r; sgn = isNil() ? 1 : s;
        return *this;}
    // Signs of a truncating quotient and remainder, including the sentinel rules of / and %; false when the operands settle it.
    static bool divSentinel(const InfInt &a, const InfInt &b, pair<InfInt, InfInt> &out) {
        assert(!b.isNil());
        if (b.isNil()) { out = {0, a}; return true; }
        if (a.is_inf || b.is_inf) {
            if (a.is_inf && b.is_inf) { out = {a.sgn * b.sgn, 0}; }
            else if (b.is_inf) { out = {0, a}; }
            else { out = {a, 0}; out.first.sgn *= b.sgn; }
            return true;}
        auto c = magCmp(a, b);
        if (c < 0) { out = {0, a}; return true; }
        if (c == 0) { out = {a.sgn * b.sgn, 0}; return true; }
        return false;}
    // T: O((n - m) * m) word products, M: O(n); Knuth D only.
    friend pair<InfInt, InfInt> divModSlow(const InfInt &a, const InfInt &b) {
        pair<InfInt, InfInt> out;
        if (divSentinel(a, b, out)) { return out; }
        int qs = a.sgn * b.sgn, rs = a.sgn, k = a.n.size(), m = b.n.size();
        InfInt &q = out.first, &r = out.second;
        q.n.setSize(k - m + 1); r.n.setSize(m);
        if (m == 1) { r.n[0] = infint_detail::divWord(q.n.data(), a.n.data(), k, b.n[0]); }
        else {
            infint_detail::Scratch s(2 * size_t(k) + 3);
            W *x = s, *y = x + k + 1, *qt = y + m;
            int sh = std::countl_zero(b.n.back());
            if (sh) { x[k] = infint_detail::shl(x, a.n.data(), k, sh); infint_detail::shl(y, b.n.data(), m, sh); }
            else { std::copy(a.n.begin(), a.n.end(), x); x[k] = 0; std::copy(b.n.begin(), b.n.end(), y); }
            int na = x[k] ? k + 1 : k;
            infint_detail::divBasecase(qt, r.n.data(), x, na, y, m);
            std::copy(qt, qt + (k - m + 1), q.n.data());
            if (sh) { infint_detail::shr(r.n.data(), r.n.data(), m, sh); }}
        q.trim(); r.trim();
        if (!q.isNil()) { q.sgn = qs; }
        if (!r.isNil()) { r.sgn = rs; }
        return out;}
    // T: O(M(n) * log(n)), O(n) for a power-of-two divisor, M: O(n); truncating quotient and remainder (remainder keeps a's sign).
    friend pair<InfInt, InfInt> divMod(const InfInt &a, const InfInt &b) {
        if (a.n.size() == 1 && b.n.size() == 1 && b.n[0]) {   // one word each (the sentinel has none)
            pair<InfInt, InfInt> out;
            W q = a.n[0] / b.n[0], r = a.n[0] % b.n[0];
            out.first = q; out.second = r;
            out.first.sgn = q ? a.sgn * b.sgn : 1; out.second.sgn = r ? a.sgn : 1;
            return out;}
        return divModRest(a, b);}
    // The rest of divMod, out of line so that one-word operands need no call.
    [[gnu::noinline]] static pair<InfInt, InfInt> divModRest(const InfInt &a, const InfInt &b) {
        pair<InfInt, InfInt> out;
        if (divSentinel(a, b, out)) { return out; }
        int qs = a.sgn * b.sgn, rs = a.sgn;
        InfInt &q = out.first, &r = out.second;
        if (a.fitsWord()) { q = a.n[0] / b.n[0]; r = a.n[0] % b.n[0]; }   // |b| < |a|, so b fits a word too
        else if (popcount(b) == 1) { int k = ctz(b); r = a.lowBits(k); q = a; q.sgn = 1; q >>= k; }
        else if (b.fitsWord()) { q.n.setSize(a.n.size()); r = infint_detail::divWord(q.n.data(), a.n.data(), a.n.size(), b.n[0]); q.trim(); }
        else {
            int k = a.n.size(), m = b.n.size();
            q.n.setSize(k - m + 1); r.n.setSize(m);
            infint_detail::divRem(q.n.data(), r.n.data(), a.n.data(), k, b.n.data(), m);
            q.trim(); r.trim();}
        if (!q.isNil()) { q.sgn = qs; }
        if (!r.isNil()) { r.sgn = rs; }
        return out;}
    InfInt &operator/=(const InfInt &o) {
        if (!o.is_inf && o.fitsWord()) { int os = o.sgn; *this /= o.low64(); sgn = isNil() ? 1 : sgn * os; return *this; }
        return *this = divMod(*this, o).first;}
    InfInt &operator%=(const InfInt &o) {
        if (!o.is_inf && o.fitsWord()) { return *this %= o.low64(); }
        return *this = divMod(*this, o).second;}

    InfInt operator+() const { return *this; }
    InfInt operator-() const & { InfInt r = *this; if (!r.isNil()) { r.sgn = -r.sgn; } return r; }
    InfInt operator-() && { if (!isNil()) { sgn = -sgn; } return std::move(*this); }
    friend InfInt operator+(const InfInt &a, const InfInt &b) { return combine(a, b, b.sgn); }
    friend InfInt operator-(const InfInt &a, const InfInt &b) { return combine(a, b, -b.sgn); }
    friend InfInt operator+(InfInt &&a, const InfInt &b) { a += b; return std::move(a); }
    friend InfInt operator-(InfInt &&a, const InfInt &b) { a -= b; return std::move(a); }
    friend InfInt operator*(InfInt a, const InfInt &b) { a *= b; return a; }
    template<typename T> requires isScalar<T> friend InfInt operator*(InfInt a, T b) { a *= b; return a; }
    template<typename T> requires isScalar<T> friend InfInt operator*(T b, InfInt a) { a *= b; return a; }
    friend InfInt operator/(InfInt a, const InfInt &b) { a /= b; return a; }
    template<typename T> requires isScalar<T> friend InfInt operator/(InfInt a, T b) { a /= b; return a; }
    friend InfInt operator%(InfInt a, const InfInt &b) { a %= b; return a; }
    template<typename T> requires isScalar<T> friend InfInt operator%(InfInt a, T b) { a %= b; return a; }
    friend InfInt abs(InfInt a) { a.sgn = 1; return a; }

    // Rounded division modes on finite operands, b != 0: floor, ceiling and Euclidean (remainder in [0, |b|)).
    friend pair<InfInt, InfInt> divModFloor(const InfInt &a, const InfInt &b) {
        assert(!a.is_inf && !b.is_inf);
        auto [q, r] = divMod(a, b);
        if (!r.isNil() && r.sgn != b.sgn) { --q; r += b; }
        return {std::move(q), std::move(r)};}
    friend pair<InfInt, InfInt> divModCeil(const InfInt &a, const InfInt &b) {
        assert(!a.is_inf && !b.is_inf);
        auto [q, r] = divMod(a, b);
        if (!r.isNil() && r.sgn == b.sgn) { ++q; r -= b; }
        return {std::move(q), std::move(r)};}
    friend pair<InfInt, InfInt> divModEuclid(const InfInt &a, const InfInt &b) {
        assert(!a.is_inf && !b.is_inf);
        auto [q, r] = divMod(a, b);
        if (r.sgn == -1) { if (b.sgn == 1) { --q; r += b; } else { ++q; r -= b; } }
        return {std::move(q), std::move(r)};}
    static ulng residue61(const W *w, int k) {
        constexpr ulng mod61 = (1ULL << 61) - 1; ulng r = 0;
        for (int i = k; i-- > 0;) {
            ulll t = (ulll(r) << 64) | w[i], f = (t & mod61) + (t >> 61);
            f = (f & mod61) + (f >> 61); r = ulng(f >= mod61 ? f - mod61 : f);}
        return r;}
    // T: O(k * m) word products for quotients of k <= HENSEL words, else O(M(n) * log(n)), M: O(n); exact quotient a / b for finite b | a, b != 0:
    // Hensel (2-adic) division, then the measured faster quotient-only Burnikel-Ziegler division; the assertion checks modulo 2^61 - 1.
    friend InfInt divExact(const InfInt &a, const InfInt &b) {
        assert(!a.is_inf && !b.is_inf && !b.isNil());
        if (a.isNil()) { return 0; }
        if (b.fitsWord()) { InfInt q = a; q /= b.low64(); q.sgn = q.isNil() ? 1 : a.sgn * b.sgn; return q; }
        int tz = ctz(b);
        InfInt x = abs(a), y = abs(b); x >>= tz; y >>= tz;
        int k = x.n.size(), m = y.n.size();
        if (k < m) { return 0; }
        InfInt r; r.n.setSize(k - m + 1);
        if (k - m + 1 <= infint_detail::HENSEL) { infint_detail::divExactHensel(r.n.data(), x.n.data(), k, y.n.data(), m); }
        else { infint_detail::divRem(r.n.data(), nullptr, x.n.data(), k, y.n.data(), m, nullptr, true); }
        assert(ulng(ulll(residue61(r.n.data(), r.n.size())) * residue61(y.n.data(), m) % ((1ULL << 61) - 1)) == residue61(x.n.data(), k));
        r.trim(); r.sgn = r.isNil() ? 1 : a.sgn * b.sgn;
        return r;}
    // T: O((k + 1) * M(n) * log(n)) for k removed factors, O(n) for a power-of-two f, M: O(n); divides x by f (|f| >= 2) while possible, returns the count; x finite nonzero.
    friend int removeFactor(InfInt &x, const InfInt &f) {
        assert(!x.is_inf && !f.is_inf && !x.isNil() && magCmp(f, 1) > 0);
        int cnt = 0;
        if (x.is_inf || f.is_inf || x.isNil() || magCmp(f, 1) <= 0) { return 0; }
        if (&x == &f) { x = 1; return 1; }
        if (f.fitsWord() && std::has_single_bit(f.low64())) {
            int k = std::countr_zero(f.low64()), t = ctz(x) / k;
            x >>= t * k; cnt = t;
            if (f.sgn == -1 && (t & 1)) { x.sgn = -x.sgn; }
            return cnt;}
        while (true) {
            auto [q, r] = divMod(x, f);
            if (!r.isNil()) { return cnt; }
            x = std::move(q); ++cnt;}}
    // T: O(M(n)), M: O(n); floor(2^(64 n) / a) for a finite positive a of n 32-bit limbs with its top limb bit set (n + 1 limbs, exact).
    friend InfInt newtonRaphsonInv(const InfInt &a) {
        assert(!a.is_inf && a.sgn == 1 && !a.isNil() && bitLength(a) % 32 == 0);
        if (a.is_inf || a.isNil() || bitLength(a) % 32) { return 0; }
        bool odd = !(a.n.back() >> 32);
        InfInt x = a, r;
        if (odd) { x <<= 32; }
        r.n.setSize(x.n.size() + 1);
        infint_detail::invertExact(r.n.data(), x.n.data(), x.n.size());
        r.trim();
        if (odd) { r >>= 32; }
        return r;}

    friend std::strong_ordering magCmp(const InfInt &a, const InfInt &b) {
        if (a.is_inf || b.is_inf) { return int(a.is_inf) <=> int(b.is_inf); }
        bool az = a.isNil(), bz = b.isNil();
        if (az || bz) { return int(!az) <=> int(!bz); }
        if (a.n.size() != b.n.size()) { return a.n.size() <=> b.n.size(); }
        for (int i = a.n.size(); i-- > 0;) { if (a.n[i] != b.n[i]) { return a.n[i] <=> b.n[i]; } }
        return std::strong_ordering::equal;}
    friend std::strong_ordering operator<=>(const InfInt &a, const InfInt &b) {
        int as = a.isNil() ? 0 : a.sgn, bs = b.isNil() ? 0 : b.sgn;
        if (as != bs) { return as <=> bs; }
        if (as == 0) { return std::strong_ordering::equal; }
        return as == 1 ? magCmp(a, b) : magCmp(b, a);}
    friend bool operator==(const InfInt &a, const InfInt &b) {
        if (a.is_inf || b.is_inf) { return a.is_inf == b.is_inf && a.sgn == b.sgn; }
        if (a.isNil() || b.isNil()) { return a.isNil() && b.isNil(); }
        return a.sgn == b.sgn && a.n == b.n;}

    // T: O(n), M: O(n); shifts of the magnitude left, arithmetic (floor) right; the sentinel is unchanged.
    InfInt &operator<<=(int s) {
        assert(s >= 0);
        if (is_inf || isNil() || s <= 0) { return *this; }
        int q = s / 64, r = s % 64, len = n.size();
        n.setSize(len + q + 1); W *w = n.data();
        if (r) { w[len + q] = infint_detail::shl(w + q, w, len, r); }
        else { std::copy_backward(w, w + len, w + len + q); w[len + q] = 0; }
        infint_detail::zero(w, q);
        trim();
        return *this;}
    InfInt &operator>>=(int s) {
        assert(s >= 0);
        if (is_inf || isNil() || s <= 0) { return *this; }
        int q = s / 64, r = s % 64, len = n.size();
        if (q >= len) { return *this = sgn == -1 ? -1 : 0; }
        bool lost = false;
        if (sgn == -1) {
            for (int i = 0; i < q && !lost; ++i) { lost = n[i] != 0; }
            lost |= r > 0 && (n[q] & ((W(1) << r) - 1)) != 0;}
        W *w = n.data();
        if (r) { infint_detail::shr(w, w + q, len - q, r); }
        else { std::copy(w + q, w + len, w); }
        n.setSize(len - q);
        trim();
        if (lost) { --*this; }
        return *this;}
    friend InfInt operator<<(InfInt a, int s) { a <<= s; return a; }
    friend InfInt operator>>(InfInt a, int s) { a >>= s; return a; }
    // Two's-complement word image of a finite value, ext = all-ones word for negatives, and the inverse.
    static Words twosComplement(const InfInt &a, int &ext) {
        Words v = a.n; ext = 0;
        if (v.empty()) { v.push_back(0); }
        if (a.sgn == -1 && !a.isNil()) {
            ext = -1;
            for (W &x : v) { x = ~x; }
            infint_detail::addWord(v.data(), v.size(), 1);}
        return v;}
    static InfInt fromTwos(Words v, int ext) {
        InfInt r;
        if (ext) {
            for (W &x : v) { x = ~x; }
            if (infint_detail::addWord(v.data(), v.size(), 1)) { v.push_back(1); }
            r.sgn = -1;}
        r.n = std::move(v); r.trim();
        return r;}
    template<typename F> static InfInt bitOp(const InfInt &a, const InfInt &b, F op) {
        assert(!a.is_inf && !b.is_inf);
        int ea, eb; Words x = twosComplement(a, ea), y = twosComplement(b, eb);
        int len = max(x.size(), y.size());
        x.resize(len, W(ea)); y.resize(len, W(eb));
        for (int i = 0; i < len; ++i) { x[i] = op(x[i], y[i]); }
        return fromTwos(std::move(x), op(W(ea), W(eb)) ? -1 : 0);}
    // T: O(n), M: O(n); two's-complement semantics on finite values.
    friend InfInt operator&(const InfInt &a, const InfInt &b) {
        if (a.sgn == 1 && b.sgn == 1 && !a.is_inf && !b.is_inf) {
            InfInt r; r.n.setSize(min(a.n.size(), b.n.size()));
            for (int i = 0; i < r.n.size(); ++i) { r.n[i] = a.n[i] & b.n[i]; }
            r.trim(); return r;}
        return bitOp(a, b, std::bit_and<W>());}
    friend InfInt operator|(const InfInt &a, const InfInt &b) {
        if (a.sgn == 1 && b.sgn == 1 && !a.is_inf && !b.is_inf) {
            InfInt r = a.n.size() >= b.n.size() ? a : b; const InfInt &o = a.n.size() >= b.n.size() ? b : a;
            for (int i = 0; i < o.n.size(); ++i) { r.n[i] |= o.n[i]; }
            r.trim(); return r;}
        return bitOp(a, b, std::bit_or<W>());}
    friend InfInt operator^(const InfInt &a, const InfInt &b) {
        if (a.sgn == 1 && b.sgn == 1 && !a.is_inf && !b.is_inf) {
            InfInt r = a.n.size() >= b.n.size() ? a : b; const InfInt &o = a.n.size() >= b.n.size() ? b : a;
            for (int i = 0; i < o.n.size(); ++i) { r.n[i] ^= o.n[i]; }
            r.trim(); return r;}
        return bitOp(a, b, std::bit_xor<W>());}
    InfInt operator~() const { assert(!is_inf); InfInt r = -*this; --r; return r; }
    InfInt &operator&=(const InfInt &o) { return *this = *this & o; }
    InfInt &operator|=(const InfInt &o) { return *this = *this | o; }
    InfInt &operator^=(const InfInt &o) { return *this = *this ^ o; }
    // T: O(n), M: O(1), or O(n) for the scans (the two's-complement image) and for setBit, clearBit, flipBit on negatives; bit queries on the magnitude (ctz, popcount,
    // bitLength) and on the two's-complement image (testBit, scans).
    friend int ctz(const InfInt &a) {
        assert(!a.is_inf && a.n.size() < (1 << 25));   // bit counts are int
        if (a.is_inf || a.isNil()) { return 0; }
        int c = 0;
        while (a.n[c] == 0) { ++c; }
        return 64 * c + std::countr_zero(a.n[c]);}
    friend int popcount(const InfInt &a) {
        assert(!a.is_inf && a.n.size() < (1 << 25));   // bit counts are int
        int c = 0, i = 0;
#ifdef __AVX2__
        __m256i lut = _mm256_broadcastsi128_si256(_mm_setr_epi8(0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4));
        __m256i msk = _mm256_set1_epi8(0x0F), acc = _mm256_setzero_si256();
        for (; i + 4 <= a.n.size(); i += 4) {
            __m256i x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(a.n.data() + i));
            __m256i cur = _mm256_add_epi8(_mm256_shuffle_epi8(lut, _mm256_and_si256(x, msk)), _mm256_shuffle_epi8(lut, _mm256_and_si256(_mm256_srli_epi16(x, 4), msk)));
            acc = _mm256_add_epi64(acc, _mm256_sad_epu8(cur, _mm256_setzero_si256()));}
        ulng res[4]; _mm256_storeu_si256(reinterpret_cast<__m256i *>(res), acc);
        c = int(res[0] + res[1] + res[2] + res[3]);
#endif
        for (; i < a.n.size(); ++i) { c += std::popcount(a.n[i]); }
        return c;}
    friend int bitLength(const InfInt &a) {
        assert(!a.is_inf && a.n.size() < (1 << 25));   // bit counts are int
        return a.is_inf || a.isNil() ? 0 : 64 * a.n.size() - std::countl_zero(a.n.back());}
    friend bool testBit(const InfInt &a, int i) {
        assert(!a.is_inf && i >= 0);
        if (a.is_inf || a.isNil() || i < 0) { return false; }
        if (a.sgn == 1) { return i / 64 < a.n.size() && (a.n[i / 64] >> (i % 64) & 1); }
        int t = ctz(a);
        if (i <= t) { return i == t; }
        return i / 64 >= a.n.size() || !(a.n[i / 64] >> (i % 64) & 1);}
    InfInt &setBit(int i) {
        assert(!is_inf && i >= 0);
        if (is_inf || i < 0) { return *this; }
        if (sgn == -1 && !isNil()) { return *this |= InfInt(1) << i; }
        if (i / 64 >= n.size()) { n.resize(i / 64 + 1); }
        n[i / 64] |= W(1) << (i % 64);
        return *this;}
    InfInt &clearBit(int i) {
        assert(!is_inf && i >= 0);
        if (is_inf || i < 0) { return *this; }
        if (sgn == -1 && !isNil()) { return *this &= ~(InfInt(1) << i); }
        if (i / 64 < n.size()) { n[i / 64] &= ~(W(1) << (i % 64)); trim(); }
        return *this;}
    InfInt &flipBit(int i) { return testBit(*this, i) ? clearBit(i) : setBit(i); }
    friend int scan0(const InfInt &a, int i) {
        assert(!a.is_inf && i >= 0);
        if (a.is_inf) { return -1; }
        i = max(i, 0); int ext; Words v = twosComplement(a, ext);
        for (int k = i / 64; k < v.size(); ++k) {
            W x = ~v[k] & (k == i / 64 ? ~W(0) << (i % 64) : ~W(0));
            if (x) { return 64 * k + std::countr_zero(x); }}
        return ext ? -1 : max(i, 64 * v.size());}
    friend int scan1(const InfInt &a, int i) {
        assert(!a.is_inf && i >= 0);
        if (a.is_inf) { return -1; }
        i = max(i, 0); int ext; Words v = twosComplement(a, ext);
        for (int k = i / 64; k < v.size(); ++k) {
            W x = v[k] & (k == i / 64 ? ~W(0) << (i % 64) : ~W(0));
            if (x) { return 64 * k + std::countr_zero(x); }}
        return ext ? max(i, 64 * v.size()) : -1;}

    // Half-GCD machinery: 2x2 cofactor matrices [[A, B], [C, D]] applied as (a, b) <- (A a + B b, C a + D b).
    static bool isIdentity(const InfInt &ma, const InfInt &mb, const InfInt &mc, const InfInt &md) { return ma == 1 && mb.isNil() && mc.isNil() && md == 1; }
    static void eucStep(InfInt q, InfInt &ma, InfInt &mb, InfInt &mc, InfInt &md) {
        std::swap(ma, mc); mc -= q * ma;
        std::swap(mb, md); md -= std::move(q) * mb;}
    static void eucBack(InfInt &ma, InfInt &mb, InfInt &mc, InfInt &md, InfInt &a, InfInt &b) {
        InfInt q = mb.sgn == -1 ? abs(mc) / ma : abs(md) / mb;
        mc += q * ma; std::swap(ma, mc);
        md += q * mb; std::swap(mb, md);
        b += q * a; std::swap(a, b);}
    template<typename T> static void matApply(const T &ma, const T &mb, const T &mc, const T &md, InfInt &a, InfInt &b) {
        InfInt a0 = std::move(a), b0 = std::move(b);
        auto mul = [](const T &k, const InfInt &x) -> InfInt {
            if constexpr (std::same_as<T, InfInt>) { return k.isNil() || x.isNil() ? InfInt(0) : k == 1 ? x : k == -1 ? -x : k * x; }
            else { return k == 0 || x.isNil() ? InfInt(0) : k == 1 ? x : k == -1 ? -x : x * k; }};
        a = mul(ma, a0); a += mul(mb, b0);
        b = mul(mc, a0); b += mul(md, b0);}
    // The words of x from index from as a value.
    static InfInt top(const InfInt &x, int from) {
        InfInt t;
        if (from < x.n.size()) { t.n.assign(x.n.data() + from, x.n.size() - from); }
        t.trim();
        return t;}
    static void adjust(const InfInt &ma, const InfInt &mb, const InfInt &mc, const InfInt &md, int shf, InfInt ha, InfInt hb, InfInt &a, InfInt &b) {
        if (shf == 0) { a = std::move(ha); b = std::move(hb); return; }
        InfInt la, lb;
        la.n.assign(a.n.data(), min(shf, a.n.size())); la.trim();
        lb.n.assign(b.n.data(), min(shf, b.n.size())); lb.trim();
        matApply(ma, mb, mc, md, la, lb);
        ha <<= 64 * shf; ha += la;
        hb <<= 64 * shf; hb += lb;
        a = std::move(ha); b = std::move(hb);}
    // T: O(n) per pass, M: O(n); Lehmer step on the leading 64 bits of equally long a >= b >= 0 (at least 2 words); false when no quotient is certain.
    template<bool TRACK> static bool lehmerHalfGcd(InfInt &a, InfInt &b, InfInt &ma, InfInt &mb, InfInt &mc, InfInt &md) {
        constexpr lll LIM = lll(1) << 60;
        if (a.n.size() < 2 || a.n.size() != b.n.size()) { return false; }
        lng ca = 1, cb = 0, cc = 0, cd = 1;
        int sh = bitLength(a) - 64;
        ulng ah = a.bitsFrom(sh), bh = b.bitsFrom(sh);
        auto bounds = [&](lng x, lng y) {
            lll mid = lll(x) * lll(ah) + lll(y) * lll(bh);
            return pair<lll, lll>{mid + min<lng>(x, 0) + min<lng>(y, 0), mid + max<lng>(x, 0) + max<lng>(y, 0)};};
        bool changed = false;
        while (true) {
            auto [alo, ahi] = bounds(ca, cb);
            auto [blo, bhi] = bounds(cc, cd);
            if (alo <= 0 || blo <= 0) { break; }
            lll q = alo / bhi, qh = (ahi - 1) / blo;
            if (q <= 0 || q != qh || q > LIM) { break; }
            lll nc = lll(ca) - q * cc, nd = lll(cb) - q * cd;
            if (nc < -LIM || nc > LIM || nd < -LIM || nd > LIM) { break; }
            ca = cc; cb = cd; cc = lng(nc); cd = lng(nd);
            changed = true;}
        if (!changed) { return false; }
        matApply(ca, cb, cc, cd, a, b);
        if constexpr (TRACK) { matApply(ca, cb, cc, cd, ma, mc); matApply(ca, cb, cc, cd, mb, md); }
        return true;}
    // T: O(M(n) * log(n)), M: O(n); reduces finite a >= b >= 0 until b has at most half of a's words, returning the matrix when TRACK; false if unchanged.
    template<bool TRACK> static bool halfGcd(InfInt &a, InfInt &b, InfInt &ma, InfInt &mb, InfInt &mc, InfInt &md) {
        assert(!a.is_inf && a.sgn == 1 && !b.is_inf && b.sgn == 1 && a >= b);
        if constexpr (TRACK) { ma = 1; mb = 0; mc = 0; md = 1; }
        if (b.isNil()) { return false; }
        int req = (a.n.size() + 1) / 2;
        if (b.n.size() <= req) { return false; }
        bool changed = false;
        auto reduce = [&]() {
            auto [q, r] = divMod(a, b);
            if constexpr (TRACK) { eucStep(std::move(q), ma, mb, mc, md); }
            a = std::exchange(b, std::move(r));
            changed = true;};
        if (a.n.size() <= infint_detail::HALFGCD) {
            while (!b.isNil() && b.n.size() > req) {
                if (lehmerHalfGcd<TRACK>(a, b, ma, mb, mc, md)) { changed = true; }
                else { reduce(); }}
            return changed;}
        InfInt ha = top(a, req), hb = top(b, req), pa, pb, pc, pd;
        halfGcd<true>(ha, hb, pa, pb, pc, pd);
        if (!isIdentity(pa, pb, pc, pd)) {
            adjust(pa, pb, pc, pd, req, std::move(ha), std::move(hb), a, b);
            while ((a.sgn == -1 || b.sgn == -1 || a < b) && !isIdentity(pa, pb, pc, pd)) { eucBack(pa, pb, pc, pd, a, b); }
            if (!isIdentity(pa, pb, pc, pd)) {
                changed = true;
                if constexpr (TRACK) { ma = std::move(pa); mb = std::move(pb); mc = std::move(pc); md = std::move(pd); }}}
        if (!b.isNil() && b.n.size() > req) { reduce(); }
        if (b.isNil() || b.n.size() <= req) { return changed; }
        int shf = 2 * req - a.n.size();
        if (shf < 0) {
            while (!b.isNil() && b.n.size() > req) { reduce(); }
            return changed;}
        ha = top(a, shf); hb = top(b, shf);
        halfGcd<true>(ha, hb, pa, pb, pc, pd);
        if (!isIdentity(pa, pb, pc, pd)) {
            adjust(pa, pb, pc, pd, shf, std::move(ha), std::move(hb), a, b);
            while ((a.sgn == -1 || b.sgn == -1 || a < b) && !isIdentity(pa, pb, pc, pd)) { eucBack(pa, pb, pc, pd, a, b); }
            if (!isIdentity(pa, pb, pc, pd)) {
                changed = true;
                if constexpr (TRACK) { matApply(pa, pb, pc, pd, ma, mc); matApply(pa, pb, pc, pd, mb, md); }}}
        while (!b.isNil() && b.n.size() > req) { reduce(); }
        return changed;}
    // T: O(M(n) * log(n)), M: O(n); nonnegative gcd; gcd(inf, x) = |x| for x != 0.
    friend InfInt gcd(InfInt a, InfInt b) {
        if ((a.is_inf && !b.isNil()) || a.isNil()) { b.sgn = 1; return b; }
        if ((b.is_inf && !a.isNil()) || b.isNil()) { a.sgn = 1; return a; }
        a.sgn = 1; b.sgn = 1;
        if (a.fitsWord() && b.fitsWord()) { return std::gcd(a.low64(), b.low64()); }
        int za = ctz(a), zb = ctz(b), z = min(za, zb);
        a >>= za; b >>= zb;
        InfInt ma, mb, mc, md;
        while (!b.isNil()) {
            if (a < b) { std::swap(a, b); }
            if (b.isNil()) { break; }
            if (b.fitsWord()) { ulng u = b.low64(); a %= u; a = std::gcd(u, a.low64()); break; }
            if (a.n.size() <= infint_detail::BINARY_GCD) {
                infint_detail::Scratch s(size_t(a.n.size()) + b.n.size());
                W *x = s, *y = x + a.n.size();
                std::copy(a.n.begin(), a.n.end(), x); std::copy(b.n.begin(), b.n.end(), y);
                a.n.assign(x, infint_detail::gcdBinary(x, a.n.size(), y, b.n.size()));
                break;}
            if (b.n.size() > infint_detail::HALFGCD && halfGcd<false>(a, b, ma, mb, mc, md)) { continue; }
            if (a.n.size() > b.n.size() || !lehmerHalfGcd<false>(a, b, ma, mb, mc, md)) { a %= b; }}
        return a << z;}
    // T: O(M(n) * log(n)), M: O(n); g = a x + b y with |x| <= |b| / g and |y| <= |a| / g when both are nonzero.
    friend InfInt exGcd(InfInt a, InfInt b, InfInt &x, InfInt &y) {
        if (a.is_inf) {
            if (b.is_inf || b.isNil()) { x = a.sgn; y = 0; a.sgn = 1; return a; }
            x = 0; y = b.sgn; b.sgn = 1;
            return b;}
        if (b.is_inf) {
            if (a.isNil()) { x = 0; y = b.sgn; b.sgn = 1; return b; }
            x = a.sgn; y = 0; a.sgn = 1;
            return a;}
        int as = a.sgn, bs = b.sgn;
        a.sgn = 1; b.sgn = 1;
        x = 1; y = 0; InfInt x1 = 0, y1 = 1, ma, mb, mc, md;
        while (!b.isNil()) {
            if (a < b) { std::swap(a, b); std::swap(x, x1); std::swap(y, y1); }
            if (b.isNil()) { break; }
            if (b.n.size() > 1 && halfGcd<true>(a, b, ma, mb, mc, md)) { matApply(ma, mb, mc, md, x, x1); matApply(ma, mb, mc, md, y, y1); continue; }
            auto [q, r] = divMod(a, b);
            a = std::exchange(b, std::move(r));
            std::swap(x, x1); x1 -= q * x;
            std::swap(y, y1); y1 -= std::move(q) * y;}
        if (as == -1) { x = -std::move(x); }
        if (bs == -1) { y = -std::move(y); }
        return a;}
    friend InfInt lcm(InfInt a, InfInt b) {
        if (a.isNil() || b.isNil()) { return 0; }
        if (a.is_inf || b.is_inf) { InfInt r; r.is_inf = true; return r; }
        InfInt g = gcd(a, b), r = (std::move(a) / std::move(g)) * b; r.sgn = 1;
        return r;}
    // T: O(M(n) * log(n)), M: O(n); inverse of a modulo |mod| in [0, |mod|), -1 when gcd(a, mod) != 1, 0 for |mod| = 1.
    friend InfInt inv(InfInt a, InfInt mod) {
        assert(!a.is_inf && !mod.is_inf && !mod.isNil());
        if (a.is_inf || mod.is_inf || mod.isNil()) { return -1; }
        mod.sgn = 1;
        if (mod == 1) { return 0; }
        a = divModEuclid(a, mod).second;
        if (a.isNil()) { return -1; }
        if (a.fitsWord() && mod.fitsWord()) {
            ulng r0 = a.low64(), r1 = mod.low64(); lll x0 = 1, x1 = 0;
            while (r1) { ulng q = r0 / r1; r0 = std::exchange(r1, r0 - q * r1); x0 = std::exchange(x1, x0 - lll(q) * x1); }
            if (r0 != 1) { return -1; }
            x0 %= lll(mod.low64());
            return x0 < 0 ? ulng(x0 + lll(mod.low64())) : ulng(x0);}
        InfInt x, y, g = exGcd(std::move(a), mod, x, y);
        if (g != 1) { return -1; }
        if (x.sgn == -1) { x += mod; }
        return x;}

    // T: O(M(n * e)), M: O(n * e); nonnegative exponent; inf^0 = 1.
    friend InfInt pow(InfInt a, lng e) {
        assert(e >= 0);
        if (e < 0) { return 0; }
        if (e == 0) { return 1; }
        if (a.is_inf) { if (!(e & 1)) { a.sgn = 1; } return a; }
        if (e == 1 || a.isNil() || a == 1) { return a; }
        if (a == -1) { return e & 1 ? -1 : 1; }
        InfInt r = a;
        for (int i = std::bit_width(ulng(e)) - 2; i >= 0; --i) { r *= r; if ((e >> i) & 1) { r *= a; } }
        return r;}
    // S: O(M(k) * log(k)), U: NA, Q: O(M(k)) per product, M: O(k); modular context for a finite modulus of k words: Montgomery REDC (odd moduli, when asked), else a cached reciprocal from CACHED_MOD words (Knuth D or Burnikel-Ziegler below).
    struct ModCtx {
        int k = 0; bool mont = false; Words m, minv, r2, ctx, t, u, v; infint_detail::Divisor dv;
        ModCtx(const InfInt &modulus, bool montgomery) {
            m = modulus.n; k = m.size(); mont = montgomery && k >= infint_detail::MONTGOMERY_POW && (m[0] & 1);
            t.setSize(2 * k + 1); u.setSize(k); v.setSize(2 * k);
            if (mont) {
                minv.assign(k, 0); Words y; y.assign(k, 0);
                minv[0] = ulng(0) - infint_detail::invMod64(m[0]);
                for (int p = 1; p < k; p *= 2) {
                    int np = min(2 * p, k);
                    infint_detail::truncatedMul(t.data(), m.data(), minv.data(), np);
                    std::copy(t.data(), t.data() + np, y.data()); infint_detail::addWord(y.data(), np, 2);
                    infint_detail::truncatedMul(t.data(), minv.data(), y.data(), np);
                    std::copy(t.data(), t.data() + np, minv.data());}
                Words big; big.assign(2 * k + 1, 0); big[2 * k] = 1;
                r2.assign(k, 0);
                infint_detail::divRem(nullptr, r2.data(), big.data(), 2 * k + 1, m.data(), k);}
            else if (k >= infint_detail::CACHED_MOD) { ctx.setSize(int(infint_detail::Divisor::words(k, k))); dv.prepare(ctx.data(), m.data(), k, k); }}
        // x = x * y mod m on k-word residues (Montgomery form when mont); y may alias x.
        void mul(Words &x, const Words &y) {
            if (&x == &y) { infint_detail::square(t.data(), x.data(), k); }
            else { infint_detail::mul(t.data(), x.data(), k, y.data(), k); }
            t[2 * k] = 0;
            if (!mont) { infint_detail::divRem(nullptr, x.data(), t.data(), 2 * k, m.data(), k, dv.d ? &dv : nullptr); return; }
            infint_detail::truncatedMul(u.data(), t.data(), minv.data(), k);
            infint_detail::mul(v.data(), u.data(), k, m.data(), k);
            infint_detail::addInto(t.data(), 2 * k + 1, v.data(), 2 * k);
            if (infint_detail::cmp(t.data() + k, infint_detail::norm(t.data() + k, k + 1), m.data(), k) >= 0) { infint_detail::subFrom(t.data() + k, k + 1, m.data(), k); }
            std::copy(t.data() + k, t.data() + 2 * k, x.data());}
        Words residue(const InfInt &a) const {
            InfInt mod; mod.n = m;
            Words x = divModEuclid(a, mod).second.n; x.resize(k);
            return x;}
        Words enter(const InfInt &a) { Words x = residue(a); if (mont) { mul(x, r2); } return x; }
        InfInt leave(Words x) {
            if (mont) { Words one; one.assign(k, 0); one[0] = 1; mul(x, one); }
            InfInt r; r.n = std::move(x); r.trim();
            return r;}
        // Plain modular product of residues in [0, m) without Montgomery form.
        InfInt mul(const InfInt &a, const InfInt &b) {
            Words x = residue(a), y = residue(b);
            infint_detail::mul(t.data(), x.data(), k, y.data(), k);
            infint_detail::divRem(nullptr, x.data(), t.data(), 2 * k, m.data(), k, dv.d ? &dv : nullptr);
            InfInt r; r.n = std::move(x); r.trim();
            return r;}
    };
    // T: O(log(e) * M(n)) with sliding windows, M: O(n); a^e mod |mod| in [0, |mod|), -1 when e < 0 and a is not a unit; |mod| = 1 gives 0; Montgomery REDC for odd moduli below CACHED_DIV words, the cached Divisor from there and for even moduli from CACHED_MOD words.
    friend InfInt powMod(InfInt a, InfInt e, InfInt mod) {
        assert(!a.is_inf && !e.is_inf && !mod.is_inf && !mod.isNil());
        if (a.is_inf || e.is_inf || mod.is_inf || mod.isNil()) { return 0; }
        mod.sgn = 1;
        if (mod == 1) { return 0; }
        if (e.isNil()) { return 1; }
        if (e.sgn == -1) { a = inv(a, mod); if (a == -1) { return -1; } e.sgn = 1; }
        a = divModEuclid(a, mod).second;
        if (a.isNil() || a == 1 || e == 1) { return a; }
        int bits = bitLength(e);
        auto bit = [&](int i) { return int((e.n[i / 64] >> (i % 64)) & 1); };
        int len = 1, best = INT_MAX;
        for (int w = 1; w <= min(bits, 8); ++w) {
            int l = max(bits - w, 0);
            while (!bit(l)) { ++l; }
            int cost = (1 << (w - 1)) - (w == 1) + l;
            for (int j = l - 1; j >= 0;) {
                if (!bit(j)) { --j; continue; }
                int k = max(j - w + 1, 0);
                while (!bit(k)) { ++k; }
                ++cost; j = k - 1;}
            if (cost < best) { len = w; best = cost; }}
        auto window = [&]<typename T>(T base, auto &&mulMod) -> T {
            if (len == 1) {
                T r = base;
                for (int i = bits - 2; i >= 0; --i) { mulMod(r, r); if (bit(i)) { mulMod(r, base); } }
                return r;}
            vector<T> odd(size_t(1) << (len - 1)); odd[0] = std::move(base);
            if (odd.size() > 1) {
                T sq = odd[0]; mulMod(sq, sq);
                for (size_t i = 1; i < odd.size(); ++i) { odd[i] = odd[i - 1]; mulMod(odd[i], sq); }}
            int l = max(bits - len, 0);
            while (!bit(l)) { ++l; }
            int k = 0;
            for (int j = bits - 1; j >= l; --j) { k = (k << 1) | bit(j); }
            T r = odd[size_t(k >> 1)];
            for (int i = l - 1; i >= 0;) {
                if (!bit(i)) { mulMod(r, r); --i; continue; }
                l = max(i - len + 1, 0);
                while (!bit(l)) { ++l; }
                k = 0;
                for (int j = i; j >= l; --j) { k = (k << 1) | bit(j); }
                for (int j = l; j <= i; ++j) { mulMod(r, r); }
                mulMod(r, odd[size_t(k >> 1)]); i = l - 1;}
            return r;};
        if (mod.fitsWord()) {
            ulng um = mod.low64();
            auto mulMod = [&](ulng &x, const ulng &y) { x = ulng(ulll(x) * y % um); };
            return window(a.low64(), mulMod);}
        ModCtx ctx(mod, int(mod.n.size()) < infint_detail::CACHED_DIV);
        auto mulMod = [&](Words &x, const Words &y) { ctx.mul(x, y); };
        return ctx.leave(window(ctx.enter(a), mulMod));}

    // T: O(M(n)), M: O(n); Zimmermann's recursive square root with remainder on words, a has n = 4l words with a[n - 1] >= 2^62; s n / 2 words, r n / 2 + 1.
    static void sqrtRemWords(W *s, W *r, const W *a, int nn) {
        if (nn <= 2) {
            ulll v = nn == 2 ? (ulll(a[1]) << 64) | a[0] : a[0];
            long double f = std::sqrt(static_cast<long double>(v));
            ulng q = f >= 18446744073709551615.0L ? ~ulng(0) : ulng(f);
            while (ulll(q) * q > v) { --q; }
            while (q != ~ulng(0) && ulll(q + 1) * (q + 1) <= v) { ++q; }
            ulll rem = v - ulll(q) * q;
            s[0] = q; r[0] = ulng(rem); r[1] = ulng(rem >> 64);
            return;}
        int l = nn / 4, hn = 2 * l;
        infint_detail::Scratch buf(size_t(12 * hn) + 20);
        W *sh = buf, *rh = sh + l + 1, *pad = rh + hn + 1, *s2 = pad + hn + 2, *r2 = s2 + l + 1, *sq = r2 + hn + 2, *num = sq + 2 * l;
        W *d = num + hn + 1, *q = d + l + 1, *u = q + l + 2, *sx = u + l + 1, *rr = sx + hn + 1, *qq = rr + hn + 2, *t = qq + 2 * l + 2;
        infint_detail::zero(buf, 12 * hn + 20);
        if (hn % 4 == 0 || hn == 2) { sqrtRemWords(sh, rh, a + hn, hn); }
        else {
            std::copy(a + hn, a + nn, pad + 2);
            sqrtRemWords(s2, r2, pad, hn + 2);
            std::copy(s2 + 1, s2 + l + 1, sh);
            infint_detail::square(sq, sh, l);
            std::copy(a + hn, a + nn, rh); infint_detail::subFrom(rh, hn, sq, 2 * l);}
        std::copy(a + l, a + hn, num); std::copy(rh, rh + l + 1, num + l);
        d[l] = infint_detail::shl(d, sh, l, 1);
        int ln = infint_detail::norm(num, hn + 1), ld = infint_detail::norm(d, l + 1);
        if (ln >= ld) { infint_detail::divRem(q, u, num, ln, d, ld); }
        else { std::copy(num, num + ln, u); }
        int lq = infint_detail::norm(q, l + 2);
        std::copy(sh, sh + l, sx + l); sx[hn] = infint_detail::add(sx, sx, hn, q, lq);
        std::copy(a, a + l, rr); std::copy(u, u + l + 1, rr + l);
        if (lq) { infint_detail::square(qq, q, lq); }
        W borrow = infint_detail::sub(rr, rr, hn + 2, qq, 2 * lq);
        while (borrow) {
            infint_detail::zero(t, hn + 2); t[hn + 1] = infint_detail::shl(t, sx, hn + 1, 1);
            infint_detail::subWord(t, hn + 2, 1); infint_detail::subWord(sx, hn + 1, 1);
            borrow -= infint_detail::add(rr, rr, hn + 2, t, hn + 2);}
        std::copy(sx, sx + hn, s); std::copy(rr, rr + hn + 1, r);}
    // T: O(M(n)), M: O(n); floor square root and remainder of a finite a >= 0.
    friend pair<InfInt, InfInt> isqrtRem(const InfInt &a) {
        assert(!a.is_inf && a.sgn == 1);
        if (a.is_inf) { return {a, 0}; }
        if (a.isNil()) { return {0, 0}; }
        int k = a.n.size(), l = (k + 3) / 4, total = 4 * l;
        int t = (std::countl_zero(a.n.back()) / 2) * 2, shift = 64 * (total - k) + t;
        infint_detail::Scratch buf(2 * size_t(total) + 1);
        W *x = buf, *s = x + total, *r = s + total / 2;
        infint_detail::zero(x, total - k); std::copy(a.n.begin(), a.n.end(), x + (total - k));
        if (t) { infint_detail::shl(x, x, total, t); }
        sqrtRemWords(s, r, x, total);
        InfInt root; root.n.assign(s, total / 2); root.trim(); root >>= shift / 2;
        InfInt rem = a - root * root;
        return {std::move(root), std::move(rem)};}
    friend InfInt sqrt(const InfInt &a) {
        assert(a.sgn == 1);
        if (a.is_inf) { return a; }
        return isqrtRem(a).first;}
    // T: O(log(b) * M(n) * log(k)), M: O(n); truncated k-th root (k >= 1) and remainder a - root^k; a < 0 only for odd k. Integer Newton from a
    // floating-point upper estimate (2^-20 relative margin), so the iteration count is logarithmic in b for every k.
    friend pair<InfInt, InfInt> kthRootRem(const InfInt &a, int k) {
        assert(!a.is_inf && k >= 1 && (a.sgn == 1 || (k & 1)));
        k = max(k, 1);
        if (a.is_inf) { return {a, 0}; }
        if (a.sgn == -1) { auto [s, r] = kthRootRem(-a, k); return {-std::move(s), -std::move(r)}; }
        if (k == 1) { return {a, 0}; }
        if (k == 2) { return isqrtRem(a); }
        if (a.isNil()) { return {0, 0}; }
        int bl = bitLength(a);
        if (bl <= k) { return {1, a - 1}; }
        long double lg = (bl > 64 ? std::log2(static_cast<long double>(a.bitsFrom(bl - 64))) + (bl - 64) : std::log2(static_cast<long double>(a.low64()))) / k;
        int ip = int(std::floor(lg)); long double mant = std::exp2(lg - ip) * (1 + std::ldexp(1.0L, -20));
        InfInt x = ulng(std::ceil(std::ldexp(mant, min(ip, 62))));
        if (ip > 62) { x <<= ip - 62; }
        while (true) {
            InfInt y = x * (k - 1); y += a / pow(x, k - 1); y /= k;
            if (y >= x) { break; }
            x = std::move(y);}
        while (pow(x + 1, k) <= a) { ++x; }
        InfInt rem = a - pow(x, k);
        return {std::move(x), std::move(rem)};}
    static uint residueSmall(const InfInt &a, uint m) {
        ulng r = 0;
        for (int i = a.n.size(); i-- > 0;) { r = ((r << 32) | (a.n[i] >> 32)) % m; r = ((r << 32) | uint(a.n[i])) % m; }
        return uint(r);}
    // T: O(M(n)) after O(n) residue filters modulo 64, 63, 65 and 11, M: O(n); false for negatives, true for 0, else the filters and then isqrtRem.
    friend bool isPerfectSquare(const InfInt &a) {
        assert(!a.is_inf);
        if (a.is_inf || a.sgn == -1) { return false; }
        if (a.isNil()) { return true; }
        if (!((0x0202021202030213ULL >> (a.n[0] & 63)) & 1)) { return false; }
        static const auto build = [](uint m) { array<ulng, 2> v{}; for (ulng x = 0; x < m; ++x) { ulng q = x * x % m; v[size_t(q / 64)] |= 1ULL << (q % 64); } return v; };
        static const array<ulng, 2> Q63 = build(63), Q65 = build(65), Q11 = build(11);
        uint r = residueSmall(a, 45045);
        auto test = [&](const array<ulng, 2> &q, uint m) { uint v = r % m; return (q[size_t(v / 64)] >> (v % 64)) & 1; };
        if (!test(Q63, 63) || !test(Q65, 65) || !test(Q11, 11)) { return false; }
        return isqrtRem(a).second.isNil();}
    static bool isPrime32(uint q) {
        if (q < 2) { return false; }
        for (uint p : {2u, 3u, 5u, 7u, 11u, 13u, 17u, 19u, 23u, 29u, 31u, 37u}) { if (q % p == 0) { return q == p; } }
        uint d = q - 1; int s = std::countr_zero(d); d >>= s;
        for (ulng b : {2ULL, 7ULL, 61ULL}) {
            ulng x = powMod64(b % q, d, q);
            if (b % q == 0 || x == 1 || x == q - 1) { continue; }
            bool ok = false;
            for (int i = 1; i < s && !ok; ++i) { x = x * x % q; ok = x == q - 1; }
            if (!ok) { return false; }}
        return true;}
    static ulng powMod64(ulng b, ulng e, ulng m) {
        ulng r = 1; b %= m;
        for (; e; e >>= 1, b = ulng(ulll(b) * b % m)) { if (e & 1) { r = ulng(ulll(r) * b % m); } }
        return r;}
    // T: O(pi(b) * n + M(n) * log(b)) worst case, M: O(n); 0, 1 and every x^k with k >= 2 (odd k for negative values).
    friend bool isPerfectPower(const InfInt &a) {
        assert(!a.is_inf);
        InfInt m = abs(a);
        if (magCmp(m, 1) <= 0) { return true; }
        int bl = bitLength(m), t = ctz(m);
        auto check = [&](int p) { return p >= 2 && (a.sgn == 1 || (p & 1)) && kthRootRem(m, p).second.isNil(); };
        if (t > 0) {
            for (int p = 2; p <= t; ++p) { if (t % p == 0 && check(p)) { return true; } }
            return false;}
        vector<bool> comp(size_t(bl) + 1, false);
        for (int p = 2; p <= bl; ++p) {
            if (comp[size_t(p)]) { continue; }
            for (lng q = lng(p) * p; q <= bl; q += p) { comp[size_t(q)] = true; }
            if (a.sgn == -1 && p == 2) { continue; }
            bool reject = false;
            for (uint i = 1, found = 0; i <= 64 && found < 2 && !reject; ++i) {
                ulng q = 2ULL * i * ulng(p) + 1;
                if (q >= (1ULL << 31) || !isPrime32(uint(q))) { continue; }
                ++found;
                uint r = residueSmall(m, uint(q));
                reject = r != 0 && powMod64(r, (q - 1) / ulng(p), q) != 1;}
            if (!reject && check(p)) { return true; }}
        return false;}

    static int jacobi64(ulng a, ulng m) {
        int res = 1;
        while (a) {
            int t = std::countr_zero(a); a >>= t;
            if ((t & 1) && ((m & 7) == 3 || (m & 7) == 5)) { res = -res; }
            if ((a & 3) == 3 && (m & 3) == 3) { res = -res; }
            std::swap(a, m); a %= m;}
        return m == 1 ? res : 0;}
    // T: O(n^2) word operations, M: O(n); Jacobi symbol (a / m) for odd positive m; kronecker extends it to every finite m.
    friend int jacobi(const InfInt &a, const InfInt &m) {
        assert(!a.is_inf && !m.is_inf && m.sgn == 1 && !m.isNil() && (m.n[0] & 1));
        if (a.is_inf || m.is_inf || m.isNil()) { return 0; }
        InfInt x = divModEuclid(a, m).second, y = m;
        if (y.fitsWord()) { return jacobi64(x.low64(), y.low64()); }
        int res = 1;
        while (!x.isNil()) {
            int t = ctz(x); x >>= t;
            uint y8 = y.n[0] & 7;
            if ((t & 1) && (y8 == 3 || y8 == 5)) { res = -res; }
            if ((x.n[0] & 3) == 3 && (y8 & 3) == 3) { res = -res; }
            std::swap(x, y); x %= y;
            if (y.fitsWord()) { return res * jacobi64(x.low64(), y.low64()); }}
        return y == 1 ? res : 0;}
    friend int kronecker(const InfInt &a, const InfInt &m) {
        assert(!a.is_inf && !m.is_inf);
        if (a.is_inf || m.is_inf) { return 0; }
        if (m.isNil()) { return magCmp(a, 1) == 0 ? 1 : 0; }
        int res = m.sgn == -1 && a.sgn == -1 ? -1 : 1, t = ctz(m);
        InfInt y = abs(m); y >>= t;
        if (t) {
            if (a.isNil() || !(a.n[0] & 1)) { return 0; }
            uint a8 = uint((a & 7).low64());
            if ((t & 1) && (a8 == 3 || a8 == 5)) { res = -res; }}
        return res * jacobi(a, y);}
    // T: O(b * M(n)), M: O(n); Baillie-PSW: trial division, a strong base-2 test and a strong Lucas-Selfridge test; deterministic below 2^64,
    // Monte Carlo above (no counterexample is known); false for values below 2.
    friend bool isProbablePrime(const InfInt &a) {
        assert(!a.is_inf);
        if (a.is_inf || a.sgn == -1 || magCmp(a, 2) < 0) { return false; }
        if (a.fitsWord()) {
            ulng v = a.low64();
            if (v < 4) { return true; }
            if (!(v & 1)) { return false; }
            ulng d = v - 1; int s = std::countr_zero(d); d >>= s;
            for (ulng b : {2ULL, 325ULL, 9375ULL, 28178ULL, 450775ULL, 9780504ULL, 1795265022ULL}) {
                ulng x = powMod64(b % v, d, v);
                if (b % v == 0 || x == 1 || x == v - 1) { continue; }
                bool ok = false;
                for (int i = 1; i < s && !ok; ++i) { x = ulng(ulll(x) * x % v); ok = x == v - 1; }
                if (!ok) { return false; }}
            return true;}
        if (!(a.n[0] & 1)) { return false; }
        for (ulng prod : {614889782588491410ULL, 3749562977351496827ULL, 4343678784233766587ULL}) {
            if (std::gcd(infint_detail::remWord(a.n.data(), a.n.size(), prod), prod) != 1) { return false; }}
        if (isPerfectSquare(a)) { return false; }
        InfInt am1 = a - 1; int s = ctz(am1); InfInt d = am1 >> s;
        InfInt x = powMod(2, d, a);
        if (x != 1 && x != am1) {
            bool ok = false;
            for (int i = 1; i < s && !ok; ++i) { x = x * x % a; ok = x == am1; }
            if (!ok) { return false; }}
        lng disc = 5;
        while (true) {
            int j = jacobi(InfInt(disc), a);
            if (j == -1) { break; }
            if (j == 0) { return false; }
            disc = disc > 0 ? -(disc + 2) : -(disc - 2);}
        InfInt q = divModEuclid(InfInt((1 - disc) / 4), a).second, dm = divModEuclid(InfInt(disc), a).second;
        ModCtx ctx(a, false);
        auto half = [&](InfInt v) { if (v.n[0] & 1) { v += a; } v >>= 1; return divModEuclid(v, a).second; };
        auto dbl = [&](InfInt &u, InfInt &v, InfInt &qk) {
            InfInt uv = ctx.mul(u, v);
            v = ctx.mul(v, v) - ctx.mul(2, qk); if (v.sgn == -1) { v += a; }
            u = std::move(uv); qk = ctx.mul(qk, qk);};
        InfInt ap1 = a + 1; int s2 = ctz(ap1); InfInt dd = ap1 >> s2;
        InfInt u = 1, v = 1, qk = q;
        for (int i = bitLength(dd) - 2; i >= 0; --i) {
            dbl(u, v, qk);
            if (testBit(dd, i)) {
                InfInt nu = half(u + v), nv = half(ctx.mul(dm, u) + v);
                u = std::move(nu); v = std::move(nv); qk = ctx.mul(qk, q);}}
        if (u.isNil() || v.isNil()) { return true; }
        for (int r = 1; r < s2; ++r) {
            v = ctx.mul(v, v) - ctx.mul(2, qk); if (v.sgn == -1) { v += a; }
            qk = ctx.mul(qk, qk);
            if (v.isNil()) { return true; }}
        return false;}

    // T: O(1), M: O(1); stream base manipulator: per-stream iword, default 10; std::hex and std::oct flags also apply.
    struct SetBase { uint base; explicit SetBase(uint b) : base(b) {} };
    static int getBaseId() { static const int id = std::ios_base::xalloc(); return id; }
    static uint streamBase(std::ios_base &s) {
        uint base = uint(s.iword(getBaseId()));
        if (s.flags() & std::ios_base::hex) { return 16; }
        if (s.flags() & std::ios_base::oct) { return 8; }
        return base ? base : 10;}
    friend istream &operator>>(istream &is, SetBase sb) { is.iword(getBaseId()) = int(sb.base); return is; }
    friend ostream &operator<<(ostream &os, SetBase sb) { os.iword(getBaseId()) = int(sb.base); return os; }
    // T: O(L), M: O(L); one whitespace-delimited token through the string extractor into a reused thread-local buffer (the library scans the get
    // area directly: 2x faster than a sgetc loop here); a malformed token sets failbit and leaves a unchanged.
    friend istream &operator>>(istream &is, InfInt &a) {
        static thread_local string tok;
        if (is >> tok && !a.read(tok, streamBase(is))) { is.setstate(std::ios_base::failbit); }
        return is;}
    // T: as toChars, M: O(L); the text of toString in the stream's base, written to the stream buffer (through the width field when one is set).
    friend ostream &operator<<(ostream &os, const InfInt &a) {
        uint base = streamBase(os); int bound = a.charsBound(base);
        infint_detail::Scratch s(size_t(bound + 7) / 8);
        char *buf = reinterpret_cast<char *>(s.p);
        int len = int(a.toChars(buf, buf + bound, base).ptr - buf);
        if (os.width()) { return os << string_view(buf, size_t(len)); }
        return os.write(buf, len);}
};
using iint = InfInt;

// T: O(N) per linear operation and O(N^2) per product, M: O(N); fixed N-word unsigned integer, every operation wraps modulo 2^(64 N).
template<int N> struct UInt {
    static_assert(N >= 1);
    using W = ulng;
    array<W, N> w{};

    UInt() {}
    template<typename T> requires InfInt::isIntegral<T> UInt(T x) {
        bool neg = false;
        if constexpr (std::is_signed_v<T> || std::same_as<T, lll>) { neg = x < 0; }
        ulll u = ulll(x);
        if (neg) { w.fill(~W(0)); }
        w[0] = W(u);
        if constexpr (N > 1) { w[1] = W(u >> 64); }}
    // T: O(N), M: O(N); two's-complement image of a finite value modulo 2^(64 N); the string form parses as InfInt does; another width copies its low words.
    explicit UInt(const InfInt &a) {
        assert(!a.is_inf);
        std::copy(a.n.begin(), a.n.begin() + min(N, a.n.size()), w.begin());
        if (a.sgn == -1 && !a.isNil()) { *this = -*this; }}
    explicit UInt(string_view s, uint base = 10) : UInt(InfInt(s, base)) {}
    template<int M> explicit UInt(const UInt<M> &o) { std::copy(o.w.begin(), o.w.begin() + (M < N ? M : N), w.begin()); }

    explicit operator bool() const { return std::ranges::any_of(w, [](W x) { return x != 0; }); }
    int words() const { return infint_detail::norm(w.data(), N); }
    explicit operator ulng() const { return w[0]; }

    string toString(uint base = 10, bool lower = false) const { return InfInt(*this).toString(base, lower); }

    UInt &operator+=(const UInt &o) { infint_detail::add(w.data(), w.data(), N, o.w.data(), N); return *this; }
    UInt &operator-=(const UInt &o) { infint_detail::sub(w.data(), w.data(), N, o.w.data(), N); return *this; }

    UInt &operator*=(const UInt &o) { array<W, N> r; infint_detail::truncatedMul(r.data(), w.data(), o.w.data(), N); w = r; return *this; }
    // T: O(N), M: O(1); in-place quotient by a word d != 0, returns the remainder.
    W divWord(W d) {
        assert(d != 0);
        int n = d ? words() : 0;
        return n ? infint_detail::divWord(w.data(), w.data(), n, d) : 0;}
    // T: O(N^2), M: O(N); quotient and remainder, o != 0.
    friend pair<UInt, UInt> divMod(const UInt &a, const UInt &o) {
        int n = a.words(), m = o.words();
        assert(m > 0);
        UInt q, r;
        if (n < m || m == 0) { r = a; return {q, r}; }
        W qq[N + 1], rr[N];
        infint_detail::divRem(qq, rr, a.w.data(), n, o.w.data(), m);
        std::copy(qq, qq + (n - m + 1), q.w.begin()); std::copy(rr, rr + m, r.w.begin());
        return {q, r};}
    UInt &operator/=(const UInt &o) { return *this = divMod(*this, o).first; }
    UInt &operator%=(const UInt &o) { return *this = divMod(*this, o).second; }

    UInt operator-() const { UInt r = ~*this; W one[1] = {1}; infint_detail::add(r.w.data(), r.w.data(), N, one, 1); return r; }
    friend UInt operator+(UInt a, const UInt &b) { a += b; return a; }
    friend UInt operator-(UInt a, const UInt &b) { a -= b; return a; }
    friend UInt operator*(UInt a, const UInt &b) { a *= b; return a; }
    friend UInt operator/(const UInt &a, const UInt &b) { return divMod(a, b).first; }
    friend UInt operator%(const UInt &a, const UInt &b) { return divMod(a, b).second; }
    // T: O(N^2), M: O(N); the high N words of the 2N-word product.
    friend UInt mulHigh(const UInt &a, const UInt &b) {
        W r[2 * N]; infint_detail::mulBasecase(r, a.w.data(), N, b.w.data(), N);
        UInt h; std::copy(r + N, r + 2 * N, h.w.begin());
        return h;}

    friend std::strong_ordering operator<=>(const UInt &a, const UInt &b) {
        for (int i = N - 1; i >= 0; --i) { if (a.w[size_t(i)] != b.w[size_t(i)]) { return a.w[size_t(i)] <=> b.w[size_t(i)]; } }
        return std::strong_ordering::equal;}
    friend bool operator==(const UInt &a, const UInt &b) { return a.w == b.w; }

    // T: O(N), M: O(1); shift counts in [0, 64 N); bits leave at the ends.
    UInt &operator<<=(int s) {
        assert(s >= 0 && s < 64 * N);
        if (s < 0 || s >= 64 * N) { w.fill(0); return *this; }
        int q = s / 64, r = s % 64;
        for (int i = N - 1; i >= 0; --i) {
            W x = i - q >= 0 ? w[size_t(i - q)] << r : 0;
            if (r && i - q - 1 >= 0) { x |= w[size_t(i - q - 1)] >> (64 - r); }
            w[size_t(i)] = x;}
        return *this;}
    UInt &operator>>=(int s) {
        assert(s >= 0 && s < 64 * N);
        if (s < 0 || s >= 64 * N) { w.fill(0); return *this; }
        int q = s / 64, r = s % 64;
        for (int i = 0; i < N; ++i) {
            W x = i + q < N ? w[size_t(i + q)] >> r : 0;
            if (r && i + q + 1 < N) { x |= w[size_t(i + q + 1)] << (64 - r); }
            w[size_t(i)] = x;}
        return *this;}
    friend UInt operator<<(UInt a, int s) { a <<= s; return a; }
    friend UInt operator>>(UInt a, int s) { a >>= s; return a; }
    friend UInt operator&(UInt a, const UInt &b) { a &= b; return a; }
    friend UInt operator|(UInt a, const UInt &b) { a |= b; return a; }
    friend UInt operator^(UInt a, const UInt &b) { a ^= b; return a; }
    UInt operator~() const { UInt r; for (int i = 0; i < N; ++i) { r.w[size_t(i)] = ~w[size_t(i)]; } return r; }
    UInt &operator&=(const UInt &o) { for (int i = 0; i < N; ++i) { w[size_t(i)] &= o.w[size_t(i)]; } return *this; }
    UInt &operator|=(const UInt &o) { for (int i = 0; i < N; ++i) { w[size_t(i)] |= o.w[size_t(i)]; } return *this; }
    UInt &operator^=(const UInt &o) { for (int i = 0; i < N; ++i) { w[size_t(i)] ^= o.w[size_t(i)]; } return *this; }
    friend int ctz(const UInt &a) {
        for (int i = 0; i < N; ++i) { if (a.w[size_t(i)]) { return 64 * i + std::countr_zero(a.w[size_t(i)]); } }
        return 0;}
    friend int popcount(const UInt &a) { int c = 0; for (W x : a.w) { c += std::popcount(x); } return c; }
    friend int bitLength(const UInt &a) { int k = a.words(); return k ? 64 * k - std::countl_zero(a.w[size_t(k) - 1]) : 0; }

    // One token as InfInt reads it (the two's-complement image of a negative value); the sentinel token sets failbit.
    friend istream &operator>>(istream &is, UInt &a) {
        InfInt t;
        if (is >> t) { if (t.is_inf) { is.setstate(std::ios_base::failbit); } else { a = UInt(t); } }
        return is;}
    friend ostream &operator<<(ostream &os, const UInt &a) { return os << InfInt(a); }
};
using u256 = UInt<4>;

template<> struct std::hash<InfInt> {
    size_t operator()(const InfInt &a) const noexcept {
        ulng h = 0x9E3779B97F4A7C15ULL ^ ulng(a.is_inf ? 2 : 0) ^ ulng(a.sgn == -1 && !a.isNil() ? 1 : 0);
        auto mix = [&](ulng x) { h ^= x; h *= 0xBF58476D1CE4E5B9ULL; h ^= h >> 31; };
        if (a.n.empty()) { mix(0); }
        for (ulng x : a.n) { mix(x); }
        return size_t(h);}
};
template<int N> struct std::hash<UInt<N>> {
    size_t operator()(const UInt<N> &a) const noexcept {
        ulng h = 0x9E3779B97F4A7C15ULL;
        for (ulng x : a.w) { h ^= x; h *= 0xBF58476D1CE4E5B9ULL; h ^= h >> 31; }
        return size_t(h);}
};

// std::format spec [[fill]align][sign][#][0][width][type] with a literal width and type d (default), b, B, o, x or X, as for integers.
template<> struct std::formatter<InfInt> {
    char fill = ' ', align = 0, sign = '-', type = 'd'; bool alt = false, zero = false; int width = 0;
    constexpr auto parse(std::format_parse_context &ctx) {
        auto it = ctx.begin(), end = ctx.end();
        auto isAlign = [](char c) { return c == '<' || c == '>' || c == '^'; };
        if (it != end && it + 1 != end && isAlign(it[1]) && *it != '{' && *it != '}') { fill = *it; align = it[1]; it += 2; }
        else if (it != end && isAlign(*it)) { align = *it++; }
        if (it != end && (*it == '+' || *it == '-' || *it == ' ')) { sign = *it++; }
        if (it != end && *it == '#') { alt = true; ++it; }
        if (it != end && *it == '0') { zero = true; ++it; }
        if (it != end && *it == '0') { throw std::format_error("InfInt: width must be nonzero"); }
        while (it != end && *it >= '0' && *it <= '9') {
            width = 10 * width + (*it++ - '0');
            if (width > 65535) { throw std::format_error("InfInt: width above 65535"); }}
        if (it != end && *it != '}') { type = *it++; }
        if (it != end && *it != '}') { throw std::format_error("InfInt: unsupported format spec"); }
        if (type != 'd' && type != 'b' && type != 'B' && type != 'o' && type != 'x' && type != 'X') { throw std::format_error("InfInt: bad presentation type"); }
        return it;}
    template<typename Ctx> auto format(const InfInt &a, Ctx &ctx) const {
        uint base = type == 'd' ? 10 : type == 'o' ? 8 : (type | 32) == 'x' ? 16 : 2;
        bool lower = type == 'x' || type == 'b';
        int bound = a.charsBound(base);
        infint_detail::Scratch s(size_t(bound + 7) / 8);
        char *buf = reinterpret_cast<char *>(s.p);
        string_view body(buf, size_t(a.toChars(buf, buf + bound, base, lower).ptr - buf)), prefix;
        char sgn = 0;
        if (body[0] == '-') { sgn = '-'; body.remove_prefix(1); }
        else if (sign != '-') { sgn = sign; }
        if (alt) { prefix = base == 16 ? (lower ? "0x" : "0X") : base == 2 ? (lower ? "0b" : "0B") : base == 8 && !a.isNil() ? "0" : ""; }
        int pad = max(0, width - int(body.size() + prefix.size()) - (sgn != 0));
        auto out = ctx.out();
        auto put = [&](char c, int k) { while (k-- > 0) { *out++ = c; } };
        auto puts = [&](string_view v) { out = std::copy(v.begin(), v.end(), out); };
        if (zero && !align) { if (sgn) { *out++ = sgn; } puts(prefix); put('0', pad); puts(body); return out; }
        int left = align == '<' ? 0 : align == '^' ? pad / 2 : pad;
        put(fill, left);
        if (sgn) { *out++ = sgn; }
        puts(prefix); puts(body); put(fill, pad - left);
        return out;}
};
template<int N> struct std::formatter<UInt<N>> : std::formatter<InfInt> {
    template<typename Ctx> auto format(const UInt<N> &a, Ctx &ctx) const { return std::formatter<InfInt>::format(InfInt(a), ctx); }
};
#line 3 "/home/Ausp3x/Documents/CompProg Library/01-Core/19-fastio.hpp"
#ifdef __AVX2__
#include <immintrin.h>
#endif
#ifdef __linux__
#include <sys/mman.h>
#include <sys/stat.h>
#endif

enum class FastIoStatus { Ok, Eof, Invalid, Overflow, Error };

namespace fastio_detail {
    // TAIL + 32 - k + len: the k-byte mask (k = 16 or 32) of a right-aligned token of len <= k bytes, 0 before it and 0xFF on it.
    alignas(64) inline constexpr char TAIL[64] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1), char(-1)};
    // T: O(1), M: O(1); whether the eight bytes of w (memory order) are all decimal digits.
    constexpr bool decWord(ulng w) { return ((w & 0xF0F0F0F0F0F0F0F0ULL) | (((w + 0x0606060606060606ULL) & 0xF0F0F0F0F0F0F0F0ULL) >> 4)) == 0x3333333333333333ULL; }
    // T: O(1), M: O(1); the value of the eight decimal digits of w (memory order, most significant first).
    constexpr ulng dec8(ulng w) {
        w = ((w & 0x0F0F0F0F0F0F0F0FULL) * 2561) >> 8;
        w = ((w & 0x00FF00FF00FF00FFULL) * 6553601) >> 16;
        return ((w & 0x0000FFFF0000FFFFULL) * 42949672960001ULL) >> 32;}
    // T: O(1), M: O(1); the value of the len (1-19) decimal digits ending at w + 32 (bytes before them ignored) and true, or false when one is not a digit.
    [[gnu::always_inline]] inline bool dec19(const char *w, int len, ulng &v) {
        bool ok = true;
#ifdef __AVX2__
        __m256i x = _mm256_blendv_epi8(_mm256_set1_epi8('0'), _mm256_loadu_si256(reinterpret_cast<const __m256i *>(w)), _mm256_loadu_si256(reinterpret_cast<const __m256i *>(TAIL + len)));
        x = _mm256_sub_epi8(x, _mm256_set1_epi8('0'));
        if (_mm256_movemask_epi8(_mm256_or_si256(x, _mm256_cmpgt_epi8(x, _mm256_set1_epi8(9))))) { return false; }
        // bytes to 2-, 4-, then 8-digit lanes; 64-bit lanes 0 and 2 hold the digits 17-24 (high half) and 9-16, 1-8 from the right
        x = _mm256_madd_epi16(_mm256_maddubs_epi16(x, _mm256_set1_epi16(0x010A)), _mm256_set1_epi32(0x00010064));
        x = _mm256_madd_epi16(_mm256_packus_epi32(x, x), _mm256_set1_epi32(0x00012710));
        ulng top = ulng(_mm256_extract_epi64(x, 0)) >> 32, low = ulng(_mm256_extract_epi64(x, 2));
        v = (top * 100000000 + (low & 0xFFFFFFFF)) * 100000000 + (low >> 32);
#else
        ulng g[3], valid = 1; v = 0;   // a word accumulator: a bool one changes GCC's scalar code in every driver
        std::memcpy(g, w + 8, 24);
        for (int k = 0; k < 3; ++k) {   // the first max(0, 24 - len - 8k) bytes of group k become '0' padding
            int pad = std::clamp(24 - len - 8 * k, 0, 8);
            ulng m = pad ? ~0ULL >> (64 - 8 * pad) : 0;
            g[k] = (g[k] & ~m) | (0x3030303030303030ULL & m);
            valid &= decWord(g[k]); v = 100000000 * v + dec8(g[k]);}
        ok = valid;
#endif
        return ok;}
    // T: O(1), M: O(1); whether the eight bytes of w (memory order) are all hex digits of either case.
    constexpr bool hexWord(ulng w) {
        constexpr ulng H = 0x8080808080808080ULL, L = 0x0101010101010101ULL;
        auto ge = [](ulng x, ulng k) { return ((x | H) - k * L) & H; };   // top bit of each byte: byte >= k (bytes below 0x80)
        ulng f = w | 0x2020202020202020ULL;
        return !(w & H) && ((ge(w, '0') & ~ge(w, '9' + 1)) | (ge(f, 'a') & ~ge(f, 'f' + 1))) == H;}
    // T: O(1), M: O(1); the value of the eight hex digits of w (memory order, most significant first), given hexWord(w).
    constexpr ulng hex8(ulng w) {
        w = (w & 0x0F0F0F0F0F0F0F0FULL) + 9 * ((w & 0x4040404040404040ULL) >> 6);
        w = ((w << 4) | (w >> 8)) & 0x00FF00FF00FF00FFULL;
        w = ((w << 8) | (w >> 16)) & 0x0000FFFF0000FFFFULL;
        return ((w << 16) | (w >> 32)) & 0xFFFFFFFF;}
    // T: O(1), M: O(1); the value of the len (1-16) hex digits (either case) ending at w + 16 (bytes before them ignored) and true, or false when one is not a hex digit.
    [[gnu::always_inline]] inline bool hex16(const char *w, int len, ulng &v) {
        bool ok = true;
#ifdef __AVX2__
        __m128i x = _mm_blendv_epi8(_mm_set1_epi8('0'), _mm_loadu_si128(reinterpret_cast<const __m128i *>(w)), _mm_loadu_si128(reinterpret_cast<const __m128i *>(TAIL + 16 + len)));
        __m128i alpha = _mm_cmpgt_epi8(x, _mm_set1_epi8('9')), d = _mm_add_epi8(_mm_and_si128(x, _mm_set1_epi8(0x0F)), _mm_and_si128(alpha, _mm_set1_epi8(9)));
        __m128i back = _mm_shuffle_epi8(_mm_setr_epi8('0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'), d);
        if (_mm_movemask_epi8(_mm_cmpeq_epi8(back, _mm_or_si128(x, _mm_and_si128(alpha, _mm_set1_epi8(0x20))))) != 0xFFFF) { return false; }
        d = _mm_maddubs_epi16(d, _mm_set1_epi16(0x0110));   // digit pairs to bytes, packed, then the bytes reversed
        v = __builtin_bswap64(ulng(_mm_cvtsi128_si64(_mm_packus_epi16(d, d))));
#else
        ulng g[2];
        std::memcpy(g, w, 16);
        for (int k = 0; k < 2; ++k) {   // the first max(0, 16 - len - 8k) bytes of group k become '0' padding
            int pad = std::clamp(16 - len - 8 * k, 0, 8);
            ulng m = pad ? ~0ULL >> (64 - 8 * pad) : 0;
            g[k] = (g[k] & ~m) | (0x3030303030303030ULL & m);}
        v = hex8(g[0]) << 32 | hex8(g[1]);
        ok = hexWord(g[0]) && hexWord(g[1]);
#endif
        return ok;}
    // T: O(1), M: O(1); the value lo + 2^64 hi of the len (1-32) hex digits (either case) ending at w + 32 (bytes before them ignored) and true, or
    // false when one is not a hex digit.
    [[gnu::always_inline]] inline bool hex32(const char *w, int len, ulng &lo, ulng &hi) {
        bool ok = true;
#ifdef __AVX2__
        __m256i x = _mm256_blendv_epi8(_mm256_set1_epi8('0'), _mm256_loadu_si256(reinterpret_cast<const __m256i *>(w)), _mm256_loadu_si256(reinterpret_cast<const __m256i *>(TAIL + len)));
        __m256i alpha = _mm256_cmpgt_epi8(x, _mm256_set1_epi8('9')), d = _mm256_add_epi8(_mm256_and_si256(x, _mm256_set1_epi8(0x0F)), _mm256_and_si256(alpha, _mm256_set1_epi8(9)));
        // a byte is a hex digit exactly when its value d prints back as the byte, with bit 5 set above '9' (checked over all 256 bytes)
        __m256i back = _mm256_shuffle_epi8(_mm256_setr_epi8('0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f', '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'), d);
        if (_mm256_movemask_epi8(_mm256_cmpeq_epi8(back, _mm256_or_si256(x, _mm256_and_si256(alpha, _mm256_set1_epi8(0x20))))) != -1) { return false; }
        // digit pairs to bytes, then 4-digit 16-bit lanes, then the words gathered most significant group last
        x = _mm256_madd_epi16(_mm256_maddubs_epi16(d, _mm256_set1_epi16(0x0110)), _mm256_set1_epi32(0x00010100));
        x = _mm256_permutevar8x32_epi32(_mm256_or_si256(_mm256_slli_epi32(x, 16), _mm256_srli_epi64(x, 32)), _mm256_setr_epi32(6, 4, 2, 0, 0, 0, 0, 0));
        lo = ulng(_mm256_extract_epi64(x, 0)); hi = ulng(_mm256_extract_epi64(x, 1));
#else
        ulng g[4], v[2] = {0, 0};
        std::memcpy(g, w, 32);
        for (int k = 0; k < 4; ++k) {   // the first max(0, 32 - len - 8k) bytes of group k become '0' padding
            int pad = std::clamp(32 - len - 8 * k, 0, 8);
            ulng m = pad ? ~0ULL >> (64 - 8 * pad) : 0;
            g[k] = (g[k] & ~m) | (0x3030303030303030ULL & m);
            ok &= hexWord(g[k]); v[k / 2] = v[k / 2] << 32 | hex8(g[k]);}
        hi = v[0]; lo = v[1];
#endif
        return ok;}
    // Integer tokens: the standard integer types but bool, and the 128-bit ones by name (strict modes do not count them as integral).
    template<typename T> concept Int = (std::is_integral_v<T> && !std::is_same_v<T, bool>) || std::is_same_v<T, lll> || std::is_same_v<T, ulll>;
    inline constexpr array<ulng, 20> POW10 = []() { array<ulng, 20> p{1}; for (int i = 1; i < 20; ++i) { p[i] = 10 * p[i - 1]; } return p; }();
    inline constexpr char DIGITS2[201] = "00010203040506070809101112131415161718192021222324252627282930313233343536373839404142434445464748495051525354555657585960616263646566676869707172737475767778798081828384858687888990919293949596979899";
    inline constexpr ulng E19 = 10000000000000000000ULL, E16 = 10000000000000000ULL;
    // T: O(1), M: O(1); the decimal digits of v (one for zero): log10(2) > 1233 / 2^12, so one power settles it.
    constexpr int decLen(ulng v) { int t = std::bit_width(v) * 1233 >> 12; return t + (v >= POW10[size_t(t)]) + !v; }
    // T: O(1), M: O(1); the eight decimal digits of v < 10^8 as bytes in memory order: 4 + 4, 2 + 2 and 1 + 1 digits split in lanes by exact reciprocal products.
    [[gnu::always_inline]] inline ulng dec8Chars(uint v) {
        ulng x = v / 10000 | ulng(v % 10000) << 32;
        ulng q = (x * 10486 >> 20) & 0x0000007F0000007FULL; x = q | (x - 100 * q) << 16;
        q = (x * 103 >> 10) & 0x000F000F000F000FULL; x = q | (x - 10 * q) << 8;
        return x + 0x3030303030303030ULL;}
#ifdef __AVX2__
    // T: O(1), M: O(1); the 16 decimal digits of hi * 10^8 + lo (both below 10^8) as bytes: dec8Chars in two 64-bit lanes.
    [[gnu::always_inline]] inline __m128i dec16Chars(uint hi, uint lo) {
        __m128i x = _mm_set_epi64x(lng(lo), lng(hi)), q4 = _mm_srli_epi64(_mm_mul_epu32(x, _mm_set1_epi64x(0xD1B71759)), 45);
        __m128i y = _mm_or_si128(q4, _mm_slli_epi64(_mm_sub_epi64(x, _mm_mul_epu32(q4, _mm_set1_epi64x(10000))), 32));
        __m128i h = _mm_srli_epi16(_mm_mulhi_epu16(y, _mm_set1_epi32(5243)), 3);
        __m128i z = _mm_or_si128(h, _mm_slli_epi32(_mm_sub_epi16(y, _mm_mullo_epi16(h, _mm_set1_epi32(100))), 16));
        __m128i d = _mm_srli_epi16(_mm_mullo_epi16(z, _mm_set1_epi16(103)), 10);
        return _mm_add_epi8(_mm_or_si128(d, _mm_slli_epi16(_mm_sub_epi16(z, _mm_mullo_epi16(d, _mm_set1_epi16(10))), 8)), _mm_set1_epi8('0'));}
#endif
    // T: O(1), M: O(1); the decimal digits of v at o (one for zero) by stores into [o, o + 24) and no branch on the length; returns the end.
    [[gnu::always_inline]] inline char *writeDec(char *o, ulng v) {
        if (v < 100) { std::memcpy(o, DIGITS2 + 2 * v + (v < 10), 2); return o + 1 + (v >= 10); }
        if (v < 100000000) { ulng g = dec8Chars(uint(v)); int z = std::countr_zero((g ^ 0x3030303030303030ULL) | 1ULL << 56) >> 3; g >>= 8 * z; std::memcpy(o, &g, 8); return o + 8 - z; }
        ulng r = v % E16;
        int len = decLen(v), z = 20 - len;   // leading zeros of the 20 digits
#ifdef __AVX2__
        auto pos = [](int a) { return a & ~(a >> 31); };   // max(a, 0) by a mask: GCC compiles a selection to branches
        alignas(32) static constexpr char SHIFT[32] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
        uint top = uint(dec8Chars(uint(v / E16)) >> 32) >> (8 * (z - pos(z - 3)));   // the top four digits from the first nonzero one
        std::memcpy(o, &top, 4);
        _mm_storeu_si128(reinterpret_cast<__m128i *>(o + pos(4 - z)), _mm_shuffle_epi8(dec16Chars(uint(r / 100000000), uint(r % 100000000)), _mm_loadu_si128(reinterpret_cast<const __m128i *>(SHIFT + pos(z - 4)))));
#else
        ulng g[5] = {dec8Chars(uint(v / E16)), dec8Chars(uint(r / 100000000)), dec8Chars(uint(r % 100000000)), 0, 0};
        int s = 8 * ((z + 4) & 7);
        const ulng *a = g + (z + 4) / 8;   // the words from the first digit's, indexed rather than selected
        ulng w0 = ulng((ulll(a[1]) << 64 | a[0]) >> s), w1 = ulng((ulll(a[2]) << 64 | a[1]) >> s), w2 = a[2] >> s;
        std::memcpy(o, &w0, 8); std::memcpy(o + 8, &w1, 8); std::memcpy(o + 16, &w2, 8);   // three stores: one built through memory would block forwarding
#endif
        return o + len;}
    // T: O(1), M: O(1); the 19 decimal digits of v < 10^19 at o, leading zeros included, by stores into [o, o + 19).
    inline char *dec19Chars(char *o, ulng v) {
        ulng q = v / E16, r = v - q * E16;
        uint top = uint(dec8Chars(uint(q)) >> 40);
        std::memcpy(o, &top, 4);
#ifdef __AVX2__
        _mm_storeu_si128(reinterpret_cast<__m128i *>(o + 3), dec16Chars(uint(r / 100000000), uint(r % 100000000)));
#else
        ulng a = dec8Chars(uint(r / 100000000)), b = dec8Chars(uint(r % 100000000));
        std::memcpy(o + 3, &a, 8); std::memcpy(o + 11, &b, 8);
#endif
        return o + 19;}
    // T: O(1), M: O(1); the decimal digits of v at o (one for zero) by stores into [o, o + 40); v >= 2^64 splits at 10^19 by a Moller-Granlund reciprocal.
    inline char *writeDec(char *o, ulll v) {
        constexpr ulng INV = ulng(((ulll(~E19) << 64) | ~0ULL) / E19);
        constexpr ulll E38 = ulll(E19) * E19;
        if (!(v >> 64)) { return writeDec(o, ulng(v)); }
        bool full = v >= E38;   // 39 digits: the top one apart, then 38 in two padded blocks
        if (full) { int top = 1 + (v >= 2 * E38) + (v >= 3 * E38); *o++ = char('0' + top); v -= ulll(top) * E38; }
        ulng hi = ulng(v >> 64), lo = ulng(v);   // hi < 10^19: one two-by-one step
        ulll t = ulll(INV) * hi + v;
        ulng q = ulng(t >> 64) + 1, r = lo - q * E19;
        ulng m = ulng(0) - ulng(r > ulng(t)); q += m; r += m & E19;   // the likely correction by a mask: GCC branches on it, mispredicted about half the time
        if (r >= E19) { ++q; r -= E19; }
        if (full) { o = dec19Chars(o, q); }
        else { o = writeDec(o, q); }
        return dec19Chars(o, r);}
    // T: O(1), M: O(1); the 16 hex digits of v at o (uppercase).
    [[gnu::always_inline]] inline char *hex16Chars(char *o, ulng v) {
#ifdef __AVX2__
        __m128i x = _mm_cvtsi64_si128(lng(__builtin_bswap64(v))), m = _mm_set1_epi8(0x0F);
        x = _mm_unpacklo_epi8(_mm_and_si128(_mm_srli_epi16(x, 4), m), _mm_and_si128(x, m));
        _mm_storeu_si128(reinterpret_cast<__m128i *>(o), _mm_shuffle_epi8(_mm_setr_epi8('0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'), x));
#else
        auto half = [](uint h) {   // nibbles spread to bytes, then '0' + d plus 7 above 9
            ulng w = h;
            w = (w | (w << 16)) & 0x0000FFFF0000FFFFULL;
            w = (w | (w << 8)) & 0x00FF00FF00FF00FFULL;
            w = (w | (w << 4)) & 0x0F0F0F0F0F0F0F0FULL;
            return __builtin_bswap64(w + 0x3030303030303030ULL + 7 * (((w + 0x3636363636363636ULL) & 0x4040404040404040ULL) >> 6));};
        ulng a = half(uint(v >> 32)), b = half(uint(v));
        std::memcpy(o, &a, 8); std::memcpy(o + 8, &b, 8);
#endif
        return o + 16;}
    // T: O(1), M: O(1); the hex digits of v at o (one for zero) by stores into [o, o + 16); returns the end.
    [[gnu::always_inline]] inline char *writeHex(char *o, ulng v) {
        int top = 16 - (std::countl_zero(v | 1) >> 2);   // a shift: GCC compiles this division to idiv
        hex16Chars(o, v << (64 - 4 * top)); return o + top;}
    // T: O(1), M: O(1); the same for v < 2^128 by stores into [o, o + 32): the top word shifted to its first digit, then the low word (past the end for one word).
    [[gnu::always_inline]] inline char *writeHex(char *o, ulll v) {
        ulng lo = ulng(v), hi = ulng(v >> 64), two = ulng(0) - (hi != 0), w = (hi & two) | (lo & ~two);   // the top word by a mask: a selection compiles to a branch
        int top = 16 - (std::countl_zero(w | 1) >> 2);
        hex16Chars(o, w << (64 - 4 * top)); hex16Chars(o + top, lo);
        return o + top + (two & 16);}
    // T: O(b), M: O(1); the digits of v in base B (2-36) at o (uppercase, one for zero), by stores into [o, o + 128); returns the end.
    template<uint B, typename U>
    [[gnu::noinline]] char *writeBase(char *o, U v) {
        char s[128]; int n = 128;
        do { s[--n] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[int(v % B)]; v /= B; } while (v);
        std::memcpy(o, s + n, size_t(128 - n)); return o + 128 - n;}
    inline constexpr size_t HUGE_PAGE = size_t(1) << 21;
    // T: O(1), M: O(1); frees ::operator new storage of alignment a.
    struct AlignedFree { size_t a; void operator()(char *p) const { ::operator delete(p, std::align_val_t(a)); } };
    // Text-number types: read from one token in a base (InfInt, InfIntMini, Rational) and written into a caller buffer (InfInt); Exact: T{v} without
    // narrowing, so assigning v keeps its value.
    template<typename T, typename I> concept Exact = requires(T &x, I v) { T{v}; x = v; };
    template<typename T> concept TextIn = requires(T &x, string_view s, uint base) { { x.read(s, base) } -> std::same_as<bool>; };
    template<typename T> concept TextOut = requires(const T &x, char *o, uint base) { { x.charsBound(base) } -> std::convertible_to<int>; { x.toChars(o, o, base) } -> std::same_as<std::to_chars_result>; };
} // namespace fastio_detail

// T: O(n) for n bytes read, M: O(N) plus O(L) per token crossing a refill, or for N = 0 the whole stream (a private mapping of a regular file on Linux); borrowed byte FILE*.
// Whole [+/-] tokens in base B (a template argument, 10 by default), readDouble from_chars-exact; failure leaves x unchanged with Error > Invalid > Overflow; N = 1 for interactive pipes.
template<int N = 1 << 16>
struct FastInput {
    static_assert(N >= 0);
    std::FILE *file;
    array<uint8_t, N> buf;
    const uint8_t *b0 = buf.data(), *p = b0, *e = b0;
    string tok;
    char pad[64];
    vector<uint8_t> all;
    size_t mapped = 0;
    size_t held = 0;   // N = 0 after a read error: the trailing nonspace bytes, past e until fill() reaches them, so a token they end reports the error
    bool cut = false;   // N = 0: the load stopped at a read error
    FastIoStatus status = FastIoStatus::Ok;

    explicit FastInput(std::FILE *f = stdin) : file(f) {
        assert(file);
        if constexpr (N == 0) { load(); }}
    FastInput(const FastInput &) = delete;
    FastInput &operator=(const FastInput &) = delete;
    FastInput(FastInput &&) = delete;
    FastInput &operator=(FastInput &&) = delete;
#ifdef __linux__
    ~FastInput() { if (mapped) { munmap(const_cast<uint8_t *>(b0), mapped); } }
#endif
    // The whole stream for N = 0: a private mapping of a regular file from its current offset (Linux), else everything fread returns.
    void load() {
#ifdef __linux__
        struct stat st;
        if (fstat(fileno(file), &st) == 0 && S_ISREG(st.st_mode)) {
            lng at = std::ftell(file), len = st.st_size;
            void *m = at >= 0 && at < len ? mmap(nullptr, size_t(len), PROT_READ, MAP_PRIVATE | MAP_POPULATE, fileno(file), 0) : MAP_FAILED;
            if (m != MAP_FAILED) { mapped = size_t(len); b0 = static_cast<const uint8_t *>(m); p = b0 + at; e = b0 + len; return; }}
#endif
        size_t len = 0;
        while (!std::feof(file) && !std::ferror(file)) {
            all.resize(max(2 * all.size(), size_t(1) << 16));
            len += std::fread(all.data() + len, 1, all.size() - len, file);}
        if ((cut = std::ferror(file))) { while (held < len && !space(all[len - 1 - held])) { ++held; }}
        b0 = p = all.data(); e = p + len - held;}

    static bool space(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
#ifdef __AVX2__
    // Bit i: p[i] (i < 32) is whitespace: the byte equals its low nibble's entry in a table of the six (a byte from 0x80 looks up zero).
    static uint spaceMask(const uint8_t *p) {
        __m256i x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
        __m256i ws = _mm256_setr_epi8(' ', 0, 0, 0, 0, 0, 0, 0, 0, '\t', '\n', '\v', '\f', '\r', 0, 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, '\t', '\n', '\v', '\f', '\r', 0, 0);
        return uint(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_shuffle_epi8(ws, x), x)));}
#endif
    // The bytes 1 KiB ahead of p into the cache, by an integer address: it may lie past the buffer, and a prefetch never faults.
    static void prefetch(const uint8_t *p) { __builtin_prefetch(reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(p) + 1024)); }
    // The first whitespace byte in [p, e), else e.
    static const uint8_t *tokenEnd(const uint8_t *p, const uint8_t *e) {
#ifdef __AVX2__
        for (; e - p >= 64; p += 64) {   // two loads per test
            prefetch(p);
            if (ulng m = spaceMask(p) | ulng(spaceMask(p + 32)) << 32) { return p + std::countr_zero(m); }}
        for (; e - p >= 32; p += 32) {
            if (uint m = spaceMask(p)) { return p + std::countr_zero(m); }}
#else
        for (ulng x; e - p >= 8; p += 8) {   // bytes below '!' flagged from the lowest one up (control bytes that are data resume byte by byte)
            prefetch(p); std::memcpy(&x, p, 8);
            if (ulng m = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL) { p += std::countr_zero(m) / 8; break; }}
#endif
        while (p < e && !space(*p)) { ++p; }
        return p;}
    // Whether unread bytes remain, reading the next block (N > 0) when none is buffered; sets status.
    bool fill() {
        if (p == e) {
            if constexpr (N > 0) {
                if (!std::ferror(file) && !std::feof(file)) { p = buf.data(); e = p + std::fread(buf.data(), 1, N, file); }}
            else { size_t k = min(held, size_t(31)); e += k; held -= k; }   // at most 31 at a time: readToken's 32-byte path never sees them
            if (p == e) { status = std::ferror(file) ? FastIoStatus::Error : FastIoStatus::Eof; return false; }}
        status = FastIoStatus::Ok; return true;}
    int peek() { return fill() ? *p : EOF; }
    int get() { return fill() ? *p++ : EOF; }
    bool skipSpace() {
        while (fill()) {
            const uint8_t *q = p;   // a local cursor: stores through the member would alias the bytes read
            while (q < e && space(*q)) { ++q; }
            p = q;
            if (q < e) { return true; }}
        return false;}

    bool readChar(char &x) {
        if (!skipSpace()) { return false; }
        x = char(*p++); return true;}
    // The view stays valid until the next read; it points into the input unless the token crossed a refill.
    [[gnu::always_inline]] bool readToken(string_view &x) {
#ifdef __AVX2__
        if (e - p >= 32) {   // the leading whitespace within one 32-byte load: the token ends in it or is scanned on from its end
            uint ws = spaceMask(p), end = ws & (ws + 1);   // ws without its trailing ones: the whitespace after the token
            if (~ws) {
                const uint8_t *s = p + std::countr_one(ws), *t = end ? p + std::countr_zero(end) : tokenEnd(p + 32, e);
                if (N == 0 || t < e) { p = t; x = {reinterpret_cast<const char *>(s), size_t(t - s)}; status = FastIoStatus::Ok; return true; }}}
#endif
        string_view s = tokenRest();   // empty on failure: a token has a byte
        if (s.empty()) { return false; }
        x = s; return true;}
    // The rest of readToken, out of line: a load of whitespace only, the last 31 bytes, a token reaching the end of a block, refills.
    [[gnu::noinline]] string_view tokenRest() {
        if (!skipSpace()) { return {}; }
        const uint8_t *s = p; p = tokenEnd(p, e);
        if (N == 0 && p == e && cut) { p = e += std::exchange(held, 0); status = FastIoStatus::Error; return {}; }   // a token a read error cut, consumed whole
        if (N == 0 || p < e) { return {reinterpret_cast<const char *>(s), size_t(p - s)}; }
        tok.assign(s, p);
        while (fill()) {
            s = p; p = tokenEnd(p, e); tok.append(s, p);
            if (p < e) { break; }}
        if (status == FastIoStatus::Error) { return {}; }
        status = FastIoStatus::Ok; return tok;}
    bool readToken(string &x) {
        string_view s;
        if (!readToken(s)) { return false; }
        x.assign(s); return true;}
    // The 64 bytes ending at the end of the token s (at most 64 bytes) from the buffer holding it, or s right-aligned in pad when it starts closer.
    const char *window(string_view s) {
        const char *lo = N > 0 && s.data() == tok.data() ? tok.data() : reinterpret_cast<const char *>(b0), *t = s.data() + s.size();
        return t - lo >= 64 ? t - 64 : padded(s);}
    [[gnu::noinline]] const char *padded(string_view s) {
        std::memset(pad, '0', 64); std::memcpy(pad + 64 - s.size(), s.data(), s.size());
        return pad;}
    bool readLine(string &x) {
        if (!fill()) { return false; }
        string s;
        while (fill()) {
            auto *nl = static_cast<const uint8_t *>(std::memchr(p, '\n', size_t(e - p)));
            s.append(p, nl ? nl : e); p = nl ? nl + 1 : e;
            if (nl) { break; }}
        if (status == FastIoStatus::Error) { return false; }
        if (!s.empty() && s.back() == '\r') { s.pop_back(); }
        x = std::move(s); status = FastIoStatus::Ok; return true;}

    // [+/-] digits in base B (2-36, either case); 1 to 19 decimal or 1 to 32 hex digits in one window, the rest out of line.
    template<int B = 10, fastio_detail::Int T>
    [[gnu::always_inline]] bool readInt(T &x) {
        string_view s;
        return readToken(s) && parseInt<B>(s, x);}
    // The value of a token s that readToken returned, while s is valid (the window before its end is then in the buffer or padded).
    template<int B = 10, fastio_detail::Int T>
    [[gnu::always_inline]] bool parseInt(string_view s, T &x) {
        static_assert(B >= 2 && B <= 36);
        status = FastIoStatus::Ok;
        using U = std::conditional_t<(sizeof(T) > 8), ulll, ulng>;
        constexpr bool SIGNED = T(-1) < T(0);
        constexpr U MAX = (~U(0) >> (8 * (sizeof(U) - sizeof(T)))) >> SIGNED;
        const char *t = s.data() + s.size(), *lo = N > 0 && s.data() == tok.data() ? tok.data() : reinterpret_cast<const char *>(b0);
        int neg = 0, len = int(s.size());
        if constexpr (SIGNED) { neg = s[0] == '-'; len -= neg || s[0] == '+'; }   // a sign of unsigned T fails the kernels: out of line
        ulng v, hi = 0;
        if (t - lo >= 32 && (!SIGNED || len >= 1) && ((B == 10 && len <= 19 && fastio_detail::dec19(t - 32, len, v))
                || (B == 16 && len <= int(2 * sizeof(U)) && (sizeof(U) > 8 ? fastio_detail::hex32(t - 32, len, v, hi) : fastio_detail::hex16(t - 16, len, v))))) {
            U u = v, m = U(0) - U(neg);   // the sign applied as a mask
            if constexpr (sizeof(U) > 8) { u |= U(hi) << 64; }
            if (u > MAX + U(neg)) { status = FastIoStatus::Overflow; return false; }
            x = T((u ^ m) - m); return true;}
        return intRest<B>(x, s);}
    // The rest of readInt, out of line: tokens near the buffer start, 20 to 38 decimal digits for 128 bits, other bases and longer tokens.
    template<int B, fastio_detail::Int T>
    [[gnu::noinline]] bool intRest(T &x, string_view s) {
        using U = std::conditional_t<(sizeof(T) > 8), ulll, ulng>;
        constexpr bool SIGNED = T(-1) < T(0);
        constexpr U MAX = (~U(0) >> (8 * (sizeof(U) - sizeof(T)))) >> SIGNED;
        int neg = s[0] == '-', len = int(s.size()) - (neg || s[0] == '+');
        U lim = MAX + U(neg), v = 0;
        bool bad = !len || (neg && !SIGNED), over = false;
        ulng a, b = 0;
        const char *w = s.size() <= 64 ? window(s) + 32 : nullptr;
        if (bad) {}
        else if (w && B == 10 && len <= 19 && fastio_detail::dec19(w, len, a)) { v = a; over = v > lim; }
        else if (w && B == 10 && sizeof(U) > 8 && len <= 38 && fastio_detail::dec19(w, 19, a) && fastio_detail::dec19(w - 19, len - 19, b)) {
            v = U(b) * fastio_detail::E19 + a; over = v > lim;}   // below 10^38 < 2^127
        else if (w && B == 16 && len <= int(2 * sizeof(U)) && fastio_detail::hex32(w, len, a, b)) {
            v = a;
            if constexpr (sizeof(U) > 8) { v |= U(b) << 64; }
            over = v > lim;}
        else {   // digit by digit up to an overflow, then only validity (eight bytes at a time in base 10 and 16)
            U q = lim / uint(B), r = lim % uint(B);
            for (const char *c = s.data() + s.size() - len, *t = s.data() + s.size(); c < t && !bad; ++c) {
                if (ulng g; over && t - c >= 8 && (B == 10 || B == 16)) {
                    std::memcpy(&g, c, 8); c += 7;
                    bad = !(B == 10 ? fastio_detail::decWord(g) : fastio_detail::hexWord(g)); continue;}
                uint l = uint((uint8_t(*c) | 0x20) - 'a'), d = uint8_t(*c) <= '9' ? uint(uint8_t(*c) - '0') : l < 26 ? l + 10 : 36;   // bytes below '0' wrap past 36
                if (d >= uint(B)) { bad = true; }
                else if (v > q || (v == q && d > r)) { over = true; }
                else if (!over) { v = v * uint(B) + d; }}}
        status = bad ? FastIoStatus::Invalid : over ? FastIoStatus::Overflow : FastIoStatus::Ok;
        if (status != FastIoStatus::Ok) { return false; }
        U m = U(0) - U(neg);
        x = T((v ^ m) - m); return true;}
    template<typename T> requires std::is_same_v<T, float> || std::is_same_v<T, double>
    bool readDouble(T &x) {
        string_view s;
        if (!readToken(s)) { return false; }
        const char *b = s.data(), *t = b + s.size();
        T v = 0;
        if (*b == '+' && (++b == t || *b == '-')) { status = FastIoStatus::Invalid; return false; }
        auto [q, ec] = std::from_chars(b, t, v);
        status = ec == std::errc::invalid_argument || q != t ? FastIoStatus::Invalid
               : ec == std::errc::result_out_of_range ? FastIoStatus::Overflow : FastIoStatus::Ok;
        if (status != FastIoStatus::Ok) { return false; }
        x = v; return true;}
    template<int B = 10, fastio_detail::TextIn T>
    [[gnu::always_inline]] bool readText(T &x) {
        static_assert(B >= 2 && B <= 36);
        string_view s;
        if (!readToken(s)) { return false; }
        if constexpr (fastio_detail::Exact<T, lng>) {   // decimal or hex integers below 2^63 (2^127 when T takes lll exactly) by assignment, which read must agree with
            constexpr bool wide = fastio_detail::Exact<T, lll>;
            const char *t = s.data() + s.size(), *lo = N > 0 && s.data() == tok.data() ? tok.data() : reinterpret_cast<const char *>(b0);
            int neg = s[0] == '-', len = int(s.size()) - (neg || s[0] == '+');
            lng m = -lng(neg);   // the sign applied as a mask: a branch on it would be mispredicted
            ulng v, hi;
            if (t - lo >= 64 && len >= 1) {   // 32 bytes before the token's end in the buffer holding it (64 for the two decimal windows)
                if (B == 16 && len <= (wide ? 31 : 15) && fastio_detail::hex32(t - 32, len, v, hi)) {
                    if constexpr (wide) { x = ((lll(hi) << 64 | v) ^ m) - m; }
                    else { x = (lng(v) ^ m) - m; }
                    return true;}
                if (B == 10 && len <= 18 && fastio_detail::dec19(t - 32, len, v)) { x = (lng(v) ^ m) - m; return true; }}}
        return textRest<B>(x, s);}
    // The rest of readText, out of line: tokens near the buffer start, 19 to 38 decimal digits, other bases, and x.read.
    template<int B, fastio_detail::TextIn T>
    [[gnu::noinline]] bool textRest(T &x, string_view s) {
        if constexpr (fastio_detail::Exact<T, lng>) {
            constexpr bool wide = fastio_detail::Exact<T, lll>;
            int neg = s[0] == '-', len = int(s.size()) - (neg || s[0] == '+');
            lng m = -lng(neg);
            ulng v, hi;
            const char *w = window(s) + 32;
            if (B == 16 && len >= 1 && len <= (wide ? 31 : 15) && fastio_detail::hex32(w, len, v, hi)) {
                if constexpr (wide) { x = ((lll(hi) << 64 | v) ^ m) - m; }
                else { x = (lng(v) ^ m) - m; }
                return true;}
            if (B == 10 && len >= 1 && len <= 18 && fastio_detail::dec19(w, len, v)) { x = (lng(v) ^ m) - m; return true; }
            if constexpr (wide) {   // 19 to 38 decimal digits: two windows
                if (B == 10 && len > 18 && len <= 38 && fastio_detail::dec19(w, 19, v) && fastio_detail::dec19(w - 19, len - 19, hi)) {
                    x = (lll(ulll(hi) * 10000000000000000000ULL + v) ^ m) - m; return true;}}}
        if (!x.read(s, uint(B))) { status = FastIoStatus::Invalid; return false; }
        return true;}
    template<int B = 10, typename T>
    [[gnu::always_inline]] bool read(T &x) {
        if constexpr (std::is_same_v<T, char>) { return readChar(x); }
        else if constexpr (std::is_same_v<T, string> || std::is_same_v<T, string_view>) { return readToken(x); }
        else if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>) { return readDouble(x); }
        else if constexpr (fastio_detail::Int<T>) { return readInt<B>(x); }
        else if constexpr (fastio_detail::TextIn<T>) { return readText<B>(x); }
        else if constexpr (std::ranges::range<T>) {
            for (auto &y : x) {
                if (!read<B>(y)) { return false; }}
            return true;}
        else { return std::apply([&](auto &...ys) { return (read<B>(ys) && ...); }, x); }}
    template<int B = 10, typename ...Ts> requires (sizeof...(Ts) > 1)
    [[gnu::always_inline]] bool read(Ts &...xs) { return (read<B>(xs) && ...); }
};

// T: O(n) for n bytes written, M: O(N); borrowed byte FILE*, sticky errors, flush before an interactive read.
// Integers and text in base B (a template argument, 10 by default); writeDouble/print use to_chars fixed with 0 <= precision <= 200; print separates by spaces, ends with '\n'.
template<int N = 1 << 16>
struct FastOutput {
    static_assert(N > 0);
    std::FILE *file;
    array<char, N> buf;
    int pos = 0, precision = 15;
    bool error = false, pending = false;

    explicit FastOutput(std::FILE *f = stdout) : file(f) { assert(file); }
    FastOutput(const FastOutput &) = delete;
    FastOutput &operator=(const FastOutput &) = delete;
    FastOutput(FastOutput &&) = delete;
    FastOutput &operator=(FastOutput &&) = delete;
    ~FastOutput() { if (pos || pending) { flush(); } }

    bool drain() {
        if (error) { return false; }
        int n = pos; pos = 0;
        pending |= n != 0;
        if (n && (std::fwrite(buf.data(), 1, n, file) != size_t(n) || std::ferror(file))) {
            error = true;}
        return !error;}
    bool flush() {
        if (!drain()) { return false; }
        if (std::fflush(file) == EOF) { error = true; }
        else { pending = false; }
        return !error;}

    bool put(char c) {
        if (error || (pos == N && !drain())) { return false; }
        buf[pos++] = c; return true;}
    bool write(string_view s, char end = '\0') {
        if (error || (s.size() > size_t(N - pos) && !drain())) { return false; }
        if (s.size() >= size_t(N)) {   // a block of at least N bytes goes to the stream directly
            pending = true;
            if (std::fwrite(s.data(), 1, s.size(), file) != s.size() || std::ferror(file)) { error = true; return false; }}
        else if (!s.empty()) { std::memcpy(buf.data() + pos, s.data(), s.size()); pos += int(s.size()); }
        return !end || put(end);}
    // x in base B (2-36, uppercase): decimal and hex by the wide kernels, other bases digit by digit.
    template<int B = 10, fastio_detail::Int T>
    [[gnu::always_inline]] bool writeInt(T x, char end = '\0') {
        constexpr int W = 160;   // a sign, 128 binary digits and the kernels' stores past the end
        if constexpr (N < W) {
            char s[W];
            return write(string_view(s, size_t(intText<B>(s, x, end) - s)));}
        else {
            if (error || (N - pos < W && !drain())) { return false; }
            pos = int(intText<B>(buf.data() + pos, x, end) - buf.data()); return true;}}
    // The text of x and end (none for '\0') at o; returns the end.
    template<int B, fastio_detail::Int T>
    [[gnu::always_inline]] char *intText(char *o, T x, char end) const {
        static_assert(B >= 2 && B <= 36);
        using U = std::conditional_t<(sizeof(T) > 8), ulll, ulng>;
        U v = U(x);
        if constexpr (T(-1) < T(0)) {
            U m = U(0) - U(x < 0);
            *o = '-'; o += x < 0; v = (v ^ m) - m;}
        if constexpr (B == 10) { o = fastio_detail::writeDec(o, v); }
        else if constexpr (B == 16) { o = fastio_detail::writeHex(o, v); }
        else { o = fastio_detail::writeBase<uint(B)>(o, v); }
        *o = end; return o + (end != '\0');}
    bool writeDouble(double x, int p, char end = '\0') {
        assert(0 <= p && p <= 200);
        char s[512];
        auto r = std::to_chars(s, s + 512, x, std::chars_format::fixed, p);
        return write(string_view(s, r.ptr - s), end);}
    template<typename T> requires std::is_same_v<T, long double>
    bool writeDouble(T, int, char = '\0') = delete;
    template<int B = 10, fastio_detail::TextOut T>
    [[gnu::always_inline]] bool writeText(const T &x) {
        static_assert(B >= 2 && B <= 36);
        if (!error) {   // the text straight into the rest of the buffer (toChars refuses longer text before converting it)
            auto [q, ec] = x.toChars(buf.data() + pos, buf.data() + N, uint(B));
            if (ec == std::errc()) { pos = int(q - buf.data()); return true; }}
        return textRest<B>(x);}
    // The rest of writeText, out of line: a drain when the bound is short, and text longer than the buffer through a temporary.
    template<int B, fastio_detail::TextOut T>
    [[gnu::noinline]] bool textRest(const T &x) {
        int k = x.charsBound(uint(B));
        if (error || (k > N - pos && !drain())) { return false; }
        if (k <= N) { pos = int(x.toChars(buf.data() + pos, buf.data() + N, uint(B)).ptr - buf.data()); return true; }
        size_t a = size_t(k) >= fastio_detail::HUGE_PAGE / 4 ? fastio_detail::HUGE_PAGE : 64, n = (size_t(k) + a - 1) & ~(a - 1);   // from 512 KiB whole 2 MiB pages, advised huge: one fault per 2 MiB
        std::unique_ptr<char[], fastio_detail::AlignedFree> s(static_cast<char *>(::operator new(n, std::align_val_t(a))), {a});
#ifdef __linux__
        if (a == fastio_detail::HUGE_PAGE) { madvise(s.get(), n, MADV_HUGEPAGE); }
#endif
        return write(string_view(s.get(), size_t(x.toChars(s.get(), s.get() + k, uint(B)).ptr - s.get())));}
    template<int B = 10, typename T>
    bool writeValue(const T &x) {
        if constexpr (std::is_same_v<T, char>) { return put(x); }
        else if constexpr (std::is_same_v<T, bool>) { return put(char('0' + x)); }
        else if constexpr (std::is_convertible_v<const T &, string_view>) { return write(x); }
        else if constexpr (std::is_floating_point_v<T>) { return writeDouble(x, precision); }
        else if constexpr (fastio_detail::Int<T>) { return writeInt<B>(x); }
        else if constexpr (fastio_detail::TextOut<T>) { return writeText<B>(x); }
        else if constexpr (std::ranges::range<T>) {
            bool first = true;
            for (const auto &y : x) {
                if (!(first || put(' ')) || !writeValue<B>(y)) { return false; }
                first = false;}
            return true;}
        else {
            bool first = true;
            return std::apply([&](const auto &...ys) { return (((std::exchange(first, false) || put(' ')) && writeValue<B>(ys)) && ...); }, x);}}
    template<int B = 10, typename ...Ts>
    bool print(const Ts &...xs) {
        if constexpr (sizeof...(Ts) > 0 && ((fastio_detail::Int<Ts> && !std::is_same_v<Ts, char>) && ...) && N >= 160 * int(sizeof...(Ts))) {   // integers alone (char goes to put): one room check, then the texts and separators through a local cursor
            if (error || (N - pos < 160 * int(sizeof...(Ts)) && !drain())) { return false; }
            char *o = buf.data() + pos; int k = 0;
            ((o = intText<B>(o, xs, ++k < int(sizeof...(Ts)) ? ' ' : '\n')), ...);
            pos = int(o - buf.data()); return true;}
        [[maybe_unused]] bool first = true;
        return (((std::exchange(first, false) || put(' ')) && writeValue<B>(xs)) && ...) && put('\n');}
};
#line 6 "src/01-Yosupo/02-Big Integers/07-additionhex.cpp"

// pj 向けに足した入出力の補助。Ausp3x の parseInt<16, T> と同じ判定で、桁あふれや
// 符号の付いた符号なしのトークンは false を返し、呼び側が InfInt の read に回す。
// 出力は 16 進の大文字で、InfInt::toString(16) と同じ表記にする。
namespace pj_io {
constexpr char HEX_DIGITS[] = "0123456789ABCDEF";

[[gnu::always_inline]] inline uint hex_value(char c) {
    return c <= '9' ? uint(uint8_t(c) - '0') : uint((uint8_t(c) | 0x20) - 'a' + 10);
}

// 16 進の符号つき整数を __int128 に読む。32 桁まで (符号は数えない)。
bool parse_hex_i128(string_view s, lll &x) {
    bool neg = !s.empty() && s[0] == '-';
    if (neg || (!s.empty() && s[0] == '+')) { s.remove_prefix(1); }
    if (s.empty() || s.size() > 32) { return false; }
    ulll v = 0;
    for (char c : s) {
        uint d = hex_value(c);
        if (d >= 16) { return false; }
        v = (v << 4) | d;}
    constexpr ulll LIM = ulll(1) << 127;
    if (neg ? v > LIM : v > LIM - 1) { return false; }
    x = neg ? -lll(v - 1) - 1 : lll(v);
    return true;}

// 16 進の符号なし整数を 64 bit に読む。符号が付いたトークンは false。
bool parse_hex_u64(string_view s, ulng &x) {
    if (s.empty() || s[0] == '-' || s[0] == '+') { return false; }
    if (s.size() > 16) { return false; }
    ulng v = 0;
    for (char c : s) {
        uint d = hex_value(c);
        if (d >= 16) { return false; }
        v = (v << 4) | d;}
    x = v;
    return true;}

void append_hex_u128(string &out, ulll v) {
    if (v == 0) { out.push_back('0'); return; }
    char buf[32];
    int n = 0;
    for (; v; v >>= 4) { buf[n++] = HEX_DIGITS[uint(v & 15)]; }
    while (n) { out.push_back(buf[--n]); }}

void append_hex_u64(string &out, ulng v) { append_hex_u128(out, v); }

void append_hex_i128(string &out, lll x) {
    if (x < 0) { out.push_back('-'); append_hex_u128(out, ulll(-(x + 1)) + 1); return; }
    append_hex_u128(out, ulll(x));}
}  // namespace pj_io

int main() {
    int t; must_scan(scanf("%d", &t), 1);
    string out;
    lll x, y, z; iint a, b;
    while (t--) {
        string u = read_token(), v = read_token();
        if (u.size() <= 32 && v.size() <= 32 && pj_io::parse_hex_i128(u, x) && pj_io::parse_hex_i128(v, y)) {
            if (!__builtin_add_overflow(x, y, &z)) { pj_io::append_hex_i128(out, z); out.push_back('\n'); continue; }
            a = x; b = y;}
        else { a.read(u, 16); b.read(v, 16); }
        a += b; out += a.toString(16); out.push_back('\n');}
    fwrite(out.data(), 1, out.size(), stdout);
    return 0;}
