# 木の形の生成器と愚直解の土台

木のテストデータを作る生成器と、木を根から回る愚直解の土台です。gen.py と、NeoLibrary の木の道具の乱択の突き合わせで使います。すでにある問題の gen.py はテストデータが変わって測り直しになるので触らず、新しい問題から使います。

## 形

`shapes.hpp` (C++) と `shapes.py` (Python) に同じ 7 つの形があります。

| 形 | 中身 |
| --- | --- |
| `path` | 道。i の親は i − 1 |
| `star` | 星。根 0 に全部がぶら下がる |
| `broom` | ほうき。道を n / 3 進んでから、残りを道の終点にまとめて付ける |
| `caterpillar` | 毛虫。道の各頂点に葉を 1 枚ずつぶら下げる |
| `binary` | 完全二分木。i の親は (i − 1) / 2 |
| `k_ary` | 完全 k 分木。i の親は (i − 1) / k。k = 1 は道になる |
| `random` | 乱択。deep_percent の割合で親を i − 1 にして深い形にし、残りは [0, i) から一様に選ぶ |

どの形も、親の列は 0-indexed で、根が 0、親が子より小さい (p_i < i) です。n = 1 なら辺はありません。同じ種から C++ と Python で同じ木が出ることを、n = 1、2、3、10、5×10^5 の各形で確かめてあります。

## C++

`shapes.hpp` は、`pj try` の探索パス (`-Iproblems`) から `#include "_shared/tree/shapes.hpp"` で読めます。

```cpp
#include "_shared/tree/shapes.hpp"

treegen::Rng rng(seed);  // splitmix64。同じ種から Python と同じ木が出る
auto par = treegen::parents(treegen::Shape::random, n, rng, 2, 50);  // k, deep_percent は形による
par = treegen::relabel(rng, par, true);   // 番号を混ぜる。true なら根は 0 のまま
auto es = treegen::edges(par, false);     // (親, 子)。true なら (子, 親)
```

| 関数 | 返すもの |
| --- | --- |
| `parents(shape, n, rng, k = 2, deep_percent = 50)` | 親の列 (根は −1) |
| `parents_path(n)` ほか形ごとの関数 | 親の列 |
| `relabel(rng, par, keep_root)` | 番号を一様乱択に付け直した親の列 |
| `edges(par, flip = false)` | 辺の列。並びは子の番号の昇順 |

`relabel` のあとは親が子より小さいとは限らないので、p_i < i の道を試したいときは呼びません。`relabel` の `keep_root` は根が 0 の親の列 (形の出力) に使います。

## Python

gen.py からは次の形で読みます。`parents[2]` は、問題が problems/<グループ>/<名前>/gen.py の 2 段のときの `problems` です。もっと深く置いた問題では段を合わせてください。

```python
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "_shared" / "tree"))
from shapes import Rng, parents, relabel, edges

rng = Rng(seed)
par = parents("random", n, rng, deep_percent=50)
par = relabel(rng, par, True)
es = edges(par, flip=False)
```

関数の名前と引数は C++ と同じです。形は文字列で選び、`shapes.SHAPES` に 7 つの名前が並んでいます。

## brute.hpp

`brute.hpp` は、辺の列と根から反復の DFS (再帰しない) で木を回る土台です。base の問題の crosscheck の愚直解 (`brute.hpp`) が、これを include して自分の答えを書きます。

```cpp
#include "pj.hpp"
#include "_shared/tree/brute.hpp"

struct Solver {
  BruteTree t;
  explicit Solver(int n, const vector<array<int, 2>> &es) : t(n, es, 0) {}
  // t.par、t.depth、t.subsize、t.pre、t.post、t.tin、t.tout を使って答える
};
```

| メンバ | 中身 |
| --- | --- |
| `par[v]` | 親。根は −1 |
| `depth[v]` | 深さ。根は 0 |
| `subsize[v]` | 部分木の大きさ |
| `tin[v]`、`tout[v]` | 部分木は行きがけ順の区間 [tin[v], tout[v]) に入る。tout[v] = tin[v] + subsize[v] |
| `pre`、`post` | 行きがけ順、帰りがけ順の頂点の並び |
| `lca(u, v)` | 深さをそろえて 1 つずつ上がる素朴な lca |
| `dist(u, v)` | 2 点の距離 (辺の数) |
| `path(u, v)` | u から v への道の頂点。両端を含み、u から v の順 |

頂点は 0 から n − 1 で、連結な木だけを前提にします。入力が 1-indexed なら、呼ぶ側で 1 を引きます。辺の列の要素は、構造化束縛で 2 つの端点に分けられる型なら何でもかまいません。
