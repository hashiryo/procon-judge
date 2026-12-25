// 期待出力を作る参照実装。submissions/lib-neo.cpp を pj bundle で 1 ファイルに展開して固定したもの (2026-12-25)。
// NeoLibrary を直しても変わらないので、直したあとの提出はこれと比べられる。
// 小さい入力では brute.cpp と突き合わせてある (pj testdata crosscheck)。
#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#include <bits/allocator.h>
#pragma GCC target("sse3,ssse3,sse4.1,sse4.2,popcnt,cx16,sahf,avx,avx2,bmi,bmi2,fma,f16c,lzcnt,movbe,pclmul,vpclmulqdq")
#endif

// NeoLibrary の ZobristHash (neo/base/ds/hash/ZobristHash.hpp、sirkit の写し) で、A と B の各先頭の集合の
// 指紋を作る。値が初めて出てくるときだけ指紋に足し、クエリは 2 つの指紋が等しいかで答える。見た値は
// HashMap (neo/base/ds/hash/HashMap.hpp) で持つ。入出力は NeoLibrary の Scanner と Printer。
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

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <type_traits>
#include <utility>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <new>
#include <utility>
#include <vector>
#ifdef __linux__
#include <sys/mman.h>
#endif
namespace alloc_internal {
// 以下、生の領域と huge page を頼む vector の allocator。境目 (THRESH) は huge page を頼む大きさで、口のテンプレート引数にする。
// 丸めは境目から決める。境目が 2 MB 未満なら長さを 2 MB の倍数にし (2 MB の huge page を 1 枚以上載せるため)、2 MB なら
// 4 KB の倍数にする。StaggerAlloc だけは、ずらした先頭を 2 MB 境界に切り下げて返すので、境目によらず長さを 2 MB の倍数にする。
// 0 で埋める領域 (ZERO) は Linux では mmap の 0 のページに頼り、2 MB 未満と mmap に失敗したときは calloc にする。
// 0 で埋めない領域は Linux では mmap に置き、2 MB 未満と mmap に失敗したときは new T[n] にする。
constexpr std::size_t HPAGE= std::size_t(1) << 21, PG= 4096;
template <std::size_t THRESH> constexpr std::size_t raw_round= THRESH < HPAGE ? HPAGE : PG;
#ifdef __linux__
// 2 MB 余分に mmap して 2 MB 境界に揃え、前後を munmap で切り、huge page を頼む。失敗したら nullptr を返す。
[[gnu::always_inline]] inline void* mmap_hpage(std::size_t len) {
 void* m= mmap(nullptr, len + HPAGE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
 if(m == MAP_FAILED) return nullptr;
 char *q= static_cast<char*>(m), *a= reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(q) + HPAGE - 1) & ~(HPAGE - 1));
 if(a != q) munmap(q, a - q);
 munmap(a + len, q + HPAGE - a);
 madvise(a, len, MADV_HUGEPAGE);
 return a;
}
#endif
// 1 本の mmap を切り分けて使う、T の n 個分の生の領域。先頭は 2 MB 境界に揃える。
template <class T= unsigned, bool ZERO= false, bool POPULATE= false, std::size_t THRESH= HPAGE>
class RawRegion {
public:
 T* p= nullptr;
#ifdef __linux__
 std::size_t mapped= 0;  // mmap で取った大きさ
#endif
private:
 void release() {
#ifdef __linux__
  if(mapped) {
   munmap(p, mapped);
   return;
  }
#endif
  if constexpr(ZERO) std::free(p);
  else delete[] p;
 }
public:
 RawRegion()= default;
 explicit RawRegion(std::size_t n) { allocate(n); }
 void allocate(std::size_t n) {
  const std::size_t bytes= n * sizeof(T);
#ifdef __linux__
  if(bytes >= THRESH) {
   constexpr std::size_t R= raw_round<THRESH>;
   const std::size_t b= (bytes + R - 1) & ~(R - 1);
   if(void* a= mmap_hpage(b)) {
    if constexpr(POPULATE) madvise(a, b, 23);  // MADV_POPULATE_WRITE (Linux 5.14 から。古い kernel では何もしない)
    p= reinterpret_cast<T*>(a), mapped= b;
    return;
   }
  }
#endif
  if constexpr(ZERO) p= static_cast<T*>(std::calloc(bytes ? bytes : 1, 1));
  else p= new T[n];
 }
 ~RawRegion() { release(); }
 RawRegion(const RawRegion&)= delete;
 RawRegion& operator=(const RawRegion&)= delete;
 RawRegion(RawRegion&& o) noexcept: p(o.p) {
#ifdef __linux__
  mapped= o.mapped, o.mapped= 0;
#endif
  o.p= nullptr;
 }
 RawRegion& operator=(RawRegion&& o) noexcept {
  if(this != &o) {
   release();
   p= o.p, o.p= nullptr;
#ifdef __linux__
   mapped= o.mapped, o.mapped= 0;
#endif
  }
  return *this;
 }
 T* get() const { return p; }
};
// 2 MB 以上の確保を、Linux では 2 MB 境界の mmap に置いて MADV_HUGEPAGE を頼む vector の allocator。境目と丸めは RawRegion と同じで、
// 2 MB 未満と Linux 以外は std::allocator<T> に任せる (alignas 付きの型は型の揃えになる)。
template <class T, std::size_t THRESH= HPAGE> struct MmapAlloc {
 using value_type= T;
 template <class U> struct rebind {
  using other= MmapAlloc<U, THRESH>;
 };
 MmapAlloc()= default;
 template <class U> MmapAlloc(const MmapAlloc<U, THRESH>&) {}
 T* allocate(std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= THRESH) {
   constexpr std::size_t R= raw_round<THRESH>;
   const std::size_t bytes= (n * sizeof(T) + R - 1) & ~(R - 1);
   void* a= mmap_hpage(bytes);
   if(!a) throw std::bad_alloc();
   return reinterpret_cast<T*>(a);
  }
#endif
  return std::allocator<T>().allocate(n);
 }
 void deallocate(T* p, std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= THRESH) {
   constexpr std::size_t R= raw_round<THRESH>;
   munmap(p, (n * sizeof(T) + R - 1) & ~(R - 1));
   return;
  }
#endif
  std::allocator<T>().deallocate(p, n);
 }
 template <class U> bool operator==(const MmapAlloc<U, THRESH>&) const { return true; }
 template <class U> bool operator!=(const MmapAlloc<U, THRESH>&) const { return false; }
};
// resize で新しい要素を 0 で埋めない MmapAlloc (どの要素も使う前に必ず書く配列用)。
template <class T, std::size_t THRESH= HPAGE> struct MmapAllocNoInit: MmapAlloc<T, THRESH> {
 using value_type= T;
 template <class U> struct rebind {
  using other= MmapAllocNoInit<U, THRESH>;
 };
 MmapAllocNoInit()= default;
 template <class U> MmapAllocNoInit(const MmapAllocNoInit<U, THRESH>&) {}
 template <class U> void construct(U* p) noexcept { ::new(static_cast<void*>(p)) U; }
 template <class U, class... A> void construct(U* p, A&&... a) { ::new(static_cast<void*>(p)) U(std::forward<A>(a)...); }
 template <class U> bool operator==(const MmapAllocNoInit<U, THRESH>&) const { return true; }
};
// 確保ごとに先頭をずらす vector の allocator。Tag ごとに数え方を分け、k 回目は (k mod 16) * (2048 + 64) byte ずらす。
// 同じ添字で引く配列がどれも 2 MB 境界から始まると、同じ添字の要素がキャッシュの同じ組を取り合うので、ずらす。
// ずらした分は 2 MB 未満なので、返すときは 2 MB 境界へ切り下げて先頭に戻す。
template <class Tag> inline unsigned stagger_count= 0;
template <class T, class Tag= void> struct StaggerAlloc {
 using value_type= T;
 static constexpr std::size_t STEP= 2048 + 64;
 template <class U> struct rebind {
  using other= StaggerAlloc<U, Tag>;
 };
 StaggerAlloc()= default;
 template <class U> StaggerAlloc(const StaggerAlloc<U, Tag>&) {}
 T* allocate(std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= HPAGE) {
   const std::size_t off= (stagger_count<Tag>++ % 16) * STEP, len= (n * sizeof(T) + off + HPAGE - 1) & ~(HPAGE - 1);
   void* a= mmap_hpage(len);
   if(!a) throw std::bad_alloc();
   return reinterpret_cast<T*>(static_cast<char*>(a) + off);
  }
#endif
  return static_cast<T*>(::operator new(n * sizeof(T)));
 }
 void deallocate(T* p, [[maybe_unused]] std::size_t n) {
#ifdef __linux__
  if(n * sizeof(T) >= HPAGE) {
   char* a= reinterpret_cast<char*>(reinterpret_cast<std::uintptr_t>(p) & ~std::uintptr_t(HPAGE - 1));
   munmap(a, (n * sizeof(T) + (reinterpret_cast<char*>(p) - a) + HPAGE - 1) & ~(HPAGE - 1));
   return;
  }
#endif
  ::operator delete(p);
 }
 template <class U> bool operator==(const StaggerAlloc<U, Tag>&) const { return true; }
 template <class U> bool operator!=(const StaggerAlloc<U, Tag>&) const { return false; }
};
// resize で新しい要素を 0 で埋めない StaggerAlloc (待ち行列や印の配列用)。
template <class T, class Tag= void> struct StaggerAllocNoInit: StaggerAlloc<T, Tag> {
 using value_type= T;
 template <class U> struct rebind {
  using other= StaggerAllocNoInit<U, Tag>;
 };
 StaggerAllocNoInit()= default;
 template <class U> StaggerAllocNoInit(const StaggerAllocNoInit<U, Tag>&) {}
 template <class U> void construct(U* p) noexcept { ::new(static_cast<void*>(p)) U; }
 template <class U, class... A> void construct(U* p, A&&... a) { ::new(static_cast<void*>(p)) U(std::forward<A>(a)...); }
 template <class U> bool operator==(const StaggerAllocNoInit<U, Tag>&) const { return true; }
};
// 0 で埋まった bytes byte の領域を取る。2 MB 以上なら Linux では 2 MB 境界の mmap に置いて MADV_HUGEPAGE を頼み、mapped を true にする。
inline void* alloc_zero(std::size_t bytes, bool& mapped) {
 mapped= false;
#ifdef __linux__
 if(bytes >= HPAGE) {
  if(void* a= mmap_hpage(bytes)) {
   mapped= true;
   return a;
  }
 }
#endif
 return std::calloc(bytes, 1);
}
inline void free_zero(void* p, [[maybe_unused]] std::size_t bytes, [[maybe_unused]] bool mapped) {
#ifdef __linux__
 if(mapped) {
  munmap(p, bytes);
  return;
 }
#endif
 std::free(p);
}
#ifdef __linux__
// [p, p + bytes) の内側にある 2 MB の区切りに huge page を頼み、ページの区切りをまとめて用意させる。
[[gnu::always_inline]] inline void madvise_huge_populate(void* p, std::size_t bytes) {
 const std::uintptr_t s= reinterpret_cast<std::uintptr_t>(p), e= s + bytes;
 const std::uintptr_t hs= (s + HPAGE - 1) & ~(HPAGE - 1), he= e & ~(HPAGE - 1);
 if(hs < he) madvise(reinterpret_cast<void*>(hs), he - hs, MADV_HUGEPAGE);
 const std::uintptr_t ps= (s + PG - 1) & ~(PG - 1), pe= e & ~(PG - 1);
 if(ps < pe) madvise(reinterpret_cast<void*>(ps), pe - ps, 23);  // MADV_POPULATE_WRITE
}
#endif
// v に n 個分の領域を取り (中身はまだ書かない)、Linux ではその領域のページに huge page を頼む。vector の領域は 2 MB 境界から始まるとは
// 限らないので、huge page に載るのは領域の内側にある 2 MB の区切りだけになる。
template <class T> inline void reserve_huge(std::vector<T>& v, std::size_t n) {
 v.reserve(n);
#ifdef __linux__
 const std::uintptr_t b= reinterpret_cast<std::uintptr_t>(v.data()) & ~std::uintptr_t(4095), e= (reinterpret_cast<std::uintptr_t>(v.data() + n) + 4095) & ~std::uintptr_t(4095);
 if(b < e) madvise(reinterpret_cast<void*>(b), e - b, MADV_HUGEPAGE);
#endif
}
// 長さ n の返す列。2^19 byte 以上なら、確保だけしてから 2 MB 境界に揃った中の部分に huge page を頼み、ページの境界に揃った中の部分を
// まとめて用意させてから 0 で埋める (返す vector は std::allocator で確保するしかないので、この順にする)。
template <class T> std::vector<T> make_huge_vector(std::size_t n) {
 std::vector<T> v;
#ifdef __linux__
 if(n * sizeof(T) >= (std::size_t(1) << 19)) {
  v.reserve(n);
  madvise_huge_populate(v.data(), n * sizeof(T));
 }
#endif
 v.resize(n);
 return v;
}
// 容量 n、長さ 0 の返す列 (n 個まで push_back で詰める用)。2^19 byte 以上なら、確保だけしてから 2 MB 境界に揃った中の部分に
// huge page を頼み、ページの境界に揃った中の部分をまとめて用意させる。
template <class T> std::vector<T> make_huge_reserved(std::size_t n) {
 std::vector<T> v;
 v.reserve(n);
#ifdef __linux__
 if(n * sizeof(T) >= (std::size_t(1) << 19)) madvise_huge_populate(v.data(), n * sizeof(T));
#endif
 return v;
}
}  // namespace alloc_internal

// splitmix64 の式。乱数を作るヘッダが使う、生成器の SplitMix64 と、値の仕上げだけの mix。
// 公開の名前ではない。<random> は読まない。
namespace splitmix64_internal {
using u64= unsigned long long;
// 値の仕上げだけ。状態に 0x9e3779b97f4a7c15 を足すのは生成器の側で行う。
[[gnu::always_inline]] inline constexpr u64 mix(u64 z) {
 z= (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
 z= (z ^ (z >> 27)) * 0x94d049bb133111ebull;
 return z ^ (z >> 31);
}
// 状態に 0x9e3779b97f4a7c15 を足してから仕上げ、64 bit の値を 1 つ作る。同じ種からは同じ列が出る。
struct SplitMix64 {
 u64 x;
 SplitMix64()= default;
 explicit constexpr SplitMix64(u64 seed): x(seed) {}
 [[gnu::always_inline]] constexpr u64 next() {
  u64 z= (x+= 0x9e3779b97f4a7c15ull);
  return mix(z);
 }
};
}  // namespace splitmix64_internal

// u64 のキーから V への連想配列。開番地法の線形探索で、キーと値を別の配列に持ち、埋まりが半分を超えたら 2 倍にする。
// キーは bit を反転して持ち、0 を空きの印にするので、calloc や mmap の 0 がそのまま空きになり、表を埋める手間が
// 要らない。反転すると 0 になるキー 2^64 - 1 だけは表の外に置く。キーと値を別の配列にするので、探しているあいだに
// 触るのはキーの配列だけで済み、1 枠あたりも int の値なら 12 byte になる (1 枠に並べると 16 byte)。
// 位置は、表を作るときに steady_clock から取った種をキーに XOR してから 0x9E3779B97F4A7C15 (黄金比の 2^64 倍) を
// 掛け、その上位 bit で決める。掛け算 1 回で済む。種を XOR するのでキーの差がそのまま残らず、種を知らない入力では
// 掛ける定数に合わせた衝突を作れない。乱数の奇数を掛けるだけにすると、連続する整数のキーでまれに種との相性が悪く
// なり、探す長さが乱択のキーの 2 倍から 3 倍になる (100 種のうち数種) ので、掛ける定数は黄金比に固定する。
// 除くときは、後ろの組のうち動かせるものを詰め直す (墓標を置かない)。2 MB 以上の表は、Linux では 2 MB 境界の mmap
// に置いて MADV_HUGEPAGE を頼む。procon-judge の yosupo-associative-array で書き比べた lp_hp を元にしたもの。
template <class V> class HashMap {
 static_assert(std::is_trivially_copyable_v<V>, "V must be trivially copyable (a zero-filled V must equal V())");
 using u64= unsigned long long;
 u64* ks= nullptr;  // キーの bit 反転。0 は空き
 V* vs= nullptr;    // キーが入っている所だけ読む
 int shift= 60;
 std::size_t mask= 15, n= 0;
 u64 seed;
 bool mapped_k= false, mapped_v= false, has_top= false;
 V top= V();  // キー 2^64 - 1 の値
 [[gnu::always_inline]] std::size_t home(u64 key) const { return ((key ^ seed) * 0x9e3779b97f4a7c15ull) >> shift; }
 [[gnu::always_inline]] u64 key_at(std::size_t i) const { return ks[i]; }
 [[gnu::always_inline]] V& val_at(std::size_t i) { return vs[i]; }
 [[gnu::always_inline]] const V& val_at(std::size_t i) const { return vs[i]; }
 [[gnu::always_inline]] void put(std::size_t i, u64 c, V v) { ks[i]= c, vs[i]= v; }
 void alloc_store(std::size_t cap) {
  ks= static_cast<u64*>(alloc_internal::alloc_zero(cap * sizeof(u64), mapped_k));
  vs= static_cast<V*>(alloc_internal::alloc_zero(cap * sizeof(V), mapped_v));
 }
 void rebuild(std::size_t cap) {
  u64* ok= ks;
  V* ov= vs;
  const std::size_t oc= mask + 1;
  const bool omk= mapped_k, omv= mapped_v;
  alloc_store(cap);
  mask= cap - 1, shift= 64 - __builtin_ctzll(cap);
  for(std::size_t j= 0; j < oc; ++j)
   if(ok[j]) {
    std::size_t i= home(~ok[j]);
    while(ks[i]) i= (i + 1) & mask;
    put(i, ok[j], ov[j]);
   }
  alloc_internal::free_zero(ok, oc * sizeof(u64), omk);
  alloc_internal::free_zero(ov, oc * sizeof(V), omv);
 }
 // 表を 2 倍に作り直し、c を入れる空きの位置を返す。伸ばすときだけ呼ぶ。
 [[gnu::noinline]] std::size_t grow_and_find(u64 c) {
  rebuild((mask + 1) * 2);
  return find(c, ~c);
 }
 // キーの組の位置。無ければ、入れるならここに置く空きの位置。
 [[gnu::always_inline]] std::size_t find(u64 c, u64 key) const {
  std::size_t i= home(key);
  while(ks[i] && ks[i] != c) i= (i + 1) & mask;
  return i;
 }
 void release() {
  if(ks) alloc_internal::free_zero(ks, (mask + 1) * sizeof(u64), mapped_k), ks= nullptr;
  if(vs) alloc_internal::free_zero(vs, (mask + 1) * sizeof(V), mapped_v), vs= nullptr;
 }
 void reset() { alloc_store(16), shift= 60, mask= 15, n= 0, has_top= false, top= V(); }
public:
 HashMap(): seed(splitmix64_internal::SplitMix64(std::chrono::steady_clock::now().time_since_epoch().count()).next()) { reset(); }
 ~HashMap() { release(); }
 HashMap(const HashMap&)= delete;
 HashMap& operator=(const HashMap&)= delete;
 HashMap(HashMap&& o) noexcept: ks(o.ks), vs(o.vs), shift(o.shift), mask(o.mask), n(o.n), seed(o.seed), mapped_k(o.mapped_k), mapped_v(o.mapped_v), has_top(o.has_top), top(o.top) { o.reset(); }
 HashMap& operator=(HashMap&& o) noexcept {
  if(this != &o) HashMap(std::move(o)).swap(*this);
  return *this;
 }
 void swap(HashMap& o) noexcept {
  std::swap(ks, o.ks), std::swap(vs, o.vs), std::swap(shift, o.shift), std::swap(mask, o.mask), std::swap(n, o.n);
  std::swap(seed, o.seed), std::swap(mapped_k, o.mapped_k), std::swap(mapped_v, o.mapped_v), std::swap(has_top, o.has_top), std::swap(top, o.top);
 }
 [[gnu::always_inline]] int size() const { return int(n + has_top); }
 [[gnu::always_inline]] bool empty() const { return size() == 0; }
 [[gnu::always_inline]] bool contains(u64 key) const {
  const u64 c= ~key;
  if(c == 0) [[unlikely]]
   return has_top;
  return key_at(find(c, key)) != 0;
 }
 // key の値。無ければ d。
 [[gnu::always_inline]] V get(u64 key, V d= V()) const {
  const u64 c= ~key;
  if(c == 0) [[unlikely]]
   return has_top ? top : d;
  const std::size_t i= find(c, key);
  return key_at(i) ? val_at(i) : d;
 }
 // key の値への参照。無ければ V() で入れる。
 [[gnu::always_inline]] V& operator[](u64 key) {
  const u64 c= ~key;
  if(c == 0) [[unlikely]] {
   if(!has_top) has_top= true, top= V();
   return top;
  }
  std::size_t i= find(c, key);
  if(key_at(i)) return val_at(i);
  if(n + 1 > (mask + 1) / 2) i= grow_and_find(c);
  put(i, c, V()), ++n;
  return val_at(i);
 }
 [[gnu::always_inline]] void set(u64 key, V v) {
  const u64 c= ~key;
  if(c == 0) [[unlikely]] {
   has_top= true, top= v;
   return;
  }
  std::size_t i= find(c, key);
  if(key_at(i)) {
   val_at(i)= v;
   return;
  }
  if(n + 1 > (mask + 1) / 2) i= grow_and_find(c);
  put(i, c, v), ++n;
 }
 // key を除く。あったら true。
 bool erase(u64 key) {
  const u64 c= ~key;
  if(c == 0) [[unlikely]] {
   const bool had= has_top;
   has_top= false;
   return had;
  }
  std::size_t i= find(c, key);
  if(!ks[i]) return false;
  // i の後ろの組のうち、ホームから i を通って今の位置に来たものを i へ詰め、空きを後ろへ送る。
  for(std::size_t j= (i + 1) & mask; ks[j]; j= (j + 1) & mask)
   if(((j - home(~ks[j])) & mask) >= ((j - i) & mask)) put(i, ks[j], vs[j]), i= j;
  ks[i]= 0, --n;
  return true;
 }
 void clear() { release(), reset(); }
 // 入っている (キー, 値) を f(key, value) で 1 つずつ渡す。順番は決まらない。
 template <class F> void for_each(F&& f) const {
  for(std::size_t j= 0; j <= mask; ++j)
   if(ks[j]) f(~ks[j], vs[j]);
  if(has_top) f(~0ull, top);
 }
};

// 集合や多重集合の指紋 (Zobrist ハッシュ)。鍵 (std::uint64_t) を 2 つの 64 bit 値の組 Value に写す。
//   ZobristHash hash;           // 乱数から種を選ぶ
//   ZobristHash hash(seed);     // 種を指定する (constexpr)
//   ZobristHash::Value h = hash(key);
// Value は ^ と + と - でまとめられる。集合では所属が切り替わるときに ^、多重集合では追加と削除に + と - を使う。
// 対応表は持たず、鍵ごとに 1 回の計算で値を出す。比べる 2 つの指紋は同じ対応で作ること。一致には衝突の可能性がある。
// reinsirk の sirkit-cpp-library の DataStructure/Zobrist_Hash.cpp (CC0-1.0) の写し。
// 変えた所: 名前空間 sirkit を外し、混ぜる式は base/core/util/splitmix64.hpp の mix、種は util/rng.hpp の rng() から作る。
// AtCoder ABC250 E の提出が使う。中のコメントと書式は元のまま。
// Library: DataStructure/Zobrist_Hash.cpp
// SPDX-License-Identifier: CC0-1.0 AND LicenseRef-SplitMix64-Public-Domain
// SplitMix64の最終混合: https://prng.di.unimi.it/splitmix64.c（LICENSES/LicenseRef-SplitMix64-Public-Domain.txt）
// 参考（集合の照合）: https://atcoder.jp/contests/abc250/editorial/3933
// ドキュメント: https://github.com/reinsirk/sirkit-cpp-library/blob/main/Document/zobrist_hash.md
//
// API一覧
// ZobristHash()/ZobristHash(seed): 乱数源から種を選ぶ／uint64_tの種を指定する。O(1)。
// operator()(key): uint64_tのキーに対応するZobristHash::Valueを返す。O(1)、対応表の保持は不要。
// ZobristHash::Value{first,second}: 2個の64ビット値。Value{}は空の指紋。
//   ^/^=は各成分のXOR、+/-/+=/-=は各成分の法2^64での加減算、==/!=は両成分の比較。各O(1)。
//   集合では所属が切り替わるときにXOR、多重集合では追加・削除のたびに加減算する。
//   照合では同じ対応を使う。指紋の一致には衝突の可能性がある。

#include <cstdint>
#include <random>
// 提出から使う一様な乱数。状態はこのヘッダの中の inline の変数に 1 つ持ち、最初に使ったときに random_device で種を決める。
// rng() は 64 bit 全体から、rng(lim) は 0 以上 lim 未満から、rng(l, r) は l 以上 r 未満から選ぶ。
// 状態はプロセスで 1 つなので、スレッドを分けて使うときは各自で持つ。
namespace rng_internal {
using u64= unsigned long long;
using u128= unsigned __int128;
// 状態。0 だと xorshift が 0 のままになるので、random_device の値を奇数倍して作る。
inline u64 state= 10150724397891781847ull * std::random_device{}();
// xorshift (シフト 2 回)。今の Library の rng と同じ漸化式。
[[gnu::always_inline]] inline u64 draw() {
 state^= state << 7;
 state^= state >> 9;
 return state;
}
}
// 64 bit 全体から一様に選ぶ。
[[gnu::always_inline]] inline unsigned long long rng() { return rng_internal::draw(); }
// 0 以上 lim 未満から一様に選ぶ。lim >= 1。lim で割った余りではなく、128 bit の積の上位で写すので、偏りは 2^-64 より小さい。
[[gnu::always_inline]] inline unsigned long long rng(unsigned long long lim) { return (unsigned long long)((rng_internal::u128)rng_internal::draw() * lim >> 64); }
// l 以上 r 未満から一様に選ぶ。r > l。
[[gnu::always_inline]] inline long long rng(long long l, long long r) { return l + (long long)rng((unsigned long long)(r - l)); }


class ZobristHash
{
public:
    struct Value
    {
        std::uint64_t first = 0;
        std::uint64_t second = 0;

        friend constexpr bool operator==(const Value &left, const Value &right) noexcept
        {
            return left.first == right.first && left.second == right.second;
        }

        constexpr Value &operator^=(Value other) noexcept
        {
            first ^= other.first;
            second ^= other.second;
            return *this;
        }

        constexpr Value &operator+=(Value other) noexcept
        {
            first += other.first;
            second += other.second;
            return *this;
        }

        constexpr Value &operator-=(Value other) noexcept
        {
            first -= other.first;
            second -= other.second;
            return *this;
        }

        friend constexpr Value operator^(Value left, Value right) noexcept
        {
            return left ^= right;
        }

        friend constexpr Value operator+(Value left, Value right) noexcept
        {
            return left += right;
        }

        friend constexpr Value operator-(Value left, Value right) noexcept
        {
            return left -= right;
        }
    };

    ZobristHash()
    {
        first_seed_ = rng();
        second_seed_ = rng();
    }

    explicit constexpr ZobristHash(std::uint64_t seed) noexcept
        : first_seed_(static_cast<std::uint64_t>(splitmix64_internal::mix(seed + kSeedStep))),
          second_seed_(static_cast<std::uint64_t>(splitmix64_internal::mix(seed + 2 * kSeedStep)))
    {}

    [[nodiscard]] constexpr Value operator()(std::uint64_t key) const noexcept
    {
        return {static_cast<std::uint64_t>(splitmix64_internal::mix(key + first_seed_)),
                static_cast<std::uint64_t>(splitmix64_internal::mix(key ^ second_seed_))};
    }

private:
    static constexpr std::uint64_t kSeedStep = 0x9e3779b97f4a7c15ULL;

    std::uint64_t first_seed_;
    std::uint64_t second_seed_;
};

int main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  const ZobristHash hash(0x9e3779b97f4a7c15ull);
  auto read_prefix= [&]() {
    HashMap<std::uint8_t> seen;
    std::vector<ZobristHash::Value> prefix(n + 1);
    for (int i= 0; i < n; ++i) {
      std::uint64_t key;
      in >> key;
      prefix[i + 1]= prefix[i];
      if (!seen.contains(key)) {
        seen[key]= 1;
        prefix[i + 1]^= hash(key);
      }
    }
    return prefix;
  };
  const auto left= read_prefix();
  const auto right= read_prefix();
  int q;
  in >> q;
  for (int i= 0; i < q; ++i) {
    int x, y;
    in >> x >> y;
    out << (left[x] == right[y] ? "Yes\n" : "No\n");
  }
}
