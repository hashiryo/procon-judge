// 期待出力を作る参照実装。submissions/lib-neo.cpp を pj bundle で 1 ファイルに展開して固定したもの (2026-12-26)。
// NeoLibrary を直しても変わらないので、直したあとの提出はこれと比べられる。
// 小さい入力では brute.cpp と突き合わせてある (pj testdata crosscheck)。
#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#include <bits/allocator.h>
#pragma GCC target("sse3,ssse3,sse4.1,sse4.2,popcnt,cx16,sahf,avx,avx2,bmi,bmi2,fma,f16c,lzcnt,movbe,pclmul,vpclmulqdq")
#endif

// NeoLibrary の poly_product (neo/base/core/poly/poly_product.hpp) を素朴な積の核 Naive で使う。
// 各コインの (裏の確率) + (表の確率) x を全部掛けて、表の個数ごとの確率 (Poisson 二項分布) を作る。
// 表が N/2 + 1 個以上の項を足す。入出力は NeoLibrary の Scanner と Printer。
#include <cstddef>
#include <utility>
#include <vector>
// AVX2 の intrinsics の入口。x86_64 なら <immintrin.h>、ほかは SIMDe の <simde/x86/avx2.h> を読む。
// SIMDe の関数を intrinsics の名前で使うには、組む側が SIMDE_ENABLE_NATIVE_ALIASES を定義する。
// x86 は AVX2 を土台にし、ほかの処理系は SIMDe で同じソースを同じ道に通す。
// SIMD を使うヘッダは、機能マクロ (__AVX2__、__BMI2__ など) ではなく NEO_SIMD を見る。
// 機能マクロは pragma のあとでも立たないことがある (GCC 13 以前の C++) ため。
// fma と clmul もここで読む (mertens と GF2p64 が手で読んでいたものを畳んだ)。
#ifdef __x86_64__
#include <immintrin.h>
#else
#include <simde/x86/avx2.h>
#include <simde/x86/fma.h>
#include <simde/x86/clmul.h>
#endif
#define NEO_SIMD 1

#include <algorithm>
#include <cstdint>
#include <new>
#include <type_traits>
#include <vector>
#include <cassert>
#include <iostream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
// Z/MZ の元。法 M は 1 <= M < 2^30 で、偶奇も素数かどうかも問わない。ZMod<0> は、法を実行時に set_mod で決める型になる。
// 値はそのままの値を 2M 未満で持ち (Barrett の冗長な表現)、掛け算は Barrett で還元する。前計算 X = floor((2^64 - 1) / M) なら、
// 2M 未満どうしの積 (4M^2 < 2^62) の剰余は 2M 未満に収まり、M = 1 でも X が u64 に入る。
// 片方が決まった積は fixed() で前計算してから掛ける。法が奇数の定数なら Plantard の前計算を、そのままの値に掛ける形で持つ
// (w を Plantard の表現 -w R^2 mod M に直してから rho = M^{-1} mod 2^64 を掛けておくと、還元の結果がそのままの値になる)。
// 偶数の定数なら Shoup の方法で、w' = floor(w 2^32 / M) を持つ。ZMod<0> は fixed() を作るときに法の偶奇を見て、奇数なら Plantard、
// 偶数なら Shoup にし、掛け算のたびに作ったときの印で分岐する (Shoup は掛け算 3 回で、Plantard の 2 回より throughput が落ちる CPU がある)。
// 方式は procon-judge の self/modulo-* の問題で選んだ。記録は algo-notes の notes/modular_arithmetic/modint_problems.md。
namespace zmod_internal {
using u32= unsigned;
using u64= unsigned long long;
using i64= long long;
using u128= unsigned __int128;
using i128= __int128;
// inv64、redc、odd、inv_gcd32 は neo/base/core/nt/inv_gcd.hpp の 32 bit の道の写し (W = 32 に決めた形)。直すときは両方を直す。
// 数論のヘッダを読まないのは、数論のヘッダを直すたびに ZMod を使う提出が全部測り直しになるのを避けるため。
// n は奇数。n^{-1} mod 2^64。
constexpr u64 inv64(u64 n) {
 u64 x= (3 * n) ^ 2, y= 1 - n * x;
 x*= 1 + y, y*= y;
 x*= 1 + y, y*= y;
 x*= 1 + y, y*= y;
 return x * (1 + y);
}
constexpr int GAP= 8;
// v 2^{-c} mod M を [0, M] で返す。0 <= c <= 64、v <= M、M は奇数、Minv = M^{-1} mod 2^64。
constexpr u64 redc(u64 v, int c, u64 M, u64 Minv) {
 u128 t= (u128)v << (64 - c);
 u64 hi= u64(t >> 64), mh= u64((u128)(u64(t) * Minv) * M >> 64);
 return hi >= mh ? hi - mh : hi - mh + M;
}
struct Res {
 u64 g, x, M;  // A x ≡ g (mod B)、0 <= x < M = B / g
};
// B は奇数、Binv = B^{-1} mod 2^64。A, B < 2^32 で、k < 64 なので還元は 1 回で済む。
[[gnu::always_inline]] constexpr Res odd(u64 A, u64 B, u64 Binv) {
 if(A > B && __builtin_clzll(B) - __builtin_clzll(A) > GAP) A-= u32(A) / u32(B) * B;
 if(A == 0) return {B, 0, 1};
 int k= __builtin_ctzll(A);
 u64 a= B, b= A >> k, ca= 0, cb= 1, neg= 0;
 if(__builtin_clzll(b) - __builtin_clzll(a) > GAP) {
  u64 q= u32(a) / u32(b), r= a - q * b;
  if(r == 0) a= b, ca= q - 1;
  else {
   int c= __builtin_ctzll(r);
   a= r >> c, ca= q, cb<<= c, k+= c;
  }
 }
 while(a != b) {
  u64 d= a - b, e= b - a;
  int c= __builtin_ctzll(d);
  u64 mn= a < b ? a : b, t= a > b ? d : e, cm= a > b ? cb : ca;
  neg+= a < b;
  ca+= cb, cb= cm << c, k+= c;
  a= t >> c, b= mn;
 }
 const u64 M= ca + cb, Minv= Binv * b;
 u64 x= redc(cb, k, M, Minv);
 x= x >= M ? x - M : x;
 return {b, (neg & 1) && x ? M - x : x, M};
}
// g = gcd(a, b) と、a x ≡ g (mod b)、0 <= x < b / g の x を返す。a, b < 2^32、b >= 1。
constexpr std::pair<u64, u64> inv_gcd32(u64 a, u64 b) {
 const int z= __builtin_ctzll(a | b);
 const u64 a1= a >> z, b1= b >> z;
 const bool sw= !(b1 & 1);
 const u64 B= sw ? a1 : b1, Binv= inv64(B);
 const Res r= odd(sw ? b1 : a1, B, Binv);
 if(!sw) return {r.g << z, r.x};
 const u64 t= (b1 * r.x - r.g) * Binv, m= b1 * (r.M * Binv);
 const u64 x= m - t;
 return {r.g << z, x >= m ? x - m : x};
}
// ZMod<0> の法。u32 の static 変数で持つと、u32 の配列への書き込みのたびに GCC が法を読み直すので、u64 で持つ。
struct Dyn {
 static inline u64 m= 1, x= ~0ull, k= 2;  // k = 2m - (2^64 mod m)
 static inline u64 rho= 1, r4= 0;  // m が奇数のとき m^{-1} mod 2^64 と 2^128 mod m (Plantard の前計算)
};
}
template <unsigned MOD> class ZMod {
 using u32= zmod_internal::u32;
 using u64= zmod_internal::u64;
 using i64= zmod_internal::i64;
 using u128= zmod_internal::u128;
 using i128= zmod_internal::i128;
 using Dyn= zmod_internal::Dyn;
 static_assert(MOD < (1u << 30), "法は 1 以上 2^30 未満 (0 なら実行時の法)");
 static constexpr bool DYN= MOD == 0;
 static constexpr bool PLANTARD= !DYN && (MOD & 1);
 static constexpr u64 RHO= zmod_internal::inv64(MOD | 1);  // 法が奇数の定数のときだけ使う
 u32 v;  // 2M 未満
 static constexpr u64 X() {
  if constexpr(DYN) return Dyn::x;
  else return u64(-1) / MOD;
 }
 static constexpr u32 M2() { return mod() << 1; }
 // 2^62 未満の n の剰余を 2M 未満で返す。
 static constexpr u32 rem62(u64 n) { return u32(n - u64((u128(n) * X()) >> 64) * mod()); }
 // u64 全体の n では q の誤差が 2 まであって n - q M は 3M 未満なので、2M 以上なら 2M を引く。
 static constexpr u32 rem64(u64 n) {
  u32 r= rem62(n);
  return r >= M2() ? r - M2() : r;
 }
 template <class T> static constexpr u32 conv(T n) {
  if constexpr(sizeof(T) > 8) {  // 128 bit は遅い割り算のままにする
   if constexpr(std::is_signed_v<T>) {
    i128 r= i128(n) % mod();
    return u32(r < 0 ? r + mod() : r);
   } else return u32(u128(n) % mod());
  } else if constexpr(!DYN) {  // コンパイラが定数の割り算を掛け算とシフトに直す
   if constexpr(std::is_signed_v<T>) {
    i64 r= i64(n) % i64(MOD);
    return u32(r < 0 ? r + MOD : r);
   } else return u32(u64(n) % MOD);
  } else if constexpr(sizeof(T) <= 4) {
   if constexpr(std::is_signed_v<T>) {
    u32 r= rem62(n < 0 ? u64(-i64(n)) : u64(n));
    return n < 0 && r ? M2() - r : r;
   } else return rem62(u64(n));
  } else if constexpr(std::is_signed_v<T>) {  // u64(n) = n + 2^64 (n < 0) の 2^64 の分を k で戻す
   u32 r= rem64(u64(n)) + (u32(i64(n) >> 63) & u32(Dyn::k));
   return r >= M2() ? r - M2() : r;
  } else return rem64(u64(n));
 }
 // Plantard の還元。2^64 / phi 未満の w に -w R^-2 mod M を M 未満で返す (R = 2^32、法は奇数)。
 static constexpr u32 plantard(u64 w, u64 rho, u64 m) { return u32((u128((w * rho) | u32(-1)) * m) >> 64); }
public:
 static constexpr u32 mod() {
  if constexpr(DYN) return u32(Dyn::m);
  else return MOD;
 }
 // ZMod<0> の法を決める。1 <= m < 2^30。それまでに作った値と fixed() の前計算は使えなくなる。
 static void set_mod(u32 m) {
  static_assert(DYN, "set_mod は ZMod<0> だけ");
  assert(1 <= m && m < (1u << 30));
  Dyn::m= m, Dyn::x= u64(-1) / m, Dyn::k= 2ull * m - (u64(-1) % m + 1) % m;
  Dyn::rho= m & 1 ? zmod_internal::inv64(m) : 0, Dyn::r4= m & 1 ? u64(-u128(m) % m) : 0;
 }
 using no_init= void;  // 作業の配列を取るときは、既定の 0 を入れなくてよい (alloc.hpp の AllocNoInit)
 constexpr ZMod(): v(0) {}
 template <class T, std::enable_if_t<std::is_integral_v<T>, int> = 0> constexpr ZMod(T n): v(conv(n)) {}
 // 2M 未満の x をそのまま値にする (還元しない)。
 static constexpr ZMod raw(u32 x) {
  ZMod r;
  r.v= x;
  return r;
 }
 constexpr u32 val() const { return v >= mod() ? v - mod() : v; }
 constexpr ZMod& operator+=(ZMod r) { return v+= r.v, v= v >= M2() ? v - M2() : v, *this; }
 constexpr ZMod& operator-=(ZMod r) { return v-= r.v, v= int(v) < 0 ? v + M2() : v, *this; }
 constexpr ZMod& operator*=(ZMod r) { return v= rem62(u64(v) * r.v), *this; }
 constexpr ZMod& operator/=(ZMod r) { return *this*= r.inv(); }
 constexpr ZMod operator-() const { return ZMod() - *this; }
 friend constexpr ZMod operator+(ZMod l, ZMod r) { return l+= r; }
 friend constexpr ZMod operator-(ZMod l, ZMod r) { return l-= r; }
 friend constexpr ZMod operator*(ZMod l, ZMod r) { return l*= r; }
 friend constexpr ZMod operator/(ZMod l, ZMod r) { return l/= r; }
 friend constexpr bool operator==(ZMod l, ZMod r) { return l.val() == r.val(); }
 friend constexpr bool operator!=(ZMod l, ZMod r) { return l.val() != r.val(); }
 constexpr ZMod pow(u64 e) const {
  ZMod r= raw(1), b= *this;
  for(; e; e>>= 1, b*= b)
   if(e & 1) r*= b;
  return r;
 }
 // 割り算を使わない拡張 gcd (neo/base/core/nt/inv_gcd.hpp の写し)。gcd(val(), M) = 1 でなければ assert で止める。
 constexpr ZMod inv() const {
  const auto [g, x]= zmod_internal::inv_gcd32(val(), mod());
  assert(g == 1);
  return raw(u32(x));
 }
 // 片方が決まった積の前計算。p.fixed() を一度作り、x * P や x *= P で何度も掛ける。Shoup の前計算には割り算が要るので、
 // ループの外で作る。ZMod<0> では、作ったあとに set_mod で法を変えると使えなくなる。
 struct Fixed {
  u32 w;  // M 未満
  u64 b;  // Plantard なら (-w R^2 mod M) rho、Shoup なら floor(w 2^32 / M)
  bool pl;  // Plantard で前計算したか (ZMod<0> でだけ見る)
 };
 constexpr Fixed fixed() const {
  const u32 w= val();
  if constexpr(PLANTARD) {
   constexpr u32 R4= u32(-u128(MOD) % MOD);  // R^4 mod M。plantard(w R^4) = -w R^2 mod M
   u64 b= u64(plantard(u64(w) * R4, RHO, MOD)) * RHO;
   // 法が定数だと、GCC は b を w と定数の積と見て a b を (a w) rho に組み替え、掛け算を 3 回に戻すので、b を隠す。
   if(!std::is_constant_evaluated()) asm("" : "+r"(b));
   return {w, b, true};
  } else if constexpr(DYN) {
   if(Dyn::m & 1) {
    u64 b= u64(plantard(u64(w) * Dyn::r4, Dyn::rho, Dyn::m)) * Dyn::rho;
    if(!std::is_constant_evaluated()) asm("" : "+r"(b));
    return {w, b, true};
   }
  }
  return {w, (u64(w) << 32) / mod(), false};
 }
 friend constexpr ZMod operator*(ZMod a, Fixed f) {
  if constexpr(PLANTARD) return raw(u32((u128((u64(a.v) * f.b) | u32(-1)) * MOD) >> 64));
  else if constexpr(DYN) {
   if(f.pl) return raw(u32((u128((u64(a.v) * f.b) | u32(-1)) * Dyn::m) >> 64));
  }
  return raw(a.v * f.w - u32((u64(a.v) * f.b) >> 32) * mod());
 }
 friend constexpr ZMod operator*(Fixed f, ZMod a) { return a * f; }
 friend constexpr ZMod& operator*=(ZMod& a, Fixed f) { return a= a * f; }
 // 10 進のトークンを読み、符号と桁を桁ごとに法で畳む。10 万桁の数もそのまま読める。
 // ZMod<0> は読んだときの法を使う。文字の形は stream の入出力と同じ 10 進で、Scanner と Printer もこれを呼ぶ。
 static ZMod read(std::string_view s) {
  std::size_t i= 0;
  bool neg= false;
  for(; i < s.size() && (s[i] == '-' || s[i] == '+'); ++i) neg^= s[i] == '-';
  const u32 m= mod();
  u32 r= 0;
  for(; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i) r= u32((u64(r) * 10 + u32(s[i] - '0')) % m);
  return raw(neg && r ? m - r : r);
 }
 // val() を 10 進で out の後ろに書き足す。
 void write(std::string& out) const {
  char buf[16];
  u32 x= val();
  int n= 0;
  while(x >= 10) buf[n++]= char('0' + x % 10), x/= 10;
  buf[n++]= char('0' + x);
  while(n) out.push_back(buf[--n]);
 }
 // stream の << と >> は、中の整数の stream の入出力をそのまま使う。
 // 基数の指定 (std::hex など) と、読めないときの失敗の印が、整数と同じになるようにするため。
 // read と write は Scanner と Printer のための口で、10 進だけを扱う。
 friend std::ostream& operator<<(std::ostream& os, ZMod r) { return os << r.val(); }
 friend std::istream& operator>>(std::istream& is, ZMod& r) {
  i64 n;
  is >> n, r= ZMod(n);
  return is;
 }
};
// 型が ZMod かどうかと、その法。法は ZMod でなければ -1 で、ZMod<0> は 0 (法は実行時に決まる)。
// 各ヘッダが持っていた同じ判定 (linalg_internal::is_zmod、mod_param、const_zmod など) は、この名前の別名にする。
template <class T> struct is_zmod: std::false_type {};
template <unsigned M> struct is_zmod<ZMod<M>>: std::true_type {};
template <class T> constexpr bool is_zmod_v= is_zmod<T>::value;
template <class T> struct zmod_mod: std::integral_constant<int, -1> {};
template <unsigned M> struct zmod_mod<ZMod<M>>: std::integral_constant<int, int(M)> {};
template <class T> constexpr int zmod_mod_v= zmod_mod<T>::value;

// 素朴な畳み込み c_k = Σ_{i+j=k} a_i b_j (O(nm))。T は掛け算と足し算を持つ型で、ZMod (法は定数でも実行時でもよい) なら
// AVX2 の核で求める。
// 核は出力 32 個ずつの塊ごとに、a_i を配って b の 32 個との積を u64 の 8 本にためる。b を 8 個ずつ読み、偶数番目と奇数番目を
// _mm256_mul_epu32 で別のレジスタに足す。値は M 未満なので積は M^2 < 2^60 で、8 回ごとに 2^32 の位を 2^32 mod M に掛けて
// 畳めば (2^62 未満になる) u64 に収まる。b の前後には 32 個の 0 を置き、塊の端で添字を調べない。
// 短い側が 16 以下なら、conv と conv_range は出力ごとに u64 に足すスカラーの道にする (16 M^2 < 2^64)。
// convolve_naive の ZMod の道は写しの vector を作らず、入力を 1 回ずつ M 未満に直して答えの列に直に書き、16 以下では
// 出力 32 個ずつの塊で u64 にためる (conv_naive_zmod)。
// 多項式の族のほかのヘッダ (linear_recurrence、poly_roots など) も、この核 (convolve_internal::conv) を使う。
// 末尾の構造体 Naive は、同じ核を neo/base/core/convolve/convolve.hpp の口に渡す形にしたもので、積の一部の範囲だけを求められる。
namespace convolve_internal {
using u32= unsigned;
using u64= unsigned long long;
// 型が ZMod かの判定は neo/base/core/algebra/ZMod.hpp。使う場所の名前は変えない。
using ::is_zmod;
using ::is_zmod_v;
template <class Z> [[gnu::always_inline]] inline u32 r32() { return Z(u64(1) << 32).val(); }
[[gnu::always_inline]] inline __m256i fold(__m256i x, __m256i R) { return _mm256_add_epi64(_mm256_mul_epu32(_mm256_srli_epi64(x, 32), R), _mm256_and_si256(x, _mm256_set1_epi64x(0xffffffffll))); }
constexpr int PAD= 32;
// out[t] = Σ_i a[i] b[k0 + t - i] mod M (0 ≤ t < 32)。bp は b の前後に PAD 個の 0 を置いたもの。
template <class Z> void conv32(const u32* a, int n, const u32* bp, int m, int k0, u32* out, __m256i R) {
 const int ilo= std::max(0, k0 - m + 1), ihi= std::min(n - 1, k0 + 31);
 __m256i e0= _mm256_setzero_si256(), e1= e0, e2= e0, e3= e0, o0= e0, o1= e0, o2= e0, o3= e0;
 for(int i= ilo; i <= ihi;) {
  const int iend= std::min(ihi + 1, i + 8);
  for(; i < iend; ++i) {
   const __m256i x= _mm256_set1_epi32(a[i]);
   const u32* q= bp + PAD + k0 - i;
   const __m256i b0= _mm256_loadu_si256((const __m256i*)q), b1= _mm256_loadu_si256((const __m256i*)(q + 8));
   const __m256i b2= _mm256_loadu_si256((const __m256i*)(q + 16)), b3= _mm256_loadu_si256((const __m256i*)(q + 24));
   e0= _mm256_add_epi64(e0, _mm256_mul_epu32(x, b0)), o0= _mm256_add_epi64(o0, _mm256_mul_epu32(x, _mm256_srli_epi64(b0, 32)));
   e1= _mm256_add_epi64(e1, _mm256_mul_epu32(x, b1)), o1= _mm256_add_epi64(o1, _mm256_mul_epu32(x, _mm256_srli_epi64(b1, 32)));
   e2= _mm256_add_epi64(e2, _mm256_mul_epu32(x, b2)), o2= _mm256_add_epi64(o2, _mm256_mul_epu32(x, _mm256_srli_epi64(b2, 32)));
   e3= _mm256_add_epi64(e3, _mm256_mul_epu32(x, b3)), o3= _mm256_add_epi64(o3, _mm256_mul_epu32(x, _mm256_srli_epi64(b3, 32)));
  }
  e0= fold(e0, R), e1= fold(e1, R), e2= fold(e2, R), e3= fold(e3, R), o0= fold(o0, R), o1= fold(o1, R), o2= fold(o2, R), o3= fold(o3, R);
 }
 alignas(32) u64 ev[16], od[16];
 _mm256_store_si256((__m256i*)ev, e0), _mm256_store_si256((__m256i*)(ev + 4), e1), _mm256_store_si256((__m256i*)(ev + 8), e2), _mm256_store_si256((__m256i*)(ev + 12), e3);
 _mm256_store_si256((__m256i*)od, o0), _mm256_store_si256((__m256i*)(od + 4), o1), _mm256_store_si256((__m256i*)(od + 8), o2), _mm256_store_si256((__m256i*)(od + 12), o3);
 for(int j= 0; j < 16; ++j) out[2 * j]= Z(ev[j]).val(), out[2 * j + 1]= Z(od[j]).val();
}
// out[0..len) = (a b) の 0 次から len - 1 次 (a、b、out は M 未満の値、len ≤ n + m - 1)。out は a、b と重ならないこと。
template <class Z> void conv(const u32* a, int n, const u32* b, int m, u32* out, int len) {
 if(len <= 0) return;
 if(!n || !m) return std::fill(out, out + len, 0u), void();
 if(std::min(n, m) <= 16) {
  if(n > m) std::swap(a, b), std::swap(n, m);
  for(int k= 0; k < len; ++k) {
   u64 s= 0;
   const int lo= std::max(0, k - m + 1), hi= std::min(n - 1, k);
   for(int i= lo; i <= hi; ++i) s+= u64(a[i]) * b[k - i];
   out[k]= Z(s).val();
  }
  return;
 }
 static thread_local std::vector<u32> bp;
 bp.assign(m + 2 * PAD, 0);
 std::copy(b, b + m, bp.begin() + PAD);
 const __m256i R= _mm256_set1_epi64x(r32<Z>());
 int k0= 0;
 for(; k0 + 32 <= len; k0+= 32) conv32<Z>(a, n, bp.data(), m, k0, out + k0, R);
 if(k0 < len) {
  u32 t[32];
  conv32<Z>(a, n, bp.data(), m, k0, t, R);
  std::copy(t, t + (len - k0), out + k0);
 }
}
// ZMod の列をそのままの値 (2M 未満) の u32 の列として読み書きする。ZMod は u32 を 1 つだけ持つ標準レイアウトの型なので、
// 先頭の要素とポインタを相互に変換できる (neo/base/core/set_fps/ranked_xor.hpp と同じ)。核は M 未満の値を書くので、そのまま
// ZMod の値になる。
template <class Z> inline const u32* raw(const std::vector<Z>& v) {
 static_assert(std::is_standard_layout_v<Z> && sizeof(Z) == 4);
 return reinterpret_cast<const u32*>(v.data());
}
template <class Z> inline u32* raw(std::vector<Z>& v) {
 static_assert(std::is_standard_layout_v<Z> && sizeof(Z) == 4);
 return reinterpret_cast<u32*>(v.data());
}
template <class Z> std::vector<u32> to_u32(const std::vector<Z>& a) {
 std::vector<u32> r(a.size());
 for(std::size_t i= 0; i < a.size(); ++i) r[i]= a[i].val();
 return r;
}
template <class Z> std::vector<Z> from_u32(const std::vector<u32>& a) {
 std::vector<Z> r(a.size());
 for(std::size_t i= 0; i < a.size(); ++i) r[i]= Z::raw(a[i]);
 return r;
}
// convolve_naive の ZMod の道。a、b の積 (0 次から n + m - 1 次) を out に M 未満の値で書く。入力は 1 回ずつ M 未満に直して
// 作業の配列に置き、答えは受け取った列に直に書く (答えの列のほかに写しを作らない)。n >= 1、m >= 1、out は a、b と重ならないこと。
template <class Z> void conv_naive_zmod(const Z* a, int n, const Z* b, int m, u32* out) {
 if(n > m) std::swap(a, b), std::swap(n, m);
 static thread_local std::vector<u32> ap, bp;
 ap.resize(n);
 for(int i= 0; i < n; ++i) ap[i]= a[i].val();
 bp.resize(m + 2 * PAD);
 for(int j= 0; j < m; ++j) bp[PAD + j]= b[j].val();
 std::fill(bp.begin(), bp.begin() + PAD, 0), std::fill(bp.end() - PAD, bp.end(), 0);
 const int len= n + m - 1;
 if(n <= 16) {
  // 出力 32 個ずつの塊で、a_i を配って b の 32 個との積を u64 にためる。1 つの出力の項は n 個以下なので 16 M^2 < 2^64。
  alignas(32) u64 acc[32];
  auto block= [&](int k0, int tn) {
   for(int t= 0; t < 32; ++t) acc[t]= 0;
   for(int i= std::max(0, k0 - m + 1), e= std::min(n - 1, k0 + 31); i <= e; ++i) {
    const u64 x= ap[i];
    const u32* q= bp.data() + PAD + k0 - i;
    for(int t= 0; t < 32; ++t) acc[t]+= x * q[t];
   }
   for(int j= 0; j < tn; ++j) out[k0 + j]= Z(acc[j]).val();
  };
  int k0= 0;
  for(; k0 + 32 <= len; k0+= 32) block(k0, 32);
  if(k0 < len) block(k0, len - k0);
  return;
 }
 const __m256i R= _mm256_set1_epi64x(r32<Z>());
 int k0= 0;
 for(; k0 + 32 <= len; k0+= 32) conv32<Z>(ap.data(), n, bp.data(), m, k0, out + k0, R);
 if(k0 < len) {
  u32 t[32];
  conv32<Z>(ap.data(), n, bp.data(), m, k0, t, R);
  std::copy(t, t + (len - k0), out + k0);
 }
}
}  // namespace convolve_internal
template <class T> std::vector<T> convolve_naive(const std::vector<T>& a, const std::vector<T>& b) {
 if(a.empty() || b.empty()) return {};
 const int n= int(a.size()), m= int(b.size());
 if constexpr(convolve_internal::is_zmod_v<T>) {
  std::vector<T> c(n + m - 1);
  convolve_internal::conv_naive_zmod<T>(a.data(), n, b.data(), m, convolve_internal::raw(c));
  return c;
 } else {
  std::vector<T> c(n + m - 1, T());
  for(int i= 0; i < n; ++i)
   for(int j= 0; j < m; ++j) c[i + j]+= a[i] * b[j];
  return c;
 }
}
namespace convolve_internal {
// out[k - lo] = Σ_{i+j=k} a[i] b[j] mod M (lo <= k < hi)。a と b は ZMod の列 (値は 2M 未満) で、M 未満に直してから掛ける。
// n >= 1、m >= 1、0 <= lo < hi <= n + m - 1。out は a、b と重ならないこと。
template <class Z> void conv_range(const Z* a, int n, const Z* b, int m, int lo, int hi, Z* out) {
 static_assert(std::is_standard_layout_v<Z> && sizeof(Z) == 4);
 if(std::min(n, m) <= 16) {
  if(n > m) std::swap(a, b), std::swap(n, m);
  for(int k= lo; k < hi; ++k) {
   u64 s= 0;
   for(int i= std::max(0, k - m + 1), e= std::min(n - 1, k); i <= e; ++i) s+= u64(a[i].val()) * b[k - i].val();
   out[k - lo]= Z(s);
  }
  return;
 }
 static thread_local std::vector<u32> ap, bp;
 ap.resize(n), bp.assign(m + 2 * PAD, 0);
 for(int i= 0; i < n; ++i) ap[i]= a[i].val();
 for(int j= 0; j < m; ++j) bp[PAD + j]= b[j].val();
 const __m256i R= _mm256_set1_epi64x(r32<Z>());
 u32* o= reinterpret_cast<u32*>(out);  // 核は M 未満の値を書くので、そのまま ZMod の値になる (raw と同じ)
 int k0= lo;
 for(; k0 + 32 <= hi; k0+= 32) conv32<Z>(ap.data(), n, bp.data(), m, k0, o + (k0 - lo), R);
 if(k0 < hi) {
  u32 t[32];
  conv32<Z>(ap.data(), n, bp.data(), m, k0, t, R);
  std::copy(t, t + (hi - k0), o + (k0 - lo));
 }
}
}  // namespace convolve_internal
// 素朴な積の核。neo/base/core/convolve/convolve.hpp の Conv に渡して、convolve<Naive>(a, b) や convolve_range<Naive>(a, b, lo, hi) の
// ように使う。K が ZMod なら AVX2 の核で、ほかの型 (足し算と掛け算を持ち、K() が 0 の型) は二重ループで求める。
// 既定の核にはしない (default_kernel を宣言しない)。核を include し忘れたときに、黙って O(nm) で動かないようにするため。
struct Naive {
 // out[k - lo] = Σ_{i+j=k} a[i] b[j] (lo <= k < hi)。n >= 1、m >= 1、0 <= lo < hi <= n + m - 1。out は a、b と重ならないこと。
 template <class K> static void convolve_range(const K* a, int n, const K* b, int m, int lo, int hi, K* out) {
  if constexpr(convolve_internal::is_zmod_v<K>) convolve_internal::conv_range(a, n, b, m, lo, hi, out);
  else
   for(int k= lo; k < hi; ++k) {
    K s= K();
    for(int i= std::max(0, k - m + 1), e= std::min(n - 1, k); i <= e; ++i) s+= a[i] * b[k - i];
    out[k - lo]= s;
   }
 }
};

// 出力を速く書く道具。64 KiB の領域に溜めて、いっぱいになったら fwrite で流す。
// out << x、out.print(a, b, c) (空白で区切って最後に改行)、out.print_lines(v) (要素を 1 行に 1 つずつ)、out.flush() を使う。
// 破棄のときに flush するが、exit() で終えると破棄が走らず、溜めた分が残るので、そのときは先に flush() すること。
// 書ける型は、整数 (64 bit までと __int128)、char、const char*、std::string、std::string_view、浮動小数点数、
// void write(std::string&) const を持つ型 (BigInt、GF2p64 など)、out に << で書く void write(Out&) const を持つ型 (幾何の型)、
// 法を持つ整数の型 (ZMod など。write があっても val() を整数として書く)、これらの std::pair と std::tuple (空白で区切る)、
// data() と size() を持つ並び (std::vector、std::array、std::span。要素を空白で区切る)。
// 浮動小数点数は既定で、その型で往復して同じ値に戻る最短の %g で書く (out.shortest())。out.fixed(k) で小数 k 桁の固定の形に変えられる。
// std::to_chars が浮動小数点数を受ける処理系では to_chars で書き、無いときは固定の形を snprintf("%.*f")、最短の形を %g の探索に落とす。
// printf や std::cout と混ぜると順序が入れ替わるので、混ぜないこと。
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <utility>
#include <charconv>
#include <memory>
#ifndef NEO_PRINTER_TO_CHARS
#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L
#define NEO_PRINTER_TO_CHARS 1
#else
#define NEO_PRINTER_TO_CHARS 0
#endif
#endif
class Printer;
namespace printer_internal {
// 2 桁ずつ表から写して、整数を速く書く。
inline constexpr char digits2[] =
    "00010203040506070809101112131415161718192021222324252627282930313233343536373839"
    "40414243444546474849505152535455565758596061626364656667686970717273747576777879"
    "8081828384858687888990919293949596979899";
// 書き先は 21 byte 以上あけること (64 bit の最小値で 20 文字)。終端の次の位置を返す。
// 桁の数を先に求め、下の桁から 2 桁ずつ書く。
inline char* put_u64(char* p, unsigned long long u) {
 if (u < 10) return *p= char('0' + u), p + 1;
 static constexpr unsigned long long pow10[20]= {1ull, 10ull, 100ull, 1000ull, 10000ull, 100000ull, 1000000ull, 10000000ull, 100000000ull, 1000000000ull, 10000000000ull, 100000000000ull, 1000000000000ull, 10000000000000ull, 100000000000000ull, 1000000000000000ull, 10000000000000000ull, 100000000000000000ull, 1000000000000000000ull, 10000000000000000000ull};
 const int t= ((64 - __builtin_clzll(u)) * 1233) >> 12;  // log10(2) ≈ 1233 / 4096 なので、桁の数は t か t + 1
 char *const e= p + t + (u >= pow10[t]), *q= e;
 for (; u >= 100; u/= 100) q-= 2, std::memcpy(q, digits2 + 2 * (u % 100), 2);
 if (u >= 10) std::memcpy(q - 2, digits2 + 2 * u, 2);
 else q[-1]= char('0' + u);
 return e;
}
inline char* put_int(char* p, long long x) {
 if (x < 0) {
  *p++= '-';
  return put_u64(p, 0ull - (unsigned long long)x);
 }
 return put_u64(p, (unsigned long long)x);
}
#ifdef __SIZEOF_INT128__
// x (10^8 未満) を、先頭の 0 も書く 8 桁にして p に書く。
inline void put8(char* p, unsigned x) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
 unsigned long long v= x / 10000 | (unsigned long long)(x % 10000) << 32;  // 4 桁ずつ (上の桁を下の byte に)
 const unsigned long long h= (v * 10486 >> 20) & 0x0000007f0000007full;   // 各 32 bit を 100 で割る
 v= h | (v - h * 100) << 16;
 const unsigned long long t= (v * 103 >> 10) & 0x000f000f000f000full;  // 各 16 bit を 10 で割る
 v= (t | (v - t * 10) << 8) | 0x3030303030303030ull;
 std::memcpy(p, &v, 8);
#else
 for (int i= 6; i >= 0; i-= 2, x/= 100) std::memcpy(p + i, digits2 + 2 * (x % 100), 2);
#endif
}
// 書き先は 39 byte 以上あけること (128 bit の最大値で 39 文字)。10^19 で割った商を先に書き、余りを 19 桁で続ける。
// 128 bit の割り算の呼び出し (__udivti3) を避け、10^19 の逆数を掛けて商を求める (Möller と Granlund の 2 語を 1 語で割る方法)。
inline char* put_u128(char* p, unsigned __int128 u) {
 if (!(u >> 64)) return put_u64(p, (unsigned long long)u);
 constexpr unsigned long long E19= 10000000000000000000ull;  // 2^63 より大きいので、そのまま正規化されている
 constexpr unsigned long long INV= (unsigned long long)(~(unsigned __int128)0 / E19 - ((unsigned __int128)1 << 64));
 unsigned long long h= (unsigned long long)(u >> 64);
 const unsigned long long lo= (unsigned long long)u, qh= h >= E19;
 if (qh) h-= E19;
 const unsigned __int128 m= (unsigned __int128)INV * h + ((unsigned __int128)h << 64 | lo);
 unsigned long long q= (unsigned long long)(m >> 64) + 1, r= lo - q * E19;
 if (r > (unsigned long long)m) --q, r+= E19;
 if (r >= E19) ++q, r-= E19;
 p= put_u128(p, (unsigned __int128)qh << 64 | q);
 const unsigned long long top= r / 10000000000000000ull, rest= r % 10000000000000000ull;  // 3 桁と 16 桁
 p[0]= char('0' + top / 100), std::memcpy(p + 1, digits2 + 2 * (top % 100), 2);
 put8(p + 3, unsigned(rest / 100000000)), put8(p + 11, unsigned(rest % 100000000));
 return p + 19;
}
#endif
// その型で往復して同じ値に戻る最短の形 (%g の最短) で書く。書いた長さを返す。
// std::to_chars が浮動小数点数を受ける処理系では to_chars の shortest を使う。
inline int format_shortest(char* buf, float x) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + 32, x); ec == std::errc()) return int(p - buf);
#endif
 for (int p= 1; p <= 9; ++p) {
  const int n= std::snprintf(buf, 32, "%.*g", p, double(x));
  if (std::strtof(buf, nullptr) == x) return n;
 }
 return std::snprintf(buf, 32, "%.9g", double(x));
}
inline int format_shortest(char* buf, double x) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + 32, x); ec == std::errc()) return int(p - buf);
#endif
 for (int p= 1; p <= 17; ++p) {
  const int n= std::snprintf(buf, 32, "%.*g", p, x);
  if (std::strtod(buf, nullptr) == x) return n;
 }
 return std::snprintf(buf, 32, "%.17g", x);
}
inline int format_shortest(char* buf, long double x) {
 // to_chars の long double は処理系によって無いので、いつも %Lg を探す。
 for (int p= 1; p <= 21; ++p) {
  const int n= std::snprintf(buf, 32, "%.*Lg", p, x);
  if (std::strtold(buf, nullptr) == x) return n;
 }
 return std::snprintf(buf, 32, "%.21Lg", x);
}
// 小数 k 桁の固定の形で書く。書いた長さを返し、収まらなければ snprintf の要る長さ (cap 以上) を返す。
inline int format_fixed(char* buf, std::size_t cap, float x, int k) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + cap, x, std::chars_format::fixed, k); ec == std::errc()) return int(p - buf);
#endif
 return std::snprintf(buf, cap, "%.*f", k, double(x));
}
inline int format_fixed(char* buf, std::size_t cap, double x, int k) {
#if NEO_PRINTER_TO_CHARS
 if (const auto [p, ec]= std::to_chars(buf, buf + cap, x, std::chars_format::fixed, k); ec == std::errc()) return int(p - buf);
#endif
 return std::snprintf(buf, cap, "%.*f", k, x);
}
inline int format_fixed(char* buf, std::size_t cap, long double x, int k) {
 // to_chars の long double は処理系によって無いので、いつも %Lf に落とす。
 return std::snprintf(buf, cap, "%.*Lf", k, x);
}
// void write(std::string&) const を持つ型 (1 トークンの形を書く型)。
template <class T> constexpr bool has_token_write_v= requires(const T& x, std::string& s) { x.write(s); };
// out に << で書く void write(Out&) const を持つ型 (幾何の型)。Out は Printer か ostream。
template <class T, class Out> constexpr bool has_out_write_v= requires(const T& x, Out& out) { x.write(out); };
// 法を持つ整数の型 (ZMod など)。static mod() と、整数を返す val() を持つ。
template <class T> constexpr bool is_modular_v= requires(const T& x) { T::mod(); requires std::is_integral_v<decltype(x.val())>; };
// data() と size() を持つ並び (std::vector、std::array、std::span など)。文字列と、自分の write を持つ型は除く。
template <class T> constexpr bool is_sequence_v= !std::is_same_v<T, std::string> && !std::is_same_v<T, std::string_view> && !has_token_write_v<T> && !has_out_write_v<T, Printer> && requires(const T& x) { *x.data(); x.size(); };
template <class T> constexpr bool always_false_v= false;
#ifdef __SIZEOF_INT128__
template <class T> constexpr bool is_signed_int_v= std::is_signed_v<T> || std::is_same_v<T, __int128>;
template <class T> constexpr bool is_int128_v= std::is_same_v<T, __int128> || std::is_same_v<T, unsigned __int128>;
#else
template <class T> constexpr bool is_signed_int_v= std::is_signed_v<T>;
template <class T> constexpr bool is_int128_v= false;
#endif
}
// 出力を書く道具。1 つの翻訳単位に 1 つ作り、out << x と out.print(...) で書く。
class Printer {
 public:
  Printer(): buf_(new char[CAP]) {}
  ~Printer() { flush(); }
  Printer(const Printer&)= delete;
  Printer& operator=(const Printer&)= delete;
  template <class T> Printer& operator<<(const T& x) {
   put(x);
   return *this;
  }
  // 文字列の定数と const char* は呼ぶ側に展開させる。定数は長さがコンパイル時に決まり、strlen の呼び出しが消える。
  [[gnu::always_inline]] Printer& operator<<(const char* s) {
   append(s, std::strlen(s));
   return *this;
  }
  // 空白で区切って並べ、最後に改行する。
  template <class T, class... Rest> void print(const T& a, const Rest&... rest) {
   put(a);
   ((put(' '), put(rest)), ...);
   put('\n');
  }
  // 並びの要素を、1 行に 1 つずつ書く。
  template <class T> void print_lines(const T& v) { put_each(v.data(), v.size(), '\n'); }
  // 溜めた分を fwrite して fflush する。対話の問題では、読む前に呼ぶ。
  void flush() {
   drain();
   std::fflush(stdout);
  }
  // 以後の浮動小数点数を、小数 k 桁の固定の形で書く (k が負なら 0 にする)。
  Printer& fixed(int k) {
   fixed_digits_= k > 0 ? k : 0;
   return *this;
  }
  // 以後の浮動小数点数を、読み直すと同じ値に戻る最短の形で書く (既定)。
  Printer& shortest() {
   fixed_digits_= -1;
   return *this;
  }
 protected:  // PrinterSimd が、溜める領域と 1 個ずつの書き方を使う
  static constexpr std::size_t CAP= std::size_t(1) << 16;
  std::unique_ptr<char[]> buf_;
  std::size_t len_= 0;
  std::string tmp_;        // write(std::string&) を持つ型は、ここに書いてから写す
  int fixed_digits_= -1;  // -1 なら最短の形、0 以上なら小数の桁数
  void drain() {
   if (len_) std::fwrite(buf_.get(), 1, len_, stdout), len_= 0;
  }
  // 続けて n 文字 (CAP 以下) を書ける所を返す。
  char* room(std::size_t n) {
   if (len_ + n > CAP) drain();
   return buf_.get() + len_;
  }
  void append(const char* s, std::size_t n) {
   if (n > CAP / 2) return drain(), void(std::fwrite(s, 1, n, stdout));
   std::memcpy(room(n), s, n), len_+= n;
  }
  template <class T> void put(const T& x) {
   using U= std::remove_cvref_t<T>;
   if constexpr (std::is_same_v<U, char>) {
    *room(1)= x, ++len_;
   } else if constexpr (std::is_same_v<U, char*> || std::is_same_v<U, const char*> || (std::is_array_v<U> && std::is_same_v<std::remove_cv_t<std::remove_extent_t<U>>, char>)) {
    append(x, std::strlen(x));
   } else if constexpr (std::is_same_v<U, std::string> || std::is_same_v<U, std::string_view>) {
    append(x.data(), x.size());
   } else if constexpr (std::is_same_v<U, bool>) {
    put(x ? '1' : '0');
   } else if constexpr (printer_internal::is_int128_v<U> || std::is_integral_v<U>) {
    put_integer(x);
   } else if constexpr (std::is_floating_point_v<U>) {
    put_floating(x);
   } else if constexpr (printer_internal::is_modular_v<U>) {
    put_integer(x.val());
   } else if constexpr (printer_internal::has_token_write_v<U>) {
    tmp_.clear(), x.write(tmp_), append(tmp_.data(), tmp_.size());
   } else if constexpr (printer_internal::has_out_write_v<U, Printer>) {
    x.write(*this);
   } else if constexpr (printer_internal::is_sequence_v<U>) {
    put_each(x.data(), x.size(), ' '), len_-= x.size() > 0;  // 最後の空白は、いつも領域に残っている
   } else if constexpr (requires { std::tuple_size<U>::value; }) {
    std::apply([this](const auto&... e) { ((this->put(e), this->put(' ')), ...); }, x), len_-= std::tuple_size<U>::value > 0;
   } else {
    static_assert(printer_internal::always_false_v<U>, "Printer が書けない型");
   }
  }
  // a[0] から a[n - 1] を書き、どれのあとにも sep を書く。
  template <class T> void put_each(const T* a, std::size_t n, char sep) {
   for (std::size_t i= 0; i < n; ++i) put(a[i]), put(sep);
  }
  template <class T> void put_integer(T x) {
   if constexpr (sizeof(T) <= 8) {
    char* const p= room(24);
    if constexpr (printer_internal::is_signed_int_v<T>) len_+= std::size_t(printer_internal::put_int(p, static_cast<long long>(x)) - p);
    else len_+= std::size_t(printer_internal::put_u64(p, static_cast<unsigned long long>(x)) - p);
   }
#ifdef __SIZEOF_INT128__
   else {
    char *const p= room(40), *q= p;
    unsigned __int128 u= (unsigned __int128)x;
    if constexpr (printer_internal::is_signed_int_v<T>)
     if (x < 0) *q++= '-', u= 0 - u;
    len_+= std::size_t(printer_internal::put_u128(q, u) - p);
   }
#endif
  }
  template <class T> void put_floating(T x) {
   char tmp[64];
   if (fixed_digits_ >= 0) {
    const int n= printer_internal::format_fixed(tmp, sizeof tmp, x, fixed_digits_);
    if (n < int(sizeof tmp)) return append(tmp, std::size_t(n));
    // 大きい数に大きい桁数を指定すると 64 byte に収まらない。要る長さを測ってから書く。
    std::string big(std::size_t(n) + 1, '\0');
    printer_internal::format_fixed(big.data(), big.size(), x, fixed_digits_);
    return append(big.data(), std::size_t(n));
   }
   append(tmp, std::size_t(printer_internal::format_shortest(tmp, x)));
  }
};
#undef NEO_PRINTER_TO_CHARS

// 入力を速く読む道具。fd 0 から read(2) で来ている分だけを読み足す。
// 入力を最初に全部読む形ではないので、対話の問題でも、届いた分だけで読める。
// 長いトークンは領域を倍々に広げて受け、その領域を指す std::string_view として型の read に渡す (写さない)。
// 読める型は、符号つきと符号なしの整数 (64 bit までと __int128)、char (空白でない次の 1 文字)、std::string (トークン)、
// 浮動小数点数、static T read(std::string_view) を持つ型 (BigInt、ZMod、GF2p64 など)、
// in から >> で読む static T read(In&) を持つ型 (幾何の型)、法を持つ整数の型 (static mod() と val() を持つ型。ZMod など)、
// これらを並べた std::pair、std::tuple、std::array (前から順に読む) と、大きさを決めた std::vector と std::span。
// 型の側の read を先に見て、無いときだけ整数の決まりに落ちる。
// 法を持つ整数の型は、18 桁までのトークンなら整数で読んでから剰余にし、それより長ければ read があれば read で、無ければ桁ごとに法で畳んで読む (値は同じ)。
// 入力の終わりを過ぎて読もうとしたときと、整数か浮動小数点数のトークンが読めないときは、stderr に 1 行出して exit(1) する。
// 入力の終わりまで読む問題は while (!in.eof()) で回す。in >> n && n のような std::cin と同じ書き方もできる (真偽は常に真)。
// scanf や std::cin と混ぜてはいけない (Scanner は fd 0 から直接読むので、stdio のバッファと食い違う)。同じ fd に 2 つ以上の Scanner を作ってもいけない。
// read(2) の所だけ #ifdef で切り替える (Windows は _read)。Windows では確かめていない。
#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
namespace scanner_internal {
#ifdef __SIZEOF_INT128__
using wide_unsigned= unsigned __int128;
#else
using wide_unsigned= unsigned long long;
#endif
// 空白は空白、\t、\n、\r。
constexpr bool is_white(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
// p から 8 文字がどれも数字なら、その 8 桁の値を w に置いて true を返す。little endian の機械だけで使い、ほかは 1 桁ずつ読む。
inline bool digits8(const char* p, unsigned long long& w) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
 unsigned long long x;
 std::memcpy(&x, p, 8);
 x-= 0x3030303030303030ull;  // 数字なら、どのバイトも 0 から 9 になる
 if ((x | (x + 0x7676767676767676ull)) & 0x8080808080808080ull) return false;
 x= x * 10 + (x >> 8);  // 2 桁ずつ (下位の 8 bit に入る)
 x= ((x & 0x000000FF000000FFull) * (100 + (1000000ull << 32)) + ((x >> 16) & 0x000000FF000000FFull) * (1 + (10000ull << 32))) >> 32;
 w= x;
 return true;
#else
 (void)p, (void)w;
 return false;
#endif
}
[[noreturn]] inline void fail(const char* message) {
 std::fprintf(stderr, "Scanner: %s\n", message);
 std::exit(1);
}
// 読めなかったトークンの先頭を添えて落とす。長いトークンでも stderr を埋めないよう、先頭の 32 文字までにする。
[[noreturn]] inline void fail_token(const char* message, std::string_view token) {
 const std::size_t n= token.size() < 32 ? token.size() : 32;
 std::fprintf(stderr, "Scanner: %s (トークンの先頭: %.*s%s)\n", message, int(n), token.data(), n < token.size() ? "..." : "");
 std::exit(1);
}
template <class T> struct is_vector: std::false_type {};
template <class T> struct is_vector<std::vector<T>>: std::true_type {};
template <class T> constexpr bool is_vector_v= is_vector<T>::value;
// std::pair、std::tuple、std::array。
template <class T> constexpr bool is_tuple_v= requires { std::tuple_size<T>::value; };
template <class T> constexpr bool is_array_v= false;
template <class T, std::size_t N> constexpr bool is_array_v<std::array<T, N>> = true;
// 要素を順に読む並び。
template <class T> constexpr bool is_sequence_v= is_vector_v<T> || is_array_v<T>;
template <class T> constexpr bool is_sequence_v<std::span<T>> = true;
// static T read(std::string_view) を持つ型。
template <class T> constexpr bool has_read_v= requires(std::string_view s) { T::read(s); };
// in から >> で読む static T read(In&) を持つ型 (幾何の型)。In は Scanner か istream。
template <class T, class In> constexpr bool has_in_read_v= requires(In& in) { T::read(in); };
// 法を持つ整数の型 (ZMod など)。static mod() と val() を持ち、T(long long) で剰余になる。
template <class T> constexpr bool is_modular_v= requires(const T& x) { T::mod(); x.val(); T(0ll); };
template <class T> constexpr bool always_false_v= false;
#ifdef __SIZEOF_INT128__
template <class T> constexpr bool is_int128_v= std::is_same_v<T, __int128> || std::is_same_v<T, unsigned __int128>;
#else
template <class T> constexpr bool is_int128_v= false;
#endif
}
// 入力を読む道具。1 つの翻訳単位に 1 つ作り、in >> x と in.read(...) で読む。
class Scanner {
 public:
  // fd は既定で 0 (標準入力)。buffer_size は最初の領域の大きさで、トークンが収まらなければ倍々に広げる。
  explicit Scanner(int fd= 0, std::size_t buffer_size= std::size_t(1) << 16)
      : fd_(fd), buf_(new char[buffer_size ? buffer_size : 1]), cap_(buffer_size ? buffer_size : 1) {}
  Scanner(const Scanner&)= delete;
  Scanner& operator=(const Scanner&)= delete;
  // in.read() の戻り値。int n = in.read(); のように、そのまま T として受ける。
  // 変換は && 付きなので、auto x = in.read(); と受けた x を使うと組めない (読み漏れを防ぐ)。
  struct Reader {
   Scanner& in;
   template <class T> operator T() && { return in.read_one<T>(); }
  };
  Reader read() { return Reader{*this}; }
  // 左から順に読んで tuple で返す。auto [a, b] = in.read<int, long long>(); は a、b の順に読む。
  template <class T, class... Rest> std::tuple<T, Rest...> read() { return std::tuple<T, Rest...>{read_one<T>(), read_one<Rest>()...}; }
  template <class T> std::vector<T> read_vec(int n) {
   std::vector<T> v(n);
   for (auto& e : v) read_into(e);
   return v;
  }
  // 左から順に読む。std::vector を渡すと、大きさを決めた分だけ要素を順に読む。
  template <class T> Scanner& operator>>(T& x) {
   read_into(x);
   return *this;
  }
  // 並びの一部だけを読む。a[1] から読むなら in >> std::span(a).subspan(1)。
  template <class T> Scanner& operator>>(std::span<T> x) {
   read_into(x);
   return *this;
  }
  // std::cin と同じ書き方 (for (int n; in >> n && n;) など) のための真偽。Scanner は読めないときに exit するので、
  // 真偽を見る時点では常に真になる。入力の終わりで止める読み方には eof() を使う。
  explicit operator bool() const noexcept { return true; }
  // 空白を読み飛ばし、入力が残っていなければ true を返す。ファイルの終わりまで読む問題で while (!in.eof()) と使う。
  bool eof() { return !skip_white(); }
 protected:  // ScannerSimd が、読んだ分の領域と 1 個ずつの読み方を使う
  template <class T> void read_into(T& x) {
   if constexpr (scanner_internal::is_sequence_v<T>) {
    for (auto& e : x) read_into(e);
   } else if constexpr (scanner_internal::is_tuple_v<T>) std::apply([this](auto&... e) { (this->read_into(e), ...); }, x);
   else x= read_one<T>();
  }
  template <class T> T read_one() {
   if constexpr (scanner_internal::is_tuple_v<T>) {
    T x;
    read_into(x);
    return x;
   } else if constexpr (scanner_internal::is_modular_v<T>) return read_modular<T>();
   else if constexpr (scanner_internal::has_read_v<T>) return T::read(next_token());
   else if constexpr (scanner_internal::has_in_read_v<T, Scanner>) return T::read(*this);
   else if constexpr (std::is_same_v<T, char>) return read_char();
   else if constexpr (std::is_same_v<T, std::string>) return std::string(next_token());
   else if constexpr (std::is_same_v<T, bool>) return read_integer<unsigned>() != 0;
   else if constexpr (scanner_internal::is_int128_v<T> || std::is_integral_v<T>) return read_integer<T>();
   else if constexpr (std::is_floating_point_v<T>) return read_floating<T>();
   else static_assert(scanner_internal::always_false_v<T>, "Scanner が読めない型");
  }
  int fd_;
  std::unique_ptr<char[]> buf_;
  std::size_t cap_= 0, pos_= 0, len_= 0;
  bool eof_= false;
  // 領域の後ろに、来ている分だけを読み足す。読めたら true、入力の終わりか読みのエラーなら false。
  bool fill() {
   if (eof_) return false;
   if (len_ == cap_) grow();
   std::ptrdiff_t got;
   do {
#ifdef _WIN32
    got= ::_read(fd_, buf_.get() + len_, unsigned(cap_ - len_));
#else
    got= ::read(fd_, buf_.get() + len_, cap_ - len_);
#endif
   } while (got < 0 && errno == EINTR);
   if (got <= 0) {
    eof_= true;
    return false;
   }
   len_+= std::size_t(got);
   return true;
  }
  void grow() {
   const std::size_t ncap= cap_ ? cap_ * 2 : 1;
   std::unique_ptr<char[]> nb(new char[ncap]);
   if (len_) std::memcpy(nb.get(), buf_.get(), len_);
   buf_= std::move(nb);
   cap_= ncap;
  }
  // 空白を飛ばして次のトークンの先頭に pos_ を合わせる。入力の終わりなら false。
  // 読んだ分を使い切ったら、先頭から読み直す。
  bool skip_white() {
   for (;;) {
    while (pos_ < len_ && scanner_internal::is_white(buf_[pos_])) ++pos_;
    if (pos_ < len_) return true;
    pos_= len_= 0;
    if (!fill()) return false;
   }
  }
  // 次のトークン。領域を指す view を返すので、次の読みの前に使い切ること。
  // トークンが読んだ分の終わりにかかったら、読み終えた前の部分を捨ててトークンを先頭に詰めてから読み足す。
  // 詰めないと、領域がいっぱいのときに前の部分ごと倍に広げるので、領域が入力の長さまで育つ。
  // 詰めたあとも領域がいっぱいなら、トークンが領域より長いので、fill が倍に広げる。
  // 返す view はトークンを読み終えてから作るので、指し先は動かない。
  std::string_view next_token() {
   if (!skip_white()) scanner_internal::fail("入力の終わりを過ぎて読もうとした。問題の入力の形を確かめる");
   std::size_t start= pos_;
   for (;;) {
    while (pos_ < len_ && !scanner_internal::is_white(buf_[pos_])) ++pos_;
    if (pos_ < len_) break;
    if (start > 0) {
     std::memmove(buf_.get(), buf_.get() + start, len_ - start);
     pos_-= start, len_-= start, start= 0;
    }
    if (!fill()) break;
   }
   return std::string_view(buf_.get() + start, pos_ - start);
  }
  char read_char() {
   if (!skip_white()) scanner_internal::fail("入力の終わりを過ぎて読もうとした。問題の入力の形を確かめる");
   return buf_[pos_++];
  }
  // 次のトークンが読んだ分の中で終わっていれば、符号と 10 進の桁を、切り出さずに直に読む (8 桁ずつまとめて足す)。
  // トークンが読んだ分の終わりにかかるときと、桁が most を超えるときは、何も進めずに false を返すので、切り出してから読む。
  template <class W> [[gnu::always_inline]] bool read_digits(W& v, bool& minus, std::ptrdiff_t most) {
   if (!skip_white()) scanner_internal::fail("入力の終わりを過ぎて読もうとした。問題の入力の形を確かめる");
   const char *p= buf_.get() + pos_, *const e= buf_.get() + len_;
   minus= *p == '-';
   p+= minus || *p == '+';
   const char* const first= p;
   v= 0;
   for (unsigned long long w; p + 8 <= e && scanner_internal::digits8(p, w); p+= 8) v= v * 100000000 + W(w);
   while (p < e && unsigned(*p - '0') < 10) v= v * 10 + W(*p++ - '0');
   if (p == first || p - first > most) return false;
   while (p < e && !scanner_internal::is_white(*p)) ++p;  // 数字のあとに続く文字は、トークンの残りとして読み捨てる
   if (p == e) return false;
   pos_= std::size_t(p - buf_.get());
   return true;
  }
  // 符号と 10 進の桁を読む。型の幅を超えた分は 2^64 (128 bit の型なら 2^128) で切り捨てる。
  template <class T> T read_integer() {
   using U= std::make_unsigned_t<T>;
   std::conditional_t<(sizeof(T) <= 8), unsigned long long, scanner_internal::wide_unsigned> w;
   bool minus;
   if (read_digits(w, minus, PTRDIFF_MAX)) return T(minus ? U(0) - U(w) : U(w));
   const std::string_view s= next_token();
   std::size_t first= 0;
   bool neg= false;
   if (first < s.size() && (s[first] == '-' || s[first] == '+')) {
    neg= s[first] == '-';
    ++first;
   }
   if (first == s.size() || s[first] < '0' || s[first] > '9') scanner_internal::fail_token("整数のトークンが読めなかった。問題の入力の形を確かめる", s);
   scanner_internal::wide_unsigned v= 0;
   for (std::size_t i= first; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i) v= v * 10 + scanner_internal::wide_unsigned(s[i] - '0');
   return T(neg ? U(0) - U(v) : U(v));
  }
  template <class T> T read_floating() {
   const std::string_view s= next_token();
   char small[64];
   std::string big;
   const char* p;
   if (s.size() < sizeof small) {
    std::memcpy(small, s.data(), s.size());
    small[s.size()]= '\0';
    p= small;
   } else {
    big.assign(s.data(), s.size());
    p= big.c_str();
   }
   char* end;
   T v;
   if constexpr (std::is_same_v<T, float>) v= std::strtof(p, &end);
   else if constexpr (std::is_same_v<T, double>) v= std::strtod(p, &end);
   else v= std::strtold(p, &end);
   if (end == p) scanner_internal::fail_token("浮動小数点数のトークンが読めなかった。問題の入力の形を確かめる", s);
   return v;
  }
  // 法を持つ整数の型。18 桁までは整数で読んでから剰余にし、長いトークンは桁ごとに法で畳む (10 万桁の数もそのまま読める)。
  template <class T> T read_modular() {
   unsigned long long v;
   bool minus;
   if (read_digits(v, minus, 18)) return T(minus ? -(long long)v : (long long)v);
   const std::string_view s= next_token();
   if constexpr (scanner_internal::has_read_v<T>) return T::read(s);
   std::size_t first= 0;
   bool neg= false;
   if (first < s.size() && (s[first] == '-' || s[first] == '+')) {
    neg= s[first] == '-';
    ++first;
   }
   if (first == s.size() || s[first] < '0' || s[first] > '9') scanner_internal::fail_token("整数のトークンが読めなかった。問題の入力の形を確かめる", s);
   const unsigned long long m= (unsigned long long)T::mod();
   unsigned long long r= 0;
   for (std::size_t i= first; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i) r= (r * 10 + (unsigned long long)(s[i] - '0')) % m;
   return neg && r ? T(-(long long)r) : T((long long)r);
  }
};

// 多項式の列の積。f_1, ..., f_N の積を、次数の和を D として O(M(D) log N) で作る。M は畳み込みの手間。
// 列は vector<vector<K>> で値で受けて中で動かす。空の列は 1 を返し、次数 0 の多項式が混ざってもよい。
// 係数を 1 本の配列に並べて持っているときは、部分列の並び vector<span<const K>> を渡せる (多項式ごとの vector を作らずに済む)。
// 多項式は末尾の 0 を取り除いて扱い、0 は空の vector にする (1 本でも 0 があれば積は空)。戻り値も末尾の 0 を取り除く。
// 積の先頭 n 項 (0 次から n - 1 次まで、n は項の数) を作る形も持つ。掛ける前と後で n 次以上を切り、戻り値はいつも n 項。
// 核はテンプレート引数 Conv で受ける。
// 核が変換の口を持つとき (convolve.hpp の has_transform) は、次数の大きい順に並べた列を、次数の和がほぼ半分になる所で分けた木で掛ける。節の積は変換のまま持ち、
// 親の長さの変換を、積の結果から核の doubling で作る (係数に戻して変換し直すより、変換の計算が 2/3 になる)。
// 次数の近い多項式を核の LANES 本ずつ並べて 1 枚の葉にするので、下の段は LANES 組の木を同時に回し、次数の小さい節の学校式の積もベクトルになる。
// 残った LANES 本と、1 本だけで次数の和の 1/64 を超える多項式は、並べない木で掛ける。
// 変換の口を持たない核と、次数の和や n が小さいとき (和が大きすぎるときも) は、次数の小さい 2 本を組にして掛けていく (組の作り方は Huffman と同じ)。
#include <algorithm>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>
#include <algorithm>
#include <cassert>
#include <vector>
// 畳み込みの共通の口。積を求める核 (static 関数 convolve_range を持つ構造体) をテンプレート引数 Conv で受け、全体の積、範囲の積、
// middle product を出す。このヘッダは核を include しない。核は使う側が include する (neo/base/core/convolve/naive.hpp の Naive など)。
//   convolve<Conv>(a, b): 積の全体。
//   convolve_range<Conv>(a, b, lo, hi): 積の lo 次から hi - 1 次の係数。先頭 len 項は (0, len)。
//   middle_product<Conv>(a, b): c[i] = Σ_j a[i + j] b[j] (0 <= i <= |a| - |b|)。
// Conv を省くと、係数の型 K の既定の核になる。既定は、核のヘッダが宣言する default_kernel(const K*) の戻り値の型で決まる。
// include した核のうち K を受け持つものが 1 つならそれになる。無いか 2 つ以上あるとコンパイルエラーになるので、Conv を書いて選ぶ。
// 核が持つ関数は
//   static void convolve_range(const K* a, int n, const K* b, int m, int lo, int hi, K* out);
// で、out[k - lo] = Σ_{i+j=k} a[i] b[j] (lo <= k < hi) を書く。n >= 1、m >= 1、0 <= lo < hi <= n + m - 1 で呼ばれ、out は a、b と
// 重ならない。a と b が同じ配列 (a == b かつ n == m) のこともある。
namespace convolve_internal {
struct Auto {};
template <class Conv, class K> struct pick {
 using type= Conv;
};
template <class K> struct pick<Auto, K> {
 // ここでエラーになるときは、K を受け持つ核を include していないか、既定の核が 1 つに決まらない。
 using type= decltype(default_kernel(static_cast<const K*>(nullptr)));
};
// 核 Conv が、K の積を変換と積と逆変換に分けて回す口 (ntt_common.hpp の Kernel の forward、mul、inverse など) を持つか。
template <class Conv, class K> concept has_transform= requires(K* p) { Conv::forward(p, 64); };
}
// Conv が省かれていれば K の既定の核、書かれていれば Conv。
template <class Conv, class K> using kernel_t= typename convolve_internal::pick<Conv, K>::type;
// out[k - lo] = Σ_{i+j=k} a[i] b[j] (lo <= k < hi)。積の次数を超える k には 0 を書く。0 <= lo で、n や m は 0 でもよい。
// out は a、b と重ならないこと。範囲に届かない項を落としてから核を呼ぶ。
template <class Conv= convolve_internal::Auto, class K> void convolve_range(const K* a, int n, const K* b, int m, int lo, int hi, K* out) {
 if(lo >= hi) return;
 const int top= n > 0 && m > 0 ? n + m - 1 : 0;  // 積の項の数
 if(hi > top) {
  std::fill(out + (std::max(lo, top) - lo), out + (hi - lo), K());
  hi= top;
  if(lo >= hi) return;
 }
 n= std::min(n, hi), m= std::min(m, hi);  // i >= hi の a[i] は k >= hi にしか入らない
 const int sa= std::max(0, lo - (m - 1));  // i < sa の a[i] は k < lo にしか入らない
 a+= sa, n-= sa, lo-= sa, hi-= sa;
 const int sb= std::max(0, lo - (n - 1));
 b+= sb, m-= sb, lo-= sb, hi-= sb;
 n= std::min(n, hi), m= std::min(m, hi);
 kernel_t<Conv, K>::convolve_range(a, n, b, m, lo, hi, out);
}
// 積の lo 次から hi - 1 次の係数 (0 <= lo <= hi)。積の次数を超える部分は 0。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> convolve_range(const std::vector<K>& a, const std::vector<K>& b, int lo, int hi) {
 assert(0 <= lo && lo <= hi);
 std::vector<K> c(hi - lo);
 convolve_range<Conv>(a.data(), int(a.size()), b.data(), int(b.size()), lo, hi, c.data());
 return c;
}
// 積の全体。どちらかが空なら空を返す。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> convolve(const std::vector<K>& a, const std::vector<K>& b) {
 if(a.empty() || b.empty()) return {};
 return convolve_range<Conv>(a, b, 0, int(a.size() + b.size()) - 1);
}
// out[i] = Σ_j a[i + j] b[j] (0 <= i <= n - m)。n >= m >= 1 で、out は a、b と重ならないこと。
// 積の転置で、b を反転した積の m - 1 次から n - 1 次と同じ。
template <class Conv= convolve_internal::Auto, class K> void middle_product(const K* a, int n, const K* b, int m, K* out) {
 std::vector<K> r(b, b + m);
 std::reverse(r.begin(), r.end());
 convolve_range<Conv>(a, n, static_cast<const K*>(r.data()), m, m - 1, n, out);
}
// c[i] = Σ_j a[i + j] b[j] (0 <= i <= |a| - |b|)。b が空か、a が b より短ければ空を返す。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> middle_product(const std::vector<K>& a, const std::vector<K>& b) {
 const int n= int(a.size()), m= int(b.size());
 if(m == 0 || n < m) return {};
 std::vector<K> c(n - m + 1);
 middle_product<Conv>(a.data(), n, b.data(), m, c.data());
 return c;
}

// 積の結果をまた掛けていく計算 (部分積の木など) のために、単独の NTT の核 (ntt_common.hpp の Kernel) に足す関数。核の変換を外から使うので、どちらの核でも同じ口になる。
//   doubling (ntt_double.hpp) は長さ l の積の結果から長さ 2 l の変換を作り、halving はその転置で、長さ 2 l の積の結果から、上半分の係数の変換を作る。
//   mul と range の W: 核の LANES (AVX2 なら 8) 本の多項式を並べて (i 次の係数を LANES 個続けて) 置いた列は、核のどの変換でも LANES 本を同時に変換できる。長さ l は、係数の数の LANES 倍で渡す。
//   積だけは並べ方で変わるので、並べたときは W を LANES に、ふつうの列なら 1 にする。
#include <algorithm>
#include <cassert>
// 単独の NTT の核の共通部。核のヘッダ (ntt_simd.hpp、ntt_scalar.hpp) は、自分の実装を下の Kernel に渡して核の型 (NttSimd、NttScalar) を作り、default_kernel と default_ntt も置く。
// どちらの核も口は同じで、変換は 2 通りある。
//   forward と inverse: 核の計算しやすい所で止めた変換。中身は核の内部の表現で、積の関数 (mul、times、product、product_sum と、ntt_graeffe.hpp の関数) に渡す。
//   長さ 2 l の変換の前半は、同じ列を x^l - 1 で割った余りの長さ l の変換と同じになる。
//   dft と idft: 1 点ごとの値まで下ろす変換。評価点の並びは核が決め、長さが同じならいつも同じになる。
// 小さい積と、NTT に使えない係数の型 (ntt_friendly でない素数、実行時の法 ZMod<0>、ZMod 以外) は Naive に回す。
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <type_traits>
#include <vector>

// 1 つの翻訳単位に include する核は 1 本だけ。核のヘッダが自分の印を立て、2 本目を読むと
// #error で止まる。核どうしを比べるときは、提出 (翻訳単位) を分ける。
#ifndef NEO_NTT_KERNEL
#define NEO_NTT_KERNEL_NONE 0
#define NEO_NTT_KERNEL_AVX2 1
#define NEO_NTT_KERNEL_SCALAR 2
#define NEO_NTT_KERNEL NEO_NTT_KERNEL_NONE
#endif

namespace ntt_internal {
using u32= unsigned;
using u64= unsigned long long;

// 単独の NTT の核を既定にしてよい素数か。2^20 までの変換を約束する。
// (名前を外に出さないのは、procon-judge の実験用の核 (_shared/ntt/_kernel_base.hpp) と同じ名前になるため。)
// 素数かどうかは翻訳時の試し割りで見る (6 KB ある is_prime.hpp を読むと、提出の大きさの上限に響く)。
template <unsigned P> constexpr bool ntt_friendly= P > 2 && (P - 1) % (1u << 20) == 0 && [] {
 for (unsigned d= 3; d <= P / d; d+= 2)
  if (P % d == 0) return false;
 return true;
}();

template <unsigned P> ZMod<P> pow_mod(ZMod<P> a, u64 e) {
 ZMod<P> r= 1;
 while (e) {
  if (e & 1) r*= a;
  a*= a, e>>= 1;
 }
 return r;
}

// mod は素数。mod - 1 の素因数を集め、どの p でも g^((mod-1)/p) != 1 となる最小の g を返す。
template <unsigned P> const ZMod<P>& primitive_root() {
 static const ZMod<P> g= [] {
  u32 n= P - 1;
  std::vector<u32> ps;
  for (u32 p= 2; u64(p) * p <= n; ++p) {
   if (n % p) continue;
   ps.push_back(p);
   while (n % p == 0) n/= p;
  }
  if (n > 1) ps.push_back(n);
  for (u32 g= 2;; ++g) {
   bool ok= true;
   for (u32 p: ps)
    if (pow_mod(ZMod<P>(g), (P - 1) / p) == ZMod<P>(1)) {
     ok= false;
     break;
    }
   if (ok) return ZMod<P>(g);
  }
 }();
 return g;
}

template <class K> struct static_ntt_mod: std::false_type {
 static constexpr unsigned mod= 0;
};
template <unsigned P> struct static_ntt_mod<ZMod<P>>: std::bool_constant<ntt_friendly<P>> {
 static constexpr unsigned mod= P;
};

// 核の型の中身。Impl は実装 (ntt_avx2_impl.hpp の Avx2 か、ntt_scalar_impl.hpp の Scalar)。
template <class Impl> struct Kernel {
 using impl= Impl;
 // 変換は、続いた LANES 個の係数を 1 つとみなした、長さ l / LANES の DFT。積の結果 (mul など) は、変換の積を l / LANES で割ったもの。
 static constexpr int LANES= Impl::LANES;
 // out[k - lo] = Σ_{i+j=k} a[i] b[j] (lo <= k < hi)。n >= 1、m >= 1、0 <= lo < hi <= n + m - 1。
 template <class K> static void convolve_range(const K* a, int n, const K* b, int m, int lo, int hi, K* out) {
  n= std::min(n, hi), m= std::min(m, hi);  // hi 次以上の項は積の [lo, hi) に入らない
  if constexpr (static_ntt_mod<K>::value) {
   // 巡回の長さは max(hi, n + m - 1 - lo) 以上でよい (折り返した項が [lo, hi) に入らない)。
   const int need= std::max(hi, n + m - 1 - lo);
   int l= 64;
   while (l < need) l<<= 1;
   if (std::min(n, m) >= 60 && (K::mod() - 1) % unsigned(l) == 0) return Impl::convolve(a, n, b, m, lo, hi, l, out);
  }
  Naive::convolve_range(a, n, b, m, lo, hi, out);
 }

 // a[0..n) を 1 点ごとの値に替える。n は 2 の冪で、P - 1 を割る。
 template <unsigned P> requires ntt_friendly<P> static void dft(ZMod<P>* a, int n) { check<P>(n, 1), Impl::template dft<false>(a, n); }
 // dft の逆。1 / n も掛ける。
 template <unsigned P> requires ntt_friendly<P> static void idft(ZMod<P>* a, int n) { check<P>(n, 1), Impl::template dft<true>(a, n); }

 // 以下、長さ l の巡回の積 (mod x^l - 1) を、変換と積と逆変換に分けて回す。l は 2 の冪で、16 以上、P - 1 を割る。
 // a[0..l) を変換に替える。
 // pad に 2 の冪を渡すと、添字の bit pad が立つ所は 0 だとして (呼ぶ側が 0 を入れておく)、その bit より上の桁の段の計算を半分にする。pad = l / 2 のときは後ろ半分を読まないので、0 を入れなくてよい。
 // inverse の pad は、添字の bit pad が立つ所が要らないという印で、そこの中身は不定になる。
 template <unsigned P> requires ntt_friendly<P> static void forward(ZMod<P>* a, int l, int pad= 0) { check<P>(l, 16), Impl::template walk<false>(a, l, pad); }
 // 積の変換を係数に戻す。渡してよいのは、mul と ntt_graeffe.hpp の関数の結果と、その和だけ (forward の結果をそのまま渡しても元に戻らない)。
 template <unsigned P> requires ntt_friendly<P> static void inverse(ZMod<P>* a, int l, int pad= 0) { check<P>(l, 16), Impl::template walk<true>(a, l, pad); }
 // dst = a b。add なら dst += a b。dst は a や b と同じでもよい。
 template <bool add= false, unsigned P> requires ntt_friendly<P> static void mul(ZMod<P>* dst, const ZMod<P>* a, const ZMod<P>* b, int l) { check<P>(l, 16), Impl::template mul<add>(dst, a, b, l); }
 // a (係数) を、a b (mod x^l - 1) の係数に替える。b は変換。forward、mul、inverse を続けて呼ぶのと同じだが、区画ごとに 3 つを済ませるので、キャッシュに載らない長さで速い。zero は forward の、drop は inverse の pad。
 template <unsigned P> requires ntt_friendly<P> static void times(ZMod<P>* a, const ZMod<P>* b, int l, int zero= 0, int drop= 0) {
  const ZMod<P>* self= a;
  check<P>(l, 16), Impl::template product<true>(a, &self, &b, 1, l, zero, drop);
 }
 // dst を、a b (mod x^l - 1) の係数にする。a と b は変換。mul、inverse を続けて呼ぶのと同じで、drop は inverse の pad。
 template <unsigned P> requires ntt_friendly<P> static void product(ZMod<P>* dst, const ZMod<P>* a, const ZMod<P>* b, int l, int drop= 0) { product_sum(dst, &a, &b, 1, l, drop); }
 // dst を、a[0] b[0] + a[1] b[1] + ... (terms 組、mod x^l - 1) の係数にする。dst は a[0] や b[0] と同じでもよいが、ほかとは重ならないこと。
 template <unsigned P> requires ntt_friendly<P> static void product_sum(ZMod<P>* dst, const ZMod<P>* const* a, const ZMod<P>* const* b, int terms, int l, int drop= 0) { check<P>(l, 16), Impl::template product<false>(dst, a, b, terms, l, 0, drop); }
private:
 template <unsigned P> static void check([[maybe_unused]] int l, [[maybe_unused]] int least) { assert(l >= least && (l & (l - 1)) == 0 && (P - 1) % unsigned(l) == 0); }
};

// 既定の核の型。核のヘッダが ntt_friendly な ZMod<P> の特殊化を置く。核を include していないと、
// typename default_ntt<Z>::type を引くところで、不完全な型のエラーになる。
template <class K> struct default_ntt;
}  // namespace ntt_internal

// 積の結果をまた掛ける計算のために、単独の NTT の核 (ntt_common.hpp の Kernel) に足す変換。核の変換を外から使うので、どちらの核でも同じ口になる。
// 長さ 2 l の変換は、前半が x^l - 1 で、後半が x^l + 1 で割った余りの変換になっている。長さ l の積の結果から長さ 2 l の変換を作るときは、
// 係数に戻して作り直すのは後ろ半分だけでよく、変換の計算が inverse と forward を続けるときの 2/3 で済む。
// 核に入れないのは、使わない道具の、1 ファイルに展開した大きさを増やさないため。
#include <cassert>

// AVX2 の実装は別のファイルに置き、スカラーの核を先に選んだときは読まない (提出用の展開で、使わない分を外せるように)。
template <class Impl> struct NttDoubleAvx2;
#if NEO_NTT_KERNEL != NEO_NTT_KERNEL_SCALAR
// 長さを倍にする変換 (ntt_double.hpp) の AVX2 の実装。Impl は核の中身で、長さは 8 語のベクトルの数で受ける。
// AVX2 の小道具。NTT の核 (ntt_avx2_impl.hpp)、核に足す変換 (ntt_double.hpp、ntt_tree.hpp、ntt_graeffe.hpp)、要素ごとの計算 (elementwise.hpp)、多変数の畳み込み (multivariate.hpp) が使う。
// 掛け算は Montgomery (R = 2^32) で、8 レーンを mul_epu32 の 2 本に分けて掛け、blend で戻す。
#include <algorithm>
#include <cstdint>
#include <vector>
#include <cstddef>
#include <new>
#include <utility>
#ifdef __linux__
#include <sys/mman.h>
#endif
// 1 MB 以上の確保は 2 MB 境界に寄せ、Linux では huge page を頼む。1 MB 未満は 64 byte 境界にする。
// OFF は配列の先頭をずらす byte 数で、2 本の配列を同じ 2 MB 境界から始めないために使う。
namespace alloc_internal {
template <class T, std::size_t OFF= 0>
struct Alloc {
 using value_type= T;
 template <class U> struct rebind {
  using other= Alloc<U, OFF>;
 };
 Alloc()= default;
 template <class U> Alloc(const Alloc<U, OFF>&) {}
 T* allocate(std::size_t n) {
  const std::size_t want= n * sizeof(T) + OFF;
  if(want < (std::size_t(1) << 20)) return reinterpret_cast<T*>(static_cast<char*>(::operator new(want, std::align_val_t(64))) + OFF);
  const std::size_t H= std::size_t(1) << 21, bytes= (want + H - 1) & ~(H - 1);
  char* p= static_cast<char*>(::operator new(bytes, std::align_val_t(H)));
#ifdef __linux__
  madvise(p, bytes, MADV_HUGEPAGE);
#endif
  return reinterpret_cast<T*>(p + OFF);
 }
 void deallocate(T* p, std::size_t n) {
  const std::size_t want= n * sizeof(T) + OFF;
  char* q= reinterpret_cast<char*>(p) - OFF;
  if(want < (std::size_t(1) << 20)) ::operator delete(q, std::align_val_t(64));
  else ::operator delete(q, std::align_val_t(std::size_t(1) << 21));
 }
 template <class U> bool operator==(const Alloc<U, OFF>&) const { return true; }
};
// vector の resize で新しい要素を 0 で埋めない確保 (どの要素も使う前に必ず書く配列用)。
// ZMod のように既定の構築が値を入れる型でも、型が no_init を持っていれば構築を省く。
template <class T, std::size_t OFF= 0>
struct AllocNoInit: Alloc<T, OFF> {
 using value_type= T;
 template <class U> struct rebind {
  using other= AllocNoInit<U, OFF>;
 };
 AllocNoInit()= default;
 template <class U> AllocNoInit(const AllocNoInit<U>&) {}
 template <class U> void construct(U* p) noexcept {
  if constexpr (!requires { typename U::no_init; }) ::new(static_cast<void*>(p)) U;
 }
 template <class U, class... A> void construct(U* p, A&&... a) { ::new(static_cast<void*>(p)) U(std::forward<A>(a)...); }
 template <class U> bool operator==(const AllocNoInit<U, OFF>&) const { return true; }
};
// vector の resize で新しい要素を 0 で埋めず、1 MB 以上の確保では Linux で huge page を頼んだうえで、
// 触る前に MADV_POPULATE_WRITE (23。Linux 5.14 以降で、古い kernel では EINVAL で無視される) でページを用意させる。
// 触った所だけでは 2 MB のまとまりに畳めない配列 (頂点ごとの枠のうち使わない所が残る記録など) を、
// 計測の前に用意させたいときに使う。用意させる分だけ構築の時間とメモリが増えるので、既定では使わない。
template <class T, std::size_t OFF= 0>
struct AllocPopulate: AllocNoInit<T, OFF> {
 using value_type= T;
 template <class U> struct rebind {
  using other= AllocPopulate<U, OFF>;
 };
 AllocPopulate()= default;
 template <class U> AllocPopulate(const AllocPopulate<U, OFF>&) {}
 T* allocate(std::size_t n) {
  T* p= AllocNoInit<T, OFF>::allocate(n);
#ifdef __linux__
  const std::size_t bytes= n * sizeof(T) + OFF;
  if(bytes >= (std::size_t(1) << 20)) {
   constexpr std::size_t H= std::size_t(1) << 21;
   const std::size_t len= (bytes + H - 1) & ~(H - 1);
   madvise(reinterpret_cast<char*>(p) - OFF, len, 23);
  }
#endif
  return p;
 }
 template <class U> bool operator==(const AllocPopulate<U, OFF>&) const { return true; }
};
}  // namespace alloc_internal


#ifndef __x86_64__
#define NEO_NTT_SIMDE 1
#endif

namespace neo_ntt_avx2_internal {
using u32= unsigned;
using u64= unsigned long long;
using V= __m256i;

// 積を足し込んでいく途中の和に、1 項足すたびに呼ぶ。中身は空で、GCC に足し算の順を組み替えさせない。
// 組み替えられると、先に積を全部作ってから足す順になり、途中の値がレジスタに収まらずメモリに溢れる (葉の積で 2 割ほど遅くなる)。
[[gnu::always_inline]] inline void keep_order([[maybe_unused]] V& sum) {
#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
 asm("" : "+x"(sum));
#endif
}

// 作業の配列。確保は util/alloc.hpp に任せ、64 byte にそろえ、1 MB 以上は 2 MB 境界に置いて huge page を頼む。
// 最初の呼び出しで触るので、4 KB のページのままだと、長さ 2^20 の畳み込み 1 回でページの割り当てが 2 割ほどを占める。
struct abuf {
 u32* p= nullptr;
 int n= 0;
 abuf()= default;
 abuf(const abuf&)= delete;
 abuf& operator=(const abuf&)= delete;
 ~abuf() { drop(); }
 // 長さを n_ にして先頭を返す。すでにその長さなら何もしない (中身はそのまま)。長さが変わると中身は不定になる。
 u32* assign(int n_) {
  if (n == n_) return p;
  drop();
  p= alloc_internal::AllocNoInit<u32>().allocate(n_), n= n_;
  return p;
 }
private:
 void drop() {
  if (p) alloc_internal::AllocNoInit<u32>().deallocate(p, n);
 }
};

// ひねりの表の置き場。表は作ったら最後まで残すので、まとめて取った領域から順に切り出す (64 byte 境界、中身は不定)。
// 最初は 64 KB で、足りなくなったら 2 MB (それより大きい表はその大きさ) ずつ足し、huge page に載せる。
inline u32* table_alloc(int n) {
 using Block= std::vector<u32, alloc_internal::AllocNoInit<u32>>;
 static thread_local std::vector<Block> blocks;
 static thread_local u32* cur= nullptr;
 static thread_local int left= 0;
 n= (n + 15) & ~15;
 u32* p= cur;
 if (left < n) {
  const int cap= std::max(n, blocks.empty() ? 1 << 14 : 1 << 19);
  p= blocks.emplace_back(cap).data();
  if (cap - n <= left) return p;  // 前の領域の残りのほうが広いので、そちらを使い続ける
  left= cap;
 }
 cur= p + n, left-= n;
 return p;
}

// n は奇数。n^{-1} mod 2^32。
constexpr u32 inv_mod2_32(u32 n) {
 u32 x= 1;
 for (int i= 0; i < 5; ++i) x*= 2 - n * x;
 return x;
}
template <unsigned P> constexpr u32 pow2_32_mod() {
 u64 r= 1;
 for (int i= 0; i < 32; ++i) r= r * 2 % P;
 return u32(r);
}

template <unsigned P> struct mc {
 static constexpr u32 p= P, p2= 2 * P;
 static constexpr u32 ni= u32(0) - inv_mod2_32(P);  // -P^{-1} mod 2^32
 static constexpr u32 r= pow2_32_mod<P>();          // 2^32 mod P
 static constexpr u32 r2= u32(u64(r) * r % P);      // 2^64 mod P
};

template <unsigned P> u32 spow(u32 a, u64 e) {  // ふつうの値のべき (a < P)
 u64 r= 1, b= a;
 for (; e; e>>= 1, b= b * b % P)
  if (e & 1) r= r * b % P;
 return u32(r);
}

// 原始根 (ふつうの値)。ntt.hpp の primitive_root を使い回す。
template <unsigned P> u32 groot() {
 static const u32 g= ntt_internal::primitive_root<P>().val();
 return g;
}

// Montgomery の掛け算 (スカラー)。a < 4P、b < P で、結果は P 未満。
template <unsigned P> constexpr u32 smul(u32 a, u32 b) {
 constexpr u32 ni= mc<P>::ni;
 u64 x= u64(a) * b;
 u64 z= (x + u64(u32(x) * ni) * P) >> 32;
 return u32(z >= P ? z - P : z);
}
// ふつうの値を Montgomery に直す (a < P でなくてもよい。a < 4P で結果 < P)。
template <unsigned P> u32 smont(u32 a) { return smul<P>(a, mc<P>::r2); }

template <unsigned P> V vsplat(u32 x) { return _mm256_set1_epi32(int(x)); }
template <unsigned P> V vload(const u32* p) { return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p)); }
template <unsigned P> void vstore(u32* p, V x) { _mm256_storeu_si256(reinterpret_cast<__m256i*>(p), x); }
template <unsigned P> V vplus(V x, V y) { return _mm256_add_epi32(x, y); }
template <unsigned P> V vdiff(V x, V y) { return _mm256_sub_epi32(_mm256_add_epi32(x, vsplat<P>(mc<P>::p2)), y); }
// 4P 未満の値を 2P 未満に落とす。
template <unsigned P> V vlow(V x) { return _mm256_min_epu32(x, _mm256_sub_epi32(x, vsplat<P>(mc<P>::p2))); }
// 2P 未満の値を P 未満に落とす (表の値を正規化する)。
template <unsigned P> V vcanon(V x) { return _mm256_min_epu32(x, _mm256_sub_epi32(x, vsplat<P>(P))); }

// Montgomery の掛け算 (8 レーン)。x < 4P、w < P。結果は 2P 未満。same なら w は全レーン同じ (率や 4 乗根) で、右にずらすのが 1 つ減る。
// 積 t = x w の下位 32 bit から q = t * ni mod 2^32 を作り、t + q P の上位 32 bit を取る。
// 偶数レーンは t を右に 32 ずらし、奇数レーンは o の上位 32 bit がもともと奇数レーンにあるので混ぜる。
// 奇数レーンは x と w を右に 32 ずらしてから掛ける (ずらさないと偶数レーンの値と混ざる)。
template <unsigned P, bool same= false> V vmul(V x, V w) {
 const V pv= vsplat<P>(P), niv= vsplat<P>(mc<P>::ni);
 const V xo= _mm256_srli_epi64(x, 32), wo= same ? w : _mm256_srli_epi64(w, 32);
 const V t= _mm256_mul_epu32(x, w), to= _mm256_mul_epu32(xo, wo);
 const V qe= _mm256_mul_epu32(t, niv), qo= _mm256_mul_epu32(to, niv);
 const V e= _mm256_add_epi64(t, _mm256_mul_epu32(qe, pv));
 const V o= _mm256_add_epi64(to, _mm256_mul_epu32(qo, pv));
 return _mm256_blend_epi32(_mm256_srli_epi64(e, 32), o, 0xAA);
}

// 32 bit の下位だけの積。SIMDe の mullo_epi32 は符号つきで掛けて UBSan に鳴るので、SIMDe では符号なしの関数を呼ぶ。
template <unsigned P> V vpmulld(V a, V b) {
#ifndef NEO_NTT_SIMDE
 return _mm256_mullo_epi32(a, b);
#else
 return simde_x_mm256_mullo_epu32(a, b);
#endif
}
// 定数倍 (Shoup の方法)。w < P と、その商 q = floor(w 2^32 / P) の組。
struct factor {
 V w, q;
};
template <unsigned P> u32 shoup_q(u32 w) { return u32((u64(w) << 32) / P); }
template <unsigned P> factor splat(u32 w, u32 q) { return {vsplat<P>(w), vsplat<P>(q)}; }
template <unsigned P> factor splat(u32 w) { return splat<P>(w, shoup_q<P>(w)); }
// x c mod P。x < 2^32 で、結果は 2P 未満。lanes なら c がレーンごとに違う。
template <unsigned P, bool lanes= false> V vscale(V x, const factor& c) {
 const V e= _mm256_mul_epu32(x, c.q), o= _mm256_mul_epu32(_mm256_srli_epi64(x, 32), lanes ? _mm256_srli_epi64(c.q, 32) : c.q);
 const V q= _mm256_blend_epi32(_mm256_srli_epi64(e, 32), o, 0xAA);
 return _mm256_sub_epi32(vpmulld<P>(x, c.w), vpmulld<P>(q, vsplat<P>(P)));
}

// n^{-1} mod P。n = 2^e ごとに残す。
template <unsigned P> u32 inv_n_scalar(int n) {
 static thread_local u32 tab[26]= {};
 const int e= __builtin_ctz(unsigned(n));
 if (!tab[e]) tab[e]= spow<P>(unsigned(n), u64(P - 2));
 return tab[e];
}
// q[i] = floor(w[i] 2^32 / P)。r = w[i] 2^32 mod P とすると q[i] P = w[i] 2^32 - r なので、下位 32 bit で q[i] = r * (-P^{-1})。
template <unsigned P> void table_quot(u32* q, const u32* w, int n) {
 const V r2= vsplat<P>(mc<P>::r2), niv= vsplat<P>(mc<P>::ni);
 int i= 0;
 for (; i + 8 <= n; i+= 8) vstore<P>(q + i, vpmulld<P>(vcanon<P>(vmul<P, true>(vload<P>(w + i), r2)), niv));
 for (; i < n; ++i) q[i]= shoup_q<P>(w[i]);
}
// 変換どうしの積に掛ける倍率。積の和は R で割られて出るので、R を掛けて戻す。逆変換の段が残す m 倍も、ここで 1 / m を掛けて消す。
template <unsigned P> u32 product_scale(int m) { return u32(u64(mc<P>::r) * inv_n_scalar<P>(m) % P); }

// 8 × 8 の転置。葉を 8 個ずつ、葉 1 つを 1 レーンに置き直すのに使う。
// GCC は、頼まないとこの関数を展開しない。呼び出しのたびに 8 本ともメモリを通り、呼ぶ側のループまで、値をメモリに置いたままの計算になる。
template <unsigned P> [[gnu::always_inline]] inline void transpose8(V* r) {
 V t[8], u[8];
#pragma GCC unroll 4
 for (int i= 0; i < 8; i+= 2) t[i]= _mm256_unpacklo_epi32(r[i], r[i + 1]), t[i + 1]= _mm256_unpackhi_epi32(r[i], r[i + 1]);
#pragma GCC unroll 4
 for (int i= 0; i < 4; ++i) {
  const int j= (i & 1) | (i & 2) << 1;
  u[2 * i]= _mm256_unpacklo_epi64(t[j], t[j + 2]), u[2 * i + 1]= _mm256_unpackhi_epi64(t[j], t[j + 2]);
 }
#pragma GCC unroll 4
 for (int i= 0; i < 4; ++i) r[i]= _mm256_permute2x128_si256(u[i], u[i + 4], 0x20), r[i + 4]= _mm256_permute2x128_si256(u[i], u[i + 4], 0x31);
}
}  // namespace neo_ntt_avx2_internal


#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3,unroll-loops")
#endif

template <class Impl> struct NttDoubleAvx2 {
 using V= neo_ntt_avx2_internal::V;
 using u32= unsigned;
 // dst = src nv。
 template <unsigned P> static void lift(u32* dst, const u32* src, int nv) {
  using namespace neo_ntt_avx2_internal;
  const factor f= splat<P>(u32(nv));
  for (int i= 0; i < 8 * nv; i+= 8) vstore<P>(dst + i, vscale<P>(vload<P>(src + i), f));
 }
 // 長さ 2 nv ベクトルの順変換の、いちばん上の基数 4 の段のうち、出力の後ろ半分だけ。後ろ半分が 0 の列 src を読む。残りは、dst の前半と後半の nv / 2 ベクトルずつの変換になる。
 template <unsigned P> static void upper_stage(u32* dst, const u32* src, int nv) {
  using namespace neo_ntt_avx2_internal;
  const int h= nv >> 1;
  const u32* t= h > 1 ? Impl::template stage_table<P>(2 * nv, false) : nullptr;
  const factor im= splat<P>(Impl::template unity_root<P>(4, false));
#pragma GCC unroll 2
  for (int j= 0; j < h; ++j) {
   const auto twist= [&](V x, int k) { return h > 1 ? vscale<P>(x, splat<P>(t[(k - 1) * h + j], t[(k + 2) * h + j])) : vlow<P>(x); };
   const V x= vload<P>(src + 8 * j), e= vscale<P>(vload<P>(src + 8 * (j + h)), im);
   vstore<P>(dst + 8 * j, twist(vplus<P>(x, e), 2)), vstore<P>(dst + 8 * (j + h), twist(vdiff<P>(x, e), 3));
  }
 }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif

#endif

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3,unroll-loops")
#endif

template <class Kern> struct NttDouble {
 using Impl= typename Kern::impl;
 static constexpr int LANES= Kern::LANES;
 // 積の結果 src を、forward の結果と同じ倍率に直して dst に置く。dst は src と同じでもよい。
 template <unsigned P> static void lift(ZMod<P>* dst, const ZMod<P>* src, int l) {
  if constexpr (LANES == 8) NttDoubleAvx2<Impl>::template lift<P>(Impl::words(dst), Impl::words(src), l / 8);
  else {
   const auto c= ZMod<P>(l).fixed();
   for (int i= 0; i < l; ++i) dst[i]= src[i] * c;
  }
 }
 // 係数 src[0..l) から、長さ 2 l の変換の後ろ半分を作って dst[0..l) に置く。dst は src と同じでもよい。
 template <unsigned P> static void forward_upper(ZMod<P>* dst, const ZMod<P>* src, int l) {
  assert(l >= 16 && (l & (l - 1)) == 0 && (P - 1) % unsigned(2 * l) == 0);
  const int h= l / 2;
  if constexpr (LANES == 8) NttDoubleAvx2<Impl>::template upper_stage<P>(Impl::words(dst), Impl::words(src), l / 8);
  else {
   const ZMod<P>* t= Impl::template twiddles<P>(h, false);
   static const auto im= Impl::template unity_root<P>(4, false).fixed();
   for (int j= 0; j < h; ++j) {
    const ZMod<P> u= src[j], v= src[j + h] * im;
    dst[j]= (u + v) * t[j], dst[j + h]= (u - v) * t[2 * h + j];
   }
  }
  Impl::template walk<false>(dst, h, 0), Impl::template walk<false>(dst + h, h, 0);
 }
 // 長さ l の積の結果 c から、その多項式の長さ 2 l の変換を作って out[0..2l) に置く。多項式の x^l の係数は top (W 個。null なら 0) で、それより上は 0 であること。
 // c は l 次未満の係数になる。c は out + l でもよく、そのときは残らない。
 template <int W= 1, unsigned P> static void doubling(ZMod<P>* out, ZMod<P>* c, int l, const ZMod<P>* top= nullptr) {
  lift(out, c, l), Kern::inverse(c, l);
  for (int i= 0; top && i < W; ++i) c[i]-= top[i] + top[i];
  forward_upper(out + l, c, l);
  for (int i= 0; top && c != out + l && i < W; ++i) c[i]+= top[i];
 }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif


// AVX2 の実装は別のファイルに置き、スカラーの核を先に選んだときは読まない (提出用の展開で、使わない分を外せるように)。
template <class Impl> struct NttTreeAvx2;
#if NEO_NTT_KERNEL != NEO_NTT_KERNEL_SCALAR
// 木のための変換 (ntt_tree.hpp) の AVX2 の実装。Impl は核の中身で、長さは 8 語のベクトルの数で受ける。
#include <algorithm>
#include <type_traits>
#include <utility>

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3,unroll-loops")
#endif

namespace ntt_tree_internal {
// f(0), ..., f(n - 1) を、添字を翻訳時の定数にして並べる。
// GCC は、ループを展開しても、ベクトルの配列をメモリに置いたままにすることがある。レジスタに載せたい配列は、どこからもこの添字で触る。
template <int n, class F> [[gnu::always_inline]] inline void repeat(const F& f) {
 [&]<int... i>(std::integer_sequence<int, i...>) __attribute__((always_inline)) { (f(std::integral_constant<int, i>()), ...); }(std::make_integer_sequence<int, n>());
}
}  // namespace ntt_tree_internal

template <class Impl> struct NttTreeAvx2 {
 using V= neo_ntt_avx2_internal::V;
 using u32= unsigned;
 // 長さ 2 nv ベクトルの逆変換の、いちばん上の基数 4 の段のうち、後ろ半分に関わる所だけ。d の前半と後半の nv / 2 ベクトルずつは、下の段の逆変換を済ませておく。
 template <unsigned P> static void lower_stage(u32* d, int nv) {
  using namespace neo_ntt_avx2_internal;
  const int h= nv >> 1;
  const u32* t= h > 1 ? Impl::template stage_table<P>(2 * nv, true) : nullptr;
  const factor im= splat<P>(Impl::template unity_root<P>(4, true));
#pragma GCC unroll 2
  for (int j= 0; j < h; ++j) {
   const auto twist= [&](V x, int k) { return h > 1 ? vscale<P>(x, splat<P>(t[(k - 1) * h + j], t[(k + 2) * h + j])) : vlow<P>(x); };
   u32 *p= d + 8 * j, *q= p + 8 * h;
   const V a= twist(vload<P>(p), 2), b= twist(vload<P>(q), 3);
   vstore<P>(p, vlow<P>(vplus<P>(a, b))), vstore<P>(q, vscale<P>(vdiff<P>(a, b), im));
  }
 }
 // dst = src c - sub。
 template <unsigned P> static void scale_sub(u32* dst, const u32* src, u32 c, const u32* sub, int nv) {
  using namespace neo_ntt_avx2_internal;
  const factor f= splat<P>(c);
  for (int i= 0; i < 8 * nv; i+= 8) vstore<P>(dst + i, vlow<P>(vdiff<P>(vscale<P>(vload<P>(src + i), f), vload<P>(sub + i))));
 }
 // dst = a b / nv。add なら足す。積は Montgomery で落とすので、R を掛けて戻す。
 template <unsigned P, bool add> static void lane_mul(u32* dst, const u32* a, const u32* b, int nv) {
  using namespace neo_ntt_avx2_internal;
  const factor c= splat<P>(product_scale<P>(nv));
  for (int i= 0; i < 8 * nv; i+= 8) {
   V r= vscale<P>(vmul<P>(vload<P>(a + i), vcanon<P>(vload<P>(b + i))), c);
   if constexpr (add) r= vlow<P>(vplus<P>(vload<P>(dst + i), r));
   vstore<P>(dst + i, r);
  }
 }
 // 係数どうしの積の lo 次から hi - 1 次を、学校式で求める。n と m は lane_max 以下。
 // 出力 4 個ずつを、偶数レーンと奇数レーンに分けた 64 bit の 8 本に貯める。8 項ごとに 2^32 の位を畳めば溢れない。
 static constexpr int lane_max= 64;
 template <unsigned P> static void lane_range(const u32* a, int n, const u32* b, int m, int lo, int hi, u32* out) {
  using namespace neo_ntt_avx2_internal;
  using ntt_tree_internal::repeat;
  V x[2 * lane_max], y[2 * lane_max + 12];  // 奇数レーンは、前もって偶数レーンに寄せておく
  const V zero= _mm256_setzero_si256(), pv= vsplat<P>(P), niv= vsplat<P>(mc<P>::ni), rv= vsplat<P>(mc<P>::r);
  const factor c= splat<P>(mc<P>::r);
  for (int i= 0; i < n; ++i) x[2 * i]= vcanon<P>(vload<P>(a + 8 * i)), x[2 * i + 1]= _mm256_srli_epi64(x[2 * i], 32);
  for (int i= 0; i < 6; ++i) y[i]= y[2 * m + 6 + i]= zero;  // 前後の 0 で、4 個の出力の端の添字を調べずに済ませる
  for (int i= 0; i < m; ++i) y[2 * i + 6]= vcanon<P>(vload<P>(b + 8 * i)), y[2 * i + 7]= _mm256_srli_epi64(y[2 * i + 6], 32);
  for (int k= lo; k < hi; k+= 4) {
   V s[8]= {zero, zero, zero, zero, zero, zero, zero, zero};
   const int last= std::min(n - 1, k + 3);
   for (int i= std::max(0, k - m + 1); i <= last;) {
    for (const int e= std::min(last + 1, i + 8); i < e; ++i) {
     const V *p= y + 6 + 2 * (k - i), u= x[2 * i], v= x[2 * i + 1];
     repeat<8>([&](auto j) __attribute__((always_inline)) { s[j]= _mm256_add_epi64(s[j], _mm256_mul_epu32(j % 2 ? v : u, p[j])), keep_order(s[j]); });
    }
    if (i <= last) repeat<8>([&](auto j) __attribute__((always_inline)) { s[j]= _mm256_add_epi64(_mm256_mul_epu32(_mm256_srli_epi64(s[j], 32), rv), _mm256_blend_epi32(s[j], zero, 0xAA)); });
   }
   const int left= hi - k;
   repeat<4>([&](auto j) __attribute__((always_inline)) {
    if (j >= left) return;
    const auto drop= [&](V z) { return _mm256_add_epi64(z, _mm256_mul_epu32(_mm256_mul_epu32(z, niv), pv)); };
    vstore<P>(out + 8 * (k - lo + j), vscale<P>(_mm256_blend_epi32(_mm256_srli_epi64(drop(s[2 * j]), 32), drop(s[2 * j + 1]), 0xAA), c));
   });
  }
 }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif

#endif

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3,unroll-loops")
#endif

template <class Kern> struct NttTree: NttDouble<Kern> {
 using Impl= typename Kern::impl;
 static constexpr int LANES= Kern::LANES;
 // dst = a b。add なら dst += a b。dst は a や b と同じでもよい。
 template <int W= 1, bool add= false, unsigned P> static void mul(ZMod<P>* dst, const ZMod<P>* a, const ZMod<P>* b, int l) {
  static_assert(W == 1 || W == LANES);
  if constexpr (W == 1) Kern::template mul<add>(dst, a, b, l);
  else NttTreeAvx2<Impl>::template lane_mul<P, add>(Impl::words(dst), Impl::words(a), Impl::words(b), l / 8);
 }
 // 係数どうしの積の lo 次から hi - 1 次 (0 <= lo < hi <= n + m - 1)。W が 1 なら Kern::convolve_range と同じ。
 // LANES なら LANES 本それぞれの積で、学校式なので短い多項式に使う。a は n 項、b は m 項で、どちらも 64 項以下。out は a や b と重ならないこと。
 template <int W, unsigned P> static void range(const ZMod<P>* a, int n, const ZMod<P>* b, int m, int lo, int hi, ZMod<P>* out) {
  static_assert(W == 1 || W == LANES);
  if constexpr (W == 1) Kern::convolve_range(a, n, b, m, lo, hi, out);
  else assert(n <= 64 && m <= 64), NttTreeAvx2<Impl>::template lane_range<P>(Impl::words(a), n, Impl::words(b), m, lo, hi, Impl::words(out));
 }
 // doubling の転置。長さ 2 l の積の結果 c の、l 次から 2 l - 1 次の係数を 0 次から詰めた多項式の、長さ l の変換を作って out[0..l) に置く。c は壊れる。out は c と同じでもよい。
 template <unsigned P> static void halving(ZMod<P>* out, ZMod<P>* c, int l) {
  assert(l >= 16 && (l & (l - 1)) == 0 && (P - 1) % unsigned(2 * l) == 0);
  const int h= l / 2;
  ZMod<P>* d= c + l;
  Impl::template walk<true>(d, h, 0), Impl::template walk<true>(d + h, h, 0);
  if constexpr (LANES == 8) NttTreeAvx2<Impl>::template lower_stage<P>(Impl::words(d), l / 8);
  else {
   const ZMod<P>* t= Impl::template twiddles<P>(h, true);
   static const auto im= Impl::template unity_root<P>(4, true).fixed();
   for (int j= 0; j < h; ++j) {
    const ZMod<P> u= d[j] * t[j], v= d[j + h] * t[2 * h + j];
    d[j]= u + v, d[j + h]= (u - v) * im;
   }
  }
  Kern::forward(d, l);
  if constexpr (LANES == 8) NttTreeAvx2<Impl>::template scale_sub<P>(Impl::words(out), Impl::words(c), unsigned(l / 8), Impl::words(d), l / 8);
  else {
   const auto s= ZMod<P>(l).fixed();
   for (int i= 0; i < l; ++i) out[i]= c[i] * s - d[i];
  }
 }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif


namespace poly_product_internal {
template <class K> using Buffer= std::vector<K, alloc_internal::AllocNoInit<K>>;
// 部分積の木。葉は W 本ずつ並べた多項式 (i 次の係数を W 個続けて置く) で、次数の大きい順に並んでいること。葉の次数は W 本の最大で、1 以上。
// load(k, dst) は、葉 k の係数を (次数 + 1) W 個書く。
template <class Kern, int W, class K, class Load> struct Tree {
 using Tr= NttTree<Kern>;
 static constexpr int BASE= 32;  // 次数がこれ以下の節は学校式で掛ける
 struct Lead {
  K v[W];  // いちばん上の次数の係数
 };
 const std::vector<int>& pre;  // 葉の次数の累積和
 const Load& load;
 // 次数 d の節の積を変換で持つときの長さ (係数の数)。x^d の係数だけは x^0 に折り返してよい。
 static int length(int d) {
  int l= std::max(2, 16 / W);
  while (l < d) l*= 2;
  return l;
 }
 // 作業の配列の大きさ。大きい方の子の次数は親の 2/3 以下なので、同じ長さの節は 2 段までしか続かない。
 static std::size_t work(int d) { return std::size_t(8) * W * (length(d) + 64); }
 int split(int lo, int hi) const {
  const int half= pre[lo] + (pre[hi] - pre[lo]) / 2;
  int m= int(std::lower_bound(pre.begin() + lo + 1, pre.begin() + hi - 1, half) - pre.begin());
  if (m > lo + 1 && half - pre[m - 1] < pre[m] - half) --m;
  return m;
 }
 // 葉 lo, ..., hi - 1 の積の係数を out に書く。
 Lead coeffs(int lo, int hi, K* out, K* ws) const {
  const int d= pre[hi] - pre[lo];
  if (hi - lo == 1) load(lo, out);
  else {
   const int m= split(lo, hi), x= pre[m] - pre[lo] + 1, y= pre[hi] - pre[m] + 1;
   K *a= ws, *b= a + x * W;
   ws= b + y * W;
   coeffs(lo, m, a, ws), coeffs(m, hi, b, ws);
   Tr::template range<W>(a, x, b, y, 0, d + 1, out);
  }
  Lead r;
  std::copy(out + d * W, out + (d + 1) * W, r.v);
  return r;
 }
 // 葉 lo, ..., hi - 1 の積の、長さ len の変換を out に置く。len は節の次数より大きいこと。
 Lead build(int lo, int hi, K* out, int len, K* ws) const {
  const int d= pre[hi] - pre[lo];
  if (hi - lo == 1 || d <= BASE) {
   const Lead r= coeffs(lo, hi, out, ws);
   const int top= d < len / 2 ? len / 2 : len;
   std::fill(out + (d + 1) * W, out + top * W, K());
   return Kern::forward(out, len * W, top < len ? top * W : 0), r;
  }
  const int h= length(d), l= h * W, m= split(lo, hi);
  K *a= out + l, *b= ws;
  ws+= l;
  if (len < 2 * h) a= ws, ws+= l;
  Lead r= build(lo, m, a, h, ws);
  const Lead s= build(m, hi, b, h, ws);
  for (int i= 0; i < W; ++i) r.v[i]*= s.v[i];
  Tr::template mul<W>(b, a, b, l);
  if (len == h) return Tr::lift(out, b, l), r;
  Tr::template doubling<W>(out, b, l, d == h ? r.v : nullptr);
  for (int k= 2 * h; k < len; k*= 2) {  // 親の長さが 4 倍以上なら、残りは係数から作る
   K* p= out + k * W;
   std::copy(b, b + l, p), std::fill(p + l, p + k * W, K());
   if (d == h) std::copy(r.v, r.v + W, p + l);
   Tr::forward_upper(p, p, k * W);
  }
  return r;
 }
 // 全部の積の係数を out に書く。out は (length(次数の和) + 1) W 個の広さがあること。
 void run(K* out, K* ws) const {
  const int n= int(pre.size()) - 1, d= pre[n];
  if (n == 1 || d <= BASE) return coeffs(0, n, out, ws), void();
  const int h= length(d), l= h * W, m= split(0, n);
  K* a= ws;
  ws+= l;
  const Lead r= build(0, m, a, h, ws), s= build(m, n, out, h, ws);
  Tr::template mul<W>(out, a, out, l), Kern::inverse(out, l);
  if (d == h)
   for (int i= 0; i < W; ++i) out[l + i]= r.v[i] * s.v[i], out[i]-= out[l + i];
 }
};
template <class K> struct Item {
 const K* p;
 int d;
};
// it[0..cnt) (次数 1 以上、次数の大きい順) の積の係数を返す。
template <class Kern, class K> std::vector<K> tree_product(const Item<K>* it, int cnt) {
 constexpr int L= Kern::LANES;
 int total= 0;
 for (int i= 0; i < cnt; ++i) total+= it[i].d;
 // big 本目までは、残りの次数の和の 1/64 を超えるもの。
 int big= 0, rest= total;
 while (big < cnt && 64LL * it[big].d > rest - it[big].d) rest-= it[big++].d;
 if (cnt - big < 2 * L || L == 1) big= cnt;
 std::vector<Item<K>> top(it, it + big);
 Buffer<K> lanes, out, ws;
 if (big < cnt) {
  it+= big, cnt-= big;
  const int slots= (cnt + L - 1) / L;
  std::vector<int> pre(slots + 1), deg(L);
  for (int k= 0; k < slots; ++k) pre[k + 1]= pre[k] + it[L * k].d;
  for (int i= 0; i < cnt; ++i) deg[i % L]+= it[i].d;
  const auto load= [&](int k, K* dst) {
   const int d= pre[k + 1] - pre[k];
   for (int t= 0; t < L; ++t) {
    const int i= L * k + t, e= i < cnt ? it[i].d : 0;
    dst[t]= i < cnt ? it[i].p[0] : K(1);  // 余ったレーンは 1
    for (int j= 1; j <= d; ++j) dst[L * j + t]= j <= e ? it[i].p[j] : K();
   }
  };
  const Tree<Kern, L, K, decltype(load)> tree{pre, load};
  const int d= pre[slots];
  out.resize(std::size_t(L) * (tree.length(d) + 1)), ws.resize(tree.work(d)), lanes.resize(std::size_t(L) * (d + 1));
  tree.run(out.data(), ws.data());
  for (int t= 0; t < L; ++t) {
   K* p= lanes.data() + std::size_t(d + 1) * t;
   for (int j= 0; j <= deg[t]; ++j) p[j]= out[std::size_t(L) * j + t];
   top.push_back({p, deg[t]});
  }
  std::stable_sort(top.begin(), top.end(), [](const Item<K>& a, const Item<K>& b) { return a.d > b.d; });
 }
 std::vector<int> pre(top.size() + 1);
 for (std::size_t i= 0; i < top.size(); ++i) pre[i + 1]= pre[i] + top[i].d;
 const auto load= [&](int k, K* dst) { std::copy(top[k].p, top[k].p + top[k].d + 1, dst); };
 const Tree<Kern, 1, K, decltype(load)> tree{pre, load};
 out.resize(tree.length(total) + 1);
 if (ws.size() < tree.work(total)) ws.resize(tree.work(total));
 tree.run(out.data(), ws.data());
 return std::vector<K>(out.begin(), out.begin() + total + 1);
}
// 次数の小さい 2 本を組にして掛けていく。作った積も大きさの昇順に並ぶので、残りのうち小さい 2 本は、元の列と作った列の先頭どうしを比べれば取れる。
// n が 0 以上なら、積の先頭 n 項までで切る。
template <class Conv, class K> std::vector<K> pair_product(std::vector<std::vector<K>> p, int n) {
 std::sort(p.begin(), p.end(), [](const std::vector<K>& a, const std::vector<K>& b) { return a.size() < b.size(); });
 std::vector<std::vector<K>> q;
 q.reserve(p.size() - 1);
 std::size_t i= 0, j= 0;
 const auto take= [&] { return std::move(i < p.size() && (j == q.size() || p[i].size() <= q[j].size()) ? p[i++] : q[j++]); };
 for (std::size_t k= 1; k < p.size(); ++k) {
  const std::vector<K> a= take(), b= take();
  const int full= int(a.size() + b.size()) - 1;
  q.push_back(convolve_range<Conv>(a, b, 0, n < 0 ? full : std::min(full, n)));
 }
 return std::move(q.empty() ? p[0] : q.back());
}
// 次数 1 以上の多項式の列 p (各要素は data() と size() を持つ) を、次数の大きい順に並べた変換の木で掛けた係数の列。
// 木 1 本に収めるか、n で切りながら掛けるために数本に分ける。変換の口の無い核や、小さい入力では空を返す。
template <class Conv, class K, class Polys> std::vector<std::vector<K>> tree_parts(const Polys& p, int n) {
 std::vector<std::vector<K>> parts;
 using Kern= kernel_t<Conv, K>;
 if constexpr (convolve_internal::has_transform<Kern, K>) {
  long long total= 0;
  int top= 0;
  for (const auto& f : p) total+= int(f.size()) - 1, top= std::max(top, int(f.size()) - 1);
  // 木 1 つで掛ける次数の和。先頭 n 項だけでよく、和が n よりずっと大きいときは、この大きさずつに区切り、できた積どうしは n 項で切りながら掛ける。
  const long long unit= n < 0 ? total : std::min<long long>(total, std::max(n, 1024));
  if (const long long limit= (K::mod() - 1) & -(K::mod() - 1); p.size() > 1 && total >= 64 && (n < 0 || n >= 256) && 4 * unit <= limit) {
   // 次数の大きい順に、数え上げで並べる。
   std::vector<int> at(top + 2);
   for (const auto& f : p) ++at[top - int(f.size()) + 2];
   for (int d= 1; d <= top + 1; ++d) at[d]+= at[d - 1];
   std::vector<Item<K>> it(p.size());
   for (const auto& f : p) it[at[top - int(f.size()) + 1]++]= {f.data(), int(f.size()) - 1};
   for (int l= 0, r= 0, m= int(it.size()); l < m; l= r) {
    for (long long sum= 0; r < m && sum < unit; ++r) sum+= it[r].d;
    parts.push_back(tree_product<Kern, K>(it.data() + l, r - l));
    if (n >= 0 && int(parts.back().size()) > n) parts.back().resize(n);
   }
  }
 }
 return parts;
}
// 次数 1 以上の多項式の列 (空でない) の積。n が 0 以上なら先頭 n 項まで。
template <class Conv, class K> std::vector<K> product(std::vector<std::vector<K>> p, int n) {
 if (std::vector<std::vector<K>> parts= tree_parts<Conv, K>(p, n); !parts.empty()) p= std::move(parts);
 return pair_product<Conv, K>(std::move(p), n);
}
template <class Conv, class K> std::vector<K> product(const std::vector<std::span<const K>>& s, int n) {
 std::vector<std::vector<K>> p= tree_parts<Conv, K>(s, n);
 if (p.empty())
  for (const auto& f : s) p.emplace_back(f.begin(), f.end());
 return pair_product<Conv, K>(std::move(p), n);
}
// 定数の積を掛けて、末尾の 0 を落とす。
template <class K> std::vector<K> finish(std::vector<K> res, K c) {
 if (c != K(1))
  for (auto& x: res) x*= c;
 while (!res.empty() && res.back() == K()) res.pop_back();  // 零因子のある環では、積の先頭が 0 になりうる
 return res;
}
// 末尾の 0 を落とし、定数を c に掛け、次数 1 以上の部分列だけを残す。0 が混ざっていれば false。
template <class K> bool take_spans(std::vector<std::span<const K>>& fs, K& c, int n) {
 std::size_t m= 0;
 for (std::span<const K> f: fs) {
  while (!f.empty() && f.back() == K()) f= f.first(f.size() - 1);
  if (f.empty()) return false;
  if (n > 0 && f.size() > std::size_t(n)) f= f.first(n);  // 掛ける前に n 次以上を切る
  if (f.size() == 1) c*= f[0];
  else fs[m++]= f;
 }
 fs.resize(m);
 return true;
}
}  // namespace poly_product_internal

// fs の全部の積。空の列は {1} を返し、0 を含む列は空 (= 0) を返す。
template <class Conv= convolve_internal::Auto, class K>
std::vector<K> poly_product(std::vector<std::vector<K>> fs) {
 // 末尾の 0 を落とし、定数は 1 本にまとめ、次数 1 以上だけを残す。
 K c(1);
 std::size_t m= 0;
 for (auto& f: fs) {
  while (!f.empty() && f.back() == K()) f.pop_back();
  if (f.empty()) return {};  // 0 を含むので、積は 0
  if (f.size() == 1) c*= f[0];
  else {
   if (&fs[m] != &f) fs[m]= std::move(f);
   ++m;
  }
 }
 if (m == 0) return {c};
 fs.resize(m);
 return poly_product_internal::finish(poly_product_internal::product<Conv, K>(std::move(fs), -1), c);
}
// 部分列の並びを受ける形。結果は vector<vector<K>> の形と同じ。部分列の中身は書き換えない。
template <class Conv= convolve_internal::Auto, class K>
std::vector<K> poly_product(std::vector<std::span<const K>> fs) {
 K c(1);
 if (!poly_product_internal::take_spans(fs, c, -1)) return {};  // 0 を含むので、積は 0
 if (fs.empty()) return {c};
 return poly_product_internal::finish(poly_product_internal::product<Conv, K>(fs, -1), c);
}

// fs の積の先頭 n 項 (0 次から n - 1 次まで、n は項の数)。n が 0 以下なら空を返す。
// fps の「先頭 n 項」と同じ約束で、戻り値はいつも n 項 (積の次数が n - 1 より小さいときは 0 で埋める)。
// 掛ける前と後で n 次以上を切るので、大きい次数の多項式が混ざっていても、積 1 回の手間は n で抑えられる。
// 空の列は {1, 0, ..., 0} (n 項)、0 を含む列は 0 が n 個になる。次数 0 の多項式は、切る前と同じく最後にまとめて掛ける。
template <class Conv= convolve_internal::Auto, class K>
std::vector<K> poly_product(std::vector<std::vector<K>> fs, int n) {
 if (n <= 0) return {};
 K c(1);
 std::size_t m= 0;
 for (auto& f: fs) {
  while (!f.empty() && f.back() == K()) f.pop_back();
  if (f.empty()) return std::vector<K>(n);  // 0 を含むので、積は 0
  if (int(f.size()) > n) f.resize(n);  // 掛ける前に n 次以上を切る
  if (f.size() == 1) c*= f[0];
  else {
   if (&fs[m] != &f) fs[m]= std::move(f);
   ++m;
  }
 }
 std::vector<K> res{K(1)};
 if (fs.resize(m); m) res= poly_product_internal::product<Conv, K>(std::move(fs), n);
 if (c != K(1))
  for (auto& x: res) x*= c;
 res.resize(n);  // 積の次数が n - 1 より小さければ、残りは 0 で埋める
 return res;
}
template <class Conv= convolve_internal::Auto, class K>
std::vector<K> poly_product(std::vector<std::span<const K>> fs, int n) {
 if (n <= 0) return {};
 K c(1);
 if (!poly_product_internal::take_spans(fs, c, n)) return std::vector<K>(n);  // 0 を含むので、積は 0
 std::vector<K> res{K(1)};
 if (!fs.empty()) res= poly_product_internal::product<Conv, K>(fs, n);
 if (c != K(1))
  for (auto& x: res) x*= c;
 res.resize(n);
 return res;
}

int main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  std::vector<std::vector<double>> factors;
  factors.reserve(n);
  for (int i = 0; i < n; ++i) {
    double p;
    in >> p;
    factors.push_back({1.0 - p, p});
  }
  const std::vector<double> dist = poly_product<Naive>(std::move(factors));
  double answer = 0;
  for (int k = n / 2 + 1; k < int(dist.size()); ++k) answer += dist[k];
  out.fixed(12) << answer << '\n';
}
