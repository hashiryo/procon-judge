#pragma once
// 参照実装。lib-neo.hpp (NeoLibrary の compositional_power) を pj bundle の展開で固定したもの。
// NeoLibrary の compositional_power (noya2 の解説の第 4〜7 章。線形化の Newton、Seed、Flow、Lift、復元)。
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

// 既定の核。AVX2 の核 (NttSimd) を読み、Ntt の名前を付ける。分岐は書かない。
// 速さの要る提出はこのヘッダを読み、Codeforces の 64 KB に収めたい提出は ntt_scalar.hpp を読んで
// NttScalar を名指しする。核どうしは 1 つの翻訳単位に置けない (2 本目はエラーになる)。
// 単独の NTT の核 (AVX2)。x86 は <immintrin.h>、ほかは SIMDe で、8 レーンの AVX2 の実装を同じソースで通す。
// このヘッダを include すると、その翻訳単位の既定の核 (convolve や fps の Conv) が NttSimd になる。口は ntt_common.hpp の Kernel にある。
// 1 つの翻訳単位に include する核は 1 本だけ (2 本目は下の印の検査でエラーになる)。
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

#if NEO_NTT_KERNEL != NEO_NTT_KERNEL_NONE && NEO_NTT_KERNEL != NEO_NTT_KERNEL_AVX2
#error "NTT の核は 1 つの翻訳単位に 1 本だけ include してください"
#endif
#undef NEO_NTT_KERNEL
#define NEO_NTT_KERNEL NEO_NTT_KERNEL_AVX2
// AVX2 の実装。核のヘッダ (ntt_simd.hpp) が読む。x86 では intrinsics、それ以外は SIMDe で、同じソースが通る。
// 長さ l = 8 m の変換は、続いた 8 個の係数を 1 本のベクトルにし、添字の上の桁についての長さ m の DFT だけを回す。
// 残るのは m 個の葉で、葉 i は多項式を x^8 - w で割った余り (w は 1 の m 乗根)。ひねりは全レーン同じになり、積は葉ごとに取る。
// 葉 i の重みは w = η^{rev(i)} (η は 1 の原始 m 乗根、rev は i の 2 進の桁を逆にした数)。
// 値はふつうの表現で持ち、段の間は 2P 未満 (逆変換の内側の段の間だけは 4P 未満) に保つ。定数は Shoup の方法で掛け、葉の積の和は Montgomery でまとめて落とす。
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>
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


// GCC の -O2 は段の内側の組み方が甘く、O3 と unroll-loops で self-ntt-convolution が 8% ほど速い
// (procon-judge の核の 12 本目で測った)。clang はこの pragma を知らないので、そのまま -O2 で組まれる。
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3,unroll-loops")
#define NEO_NTT_AVX2_PUSHED 1
#endif

namespace neo_ntt_avx2_internal {

// 以下、表。どれも長さごとに 1 回だけ作って残す。
template <unsigned P> struct tables {
 static inline thread_local u32 *stage[2][26]= {}, *leaf[26]= {}, *root[2][26]= {}, unity[2][30]= {};
};
inline int log2i(int n) { return __builtin_ctz(unsigned(n)); }
// 1 の原始 n 乗根 (inv ならその逆)。
template <unsigned P> u32 unity_root(int n, bool inv) {
 u32& r= tables<P>::unity[inv][log2i(n)];
 if (!r) {
  const u64 e= u64(P - 1) / unsigned(n);
  r= spow<P>(groot<P>(), inv ? P - 1 - e : e);
 }
 return r;
}
// dst[i] = src[i] * c mod P (0 <= i < n)。c は P 未満で、結果も P 未満。
template <unsigned P> void table_mul(u32* dst, const u32* src, int n, u32 c) {
 const factor f= splat<P>(c);
 int i= 0;
 for (; i + 8 <= n; i+= 8) vstore<P>(dst + i, vcanon<P>(vscale<P>(vload<P>(src + i), f)));
 for (; i < n; ++i) dst[i]= u32(u64(src[i]) * c % P);
}
// 段 (区画が L ベクトル) のひねり。h = L / 4、ζ を 1 の原始 L 乗根 (inv ならその逆) として、[ζ^{2j} | ζ^j | ζ^{3j} | それぞれの商] の 6 h 個。
template <unsigned P> const u32* stage_table(int L, bool inv) {
 u32*& tb= tables<P>::stage[inv][log2i(L)];
 if (!tb) {
  const int h= L >> 2;
  tb= table_alloc(6 * h);
  const u32 z= unity_root<P>(L, inv);
  u32* w= tb;
  // w[0..n) から w[n..2n) を、比 r^n を掛けて作る。
  for (u32 r : {u32(u64(z) * z % P), z, u32(u64(z) * z % P * z % P)}) {
   w[0]= 1;
   for (int n= 1; n < h; n*= 2) table_mul<P>(w + n, w, n, r), r= u32(u64(r) * r % P);
   w+= h;
  }
  table_quot<P>(w, tb, 3 * h);
 }
 return tb;
}
// w[i] = g^{rev(i)} (0 <= i < m)。
template <unsigned P> void rev_powers(u32* w, int m, u32 g) {
 w[0]= 1;
 for (int n= 1; n < m; n*= 2) table_mul<P>(w + n, w, n, spow<P>(g, u64(m / (2 * n))));
}
// 葉の重み m 個と、その商。
template <unsigned P> const u32* leaf_table(int m) {
 u32*& tb= tables<P>::leaf[log2i(m)];
 if (!tb) tb= table_alloc(2 * m), rev_powers<P>(tb, m, unity_root<P>(m, false)), table_quot<P>(tb + m, tb, m);
 return tb;
}

// 残りの段をまとめて回す区画 (タイル) のベクトル数。8 KB で、L1 に収まる。
constexpr int tile_vec= 256;
struct no_leaf {
 void operator()(int, int) const {}
};
// 変換の段。深さ優先で、区画 (nv ベクトル) の上の 1 段を回し、4 つに分けた子を順に済ませる。型に入れてあるのは、核の型から引けるようにするため (ntt_avx2_compose.hpp)。
// pad は 0 か 2 の冪で、添字の bit pad が立つベクトルを、順変換では 0 とみなし、逆変換では要らない所とみなす。その bit より上の桁の段では、丸ごと飛ばす。
struct Stages {
 // 基数 4 の段 (区画が L ベクトル)。順変換は DIF、逆変換 (inv) は DIT で、逆変換の 1/4 は掛けない。変換の並びを 2 進の逆順にするので、4 つの区画のうち中の 2 つを入れ替えて置く。
 // L を翻訳時に決めるときは LC に渡す。pad が正なら、添字の bit pad が立つベクトルを飛ばす。from と to は、区画の 4 分の 1 の中の回す範囲 (to が 0 なら終わりまで)。
 // part は、4 つの区画のうち使わないもの。1 は後ろの 2 つで、順変換では 0 とみなして読まず、逆変換では要らないので書かない。2 は前の 2 つで、逆変換だけ。
 // 逆変換の lazy は、出力を 4P 未満のまま残す印。上の段では、掛け算を通らない 1 本だけを落とせば済む。
 template <unsigned P, bool inv, int LC= 0, int part= 0, bool lazy= false> static void stage4(u32* d, int nv, int L, int pad= 0, int from= 0, int to= 0) {
  if constexpr (LC != 0) L= LC;
  const int h= L >> 2, run= LC == 0 && pad ? pad : h, stop= LC == 0 && to ? to : h;
  const u32* t= h > 1 ? stage_table<P>(L, inv) : nullptr;
  const factor im= splat<P>(unity_root<P>(4, inv));
  for (int b= 0; b < nv; b+= L)
   for (int s= LC == 0 ? from : 0; s < stop; s+= 2 * run)
#pragma GCC unroll 2
    for (int j= s; j < s + run; ++j) {
     u32 *p0= d + 8 * (b + j), *p1= p0 + 8 * h, *p2= p1 + 8 * h, *p3= p2 + 8 * h;
     const auto twist= [&](V x, int k) { return h > 1 ? vscale<P>(x, splat<P>(t[(k - 1) * h + j], t[(k + 2) * h + j])) : x; };
     const V u0= vload<P>(p0), u1= vload<P>(p1);
     if constexpr (!inv) {
      V a= u0, b= u0, c= u1, e= u1;
      if constexpr (part == 0) {
       const V u2= vload<P>(p2), u3= vload<P>(p3);
       a= vlow<P>(vplus<P>(u0, u2)), b= vlow<P>(vdiff<P>(u0, u2)), c= vlow<P>(vplus<P>(u1, u3)), e= vdiff<P>(u1, u3);
      }
      e= vscale<P>(e, im);
      const V y1= vdiff<P>(a, c), y2= vplus<P>(b, e), y3= vdiff<P>(b, e);
      vstore<P>(p0, vlow<P>(vplus<P>(a, c)));
      vstore<P>(p1, h > 1 ? twist(y1, 1) : vlow<P>(y1));
      vstore<P>(p2, h > 1 ? twist(y2, 2) : vlow<P>(y2));
      vstore<P>(p3, h > 1 ? twist(y3, 3) : vlow<P>(y3));
     } else {
      const V y0= h > 1 ? vlow<P>(u0) : u0, y1= twist(u1, 1), y2= twist(vload<P>(p2), 2), y3= twist(vload<P>(p3), 3);
      const V a= vlow<P>(vplus<P>(y0, y1)), b= vlow<P>(vdiff<P>(y0, y1)), c= vlow<P>(vplus<P>(y2, y3));
      const V e= vscale<P>(vdiff<P>(y2, y3), im);
      const auto put= [](u32* p, V x) { vstore<P>(p, lazy ? x : vlow<P>(x)); };
      if constexpr (part != 2) put(p0, vplus<P>(a, c)), put(p1, vplus<P>(b, e));
      if constexpr (part != 1) put(p2, vdiff<P>(a, c)), put(p3, vdiff<P>(b, e));
     }
    }
 }
 // 区画 NV ベクトルの、長さ L 以下の段。2 の指数が奇数なら、いちばん下に基数 2 の段 (ひねりは 1) を置く。
 template <unsigned P, bool inv, bool lazy, int NV, int L= NV> static void stages(u32* d) {
  if constexpr (L >= 4) {
   if constexpr (inv) stages<P, inv, true, NV, L / 4>(d);
   stage4<P, inv, L, 0, lazy>(d, NV, L);
   if constexpr (!inv) stages<P, inv, lazy, NV, L / 4>(d);
  } else if constexpr (L == 2) {
   for (int b= 0; b < NV; b+= 2, d+= 16) {
    const V u= vload<P>(d), v= vload<P>(d + 8);
    vstore<P>(d, vlow<P>(vplus<P>(u, v))), vstore<P>(d + 8, vlow<P>(vdiff<P>(u, v)));
   }
  }
 }
 template <unsigned P, bool inv, bool lazy> static void tile(u32* d, int nv) {
  [&]<int... e>(std::integer_sequence<int, e...>) { ((nv == 1 << e ? stages<P, inv, lazy, 1 << e>(d) : void()), ...); }(std::make_integer_sequence<int, 9>());
 }
 // 残りの段を 1 度に回してよいか。
 static bool fits(int nv, int pad) { return nv <= tile_vec && (!pad || 4 * pad >= nv || nv < 64); }
 // 順変換。last なら残りの段を全部、そうでなければ上の 1 段を回す。
 template <unsigned P> static void down(u32* d, int nv, int pad, bool last) {
  if (pad && 2 * pad == nv && !last) return stage4<P, false, 0, 1>(d, nv, nv);
  if (last || 4 * pad == nv)
   for (int i= pad; i > 0 && i < nv; i+= 2 * pad) std::fill(d + 8 * i, d + 8 * (i + pad), 0);
  last ? tile<P, false, false>(d, nv) : stage4<P, false>(d, nv, nv, 4 * pad < nv ? pad : 0);
 }
 // 逆変換。lazy は、出力を 4P 未満のまま上の段に渡す印。
 template <unsigned P, bool lazy> static void up(u32* d, int nv, int pad, bool last) {
  if (last) tile<P, true, lazy>(d, nv);
  else if (pad && 2 * pad == nv) stage4<P, true, 0, 1, lazy>(d, nv, nv);
  else stage4<P, true, 0, 0, lazy>(d, nv, nv, 4 * pad < nv ? pad : 0);
 }
 // 全部の段を回す。fwd なら a (と、null でなければ b) を順変換で下ろし、区画の葉に着くたびに leaf(先頭の葉, 葉の数) を呼び、inv なら a を逆変換で戻す。zero は順変換の、drop は逆変換の pad。
 template <unsigned P, bool fwd, bool inv, bool lazy= false, class F= no_leaf> static void walk(u32* a, u32* b, int nv, int zero= 0, int drop= 0, const F& leaf= {}, int first= 0) {
  const int h= nv / 4;
  const bool last= fits(nv, zero) && fits(nv, drop);
  for (u32* d : {a, b})
   if (fwd && d) down<P>(d, nv, zero, last);
  if (last) leaf(first, nv);
  else
   for (int t= 0; t < 4; ++t) walk<P, fwd, inv, true>(a + 8 * t * h, b ? b + 8 * t * h : nullptr, h, zero, drop, leaf, first + t * h);
  if constexpr (inv) up<P, lazy>(a, nv, drop, last);
 }
};

// 以下、葉の積。変換は葉 m 個で、葉 first, ..., first + count - 1 を回す。
// dst = a b / m。add なら dst += a b / m。dst は a や b と同じでもよい。
// 窓 [w a | a] を置き、a を 1 つずつ回した列を 8 回の読み出しで作る。
// 窓は 2 回に分けて書き、それをまたいで読むので、x86 では、書き込みがキャッシュに届く前に読むと待たされる。待たないよう、窓は 8 つずつまとめて、1 まとまり先に作る (1 つ先に作る形より、葉の積が 1.4 倍速い)。まとまり 2 つ分の場所を交互に使う。
// a は 2^30 未満なので w a は 1.25P 未満になり、8 項の和に還元で足す分を加えても 2^64 に収まる。
template <unsigned P, bool add> void leaf_mul(u32* dst, const u32* a, const u32* b, int m, int first, int count) {
 const u32* lw= leaf_table<P>(m);
 const factor c= splat<P>(product_scale<P>(m));
 const V pv= vsplat<P>(P), niv= vsplat<P>(mc<P>::ni);
 alignas(64) u32 win[2][8 * 16], ys[2][8 * 8];
 const int end= first + count;
 for (int s= first - 8, next= 0; s < end; s+= 8, next^= 1) {
  u32 *w= win[next], *z= ys[next];
  for (int i= s + 8; i < std::min(end, s + 16); ++i, w+= 16, z+= 8) {
   const V x= vcanon<P>(vload<P>(a + 8 * i));
   vstore<P>(w, vscale<P>(x, splat<P>(lw[i], lw[m + i]))), vstore<P>(w + 8, x), vstore<P>(z, vcanon<P>(vload<P>(b + 8 * i)));
  }
  if (s < first) continue;
  const u32 *x= win[next ^ 1] + 8, *y= ys[next ^ 1];
  for (int i= s; i < std::min(end, s + 8); ++i, x+= 16, y+= 8) {
   // 偶数レーンの積は x を j だけずらした列の偶数レーン、奇数レーンの積は 1 つ前の列の偶数レーンから取る。
   V prev= vload<P>(x), yj= vsplat<P>(y[0]);
   V e= _mm256_mul_epu32(prev, yj), o= _mm256_mul_epu32(_mm256_srli_epi64(prev, 32), yj);
#pragma GCC unroll 8
   for (int j= 1; j < 8; ++j) {
    const V cur= vload<P>(x - j);
    yj= vsplat<P>(y[j]);
    e= _mm256_add_epi64(e, _mm256_mul_epu32(cur, yj)), o= _mm256_add_epi64(o, _mm256_mul_epu32(prev, yj));
    keep_order(e), keep_order(o), prev= cur;
   }
   e= _mm256_add_epi64(e, _mm256_mul_epu32(_mm256_mul_epu32(e, niv), pv));
   o= _mm256_add_epi64(o, _mm256_mul_epu32(_mm256_mul_epu32(o, niv), pv));
   V r= vscale<P>(_mm256_blend_epi32(_mm256_srli_epi64(e, 32), o, 0xAA), c);
   if constexpr (add) r= vlow<P>(vplus<P>(vload<P>(dst + 8 * i), r));
   vstore<P>(dst + 8 * i, r);
  }
 }
}

// 以下、1 点ごとの値まで下ろす変換 (dft と idft)。葉の変換のあとに、葉の中の長さ 8 の DFT を回す。
// 葉 i の評価点は z θ^t (θ は 1 の原始 8 乗根、t = 0, ..., 7) で、z = ω^{rev(i)} (ω は 1 の原始 8 m 乗根)。
// rev(8 q + r) = rev(8 q) + rev(r) なので、表は ω^{rev(r)} の 8 個と、8 個おきの ω^{rev(8 q)} だけにする (Montgomery の表現)。
template <unsigned P> const u32* root_table(int m, bool inv) {
 u32*& tb= tables<P>::root[inv][log2i(m)];
 if (!tb) {
  tb= table_alloc(8 + m / 8);
  std::vector<u32> z(m);
  rev_powers<P>(z.data(), m, unity_root<P>(8 * m, inv));
  for (int r= 0; r < 8; ++r) tb[r]= smont<P>(z[r]);
  for (int q= 0; q < m / 8; ++q) tb[8 + q]= smont<P>(z[8 * q]);
 }
 return tb;
}
// 葉 m 個 (8 の倍数) を 1 点ごとの値にする。inv ならその逆で、1 / (8 m) も掛ける。
template <unsigned P, bool inv> void leaf_dft(u32* d, int m) {
 const u32* t= root_table<P>(m, inv);
 const V th= vsplat<P>(smont<P>(unity_root<P>(8, inv))), im= vsplat<P>(smont<P>(unity_root<P>(4, inv)));
 const factor c= splat<P>(inv_n_scalar<P>(8 * m));
 for (int q= 0; q < m / 8; ++q, d+= 64) {
  // 倍率。1 段目は x^4 ∓ z^4、2 段目は x^2 ∓ z^2 と x^2 ∓ i z^2、3 段目は根 ±z、±i z、±θ z、±i θ z。
  V z[4], y[2], x[8];
  z[0]= vmul<P, true>(vload<P>(t), vsplat<P>(t[8 + q])), z[1]= vmul<P, true>(z[0], im), z[2]= vmul<P, true>(z[0], th), z[3]= vmul<P, true>(z[1], th);
  y[0]= vcanon<P>(vmul<P>(z[0], vcanon<P>(z[0]))), y[1]= vcanon<P>(vmul<P, true>(y[0], im));
  const V s= vcanon<P>(vmul<P>(y[0], y[0]));
#pragma GCC unroll 4
  for (int i= 0; i < 4; ++i) z[i]= vcanon<P>(inv ? vscale<P>(z[i], c) : z[i]);
  // (a, b) -> (a + b w, a - b w) と、その逆の (a + b, (a - b) w)。
  const auto step= [](V& a, V& b, V w) {
   const V e= inv ? b : vmul<P>(b, w), f= vdiff<P>(a, e);
   a= vlow<P>(vplus<P>(a, e)), b= inv ? vmul<P>(f, w) : vlow<P>(f);
  };
#pragma GCC unroll 8
  for (int i= 0; i < 8; ++i) x[i]= vload<P>(d + 8 * i);
  if constexpr (!inv) {
   transpose8<P>(x);
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) step(x[i], x[i + 4], s);
#pragma GCC unroll 4
   for (int i : {0, 1, 4, 5}) step(x[i], x[i + 2], y[i >> 2]);
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) step(x[2 * i], x[2 * i + 1], z[i]);
  } else {
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) step(x[2 * i], x[2 * i + 1], z[i]), x[2 * i]= vscale<P>(x[2 * i], c);
#pragma GCC unroll 4
   for (int i : {0, 1, 4, 5}) step(x[i], x[i + 2], y[i >> 2]);
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) step(x[i], x[i + 4], s);
   transpose8<P>(x);
  }
#pragma GCC unroll 8
  for (int i= 0; i < 8; ++i) vstore<P>(d + 8 * i, x[i]);
 }
}

// 長さ 64 未満の dft と idft。基数 2 で、ひねりは掛け進めて作る。
template <bool inv, unsigned P> void small_dft(ZMod<P>* a, int n) {
 for (int h= inv ? 1 : n / 2; 0 < h && h < n; h= inv ? 2 * h : h / 2) {
  const ZMod<P> r= unity_root<P>(2 * h, inv);
  ZMod<P> w= 1;
  for (int j= 0; j < h; ++j, w*= r)
   for (int i= j; i < n; i+= 2 * h) {
    const ZMod<P> x= a[i], y= inv ? a[i + h] * w : a[i + h];
    a[i]= x + y, a[i + h]= inv ? x - y : (x - y) * w;
   }
 }
 if constexpr (inv)
  for (int i= 0; i < n; ++i) a[i]*= ZMod<P>(inv_n_scalar<P>(n));
}

// 畳み込みの作業の配列。前半を a、後半を b の変換に使う。小さい畳み込みを何度も呼ぶ道具のために残し、どの素数の畳み込みも同じ領域を使う。
// 長さが 2^14 を超えたら最初から 2 MB 取り、huge page に載せる。
inline u32* conv_work(int l) {
 static thread_local abuf w;
 if (w.n < 2 * l) w.assign(l <= (1 << 14) ? 2 * l : std::max(2 * l, 1 << 19));
 return w.p;
}
}  // namespace neo_ntt_avx2_internal

namespace ntt_internal {
static_assert(sizeof(ZMod<998244353>) == 4 && alignof(ZMod<998244353>) == 4, "AVX2 の実装は ZMod を u32 として読む");
// 核の口 (ntt_common.hpp の Kernel) に渡す実装。
struct Avx2 {
 static constexpr int LANES= 8;
 using Stages= neo_ntt_avx2_internal::Stages;
 // 段のひねりと葉の重みの表と、1 の冪根。ntt_double.hpp、ntt_tree.hpp、ntt_graeffe.hpp が使う。
 template <unsigned P> static const u32* stage_table(int L, bool inv) { return neo_ntt_avx2_internal::stage_table<P>(L, inv); }
 template <unsigned P> static const u32* leaf_table(int m) { return neo_ntt_avx2_internal::leaf_table<P>(m); }
 template <unsigned P> static u32 unity_root(int n, bool inv) { return neo_ntt_avx2_internal::unity_root<P>(n, inv); }
 template <unsigned P> static u32* words(ZMod<P>* a) { return reinterpret_cast<u32*>(a); }
 template <unsigned P> static const u32* words(const ZMod<P>* a) { return reinterpret_cast<const u32*>(a); }
 template <unsigned P> static void convolve(const ZMod<P>* a, int n, const ZMod<P>* b, int m, int lo, int hi, int l, ZMod<P>* out) {
  using namespace neo_ntt_avx2_internal;
  u32 *fa= conv_work(l), *fb= a == b && n == m ? nullptr : fa + l;
  const int half= std::max(n, m) <= l / 2 ? l / 2 : 0, top= half ? half : l;  // 後ろ半分が両方とも 0 なら、そこは埋めない
  std::copy(words(a), words(a) + n, fa), std::fill(fa + n, fa + top, 0);
  if (fb) std::copy(words(b), words(b) + m, fb), std::fill(fb + m, fb + top, 0);
  Stages::walk<P, true, true>(fa, fb, l / 8, half / 8, 0, [&](int i, int count) { leaf_mul<P, false>(fa, fa, fb ? fb : fa, l / 8, i, count); });
  std::copy(fa + lo, fa + hi, words(out));
 }
 template <bool inv, unsigned P> static void walk(ZMod<P>* a, int l, int pad) { Stages::walk<P, !inv, inv>(words(a), nullptr, l / 8, inv ? 0 : pad / 8, inv ? pad / 8 : 0); }
 template <bool inv, unsigned P> static void dft(ZMod<P>* a, int n) {
  if (n < 64) return neo_ntt_avx2_internal::small_dft<inv>(a, n);
  if constexpr (!inv) walk<false>(a, n, 0);
  neo_ntt_avx2_internal::leaf_dft<P, inv>(words(a), n / 8);
  if constexpr (inv) walk<true>(a, n, 0);
 }
 template <bool add, unsigned P> static void mul(ZMod<P>* dst, const ZMod<P>* a, const ZMod<P>* b, int l) { neo_ntt_avx2_internal::leaf_mul<P, add>(words(dst), words(a), words(b), l / 8, 0, l / 8); }
 template <bool fwd, unsigned P> static void product(ZMod<P>* dst, const ZMod<P>* const* a, const ZMod<P>* const* b, int terms, int l, int zero, int drop) {
  using namespace neo_ntt_avx2_internal;
  Stages::walk<P, fwd, true>(words(dst), nullptr, l / 8, zero / 8, drop / 8, [&](int i, int count) {
   leaf_mul<P, false>(words(dst), words(a[0]), words(b[0]), l / 8, i, count);
   for (int t= 1; t < terms; ++t) leaf_mul<P, true>(words(dst), words(a[t]), words(b[t]), l / 8, i, count);
  });
 }
};
}  // namespace ntt_internal

#if defined(NEO_NTT_AVX2_PUSHED)
#pragma GCC pop_options
#undef NEO_NTT_AVX2_PUSHED
#endif


struct NttSimd: ntt_internal::Kernel<ntt_internal::Avx2> {};

namespace ntt_internal {
// 既定の核の型 (poly_roots などがテンプレート引数の既定に使う)。ntt_friendly でない法 (ZMod<0>、ZMod<2>) も型だけは引けるようにしておく (使う側が static_ntt_mod で弾く)。
template <unsigned P> struct default_ntt<ZMod<P>> {
 using type= NttSimd;
};
}  // namespace ntt_internal

// 既定の核。ntt_friendly な素数だけを受け持つ (この宣言が無いと、核を include し忘れたときに黙って Naive で動く)。
template <unsigned P> requires ntt_internal::ntt_friendly<P> NttSimd default_kernel(const ZMod<P>*);


using Ntt= NttSimd;

// 合成羃。f(0) = 0、f'(0) != 0 の f に対して、f を k 回合成した f^{<k>} mod x^n を返す。
//   compositional_power(f, k, n): f^{<k>} mod x^n。k は unsigned long long。
// K は法が素数の ZMod で、n は法より小さいこと (fps::pow と compose_inv が K::mod() を読む)。
// 方法は noya2 の解説 https://noya2ruler.github.io/cp-editorials/yukicoder-3885/ の第 4〜7 章。
// f と合成可換な標準形 S を座標 J で作って (f ∘ J = J ∘ S)、f^{<k>} = J ∘ S^{<k>} ∘ J^{-1} で求める。
// 線形化できれば S = ax、g+1 次で止まれば代表元 a(x + cx^{g+1} + beta x^{2g+1}) から
// eta = c x^{g+1}/(1 + c rho x^g)、S = a R_1 (R_t は eta の流れ) を作る。
// J は Newton 法で求め、S^{<k>} = a^k R_k は R_k の満たす FPS 方程式を Newton 法で解いて求める。
// 手間は O(n log^2 n + log k)。核はテンプレート引数 Conv で受け、省くと既定の核になる。
#include <algorithm>
#include <cassert>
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

#include <cassert>
#include <vector>
// 長い累積の積を 4 本の漸化式に分けて同時に回す内部の道具。1 本の漸化式は掛け算が前の掛け算の結果を待つので、階乗の表のような長い列では 2〜3 倍遅い。
// K は可換で、*= と K(1) を持つ型。term(i) は i 番目の項を返す。
//   prefix(out, n, init, term):   out[i] = init term(0) term(1) ... term(i)          (0 <= i < n)
//   suffix(out, n, init, term):   out[i] = init term(n - 1) term(n - 2) ... term(i + 1) (0 <= i < n)
//   product<K>(n, term):          term(0) term(1) ... term(n - 1)
//   factorials(fact, ifact, n):   fact[i] = i!、ifact[i] = 1 / i! (0 <= i < n。n >= 1 で、n は標数以下)
#include <array>
namespace running_product_internal {
template <class K, class F> void prefix(K* out, int n, K init, const F& term) {
 const int L= n / 4;
 std::array<K, 4> acc= {K(1), K(1), K(1), K(1)};  // 区間ごとの積
 for(int t= 0; t < L; ++t)
  for(int j= 0; j < 4; ++j) out[j * L + t]= acc[j]*= term(j * L + t);
 for(int i= 4 * L; i < n; ++i) out[i]= acc[3]*= term(i);
 K pre= init;
 for(int j= 0; j < 4; ++j) {
  for(int i= j * L, r= j == 3 ? n : (j + 1) * L; i < r; ++i) out[i]*= pre;
  pre*= acc[j];
 }
}
template <class K, class F> void suffix(K* out, int n, K init, const F& term) {
 const int L= n / 4;
 std::array<K, 4> acc= {K(1), K(1), K(1), K(1)};
 for(int i= n - 1; i >= 4 * L; --i) out[i]= acc[3], acc[3]*= term(i);
 for(int t= L - 1; t >= 0; --t)
  for(int j= 0; j < 4; ++j) out[j * L + t]= acc[j], acc[j]*= term(j * L + t);
 K post= init;
 for(int j= 3; j >= 0; --j) {
  for(int i= j * L, r= j == 3 ? n : (j + 1) * L; i < r; ++i) out[i]*= post;
  post*= acc[j];
 }
}
template <class K, class F> K product(int n, const F& term) {
 const int L= n / 4;
 std::array<K, 4> acc= {K(1), K(1), K(1), K(1)};
 for(int t= 0; t < L; ++t)
  for(int j= 0; j < 4; ++j) acc[j]*= term(j * L + t);
 for(int i= 4 * L; i < n; ++i) acc[3]*= term(i);
 acc[0]*= acc[1], acc[2]*= acc[3], acc[0]*= acc[2];
 return acc[0];
}
template <class K> void factorials(K* fact, K* ifact, int n) {
 fact[0]= K(1);
 prefix(fact + 1, n - 1, K(1), [](int i) { return K(i + 1); });
 suffix(ifact, n, fact[n - 1].inv(), [](int i) { return K(i); });
}
}  // namespace running_product_internal

// 素数 p を法とする階乗と、その逆元の表。Z は ZMod (法が素数で、0 <= n < p の範囲で使う)。
//   Factorial<Z> f(n);  // 0! から n! までを用意する
//   f.ensure(m);        // 必要になったら m! まで延ばす (延ばした分だけ作る)
//   f.fact(k)、f.finv(k)、f.inv(k)、f.nPr(n, r)、f.nCr(n, r)、f.nHr(n, r)
//
// 表は fac と ifac の 2 本。ifac[n] = fac[n]^{-1} を 1 回の逆元で作り、下向きの掛け算で ifac[0] まで埋める。
// 今の Library の FactorialPrecalculation は iv、fct、fiv の 3 本を持ち、fiv を 1 つずつ inv(k) を掛けて作る。
// 2 本にするとメモリが 3 分の 2 になり、fiv の作り方も掛け算だけになる (n = 10^7 で 150 MB が 80 MB)。
// n >= p ではファクトリオドが 0 になるので、nCr は Lucas の定理が要る。この表は n < p のときだけ正しい。
template <class Z> struct Factorial {
 std::vector<Z, alloc_internal::AllocNoInit<Z>> fac_, ifac_;  // 大きい表は huge page に置き、0 埋めもしない
 int n_= -1;
 [[gnu::always_inline]] void ensure(int n) {
  assert(0 <= n);
  if(n > n_) extend(n);
 }
 // n_ < n の分を作る。階乗も逆階乗も、掛け算の列は 4 本に分けて回す (running_product.hpp)。
 [[gnu::noinline]] void extend(int n) {
  assert((unsigned)n < Z::mod());
  fac_.resize(n + 1), ifac_.resize(n + 1);
  if(n_ < 0) fac_[0]= ifac_[0]= Z(1), n_= 0;
  const int from= n_ + 1;
  const auto term= [from](int t) { return Z(from + t); };
  running_product_internal::prefix(fac_.data() + from, n - n_, fac_[n_], term);
  running_product_internal::suffix(ifac_.data() + from, n - n_, fac_[n].inv(), term);
  n_= n;
 }
 explicit Factorial(int n= 0) { ensure(n); }
 // 0 <= n
 [[gnu::always_inline]] Z fact(int n) { return ensure(n), fac_[n]; }
 [[gnu::always_inline]] Z finv(int n) { return ensure(n), ifac_[n]; }
 // 1 <= n
 [[gnu::always_inline]] Z inv(int n) { return ensure(n), fac_[n - 1] * ifac_[n]; }
 // nPr = n! / (n - r)!
 [[gnu::always_inline]] Z nPr(int n, int r) {
  return r < 0 || n < r ? Z(0) : (ensure(n), fac_[n] * ifac_[n - r]);
 }
 // nCr。n < p のときだけ正しい。
 [[gnu::always_inline]] Z nCr(int n, int r) {
  return r < 0 || n < r ? Z(0) : (ensure(n), fac_[n] * ifac_[r] * ifac_[n - r]);
 }
 // nHr = nCr(n + r - 1, r) で、[x^r] (1 - x)^{-n}
 [[gnu::always_inline]] Z nHr(int n, int r) {
  return !r ? Z(1) : nCr(n + r - 1, r);
 }
};

// 合成と、その転置 (power projection)。g の定数項は 0 であること。どちらも O(M(n) log n) (M は畳み込みの手間)。
//   compose(f, g, n): f(g(x)) = Σ_k f_k g(x)^k の先頭 n 項。
//   power_projection(g, w, len): Σ_i w_i [x^i] g(x)^k を、k = 0, ..., len - 1 について求める。
// 方法は Kinoshita–Li。power projection の答えは [x^{n-1}] P(x) / (1 - y g(x)) の y^k の係数で、P(x) = Σ_i w_i x^{n-1-i} とする。
// 分母 Q と分子 P に Q(-x, y) を掛けると、分母は x^2 の式になり、分子は次数の偶奇が n - 1 と同じ項だけが効く。
//   Q'(x^2, y) = Q(x, y) Q(-x, y)、x^par P'(x^2, y) = P(x, y) Q(-x, y) の偶奇が par の項
// と x の幅を半分にし、y の次数を倍にする段を、x の幅が 1 になるまで繰り返す。g(0) = 0 なので、残る分母は 1 になる。
// 合成は、この段を逆順に転置したもの。P を x と y の両方について逆順に持つと、段の転置は「x を x^2 に広げ、Q(-x, y) を掛け、y の上半分を取る」になる。
// 2 変数の多項式は、x の幅を h、y を上の桁として、添字 2 h y + x の 1 本の配列に並べる。幅の倍だけ空けるので、積の x が次の行にはみ出さない。
#include <algorithm>
#include <cassert>
#include <vector>
// 合成 (compose.hpp) の段の計算。分母と分子の x の幅を半分にしていく descend と、その転置の ascend がある。
// 1 段は、変換、a(x) b(-x) の形の積 (ntt_graeffe.hpp)、逆変換と、x の幅の切り詰めからなる。AVX2 の核では、積の変換から次の段の変換を直に作り、段の間で係数に戻さない (ntt_avx2_compose.hpp)。
// 2 変数の多項式は、幅 h の行を 2 h ごとに置いて 1 本に並べる。行と行の間の使わない所は、中身が何でもよい。
#include <algorithm>
// a(x) b(-x) の形の積を、変換のまま取る関数。単独の NTT の核 (ntt_common.hpp の Kernel) に足すもので、核の変換を外から使うので、どちらの核でも同じ口になる。
// 線形漸化式の第 k 項 (linear_recurrence.hpp)、多項式の根 (poly_roots.hpp)、合成 (compose.hpp) が使う。核に入れないのは、使わない道具の、1 ファイルに展開した大きさを増やさないため。
#include <cassert>
#include <vector>

// AVX2 の実装は別のファイルに置き、スカラーの核を先に選んだときは読まない (提出用の展開で、使わない分を外せるように)。
template <class Impl> struct NttGraeffeAvx2;
#if NEO_NTT_KERNEL != NEO_NTT_KERNEL_SCALAR
// a(x) b(-x) の形の積 (ntt_graeffe.hpp) の AVX2 の実装。Impl は核の中身で、長さは葉 (8 語のベクトル) の数で受ける。

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3,unroll-loops")
#endif

namespace ntt_graeffe_internal {
using namespace neo_ntt_avx2_internal;
// P - x。x <= P。
template <unsigned P> V vneg(V x) { return _mm256_sub_epi32(vsplat<P>(P), x); }
// 定数倍の -c。(P - w) 2^32 / P は整数にならないので、切り捨てた商は 2^32 - 1 - q になる。c.w は 0 でないこと。
template <unsigned P> factor vneg(const factor& c) { return {vneg<P>(c.w), _mm256_xor_si256(c.q, _mm256_set1_epi32(-1))}; }
// 積の和。偶数レーンと奇数レーンを別の 64 bit に貯める。
template <unsigned P> struct sum64 {
 V e= _mm256_setzero_si256(), o= _mm256_setzero_si256();
 void add(V x, V y, bool twice= false) {
  V p= _mm256_mul_epu32(x, y), q= _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32));
  if (twice) p= _mm256_add_epi64(p, p), q= _mm256_add_epi64(q, q);
  e= _mm256_add_epi64(e, p), o= _mm256_add_epi64(o, q), keep_order(e), keep_order(o);
 }
 // R で割る。和は 8 P^2 以下で、結果は 2P 未満。
 V reduce() const {
  const V pv= vsplat<P>(P), niv= vsplat<P>(mc<P>::ni);
  const V p= _mm256_add_epi64(e, _mm256_mul_epu32(_mm256_mul_epu32(e, niv), pv)), q= _mm256_add_epi64(o, _mm256_mul_epu32(_mm256_mul_epu32(o, niv), pv));
  return vlow<P>(_mm256_blend_epi32(_mm256_srli_epi64(p, 32), q, 0xAA));
 }
};
}  // namespace ntt_graeffe_internal

template <class Impl> struct NttGraeffeAvx2 {
 using V= neo_ntt_avx2_internal::V;
 using u32= unsigned;
 using u64= unsigned long long;
 // 以下、a(x) b(-x) の形の積。葉は x^8 - w の余りなので、x を -x に替えても同じ葉に収まる。
 // 葉 2 k と 2 k + 1 の重みは w と -w なので、この 2 つを対にする。x^2 = u の多項式としては u^4 - w と u^4 + w の余りで、2 つを合わせると、長さ半分の変換の葉 k (u^8 - w^2) になる。
 // 対 8 つごとに [w | 商 | s / w | 商] の 32 個。s = product_scale(m)。
 template <unsigned P> static const u32* pair_table(int m) {
  using namespace ntt_graeffe_internal;
  static thread_local u32* table[26]= {};
  u32*& tb= table[__builtin_ctz(unsigned(m))];
  if (!tb) {
   tb= table_alloc(2 * m);
   const u32* w= Impl::template leaf_table<P>(m);
   for (int k= 0; k < m / 2; k+= 8) {
    u32* t= tb + 4 * k;
    u64 pre[9]= {1};
    for (int i= 0; i < 8; ++i) t[i]= w[2 * (k + i)], pre[i + 1]= pre[i] * t[i] % P;
    u64 inv= u64(spow<P>(u32(pre[8]), P - 2)) * product_scale<P>(m) % P;
    for (int i= 8; i--;) t[16 + i]= u32(inv * pre[i] % P), inv= inv * t[i] % P;
    table_quot<P>(t + 8, t, 8), table_quot<P>(t + 24, t + 16, 8);
   }
  }
  return tb;
 }
 // 対 k, ..., k + 7 の片側を読み、r[j] のレーン i を、i 番目の葉の x^j の係数にする。値は P 未満。
 // flip なら x を -x に替える。
 template <unsigned P, bool flip> static void load_pairs(const u32* d, int k, int side, V* r) {
  using namespace ntt_graeffe_internal;
#pragma GCC unroll 8
  for (int i= 0; i < 8; ++i) r[i]= vcanon<P>(vload<P>(d + 8 * (2 * (k + i) + side)));
  transpose8<P>(r);
  if constexpr (flip)
#pragma GCC unroll 4
   for (int j= 1; j < 8; j+= 2) r[j]= vneg<P>(r[j]);
 }
 // dst(x^2) x^par = a(x) b(-x) の、次数の偶奇が par の部分。a と b は葉 m 個、dst は葉 m / 2 個で、dst は a や b と同じでもよい。
 // dst の葉 first, ..., first + count - 1 を求める。square は a = b の印で、対称な項をまとめる。
 template <unsigned P, int par, bool square> static void graeffe(u32* dst, const u32* a, const u32* b, int m, int first, int count, int base= 0) {
  using namespace ntt_graeffe_internal;
  const factor s= splat<P>(product_scale<P>(m));
  for (int k= first; k < first + count; k+= 8) {
   const u32* t= pair_table<P>(m) + 4 * k;
   const factor w= {vload<P>(t), vload<P>(t + 8)}, c= {vload<P>(t + 16), vload<P>(t + 24)};
   V v[2][4];
   for (int side= 0; side < 2; ++side) {
    const factor sw= side ? vneg<P>(w) : w;
    V x[8], y[8], wy[8];
    load_pairs<P, false>(a, k - base / 2, side, x);
    load_pairs<P, true>(b, k - base / 2, side, y);
#pragma GCC unroll 8
    for (int j= square ? 4 : 1 + par; j < 8; ++j) wy[j]= vcanon<P>(vscale<P, true>(y[j], sw));
#pragma GCC unroll 4
    for (int r= 0; r < 4; ++r) {
     const int d= 2 * r + par;
     sum64<P> z;
#pragma GCC unroll 8
     for (int i= 0; i < 8; ++i) {
      const int j= (d - i) & 7;
      if (!square || i <= j) z.add(x[i], i <= d ? y[j] : wy[j], square && i < j);
     }
     v[side][r]= z.reduce();
    }
   }
   V r[8];
#pragma GCC unroll 4
   for (int i= 0; i < 4; ++i) r[i]= vscale<P>(vplus<P>(v[0][i], v[1][i]), s), r[i + 4]= vscale<P, true>(vdiff<P>(v[0][i], v[1][i]), c);
   transpose8<P>(r);
#pragma GCC unroll 8
   for (int i= 0; i < 8; ++i) vstore<P>(dst + 8 * (k + i), r[i]);
  }
 }
 // dst(x) = p(x^2) q(-x)。p は葉 m / 2 個、q と dst は葉 m 個で、dst は q と同じでもよい。p の葉 first, ..., first + count - 1 の分を求める。
 template <unsigned P> static void graeffe_up(u32* dst, const u32* p, const u32* q, int m, int first, int count, int base= 0) {
  using namespace ntt_graeffe_internal;
  const factor s= splat<P>(product_scale<P>(m));
  for (int k= first; k < first + count; k+= 8) {
   const u32* t= pair_table<P>(m) + 4 * k;
   const factor w= {vload<P>(t), vload<P>(t + 8)};
   // p の葉は u^8 - w^2 の余りなので、u^4 = ±w を入れて 4 次に下げる。
   V f[8];
#pragma GCC unroll 8
   for (int i= 0; i < 8; ++i) f[i]= vload<P>(p + 8 * (k - base + i));
   transpose8<P>(f);
#pragma GCC unroll 4
   for (int i= 4; i < 8; ++i) f[i]= vscale<P, true>(f[i], w);
   for (int side= 0; side < 2; ++side) {
    const factor sw= side ? vneg<P>(w) : w;
    V x[4], wx[4], y[8], r[8];
    load_pairs<P, true>(q, k, side, y);
#pragma GCC unroll 4
    for (int i= 0; i < 4; ++i) {
     x[i]= vcanon<P>(vscale<P>(side ? vdiff<P>(f[i], f[i + 4]) : vplus<P>(f[i], f[i + 4]), s));
     wx[i]= vcanon<P>(vscale<P, true>(x[i], sw));
    }
#pragma GCC unroll 8
    for (int d= 0; d < 8; ++d) {
     sum64<P> z;
#pragma GCC unroll 4
     for (int i= 0; i < 4; ++i) z.add(2 * i <= d ? x[i] : wx[i], y[(d - 2 * i) & 7]);
     r[d]= z.reduce();
    }
    transpose8<P>(r);
#pragma GCC unroll 8
    for (int i= 0; i < 8; ++i) vstore<P>(dst + 8 * (2 * (k + i) + side), r[i]);
   }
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

template <class Kern> struct NttGraeffe {
 using Impl= typename Kern::impl;
 static constexpr int LANES= Kern::LANES;
 // a(x) b(-x) から次数の偶奇が par の項だけを取り、x^par で割って x^2 を x に替えたもの。a と b は長さ l、dst は長さ l / 2 の変換で、dst は a や b と同じでもよい。
 template <int par, unsigned P> static void graeffe(ZMod<P>* dst, const ZMod<P>* a, const ZMod<P>* b, int l) {
  check<P>(l);
  if constexpr (LANES == 8) {
   if (par == 0 && a == b) NttGraeffeAvx2<Impl>::template graeffe<P, 0, true>(Impl::words(dst), Impl::words(a), Impl::words(a), l / 8, 0, l / 16);
   else NttGraeffeAvx2<Impl>::template graeffe<P, par, false>(Impl::words(dst), Impl::words(a), Impl::words(b), l / 8, 0, l / 16);
  } else {
   // 1 / (2 z)。z は対の評価点で、偶数次だけのときは 1 / 2。どちらも、積の結果に掛ける 1 / (l / 2) を込めておく。
   static thread_local std::vector<ZMod<P>> table[30];
   auto& t= table[__builtin_ctz(unsigned(l))];
   const ZMod<P> half= ZMod<P>(l).inv();
   if (par && t.empty()) {
    t.assign(l / 2, half);
    for (int n= 1; n < l / 2; n*= 2) {
     const auto w= ntt_internal::pow_mod(Impl::template unity_root<P>(l, true), l / (4 * n)).fixed();
     for (int i= n; i < 2 * n; ++i) t[i]= t[i - n] * w;
    }
   }
   for (int k= 0; k < l / 2; ++k) {
    const ZMod<P> x= a[2 * k] * b[2 * k + 1], y= a[2 * k + 1] * b[2 * k];
    dst[k]= par ? (x - y) * t[k] : (x + y) * half;
   }
  }
 }
 // dst(x) = p(x^2) q(-x)。p は長さ l / 2、q と dst は長さ l の変換で、dst は q と同じでもよい。
 template <unsigned P> static void graeffe_up(ZMod<P>* dst, const ZMod<P>* p, const ZMod<P>* q, int l) {
  check<P>(l);
  if constexpr (LANES == 8) NttGraeffeAvx2<Impl>::template graeffe_up<P>(Impl::words(dst), Impl::words(p), Impl::words(q), l / 8, 0, l / 16);
  else {
   const auto c= ZMod<P>(l).inv().fixed();
   for (int k= 0; k < l / 2; ++k) {
    const ZMod<P> x= q[2 * k], y= q[2 * k + 1], r= p[k] * c;
    dst[2 * k]= r * y, dst[2 * k + 1]= r * x;
   }
  }
 }
private:
 // l は 2 の冪で、128 以上、P - 1 を割る。
 template <unsigned P> static void check([[maybe_unused]] int l) { assert(l >= 128 && (l & (l - 1)) == 0 && (P - 1) % unsigned(l) == 0); }
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif


// AVX2 の実装は別のファイルに置き、スカラーの核を先に選んだときは読まない (提出用の展開で、使わない分を外せるように)。
template <class Impl, unsigned P> struct NttLevels;
#if NEO_NTT_KERNEL != NEO_NTT_KERNEL_SCALAR
// 合成の段の計算 (ntt_compose.hpp) の AVX2 の実装。Impl は核の中身で、長さは葉 (8 語のベクトル) の数で受ける。
#include <algorithm>

// 段をまたいで変換を引き継ぐ計算。合成とその転置の段では、1 段の積を係数に戻し、x の幅を半分に切り詰めて、また変換する。この 3 つをまとめて、変換の計算の一部を省く。
// 長さ 8 N の変換の前半 (葉 0, ..., N / 2 - 1) を、B 本ずつの区画 J = N / (2 B) 個とみる。区画は、y の評価点を 1 つ決めたときの、x の多項式 (次数 8 B 未満) の変換になっている。
// 切り詰めは x だけの話なので、区画ごとに係数へ戻し、後ろ半分を捨てて進めれば、y については何もしなくてよい。y^J = 1 の点と y^J = -1 の点を行き来する分だけ、y の段を回す。
// そのための係数は、区画の前半だけを詰めて c に持つ (N / 4 本)。
template <class Impl, unsigned P> struct NttLevels {
 using V= neo_ntt_avx2_internal::V;
 using u32= unsigned;
 using factor= neo_ntt_avx2_internal::factor;
 using Pair= NttGraeffeAvx2<Impl>;
 using Stages= typename Impl::Stages;
 static constexpr int PIECE= 64;  // 小さい区画の段を 1 度に回す本数
 // down では、k = 0 が分母、k = 1 が分子 (無ければ null)。v は積の葉 (N / 2 本)、c は詰めた係数、s は区画を広げる作業場 (N / 8 本)。keep は、分母の変換を残す場所 (N 本。残さないなら null)。
 // up では、v[0] が積の葉 (N 本)、keep が次の段の分母の変換。
 u32 *v[2], *c[2], *s[2], *keep;
 int N, B, J;

 static V load(const u32* p) { return neo_ntt_avx2_internal::vload<P>(p); }
 static void store(u32* p, V x) { neo_ntt_avx2_internal::vstore<P>(p, x); }
 static V low(V x) { return neo_ntt_avx2_internal::vlow<P>(x); }
 static V plus(V x, V y) { return neo_ntt_avx2_internal::vplus<P>(x, y); }
 static V diff(V x, V y) { return neo_ntt_avx2_internal::vdiff<P>(x, y); }
 static V times(V x, const factor& f) { return neo_ntt_avx2_internal::vscale<P>(x, f); }
 static factor constant(u32 w) { return neo_ntt_avx2_internal::splat<P>(w); }
 static factor quarter(bool inv) { return constant(Impl::template unity_root<P>(4, inv)); }
 static const u32* table(int L, bool inv) { return Impl::template stage_table<P>(L, inv); }
 // 段のひねりの表 t (4 分の 1 が h 本) の、k 番目 (1, 2, 3) の i 個目。
 static factor twist(const u32* t, int h, int k, int i) { return neo_ntt_avx2_internal::splat<P>(t[(k - 1) * h + i], t[(k + 2) * h + i]); }

 // d の nv 本の、長さ h 以下の段。
 template <bool inv> static void inner(u32* d, int nv, int h) {
  if (h == 1) return;
  if (h > PIECE) {
   for (int b= 0; b < nv; b+= h) Stages::template walk<P, !inv, inv, true>(d + 8 * b, nullptr, h);
   return;
  }
  for (int b= 0; b < nv; b+= PIECE)
   [&]<int... e>(std::integer_sequence<int, e...>) { ((h == 2 << e ? Stages::template stages<P, inv, true, PIECE, (2 << e)>(d + 8 * b) : void()), ...); }(std::make_integer_sequence<int, 6>());
 }
 // 区画の nv 本分の計算。IN なら、src を係数の前半へ戻す。OUT なら、係数の前半を進めて dst に置く (両方なら、間で J 倍する)。
 // MODE は c の使い方。0 は c から係数を読み、1 は戻した係数を c に写し、2 は戻した係数 (J 倍したもの) から c を引く。
 template <bool IN, bool OUT, int MODE> void blocks(u32* dst, u32* src, u32* e, int nv) const {
  const int h= B / 4;
  const u32 *ti= h > 1 ? table(B, true) : nullptr, *tf= h > 1 ? table(B, false) : nullptr;
  const factor ii= quarter(true), im= quarter(false), k= constant(u32(J));
  if constexpr (IN) inner<true>(src, nv, h);
  for (int b= 0; b < nv; b+= B, e+= 4 * B)
   for (int j= 0; j < h; ++j) {
    const auto tw= [&](V x, const u32* t, int q) { return h > 1 ? times(x, twist(t, h, q, j)) : low(x); };
    u32 *x0= e + 8 * j, *z0= x0 + 8 * h;
    V x, z;
    if constexpr (IN) {
     const u32 *p0= src + 8 * (b + j), *p1= p0 + 8 * h, *p2= p1 + 8 * h, *p3= p2 + 8 * h;
     const V y0= low(load(p0)), y1= tw(load(p1), ti, 1), y2= tw(load(p2), ti, 2), y3= tw(load(p3), ti, 3);
     x= low(plus(low(plus(y0, y1)), low(plus(y2, y3)))), z= low(plus(low(diff(y0, y1)), times(diff(y2, y3), ii)));
    } else x= load(x0), z= load(z0);
    if constexpr (MODE == 1) store(x0, x), store(z0, z);
    if constexpr (IN && OUT) x= times(x, k), z= times(z, k);
    if constexpr (MODE == 2) x= low(diff(x, load(x0))), z= low(diff(z, load(z0)));
    if constexpr (OUT) {
     u32 *p0= dst + 8 * (b + j), *p1= p0 + 8 * h, *p2= p1 + 8 * h, *p3= p2 + 8 * h;
     const V f= times(z, im);
     store(p0, low(plus(x, z))), store(p1, tw(diff(x, z), tf, 1)), store(p2, tw(plus(x, f), tf, 2)), store(p3, tw(diff(x, f), tf, 3));
    }
   }
  if constexpr (OUT) inner<false>(dst, nv, h);
 }
 // e の行 rows 本 (B / 2 本ずつ) の節の、y の段 (基数 4 か 2)。ひねりは、詰める前の添字 r B + j で引く。
 template <bool inv> void rows4(u32* e, int rows) const {
  const int R= rows / 4, w= B / 2, h= R * B, d= 8 * R * w;
  const u32* t= table(4 * h, inv);
  const factor im= quarter(inv);
  for (int r= 0; r < R; ++r)
   for (int j= 0; j < w; ++j) {
    u32 *p0= e + 8 * (r * w + j), *p1= p0 + d, *p2= p1 + d, *p3= p2 + d;
    const int i= r * B + j;
    const V u0= load(p0), u1= load(p1), u2= load(p2), u3= load(p3);
    if constexpr (inv) {
     const V y1= times(u1, twist(t, h, 1, i)), y2= times(u2, twist(t, h, 2, i)), y3= times(u3, twist(t, h, 3, i));
     const V a= low(plus(u0, y1)), b= low(diff(u0, y1)), g= low(plus(y2, y3)), f= times(diff(y2, y3), im);
     store(p0, low(plus(a, g))), store(p1, low(plus(b, f))), store(p2, low(diff(a, g))), store(p3, low(diff(b, f)));
    } else {
     const V a= low(plus(u0, u2)), b= low(diff(u0, u2)), g= low(plus(u1, u3)), f= times(diff(u1, u3), im);
     store(p0, low(plus(a, g))), store(p1, times(diff(a, g), twist(t, h, 1, i))), store(p2, times(plus(b, f), twist(t, h, 2, i))), store(p3, times(diff(b, f), twist(t, h, 3, i)));
    }
   }
 }
 template <bool inv> void rows2(u32* e) const {
  const int w= B / 2;
  const u32* t= table(4 * B, inv);  // 先頭の B 個が、1 の原始 2 B 乗根の冪
  for (int j= 0; j < w; ++j) {
   u32 *p0= e + 8 * j, *p1= p0 + 8 * w;
   const factor f= twist(t, B, 1, j);
   const V u= load(p0), x= load(p1), y= inv ? times(x, f) : x;
   store(p0, low(plus(u, y))), store(p1, inv ? low(diff(u, y)) : times(diff(u, y), f));
  }
 }
 // 行 total 本の中の、行 rows 本以下の y の段を全部回す。
 template <bool inv> void rows_all(u32* e, int total, int rows) const {
  if (rows == 1) return;
  if constexpr (inv) rows_all<inv>(e, total, rows == 2 ? 1 : rows / 4);
  for (int r= 0; r < total; r+= rows) rows == 2 ? rows2<inv>(e + 4 * B * r) : rows4<inv>(e + 4 * B * r, rows);
  if constexpr (!inv) rows_all<inv>(e, total, rows == 2 ? 1 : rows / 4);
 }
 // y^J = 1 と y^J = -1 の間を移る、いちばん上の段。back なら、y^J = -1 の点の側 (葉 N / 2, ..., N - 1) の節から y^J = 1 の側へ、そうでなければその逆へ移る。
 // fix は分母の印。行 J の係数が行 0 に巻き付いていて、行 0 のもとの値は 1 と分かっているので、行 0 を 2 - 行 0 に替えると、y^J = -1 の側の巻き付き方になる。
 // ひねりの表は、どちらの段も、大きさが 2 の冪の間隔で何本も並べて読む。1 つのループで両方を読むと、キャッシュの同じ組に集まって追い出し合うので、短く区切って 2 つのループに分ける。
 template <bool back> void top(u32* e, bool fix= false) const {
  const int R= J / 4, w= B / 2, d= 8 * R * w, h= N / 8;
  const u32 *t1= table(N / 2, !back), *t2= table(N, back);
  const factor im= quarter(back), ii= quarter(!back);
  for (int r= 0; r < R; ++r)
   for (int s= 0; s < w; s+= 32) {
    const int end= std::min(w, s + 32);
    u32* const a0= e + 8 * r * w;
    const auto near= [&] {  // 長さ N / 2 の段
     for (int j= s; j < end; ++j) {
      u32 *p0= a0 + 8 * j, *p1= p0 + d, *p2= p1 + d, *p3= p2 + d;
      const int i= r * B + j;
      const V u0= load(p0), u1= load(p1), u2= load(p2), u3= load(p3);
      if constexpr (!back) {
       const V y1= times(u1, twist(t1, h, 1, i)), y2= times(u2, twist(t1, h, 2, i)), y3= times(u3, twist(t1, h, 3, i));
       const V a= low(plus(u0, y1)), b= low(diff(u0, y1)), g= low(plus(y2, y3)), f= times(diff(y2, y3), ii);
       store(p0, low(plus(a, g))), store(p1, low(plus(b, f))), store(p2, low(diff(a, g))), store(p3, low(diff(b, f)));
      } else {
       const V a= low(plus(u0, u2)), b= low(diff(u0, u2)), g= low(plus(u1, u3)), f= times(diff(u1, u3), ii);
       store(p0, low(plus(a, g))), store(p1, times(diff(a, g), twist(t1, h, 1, i))), store(p2, times(plus(b, f), twist(t1, h, 2, i))), store(p3, times(diff(b, f), twist(t1, h, 3, i)));
      }
     }
    };
    const auto far= [&] {  // 長さ N の段の、葉 N / 2 から先の節につながる半分
     for (int j= s; j < end; ++j)
      for (int q= 0; q < 2; ++q) {
       u32 *p0= a0 + 8 * j + q * d, *p2= p0 + 2 * d;
       const int i= r * B + j + q * h;
       const factor f2= twist(t2, 2 * h, 2, i), f3= twist(t2, 2 * h, 3, i);
       if constexpr (!back) {
        const V x= load(p0), z= times(load(p2), im);
        store(p0, times(plus(x, z), f2)), store(p2, times(diff(x, z), f3));
       } else {
        const V x= times(load(p0), f2), z= times(load(p2), f3);
        store(p0, low(plus(x, z))), store(p2, times(diff(x, z), im));
       }
      }
    };
    if constexpr (back) far();
    near();
    if (fix && r == 0)
     for (int j= s; j < end; ++j) store(a0 + 8 * j, low(diff(j ? _mm256_setzero_si256() : _mm256_setr_epi32(2, 0, 0, 0, 0, 0, 0, 0), load(a0 + 8 * j))));
    if constexpr (!back) far();
   }
 }
 // 節を、それ以上分けずに片付けるか。
 bool small(int nv) const { return nv / 4 < std::max(B, PIECE); }

 // down：積の葉 v を、x の幅を半分にした次の段の、積の葉に替える。
 // 次の段の分母 q と分子 p の変換の、葉 first, ..., first + nv - 1 から、次の積の葉を作る。q と p の先頭は葉 base。
 void products(const u32* q, const u32* p, int first, int nv, int base) const {
  if (v[1]) Pair::template graeffe<P, 1, false>(v[1], p, q, N, first / 2, nv / 2, base);
  Pair::template graeffe<P, 0, true>(v[0], q, q, N, first / 2, nv / 2, base);
 }
 void down_lower(int first, int nv) const {
  if (small(nv)) {
   u32* const q= (keep ? keep : v[0]) + 8 * first;
   for (int k : {1, 0})
    if (v[k]) blocks<true, true, 1>(k ? v[1] + 8 * first : q, v[k] + 8 * first, c[k] + 4 * first, nv), rows_all<true>(c[k] + 4 * first, nv / B, nv / B);
   return products(q, v[1] ? v[1] + 8 * first : nullptr, first, nv, first);
  }
  for (int t= 0; t < 4; ++t) down_lower(first + t * nv / 4, nv / 4);
  for (int k : {1, 0})
   if (v[k]) rows4<true>(c[k] + 4 * first, nv / B);
 }
 void down_upper(int first, int nv) const {
  if (small(nv)) {
   u32* const q= keep ? keep + 8 * (N / 2 + first) : s[0];
   for (int k : {1, 0})
    if (v[k]) rows_all<false>(c[k] + 4 * first, nv / B, nv / B), blocks<false, true, 0>(k ? s[1] : q, nullptr, c[k] + 4 * first, nv);
   return products(q, s[1], N / 2 + first, nv, N / 2 + first);
  }
  for (int k : {1, 0})
   if (v[k]) rows4<false>(c[k] + 4 * first, nv / B);
  for (int t= 0; t < 4; ++t) down_upper(first + t * nv / 4, nv / 4);
 }
 void down() const {
  for (int t= 0; t < 4; ++t) down_lower(t * N / 8, N / 8);
  for (int k : {1, 0})
   if (v[k]) top<false>(c[k], k == 0);
  for (int t= 0; t < 2; ++t) down_upper(t * N / 4, N / 4);
 }

 // up：down の転置。a(x, y) = v の積のうち、y の次数が J 以上の行で、x の幅が 4 B までの所を取り出し、次の段の変換と、分母 keep との積にする。
 // y^J 以上の行は、y^J = 1 での余りと y^J = -1 での余りの差の半分。
 void up_upper(int first, int nv) const {
  if (small(nv)) return blocks<true, false, 1>(nullptr, v[0] + 8 * (N / 2 + first), c[0] + 4 * first, nv), rows_all<true>(c[0] + 4 * first, nv / B, nv / B);
  for (int t= 0; t < 4; ++t) up_upper(first + t * nv / 4, nv / 4);
  rows4<true>(c[0] + 4 * first, nv / B);
 }
 // 積は葉 2 first から先に置くので、後ろの節から順に回せば、まだ読んでいない葉を壊さない。
 void up_lower(int first, int nv) const {
  if (small(nv)) {
   rows_all<false>(c[0] + 4 * first, nv / B, nv / B), blocks<true, true, 2>(s[0], v[0] + 8 * first, c[0] + 4 * first, nv);
   return Pair::template graeffe_up<P>(v[0], s[0], keep, N, first, nv, first);
  }
  rows4<false>(c[0] + 4 * first, nv / B);
  for (int t= 4; t--;) up_lower(first + t * nv / 4, nv / 4);
 }
 void up() const {
  for (int t= 0; t < 2; ++t) up_upper(t * N / 4, N / 4);
  top<true>(c[0]);
  for (int t= 4; t--;) up_lower(t * N / 8, N / 8);
 }
};

#endif

template <class Kern> struct NttCompose {
 using Impl= typename Kern::impl;
 using Pair= NttGraeffe<Kern>;
 // l は 128 以上の 2 の冪で、P - 1 を割る。h と bottom は 2 の冪で、bottom < h <= l / 4。
 // 幅 h の分母 q と分子 p (長さ l の係数。p は null でもよい) から、幅 bottom の分母と分子 (長さ l / 2) を作る。1 段ごとに、分母は q(x) q(-x) の偶数次、分子は p(x) q(-x) の奇数次の項になり、x の幅は半分、y の次数は倍になる。
 // 分母の行 0 (y^0 の係数) は 1 であること。y の最高次の行は、巻き付いて行 0 に重なるので、そこから分ける。
 // out を渡すと、分母の変換を段ごとに q, q + l, q + 2 l, ... に残し、最後の分母は out に置く。渡さなければ q に置き、変換は残らない。work は l 個の作業場。
 template <unsigned P> static void descend(ZMod<P>* q, ZMod<P>* p, int l, int h, int bottom, ZMod<P>* work, ZMod<P>* out= nullptr) {
  const auto finish= [&](ZMod<P>* v, int w) {
   for (ZMod<P>* a : {p, v})
    if (a) Kern::inverse(a, l / 2, w);
   if (p) std::fill(p + l / 2, p + l / 2 + w, ZMod<P>());
   std::copy(v, v + w, v + l / 2), v[l / 2]-= ZMod<P>(1), std::fill(v, v + w, ZMod<P>()), v[0]= ZMod<P>(1);
  };
  if constexpr (Kern::LANES == 8)
   if (chained(l, h, bottom)) {
    const int N= l / 8;
    ZMod<P>* const v= out ? out : q;
    unsigned* const w= Impl::words(work);
    multiply(v, q, l, h, p);
    for (int B= h / 8; 4 * B > bottom; B/= 2) NttLevels<Impl, P>{{Impl::words(v), p ? Impl::words(p) : nullptr}, {w, w + 2 * N}, {w + 4 * N, w + 6 * N}, out ? Impl::words(q+= l) : nullptr, N, B, N / (2 * B)}.down();
    return finish(v, bottom);
   }
  for (; h > bottom; h/= 2) {
   ZMod<P>* const v= !out ? q : h / 2 > bottom ? q + l : out;
   multiply(v, q, l, h, p), finish(v, h / 2);
   if (out) q+= l;
  }
 }
 // descend の転置。幅 bottom の P (長さ l / 2 の係数) から、1 段ごとに P(x^2, y) q(-x, y) の y の上半分を取り、幅 h の P を作って、その場所を返す。
 // q は、descend が残した分母の変換の、幅 h の段のもの。a と work は l 個ずつの領域で、P は a の先頭に置いて渡す。戻るとき、work は空いている方の領域の先頭になる。
 template <unsigned P> static ZMod<P>* ascend(ZMod<P>* a, ZMod<P>*& work, const ZMod<P>* q, int l, int h, int bottom) {
  const auto level= [&](int w) { return q + std::size_t(l) * __builtin_ctz(unsigned(h / w)); };
  const auto multiply_up= [&](ZMod<P>* dst, ZMod<P>* p, int w) { clear(p, l / 2, w / 2), Kern::forward(p, l / 2, w / 2), Pair::graeffe_up(dst, p, level(w), l); };
  ZMod<P>* p= a;
  int w= 2 * bottom;
  if constexpr (Kern::LANES == 8)
   if (chained(l, h, bottom)) {
    const int N= l / 8;
    multiply_up(work, a, w);
    for (int B= w / 4; w < h; B*= 2) w*= 2, NttLevels<Impl, P>{{Impl::words(work), nullptr}, {Impl::words(a), nullptr}, {Impl::words(a) + 2 * N, nullptr}, const_cast<unsigned*>(Impl::words(level(w))), N, B, N / (2 * B)}.up();
    Kern::inverse(work, l, h), p= work + l / 2, std::swap(a, work);
    return p;
   }
  for (; w <= h; w*= 2) multiply_up(work, p, w), Kern::inverse(work, l, w), p= work + l / 2, std::swap(a, work);
  return p;
 }
private:
 // 段をつなげて回せる長さか。
 static bool chained(int l, int h, int bottom) { return l >= 4096 && 16 * h <= l && bottom >= 8; }
 // 添字の bit pad が立つ所を 0 にする。
 template <class K> static void clear(K* a, int n, int pad) {
  for (int i= pad; i < n; i+= 2 * pad) std::fill(a + i, a + i + pad, K());
 }
 // 幅 h の q と p を変換に替え、dst を分母の、p を分子の、積の変換にする。後ろ半分は、先頭の h 個のほかを 0 とみなす。
 template <unsigned P> static void multiply(ZMod<P>* dst, ZMod<P>* q, int l, int h, ZMod<P>* p) {
  for (ZMod<P>* a : {p, q})
   if (a) clear(a, l / 2, h), std::fill(a + l / 2 + h, a + l, ZMod<P>()), Kern::forward(a, l, h);
  if (p) Pair::template graeffe<1>(p, p, q, l);
  Pair::template graeffe<0>(dst, q, q, l);
 }
};


namespace compose_internal {
template <class K> using Buf= std::vector<K, alloc_internal::AllocNoInit<K>>;

// 核の変換で段を回す道。配列は長さ l = 4 m の 1 本で、m = 2^t は n 以上の 2 の冪 (変換が長さ 128 からなので、32 以上)。
// 分母は y の次数がいちばん上の行がちょうど l に届くので、積を取ると行 0 に巻き付く。行 0 のもとの値は 1 と分かっているので、引けば戻せる。
// m が 128 以上なら、両端の段は 1 変数の短い変換で回す。変換の量が 2 割近く減る。
//   幅が m と m / 2 の段 (y の次数が 1 と 2)：行ごとに、x の長さ 2 h の変換 (rows_*)。
//   幅が 8、4、2 の段：x^k の係数を y の多項式とみて、列ごとに長さ 2 m / h の変換 (cols_*)。
// どちらも、分母の定数項 (行 0 と列 0) が 1 と分かっているので、その分の積は取らない。
inline int size_log(int n) {
 int t= 5;
 while ((1 << t) < n) ++t;
 return t;
}
// Q = 1 - y g(x)。幅は l / 4 で、行 0 と行 1 だけに入れる。
template <class K> void first_denominator(K* q, const std::vector<K>& g, int n, int l) {
 std::fill(q, q + l / 4, K()), std::fill(q + l / 2, q + l / 2 + l / 4, K()), q[0]= K(1);
 for (int i= 1; i < n && i < int(g.size()); ++i) q[l / 2 + i]= -g[i];
}
// 幅 h の分母の係数 q (行の間隔 2 h) の行 1, ..., m / h を、長さ 2 h の変換に替える。幅 h / 2 の分母の係数を v に作る。w は h 個の作業場。
template <class Ntt, class K> void rows_denominator(K* q, K* v, K* w, int m, int h) {
 const int deg= m / h;
 std::fill(v, v + h / 2, K()), v[0]= K(1);
 for (int r= 1; r <= deg; ++r) {
  for (int i= 0; i < h / 2; ++i) v[h * r + i]= q[2 * h * r + 2 * i] + q[2 * h * r + 2 * i];
  Ntt::forward(q + 2 * h * r, 2 * h, h);
 }
 for (int r= 2; r <= 2 * deg; ++r) {
  const int a= r / 2, b= r - a;
  NttGraeffe<Ntt>::template graeffe<0>(w, q + 2 * h * a, q + 2 * h * b, 2 * h), Ntt::inverse(w, h, h / 2);
  for (int i= 0; i < h / 2; ++i) v[h * r + i]= (r <= deg ? v[h * r + i] : K()) + (a == b ? w[i] : w[i] + w[i]);
 }
}
// x^k (1 <= k < h) の係数の、y の多項式。長さ 2 m / h の変換 1 つ分と、もう 1 項の広さがある。
template <class K> K* column(K* c, int m, int h, int k) { return c + std::size_t(2 * m / h + 16) * k; }
// 幅 h の分母の列 c を、符号 (-1)^k を掛けて変換し、d に置く。幅 h / 2 の分母の列を e に作る。w は作業場。
template <class Ntt, class K> void cols_denominator(const K* c, K* d, K* e, K* w, int m, int h) {
 const int len= 2 * m / h;
 for (int k= 1; k < h; ++k) {
  const K* a= column(c, m, h, k);
  K *b= column(d, m, h, k), *z= column(w, m, h, k);
  for (int i= 0; i < len; ++i) b[i]= k % 2 ? -a[i] : a[i];
  Ntt::forward(b, len);
  if (k % 2 && k < h - 2)
   for (int i= 0; i < len; ++i) z[i]= -b[i];
 }
 for (int j= 1; j < h / 2; ++j) {
  const K *x[8], *y[8], *a= column(c, m, h, 2 * j);
  for (int k= 1; k < 2 * j; ++k) x[k - 1]= column(k % 2 ? w : d, m, h, k), y[k - 1]= column(d, m, h, 2 * j - k);
  K* b= column(e, m, h / 2, j);
  Ntt::product_sum(b, x, y, 2 * j - 1, len);
  for (int i= 1; i <= len / 2; ++i) b[i]+= a[i] + a[i];
  b[len]= b[0], b[0]= K(), std::fill(b + len + 1, b + 2 * len, K());  // y^len の項が y^0 に巻き付いている
 }
}
// 段の置き方。2 変数のまま回す段の幅は、bottom より大きく top まで。
struct Ends {
 bool on;
 int top, bottom;
 explicit Ends(int m): on(m >= 128), top(on ? m / 4 : m), bottom(on ? 8 : 1) {}
};
// 幅 8 の段の係数 a (行の間隔 16) の、行 0, ..., rows - 1 を、列に分ける。長さ m / 4 までの残りは 0 にする。
template <class K> void split_columns(const K* a, K* c, int m, int rows) {
 // a を 1 回で読み終えるように、64 行ずつ分ける。
 for (int s= 0; s < rows; s+= 64)
  for (int k= 0; k < 8; ++k)
   for (int i= s; i < std::min(rows, s + 64); ++i) column(c, m, 8, k)[i]= a[16 * i + k];
 for (int k= 0; k < 8; ++k) std::fill(column(c, m, 8, k) + rows, column(c, m, 8, k) + m / 4, K());
}
template <class Ntt, class K> std::vector<K> compose_ntt(const std::vector<K>& f, const std::vector<K>& g, int n, int t) {
 const int m= 1 << t, half= 2 * m, l= 4 * m, nf= std::min(n, int(f.size()));
 const Ends ends(m);
 Buf<K> qs(std::size_t(t) * l), work(2 * std::size_t(l + 256));
 K *u= work.data(), *r= u + l + 256;
 const auto q= [&](int h) { return qs.data() + std::size_t(l) * (t - __builtin_ctz(unsigned(h))); };  // 幅 h の段の分母
 first_denominator(q(m), g, n, l);
 int h= m;
 for (; h > ends.top; h/= 2) rows_denominator<Ntt>(q(h), q(h / 2), r, m, h);
 NttCompose<Ntt>::descend(q(h), static_cast<K*>(nullptr), l, h, ends.bottom, u, ends.on ? q(ends.bottom) : r), h= ends.bottom;
 if (ends.on) {
  split_columns(q(8), r, m, m / 8 + 1);
  for (K* const w= r + half + 128; h > 1; h/= 2) cols_denominator<Ntt>(r, q(h), u, w, m, h), std::swap(u, r);
  // P を x の多項式とみた係数の列 a。幅 h の段では h / 2 本あり、それぞれ y の 2 m / h 項。
  K *a= u, *b= u + m + 128, *const w= r + half + 128;
  std::fill(a, a + m, K());
  for (int k= 0; k < nf; ++k) a[m - 1 - k]= f[k];
  for (h= 2; h <= 8; h*= 2, std::swap(a, b)) {
   const int len= 2 * m / h;
   for (int j= 0; j < h / 2; ++j) std::copy_n(column(a, m, h, j), len, column(r, m, h, j)), Ntt::forward(column(r, m, h, j), len);
   for (int c= 0; c < h; ++c) {
    const K *x[4], *y[4], *up= column(a, m, h, c / 2) + len / 2;
    K* to= column(b, m, 2 * h, c);
    int terms= 0;
    for (; 2 * terms < c; ++terms) x[terms]= column(r, m, h, terms), y[terms]= column(q(h), m, h, c - 2 * terms);
    if (terms) Ntt::product_sum(w, x, y, terms, len);
    for (int i= 0; i < len / 2; ++i) to[i]= (terms ? w[len / 2 + i] : K()) + (c % 2 ? K() : up[i]);
   }
  }
  for (int s= 0; s < m / 8; s+= 64)
   for (int k= 0; k < 8; ++k)
    for (int i= s; i < std::min(m / 8, s + 64); ++i) r[16 * i + k]= column(a, m, 16, k)[i];
  std::swap(u, r);
 } else {
  std::fill(u, u + half, K()), h= 2;
  for (int k= 0; k < nf; ++k) u[2 * (m - 1 - k)]= f[k];
 }
 u= NttCompose<Ntt>::ascend(u, r, q(ends.top), l, ends.top, h / 2), h= 2 * ends.top;
 // 行 a (幅 h / 2、間隔 h) の P から、P(x^2, y) Q(-x, y) の行 deg, ..., 2 deg - 1 を作る。
 for (; h <= m; h*= 2) {
  const int deg= m / h;
  K *w= r + (2 * deg - 1) * h, *z= w + 2 * h;
  for (int a= 0; a < 2 * deg - 1; ++a) std::copy_n(u + h * a, h / 2, r + h * a), Ntt::forward(r + h * a, h, h / 2);
  for (int a= deg; a < 2 * deg; ++a) {
   for (int b= 1; b <= deg; ++b) {
    NttGraeffe<Ntt>::graeffe_up(b == 1 ? w : z, r + h * (a - b), q(h) + 2 * h * b, 2 * h);
    if (b > 1)
     for (int i= 0; i < 2 * h; ++i) w[i]+= z[i];
   }
   Ntt::inverse(w, 2 * h, h);
   for (int i= 0; i < h / 2; ++i) w[2 * i]+= u[h * a + i];
   std::copy_n(w, h, u + 2 * h * (a - deg));
  }
 }
 return std::vector<K>(u, u + n);
}
template <class Ntt, class K> std::vector<K> power_projection_ntt(const std::vector<K>& g, const std::vector<K>& w, int len, int t) {
 const int n= int(w.size()), m= 1 << t, half= 2 * m, l= 4 * m;
 const Ends ends(m);
 Buf<K> work((ends.on ? 5 : 2) * std::size_t(l + 256));
 K *p= work.data(), *q= p + l + 256;
 std::fill(p, p + l, K());
 int only= 0, nonzero= 0;
 for (int i= 0; i < n; ++i) {
  p[m - 1 - i]= w[i];
  if (w[i] != K()) only= i, ++nonzero;
 }
 // w の 0 でない項が 1 つだけなら (合成の逆はいつもそう)、分子の行 0 は coef x^e のままなので、その分の積は、分母の行をずらすだけで済む。
 const int skip= nonzero == 1;
 int e= m - 1 - only;
 K coef= skip ? w[only] : K();
 first_denominator(q, g, n, l);
 int h= m;
 K *r= q + l + 256, *u= r + l + 256, *v= u + l + 256;  // 両端の段だけで使う
 for (; h > ends.top; h/= 2) {
  const int deg= m / h;
  K *s= r + half, *z= s + h;
  std::fill(u, u + l, K());
  if (coef != K())
   for (int b= 1; b <= deg; ++b)
    for (int i= 1 - e % 2; e + i < h; i+= 2) u[h * b + (e + i) / 2]= e % 2 ? coef * q[2 * h * b + i] : -(coef * q[2 * h * b + i]);
  if (e % 2 == 0) coef= K();  // 奇数次の項だけが残る
  e/= 2;
  rows_denominator<Ntt>(q, v, s, m, h);
  for (int a= skip; a < deg; ++a) std::copy_n(p + 2 * h * a, h, r + 2 * h * a), Ntt::forward(r + 2 * h * a, 2 * h, h);
  for (int c= 0; c < 2 * deg; ++c) {
   int terms= 0;
   for (int b= std::max(1, c - deg + 1); b <= std::min(deg, c - skip); ++b) {
    NttGraeffe<Ntt>::template graeffe<1>(terms ? z : s, r + 2 * h * (c - b), q + 2 * h * b, 2 * h);
    if (terms++)
     for (int i= 0; i < h; ++i) s[i]+= z[i];
   }
   if (terms) Ntt::inverse(s, h, h / 2);
   if (terms)
    for (int i= 0; i < h / 2; ++i) u[h * c + i]+= s[i];
   if (c < deg)
    for (int i= 0; i < h / 2; ++i) u[h * c + i]+= p[2 * h * c + 2 * i + 1];
  }
  std::swap(p, u), std::swap(q, v);
 }
 NttCompose<Ntt>::descend(q, p, l, h, ends.bottom, r), h= ends.bottom;
 std::vector<K> res(len);
 if (!ends.on) {
  for (int k= 0; k < len && k < m; ++k) res[k]= p[2 * k];
  return res;
 }
 // c は分母の、a は P の、係数の列。c2 と b に次の段の列を作る。
 K *c= r, *c2= u, *const work_c= r + half + 128, *a= v, *b= p, *const ta= u + half + 128;
 split_columns(q, c, m, m / 8 + 1), split_columns(p, a, m, m / 8);
 for (; h > 1; h/= 2, std::swap(c, c2), std::swap(a, b)) {
  const int size= 2 * m / h;
  cols_denominator<Ntt>(c, q, c2, work_c, m, h);
  for (int k= 0; k < h - 1; ++k) std::copy_n(column(a, m, h, k), size / 2, column(ta, m, h, k)), Ntt::forward(column(ta, m, h, k), size, size / 2);
  for (int j= 0; j < h / 2; ++j) {
   const K *x[8], *y[8], *odd= column(a, m, h, 2 * j + 1);
   for (int k= 1; k <= 2 * j + 1; ++k) x[k - 1]= column(ta, m, h, 2 * j + 1 - k), y[k - 1]= column(q, m, h, k);
   K* to= column(b, m, h / 2, j);
   Ntt::product_sum(to, x, y, 2 * j + 1, size);
   for (int i= 0; i < size / 2; ++i) to[i]+= odd[i];
  }
 }
 std::copy_n(a, std::min(len, m), res.begin());
 return res;
}

// 畳み込みの口だけで段を回す道。分母は定数項が 1 なので 1 + y r(x, y) と書き、r だけを持つ。
// x の幅は h -> (h + 1) / 2 と縮め、段ごとに並べ直す。最後の行の余りは持たないので、どの積も長さ 4 n (n が 2 の冪なら) の変換に収まる。
template <class K> std::vector<K> flip(std::vector<K> a) {
 for (std::size_t i= 1; i < a.size(); i+= 2) a[i]= -a[i];
 return a;
}
// k a(x, y) + y a(x, y) r(-x, y) のうち、x の次数の偶奇が par の項。幅 h の並びから幅 (h + 1) / 2 の並びにし、y は rows 行だけ残す。
template <class Conv, class K> std::vector<K> halve(const std::vector<K>& a, const std::vector<K>& r, K k, int par, int h, int rows) {
 const std::vector<K> c= convolve<Conv>(a, flip(r));
 const int w= (h + 1) / 2;
 std::vector<K> res((2 * std::size_t(rows) - 1) * w);
 for (std::size_t y= 0; y < std::size_t(rows); ++y)
  for (int x= 0; x < w; ++x) {
   const std::size_t i= y * 2 * h + 2 * x + par, j= i - 2 * h;
   if (i < a.size()) res[y * 2 * w + x]= a[i] * k;
   if (y > 0 && j < c.size()) res[y * 2 * w + x]+= c[j];
  }
 return res;
}
template <class K> std::vector<K> first_tail(const std::vector<K>& g, int n) {
 std::vector<K> r(n);
 for (int i= 1; i < n && i < int(g.size()); ++i) r[i]= -g[i];
 return r;
}
template <class Conv, class K> std::vector<K> compose_range(const std::vector<K>& f, const std::vector<K>& g, int n) {
 std::vector<int> hs{n};
 while (hs.back() > 1) hs.push_back((hs.back() + 1) / 2);
 const int t= int(hs.size()) - 1;
 std::vector<std::vector<K>> rs{first_tail(g, n)};
 for (int s= 0; s + 1 < t; ++s) rs.push_back(halve<Conv>(rs[s], rs[s], K(2), 0, hs[s], 2 << s));
 std::vector<K> u((std::size_t(2) << t) - 1);
 for (int k= 0; k < n && k < int(f.size()); ++k) u[2 * ((std::size_t(1) << t) - 1 - k)]= f[k];
 for (int s= t; s--;) {
  const int h= hs[s], w= hs[s + 1], rows= 1 << s, up= rows * 2 * h;
  std::vector<K> e((4 * std::size_t(rows) - 1) * h);  // u(x^2, y)
  for (int y= 0; y < 2 * rows; ++y)
   for (int x= 0; x < w; ++x) e[std::size_t(y) * 2 * h + 2 * x]= u[std::size_t(y) * 2 * w + x];
  u= convolve_range<Conv>(e, flip(rs[s]), up - 2 * h, up - 2 * h + (2 * rows - 1) * h);
  for (std::size_t i= 0; i < u.size(); ++i) u[i]= i / h & 1 ? K() : u[i] + e[up + i];
 }
 return u;
}
template <class Conv, class K> std::vector<K> power_projection_range(const std::vector<K>& g, const std::vector<K>& w, int len) {
 const int n= int(w.size());
 std::vector<K> p(w.rbegin(), w.rend()), r= first_tail(g, n), res(len);
 for (int h= n, rows= 1; h > 1; h= (h + 1) / 2) {
  rows= std::min(2 * rows, len);
  p= halve<Conv>(p, r, K(1), (h - 1) & 1, h, rows);
  if (h > 2) r= halve<Conv>(r, r, K(2), 0, h, rows);
 }
 for (int k= 0; k < len && 2 * std::size_t(k) < p.size(); ++k) res[k]= p[2 * std::size_t(k)];
 return res;
}
}  // namespace compose_internal

// f(g) mod x^n の n 項。g[0] = 0。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> compose(const std::vector<K>& f, const std::vector<K>& g, int n) {
 assert(g.empty() || g[0] == K());
 if (n <= 0) return {};
 using Ntt= kernel_t<Conv, K>;
 if constexpr (convolve_internal::has_transform<Ntt, K>)
  if (const int t= compose_internal::size_log(n); (K::mod() - 1) % (4u << t) == 0) return compose_internal::compose_ntt<Ntt>(f, g, n, t);
 return compose_internal::compose_range<Conv>(f, g, n);
}
// Σ_i w[i] [x^i] g(x)^k (0 <= k < len)。g[0] = 0。g の |w| 次以上は使わない。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> power_projection(const std::vector<K>& g, const std::vector<K>& w, int len) {
 assert(g.empty() || g[0] == K());
 if (len <= 0 || w.empty()) return std::vector<K>(std::max(len, 0));
 using Ntt= kernel_t<Conv, K>;
 if constexpr (convolve_internal::has_transform<Ntt, K>)
  if (const int t= compose_internal::size_log(int(w.size())); (K::mod() - 1) % (4u << t) == 0) return compose_internal::power_projection_ntt<Ntt>(g, w, len, t);
 return compose_internal::power_projection_range<Conv>(g, w, len);
}

// 合成の逆。f(0) = 0、f'(0) != 0 の f に対して、f(g) = g(f) = x (mod x^n) となる g の先頭 n 項を返す。
// f を f'(0) で割って f = x + ... とし、m = n - 1 として、Lagrange 反転の鏡像の形
//   m [x^m] f(x)^i = [x^{m-i}] i (g(x)/x)^{-m}   (i = 1, ..., m)
// を使う。左辺の [x^m] f^i は、power projection (compose.hpp) で全部の i についてまとめて求まる。
// 右辺から (g/x)^{-m} が出るので、-1/m 乗 (fps::pow) で g/x に戻し、x を掛けて正規化を戻す。手間は O(M(n) log n) (M は畳み込みの手間)。
// 出典: noshi91「合成逆関数の O(N log^2 N)」https://noshi91.hatenablog.com/entry/2024/03/16/224034
// 核はテンプレート引数 Conv で受け、省くと既定の核になる。K は素数体の元で、-1/m 乗の指数に法を読むので mod() が要る (ZMod なら満たす)。
#include <cassert>
#include <vector>
#include <vector>
// 1/i の表 iv[i] (1 <= i < n、iv[0] = 0)。K は体で、1 から n - 1 までが逆元を持つこと (ZMod なら法は n 以上の素数)。
// 前からの積を置き、全体の積の逆元 1 つから後ろ向きに戻す。1 本の列で回すと前の積を待つ分だけ遅いので、i mod 8 ごとの 8 本に分ける。
template <class K> std::vector<K> inverse_table(int n) {
 std::vector<K> iv(n);
 K a[8];
 for (K& x: a) x= K(1);
 for (int i= 1; i < n; ++i) iv[i]= a[i % 8], a[i % 8]*= K(i);
 for (K& x: a) x= x.inv();
 for (int i= n - 1; i > 0; --i) iv[i]*= a[i % 8], a[i % 8]*= K(i);
 return iv;
}

// 形式的冪級数の道具。係数の型 K は std::vector<K> で受け、先頭 n 項だけを求める。
// 核はテンプレート引数 Conv で受ける。Conv を省くと、include した核のうち K を受け持つ既定の核になる (convolve.hpp の kernel_t を参照)。
// どれも先頭の BASE 項を漸化式で求め、そこから Newton 法で項の数を倍々に伸ばす。1 段は巡回の積だけで書き、変換を使い回す (spectrum.hpp)。
// 核が変換の口を持つときは、最後の段だけ、求める項を前半と後半に分けて半分の長さの変換で回す。割り算は、もっと細かい区画に分ける。
// 以下、θ f は x f' (i 次の係数の i 倍) を表す。名前の最後が _to の関数は、結果を呼ぶ側の配列に書く。
#include <algorithm>
#include <cassert>
#include <vector>
// 同じ列を何度も掛ける道具 (fps.hpp の Newton 法など) が、変換を使い回すために持つ、巡回の積の作業場。
// 核が変換の口を持てば (convolve.hpp の has_transform) 列の変換を覚える。持たなければ列そのものを覚え、積のたびに convolve_range を呼ぶ。どちらの核でも、使う側は同じ式で書ける。
// 領域は Area が最初に 1 回だけ取り、Spectrum はその区画を指す。段ごとに取り直すと、新しいページに触る費用が計算の 2 割を超える。
// 長さ l はどれも 2 の冪で、16 以上。積の関数は、区画の中身を積の係数に替え、lo 次の係数の位置を返す。正しいのは [lo, hi) だけで、次に書き換えるまで読める。
// 積はどれも mod x^l - 1 で、cyclic と relay のほかは、l 次以上の項が折り返して [lo, hi) に重ならないことを使う側が保つ。
#include <algorithm>
#include <cstddef>
#include <vector>
// 積の結果をまた掛ける計算のために、単独の NTT の核 (ntt_common.hpp の Kernel) に足す変換。核の変換を外から使うので、どちらの核でも同じ口になる。
// 長さ 2 l の変換は、前半が x^l - 1 で、後半が x^l + 1 で割った余りの変換になっている。長さ l の積の結果から長さ 2 l の変換を作るときは、
// 係数に戻して作り直すのは後ろ半分だけでよく、変換の計算が inverse と forward を続けるときの 2/3 で済む。
// 核に入れないのは、使わない道具の、1 ファイルに展開した大きさを増やさないため。
#include <cassert>

// AVX2 の実装は別のファイルに置き、スカラーの核を先に選んだときは読まない (提出用の展開で、使わない分を外せるように)。
template <class Impl> struct NttDoubleAvx2;
#if NEO_NTT_KERNEL != NEO_NTT_KERNEL_SCALAR
// 長さを倍にする変換 (ntt_double.hpp) の AVX2 の実装。Impl は核の中身で、長さは 8 語のベクトルの数で受ける。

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


template <class Conv, class K> class Spectrum {
 using Kern= kernel_t<Conv, K>;
 using Buf= std::vector<K, alloc_internal::AllocNoInit<K>>;
 K* v;
 int n= 0;  // 列そのものを覚えるときの、項の数
 // a[0..len) を区画の先頭に写し、長さ l の残りを 0 にする。後ろ半分が丸ごと空けば、そこは埋めずに l / 2 を返す (核の変換の pad に渡す)。a は区画の中を指していてもよい。
 int load(const K* a, int len, int l) {
  if (a != v) std::copy(a, a + len, v);
  const bool low= 2 * len <= l;
  for (int i= len, e= low ? l / 2 : l; i < e; ++i) v[i]= K();
  return low ? l / 2 : 0;
 }
 static int upper(int hi, int l) { return hi <= l / 2 ? l / 2 : 0; }  // 後ろ半分が要らなければ l / 2 (核の逆変換の pad に渡す)
 void range(const K* a, int len, const Spectrum& b, int lo, int hi) {
  Buf r(hi - lo);
  convolve_range<Kern>(a, len, b.v, b.n, lo, hi, r.data()), std::copy(r.begin(), r.end(), v);
 }
 // a b を x^l - 1 で割った余りを区画に置く。
 void fold(const K* a, int len, const Spectrum& b, int l) {
  Buf r(2 * l);
  convolve_range<Kern>(a, len, b.v, b.n, 0, 2 * l, r.data());
  for (int i= 0; i < l; ++i) v[i]= r[i] + r[i + l];
 }
public:
 static constexpr bool TRANS= convolve_internal::has_transform<Kern, K>;
 // 長さ l の区画 count 個。
 class Area {
  Buf buf;
  std::size_t l;
 public:
  Area(int l, int count): buf(std::size_t(l) * count), l(l) {}
  Spectrum operator[](int i) { return Spectrum(buf.data() + l * i); }
 };
 explicit Spectrum(K* v= nullptr): v(v) {}
 K* data() const { return v; }
 // a[0..len) を、長さ l 以下の積に使えるようにする (len <= l)。a は、この区画の中を指していてもよい (times も同じ)。
 void assign(const K* a, int len, int l) {
  if constexpr (TRANS) {
   const int pad= load(a, len, l);
   Kern::forward(v, l, pad);
  } else {
   if (a != v) std::copy(a, a + len, v);
   n= len;
  }
 }
 // a[0..l) の長さ l の変換を覚えているときに、長さ 2 l の変換に伸ばす。
 void extend(const K* a, int l) {
  if constexpr (TRANS) NttDouble<Kern>::forward_upper(v + l, a, l);
  else assign(a, l, 2 * l);
 }
 // a[0..len) と b の積。
 const K* times(const K* a, int len, const Spectrum& b, int l, int lo, int hi) {
  if constexpr (TRANS) {
   const int pad= load(a, len, l);
   return Kern::times(v, b.v, l, pad, upper(hi, l)), v + lo;
  } else return range(a, len, b, lo, hi), v;
 }
 // a と b の積。自分が a や b でもよい。
 const K* product(const Spectrum& a, const Spectrum& b, int l, int lo, int hi) {
  if constexpr (TRANS) return Kern::product(v, a.v, b.v, l, upper(hi, l)), v + lo;
  else return range(a.v, a.n, b, lo, hi), v;
 }
 // a と b の積の先頭 hi 項。l 次以上の項が折り返した分も足す。
 const K* cyclic(const Spectrum& a, const Spectrum& b, int l, int hi) {
  if constexpr (TRANS) return product(a, b, l, 0, hi);
  else return fold(a.v, a.n, b, l), v;
 }
 // a[0..l) と b の積を x^l - 1 で割った余りに c を掛けた積の、先頭 hi 項 (hi <= l)。b は長さ l、c は長さ 2 l で覚えたもの。区画は 2 l 個要る。
 const K* relay(const K* a, const Spectrum& b, const Spectrum& c, int l, int hi) {
  if constexpr (TRANS) {
   std::copy(a, a + l, v + l), Kern::forward(v + l, l), Kern::mul(v + l, v + l, b.v, l), NttDouble<Kern>::doubling(v, v + l, l);
   return Kern::product(v, v, c.v, 2 * l, l), v;
  } else return fold(a, l, b, l), range(v, l, c, 0, hi), v;
 }
 // a[0] b[0] + a[1] b[1] + ... (terms 組、8 組まで)。自分が a[0] や b[0] でもよいが、ほかではいけない。変換のまま足し合わせるので、係数に戻すのは 1 回で済む。
 const K* sum(const Spectrum* a, const Spectrum* b, int terms, int l, int lo, int hi) {
  if constexpr (TRANS) {
   const K *x[8], *y[8];
   for (int t= 0; t < terms; ++t) x[t]= a[t].v, y[t]= b[t].v;
   return Kern::product_sum(v, x, y, terms, l, upper(hi, l)), v + lo;
  } else {
   Buf r(hi - lo);
   product(a[0], b[0], l, lo, hi);
   for (int t= 1; t < terms; ++t) {
    convolve_range<Kern>(a[t].v, a[t].n, b[t].v, b[t].n, lo, hi, r.data());
    for (int i= 0; i < hi - lo; ++i) v[i]+= r[i];
   }
   return v;
  }
 }
};

// 列の要素ごとの計算。冪級数の道具が、変換の前後で使う。
//   mul_index、div_index: i 番目に添字 first + i を掛ける、または割る。微分 (x f') と積分。
//   div_each: 列を、別の列で割る。
//   add_sub: 2 つの列を足し、1 つの列を引く。
// SIMD を true にすると、30 bit 以下の奇数を法とする ZMod を 8 レーンで回す。GCC の -O2 は、ZMod の掛け算も、別の列と重なるかもしれない足し算と引き算も、1 要素ずつ回すので、x64 では冪級数の時間の 1〜2 割を占める。
#include <algorithm>
#include <type_traits>
#include <vector>

// AVX2 の実装は別のファイルに置き、スカラーの核を先に選んだときは読まない (提出用の展開で、使わない分を外せるように)。
template <unsigned P> struct ElementwiseAvx2;
#if NEO_NTT_KERNEL != NEO_NTT_KERNEL_SCALAR
// 列の要素ごとの計算 (neo/base/core/poly/elementwise.hpp) の AVX2 の実装。P は 2^30 未満の奇数で、値は 2P 未満。
#include <algorithm>

namespace elementwise_internal {
using namespace neo_ntt_avx2_internal;
// 続いた 8 個の添字に c を掛けた値を、Montgomery の表現で持つ。
template <unsigned P> struct Counter {
 V i, step;
 explicit Counter(unsigned first, u32 c= 1): step(vsplat<P>(smont<P>(8ull * c % P))) {
  u32 t[8];
  for (int j= 0; j < 8; ++j) t[j]= smont<P>(u64(first + j) * c % P);
  i= vload<P>(t);
 }
 void next() { i= vcanon<P>(vplus<P>(i, step)); }
};
// 列の端では、足りない分を 0 で補って読み、余る分は書かない。
template <unsigned P> V load(const u32* a, int n) {
 if (n >= 8) return vload<P>(a);
 u32 t[8]= {};
 return std::copy(a, a + n, t), vload<P>(t);
}
template <unsigned P> void store(u32* a, int n, V x) {
 if (n >= 8) return vstore<P>(a, x);
 u32 t[8];
 vstore<P>(t, x), std::copy(t, t + n, a);
}
}  // namespace elementwise_internal

template <unsigned P> struct ElementwiseAvx2 {
 using V= neo_ntt_avx2_internal::V;
 using u32= unsigned;
 using u64= unsigned long long;
 static void mul(u32* out, const u32* a, int n, unsigned first, u32 c) {
  using namespace elementwise_internal;
  Counter<P> k(first, c);
  for (int i= 0; i < n; i+= 8, k.next()) store<P>(out + i, n - i, vcanon<P>(vmul<P>(load<P>(a + i, n - i), k.i)));
 }
 // a[i] を、割る数で割る (0 <= i < n)。d(j) は 8 j 番目からの 8 個の割る数で、0 でなく P 未満であること。
 // 2048 個ずつ、32 本の列に分けて前からの積を作り、逆元 1 つから後ろ向きに戻す。割る数はふつうの値でよい。Montgomery の積が掛ける 1 / R は、前からの積と後ろからの逆元で打ち消し合う。
 template <class D> static void divide(u32* a, int n, const D& d) {
  using namespace elementwise_internal;
  constexpr int B= 256;
  for (int f= 0; 8 * f < n; f+= B) {
   const int k= std::min(B, (n + 7) / 8 - f);
   V pre[B], z[4];
   std::fill(z, z + 4, vsplat<P>(1));
   for (int j= 0; j < k; ++j) pre[j]= z[j % 4], z[j % 4]= vcanon<P>(vmul<P>(z[j % 4], d(f + j)));
   u32 s[32], t[33]= {1};
   for (int j= 0; j < 4; ++j) vstore<P>(s + 8 * j, z[j]);
   for (int j= 0; j < 32; ++j) t[j + 1]= smul<P>(t[j], s[j]);
   u32 u= u32(u64(spow<P>(t[32], P - 2)) * mc<P>::r % P);
   for (int j= 32; j--;) {
    const u32 x= smul<P>(t[j], u);
    u= smul<P>(s[j], u), s[j]= x;
   }
   for (int j= 0; j < 4; ++j) z[j]= vload<P>(s + 8 * j);  // R / (列の積)
   for (int j= k; j--;) {
    const int i= 8 * (f + j);
    const V iv= vcanon<P>(vmul<P>(z[j % 4], pre[j]));  // R / 割る数
    z[j % 4]= vmul<P>(z[j % 4], d(f + j)), store<P>(a + i, n - i, vcanon<P>(vmul<P>(load<P>(a + i, n - i), iv)));
   }
  }
 }
 static void div_index(u32* a, int n, unsigned first) {
  const V lanes= _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
  divide(a, n, [&](int j) __attribute__((always_inline)) { return _mm256_add_epi32(_mm256_set1_epi32(int(first) + 8 * j), lanes); });
 }
 static void div_each(u32* a, const u32* b, int n) {
  using namespace elementwise_internal;
  u32 last[8]= {1, 1, 1, 1, 1, 1, 1, 1};  // 端で足りない分は 1 で補う
  std::copy(b + n / 8 * 8, b + n, last);
  divide(a, n, [&](int j) __attribute__((always_inline)) { return vcanon<P>(vload<P>(8 * j + 8 > n ? last : b + 8 * j)); });
 }
 static void add_sub(u32* out, int n, const u32* a, const u32* b, const u32* c) {
  using namespace elementwise_internal;
  for (int i= 0; i < n; i+= 8) {
   const auto at= [&](const u32* p) { return p ? load<P>(p + i, n - i) : _mm256_setzero_si256(); };
   store<P>(out + i, n - i, vlow<P>(vdiff<P>(vlow<P>(vplus<P>(at(a), at(b))), at(c))));
  }
 }
};

#endif

namespace elementwise_internal {
using u32= unsigned;
template <class K> struct lanes_mod {
 static constexpr unsigned mod= 0;
};
template <unsigned P> struct lanes_mod<ZMod<P>> {
 static constexpr unsigned mod= P % 2 && P < (1u << 30) ? P : 0;
};
}  // namespace elementwise_internal

// out[i] = a[i] (first + i) c (0 <= i < n)。out は a と同じでもよい。
template <bool SIMD= false, class K> void mul_index(K* out, const K* a, int n, int first, K c= K(1)) {
 using namespace elementwise_internal;
 if constexpr (constexpr unsigned P= lanes_mod<K>::mod; SIMD && P) ElementwiseAvx2<P>::mul(reinterpret_cast<u32*>(out), reinterpret_cast<const u32*>(a), n, first, u32(c.val()));
 else
  for (int i= 0; i < n; ++i) out[i]= a[i] * (K(first + i) * c);
}
// a[i] を first + i で割る (0 <= i < n)。どの添字も逆元を持つこと (first >= 1 で、first + n は法の最小の素因数以下)。
template <bool SIMD= false, class K> void div_index(K* a, int n, int first) {
 using namespace elementwise_internal;
 if constexpr (constexpr unsigned P= lanes_mod<K>::mod; SIMD && P)
  if (n >= 64) return ElementwiseAvx2<P>::div_index(reinterpret_cast<u32*>(a), n, unsigned(first));  // 短い列では、32 本の列をまとめる費用の方が大きい
 std::vector<K> pre(n);
 K s= K(1);
 for (int i= 0; i < n; ++i) pre[i]= s, s*= K(first + i);
 s= s.inv();
 for (int i= n; i--; s*= K(first + i)) a[i]*= s * pre[i];
}
// a[i] を b[i] で割る (0 <= i < n)。b の値はどれも逆元を持つこと。
template <bool SIMD= false, class K> void div_each(K* a, const K* b, int n) {
 using namespace elementwise_internal;
 if constexpr (constexpr unsigned P= lanes_mod<K>::mod; SIMD && P)
  if (n >= 64) return ElementwiseAvx2<P>::div_each(reinterpret_cast<u32*>(a), reinterpret_cast<const u32*>(b), n);
 std::vector<K> pre(n);
 K s= K(1);
 for (int i= 0; i < n; ++i) pre[i]= s, s*= b[i];
 s= K(1) / s;
 for (int i= n; i--; s*= b[i]) a[i]*= s * pre[i];
}
// out[i] = a[i] + b[i] - c[i] (0 <= i < n)。null を渡した列は 0 とみなす。out は、どれかと同じでもよい。
template <bool SIMD= false, class K> void add_sub(K* out, int n, const std::type_identity_t<K>* a, const std::type_identity_t<K>* b, const std::type_identity_t<K>* c) {
 using namespace elementwise_internal;
 if constexpr (constexpr unsigned P= lanes_mod<K>::mod; SIMD && P) ElementwiseAvx2<P>::add_sub(reinterpret_cast<u32*>(out), n, reinterpret_cast<const u32*>(a), reinterpret_cast<const u32*>(b), reinterpret_cast<const u32*>(c));
 else
  for (int i= 0; i < n; ++i) out[i]= (a ? a[i] : K()) + (b ? b[i] : K()) - (c ? c[i] : K());
}


namespace fps {
namespace fps_internal {
constexpr int BASE= 32;
template <class K> using Buf= std::vector<K, alloc_internal::AllocNoInit<K>>;
// 要素ごとの計算を 8 レーンで回してよいか。AVX2 の核を選んだときだけにし、スカラーの核なら AVX2 の命令を使わない。
template <class Conv, class K> constexpr bool lanes= requires { requires kernel_t<Conv, K>::LANES == 8; };
// n 以上で 2 BASE 以上の 2 冪。
inline int length(int n) {
 int l= 2 * BASE;
 while (l < n) l*= 2;
 return l;
}
// Σ_{lo <= j <= hi} a[j] b[i - j]。
template <class K> K dot(const K* a, const K* b, int i, int lo, int hi) {
 K s= K();
 for (int j= lo; j <= hi; ++j) s+= a[j] * b[i - j];
 return s;
}
// p / f の先頭 n 項を q[0..n) に書く (O(n^2))。
template <class K> void small_div(const K* p, int np, const K* f, int nf, int n, K* q) {
 const K c= f[0].inv();
 for (int i= 0; i < n; ++i) q[i]= ((i < np ? p[i] : K()) - dot(f, q, i, 1, std::min(i, nf - 1))) * c;
}
// a (c 項) と b の積の先頭 c 項。B は b の長さ l の変換。c が l / 4 以下なら、b を c 項で切って、短い変換を B に作り直す。
// 変換が 1 本増えても長さが半分以下になる。段の項の数が 2 の冪でない最後の段で効く。
template <class Conv, class K> const K* head(Spectrum<Conv, K> T, const K* a, int c, Spectrum<Conv, K> B, const K* b, int l) {
 if (4 * c <= l) {
  for (l= 16; l < 2 * c;) l*= 2;
  B.assign(b, c, l);
 }
 return T.times(a, c, B, l, 0, c);
}
// 1 / f の先頭 n 項を g[0..n) に書く。G と T は、n 以上の 2 冪の長さの区画。
// f g = 1 + x^m e なら g (2 - f g) = g - x^m g e なので、g の [m, 2 m) は -(g e) の先頭になる。
template <class Conv, class K> void inv_to(const K* f, int nf, int n, K* g, Spectrum<Conv, K> G, Spectrum<Conv, K> T) {
 const K one= K(1);
 small_div(&one, 1, f, nf, std::min(n, BASE), g);
 for (int m= BASE; m < n; m*= 2) {
  const int c= std::min(m, n - m), l= 2 * m;
  G.assign(g, m, l);
  const K* e= head(T, T.times(f, std::min(nf, m + c), G, l, m, m + c), c, G, g, l);
  add_sub<lanes<Conv, K>>(g + m, c, nullptr, nullptr, e);
 }
}
// p / f の先頭 n 項を q[0..n) に書く。q は p と同じでもよい。
// 商を k 項ずつの区画 q_0, q_1, ... に分けて前から求める。1 / f は k 項だけ要る。W_t を f の (t - 1) k 次から 2 k 項の窓とすると、f q の区画 j は Σ_{i < j} W_{j-i} q_i の [k, 2 k) に出る。中身が 0 の窓は飛ばす。
// 長さ 2 k の変換は、区画が B 個で 5 B + 3 本 (1 / f の分を含む)、積は B (B + 1) / 2 個。k は 2 冪なので、区画が 7 つまでになる最小の k を選ぶ。変換を使い回せない核では、2 つに分ける。
// f の次数 d が k / 2 以下なら、区画 j に届くのは q_{j-1} の末尾 d 項だけなので、その d 項と f の短い積で済ませる。窓を覚えないので、区画は 4 d 項ほどに縮めて、いくつに分けてもよい。
template <class Conv, class K> void div_to(const K* p, int np, const K* f, int nf, int n, K* q) {
 using S= Spectrum<Conv, K>;
 constexpr bool SIMD= lanes<Conv, K>;
 const int d= nf - 1;
 if (n <= BASE || d == 0) return small_div(p, np, f, nf, n, q);
 int k= S::TRANS ? BASE : std::max(BASE, (n + 1) / 2), tl= 16;
 while (7 * k < n) k*= 2;
 const bool tail= 2 * d <= k;
 while (tl < 2 * d) tl*= 2;
 if (tail) k= std::min(k, std::max(BASE, 2 * tl));
 const int B= (n + k - 1) / k, w= tail ? 1 : std::min(B - 1, (nf + k - 1) / k), l= 2 * k;
 typename S::Area area(l, tail ? 3 : B + w);
 S H= area[0], W[8], Q[8];
 for (int t= 1; t <= w; ++t) W[t]= area[t];
 for (int t= 0; t < (tail ? 1 : B - 1); ++t) Q[t]= area[w + 1 + t];
 inv_to(f, std::min(nf, k), k, W[1].data(), H, Q[0]), H.assign(W[1].data(), k, l);
 if (tail) W[1].assign(f, nf, tl);
 else
  for (int t= 1; t <= w; ++t) W[t].assign(f + (t - 1) * k, std::min(nf - (t - 1) * k, l), l);
 for (int j= 0; j < B; ++j) {
  const int lo= j * k, c= std::min(k, n - lo), e= std::clamp(np - lo, 0, c);  // e は、p の届く項の数
  // 最後の区画は、もう使わない所で求める。W_{B-1} は q_0 としか掛けない。
  S x= tail ? Q[0] : j < B - 1 ? Q[j] : w == j ? W[j] : Q[0], a[8];
  const K* s= nullptr;  // f q の区画 j の、先頭 m 項
  int m= 0;
  if (j && tail) s= x.times(q + lo - d, d, W[1], tl, d, 2 * d), m= std::min(d, c);
  else if (j) {
   const int terms= std::min(j, w);
   for (int i= 0; i < terms; ++i) a[i]= W[terms - i];
   s= x.sum(a, Q + (j - terms), terms, l, k, l), m= c;
  }
  K* r= x.data();
  const K* u= p + std::min(lo, np);
  const int both= std::min(e, m);
  add_sub<SIMD>(r, both, u, nullptr, s);
  if (m > e) add_sub<SIMD>(r + e, m - e, nullptr, nullptr, s + e);
  else std::copy(u + m, u + e, r + m);
  std::fill(r + std::max(e, m), r + c, K());
  const K* y= x.times(r, c, H, l, 0, c);
  std::copy(y, y + c, q + lo);
  if (!tail && j < B - 1) Q[j].assign(q + lo, k, l);
 }
}
// θ f = d (n 項) となる f の exp の定数倍を g[0..n) に書く。定数 g[0] (0 でない) は、呼ぶ側が入れておく。
// 段の初めに、g は m 項、h = 1 / g は q = m / 2 項まで分かっていて、H は h の長さ m の変換。h を m 項に伸ばしてから、g を伸ばす。
// d の先頭 m 項を D とすると、g D - θ g は x^m e の形になり、θ (f - log g) の [m, 2 m) は d の [m, 2 m) に h e を足したもの。g の残りは g (f - log g) の先頭になる。
// g D を x^m - 1 で割った余り r は θ g + e なので、h r の先頭 m 項は D + h e になる。
template <class Conv, class K> void exp_to(const K* d, int n, K* g) {
 using S= Spectrum<Conv, K>;
 constexpr bool SIMD= lanes<Conv, K>;
 const int small= std::min(n, BASE);
 K iv[BASE];
 std::fill(iv, iv + BASE, K(1)), div_index(iv + 1, small - 1, 1);
 for (int i= 1; i < small; ++i) g[i]= dot(d, g, i, 1, i) * iv[i];
 if (n <= BASE) return;
 const int len= length(n);
 typename S::Area area(len, 3);
 K *h= area[0].data(), one= K(1);
 S H(h + len / 2), G= area[1], T= area[2];
 small_div(&one, 1, g, BASE, BASE / 2, h), H.assign(h, BASE / 2, BASE);
 // t の c 項を θ (f - log g) の [m, m + c) に直し、添字で割る。
 const auto correct= [&](K* t, int m, int c) { add_sub<SIMD>(t, c, t, d + m, d), div_index<SIMD>(t, c, m); };
 int m= BASE;
 for (; S::TRANS ? 2 * m < n : m < n; m*= 2) {
  const int q= m / 2, c= std::min(m, n - m), l= 2 * m;
  G.assign(g, m, m);
  const K* t= T.times(T.product(G, H, m, q, m), q, H, m, 0, q);
  add_sub<SIMD>(h + q, q, nullptr, nullptr, t), H.assign(h, m, l), T.relay(d, G, H, m, c), correct(T.data(), m, c);
  G.extend(g, m), t= T.times(T.data(), c, G, l, 0, c), std::copy(t, t + c, g + m);
 }
 if constexpr (S::TRANS) {
  // 最後の段。g も h も r も前半 (q 項) と後半に分け、長さ m の変換だけで回す。伸ばす項 c が q 以下なら、前半だけで足りる。
  const int q= m / 2, c= n - m, c0= std::min(c, q);
  S A(G.data() + m), R(T.data() + m), E(h);
  if (m == BASE) G.assign(g, q, m);  // それ以外では、g の前半の変換が G に残っている
  A.assign(g, m, m);
  const K* r= T.times(d, m, A, m, 0, m);
  if (c > q) E.assign(E.product(A, H, m, q, m), q, m);  // (g h)[q, m)
  R.assign(r, q, m);
  if (c > q) {
   E.product(E, R, m, 0, q), add_sub<SIMD>(h, q, r + q, nullptr, h), E.times(h, q, H, m, 0, q);
  }
  K* s= R.data();
  R.product(R, H, m, 0, c > q ? m : q);
  if (c > q) add_sub<SIMD>(s + q, c - q, s + q, h, nullptr);
  correct(s, m, c);
  if (c > q) std::fill(h, h + q, K()), std::copy(s + q, s + c, h + q), E.assign(h, c, m);
  R.assign(s, c0, m);
  if (c > q) {
   const S a[]= {A, G}, b[]= {R, E};
   r= T.sum(a, b, 2, m, q, c), std::copy(r, r + (c - q), g + m + q);
  }
  R.product(R, G, m, 0, c0), std::copy(s, s + c0, g + m);
 }
}
// u の先頭 n 項の平方根を s[0..n) に書く。r は u[0] の平方根。
// 段の初めに、s は m 項、h = 1 / (2 s) は q = m / 2 項まで分かっていて、H は h の長さ m の変換。s の残りは (u - s^2) h の先頭になる。
// h の方は、s h = 1 / 2 + x^q e とすると、残りが -2 h e の先頭になる。
template <class Conv, class K> void sqrt_to(const K* u, int nu, K r, int n, K* s) {
 using S= Spectrum<Conv, K>;
 constexpr bool SIMD= lanes<Conv, K>;
 const K half= K(2).inv(), c0= half * r.inv();
 s[0]= r;
 for (int i= 1; i < std::min(n, BASE); ++i) s[i]= ((i < nu ? u[i] : K()) - dot(s, s, i, 1, i - 1)) * c0;
 if (n <= BASE) return;
 // どの段の変換も、長さは length(n) / 2 まで。
 typename S::Area area(length(n) / 2, 4);
 S T= area[1], F= area[2], H= area[3];
 K *h= area[0].data(), *w= T.data();
 small_div(&half, 1, s, BASE, BASE / 2, h), H.assign(h, BASE / 2, BASE);
 for (int m= BASE; m < n; m*= 2) {
  const int q= m / 2, c= std::min(m, n - m), l= 2 * m;
  const bool last= S::TRANS && l >= n;
  F.assign(s, m, m);
  if (!last) {
   const K* t= T.times(T.product(F, H, m, q, m), q, H, m, 0, q);
   add_sub<SIMD>(h + q, q, nullptr, nullptr, t), add_sub<SIMD>(h + q, q, h + q, h + q, nullptr), H.assign(h, m, l);
  }
  // w = (u - s^2)[m, m + c)。s^2 の先頭 m 項は u なので、x^m - 1 で割った余りから引けば残る。
  const K* t= T.cyclic(F, F, m, c);
  add_sub<SIMD>(w, c, nullptr, nullptr, t), add_sub<SIMD>(w, std::min(c, nu), w, u, nullptr);
  if (nu > m) add_sub<SIMD>(w, std::min(c, nu - m), w, u + m, nullptr);
  if (!last) t= T.times(w, c, H, l, 0, c), std::copy(t, t + c, s + m);
  else {  // w / (2 s) を前半 (q 項) と後半に分け、長さ m の変換だけで回す
   const int b= std::min(c, q);
   S E(h);
   t= E.times(w, b, H, m, 0, b), std::copy(t, t + b, s + m);
   if (c > q) {
    E.assign(s + m, q, m), t= E.product(E, F, m, q, c);
    add_sub<SIMD>(h, c - q, w + q, nullptr, t), add_sub<SIMD>(h, c - q, h, nullptr, t);
    t= E.times(h, c - q, H, m, 0, c - q), std::copy(t, t + (c - q), s + m + q);
   }
  }
 }
}
// 0 でない c の平方根のうち、値の小さい方を r に入れる。無ければ false。法は奇素数。
// 1 回しか呼ばないので、速い sqrt_mod.hpp (展開すると 8 KB) は読まず、Cipolla の方法を短く書く。
template <class K> bool small_root(K c, K& r) {
 unsigned long long e= K::mod() / 2;
 if (c.pow(e) != K(1)) return false;
 K a= K(), w= -c;
 for (; w != K() && w.pow(e) == K(1); w= a * a - c) a+= K(1);
 // w = a^2 - c が平方でなければ、(a + √w)^{(P + 1) / 2} が c の平方根になる。w = 0 なら a がそうなので、そのまま使う。
 K x= K(1), y= K(), u= a, v= K(1);
 for (++e; e && w != K(); e/= 2) {
  if (e % 2) {
   const K t= x * u + y * v * w;
   y= x * v + y * u, x= t;
  }
  const K t= u * u + v * v * w;
  v*= u + u, u= t;
 }
 r= w == K() ? a : x;
 if (r.val() > K::mod() / 2) r= -r;
 return true;
}
}  // namespace fps_internal

// f の先頭 n 項の逆数 g (f g = 1 mod x^n)。f[0] は逆元を持つこと。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> inv(const std::vector<K>& f, int n) {
 assert(n >= 1 && !f.empty() && f[0] != K());
 std::vector<K> g(n);
 typename Spectrum<Conv, K>::Area area(fps_internal::length(n), 2);
 return fps_internal::inv_to(f.data(), int(f.size()), n, g.data(), area[0], area[1]), g;
}

// p / f の先頭 n 項。f[0] は逆元を持つこと。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> div(const std::vector<K>& p, const std::vector<K>& f, int n) {
 assert(n >= 1 && !f.empty() && f[0] != K());
 std::vector<K> q(n);
 return fps_internal::div_to<Conv>(p.data(), int(p.size()), f.data(), int(f.size()), n, q.data()), q;
}

// f の先頭 n 項の log (f[0] = 1)。θ log f = θ f / f。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> log(const std::vector<K>& f, int n) {
 constexpr bool SIMD= fps_internal::lanes<Conv, K>;
 assert(n >= 1 && !f.empty() && f[0] == K(1));
 const int nf= std::min(int(f.size()), n);
 std::vector<K> g(n);
 mul_index<SIMD>(g.data(), f.data(), nf, 0), fps_internal::div_to<Conv>(g.data(), nf, f.data(), nf, n, g.data()), div_index<SIMD>(g.data() + 1, n - 1, 1);
 return g;
}

// f の先頭 n 項の exp (f[0] = 0)。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> exp(const std::vector<K>& f, int n) {
 assert(n >= 1 && (f.empty() || f[0] == K()));
 const int nf= std::min(int(f.size()), n);
 fps_internal::Buf<K> d(n);
 mul_index<fps_internal::lanes<Conv, K>>(d.data(), f.data(), nf, 0), std::fill(d.begin() + nf, d.end(), K());
 std::vector<K> g(n);
 g[0]= K(1), fps_internal::exp_to<Conv>(d.data(), n, g.data());
 return g;
}

// f の先頭 n 項の k 乗。f[0] = 0 のときは、0 でない最初の次数を v として x^{v k} を外に出し、残り u を exp(k log u) で作る。0^0 は 1 とする。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> pow(const std::vector<K>& f, unsigned long long k, int n) {
 assert(n >= 1);
 std::vector<K> g(n);
 if (k == 0) {
  g[0]= K(1);
  return g;
 }
 int v= 0;
 while (v < int(f.size()) && f[v] == K()) ++v;
 if (v == int(f.size())) return g;                            // f = 0
 if (v > 0 && k > (unsigned long long)(n - 1) / v) return g;  // x^{v k} が n 次以上
 const int s= v * int(k), m= n - s, nu= std::min(int(f.size()) - v, m);
 // θ (k log u) = k θ u / u は u の定数倍で変わらず、そのまま exp_to に渡せる。
 fps_internal::Buf<K> d(m);
 mul_index<fps_internal::lanes<Conv, K>>(d.data(), f.data() + v, nu, 0, K(k)), fps_internal::div_to<Conv>(d.data(), nu, f.data() + v, nu, m, d.data());
 K c= f[v], ck= K(1);
 for (unsigned long long e= k; e; e>>= 1, c*= c)
  if (e & 1) ck*= c;
 g[s]= ck, fps_internal::exp_to<Conv>(d.data(), m, g.data() + s);
 return g;
}

// f の先頭 n 項の平方根。平方根が無ければ空を返す。
// 先頭が 0 のときは、0 でない最初の次数 v が偶数なら x^{v/2} を外に出す (v が奇数なら無い)。
// 残りの定数の平方根は、K が ZMod なら値の小さい方を取り (無ければ空)、それ以外の型では定数が 1 のときだけ扱う。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> sqrt(const std::vector<K>& f, int n) {
 assert(n >= 1);
 int v= 0;
 while (v < int(f.size()) && f[v] == K()) ++v;
 if (v == int(f.size())) return std::vector<K>(n);  // 0 の平方根は 0
 if (v & 1) return {};                             // 位数が奇数なら無い
 std::vector<K> s(n);
 if (v / 2 >= n) return s;
 K r= K(1);
 if constexpr (is_zmod_v<K>) {
  if (!fps_internal::small_root(f[v], r)) return {};
 } else assert(f[v] == K(1));
 return fps_internal::sqrt_to<Conv>(f.data() + v, int(f.size()) - v, r, n - v / 2, s.data() + v / 2), s;
}
}  // namespace fps


// f の合成の逆 g の先頭 n 項 (g[0] = 0)。f(0) = 0、f'(0) != 0。
template <class Conv= convolve_internal::Auto, class K> std::vector<K> compose_inv(const std::vector<K>& f, int n) {
 assert(n >= 1 && !f.empty() && f[0] == K());
 std::vector<K> g(n);
 if (n == 1) return g;
 assert(int(f.size()) >= 2 && f[1] != K());
 const int m= n - 1;
 const K c= f[1].inv();
 std::vector<K> h(n), w(n);
 for (int i= 1; i < n && i < int(f.size()); ++i) h[i]= f[i] * c;
 w[m]= K(1);
 const std::vector<K> a= power_projection<Conv>(h, w, n), iv= inverse_table<K>(n);
 std::vector<K> p(m);
 for (int i= 1; i <= m; ++i) p[m - i]= K(m) * a[i] * iv[i];
 const unsigned long long e= K::mod() - K(m).inv().val();
 const std::vector<K> q= fps::pow<Conv>(p, e, m);
 K s= K(1);
 for (int i= 1; i < n; ++i) s*= c, g[i]= q[i - 1] * s;
 return g;
}


namespace compositional_power_internal {
// f(ax) の先頭 n 項。f は n 項に満たなければ 0 とみなす。
template <class K> std::vector<K> substitute_linear(const std::vector<K>& f, K a, int n) {
 std::vector<K> g(n);
 K p= K(1);
 const int nf= std::min(n, int(f.size()));
 for (int i= 0; i < nf; ++i) g[i]= f[i] * p, p*= a;
 return g;
}
// 微分の先頭 n 項。
template <class K> std::vector<K> derivative(const std::vector<K>& f, int n) {
 std::vector<K> g(n);
 const int top= std::min(n, int(f.size()) - 1);
 for (int i= 0; i < top; ++i) g[i]= f[i + 1] * K(i + 1);
 return g;
}
// a - b の先頭 n 項。
template <class K> std::vector<K> subtract(const std::vector<K>& a, const std::vector<K>& b, int n) {
 std::vector<K> c(n);
 const int na= std::min(n, int(a.size())), nb= std::min(n, int(b.size()));
 for (int i= 0; i < n; ++i) {
  K x= i < na ? a[i] : K(), y= i < nb ? b[i] : K();
  c[i]= x - y;
 }
 return c;
}
// 分母の並び den (すべて 0 でない) の逆元を 1 回の逆元と前後の積で求める。
template <class K> std::vector<K> batch_inverse(const std::vector<K>& den) {
 std::vector<K> pref(den.size() + 1), inv(den.size());
 pref[0]= K(1);
 for (std::size_t i= 0; i < den.size(); ++i) pref[i + 1]= pref[i] * den[i];
 K r= pref.back().inv();
 for (std::size_t i= den.size(); i--;) inv[i]= pref[i] * r, r*= den[i];
 return inv;
}
// P + P' u の先頭 n 項。
template <class Conv, class K> std::vector<K> add_derivative_product(const std::vector<K>& P, const std::vector<K>& u, int n) {
 const std::vector<K> dP= derivative(P, n), t= convolve_range<Conv>(dP, u, 0, n);
 std::vector<K> res(n);
 for (int i= 0; i < n; ++i) res[i]= (i < int(P.size()) ? P[i] : K()) + t[i];
 return res;
}

// 線形化の Newton 法の 1 段 (第 5 章の LinearStep)。f ∘ P ≡ P ∘ (ax) mod x^m から
// f ∘ P ≡ P ∘ (ax) mod x^M (M = min(2m - 1, n)) を目指す。a^{i-1} = 1 の次数 i で h[i] != 0 なら、
// そこで止まって g = i - 1 と更新後の P を返す。
template <class K>
struct LinearStepResult {
 bool stopped;
 std::vector<K> P;
 int t;
};
template <class Conv, class K>
LinearStepResult<K> linear_step(const std::vector<K>& f, const std::vector<K>& P, K a, int m, int n) {
 const int M= std::min(2 * m - 1, n);
 const std::vector<K> Pax= substitute_linear(P, a, M);
 const std::vector<K> E= subtract(compose<Conv>(f, P, M), Pax, M);
 const std::vector<K> h= fps::div<Conv>(E, derivative(Pax, M), M);
 int stop= M;
 {
  K cur= a.pow(m - 1);
  for (int i= m; i < M; ++i, cur*= a)
   if (cur == K(1) && h[i] != K()) {
    stop= i;
    break;
   }
 }
 std::vector<K> u(M), pos_den;
 std::vector<int> pos;
 {
  K cur= a.pow(m - 1);
  for (int i= m; i < stop; ++i, cur*= a)
   if (cur != K(1)) pos.push_back(i), pos_den.push_back(cur - K(1));
 }
 const std::vector<K> inv= batch_inverse(pos_den);
 for (std::size_t k= 0; k < pos.size(); ++k) u[pos[k]]= h[pos[k]] * inv[k];
 std::vector<K> newP= add_derivative_product<Conv>(P, u, M);
 return {stop < M, std::move(newP), stop < M ? stop - 1 : M};
}

// 初期座標 (第 5 章の Seed)。線形化が g+1 次で止まったときの P から c, beta と
// f ∘ J_0 ≡ J_0 ∘ (aB) mod x^{min(n, 2g+2)} (B = x + c x^{g+1} + beta x^{2g+1}) を満たす J_0 を求める。
template <class K>
struct SeedResult {
 K c, beta;
 std::vector<K> J0;
};
template <class Conv, class K>
SeedResult<K> seed(const std::vector<K>& f, K a, const std::vector<K>& P_in, int g, int n) {
 const int M= std::min(2 * g + 2, n);
 const std::vector<K> Pax= substitute_linear(P_in, a, M);
 const std::vector<K> E= subtract(compose<Conv>(f, P_in, M), Pax, M);
 const std::vector<K> h= fps::div<Conv>(E, derivative(Pax, M), M);
 std::vector<K> v(M), w(M), den;
 std::vector<int> pos;
 {
  K cur= a.pow(g);
  for (int i= g + 1; i < M; ++i, cur*= a) {
   if (cur == K(1)) w[i]= h[i];
   else pos.push_back(i), den.push_back(cur - K(1));
  }
 }
 const std::vector<K> inv= batch_inverse(den);
 for (std::size_t k= 0; k < pos.size(); ++k) v[pos[k]]= h[pos[k]] * inv[k];
 const std::vector<K> P= add_derivative_product<Conv>(P_in, v, M);
 const K c= w[g + 1];
 const int lenV= M - g - 1;
 std::vector<K> wsh(lenV);
 for (int i= 0; i < lenV; ++i) wsh[i]= w[g + 1 + i];
 std::vector<K> V= fps::inv<Conv>(wsh, lenV);
 for (K& x: V) x*= c;
 Factorial<K> fact(M);
 const K kg= K(g);
 std::vector<K> T(M);
 for (int i= 0; i < std::min(g, lenV); ++i) T[i]= kg * V[i] * fact.inv(g - i);
 const K beta= g < lenV ? -c * V[g] : K();
 const unsigned long long e= K::mod() - K(g).inv().val();
 const std::vector<K> Tpow= fps::pow<Conv>(T, e, M);
 std::vector<K> H(M);
 for (int i= 1; i < M; ++i) H[i]= Tpow[i - 1];
 const std::vector<K> Linv= compose_inv<Conv>(H, M);
 std::vector<K> J0= compose<Conv>(P, Linv, M);
 return {c, beta, std::move(J0)};
}

// 流れ R_k (第 4 章の Flow)。R_k = x Q(x^g) で、W = Q^{-g} が W + c rho z log W = 1 - g c k z を満たすことを使う。
// 戻り値は x の係数列で、1 + gj 次の項に Q の j 次の係数が入る。k は体の元 (k mod p) を渡す。
template <class Conv, class K>
std::vector<K> flow(K k, int g, K c, K rho, int n) {
 std::vector<K> R(n);
 if (n <= 1) return R;
 const int L= (n - 1 + g - 1) / g;
 std::vector<K> W{ K(1) };
 const K crho= c * rho, gck= K(g) * c * k;
 int l= 1;
 while (l < L) {
  const int l2= std::min(2 * l, L);
  W.resize(l2, K());
  const std::vector<K> logW= fps::log<Conv>(W, l2);
  std::vector<K> P(l2);
  P[0]= W[0] - K(1);
  for (int i= 1; i < l2; ++i) P[i]= W[i] + crho * logW[i - 1];
  P[1]+= gck;
  std::vector<K> den= W;
  den[1]+= crho;
  const std::vector<K> num= convolve_range<Conv>(P, W, 0, l2);
  const std::vector<K> step= fps::div<Conv>(num, den, l2);
  for (int i= 0; i < l2; ++i) W[i]-= step[i];
  l= l2;
 }
 std::vector<K> neglog= fps::log<Conv>(W, L);
 const K neg_invg= -K(g).inv();
 for (K& x: neglog) x*= neg_invg;
 const std::vector<K> Q= fps::exp<Conv>(neglog, L);
 for (int j= 0; j < L; ++j) R[1 + g * j]= Q[j];
 return R;
}

// 次数を g で割った余りが s の列 d = s + gj (0 <= d < M) について、F(D)(pi_s b) の係数 <F, Z_d> を求める。
// Z_d は y の多項式の列で、Z_{d+g} = (c d y - c rho) Z_d + b_{d+g} + c rho b_d、Z_s = b_s を満たす。
// 返り値は j = 0, ..., L - 1 の順に <F, Z_{s+gj}> を並べたもの (F は長さ L)。
// 分割統治は第 6 章の内積の併合で、区間 [l, r) の列を C_r = P C_l + Q とまとめながら、右半分に渡す内積を middle_product で作る。
template <class Conv, class K>
struct FdResidue {
 const std::vector<K>& F;
 const std::vector<K>& b;
 int s, g, L;
 K c, crho;
 std::vector<K> ans;
 [[gnu::always_inline]] int deg_of(int j) const { return s + g * j; }
 [[gnu::always_inline]] K e_of(int j) const {
  const int d= deg_of(j);
  return b[d + g] + crho * b[d];
 }
 std::pair<std::vector<K>, std::vector<K>> rec(int l, int r, const std::vector<K>& p) {
  const int w= r - l;
  if (w == 1) {
   ans[l]= p[0];
   if (l + 1 == L) return { std::vector<K>{ K(1) }, std::vector<K>{ K() } };
   return { std::vector<K>{ -crho, c * K(deg_of(l)) }, std::vector<K>{ e_of(l) } };
  }
  const int m= (l + r) / 2, wl= m - l, wr= r - m;
  const std::vector<K> pl(p.begin(), p.begin() + wl);
  auto [P, Q]= rec(l, m, pl);
  const std::vector<K> Fw(F.begin(), F.begin() + w);
  const std::vector<K> mp1= middle_product<Conv>(p, P), mp2= middle_product<Conv>(Fw, Q);
  std::vector<K> pp(wr);
  for (int i= 0; i < wr; ++i) pp[i]= mp1[i] + (i < int(mp2.size()) ? mp2[i] : K());
  auto [U, V]= rec(m, r, pp);
  std::vector<K> UP= convolve_range<Conv>(U, P, 0, w + 1), UQ= convolve_range<Conv>(U, Q, 0, w);
  UP.resize(w + 1, K()), UQ.resize(w, K());
  for (int i= 0; i < int(V.size()) && i < w; ++i) UQ[i]+= V[i];
  return { std::move(UP), std::move(UQ) };
 }
 std::vector<K> run() {
  ans.assign(L, K());
  std::vector<K> p0(L);
  for (int i= 0; i < L; ++i) p0[i]= F[i] * b[s];
  rec(0, L, p0);
  return std::move(ans);
 }
};
template <class Conv, class K>
std::vector<K> apply_derivation_residue(const std::vector<K>& F, const std::vector<K>& b, int s, int g, K c, K rho, int M) {
 const int L= M <= s ? 0 : (M - 1 - s) / g + 1;
 if (L == 0) return std::vector<K>();
 FdResidue<Conv, K> d{ F, b, s, g, L, c, c * rho, std::vector<K>() };
 return d.run();
}

// 座標の Newton 法の 1 段 (第 6 章の Lift)。f ∘ J ≡ J ∘ S mod x^m の J を、N = min(2m - g - 1, n) まで上げる。
// 補正 u を u = eta v、v ∘ S - v = b (b = h / eta) とし、次数を g で割った余り s ごとに
// v_s = (a^s e^y - 1)^{-1}(D)(pi_s b) (a^s != 1)、または int (y/(e^y - 1))(D)(pi_s b) / eta dx (a^s = 1) を足す。
template <class Conv, class K>
std::vector<K> lift(const std::vector<K>& f, const std::vector<K>& J_in, const std::vector<K>& S, K c, K rho, K a, int g, int m, int n) {
 const int N= std::min(2 * m - g - 1, n);
 const int M= N - g - 1;
 const std::vector<K> fJ= compose<Conv>(f, J_in, N), JS= compose<Conv>(J_in, S, N);
 const std::vector<K> E= subtract(fJ, JS, N);
 const std::vector<K> h= fps::div<Conv>(E, derivative(JS, N), N);
 // b = h / eta = (h / x^{g+1}) (1 + c rho x^g) / c mod x^M。
 const K inv_c= c.inv(), crho= c * rho;
 std::vector<K> b(M);
 for (int i= 0; i < M; ++i) b[i]= h[i + g + 1] * inv_c + rho * h[i + 1];
 Factorial<K> fact(M);
 std::vector<K> v(M);
 K lam= K(1);
 for (int s= 0; s < g; ++s, lam*= a) {
  const int L= M <= s ? 0 : (M - 1 - s) / g + 1;
  if (L == 0) continue;
  std::vector<K> F(L);
  if (lam != K(1)) {
   F[0]= lam - K(1);
   for (int j= 1; j < L; ++j) F[j]= lam * fact.finv(j);
  } else {
   for (int j= 0; j < L; ++j) F[j]= fact.finv(j + 1);
  }
  F= fps::inv<Conv>(F, L);
  const std::vector<K> z= apply_derivation_residue<Conv>(F, b, s, g, c, rho, M);
  for (int j= 0; j < L; ++j) {
   const int i= s + g * j;
   if (lam != K(1)) {
    v[i]+= z[j];
   } else if (i > 0) {
    // [x^i] int z/eta dx = ([x^{i+g}]z + c rho [x^i]z) / (c i)。z は余り s の次数にしか現れない。
    const K numer= (j + 1 < L ? z[j + 1] : K()) + crho * z[j];
    v[i]+= numer * inv_c * fact.inv(i);
   }
  }
 }
 // u = eta v は (1 + c rho x^g) u = c x^{g+1} v を低次から順に解く。
 std::vector<K> u(N);
 for (int i= 0; i < N; ++i) {
  K val= i >= g + 1 && i - g - 1 < M ? c * v[i - g - 1] : K();
  if (i >= g) val-= crho * u[i - g];
  u[i]= val;
 }
 const std::vector<K> dJ= derivative(J_in, N), d2J= derivative(dJ, N);
 const std::vector<K> t1= convolve_range<Conv>(dJ, u, 0, N);
 const std::vector<K> u2= convolve_range<Conv>(u, u, 0, N);
 const std::vector<K> t2= convolve_range<Conv>(d2J, u2, 0, N);
 const K half= K(2).inv();
 std::vector<K> res(N);
 for (int i= 0; i < N; ++i) res[i]= (i < int(J_in.size()) ? J_in[i] : K()) + t1[i] + half * t2[i];
 return res;
}
}  // namespace compositional_power_internal

// f の k 回合成 f^{<k>} mod x^n の n 項。f[0] = 0、f[1] != 0、n < K::mod()。
template <class Conv= convolve_internal::Auto, class K>
std::vector<K> compositional_power(const std::vector<K>& f, unsigned long long k, int n) {
 assert(n >= 1);
 std::vector<K> res(n);
 if (n == 1) return res;
 assert(f.size() >= 2 && f[0] == K() && f[1] != K());
 const K a= f[1], ak= a.pow(k);
 std::vector<K> P{ K(), K(1) };
 int m= 2, t= 0;
 bool stopped= false;
 while (m < n) {
  auto st= compositional_power_internal::linear_step<Conv>(f, P, a, m, n);
  P= std::move(st.P), t= st.t;
  if (st.stopped) {
   stopped= true;
   break;
  }
  m= t;
 }
 if (!stopped) {
  // f^{<k>} = P ∘ (a^k x) ∘ P^{-1} mod x^n。
  const std::vector<K> inner= compositional_power_internal::substitute_linear(P, ak, n);
  const std::vector<K> Pinv= compose_inv<Conv>(P, n);
  return compose<Conv>(inner, Pinv, n);
 }
 const int g= t;
 auto sd= compositional_power_internal::seed<Conv>(f, a, P, g, n);
 const K c= sd.c, beta= sd.beta;
 const K rho= K(g + 1) * K(2).inv() - beta / (c * c);
 std::vector<K> J= std::move(sd.J0), S= compositional_power_internal::flow<Conv>(K(1), g, c, rho, n);
 for (K& x: S) x*= a;
 int m2= std::min(n, 2 * g + 2);
 while (m2 < n) {
  J= compositional_power_internal::lift<Conv>(f, J, S, c, rho, a, g, m2, n);
  m2= std::min(n, 2 * m2 - g - 1);
 }
 std::vector<K> Sk= compositional_power_internal::flow<Conv>(K(k), g, c, rho, n);
 for (K& x: Sk) x*= ak;
 const std::vector<K> inner= compose<Conv>(J, Sk, n);
 const std::vector<K> Jinv= compose_inv<Conv>(J, n);
 return compose<Conv>(inner, Jinv, n);
}

inline std::vector<unsigned> run(int n, unsigned long long k, const std::vector<unsigned>& f) {
  using Z = ZMod<998244353>;
  std::vector<Z> g(n);
  for (int i = 0; i < n; ++i) g[i] = Z::raw(f[i]);
  const std::vector<Z> r = compositional_power(g, k, n);
  std::vector<unsigned> res(n);
  for (int i = 0; i < n; ++i) res[i] = r[i].val();
  return res;
}
