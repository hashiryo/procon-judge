// 期待出力を作る参照実装。submissions/lib-neo.cpp を pj bundle で 1 ファイルに展開して固定したもの (2026-12-26)。
// NeoLibrary を直しても変わらないので、直したあとの提出はこれと比べられる。
// 小さい入力では brute.cpp と突き合わせてある (pj testdata crosscheck)。
#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#include <bits/allocator.h>
#pragma GCC target("sse3,ssse3,sse4.1,sse4.2,popcnt,cx16,sahf,avx,avx2,bmi,bmi2,fma,f16c,lzcnt,movbe,pclmul,vpclmulqdq")
#endif

// NeoLibrary の DynamicBitset (neo/base/ds/range/DynamicBitset.hpp、sirkit の写し) を使う。
// 各行をビット列にして、辺 (u, v) (u < v) ごとに 2 行の AND の 1 の数 (共通の隣) を足し、三角形ごとに 3 回数えているので 3 で割る。
// 入出力は NeoLibrary の Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include <cstdint>
#include <string>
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

// 長さを固定したビット列 (動的な bitset)。1 bit の読み書き、AND の 1 の数、シフト、1 の位置の探索を行う。
//   DynamicBitset bs(n);                    // n bit を 0 で初期化する
//   DynamicBitset bs("1011");               // 高位からの 01 文字列から作る
//   bs.test(pos)、bs.set(pos)、bs.reset(pos)、bs.flip(pos)、bs.count()、bs.count(l, r)
//   bs.intersection_count(other)、bs.intersection_parity(other)   // other との AND の 1 の数とその偶奇
//   bs.shift_or(k)、bs.find_first()、bs.find_next(pos)、bs.find_prev(pos)、bs.resize(n)、bs.to_string()
// x86_64 の gcc と clang では、対応する CPU で POPCNT と AVX2 の経路を選ぶ。arm では __ARM_NEON のときに Neon の経路を使う。
// reinsirk の sirkit-cpp-library の DataStructure/Dynamic_Bitset.cpp (CC0-1.0、https://github.com/reinsirk/sirkit-cpp-library) の写し。
// AtCoder ABC258 G の提出が使う。
// 変えた所: 名前空間 sirkit を dynamic_bitset_internal に改名し、外には DynamicBitset を using で出す。二重読み込みの防ぎのマクロは NEO_DYNAMIC_BITSET_ を頭に付け直し、
// 入力の検査は NDEBUG のときに省く。中のコメントは元のまま、書式も元のまま (整えるのは後に回す)。
// Library: DataStructure/Dynamic_Bitset.cpp
// SPDX-License-Identifier: CC0-1.0
// 参考: https://nyaannyaan.github.io/library/data-structure/dynamic-bitset.hpp.html
// API選定の参考。配置・所有・可変長操作は独立実装。
// ドキュメント: https://github.com/reinsirk/sirkit-cpp-library/blob/main/Document/dynamic_bitset.md
// API一覧
// DynamicBitset(n=0,value=false): n bitを同値で初期化。DynamicBitset(string_view): 高位からの01文字列。
// size()/empty(), words(): bit数/空判定/下位word順のspan<const uint64_t>。末尾の未使用bitは常に0。
// test(pos), operator[](pos) const: bit取得。非const []は代入・bool変換・flip・&=|=^=ができる非所有proxy。
// set()/reset()/flip(): 全bit操作。set(pos,value=true)/reset(pos)/flip(pos): 1 bit操作。全て*thisを返す。
// all()/any()/none(), count(), count(l,r): 全bit判定/1の数/[l,r)の1の数。空のallはtrue。
// intersection_count(other)/intersection_parity(other): ANDの1の数/その偶奇(bool)。&=|=^=と&|^、~、==も使える。==は長さも比較する。
// <<=k / >>=k / <<k / >>k: 固定長の論理shift。空いたbitは0。k>=sizeなら全0。
// shift_or(k): 自身に自身の左shiftをOR。元の各bitを一度だけ参照し、一時bitsetを確保しない。
// find_first()/find_last(), find_next(pos)/find_prev(pos): 1 bit位置。nextはposより後、prevはpos未満。
//   見つからなければsize()。next(pos>=size)もsize、prev(pos>size)は上限をsizeへ丸める。
// resize(n,value=false): 旧bitを保ち新bitを指定値へ。reserve_bits(n): 容量予約。clear(): 0 bitへ。
// to_string(): 高位からの01文字列。copyは独立所有、copy代入/確保失敗時は旧内容を維持。
// move元は空で再利用可。swapはO(1)。word span/proxyはサイズ変更・代入・所有権移動まで使用する。
// 1 bit操作・size/emptyはO(1)。全bit/2項/shift/探索は最悪O(ceil(n/64))、文字列変換はO(n)。
// resize/reserveは再確保時O(ceil(max(旧n,n)/64))、コピーはO(ceil(n/64))。count(l,r)はO((r-l)/64+1)。
// 番号・区間・2項演算の同長・01文字の検査はNDEBUGで除外。容量保護と0判定は維持。
// GCC/Clang x86では対応CPUでPOPCNT/AVX2を選択。SIRKIT_DISABLE_SIMDで追加実装・CPU判定を除外。
// count/AND countは4 wordからPOPCNT、64 wordからAVX2。parityは64 wordからAVX2。
// ClangでAVX2を既定対象にしたビルドは、測定で速かった標準ループの自動vector化を使う。
// AVX-512F向けのビルドやSIRKIT_ENABLE_AVX512では512ビット経路も候補。個数にはAVX512VPOPCNTDQが必要。
// ARM64のNeonも64 wordから専用経路を使う。

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#if !defined(SIRKIT_DISABLE_SIMD) && (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif
#if !defined(SIRKIT_DISABLE_SIMD) && (defined(__aarch64__) || defined(_M_ARM64)) && defined(__ARM_NEON)
#include <arm_neon.h>
#endif

namespace dynamic_bitset_internal {
#ifndef NEO_DYNAMIC_BITSET_DYNAMIC_BITSET_WORD_OPERATIONS_DEFINED
#define NEO_DYNAMIC_BITSET_DYNAMIC_BITSET_WORD_OPERATIONS_DEFINED
namespace detail {
inline constexpr std::size_t kBitsetVectorMinWords = 64;

inline unsigned bitset_word_popcount(std::uint64_t x) noexcept {
    x -= (x >> 1) & UINT64_C(0x5555555555555555);
    x = (x & UINT64_C(0x3333333333333333)) + ((x >> 2) & UINT64_C(0x3333333333333333));
    x = (x + (x >> 4)) & UINT64_C(0x0f0f0f0f0f0f0f0f);
    return static_cast<unsigned>((x * UINT64_C(0x0101010101010101)) >> 56);
}
inline std::size_t bitset_count_words_scalar(const std::uint64_t* words, std::size_t count) noexcept {
    std::size_t result = 0;
    for (std::size_t i = 0; i < count; ++i) result += bitset_word_popcount(words[i]);
    return result;
}
inline std::size_t bitset_intersection_words_scalar(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    std::size_t result = 0;
    for (std::size_t i = 0; i < count; ++i) result += bitset_word_popcount(a[i] & b[i]);
    return result;
}
inline bool bitset_intersection_parity_words_scalar(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < count; ++i) value ^= a[i] & b[i];
    return (bitset_word_popcount(value) & 1) != 0;
}

#if !defined(SIRKIT_DISABLE_SIMD) && (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))

__attribute__((target("popcnt"))) inline std::size_t bitset_count_words_popcnt(const std::uint64_t* a,std::size_t n) noexcept {
    std::size_t s0=0,s1=0,s2=0,s3=0,i=0;
    for(;n-i>=4;i+=4){s0+=static_cast<unsigned>(__builtin_popcountll(a[i]));s1+=static_cast<unsigned>(__builtin_popcountll(a[i+1]));s2+=static_cast<unsigned>(__builtin_popcountll(a[i+2]));s3+=static_cast<unsigned>(__builtin_popcountll(a[i+3]));}
    for(;i<n;++i)s0+=static_cast<unsigned>(__builtin_popcountll(a[i]));
    return s0+s1+s2+s3;
}
__attribute__((target("popcnt"))) inline std::size_t bitset_intersection_words_popcnt(const std::uint64_t* a,const std::uint64_t* b,std::size_t n) noexcept {
    std::size_t s0=0,s1=0,s2=0,s3=0,i=0;
    for(;n-i>=4;i+=4){s0+=static_cast<unsigned>(__builtin_popcountll(a[i]&b[i]));s1+=static_cast<unsigned>(__builtin_popcountll(a[i+1]&b[i+1]));s2+=static_cast<unsigned>(__builtin_popcountll(a[i+2]&b[i+2]));s3+=static_cast<unsigned>(__builtin_popcountll(a[i+3]&b[i+3]));}
    for(;i<n;++i)s0+=static_cast<unsigned>(__builtin_popcountll(a[i]&b[i]));
    return s0+s1+s2+s3;
}
__attribute__((target("avx2,popcnt"))) inline std::size_t bitset_count_words_avx2(const std::uint64_t* a,std::size_t n) noexcept {
    const auto table=_mm256_setr_epi8(0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4);
    const auto mask=_mm256_set1_epi8(15),zero=_mm256_setzero_si256();auto total=zero;std::size_t i=0;
    for(;n-i>=4;i+=4){const auto x=_mm256_loadu_si256(reinterpret_cast<const __m256i*>(a+i));const auto lo=_mm256_shuffle_epi8(table,_mm256_and_si256(x,mask));const auto hi=_mm256_shuffle_epi8(table,_mm256_and_si256(_mm256_srli_epi16(x,4),mask));total=_mm256_add_epi64(total,_mm256_sad_epu8(_mm256_add_epi8(lo,hi),zero));}
    alignas(32) std::uint64_t lanes[4];_mm256_store_si256(reinterpret_cast<__m256i*>(lanes),total);auto result=lanes[0]+lanes[1]+lanes[2]+lanes[3];
    for(;i<n;++i)result+=static_cast<unsigned>(__builtin_popcountll(a[i]));
    return static_cast<std::size_t>(result);
}
__attribute__((target("avx2,popcnt"))) inline std::size_t bitset_intersection_words_avx2(const std::uint64_t* a,const std::uint64_t* b,std::size_t n) noexcept {
    const auto table=_mm256_setr_epi8(0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4,0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4);
    const auto mask=_mm256_set1_epi8(15),zero=_mm256_setzero_si256();auto total=zero;std::size_t i=0;
    for(;n-i>=4;i+=4){const auto x=_mm256_and_si256(_mm256_loadu_si256(reinterpret_cast<const __m256i*>(a+i)),_mm256_loadu_si256(reinterpret_cast<const __m256i*>(b+i)));const auto lo=_mm256_shuffle_epi8(table,_mm256_and_si256(x,mask));const auto hi=_mm256_shuffle_epi8(table,_mm256_and_si256(_mm256_srli_epi16(x,4),mask));total=_mm256_add_epi64(total,_mm256_sad_epu8(_mm256_add_epi8(lo,hi),zero));}
    alignas(32) std::uint64_t lanes[4];_mm256_store_si256(reinterpret_cast<__m256i*>(lanes),total);auto result=lanes[0]+lanes[1]+lanes[2]+lanes[3];
    for(;i<n;++i)result+=static_cast<unsigned>(__builtin_popcountll(a[i]&b[i]));
    return static_cast<std::size_t>(result);
}

__attribute__((target("avx2,popcnt"), noinline)) inline std::size_t bitset_parity_words_avx2(const std::uint64_t* a,const std::uint64_t* b,std::size_t n)noexcept {
    auto total=_mm256_setzero_si256();std::size_t i=0;
    for(;n-i>=4;i+=4)total=_mm256_xor_si256(total,_mm256_and_si256(_mm256_loadu_si256(reinterpret_cast<const __m256i*>(a+i)),_mm256_loadu_si256(reinterpret_cast<const __m256i*>(b+i))));
    alignas(32)std::uint64_t lanes[4];_mm256_store_si256(reinterpret_cast<__m256i*>(lanes),total);auto value=lanes[0]^lanes[1]^lanes[2]^lanes[3];
    for(;i<n;++i)value^=a[i]&b[i];
    return static_cast<unsigned>(__builtin_popcountll(value))&1;
}

inline unsigned bitset_cpu_features() noexcept {
    static const unsigned features = (__builtin_cpu_supports("popcnt") ? 1U : 0U) | (__builtin_cpu_supports("avx2") ? 2U : 0U);
    return features;
}
#endif

#if !defined(SIRKIT_DISABLE_SIMD) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && (defined(__AVX512F__) || defined(SIRKIT_ENABLE_AVX512))
template <bool Intersection>
[[gnu::target("avx512f,avx512vpopcntdq,popcnt")]]
inline std::size_t bitset_count_words_avx512(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    auto total = _mm512_setzero_si512();
    std::size_t i = 0;
    for (; count - i >= 8; i += 8) {
        auto value = _mm512_loadu_si512(a + i);
        if constexpr (Intersection) value = _mm512_and_si512(value, _mm512_loadu_si512(b + i));
        total = _mm512_add_epi64(total, _mm512_maskz_popcnt_epi64(0xff, value));
    }
    auto result = static_cast<std::size_t>(_mm512_reduce_add_epi64(total));
    for (; i < count; ++i) {
        auto value = a[i];
        if constexpr (Intersection) value &= b[i];
        result += static_cast<unsigned>(__builtin_popcountll(value));
    }
    return result;
}

[[gnu::target("avx512f")]]
inline bool bitset_parity_words_avx512(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    auto total = _mm512_setzero_si512();
    std::size_t i = 0;
    for (; count - i >= 8; i += 8) {
        total = _mm512_xor_si512(total, _mm512_and_si512(_mm512_loadu_si512(a + i), _mm512_loadu_si512(b + i)));
    }
    std::uint64_t lanes[8];
    _mm512_storeu_si512(lanes, total);
    std::uint64_t result = 0;
    for (const auto lane : lanes) result ^= lane;
    for (; i < count; ++i) result ^= a[i] & b[i];
    return (bitset_word_popcount(result) & 1) != 0;
}
#endif

#if !defined(SIRKIT_DISABLE_SIMD) && (defined(__aarch64__) || defined(_M_ARM64)) && defined(__ARM_NEON)
template <bool Intersection>
inline uint8x16_t bitset_count_two_words_neon(const std::uint64_t* a, const std::uint64_t* b,
                                             std::size_t offset) noexcept {
    auto value = vld1q_u64(a + offset);
    if constexpr (Intersection) value = vandq_u64(value, vld1q_u64(b + offset));
    return vcntq_u8(vreinterpretq_u8_u64(value));
}

template <bool Intersection>
inline std::size_t bitset_count_words_neon(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    auto total = vdupq_n_u64(0);
    std::size_t i = 0;
    for (; count - i >= 8; i += 8) {
        const auto left = vaddq_u8(bitset_count_two_words_neon<Intersection>(a, b, i),
                                  bitset_count_two_words_neon<Intersection>(a, b, i + 2));
        const auto right = vaddq_u8(bitset_count_two_words_neon<Intersection>(a, b, i + 4),
                                   bitset_count_two_words_neon<Intersection>(a, b, i + 6));
        const auto counts = vaddq_u8(left, right);
        total = vpadalq_u32(total, vpaddlq_u16(vpaddlq_u8(counts)));
    }
    auto result = static_cast<std::size_t>(vaddvq_u64(total));
    for (; i < count; ++i) {
        auto value = a[i];
        if constexpr (Intersection) value &= b[i];
        result += bitset_word_popcount(value);
    }
    return result;
}

inline bool bitset_parity_words_neon(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    auto total = vdupq_n_u64(0);
    std::size_t i = 0;
    for (; count - i >= 2; i += 2) total = veorq_u64(total, vandq_u64(vld1q_u64(a + i), vld1q_u64(b + i)));
    auto result = vgetq_lane_u64(total, 0) ^ vgetq_lane_u64(total, 1);
    for (; i < count; ++i) result ^= a[i] & b[i];
    return (bitset_word_popcount(result) & 1) != 0;
}
#endif

inline std::size_t bitset_count_words_fallback(const std::uint64_t* words, std::size_t count) noexcept {
#if !defined(SIRKIT_DISABLE_SIMD) && (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
#if !(defined(__clang__) && defined(__AVX2__))
    if (count >= 4) {
        const auto features = bitset_cpu_features();
        if (count >= 64 && features == 3) return bitset_count_words_avx2(words, count);
        if (features & 1) return bitset_count_words_popcnt(words, count);
    }
#endif
#endif
    return bitset_count_words_scalar(words, count);
}
inline std::size_t bitset_intersection_words_fallback(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
#if !defined(SIRKIT_DISABLE_SIMD) && (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
#if !(defined(__clang__) && defined(__AVX2__))
    if (count >= 4) {
        const auto features = bitset_cpu_features();
        if (count >= 64 && features == 3) return bitset_intersection_words_avx2(a, b, count);
        if (features & 1) return bitset_intersection_words_popcnt(a, b, count);
    }
#endif
#endif
    return bitset_intersection_words_scalar(a, b, count);
}
inline bool bitset_intersection_parity_words_fallback(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
#if !defined(SIRKIT_DISABLE_SIMD) && (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
#if !(defined(__clang__) && defined(__AVX2__))
    if (count >= 64 && bitset_cpu_features() == 3) return bitset_parity_words_avx2(a, b, count) != 0;
#endif
#endif
    return bitset_intersection_parity_words_scalar(a, b, count);
}

template <bool Intersection, bool Parity>
inline std::size_t bitset_reduce_words_fallback(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    if constexpr (Parity) return bitset_intersection_parity_words_fallback(a, b, count);
    else if constexpr (Intersection) return bitset_intersection_words_fallback(a, b, count);
    else return bitset_count_words_fallback(a, count);
}

#if !defined(SIRKIT_DISABLE_SIMD) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && (defined(__AVX512F__) || defined(SIRKIT_ENABLE_AVX512))
template <bool Intersection, bool Parity = false>
inline std::size_t bitset_reduce_words(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    if (count >= kBitsetVectorMinWords && __builtin_cpu_supports("avx512f")) {
        if constexpr (Parity) {
            return bitset_parity_words_avx512(a, b, count);
        } else if (__builtin_cpu_supports("avx512vpopcntdq") && __builtin_cpu_supports("popcnt")) {
            return bitset_count_words_avx512<Intersection>(a, b, count);
        }
    }
    return bitset_reduce_words_fallback<Intersection, Parity>(a, b, count);
}
#elif !defined(SIRKIT_DISABLE_SIMD) && (defined(__aarch64__) || defined(_M_ARM64)) && defined(__ARM_NEON)
template <bool Intersection, bool Parity = false>
inline std::size_t bitset_reduce_words(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    if (count >= kBitsetVectorMinWords) {
        if constexpr (Parity) return bitset_parity_words_neon(a, b, count);
        else return bitset_count_words_neon<Intersection>(a, b, count);
    }
    return bitset_reduce_words_fallback<Intersection, Parity>(a, b, count);
}
#else
template <bool Intersection, bool Parity = false>
inline std::size_t bitset_reduce_words(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    return bitset_reduce_words_fallback<Intersection, Parity>(a, b, count);
}
#endif

inline std::size_t bitset_count_words(const std::uint64_t* words, std::size_t count) noexcept {
    return bitset_reduce_words<false>(words, nullptr, count);
}
inline std::size_t bitset_intersection_words(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    return bitset_reduce_words<true>(a, b, count);
}
inline bool bitset_intersection_parity_words(const std::uint64_t* a, const std::uint64_t* b, std::size_t count) noexcept {
    return bitset_reduce_words<true, true>(a, b, count) != 0;
}
}
#endif

#ifndef NEO_DYNAMIC_BITSET_DYNAMIC_BITSET_DEFINED
#define NEO_DYNAMIC_BITSET_DYNAMIC_BITSET_DEFINED
namespace detail {
inline std::size_t DynamicBitsetWordCount(std::size_t bits, std::size_t maximum) {
    const auto count = bits / 64 + (bits % 64 != 0);
    if (count > maximum) throw std::length_error("DynamicBitset capacity");
    return count;
}
}

class DynamicBitset {
    std::size_t size_ = 0;
    std::vector<std::uint64_t> words_;
    static constexpr std::uint64_t low_mask(unsigned bits) noexcept {
        return bits == 64 ? ~std::uint64_t{0} : (std::uint64_t{1} << bits) - 1;
    }
    static std::size_t word_count(std::size_t bits) {
        return detail::DynamicBitsetWordCount(bits, std::vector<std::uint64_t>().max_size());
    }
    void mask_tail() noexcept { if (size_ % 64) words_.back() &= low_mask(static_cast<unsigned>(size_ % 64)); }
    void check_position(std::size_t pos) const {
#ifndef NDEBUG
        if (pos >= size_) throw std::out_of_range("DynamicBitset position");
#else
        (void)pos;
#endif
    }
    void check_length(const DynamicBitset& other) const {
#ifndef NDEBUG
        if (size_ != other.size_) throw std::invalid_argument("DynamicBitset length mismatch");
#else
        (void)other;
#endif
    }
public:
    class reference {
        std::uint64_t* word_;
        std::uint64_t mask_;
        friend class DynamicBitset;
        reference(std::uint64_t& word, std::uint64_t mask) noexcept : word_(&word), mask_(mask) {}
    public:
        reference(const reference&) noexcept = default;
        operator bool() const noexcept { return (*word_ & mask_) != 0; }
        bool operator~() const noexcept { return !static_cast<bool>(*this); }
        reference& operator=(bool value) noexcept { if (value) *word_ |= mask_; else *word_ &= ~mask_; return *this; }
        reference& operator=(const reference& other) noexcept { return *this = static_cast<bool>(other); }
        reference& flip() noexcept { *word_ ^= mask_; return *this; }
        reference& operator&=(bool value) noexcept { if (!value) *word_ &= ~mask_; return *this; }
        reference& operator|=(bool value) noexcept { if (value) *word_ |= mask_; return *this; }
        reference& operator^=(bool value) noexcept { if (value) *word_ ^= mask_; return *this; }
    };
    explicit DynamicBitset(std::size_t n = 0, bool value = false) : size_(n), words_(word_count(n), value ? ~std::uint64_t{0} : 0) { mask_tail(); }
    explicit DynamicBitset(std::string_view text) : DynamicBitset(text.size()) {
        for (std::size_t i = 0; i < text.size(); ++i) {
            const char c = text[i];
#ifndef NDEBUG
            if (c != '0' && c != '1') throw std::invalid_argument("DynamicBitset binary string");
#endif
            if (c == '1') { const auto pos = text.size() - 1 - i; words_[pos / 64] |= std::uint64_t{1} << (pos % 64); }
        }
    }
    DynamicBitset(const DynamicBitset&) = default;
    DynamicBitset& operator=(const DynamicBitset& other) { if (this != &other) { DynamicBitset copy(other); swap(copy); } return *this; }
    DynamicBitset(DynamicBitset&& other) noexcept { swap(other); }
    DynamicBitset& operator=(DynamicBitset&& other) noexcept { if (this != &other) { clear(); swap(other); } return *this; }
    void swap(DynamicBitset& other) noexcept { std::swap(size_, other.size_); words_.swap(other.words_); }
    friend void swap(DynamicBitset& a, DynamicBitset& b) noexcept { a.swap(b); }
    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    std::span<const std::uint64_t> words() const noexcept { return words_; }
    bool test(std::size_t pos) const { check_position(pos); return ((words_[pos / 64] >> (pos % 64)) & 1) != 0; }
    bool operator[](std::size_t pos) const { return test(pos); }
    reference operator[](std::size_t pos) { check_position(pos); return reference(words_[pos / 64], std::uint64_t{1} << (pos % 64)); }
    DynamicBitset& set() noexcept { std::fill(words_.begin(), words_.end(), ~std::uint64_t{0}); mask_tail(); return *this; }
    DynamicBitset& reset() noexcept { std::fill(words_.begin(), words_.end(), 0); return *this; }
    DynamicBitset& flip() noexcept { for (auto& word : words_) word = ~word; mask_tail(); return *this; }
    DynamicBitset& set(std::size_t pos, bool value = true) { check_position(pos); const auto mask = std::uint64_t{1} << (pos % 64); if (value) words_[pos / 64] |= mask; else words_[pos / 64] &= ~mask; return *this; }
    DynamicBitset& reset(std::size_t pos) { return set(pos, false); }
    DynamicBitset& flip(std::size_t pos) { check_position(pos); words_[pos / 64] ^= std::uint64_t{1} << (pos % 64); return *this; }
    bool any() const noexcept { for (const auto word : words_) if (word) return true; return false; }
    bool none() const noexcept { return !any(); }
    bool all() const noexcept {
        if (words_.empty()) return true;
        for (std::size_t i = 0; i + 1 < words_.size(); ++i) if (words_[i] != ~std::uint64_t{0}) return false;
        return words_.back() == low_mask(static_cast<unsigned>(size_ % 64 == 0 ? 64 : size_ % 64));
    }
    std::size_t count() const noexcept { return ::dynamic_bitset_internal::detail::bitset_count_words(words_.data(), words_.size()); }
    std::size_t count(std::size_t l, std::size_t r) const {
#ifndef NDEBUG
        if (l > r || r > size_) throw std::out_of_range("DynamicBitset range");
#endif
        if (l == r) return 0;
        const auto first = l / 64, last = (r - 1) / 64;
        const auto left = ~std::uint64_t{0} << (l % 64);
        const auto right = low_mask(static_cast<unsigned>(r % 64 == 0 ? 64 : r % 64));
        if (first == last) return ::dynamic_bitset_internal::detail::bitset_word_popcount(words_[first] & left & right);
        return ::dynamic_bitset_internal::detail::bitset_word_popcount(words_[first] & left)
            + ::dynamic_bitset_internal::detail::bitset_count_words(words_.data() + first + 1, last - first - 1)
            + ::dynamic_bitset_internal::detail::bitset_word_popcount(words_[last] & right);
    }
    std::size_t intersection_count(const DynamicBitset& other) const { check_length(other); return ::dynamic_bitset_internal::detail::bitset_intersection_words(words_.data(), other.words_.data(), words_.size()); }
    bool intersection_parity(const DynamicBitset& other) const { check_length(other); return ::dynamic_bitset_internal::detail::bitset_intersection_parity_words(words_.data(), other.words_.data(), words_.size()); }
    DynamicBitset& operator&=(const DynamicBitset& other) { check_length(other); for (std::size_t i = 0; i < words_.size(); ++i) words_[i] &= other.words_[i]; return *this; }
    DynamicBitset& operator|=(const DynamicBitset& other) { check_length(other); for (std::size_t i = 0; i < words_.size(); ++i) words_[i] |= other.words_[i]; return *this; }
    DynamicBitset& operator^=(const DynamicBitset& other) { check_length(other); for (std::size_t i = 0; i < words_.size(); ++i) words_[i] ^= other.words_[i]; return *this; }
    friend DynamicBitset operator&(DynamicBitset a, const DynamicBitset& b) { a &= b; return a; }
    friend DynamicBitset operator|(DynamicBitset a, const DynamicBitset& b) { a |= b; return a; }
    friend DynamicBitset operator^(DynamicBitset a, const DynamicBitset& b) { a ^= b; return a; }
    friend DynamicBitset operator~(DynamicBitset value) { value.flip(); return value; }
    bool operator==(const DynamicBitset& other) const noexcept { return size_ == other.size_ && words_ == other.words_; }
    DynamicBitset& operator<<=(std::size_t shift) noexcept {
        if (shift >= size_) return reset();
        if (!shift) return *this;
        const auto whole = shift / 64; const auto bits = static_cast<unsigned>(shift % 64);
        for (auto i = words_.size(); i != 0;) { --i; std::uint64_t value = 0;
            if (i >= whole) { value = words_[i - whole] << bits; if (bits && i > whole) value |= words_[i - whole - 1] >> (64 - bits); }
            words_[i] = value;
        }
        mask_tail(); return *this;
    }
    DynamicBitset& operator>>=(std::size_t shift) noexcept {
        if (shift >= size_) return reset();
        if (!shift) return *this;
        const auto whole = shift / 64; const auto bits = static_cast<unsigned>(shift % 64);
        for (std::size_t i = 0; i < words_.size(); ++i) { std::uint64_t value = 0; const auto source = i + whole;
            if (source < words_.size()) { value = words_[source] >> bits; if (bits && source + 1 < words_.size()) value |= words_[source + 1] << (64 - bits); }
            words_[i] = value;
        }
        return *this;
    }
    friend DynamicBitset operator<<(DynamicBitset value, std::size_t shift) { value <<= shift; return value; }
    friend DynamicBitset operator>>(DynamicBitset value, std::size_t shift) { value >>= shift; return value; }
    DynamicBitset& shift_or(std::size_t shift) noexcept {
        if (!shift || shift >= size_) return *this;
        const auto whole = shift / 64; const auto bits = static_cast<unsigned>(shift % 64);
        for (auto i = words_.size(); i != whole;) { --i; auto value = words_[i - whole] << bits;
            if (bits && i > whole) value |= words_[i - whole - 1] >> (64 - bits);
            words_[i] |= value;
        }
        mask_tail(); return *this;
    }
    std::size_t find_first() const noexcept {
        for (std::size_t i = 0; i < words_.size(); ++i) if (words_[i]) return i * 64 + static_cast<unsigned>(std::countr_zero(words_[i]));
        return size_;
    }
    std::size_t find_next(std::size_t pos) const noexcept {
        if (pos >= size_ || ++pos == size_) return size_;
        auto i = pos / 64; const auto word = words_[i] & (~std::uint64_t{0} << (pos % 64));
        if (word) return i * 64 + static_cast<unsigned>(std::countr_zero(word));
        while (i < words_.size() - 1) { ++i; if (words_[i]) return i * 64 + static_cast<unsigned>(std::countr_zero(words_[i])); }
        return size_;
    }
    std::size_t find_prev(std::size_t pos) const noexcept {
        pos = std::min(pos, size_); if (!pos) return size_; --pos;
        auto i = pos / 64; const auto word = words_[i] & low_mask(static_cast<unsigned>(pos % 64 + 1));
        if (word) return i * 64 + 63 - static_cast<unsigned>(std::countl_zero(word));
        while (i) { --i; if (words_[i]) return i * 64 + 63 - static_cast<unsigned>(std::countl_zero(words_[i])); }
        return size_;
    }
    std::size_t find_last() const noexcept { return find_prev(size_); }
    void reserve_bits(std::size_t n) { words_.reserve(word_count(n)); }
    void resize(std::size_t n, bool value = false) {
        const auto old = size_; words_.resize(word_count(n), value ? ~std::uint64_t{0} : 0);
        if (n > old && value && old % 64) words_[old / 64] |= ~std::uint64_t{0} << (old % 64);
        size_ = n; mask_tail();
    }
    void clear() noexcept { words_.clear(); size_ = 0; }
    std::string to_string() const {
        std::string result(size_, '0');
        for (std::size_t i = 0; i < size_; ++i) if ((words_[i / 64] >> (i % 64)) & 1) result[size_ - 1 - i] = '1';
        return result;
    }
};
#endif

} // namespace dynamic_bitset_internal

using dynamic_bitset_internal::DynamicBitset;

int main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  std::vector<DynamicBitset> graph;
  graph.reserve(n);
  for (int i = 0; i < n; ++i) {
    std::string row;
    in >> row;
    graph.emplace_back(row);
  }
  std::int64_t total = 0;
  for (int u = 0; u < n; ++u)
    for (int v = u + 1; v < n; ++v)
      if (graph[u].test(n - 1 - v)) total += static_cast<std::int64_t>(graph[u].intersection_count(graph[v]));
  out << total / 3 << '\n';
}
