// 期待出力を作る参照実装。submissions/lib-neo.cpp を pj bundle で 1 ファイルに展開して固定したもの (2026-12-26)。
// NeoLibrary を直しても変わらないので、直したあとの提出はこれと比べられる。
// 小さい入力では brute.cpp と突き合わせてある (pj testdata crosscheck)。
#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#include <bits/allocator.h>
#pragma GCC target("sse3,ssse3,sse4.1,sse4.2,popcnt,cx16,sahf,avx,avx2,bmi,bmi2,fma,f16c,lzcnt,movbe,pclmul,vpclmulqdq")
#endif

// NeoLibrary の minimum_spanning_forest_sensitivity (neo/algo/optimize/spanning/mst_sensitivity.hpp、sirkit の写し) を使う。
// 最小全域森の辺と、辺ごとの交換する辺を求める。森の辺 i の答えは全域木の重みの和で、森に含まれない辺 i の答えは
// 和から交換する木辺 (i を強制するとき除く辺) の重みを引き、i の重みを足したもの。入出力は NeoLibrary の Scanner と Printer。
// 中身は同じ問題の写し sirkit.cpp と同じ。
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

// 無向グラフの各辺を 1 本だけ除外または強制したときの、最小全域森の辺と交換する辺を求める (MST の感度)。
//   SpanningForestSensitivity minimum_spanning_forest_sensitivity(n, edges);   // edges は SpanningTreeEdge{from, to, weight} (0 始まりの頂点) の列
// SpanningForestSensitivity{forest, exchange} を返す。forest は選んだ森の辺の番号。
// exchange[i] は、森の辺 i を除くとき代わりに入れる最小重みの非木辺 (なければ std::nullopt) で、森に含まれない辺 i では i を強制するとき除く木辺 (自己辺は std::nullopt)。
// 同じ重みの候補は入力の番号が小さいものを選ぶ。非連結・多重辺・負の重みも受け、重みの総和は計算しない。
// 時間は O(n log(n + 1) + m(log(m + 1) + log(n + 1)))、領域は O(n log(n + 1) + m)。
// reinsirk の sirkit-cpp-library の Graph/MST_Sensitivity.cpp (CC0-1.0、https://github.com/reinsirk/sirkit-cpp-library) の写し。
// PAST202004 O の提出が使う。同梱の最小全域森 (minimum_spanning_forest) も spanning_tree_internal の中にある。
// 変えた所: 名前空間 sirkit を spanning_tree_internal に改名し、外には下の名前を using で出す。二重読み込みの防ぎのマクロは NEO_SPANNING_ を頭に付け直し、
// 入力の検査は NDEBUG のときに省く。中のコメントは元のまま、書式も元のまま (整えるのは後に回す)。
// Library: Graph/MST_Sensitivity.cpp
// SPDX-License-Identifier: CC0-1.0
// 参考（1辺の変更と代替辺）: https://atcoder.jp/contests/abc301/editorial/6353
// ドキュメント: https://github.com/reinsirk/sirkit-cpp-library/blob/main/Document/mst_sensitivity.md
//
// API一覧
// minimum_spanning_forest_sensitivity(n,edges): 各辺を1本だけ除外または強制したときの交換辺を求める。
// SpanningForestSensitivity{forest,exchange}: 選んだ森の辺番号と、全入力辺に対応するoptionalの交換辺番号。
// 森に含まれるeでは、eを除外するとき代わりに入れる最小重みの非木辺。なければnullopt。
// 森に含まれないeでは、eを強制するとき除く木辺。自己辺は強制できないのでnullopt。
// 同じ重みの交換候補では入力番号が小さいもの。非連結・多重辺・負の重みも可。重みの総和は計算しない。
// O(n log(n+1)+m(log(m+1)+log(n+1)))時間・O(n log(n+1)+m)領域。

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace spanning_tree_internal {
#ifndef NEO_SPANNING_MINIMUM_SPANNING_TREE_DEFINED
#define NEO_SPANNING_MINIMUM_SPANNING_TREE_DEFINED

struct SpanningTreeEdge
{
    int from;
    int to;
    std::int64_t weight;
};

namespace detail
{
inline void SortSpanningEdgeWeights(std::vector<std::uint64_t> &keys, int id_bits, int weight_bits)
{
    constexpr unsigned kDigitBits = 8;
    constexpr std::size_t kBuckets = 1U << kDigitBits;
    constexpr auto kDigitMask = kBuckets - 1;
    std::vector<std::uint64_t> temporary(keys.size());
    // 並べ替えでも各桁の度数は不変。4桁ずつ一度の走査で数える。
    for (int offset = 0; offset < weight_bits; offset += 32)
    {
        const int shift = offset + id_bits;
        std::array<std::array<std::size_t, kBuckets>, 4> counts{};
        const int digits = std::min(4, (weight_bits - offset + 7) / 8);
        for (auto key : keys)
        {
            const auto w = key >> shift;
            ++counts[0][w & kDigitMask];
            if (digits >= 2) ++counts[1][(w >> 8) & kDigitMask];
            if (digits >= 3) ++counts[2][(w >> 16) & kDigitMask];
            if (digits >= 4) ++counts[3][(w >> 24) & kDigitMask];
        }
        for (int digit = 0; digit < digits; ++digit)
        {
            auto &count = counts[digit];
            if (count[0] == keys.size()) continue;
            std::size_t seen = 0;
            for (auto &bucket : count)
            {
                const auto frequency = bucket;
                bucket = seen;
                seen += frequency;
            }
            for (auto key : keys)
            {
                temporary[count[(key >> (shift + digit * 8)) & kDigitMask]++] = key;
            }
            keys.swap(temporary);
        }
    }
}

inline void SortWideSpanningEdgeWeights(std::span<const SpanningTreeEdge> edges, std::uint64_t minimum,
                                        std::vector<std::uint64_t> &order)
{
    struct Key
    {
        std::uint64_t weight;
        std::size_t id;
    };

    constexpr int kDigitBits = 8;
    constexpr std::size_t kBuckets = 1U << kDigitBits;
    constexpr auto kDigitMask = kBuckets - 1;
    std::vector<Key> keys;
    keys.reserve(edges.size());
    std::uint64_t varying = 0;
    for (std::size_t id = 0; id < edges.size(); ++id)
    {
        const auto weight = static_cast<std::uint64_t>(edges[id].weight) - minimum;
        keys.push_back({weight, id});
        // The minimum becomes zero, so the OR marks all nonconstant digits.
        varying |= weight;
    }
    std::vector<Key> temporary(keys.size());
    while (varying != 0)
    {
        const int shift = std::countr_zero(varying) / kDigitBits * kDigitBits;
        varying &= ~(std::uint64_t{kDigitMask} << shift);
        std::array<std::size_t, kBuckets> count{};
        for (const auto &key : keys)
        {
            ++count[(key.weight >> shift) & kDigitMask];
        }
        std::size_t seen = 0;
        for (auto &bucket : count)
        {
            const auto frequency = bucket;
            bucket = seen;
            seen += frequency;
        }
        for (const auto &key : keys)
        {
            temporary[count[(key.weight >> shift) & kDigitMask]++] = key;
        }
        keys.swap(temporary);
    }
    for (std::size_t i = 0; i < keys.size(); ++i)
    {
        order[i] = keys[i].id;
    }
}
} // namespace detail

inline std::vector<std::size_t> minimum_spanning_forest(int n, std::span<const SpanningTreeEdge> edges)
{
#ifndef NDEBUG
    if (n < 0)
    {
        throw std::invalid_argument("minimum_spanning_forest: negative vertex count");
    }
#endif
    if (edges.empty())
    {
        return {};
    }

    constexpr std::size_t kRadixThreshold = 1024;
    const bool try_radix = edges.size() >= kRadixThreshold;
    auto minimum = edges.front().weight, maximum = minimum;
#ifdef NDEBUG
    if (try_radix)
#endif
    {
        for (const auto &[from, to, weight] : edges)
        {
#ifndef NDEBUG
            if (from < 0 || from >= n || to < 0 || to >= n)
            {
                throw std::out_of_range("minimum_spanning_forest: edge endpoint");
            }
#endif
            minimum = std::min(minimum, weight);
            maximum = std::max(maximum, weight);
        }
    }

    std::vector<std::size_t> result;
    if (n < 2)
    {
        return result;
    }
    std::vector<std::uint64_t> order(edges.size());
    auto id_mask = std::numeric_limits<std::uint64_t>::max();
    const auto unsigned_min = static_cast<std::uint64_t>(minimum);
    const auto weight_range = static_cast<std::uint64_t>(maximum) - unsigned_min;
    const int id_bits = std::bit_width(edges.size() - 1);
    const int weight_bits = std::bit_width(weight_range);
    const auto lighter = [](const auto &a, const auto &b) { return a.weight < b.weight; };
    if (try_radix && (weight_range == 0 || std::is_sorted(edges.begin(), edges.end(), lighter)))
    {
        std::iota(order.begin(), order.end(), std::uint64_t{0});
    }
    else if (try_radix && std::adjacent_find(edges.begin(), edges.end(),
                                             [](const auto &a, const auto &b)
                                             { return a.weight <= b.weight; }) == edges.end())
    {
        // 同じ重みの辺まで反転すると入力順が崩れるため、狭義降順だけを扱う。
        std::iota(order.rbegin(), order.rend(), std::uint64_t{0});
    }
    else if (try_radix && weight_bits <= 8)
    {
        // 1桁なら辺から直接数え、作業用のキー配列を省ける。
        std::array<std::size_t, 256> count{};
        for (const auto &edge : edges) ++count[static_cast<std::uint64_t>(edge.weight) - unsigned_min];
        std::partial_sum(count.begin(), count.end(), count.begin());
        for (std::size_t i = edges.size(); i-- > 0;)
        {
            const auto weight = static_cast<std::uint64_t>(edges[i].weight) - unsigned_min;
            order[--count[weight]] = i;
        }
    }
    else if (try_radix && weight_bits <= 64 - id_bits)
    {
        // 下位ビットに辺番号を載せ、上位の重みだけを安定に並べる。
        id_mask = (std::uint64_t{1} << id_bits) - 1;
        for (std::size_t i = 0; i < order.size(); ++i)
        {
            order[i] = ((static_cast<std::uint64_t>(edges[i].weight) - unsigned_min) << id_bits) | i;
        }
        detail::SortSpanningEdgeWeights(order, id_bits, weight_bits);
    }
    else if (try_radix)
    {
        detail::SortWideSpanningEdgeWeights(edges, unsigned_min, order);
    }
    else
    {
        std::iota(order.begin(), order.end(), std::uint64_t{0});
        std::sort(order.begin(), order.end(), [&](auto a, auto b)
                  {
                      const auto left = edges[static_cast<std::size_t>(a)].weight;
                      const auto right = edges[static_cast<std::size_t>(b)].weight;
                      return left == right ? a < b : left < right;
                  });
    }

    std::vector<int> components(n, -1);
    const auto root = [&components](int vertex)
    {
        while (components[vertex] >= 0)
        {
            const int parent = components[vertex];
            if (components[parent] < 0)
            {
                return parent;
            }
            vertex = components[vertex] = components[parent];
        }
        return vertex;
    };
    const auto limit = static_cast<std::size_t>(n - 1);
    result.reserve(std::min(limit, edges.size()));
    const auto scan = [&]<bool Prefetch>()
    {
        for (std::size_t i = 0; i < order.size(); ++i)
        {
            const auto key = order[i];
#if defined(__GNUC__) || defined(__clang__)
            // 重みが広く分布するときだけ、離れた位置の辺を先読みする。
            if constexpr (Prefetch)
            {
                if (i + 24 < order.size()) __builtin_prefetch(&edges[order[i + 24] & id_mask], 0, 1);
            }
#endif
            const auto id = static_cast<std::size_t>(key & id_mask);
            const auto &edge = edges[id];
            int a = root(edge.from), b = root(edge.to);
            if (a == b)
            {
                continue;
            }
            if (components[a] > components[b])
            {
                std::swap(a, b);
            }
            components[a] += components[b];
            components[b] = a;
            result.push_back(id);
            if (result.size() == limit)
            {
                break;
            }
        }
    };
    if (try_radix && weight_bits > 8) scan.template operator()<true>();
    else scan.template operator()<false>();
    return result;
}

#endif

#ifndef NEO_SPANNING_MST_SENSITIVITY_DEFINED
#define NEO_SPANNING_MST_SENSITIVITY_DEFINED

struct SpanningForestSensitivity
{
    std::vector<std::size_t> forest;
    std::vector<std::optional<std::size_t>> exchange;
};

namespace detail
{
class SpanningForestPathMaximum
{
public:
    SpanningForestPathMaximum(int n, std::span<const SpanningTreeEdge> edges,
                              const std::vector<std::size_t> &ids)
        : levels_(std::bit_width(static_cast<unsigned int>(n))), edges_(edges),
          depth_(n, -1), parent_edge_(n), jumps_(static_cast<std::size_t>(n) * levels_)
    {
        std::vector<std::vector<std::pair<int, std::size_t>>> adjacency(n);
        for (const auto id : ids)
        {
            const auto &[from, to, weight] = edges[id];
            adjacency[from].emplace_back(to, id);
            adjacency[to].emplace_back(from, id);
        }
        std::vector<int> order;
        order.reserve(n);
        for (int root = 0; root < n; ++root)
        {
            if (depth_[root] != -1)
            {
                continue;
            }
            depth_[root] = 0;
            std::fill_n(jumps_.begin() + offset(root), levels_, Jump{root, -1});
            auto cursor = order.size();
            order.push_back(root);
            for (; cursor < order.size(); ++cursor)
            {
                const int v = order[cursor];
                for (const auto &[u, edge] : adjacency[v])
                {
                    if (depth_[u] == -1)
                    {
                        depth_[u] = depth_[v] + 1;
                        parent_edge_[u] = edge;
                        auto *row = jumps_.data() + offset(u);
                        row[0] = {v, u};
                        for (unsigned int level = 1; level < levels_; ++level)
                        {
                            const auto low = row[level - 1];
                            const auto high = jump(low.ancestor, level - 1);
                            row[level] = {high.ancestor, maximum(low.heaviest_child, high.heaviest_child)};
                        }
                        order.push_back(u);
                    }
                }
            }
        }
    }

    [[nodiscard]] int depth(int v) const noexcept { return depth_[v]; }
    [[nodiscard]] int parent(int v) const noexcept { return jump(v, 0).ancestor; }
    [[nodiscard]] std::size_t parent_edge(int v) const noexcept { return parent_edge_[v]; }

    std::pair<int, int> query(int u, int v) const noexcept
    {
        int maximum_child = -1;
        if (depth_[u] < depth_[v])
        {
            std::swap(u, v);
        }
        auto difference = static_cast<unsigned int>(depth_[u] - depth_[v]);
        for (; difference != 0; difference &= difference - 1)
        {
            const auto up = jump(u, static_cast<unsigned int>(std::countr_zero(difference)));
            maximum_child = maximum(maximum_child, up.heaviest_child);
            u = up.ancestor;
        }
        if (u == v)
        {
            return {u, maximum_child};
        }
        for (auto level = levels_; level != 0; )
        {
            --level;
            const auto a = jump(u, level), b = jump(v, level);
            if (a.ancestor != b.ancestor)
            {
                maximum_child = maximum(maximum_child, maximum(a.heaviest_child, b.heaviest_child));
                u = a.ancestor;
                v = b.ancestor;
            }
        }
        return {parent(u), maximum(maximum_child, maximum(u, v))};
    }

private:
    struct Jump
    {
        int ancestor;
        int heaviest_child;
    };

    [[nodiscard]] std::size_t offset(int v) const noexcept
    {
        return static_cast<std::size_t>(v) * levels_;
    }

    [[nodiscard]] Jump jump(int v, unsigned int level) const noexcept
    {
        return jumps_[offset(v) + level];
    }

    [[nodiscard]] int maximum(int a, int b) const noexcept
    {
        if (a == -1)
        {
            return b;
        }
        if (b == -1)
        {
            return a;
        }
        const auto left = parent_edge_[a], right = parent_edge_[b];
        const auto wa = edges_[left].weight, wb = edges_[right].weight;
        return (wa == wb ? left < right : wa > wb) ? a : b;
    }

    unsigned int levels_;
    std::span<const SpanningTreeEdge> edges_;
    std::vector<int> depth_;
    std::vector<std::size_t> parent_edge_;
    std::vector<Jump> jumps_;
};

class SpanningForestUnassigned
{
public:
    explicit SpanningForestUnassigned(int n) : groups_(n, -1), next_(n)
    {
        std::iota(next_.begin(), next_.end(), 0);
    }

    int find(int v)
    {
        return next_[leader(v)];
    }

    int consume(int v, int parent)
    {
        int a = leader(v), b = leader(parent);
        const int next = next_[b];
        if (groups_[a] > groups_[b])
        {
            std::swap(a, b);
        }
        groups_[a] += groups_[b];
        groups_[b] = a;
        next_[a] = next;
        return next;
    }

private:
    int leader(int v)
    {
        auto root = v;
        while (groups_[root] >= 0)
        {
            root = groups_[root];
        }
        while (v != root)
        {
            const int parent = groups_[v];
            groups_[v] = root;
            v = parent;
        }
        return root;
    }

    std::vector<int> groups_, next_;
};
}

inline SpanningForestSensitivity minimum_spanning_forest_sensitivity(
    int n, std::span<const SpanningTreeEdge> edges)
{
    if (n < 0)
    {
        throw std::length_error("minimum_spanning_forest_sensitivity: negative vertex count");
    }
    SpanningForestSensitivity result{minimum_spanning_forest(n, edges),
                                     std::vector<std::optional<std::size_t>>(edges.size())};
    std::vector<std::uint8_t> in_tree(edges.size());
    for (const auto id : result.forest)
    {
        in_tree[id] = 1;
    }
    std::vector<std::size_t> candidates;
    candidates.reserve(edges.size() - result.forest.size());
    for (std::size_t i = 0; i < edges.size(); ++i)
    {
        if (!in_tree[i] && edges[i].from != edges[i].to)
        {
            candidates.push_back(i);
        }
    }
    if (candidates.empty())
    {
        return result;
    }
    std::sort(candidates.begin(), candidates.end(), [&](std::size_t a, std::size_t b)
              {
                  const auto left = edges[a].weight, right = edges[b].weight;
                  return left == right ? a < b : left < right;
              });
    const detail::SpanningForestPathMaximum tree(n, edges, result.forest);
    detail::SpanningForestUnassigned unassigned(n);
    for (const auto id : candidates)
    {
        const auto &[u, v, weight] = edges[id];
        const auto [ancestor, heaviest] = tree.query(u, v);
        result.exchange[id] = tree.parent_edge(heaviest);
        // 最初に辺を通る非木辺が最小の代替辺。割り当てた木辺は次の照会から飛ばす。
        for (const int endpoint : {u, v})
        {
            int x = unassigned.find(endpoint);
            while (tree.depth(x) > tree.depth(ancestor))
            {
                result.exchange[tree.parent_edge(x)] = id;
                x = unassigned.consume(x, tree.parent(x));
            }
        }
    }
    return result;
}

#endif

} // namespace spanning_tree_internal

using spanning_tree_internal::minimum_spanning_forest;
using spanning_tree_internal::minimum_spanning_forest_sensitivity;
using spanning_tree_internal::SpanningForestSensitivity;
using spanning_tree_internal::SpanningTreeEdge;

int main() {
  Scanner in;
  Printer out;
  int n, m;
  in >> n >> m;
  std::vector<SpanningTreeEdge> edges(m);
  for (auto& [u, v, weight] : edges) {
    in >> u >> v >> weight;
    --u, --v;
  }
  const auto result = minimum_spanning_forest_sensitivity(n, edges);
  std::int64_t total = 0;
  std::vector<bool> selected(m, false);
  for (const auto id : result.forest) {
    total += edges[id].weight;
    selected[id] = true;
  }
  for (int i = 0; i < m; ++i) {
    if (selected[i]) {
      out << total << '\n';
    } else {
      const auto remove = result.exchange[i].value();
      out << total - edges[remove].weight + edges[i].weight << '\n';
    }
  }
}
