// 期待出力を作る参照実装。submissions/lib-neo.cpp を pj bundle で 1 ファイルに展開して固定したもの (2026-12-26)。
// NeoLibrary を直しても変わらないので、直したあとの提出はこれと比べられる。
// 小さい入力では brute.cpp と突き合わせてある (pj testdata crosscheck)。
#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#include <bits/allocator.h>
#pragma GCC target("sse3,ssse3,sse4.1,sse4.2,popcnt,cx16,sahf,avx,avx2,bmi,bmi2,fma,f16c,lzcnt,movbe,pclmul,vpclmulqdq")
#endif

// NeoLibrary の DSUonTree (neo/base/engine/tree/DSUonTree.hpp) を使う。問題文の擬似コードで親 p と色 c を復元し、
// 部分木ごとに色の個数の最大 m_i と、その最大を持つ色の数 k_i を求め、Σ (m_i xor i) * (k_i xor i) mod 998244353 を出す。
// 入出力は NeoLibrary の Scanner と Printer。
#include <algorithm>
#include <cstdint>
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
#include <array>
#include <cassert>
#include <cstddef>
#include <new>
#include <span>
#include <utility>
#include <vector>
#include <cstddef>
#include <ranges>
#include <tuple>
#include <type_traits>
// 辺の並びを受ける口の判定 (EdgeRange)。辺の型は決め打ちせず、要素を構造化束縛で 2 つの端点に分けられる並びなら何でも
// アルゴリズムに渡せる (vector<Edge>、vector<array<int, 2>>、vector<pair<int, int>>、メンバが 2 つの自前の struct の並び)。
// アルゴリズムはこのヘッダだけを include する。辺の型 (Edge) と入力を読むときの入れ物 (EdgeList) は EdgeList.hpp にあり、
// こちらには無いので、同じ提出にグローバルな Edge を持つライブラリを混ぜても名前がぶつからない。
//   edge_value: 要素を構造化束縛で 2 つの端点に分けられる型か。
//   EdgeRange:  番号で引ける範囲で、要素が edge_value の型の並び。int の列 (親の列など) を辺の並びと取り違えない。
namespace edge_range_internal {
// タプルの口 (std::pair、std::array、std::tuple) を持つ型の要素数。持たない型は 0。
template <class T, class= void> struct tuple_arity: std::integral_constant<std::size_t, 0> {};
template <class T> struct tuple_arity<T, std::void_t<decltype(std::tuple_size<T>::value)>>: std::integral_constant<std::size_t, std::tuple_size<T>::value> {};
// 要素を構造化束縛で 2 つの端点に分けられる型か。集約でメンバが 2 つの型 (Edge など。int 2 つで初期化できて、
// int 3 つでは初期化できない) と、要素数が 2 のタプルの口を持つ型を受ける。int や vector はどちらでもない。
template <class T> concept edge_value= (std::is_aggregate_v<T> && requires { T{int(), int()}; } && !requires { T{int(), int(), int()}; }) || tuple_arity<T>::value == 2;
}  // namespace edge_range_internal
template <class R> concept EdgeRange= std::ranges::random_access_range<R> && std::ranges::sized_range<R> && edge_range_internal::edge_value<std::ranges::range_value_t<R>>;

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

// 根付き木 (森でもよい) の骨格。頂点を、重い子を先にした行きがけ順の位置に並べ、道を O(log N) 個の位置の区間に、部分木を
// 1 つの区間に分ける。形の基本 (親、深さ、部分木の大きさ、子、重い子、位置と頂点の対応) と、軽い問い (lca、k 個上の祖先、
// 道の上の k 番目の頂点、深さ、距離、根を変えたときの部分木) を引ける。データ構造は持たない。
//   Tree(n, edges, root = 0): 無向の辺の列から。root を含む木は root を根にし、ほかの木の根は決めない。
//   Tree(par): 親の列から (根は par[v] < 0)。
// 作り方は、子が親より前に来る順を作り、その順で部分木の大きさと重い子を決め、逆順で位置を配る。無向の辺からは隣接を組まず、
// 頂点ごとに次数と隣の番号の xor を持って、次数 1 の頂点を葉から剥がす (剥がすときの xor が親)。親の列からは、p_i < i (根が 0)
// なら番号の大きい順をそのまま使い、そうでなければ子の CSR を組んで根から BFS する。子の CSR は、初めて children か
// child_count を呼んだときに組む。
// 位置ごとに、鎖の先頭の位置と先頭の親の位置 (根の鎖は -1) を 8 byte の組で持ち、lca と道の分け方は鎖を 1 本上がるたびに組を
// 1 つ読む。頂点ごとに位置と部分木の終わりを並べて持つ。procon-judge の yosupo-lca などで書き比べた形 (記録は algo-notes の notes/tree-queries.md)。
namespace hld_internal {
using u64= unsigned long long;
// 1 MB 以上の確保は 2 MB 境界に寄せ、Linux では huge page を頼む。
template <class T> using Vec= std::vector<T, alloc_internal::AllocNoInit<T>>;
inline u64 chain(int head, int up) { return u64(unsigned(head)) | u64(unsigned(up)) << 32; }
inline int head_of(u64 c) { return int(unsigned(c)); }
inline int up_of(u64 c) { return int(c >> 32); }
}  // namespace hld_internal
class LCA;
template <class M> class PathProduct;
class Tree {
 friend class LCA;
 template <class M> friend class PathProduct;
 using u64= hld_internal::u64;
 int n= 0;
 // 配列はすべて buf の中に置く。同じ添字で引く配列の先頭が 2 MB 境界でそろわないよう、配列の間を 2 KB と 64 byte 空ける。
 hld_internal::Vec<u64> buf;
 u64* ch_= nullptr;   // 位置 → 鎖の先頭の位置 (下位 32 bit) と先頭の親の位置 (上位 32 bit、根の鎖は -1)
 int* pe_= nullptr;   // 頂点 v → pe_[2v] が位置、pe_[2v + 1] が部分木の終わり (半開区間)。部分木の問い合わせで 1 回だけ読む
 int* vert_= nullptr;  // 位置 → 頂点
 int* par_= nullptr;   // 頂点 → 親 (根は -1)
 int* dep_= nullptr;   // 頂点 → 深さ
 // 子の CSR は、初めて children か child_count を呼んだときに組む (組まない問題は確保も組み立てもしない)。
 mutable hld_internal::Vec<int> cbuf;  // cc_ が n + 1 個、cs_ が n 個
 mutable int* cc_= nullptr;            // 頂点 → 子の列の始まり。cc_[v] から cc_[v + 1] までが v の子
 mutable int* cs_= nullptr;            // 子の列 (位置の順、n 個)
 mutable bool cs_built_= false;
 static constexpr std::size_t GAP= (2048 + 64) / 8;  // u64 の個数
 static std::size_t words(int n) { return 2 * std::size_t(n) + 3 * ((std::size_t(n) + 1) / 2 + GAP) + 2 * GAP; }
 void bind() {
  if(buf.empty()) ch_= nullptr, pe_= vert_= par_= dep_= nullptr;
  else {
   u64* p= buf.data();
   ch_= p, p+= std::size_t(n) + GAP;
   pe_= reinterpret_cast<int*>(p), p+= std::size_t(n) + GAP;
   int** a[3]= {&vert_, &par_, &dep_};
   for(int** q: a) *q= reinterpret_cast<int*>(p), p+= (std::size_t(n) + 1) / 2 + GAP;
  }
  if(!cs_built_ || cbuf.empty()) cc_= cs_= nullptr;
  else cc_= cbuf.data(), cs_= cc_ + n + 1;
 }
 void alloc(int n_) { n= n_, buf.resize(words(n)), cs_built_= false, cbuf.clear(), bind(); }
 // 子の CSR を組む。位置の小さい順に子を配るので、v の子は位置の順に並ぶ (先頭は重い子)。
 void build_children() const {
  if(cs_built_ || n <= 0) return;
  cbuf.resize(2 * std::size_t(n) + 1);
  int* cc= cbuf.data(), *cs= cc + n + 1;
  std::fill(cc, cc + n + 1, 0);
  for(int i= 0; i < n; ++i) {
   const int p= par_[vert_[i]];
   if(p >= 0) ++cc[p + 1];
  }
  for(int v= 0; v < n; ++v) cc[v + 1]+= cc[v];
  for(int i= 0; i < n; ++i) {
   const int v= vert_[i], p= par_[v];
   if(p >= 0) cs[cc[p]++]= v;
  }
  for(int v= n; v--;) cc[v + 1]= cc[v];
  cc[0]= 0;
  cc_= cc, cs_= cs, cs_built_= true;
 }
 // ord は子が親より前に来る順で、末尾の nr 個が根 (ord[n - 1] の根が位置 0)。par_ は書いてあるとする。
 // work は 3n + 1 個の int の作業領域。
 void layout(const int* ord, int nr, int* work) {
  int *sz= work, *hb= work + n;  // hb[2v] = 子の部分木の大きさの最大、hb[2v + 1] = その子
  std::fill(sz, sz + n, 1), std::fill(hb, hb + 2 * std::size_t(n), 0);
  for(int i= 0; i < n - nr; ++i) {
   const int v= ord[i], p= par_[v], s= sz[v];
   sz[p]+= s;
   // 条件式で選ぶと gcc が分岐に戻すので、全ビットのマスクで選ぶ。
   const int c= -int(s > hb[2 * p]);
   hb[2 * p]= (s & c) | (hb[2 * p] & ~c), hb[2 * p + 1]= (v & c) | (hb[2 * p + 1] & ~c);
  }
  // 上から下へ位置を配る。sz[v] は v の位置を配ったあと、v の子を置く次の位置に書き換えて使い回す。
  int top= 0;
  for(int i= n; i-- > n - nr;) {
   const int v= ord[i], x= top;
   top+= sz[v];
   ch_[x]= hld_internal::chain(x, -1), pe_[2 * v]= x, pe_[2 * v + 1]= top, vert_[x]= v, dep_[v]= 0;
   sz[v]= x + 1 + hb[2 * v];
  }
  for(int i= n - nr; i--;) {
   const int v= ord[i], p= par_[v], pp= pe_[2 * p], nx= sz[p], s= sz[v];
   const int h= -int(hb[2 * p + 1] == v);  // v は p の子なので、hb[2p + 1] は p の本当の重い子
   const int x= ((pp + 1) & h) | (nx & ~h);
   sz[p]= nx + (s & ~h);
   const u64 hm= 0 - u64(h & 1), cp= ch_[pp];
   ch_[x]= (cp & hm) | (hld_internal::chain(x, pp) & ~hm);
   pe_[2 * v]= x, pe_[2 * v + 1]= x + s, vert_[x]= v, dep_[v]= dep_[p] + 1;
   sz[v]= x + 1 + hb[2 * v];
  }
 }
public:
 Tree()= default;
 Tree(const Tree& o): n(o.n), buf(o.buf), cbuf(o.cbuf), cs_built_(o.cs_built_) { bind(); }
 Tree(Tree&& o) noexcept: n(o.n), buf(std::move(o.buf)), cbuf(std::move(o.cbuf)), cs_built_(o.cs_built_) { bind(), o.n= 0, o.cs_built_= false, o.bind(); }
 Tree& operator=(const Tree& o) {
  if(this != &o) n= o.n, buf= o.buf, cbuf= o.cbuf, cs_built_= o.cs_built_, bind();
  return *this;
 }
 Tree& operator=(Tree&& o) noexcept {
  if(this != &o) n= o.n, buf= std::move(o.buf), cbuf= std::move(o.cbuf), cs_built_= o.cs_built_, bind(), o.n= 0, o.cs_built_= false, o.bind();
  return *this;
 }
 // 無向の辺の列から。森でもよい (辺の数は n - 木の数)。root を含む木は root を根にして位置 0 から置く。
 template <EdgeRange Es> Tree(int n_, const Es& edges, int root= 0) {
  alloc(n_);
  if(n <= 0) return;
  assert(0 <= root && root < n);
  hld_internal::Vec<int> tmp(4 * std::size_t(n) + 1);
  int *ord= tmp.data(), *work= ord + n, *dx= work + n;  // dx[2v] = 次数、dx[2v + 1] = 隣の番号の xor (work の後ろ 2n を使う)
  std::fill(dx, dx + 2 * std::size_t(n), 0);
  for(const auto& [a0, b0]: edges) {
   const int a= a0, b= b0;
   ++dx[2 * a], dx[2 * a + 1]^= b, ++dx[2 * b], dx[2 * b + 1]^= a;
  }
  dx[2 * root]+= 2;  // root は剥がさない
  std::fill(par_, par_ + n, -1);
  int k= 0;
  for(int v= 0; v < n; ++v)
   for(int u= v; dx[2 * u] == 1;) {
    const int p= dx[2 * u + 1];
    ord[k++]= u, par_[u]= p, dx[2 * u]= 0;
    dx[2 * p + 1]^= u, --dx[2 * p];
    u= p;
   }
  // 剥がれずに残った頂点が根。root を最後に置いて位置 0 にする。
  const int nr= n - k;
  assert(int(edges.size()) == k);  // 閉路があると剥がしきれない
  for(int v= n; v--;)
   if(par_[v] < 0 && v != root) ord[k++]= v;
  ord[k]= root;
  layout(ord, nr, work);
 }
 // 親の列から (根は par[v] < 0)。根が複数なら番号の小さい根の木から順に位置を配る。
 explicit Tree(const std::vector<int>& par) {
  alloc(int(par.size()));
  if(n <= 0) return;
  hld_internal::Vec<int> tmp(5 * std::size_t(n) + 2);
  int *ord= tmp.data(), *work= ord + n;
  std::copy(par.begin(), par.end(), par_);
  // p_i < i (根が 0) なら、番号の大きい順がそのまま子が親より前に来る順。分岐の無い and の積み上げで確かめる。
  bool ok= par[0] < 0;
  for(int i= 1; i < n; ++i) ok&= unsigned(par[i]) < unsigned(i);
  int nr= 1;
  if(ok) {
   for(int i= 0; i < n; ++i) ord[i]= n - 1 - i;
  } else {
   // 子の CSR を組み、根から BFS した順を ord の後ろから前へ置く (根は番号の小さい順に ord[n - 1] から)。
   int *st= work + 3 * std::size_t(n) + 1, *cs= work;  // st は n + 1 個 (tmp の末尾)、cs は n 個
   std::fill(st, st + n + 1, 0);
   for(int i= 0; i < n; ++i)
    if(par[i] >= 0) ++st[par[i] + 1];
   for(int i= 0; i < n; ++i) st[i + 1]+= st[i];
   for(int i= 0; i < n; ++i)
    if(par[i] >= 0) cs[st[par[i]]++]= i;
   int t= n;
   for(int v= 0; v < n; ++v)
    if(par[v] < 0) ord[--t]= v;
   nr= n - t;
   for(int i= n - 1; i >= t; --i) {
    const int v= ord[i];
    for(int j= v ? st[v - 1] : 0, e= st[v]; j < e; ++j) ord[--t]= cs[j];
   }
   assert(t == 0);  // 閉路があると根から届かない頂点が残る
  }
  layout(ord, nr, work);
 }
 int to_seq(int v) const { return pe_[2 * v]; }
 int to_vertex(int i) const { return vert_[i]; }
 std::size_t size() const { return n; }
 int parent(int v) const { return par_[v]; }
 // v を含む鎖の先頭の頂点。
 int head(int v) const { return vert_[hld_internal::head_of(ch_[pe_[2 * v]])]; }
 int root(int v) const {
  for(int x= pe_[2 * v];;) {
   const u64 c= ch_[x];
   if(hld_internal::up_of(c) < 0) return vert_[hld_internal::head_of(c)];
   x= hld_internal::up_of(c);
  }
 }
 bool connected(int u, int v) const { return root(u) == root(v); }
 // u が v の部分木にあるか。
 bool in_subtree(int u, int v) const {
  const int x= pe_[2 * u];
  return pe_[2 * v] <= x && x < pe_[2 * v + 1];
 }
 int subtree_size(int v) const { return pe_[2 * v + 1] - pe_[2 * v]; }
 // v の部分木の位置の半開区間 [l, r)。
 std::pair<int, int> subtree(int v) const { return {pe_[2 * v], pe_[2 * v + 1]}; }
 // v の子の数と、子の列 (位置の順。先頭は重い子)。子の列はこの木が生きている間だけ有効。
 int child_count(int v) const { build_children(); return cc_[v + 1] - cc_[v]; }
 std::span<const int> children(int v) const { build_children(); return {cs_ + cc_[v], std::size_t(cc_[v + 1] - cc_[v])}; }
 // 重い子 (部分木が最大の子)。子が無ければ -1。位置では v のすぐ次に置かれている。
 int heavy_child(int v) const { return pe_[2 * v + 1] - pe_[2 * v] > 1 ? vert_[pe_[2 * v] + 1] : -1; }
 // 根を root にしたときの v の部分木の位置の区間 (1 つか 2 つ)。範囲 for で回せる。
 class SubtreeRange {
  std::pair<int, int> r_[2];
  int k_= 0;
 public:
  SubtreeRange()= default;
  [[gnu::always_inline]] explicit SubtreeRange(std::pair<int, int> a): r_{a, a}, k_(1) {}
  [[gnu::always_inline]] SubtreeRange(std::pair<int, int> a, std::pair<int, int> b): r_{a, b}, k_(2) {}
  [[gnu::always_inline]] const std::pair<int, int>* begin() const { return r_; }
  [[gnu::always_inline]] const std::pair<int, int>* end() const { return r_ + k_; }
  [[gnu::always_inline]] int size() const { return k_; }
  [[gnu::always_inline]] std::pair<int, int> operator[](int i) const { return r_[i]; }
 };
 // 根を root にしたときの v の部分木。root が v の部分木の外 (別の木も含む) なら v の部分木の 1 区間、root が v の
 // 真の子孫なら、v から root へ向かう子 c の部分木を除いた [l, in(c)) と [out(c), r)。c が位置の最後の子なら後ろが空に
 // なるので 1 区間にする。O(log N)。
 SubtreeRange subtree(int v, int root) const {
  const int l= pe_[2 * v], r= pe_[2 * v + 1], x= pe_[2 * root];
  if(x <= l || r <= x) return SubtreeRange({l, r});
  const int c= la(root, dep_[root] - dep_[v] - 1), cl= pe_[2 * c], cr= pe_[2 * c + 1];
  return cr == r ? SubtreeRange({l, cl}) : SubtreeRange({l, cl}, {cr, r});
 }
 int depth(int v) const { return dep_[v]; }
 // 同じ木の 2 頂点の lca。鎖の先頭の位置が大きい方を上げる。
 int lca(int u, int v) const {
  int x= pe_[2 * u], y= pe_[2 * v];
  u64 a= ch_[x], b= ch_[y];
  while(hld_internal::head_of(a) != hld_internal::head_of(b)) {
   if(hld_internal::head_of(a) > hld_internal::head_of(b)) x= hld_internal::up_of(a), a= ch_[x];
   else y= hld_internal::up_of(b), b= ch_[y];
  }
  return vert_[std::min(x, y)];
 }
 // v の k 個上の祖先 (0 <= k <= depth(v))。
 int la(int v, int k) const {
  assert(0 <= k && k <= dep_[v]);
  for(int x= pe_[2 * v];;) {
   const u64 c= ch_[x];
   const int h= hld_internal::head_of(c);
   if(x - h >= k) return vert_[x - k];
   k-= x - h + 1, x= hld_internal::up_of(c);
  }
 }
 // u から v への道の k 番目 (u が 0 番目) の頂点。道が k より短ければ -1。
 int jump(int u, int v, int k) const {
  if(!k) return u;
  if(u == v) return -1;
  if(k == 1) return in_subtree(v, u) ? la(v, dep_[v] - dep_[u] - 1) : par_[u];
  const int w= lca(u, v), d_uw= dep_[u] - dep_[w], d_vw= dep_[v] - dep_[w];
  return k > d_uw + d_vw ? -1 : k <= d_uw ? la(u, k) : la(v, d_uw + d_vw - k);
 }
 int dist(int u, int v) const { return dep_[u] + dep_[v] - 2 * dep_[lca(u, v)]; }
 // u から v への道を位置の閉区間に分け、道の順に f(l, r) を呼ぶ。u から lca へ上る区間は l > r (位置 l から r へ向かう)、
 // lca から v へ下りる区間は l <= r。edge が真なら lca を除く (辺の値を子の頂点に置く使い方)。
 template <class F> void path(int u, int v, const F& f, bool edge= false) const {
  int x= pe_[2 * u], y= pe_[2 * v];
  u64 a= ch_[x], b= ch_[y];
  int dl[64], dr[64], k= 0;  // v の側の区間は下から見つかるので、積んでおいて最後に逆順で呼ぶ
  while(hld_internal::head_of(a) != hld_internal::head_of(b)) {
   if(hld_internal::head_of(a) > hld_internal::head_of(b)) f(x, hld_internal::head_of(a)), x= hld_internal::up_of(a), a= ch_[x];
   else dl[k]= hld_internal::head_of(b), dr[k++]= y, y= hld_internal::up_of(b), b= ch_[y];
  }
  if(x < y) f(x + edge, y);
  else if(y + edge <= x) f(x, y + edge);
  while(k--) f(dl[k], dr[k]);
 }
};

#include <cassert>
#include <cstddef>
#include <vector>
// DSU on tree (sack)。根付き木の各頂点 v について、v の部分木の頂点を集めた状態から答えを出す枠組み。
//   DSUonTree dsu(tree);           // 骨格 Tree から。木は run の間生きていること
//   dsu.run(add, remove, solve);   // add(頂点)、remove(頂点)、solve(頂点) を渡す
// add(v) で v を状態に足し、remove(v) で v を状態から外し、solve(v) を v の部分木が状態にそろったときに呼ぶ。
// add と remove は互いに打ち消し合うこと。run を呼ぶ前と後に状態は空に戻る。森なら木ごとに順に回す。
// 重い子の部分木を残し、軽い子の部分木は回しては消すので、add と remove の呼び出しは合わせて O(N log N) 回。
// 骨格 Tree の重い子を先にした行きがけ順の位置を使い、部分木は位置の連続した区間になる。再帰を使わないので、
// 頂点の数と同じ高さの木でも関数の呼び出しが積み上がらない。
class DSUonTree {
 const Tree* t_= nullptr;
 public:
 DSUonTree()= default;
 explicit DSUonTree(const Tree& t): t_(&t) {}
 std::size_t size() const { return t_ ? t_->size() : 0; }
 template <class Add, class Remove, class Solve> void run(const Add& add, const Remove& remove, const Solve& solve) const {
  assert(t_ != nullptr);
  const Tree& t= *t_;
  const int n= int(t.size());
  // 頂点 v の軽い子の部分木は、位置の半開区間 [light_begin(v), r) に並ぶ。重い子の部分木は位置 [l + 1, l + 1 + size(h))。
  const auto light_begin= [&](int v) -> int {
   const int h= t.heavy_child(v);
   return h < 0 ? t.to_seq(v) + t.subtree_size(v) : t.to_seq(h) + t.subtree_size(h);
  };
  struct Frame {
   int v, p;     // 頂点と、次に見る軽い子の部分木の先頭の位置
   bool keep, done_light;
  };
  std::vector<Frame> st;
  for(int root= 0; root < n; ++root) {
   if(t.parent(root) >= 0) continue;
   st.clear();
   st.push_back(Frame{root, light_begin(root), false, false});
   while(!st.empty()) {
    const int v= st.back().v;
    if(!st.back().done_light) {
     const int r= t.to_seq(v) + t.subtree_size(v);
     if(st.back().p < r) {
      const int u= t.to_vertex(st.back().p);
      st.back().p+= t.subtree_size(u);
      st.push_back(Frame{u, light_begin(u), false, false});
     } else {
      st.back().done_light= true;
      const int h= t.heavy_child(v);
      if(h >= 0) st.push_back(Frame{h, light_begin(h), true, false});
     }
    } else {
     const bool keep= st.back().keep;
     st.pop_back();
     const int l= t.to_seq(v), r= l + t.subtree_size(v);
     const int b= light_begin(v);
     for(int i= b; i < r; ++i) add(t.to_vertex(i));
     add(v);
     solve(v);
     if(!keep)
      for(int i= l; i < r; ++i) remove(t.to_vertex(i));
    }
   }
  }
 }
};

int main() {
  constexpr long long MOD = 998244353;
  constexpr long long MASK31 = (1LL << 31) - 1;
  Scanner in;
  Printer out;
  int n, m, f;
  long long seed;
  in >> n >> seed >> m >> f;
  std::vector<int> q(std::size_t(m) + 1, 0), d(std::size_t(m) + 1, 0);
  for (int i = 2; i <= m; ++i) in >> q[i];
  for (int i = 1; i <= m; ++i) in >> d[i];
  std::vector<int> par(n, -1), color(n, 0);
  long long state = seed;
  for (int i = 2; i <= n; ++i) {
    const int pi = i <= m ? q[i] : int(state % (i - 1)) + 1;
    par[i - 1] = pi - 1;
    state = (state * 1103515245LL + 12345) & MASK31;
  }
  for (int i = 1; i <= n; ++i) {
    color[i - 1] = i <= m ? d[i] : int(state % f) + 1;
    state = (state * 1103515245LL + 12345) & MASK31;
  }
  Tree tree(par);
  DSUonTree dsu(tree);
  std::vector<int> cnt(n + 1, 0), freq(n + 1, 0);
  freq[0] = n;
  int mx = 0;
  long long answer = 0;
  auto add = [&](int v) {
    const int c = color[v], old = cnt[c];
    --freq[old], ++freq[old + 1], cnt[c] = old + 1;
    if (old + 1 > mx) mx = old + 1;
  };
  auto remove = [&](int v) {
    const int c = color[v], old = cnt[c];
    --freq[old], ++freq[old - 1], cnt[c] = old - 1;
    if (old == mx && freq[old] == 0) --mx;
  };
  auto solve = [&](int v) {
    const long long i = v + 1;
    answer = (answer + (long long)(mx ^ int(i)) * (freq[mx] ^ int(i))) % MOD;
  };
  dsu.run(add, remove, solve);
  out << answer << '\n';
}
