// 期待出力を作る参照実装。submissions/lib-neo.cpp を pj bundle で 1 ファイルに展開して固定したもの (2026-12-26)。
// NeoLibrary を直しても変わらないので、直したあとの提出はこれと比べられる。
// 小さい入力では brute.cpp と突き合わせてある (pj testdata crosscheck)。
#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#include <bits/allocator.h>
#pragma GCC target("sse3,ssse3,sse4.1,sse4.2,popcnt,cx16,sahf,avx,avx2,bmi,bmi2,fma,f16c,lzcnt,movbe,pclmul,vpclmulqdq")
#endif

// NeoLibrary の krawtchouk_transform (neo/base/core/poly/krawtchouk_transform.hpp) を使う。
// 遷移行列の固有関数が Krawtchouk 多項式なので、Krawtchouk 変換したあとに固有値 (1 - 2j/N)^K を掛けて戻す。
// 入出力は NeoLibrary の Scanner と Printer。
#include <cstdint>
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

// Krawtchouk 変換。
// 長さ d = N + 1 の列 f を、Σ_i f_i (1 - x)^i (1 + x)^(N - i) の係数列に移す。
//   krawtchouk_transform<Conv>(f)           // 変換した係数列 (f と同じ長さ)。空列なら空を返す
//   inverse_krawtchouk_transform<Conv>(f)   // 変換を元に戻す (2^N で割ったもの)
// 手間はテイラーシフトを 2 回呼ぶ O(M(d)) で、M は畳み込みの手間。
// K は体で、|f| は法 (標数) より小さいこと。
// 核はテンプレート引数 Conv で受け、省くと include した核のうち K を受け持つ既定の核になる。
#include <algorithm>
#include <cstddef>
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

// 多項式のテイラーシフト f(x + c)。f の全体 (次数 + 1 項) を返す。
// f(x+c) = Σ_j x^j/j! · Σ_{i>=j} a_i i! c^{i-j}/(i-j)! で、後ろの和は 1 回の畳み込み。
// 核はテンプレート引数 Conv で受け、畳み込みの共通の口 (convolve.hpp) の convolve に渡す。
// K は体で、|f| は法 (標数) より小さいこと (1/j! を使う)。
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


template <class Conv= convolve_internal::Auto, class K>
std::vector<K> taylor_shift(const std::vector<K>& f, K c) {
 const int n= int(f.size());
 if (n == 0 || c == K()) return f;
 std::vector<K> fact(n), ifact(n), a(n), b(n);
 running_product_internal::factorials(fact.data(), ifact.data(), n);
 b[0]= K(1);
 running_product_internal::prefix(b.data() + 1, n - 1, K(1), [&](int) { return c; });  // b[k] = c^k
 for (int k= 0; k < n; ++k) b[k]*= ifact[k];
 // A[i] = a_{n-1-i} (n-1-i)!、B[k] = c^k / k!。(A * B)[n-1-j] = Σ_{i>=j} a_i i! c^{i-j}/(i-j)!。
 for (int i= 0; i < n; ++i) a[i]= f[n - 1 - i] * fact[n - 1 - i];
 const std::vector<K> t= convolve<Conv>(a, b);
 std::vector<K> g(n);
 for (int j= 0; j < n; ++j) g[j]= t[n - 1 - j] * ifact[j];
 return g;
}


namespace krawtchouk_internal {
template <class K> K power(K a, std::size_t e) {
 K r= K(1);
 for (; e; e>>= 1) {
  if (e & 1) r*= a;
  a*= a;
 }
 return r;
}
}  // namespace krawtchouk_internal

template <class Conv= convolve_internal::Auto, class K>
std::vector<K> krawtchouk_transform(const std::vector<K>& f) {
 const int n= int(f.size()) - 1;
 if (n < 0) return {};
 // y = (1 - x)/(1 + x) とおくと (1 + x)^N f(y) = Σ_i f_i (1 - x)^i (1 + x)^(N - i) になる。
 // y - 1 = -2x/(1 + x) なので、f(1 + y) の係数に (-2)^i を掛けて逆順に並べ、x を 1 だけずらして x の係数に戻し、逆順に読む。
 const std::vector<K> shifted= taylor_shift<Conv>(f, K(1));
 std::vector<K> mirror(f.size());
 K scale= K(1);
 for (int i= 0; i <= n; ++i) mirror[n - i]= shifted[i] * scale, scale*= K(-2);
 std::vector<K> composed= taylor_shift<Conv>(mirror, K(1));
 std::reverse(composed.begin(), composed.end());
 return composed;
}

template <class Conv= convolve_internal::Auto, class K>
std::vector<K> inverse_krawtchouk_transform(const std::vector<K>& f) {
 if (f.empty()) return {};
 std::vector<K> res= krawtchouk_transform<Conv>(f);
 const K inv_two= K(2).inv();
 const K scale= krawtchouk_internal::power(inv_two, f.size() - 1);
 for (K& x: res) x*= scale;
 return res;
}

int main() {
  using Z = ZMod<998244353>;
  Scanner in;
  Printer out;
  int n;
  std::uint64_t k;
  in >> n >> k;
  const Z inv_total = Z(1000000000 % 998244353).inv();
  std::vector<Z> p(n + 1);
  for (Z &x : p) {
    std::uint32_t a;
    in >> a;
    x = Z(a) * inv_total;
  }
  std::vector<Z> spectral = krawtchouk_transform(p);
  const Z inv_n = Z(n).inv();
  for (int j = 0; j <= n; ++j) {
    const Z eigen = Z(1) - Z(2u * j) * inv_n;
    spectral[j] *= eigen.pow(k);
  }
  const std::vector<Z> answer = inverse_krawtchouk_transform(spectral);
  for (int i = 0; i <= n; ++i) {
    if (i) out << ' ';
    out << answer[i];
  }
  out << '\n';
}
