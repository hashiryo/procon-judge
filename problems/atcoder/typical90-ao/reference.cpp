// 期待出力を作る参照実装。submissions/lib-neo.cpp を pj bundle で 1 ファイルに展開して固定したもの (2026-12-26)。
// NeoLibrary を直しても変わらないので、直したあとの提出はこれと比べられる。
// 小さい入力では brute.cpp と突き合わせてある (pj testdata crosscheck)。
#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#include <bits/allocator.h>
#pragma GCC target("sse3,ssse3,sse4.1,sse4.2,popcnt,cx16,sahf,avx,avx2,bmi,bmi2,fma,f16c,lzcnt,movbe,pclmul,vpclmulqdq")
#endif

// NeoLibrary の Convex (neo/base/core/geo/Convex.hpp) で凸包を作り、lattice_polygon_points
// (neo/base/core/geo/lattice_polygon.hpp、sirkit の写し) で内部と境界の格子点の数を Pick の定理で求める。
// その数から、もとからある杭の本数 n を引く。入出力は NeoLibrary の Scanner と Printer。
#include <cstdint>
#include <utility>
#include <vector>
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

#include <algorithm>
#include <bit>
#include <type_traits>
#include <algorithm>
#include <cassert>
#include <limits>
#include <vector>
#include <algorithm>
#include <cmath>
#include <vector>
#include <cassert>
#include <cmath>
#include <tuple>
#include <vector>
#include <cmath>
#include <istream>
#include <ostream>
#include <type_traits>
// 2 次元の点。K は整数でも浮動小数でもよい。整数なら dot と cross を 1 段広い型 (int -> long long -> __int128)
// で計算するので、判定は exact になる。浮動小数なら sgn を EPS で判定する。
// 比較 (operator< と operator==) は座標の比較そのもので、EPS を入れない。並べ替えの順序が推移的であることと、
// 同じ座標の点を重複として扱うことを優先する。位置の判定は sgn(cross(...)) のように sgn を通して書く。
namespace geo_internal {
// in から >> で K が読めるか。幾何の型の read は、Scanner と istream の両方から使えるようこの形にする。
// std::string_view は >> を持たないので、Scanner のトークン 1 つの read(std::string_view) とは取り違えない。
template <class In, class K> constexpr bool has_extract_v= requires(In& in, K& v) { in >> v; };
// out に << で K が書けるか。write を ostream と Printer の両方から使えるようにする見分け。
template <class Out, class K> constexpr bool has_insert_v= requires(Out& out, const K& v) { out << v; };
template <class K> struct wide {
 using type= K;
};
template <> struct wide<char> {
 using type= short;
};
template <> struct wide<unsigned char> {
 using type= unsigned short;
};
template <> struct wide<short> {
 using type= int;
};
template <> struct wide<unsigned short> {
 using type= unsigned;
};
template <> struct wide<int> {
 using type= long long;
};
template <> struct wide<unsigned> {
 using type= unsigned long long;
};
template <> struct wide<long long> {
 using type= __int128;
};
template <> struct wide<unsigned long long> {
 using type= unsigned __int128;
};
template <> struct wide<float> {
 using type= double;
};
template <> struct wide<double> {
 using type= long double;
};
}
template <class K> using wide_t= typename geo_internal::wide<K>::type;
// x の符号。浮動小数は絶対値が EPS 以下なら 0 とみなす。
template <class K> constexpr int sgn(K x) {
 if constexpr(std::is_floating_point_v<K>) {
  constexpr K eps= K(1e-9);
  return x < -eps ? -1 : x > eps;
 } else return x < 0 ? -1 : x > 0;
}
template <class K> struct Point {
 K x, y;
 constexpr Point(K x= K(), K y= K()): x(x), y(y) {}
 constexpr Point& operator+=(const Point& p) { return x+= p.x, y+= p.y, *this; }
 constexpr Point& operator-=(const Point& p) { return x-= p.x, y-= p.y, *this; }
 constexpr Point& operator*=(K a) { return x*= a, y*= a, *this; }
 constexpr Point& operator/=(K a) { return x/= a, y/= a, *this; }
 constexpr Point operator+(const Point& p) const { return {x + p.x, y + p.y}; }
 constexpr Point operator-(const Point& p) const { return {x - p.x, y - p.y}; }
 constexpr Point operator*(K a) const { return {x * a, y * a}; }
 constexpr Point operator/(K a) const { return {x / a, y / a}; }
 friend constexpr Point operator*(K a, const Point& p) { return {a * p.x, a * p.y}; }
 constexpr Point operator-() const { return {-x, -y}; }
 // 90 度回す。
 constexpr Point operator!() const { return {-y, x}; }
 constexpr bool operator<(const Point& p) const { return x != p.x ? x < p.x : y < p.y; }
 constexpr bool operator>(const Point& p) const { return p < *this; }
 constexpr bool operator<=(const Point& p) const { return !(p < *this); }
 constexpr bool operator>=(const Point& p) const { return !(*this < p); }
 constexpr bool operator==(const Point& p) const { return x == p.x && y == p.y; }
 constexpr bool operator!=(const Point& p) const { return x != p.x || y != p.y; }
 // in から x、y の順に >> で読む。Scanner と istream のどちらも In になれる。
 template <class In> requires(geo_internal::has_extract_v<In, K>) static Point read(In& in) {
  Point p;
  in >> p.x >> p.y;
  return p;
 }
 // out に "x y" の形で << で書く。ostream と Printer のどちらも Out になれる。
 template <class Out> requires(geo_internal::has_insert_v<Out, K>) void write(Out& out) const { out << x << ' ' << y; }
 friend std::istream& operator>>(std::istream& is, Point& p) {
  p= read(is);
  return is;
 }
 friend std::ostream& operator<<(std::ostream& os, const Point& p) {
  p.write(os);
  return os;
 }
};
template <class K> constexpr wide_t<K> dot(const Point<K>& p, const Point<K>& q) {
 return wide_t<K>(p.x) * q.x + wide_t<K>(p.y) * q.y;
}
// 左に曲がる (反時計回り) なら正、右なら負。
template <class K> constexpr wide_t<K> cross(const Point<K>& p, const Point<K>& q) {
 return wide_t<K>(p.x) * q.y - wide_t<K>(p.y) * q.x;
}
template <class K> constexpr wide_t<K> norm2(const Point<K>& p) { return dot(p, p); }
template <class K> constexpr wide_t<K> dist2(const Point<K>& p, const Point<K>& q) { return norm2(p - q); }
template <class K> long double dist(const Point<K>& p, const Point<K>& q) { return std::sqrt((long double)dist2(p, q)); }
// アフィン変換。p -> A p + b。
template <class K> struct Line;
template <class K> struct Segment;
template <class K> class Polygon;
template <class K> struct Convex;
template <class K> struct Affine {
 K a00= 1, a01= 0, a10= 0, a11= 1;
 Point<K> b;
 constexpr Point<K> operator()(const Point<K>& p) const { return {a00 * p.x + a01 * p.y + b.x, a10 * p.x + a11 * p.y + b.y}; }
 constexpr Affine operator*(const Affine& r) const {
  return {a00 * r.a00 + a01 * r.a10, a00 * r.a01 + a01 * r.a11, a10 * r.a00 + a11 * r.a10, a10 * r.a01 + a11 * r.a11, (*this)(r.b)};
 }
 Line<K> operator()(const Line<K>& l) const;
 Segment<K> operator()(const Segment<K>& s) const;
 Polygon<K> operator()(const Polygon<K>& g) const;
 Convex<K> operator()(const Convex<K>& c) const;
};
enum class Ccw : int { counter_clockwise= 0, clockwise= 1, online_back= 2, online_front= 3, on_segment= 4 };
constexpr const char* ccw_name(Ccw c) {
 switch(c) {
  case Ccw::counter_clockwise: return "COUNTER_CLOCKWISE";
  case Ccw::clockwise: return "CLOCKWISE";
  case Ccw::online_back: return "ONLINE_BACK";
  case Ccw::online_front: return "ONLINE_FRONT";
  default: return "ON_SEGMENT";
 }
}
inline std::ostream& operator<<(std::ostream& os, Ccw c) { return os << ccw_name(c); }
// p0 -> p1 -> p2 の向き。浮動小数は外積を正規化してから sgn を通す。
template <class K> Ccw ccw(const Point<K>& p0, const Point<K>& p1, const Point<K>& p2) {
 Point<K> a= p1 - p0, b= p2 - p0;
 int s;
 if constexpr(std::is_floating_point_v<K>) s= sgn(sgn(cross(a, b) / std::sqrt((long double)norm2(a) * (long double)norm2(b))));
 else s= sgn(cross(a, b));
 if(s) return s > 0 ? Ccw::counter_clockwise : Ccw::clockwise;
 auto d= dot(a, b);
 if(sgn(d) < 0) return Ccw::online_back;
 return sgn(d - norm2(a)) > 0 ? Ccw::online_front : Ccw::on_segment;
}

// 直線 p + t d。where は左側が +1、上 (直線上) が 0、右側が -1。
template <class K> struct Line {
 using P= Point<K>;
 P p, d;
 Line() {}
 Line(const P& p, const P& d): p(p), d(d) { assert(sgn(norm2(d))); }
 // ax + by + c = 0。ax + by + c > 0 が左側。
 Line(K a, K b, K c) {
  int sa= sgn(a), sb= sgn(b);
  assert(sa || sb);
  d= P{b, -a};
  p= sb ? P{0, -c / b} : P{-c / a, 0};
 }
 bool operator==(const Line& l) const { return !sgn(cross(d, l.d)) && !where(l.p); }
 bool operator!=(const Line& l) const { return sgn(cross(d, l.d)) || where(l.p); }
 int where(const P& q) const { return sgn(cross(d, q - p)); }
 P project(const P& q) const { return p + dot(q - p, d) / norm2(d) * d; }
 std::tuple<K, K, K> coef() const { return {-d.y, d.x, cross(p, d)}; }
 // in から直線が通る 2 点を >> で読み、その 2 点を通る直線にする (line_through と同じ)。
 template <class In> requires(geo_internal::has_extract_v<In, K>) static Line read(In& in) {
  P a, b;
  in >> a >> b;
  return Line(a, b - a);
 }
 // out に直線が通る 2 点 (p と p + d) を "x1 y1 x2 y2" の形で << で書く。
 template <class Out> requires(geo_internal::has_insert_v<Out, K>) void write(Out& out) const { out << p << ' ' << p + d; }
 friend std::istream& operator>>(std::istream& is, Line& l) {
  l= read(is);
  return is;
 }
 friend std::ostream& operator<<(std::ostream& os, const Line& l) {
  l.write(os);
  return os;
 }
};
template <class K> Line<K> line_through(const Point<K>& p, const Point<K>& q) { return Line<K>(p, q - p); }
template <class K> bool is_parallel(const Line<K>& l, const Line<K>& m) { return !sgn(cross(l.d, m.d)); }
template <class K> bool is_orthogonal(const Line<K>& l, const Line<K>& m) { return !sgn(dot(l.d, m.d)); }
// 1 点で交わるならその点、平行で交わらないなら空、同じ直線なら 2 点。
template <class K> std::vector<Point<K>> cross_points(const Line<K>& l, const Line<K>& m) {
 K a= cross(m.d, l.d), b= cross(l.p - m.p, l.d);
 if(sgn(a)) return {m.p + b / a * m.d};
 if(sgn(b)) return {};
 return {m.p, m.p + m.d};
}
// p と q の垂直二等分線。
template <class K> Line<K> bisector(const Point<K>& p, const Point<K>& q) { return Line<K>((p + q) / 2, !(q - p)); }
template <class K> wide_t<K> dist2(const Line<K>& l, const Point<K>& p) {
 auto a= cross(l.d, p - l.p);
 return a * a / norm2(l.d);
}
template <class K> wide_t<K> dist2(const Point<K>& p, const Line<K>& l) { return dist2(l, p); }
template <class K> wide_t<K> dist2(const Line<K>& l, const Line<K>& m) { return is_parallel(l, m) ? dist2(l, m.p) : 0; }
template <class K> long double dist(const Line<K>& l, const Point<K>& p) { return std::sqrt((long double)dist2(l, p)); }
template <class K> long double dist(const Point<K>& p, const Line<K>& l) { return dist(l, p); }
// 直線 l に対する折り返し。
template <class K> Affine<K> reflect(const Line<K>& l) {
 K a= l.d.x * l.d.x, b= l.d.x * l.d.y * 2, c= l.d.y * l.d.y, d= a + c;
 a/= d, b/= d, c/= d, d= a - c;
 return {d, b, b, -d, Point<K>{c * 2 * l.p.x - b * l.p.y, a * 2 * l.p.y - b * l.p.x}};
}
template <class K> Line<K> Affine<K>::operator()(const Line<K>& l) const { return line_through((*this)(l.p), (*this)(l.p + l.d)); }

// 線分 p q。
template <class K> struct Segment {
 using P= Point<K>;
 P p, q;
 Segment() {}
 Segment(const P& p, const P& q): p(p), q(q) {}
 bool operator==(const Segment& s) const { return (p == s.p && q == s.q) || (p == s.q && q == s.p); }
 bool operator!=(const Segment& s) const { return !(*this == s); }
 bool on(const P& r) const { return ccw(p, q, r) == Ccw::on_segment; }
 P& operator[](int i) { return i ? q : p; }
 const P& operator[](int i) const { return i ? q : p; }
 long double length() const { return std::sqrt((long double)dist2(p, q)); }
 P closest_point(const P& r) const {
  P d= q - p;
  K a= dot(r - p, d), b;
  return sgn(a) > 0 ? sgn(a - (b= norm2(d))) < 0 ? p + a / b * d : q : p;
 }
 // in から p、q の 2 点を >> で読む。
 template <class In> requires(geo_internal::has_extract_v<In, K>) static Segment read(In& in) {
  Segment s;
  in >> s.p >> s.q;
  return s;
 }
 // out に p、q の 2 点を "px py qx qy" の形で << で書く。
 template <class Out> requires(geo_internal::has_insert_v<Out, K>) void write(Out& out) const { out << p << ' ' << q; }
 friend std::istream& operator>>(std::istream& is, Segment& s) {
  s= read(is);
  return is;
 }
 friend std::ostream& operator<<(std::ostream& os, const Segment& s) {
  s.write(os);
  return os;
 }
};
// 1 点で交わるならその点、交わらないなら空、同じ直線なら 2 点。
template <class K> std::vector<Point<K>> cross_points(const Segment<K>& s, const Line<K>& l) {
 Point<K> d= s.q - s.p;
 K a= cross(d, l.d), b= cross(l.p - s.p, l.d);
 if(sgn(a)) {
  if(b/= a; sgn(b) < 0 || sgn(b - 1) > 0) return {};
  else return {s.p + b * d};
 }
 if(sgn(b)) return {};
 return {s.p, s.q};
}
template <class K> std::vector<Point<K>> cross_points(const Line<K>& l, const Segment<K>& s) { return cross_points(s, l); }
// 1 点で交わるならその点、交わらないなら空、同じ直線なら重なりの端点。
template <class K> std::vector<Point<K>> cross_points(const Segment<K>& s, const Segment<K>& t) {
 Point<K> d= s.q - s.p, e= t.q - t.p;
 K a= cross(d, e), b= cross(t.p - s.p, e);
 if(sgn(a)) {
  if(b/= a; sgn(b) < 0 || sgn(b - 1) > 0) return {};
  if(b= cross(d, s.p - t.p) / a; sgn(b) < 0 || sgn(b - 1) > 0) return {};
  return {t.p + b * e};
 }
 if(sgn(b)) return {};
 std::vector<Point<K>> ps;
 auto insert_if_possible= [&](const Point<K>& p) {
  for(auto q: ps)
   if(p == q) return;
  ps.emplace_back(p);
 };
 if(sgn(dot(t.p - s.p, t.q - s.p)) <= 0) insert_if_possible(s.p);
 if(sgn(dot(t.p - s.q, t.q - s.q)) <= 0) insert_if_possible(s.q);
 if(sgn(dot(s.p - t.p, s.q - t.p)) <= 0) insert_if_possible(t.p);
 if(sgn(dot(s.p - t.q, s.q - t.q)) <= 0) insert_if_possible(t.q);
 return ps;
}
enum class Intersection { crossing, touching, disjoint, overlap };
template <class K> Intersection intersection(const Segment<K>& s, const Segment<K>& t) {
 auto cp= cross_points(s, t);
 if(cp.size() == 0) return Intersection::disjoint;
 if(cp.size() == 2) return Intersection::overlap;
 // 端点かどうかは距離で見る。浮動小数では、交点が端点と計算誤差だけずれるので、座標の == では足りない。
 auto at_end= [&](const Point<K>& q) { return !sgn(dist2(cp[0], q)); };
 return at_end(s.p) || at_end(s.q) || at_end(t.p) || at_end(t.q) ? Intersection::touching : Intersection::crossing;
}
template <class K> wide_t<K> dist2(const Segment<K>& s, const Point<K>& p) { return dist2(p, s.closest_point(p)); }
template <class K> wide_t<K> dist2(const Point<K>& p, const Segment<K>& s) { return dist2(s, p); }
template <class K> wide_t<K> dist2(const Segment<K>& s, const Line<K>& l) { return cross_points(s, l).size() ? 0 : std::min(dist2(s.p, l), dist2(s.q, l)); }
template <class K> wide_t<K> dist2(const Line<K>& l, const Segment<K>& s) { return dist2(s, l); }
template <class K> wide_t<K> dist2(const Segment<K>& s, const Segment<K>& t) { return cross_points(s, t).size() ? 0 : std::min({dist2(s, t.p), dist2(s, t.q), dist2(t, s.p), dist2(t, s.q)}); }
template <class K> long double dist(const Segment<K>& s, const Point<K>& p) { return std::sqrt((long double)dist2(s, p)); }
template <class K> long double dist(const Point<K>& p, const Segment<K>& s) { return dist(s, p); }
template <class K> long double dist(const Segment<K>& s, const Segment<K>& t) { return std::sqrt((long double)dist2(s, t)); }
template <class K> Segment<K> Affine<K>::operator()(const Segment<K>& s) const { return {(*this)(s.p), (*this)(s.q)}; }

#include <algorithm>
#include <vector>
// 列を昇順に並べ、重複を除く。compress の核 (AVX2 のネットワーク) は、小さい列や 64 bit の型では std::sort より重いことが
// あるので、値の列を並べて重複を除くだけの所はこちらを使う。std::sort と std::unique と erase をその場で書いたのと同じで、
// 展開されれば機械語も変わらない。
// [first, last) を並べ、重複を除いた終わりを返す版 (残すべきでない要素は前に詰めるだけで、列は縮めない)。
template <class It> [[gnu::always_inline]] inline It sort_unique(It first, It last) {
 std::sort(first, last);
 return std::unique(first, last);
}
// 列 a を並べ、重複を除いて縮める。
template <class T> [[gnu::always_inline]] inline void sort_unique(std::vector<T>& a) {
 std::sort(a.begin(), a.end());
 a.erase(std::unique(a.begin(), a.end()), a.end());
}
// 比べ方 cmp で並べ、cmp の同値 (どちらも小さくない) どうしを同じとみなして除く。
template <class T, class Cmp> [[gnu::always_inline]] inline void sort_unique(std::vector<T>& a, Cmp cmp) {
 std::sort(a.begin(), a.end(), cmp);
 a.erase(std::unique(a.begin(), a.end(), [&](const T& x, const T& y) { return !cmp(x, y) && !cmp(y, x); }), a.end());
}

// 反時計回りの多角形。area は 2 倍の面積を 2 で割ったもので、整数なら切り捨て、area2 は 2 倍の面積。
template <class K> class Polygon {
 using P= Point<K>;
 wide_t<K> a2= 0;
protected:
 std::vector<P> dat;
 void build() {
  if(dat.empty()) return;
  const P p0= dat[0];
  a2= 0;
  for(int i= this->size(); --i;) a2+= cross(dat[i - 1] - p0, dat[i] - p0);
  if(a2 < 0) std::reverse(dat.begin(), dat.end()), a2= -a2;
 }
 template <int opp> bool contain(const Segment<K>& s) const {
  assert(dat.size());
  if(where(s.p) == opp || where(s.q) == opp) return false;
  std::vector<P> ps, qs;
  for(const auto& e: edges())
   if(auto cp= cross_points(s, e); cp.size()) ps.insert(ps.end(), cp.begin(), cp.end());
  if(ps.empty()) return true;
  sort_unique(ps);
  for(int i= ps.size(); --i;) qs.emplace_back((ps[i] + ps[i - 1]) / 2);
  for(const auto& q: qs)
   if(where(q) == opp) return false;
  return true;
 }
public:
 Polygon() {}
 Polygon(const std::vector<P>& ps): dat(ps) { build(); }
 int prev(int i) const { return i ? i - 1 : (int)this->size() - 1; }
 int next(int i) const { return i + 1 >= (int)this->size() ? 0 : i + 1; }
 const P& operator[](int i) const { return dat[i]; }
 auto begin() const { return dat.begin(); }
 auto end() const { return dat.end(); }
 std::size_t size() const { return dat.size(); }
 std::vector<Segment<K>> edges() const {
  std::vector<Segment<K>> es;
  for(int i= 0, e= dat.size(); i < e; ++i) es.emplace_back(dat[i], dat[next(i)]);
  return es;
 }
 bool is_convex() const {
  assert(dat.size());
  for(int i= dat.size(); i--;)
   if(P a= dat[i], b= a - dat[prev(i)], c= dat[next(i)] - a; sgn(cross(b, c)) < 0) return false;
  return true;
 }
 wide_t<K> area() const { return a2 / 2; }
 wide_t<K> area2() const { return a2; }
 // +1: 内, 0: 周上, -1: 外
 int where(const P& p) const {
  assert(dat.size());
  bool in= false;
  for(int i= dat.size(); i--;) {
   Point<K> a= dat[i] - p, b= dat[next(i)] - p;
   if(a.y > b.y) std::swap(a, b);
   int s= sgn(cross(a, b));
   if(!s && sgn(dot(a, b)) <= 0) return 0;
   if(s < 0 && sgn(a.y) <= 0 && 0 < sgn(b.y)) in= !in;
  }
  return in ? 1 : -1;
 }
 bool in(const Segment<K>& s) const { return contain<-1>(s); }
 bool out(const Segment<K>& s) const { return contain<+1>(s); }
};
template <class K> wide_t<K> dist2(const Polygon<K>& g, const Point<K>& p) {
 if(g.where(p) != -1) return 0;
 auto ret= std::numeric_limits<wide_t<K>>::max();
 for(const auto& e: g.edges()) ret= std::min(ret, dist2(e, p));
 return ret;
}
template <class K> wide_t<K> dist2(const Point<K>& p, const Polygon<K>& g) { return dist2(g, p); }
template <class K> wide_t<K> dist2(const Polygon<K>& g, const Line<K>& l) {
 auto ret= std::numeric_limits<wide_t<K>>::max();
 for(const auto& e: g.edges()) ret= std::min(ret, dist2(e, l));
 return ret;
}
template <class K> wide_t<K> dist2(const Line<K>& l, const Polygon<K>& g) { return dist2(g, l); }
template <class K> wide_t<K> dist2(const Polygon<K>& g, const Segment<K>& s) {
 if(g.where(s.p) != -1 || g.where(s.q) != -1) return 0;
 auto ret= std::numeric_limits<wide_t<K>>::max();
 for(const auto& e: g.edges()) ret= std::min(ret, dist2(e, s));
 return ret;
}
template <class K> wide_t<K> dist2(const Segment<K>& s, const Polygon<K>& g) { return dist2(g, s); }
template <class K> wide_t<K> dist2(const Polygon<K>& g, const Polygon<K>& h) {
 auto ret= std::numeric_limits<wide_t<K>>::max();
 for(const auto& e: g.edges()) ret= std::min(ret, dist2(h, e));
 return ret;
}
template <class K> long double dist(const Polygon<K>& g, const Point<K>& p) { return std::sqrt((long double)dist2(g, p)); }
template <class K> long double dist(const Point<K>& p, const Polygon<K>& g) { return dist(g, p); }
template <class K> Polygon<K> Affine<K>::operator()(const Polygon<K>& g) const {
 std::vector<Point<K>> ps;
 for(const auto& p: g) ps.emplace_back((*this)(p));
 return Polygon<K>(ps);
}

#include <cassert>
#include <limits>
#include <type_traits>
#include <utility>
// 周期 n の数列 f (f(i + n) = f(i)) の極小点と極大点を Fibonacci 探索で求める。
// 記事 AtCoder Algorithm Lectures「極値探索アルゴリズム」の 6.1 節の核 (l, m, r) を、
// 9.2 節の周期版の初期値で使う。f(i-1) >= f(i) <= f(i+1) (添字は n を法とし、等号を含む) を
// 満たす i を極小点といい、極大点は不等号を逆にしたもの。単峰な周期数列なら最小点 (最大点) を返す。
// f (または less) を呼ぶ回数は、F_k >= n となる最小の k 以下。n = 1 は 0 を返す。
// n は max_period = 2880067194370816120 (F_90) 以下に限る (2n、n + F_{k+1}、l + r - m が long long に収まる上限)。
namespace periodic_search_internal {
// 周期 n の上限。2n、n + F_{k+1}、l + r - m が long long に収まる最大の n。
// n = F_90 = 2880067194370816120 のとき n + F_{91} = F_92 = 7540113804746346429 で long long に収まり、
// n = F_90 + 1 では n + F_92 が F_93 = 12200160415121876738 を超える。
inline constexpr long long max_period= 2880067194370816120LL;
// 記事 6.1 の Fibonacci_Search_For_Fibonacci_Length(l, m, r, f)。
// g(l) >= g(m) <= g(r) (MAX では不等号を逆にしたもの) と、
// (m - l, r - m) が隣り合う Fibonacci 数であることを前提にする。
// f は [0, 2n] の外でも呼ばれ、その外では +∞ (MAX では −∞) を返すこと。
// 返すのは (m, g(m))。
template <bool MAX, class F> [[gnu::always_inline]] inline auto fib_search(long long l, long long m, long long r, const F& f) {
 using T= std::decay_t<decltype(f(m))>;
 T fm= f(m);
 while(r - l > 2) {
  // r >= m なので r - m は負にならず、l + (r - m) は r 以下。l + r を先に足すと、
  // l と r がともに n の近くにあるとき long long からあふれる。
  long long x= l + (r - m);
  T val= f(x);
  bool better;
  if constexpr(MAX) better= val > fm;
  else better= val < fm;
  if(better) std::swap(m, x), fm= std::move(val);
  if(x < m) l= x;
  else r= x;
 }
 return std::pair<long long, T>{m, std::move(fm)};
}
// F_k >= n となる最小の k と、その次の F_{k+1} を (F_k, F_{k+1}) で返す。
[[gnu::always_inline]] inline std::pair<long long, long long> fibonacci_length(long long n) {
 long long a= 1, b= 1;  // (F_1, F_2)
 while(a < n) {
  long long t= a + b;
  a= b, b= t;
 }
 return {a, b};
}
// 値を作らずに less(i, j) = f(i) < f(j) だけで比べるための、g(i) の代わりの値。
// out は周期の外 (0 <= i <= 2n でない) を表し、+∞ か −∞ として振る舞う。
template <class Less> struct less_value {
 const Less* less;
 long long i;
 bool out;
};
template <class Less> [[gnu::always_inline]] inline bool operator<(const less_value<Less>& x, const less_value<Less>& y) {
 if(x.out) return false;
 if(y.out) return true;
 return (*x.less)(x.i, y.i);
}
template <class Less> [[gnu::always_inline]] inline bool operator>(const less_value<Less>& x, const less_value<Less>& y) {
 if(x.out) return false;
 if(y.out) return true;
 return (*y.less)(y.i, x.i);
}
// g(i) = f(i mod n) (0 <= i <= 2n)、それ以外は +∞ (MAX では −∞)。
// g は周期 n なので、i と i + n がともに評価されることがある。同じ添字を f に 2 度渡さないよう、
// 一度取った値を覚えて使い回す (記事 3 章)。評価点の数は F_k >= n の k 以下なので、表は 100 個で足りる。
template <bool MAX, class F> [[gnu::always_inline]] inline auto periodic_search(const F& f, long long n) {
 using T= std::decay_t<decltype(f(0LL))>;
 assert(n >= 1);
 assert(n <= max_period);
 if(n == 1) return std::pair<long long, T>{0, f(0)};
 auto [a, b]= fibonacci_length(n);
 const long long two_n= 2 * n;
 constexpr T pad= std::numeric_limits<T>::has_infinity
                     ? (MAX ? -std::numeric_limits<T>::infinity() : std::numeric_limits<T>::infinity())
                     : (MAX ? std::numeric_limits<T>::lowest() : std::numeric_limits<T>::max());
 T memo_val[100];
 long long memo_idx[100];
 int memo_size= 0;
 auto g= [&](long long i) -> T {
  if(i < 0 || two_n < i) return pad;
  const long long j= i % n;
  for(int t= 0; t < memo_size; ++t)
   if(memo_idx[t] == j) return memo_val[t];
  T v= f(j);
  memo_idx[memo_size]= j, memo_val[memo_size]= v, ++memo_size;
  return v;
 };
 auto [m, fm]= fib_search<MAX>(n - a, n, n + b, g);
 return std::pair<long long, T>{m % n, std::move(fm)};
}
template <bool MAX, class Less> [[gnu::always_inline]] inline long long periodic_search_by(const Less& less, long long n) {
 assert(n >= 1);
 assert(n <= max_period);
 if(n == 1) return 0;
 auto [a, b]= fibonacci_length(n);
 const long long two_n= 2 * n;
 auto g= [&](long long i) {
  const bool out= i < 0 || two_n < i;
  return less_value<Less>{&less, out ? 0 : i % n, out};
 };
 return fib_search<MAX>(n - a, n, n + b, g).first % n;
}
}  // namespace periodic_search_internal
// 周期 n の数列 f の極小点を 1 つ求める。返すのは (添字, f(添字)) で、添字は [0, n)。
// f は [0, n) の添字でだけ呼ぶ。値の組を使い回すので、同じ添字を 2 度呼ぶことはない。
template <class F> [[gnu::always_inline]] inline auto periodic_local_min(const F& f, long long n) {
 return periodic_search_internal::periodic_search<false>(f, n);
}
// 周期 n の数列 f の極大点を 1 つ求める。極大点は −f で求めるのではなく、比較の向きを変えて求める。
template <class F> [[gnu::always_inline]] inline auto periodic_local_max(const F& f, long long n) {
 return periodic_search_internal::periodic_search<true>(f, n);
}
// less(i, j) = f(i) < f(j) を渡し、値を作らずに極小点の添字を返す形。
template <class Less> [[gnu::always_inline]] inline long long periodic_local_min_by(const Less& less, long long n) {
 return periodic_search_internal::periodic_search_by<false>(less, n);
}
// 同じ less を渡し、極大点の添字を返す形。
template <class Less> [[gnu::always_inline]] inline long long periodic_local_max_by(const Less& less, long long n) {
 return periodic_search_internal::periodic_search_by<true>(less, n);
}

#include <algorithm>
#include <bit>
#include <cstddef>
#include <type_traits>
#include <utility>
#include <vector>
// 列 a を、整数の鍵 key(x) の昇順に並べ替える。鍵が等しい要素は元の順のまま (安定)。
// 鍵から最小値を引いた差の幅を 11 bit 以下の桁に等分し、下の桁から順に振り分ける。鍵の幅が狭いほど振り分けの回数が減る。
// 要素ごと動かすので、鍵と番号の組のような小さい要素に向く。短い列は std::stable_sort で並べる。
template <class T, class F> void radix_sort(std::vector<T>& a, F key) {
 using K= std::decay_t<decltype(key(a[0]))>;
 static_assert(std::is_integral_v<K> && sizeof(K) <= 8, "radix_sort の鍵は 64 bit までの整数");
 using U= std::make_unsigned_t<K>;
 const std::size_t n= a.size();
 if (n < 256) return std::stable_sort(a.begin(), a.end(), [&](const T& x, const T& y) { return key(x) < key(y); });
 K mn= key(a[0]), mx= mn;
 for (const T& x : a) {
  const K k= key(x);
  mn= std::min(mn, k), mx= std::max(mx, k);
 }
 const int width= std::bit_width(U(U(mx) - U(mn))), pass= (width + 10) / 11;
 if (!pass) return;
 const int d= (width + pass - 1) / pass;
 const auto digit= [&](const T& x, int p) { return std::size_t(U(U(key(x)) - U(mn)) >> (p * d)) & ((std::size_t(1) << d) - 1); };
 std::vector<std::size_t> at(std::size_t(pass) << d);
 for (const T& x : a)
  for (int p= 0; p < pass; ++p) ++at[(std::size_t(p) << d) + digit(x, p)];
 std::vector<T> b(n);
 for (int p= 0; p < pass; ++p) {
  std::size_t* const c= at.data() + (std::size_t(p) << d);
  for (std::size_t i= 0, s= 0; i < std::size_t(1) << d; ++i) s+= std::exchange(c[i], s);
  for (T& x : a) b[c[digit(x, p)]++]= std::move(x);
  a.swap(b);
 }
}

namespace geo_internal {
// 外積の符号を相対で判定するときの EPS (向きの差の sin)。浮動小数の丸め (倍精度で 1e-16 ほど) より大きく、
// 向きの差が 1e-8 ほどある向きは同じとみなさない大きさとして 1e-12 にする。
inline constexpr long double relative_eps= 1e-12L;
// 2 ベクトル a, b の外積の符号。浮動小数では |cross(a, b)| が relative_eps * |a| * |b| 以下のとき 0 とみなす
// (向きの差の sin が relative_eps 以下)。整数の型では sgn(cross(a, b)) と同じで exact。
template <class K> constexpr int cross_sgn(const Point<K>& a, const Point<K>& b) {
 if constexpr(std::is_floating_point_v<K>) {
  using W= wide_t<K>;
  const W cr= cross(a, b);
  if(cr == 0) return 0;
  const int s= cr > 0 ? 1 : -1;
  // 境の計算は double で行う (arm の long double は 128 ビットで遅い)。
  const double ax= a.x < 0 ? -(double)a.x : (double)a.x, ay= a.y < 0 ? -(double)a.y : (double)a.y;
  const double bx= b.x < 0 ? -(double)b.x : (double)b.x, by= b.y < 0 ? -(double)b.y : (double)b.y;
  const double ma= ax > ay ? ax : ay, mb= bx > by ? bx : by;
  constexpr double eps= (double)relative_eps;
  const double prod= ma * mb, cd= (double)cr;
  // |a| |b| <= 2 max(|a|) max(|b|) なので、|cross| がこの境を超えれば符号は決まる。
  if((cd < 0 ? -cd : cd) > (2 * eps) * prod) return s;
  const double na= (double)a.x * (double)a.x + (double)a.y * (double)a.y;
  const double nb= (double)b.x * (double)b.x + (double)b.y * (double)b.y;
  return cd * cd <= eps * eps * na * nb ? 0 : s;
 } else return sgn(cross(a, b));
}
// ps を辞書順 (x、同じなら y) に並べる。整数の座標で、x と y の値の幅の bit 数の和が 64 以下なら、2 つを 1 つの鍵に
// まとめて radix_sort で並べる (点 50 万個で std::sort の 7 倍ほど速い)。
template <class K> void sort_points(std::vector<Point<K>>& ps) {
 if constexpr(std::is_integral_v<K> && sizeof(K) <= 8) {
  if(ps.size() >= 256) {
   K x0= ps[0].x, x1= x0, y0= ps[0].y, y1= y0;
   for(const auto& p: ps) x0= std::min(x0, p.x), x1= std::max(x1, p.x), y0= std::min(y0, p.y), y1= std::max(y1, p.y);
   const auto u= [](K v) { return (unsigned long long)v; };
   const int yw= std::bit_width(u(y1) - u(y0));
   if(std::bit_width(u(x1) - u(x0)) + yw <= 64) {
    radix_sort(ps, [=](const Point<K>& p) { return yw < 64 ? (u(p.x) - u(x0)) << yw | (u(p.y) - u(y0)) : u(p.y) - u(y0); });
    return;
   }
  }
 }
 std::sort(ps.begin(), ps.end());
}
}
// 凸多角形。点の集合から凸包を作るか、空のまま作る。頂点は反時計回り。
// 面積が正のとき、頂点 0 は角 (一直線に並んだ頂点の並びの途中でない頂点) にする。コンストラクタ (辞書順の
// 最小の頂点から始まる) と cut (頂点 0 が残ればそこから始まる) と Affine (鏡映を含むときは、頂点 0 の
// 像を残したまま後ろの並びだけを逆にする) がこれを保つ。where は頂点 0 が角であることを使う。
template <class K> struct Convex: Polygon<K> {
 using P= Point<K>;
 Convex() {}
 Convex(std::vector<P> ps, bool strict= true) {
  geo_internal::sort_points(ps), ps.erase(std::unique(ps.begin(), ps.end()), ps.end());
  int n= ps.size(), k= 0;
  auto& ch= this->dat;
  if(n < 3) {
   ch= ps;
   return;
  }
  ch.resize(2 * n);
  for(int i= 0; i < n; ch[k++]= ps[i++])
   while(k > 1 && geo_internal::cross_sgn(ch[k - 1] - ch[k - 2], ps[i] - ch[k - 2]) < strict) --k;
  for(int i= n - 1, t= k; i--; ch[k++]= ps[i])
   while(k > t && geo_internal::cross_sgn(ch[k - 1] - ch[k - 2], ps[i] - ch[k - 2]) < strict) --k;
  ch.resize(k - 1), this->build();
 }
 std::pair<P, P> farthest_pair() const {
  auto& ch= this->dat;
  int n= ch.size(), i= 0, j= 0;
  if(n == 2) return {ch[0], ch[1]};
  if(n == 1) return {ch[0], ch[0]};
  for(int k= n; k--;) {
   if(ch[i] > ch[k]) i= k;
   if(ch[j] < ch[k]) j= k;
  }
  std::pair<P, P> ret{ch[i], ch[j]};
  auto mx= dist2(ch[i], ch[j]);
  for(int si= i, sj= j; i != sj || j != si;) {
   if(int ni= this->next(i), nj= this->next(j); sgn(cross(ch[ni] - ch[i], ch[nj] - ch[j])) < 0) i= ni;
   else j= nj;
   if(auto len= dist2(ch[i], ch[j]); mx < len) mx= len, ret= {ch[i], ch[j]};
  }
  return ret;
 }
 long double diameter() const {
  auto [p, q]= farthest_pair();
  return std::sqrt((long double)dist2(p, q));
 }
 // side > 0 なら直線の左側、side < 0 なら右側との共通部分。
 Convex cut(const Line<K>& l, int side= 1) const {
  Convex ret;
  for(const auto& e: this->edges()) {
   auto d= e.q - e.p;
   K a= cross(d, l.d), b= cross(l.p - e.p, l.d);
   int s= sgn(b);
   if(s * side >= 0) ret.dat.emplace_back(e.p);
   if(s && sgn(a))
    if(b/= a; 0 < sgn(b) && sgn(b - 1) < 0) ret.dat.emplace_back(e.p + b * d);
  }
  ret.build();
  return ret;
 }
 // { (x, y): 多角形の内で (ax + by + c) * side >= 0 }
 Convex cut(K a, K b, K c, int side= 1) const {
  int sa= sgn(a), sb= sgn(b), sc= sgn(c);
  if(!sa && !sb) return sc * side < 0 ? Convex() : *this;
  return cut(Line<K>(a, b, c), side);
 }
 // +1: 内, 0: 周上, -1: 外。Polygon::where と同じ約束で、頂点 0 から見た扇形の角を二分探索する。O(log n)。
 // 頂点は反時計回りで、面積が正なら一直線に並ぶ頂点を含んでいてもよい (頂点 0 は角)。n < 3 と
 // 面積 0 のときは Polygon::where (O(n)) に回す。
 [[gnu::always_inline]] int where(const P& p) const {
  auto& ch= this->dat;
  int n= (int)ch.size();
  if(n == 0) return -1;
  if(n < 3 || this->area2() == 0) return Polygon<K>::where(p);
  if(p == ch[0]) return 0;
  if(sgn(cross(ch[1] - ch[0], p - ch[0])) < 0 || sgn(cross(ch[n - 1] - ch[0], p - ch[0])) > 0) return -1;
  // v_{n-1} と同じ角のときがあるので、右端の番兵は n (角が必ず大きい)。
  int lo= 1, hi= n;
  while(hi - lo > 1) {
   int mid= (lo + hi) / 2;
   if(sgn(cross(ch[mid] - ch[0], p - ch[0])) >= 0) lo= mid;
   else hi= mid;
  }
  if(hi == n || sgn(cross(ch[lo] - ch[0], p - ch[0])) == 0) return where_on_ray(lo, p);
  // hi は sgn(cross(ch[hi] - ch[0], p - ch[0])) < 0 となる最初の番号なので、p は ch[0] から見て ch[hi] より時計回りにある。
  // すると cross(ch[0] - ch[hi], p - ch[hi]) = -cross(ch[hi] - ch[0], p - ch[0]) は正で、sgn を通しても +1 になる。
  // この判定 (元の d) は要らない。
  // 浮動小数の型では、境界の近くでこの 2 つの外積の丸めが食い違いうる。
  // そのような点の内外は、どちらの式でも決まらない。
  int b= sgn(cross(ch[hi] - ch[lo], p - ch[lo]));
  if(b < 0) return -1;
  return b == 0 ? 0 : 1;
 }
 // d との内積が最大の頂点の番号。(dot(v, d), dot(v, r)) を辞書式に比べる。r = (d.y, -d.x) は d を
 // 時計回りに 90 度回した向きで、d を r の側へわずかに傾けたのと同じ。相異なる頂点の値は相異なり、
 // 円環の上で狭義の単峰になる。同じ値の並び (辺が d と直交するときや strict = false の平らな所) の
 // うち、反時計回りで先頭の頂点が最大になる。d = 0 はすべて同じなので 0。
 // n == 0 は -1、n == 1 は 0。O(log n)。
 [[gnu::always_inline]] int extreme_vertex(const P& d) const {
  int n= (int)this->size();
  if(n == 0) return -1;
  if(!d.x && !d.y) return 0;
  auto& ch= this->dat;
  const P r{d.y, -d.x};
  auto less= [&](long long i, long long j) {
   auto di= dot(ch[i], d), dj= dot(ch[j], d);
   return di != dj ? di < dj : dot(ch[i], r) < dot(ch[j], r);
  };
  return (int)periodic_local_max_by(less, n);
 }
 // 外の点 p から引いた 2 本の接線の接点の番号の組 (小さい順)。p から見た向きが同じ (p と一直線の)
 // 頂点は、p から近いほうを小さいとする。最小の側では p に近い頂点、最大の側では p から遠い頂点が
 // 選ばれ、どちらも重なった辺の両端のうち反時計回りの並びで先頭の頂点になる。
 // p が内か周上のときと、n < 3 か面積 0 のときは {-1, -1}。O(log n)。
 [[gnu::always_inline]] std::pair<int, int> tangent(const P& p) const {
  int n= (int)this->size();
  if(n < 3 || this->area2() == 0 || this->where(p) != -1) return {-1, -1};
  auto a= [&](int i) { return this->dat[i] - p; };
  auto less= [&](long long i, long long j) {
   int s= sgn(cross(a(i), a(j)));
   return s ? s > 0 : norm2(a(i)) < norm2(a(j));
  };
  int s1= (int)periodic_local_min_by(less, n), s2= (int)periodic_local_max_by(less, n);
  if(s1 > s2) std::swap(s1, s2);
  return {s1, s2};
 }
 friend Affine<K>;
 private:
 // p が v0 から v_lo への射線上にあるとき (角が v_lo と同じとき) の判定。O(log n)。
 // 角が同じ頂点の並び [t, lo] が射線上の周をなす。凸多角形ではその並びは一直線に並ぶので、
 // その辺が覆う距離 [dmin, dmax] は両端の v_t と v_lo の 2 点で決まる。その上なら周上、
 // それより v0 に近ければ内、dmax より遠ければ外。t == 1 か lo == n-1 のときは v0 から
 // dmax までが周 (辺 (0, 1) か (n-1, 0) も射線上にある) になる。
 // 浮動小数の型では、sgn の EPS (絶対値 1e-9) が同じ角とみなす並びが一直線に並ぶとは限らず、
 // EPS が効くほど小さい座標や細い角で、Polygon::where と答えが食い違いうる。
 [[gnu::always_inline]] int where_on_ray(int lo, const P& p) const {
  auto& ch= this->dat;
  int n= (int)ch.size();
  auto dp= dot(p - ch[0], ch[lo] - ch[0]);
  if(sgn(dp) <= 0) return -1;  // p は v0 か、v0 より後ろ (v0 は先に返る)
  int l= 1, r= lo;
  while(l < r) {
   int mid= (l + r) / 2;
   if(sgn(cross(ch[mid] - ch[0], ch[lo] - ch[0])) == 0) r= mid;
   else l= mid + 1;
  }
  int t= l;
  auto pp= norm2(p - ch[0]);
  auto dt= norm2(ch[t] - ch[0]), dl= norm2(ch[lo] - ch[0]);
  auto dmax= dt < dl ? dl : dt, dmin= dt < dl ? dt : dl;
  if(pp > dmax) return -1;
  if(t == 1 || lo == n - 1) return 0;
  return dmin <= pp ? 0 : 1;
 }
};
template <class K> std::pair<Point<K>, Point<K>> farthest_pair(const std::vector<Point<K>>& ps) { return Convex<K>(ps).farthest_pair(); }
template <class K> Convex<K> Affine<K>::operator()(const Convex<K>& c) const {
 Convex<K> d;
 for(const auto& p: c) d.dat.emplace_back((*this)(p));
 // 鏡映 (行列式が負) のときも、前の頂点 0 の像 (角) を頂点 0 に残したまま反時計回りにする。
 // build() は面積が負のときに並びを丸ごと逆にするので、先に dat[1..n) だけを逆にしておく。
 if(a00 * a11 - a01 * a10 < 0 && d.dat.size() > 1) std::reverse(d.dat.begin() + 1, d.dat.end());
 d.build();
 return d;
}

// 整数の頂点からなる多角形の内部と境界の格子点の数を、Pick の定理で求める。
//   LatticePolygonPoints lattice_polygon_points(std::span<const std::pair<int64_t, int64_t>> vertices);
// 頂点は境界順 (時計回り・反時計回り、閉路の先頭の再掲も可) で渡す。返り値の interior (内部)、boundary (境界)、total() (合計)。
// 最大の座標差が 2^32 - 1 を超えるときは std::overflow_error。空、点、一直線上の入力にも対応する。
// 頂点数 n、最大の座標差 w として O(n log(w + 2)) 時間、O(1) 追加領域。整数だけで正確に計算する。
// reinsirk の sirkit-cpp-library の Geometry/Lattice_Polygon.cpp (CC0-1.0、https://github.com/reinsirk/sirkit-cpp-library) の写し。
// 競プロ典型 90 問の 041 の提出が使う。凸包は NeoLibrary の Convex (base/core/geo/Convex.hpp) で作り、この関数に渡す。
// 変えた所: 名前空間 sirkit と detail を外し (内部は lattice_polygon_internal)、入力の検査は NDEBUG のときに省く。同梱の geo の型と convex_hull は、
// NeoLibrary に同じ役割の Point と Convex があるので写していない。中のコメントは元のまま、書式も元のまま (整えるのは後に回す)。
// Library: Geometry/Lattice_Polygon.cpp
// SPDX-License-Identifier: CC0-1.0
// ドキュメント: https://github.com/reinsirk/sirkit-cpp-library/blob/main/Document/lattice_polygon.md
//
// API一覧
// lattice_polygon_points(vertices): 整数頂点の単純多角形について、内部と境界の格子点を数える。
// 頂点はpair<int64_t,int64_t>の境界順。時計回り・反時計回り、閉路先頭の再掲も可。
// 各軸の最大座標差は2^32-1以下。超過時はoverflow_error。空、点、一直線上の入力にも対応。
// LatticePolygonPoints{interior,boundary}。点や線分のinteriorは0。total()は合計、uint64_t超過でoverflow_error。
// 頂点数n、最大座標差wとしてO(n log(w+2))時間、O(1)追加領域。整数のみで正確に計算する。

#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>

namespace lattice_polygon_internal
{
using LatticePolygonVertex = std::pair<std::int64_t, std::int64_t>;

inline std::uint64_t lattice_polygon_checked_add(std::uint64_t a, std::uint64_t b)
{
    if (b > std::numeric_limits<std::uint64_t>::max() - a)
    {
        throw std::overflow_error("lattice_polygon_points: count out of range");
    }
    return a + b;
}

inline std::int64_t lattice_polygon_center(std::int64_t first, std::int64_t last)
{
    const auto width = static_cast<std::uint64_t>(last) - static_cast<std::uint64_t>(first);
    if (width > std::numeric_limits<std::uint32_t>::max())
    {
        throw std::overflow_error("lattice_polygon_points: coordinate span out of range");
    }
    // 中心を切り上げ、座標差をint32_tの範囲におさめる。
    return first + static_cast<std::int64_t>((width + 1) / 2);
}

inline std::uint64_t lattice_polygon_difference(std::int64_t a, std::int64_t b) noexcept
{
    if (a < b)
    {
        std::swap(a, b);
    }
    return static_cast<std::uint64_t>(a) - static_cast<std::uint64_t>(b);
}

struct LatticePolygonDoubleArea
{
    // 128ビット2の補数を2語に分ける。各交差積はint64_tに収まる。
    std::uint64_t high = 0;
    std::uint64_t low = 0;

    void append(std::int64_t area) noexcept
    {
        const auto before = low;
        low += static_cast<std::uint64_t>(area);
        high += static_cast<std::uint64_t>(area < 0 ? -1 : 0) + (low < before);
    }

    void make_absolute() noexcept
    {
        if ((high >> 63) != 0)
        {
            high = ~high + (low == 0);
            low = std::uint64_t{0} - low;
        }
    }

    [[nodiscard]] std::uint64_t count_interior(std::uint64_t boundary) const
    {
        auto adjusted = *this;
        adjusted.append(2);
        if (adjusted.high == 0 && adjusted.low < boundary)
        {
            throw std::invalid_argument("lattice_polygon_points: inconsistent boundary");
        }
        adjusted.high -= adjusted.low < boundary;
        adjusted.low -= boundary;
        if (adjusted.high > 1)
        {
            throw std::overflow_error("lattice_polygon_points: count out of range");
        }
        return (adjusted.high << 63) | (adjusted.low >> 1);
    }
};
}

struct LatticePolygonPoints
{
    std::uint64_t interior;
    std::uint64_t boundary;

    [[nodiscard]] std::uint64_t total() const
    {
        return lattice_polygon_internal::lattice_polygon_checked_add(interior, boundary);
    }
};

[[nodiscard]] inline LatticePolygonPoints lattice_polygon_points(
    std::span<const std::pair<std::int64_t, std::int64_t>> vertices)
{
    using Vertex = lattice_polygon_internal::LatticePolygonVertex;
    if (vertices.empty())
    {
        return {0, 0};
    }
    const auto [left, right] = std::ranges::minmax_element(vertices, {}, &Vertex::first);
    const auto [bottom, top] = std::ranges::minmax_element(vertices, {}, &Vertex::second);
    const auto center_x = lattice_polygon_internal::lattice_polygon_center(left->first, right->first);
    const auto center_y = lattice_polygon_internal::lattice_polygon_center(bottom->second, top->second);
    const auto centered = [&](const Vertex &p)
    {
        return Vertex{p.first - center_x, p.second - center_y};
    };
    const auto segment_gcd = [](const Vertex &a, const Vertex &b)
    {
        return std::gcd(lattice_polygon_internal::lattice_polygon_difference(a.first, b.first),
                        lattice_polygon_internal::lattice_polygon_difference(a.second, b.second));
    };
    lattice_polygon_internal::LatticePolygonDoubleArea area;
    std::uint64_t boundary = 0;
    auto previous = centered(vertices.back());
    for (const auto &point : vertices)
    {
        const auto current = centered(point);
        area.append(previous.first * current.second - previous.second * current.first);
        boundary = lattice_polygon_internal::lattice_polygon_checked_add(boundary, segment_gcd(previous, current));
        previous = current;
    }
    if (area.high == 0 && area.low == 0)
    {
        const auto [first, last] = std::ranges::minmax_element(vertices);
        return {0, segment_gcd(*first, *last) + 1};
    }
    area.make_absolute();
    return {area.count_interior(boundary), boundary};
}

int main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  std::vector<Point<std::int64_t>> points(n);
  for (auto& p : points) in >> p.x >> p.y;
  const Convex<std::int64_t> hull(std::move(points));
  std::vector<std::pair<std::int64_t, std::int64_t>> vertices;
  vertices.reserve(hull.size());
  for (const auto& p : hull) vertices.emplace_back(p.x, p.y);
  out << lattice_polygon_points(vertices).total() - static_cast<std::uint64_t>(n) << '\n';
}
