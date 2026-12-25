// NeoLibrary の PersistentStack (neo/base/ds/seq/PersistentStack.hpp、sirkit の写し) で ADD と DELETE を版にし、
// SAVE と LOAD はページ番号から版への対応を HashMap (neo/base/ds/hash/HashMap.hpp) で持つ。入出力は NeoLibrary の
// Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include <cstdint>
#include <string>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/hash/HashMap.hpp"
#include "neo/base/ds/seq/PersistentStack.hpp"
int main() {
  Scanner in;
  Printer out;
  int q;
  in >> q;
  using Stack= PersistentStack<int>;
  Stack stack;
  Stack::version_type current= Stack::kEmpty;
  HashMap<Stack::version_type> notebook;
  std::string command;
  std::vector<int> ans(q);
  for (int i= 0; i < q; ++i) {
    in >> command;
    if (command == "DELETE") {
      current= stack.pop(current);
    } else {
      std::uint64_t arg;
      in >> arg;
      if (command == "ADD") current= stack.push(current, int(arg));
      else if (command == "SAVE") notebook[arg]= current;
      else current= notebook.get(arg, Stack::kEmpty);
    }
    ans[i]= stack.empty(current) ? -1 : stack.top(current);
  }
  out.print(ans);
}
