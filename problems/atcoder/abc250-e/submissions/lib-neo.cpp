// NeoLibrary の ZobristHash (neo/base/ds/hash/ZobristHash.hpp、sirkit の写し) で、A と B の各先頭の集合の
// 指紋を作る。値が初めて出てくるときだけ指紋に足し、クエリは 2 つの指紋が等しいかで答える。見た値は
// HashMap (neo/base/ds/hash/HashMap.hpp) で持つ。入出力は NeoLibrary の Scanner と Printer。
// 中身は同じ問題の写し sirkit.cpp と同じ。
#include <cstdint>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/hash/HashMap.hpp"
#include "neo/base/ds/hash/ZobristHash.hpp"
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
