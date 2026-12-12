# procon-judge

自分用のオンラインジャッジです。`problems/` の下に問題を、その `submissions/` に提出を置いて main に push します。GitHub Actions が 4 つの環境 (x64 と arm、それぞれ gcc と clang) で提出をコンパイルして走らせ、正誤と時間とメモリを記録します。記録は `results` ブランチに溜まり、順位表と提出ページを https://hashiryo.github.io/procon-judge/ に出します。設計と実装の記録は [DESIGN.md](DESIGN.md) にあり、この README はそこから日常の操作だけを抜き出したものです。

AtCoder の提出ページに無いものが 1 つあります。提出はリポジトリの中のファイルなので、include している自分のライブラリ (hashiryo/Library と hashiryo/NeoLibrary) が変わると自動で測り直され、同じ URL のページが最新の記録を指し続けます。

## 手元の用意

`uv` があれば動きます。依存は `pyproject.toml` にあり、`uv run pj --help` で CLI が出ます。

```
git clone https://github.com/hashiryo/procon-judge.git
cd procon-judge
git submodule update --init third_party/simde
uv run pj libs fetch
uv run pj problems list | head
```

`lib/` などのライブラリの置き場は `libraries.toml` の `dir` で決まり、git 管理外です。`pj libs fetch` が各ライブラリの `repo` をその `dir` に取ります。CI は実行のたびに最新を取るので、手元も自分で用意します。無いままだと、そのライブラリを include する提出が include 未解決になって走りません。

ライブラリの作業ツリーが隣にあるなら、取らずに `ln -s ../Library lib` や `ln -s ../NeoLibrary neolib` のようにシンボリックリンクを張ってもかまいません。`pj libs fetch` は置き場が既にあれば触りません。まだ commit していない変更を、手元の `pj repro` などでそのまま試せます。CI は手元の置き場を見ずに各ライブラリの既定のブランチを取るので、CI に測らせるときはライブラリを先に push します。

手元の環境は `environments.toml` の `local` で、`c++` (macOS では Apple clang) を使います。CI の 4 環境は GitHub のランナーでしか動きません。

テストデータの保管庫は private リポジトリ hashiryo/procon-judge-testdata の Release アセットです。読み書きするには fine-grained PAT を環境変数 `TESTDATA_TOKEN` に入れます。無くても、判定サイトから直接取れる取得元 (Library Checker、AOJ、yukicoder、LOJ) は原本から取れます。yukicoder は `YUKICODER_TOKEN` も要ります。

`.results/` は `results` ブランチの中身 (問題ごとの jsonl) を置く場所で、これも git 管理外です。手元で `pj plan` や `pj site build` を試すときや、CI で測り済みのものを飛ばして走らせたいときに用意します。無ければ全部が未計測として扱われるだけです。

```
git fetch origin results
rm -rf .results && mkdir .results
git archive origin/results | tar -x -C .results
```

## リポジトリの構成

| 場所 | 中身 |
| --- | --- |
| `problems/<グループ>/<名前>/problem.toml` | 問題の定義。id、制限、ハーネスの種別、テストデータの取得元、出力比較 |
| `problems/<グループ>/<名前>/base.cpp` | ハーネス。`harness.kind = "base"` のときだけ |
| `problems/<グループ>/<名前>/common.hpp` | その問題の提出だけが共有するもの。省略可 |
| `problems/<グループ>/<名前>/gen.py` | 自作テストデータのジェネレータ。`testdata.source = "local"` のときだけ |
| `problems/<グループ>/<名前>/submissions/` | 提出。base なら `.hpp`、raw なら `.cpp` |
| `problems/_shared/<名前>/` | 問題をまたいで提出が使うヘッダ。problem.toml が無いので問題ではない |
| `harness/pj.hpp` | 全問題のハーネスと提出が共有するもの |
| `environments.toml` | 環境 (コンパイラとフラグ) の定義 |
| `testdata.toml` | Library Checker の問題集のコミットの pin |
| `libraries.toml` | 提出が include するライブラリの置き場 (`dir`) と取得元 (`repo`)、そのページへのリンクの形 |
| `pj/` | 実装 (Python)。`tests/` に pytest |
| `.github/workflows/judge.yml` | CI |

## 問題を足す

### 1. ディレクトリと problem.toml

問題のディレクトリを作り、`problem.toml` を置きます。`problems/` の下は何段でも掘れて、そこからの各段を `-` で繋いだものが id です。`problems/atcoder/abc172-d/` なら `atcoder-abc172-d`、`problems/self/gf2-64/pow/` なら `self-gf2-64-pow` です。`problem.toml` の `id` はこれと一致させます。判定サイトの問題は接頭辞のディレクトリ (`atcoder/`、`aoj/`、`yosupo/`、`yuki/`、`loj/` など) に置きます。自作の問題は `self/` の下で族ごとに分け (`self/gf2-64/`、`self/modulo-test/` など)、族の無いものは `problems/self/warshall-floyd/` のように `self/` の直下に置きます。id は `<出どころ>-<問題>` の形で、出どころはテストデータの取得元ではなく、問題そのものがどこの問題かです。

| 出どころ | 接頭辞 | 例 |
| --- | --- | --- |
| Library Checker | `yosupo-` | `yosupo-unionfind` |
| AOJ | `aoj-` | `aoj-DSL_2_B` |
| yukicoder | `yuki-` | `yuki-1234` |
| AtCoder | `atcoder-` | `atcoder-abc172-d` |
| LOJ | `loj-` | `loj-6620` |
| HackerRank、CSES、Codeforces、QOJ、HDU など | `hackerrank-`、`cses-`、`cf-`、`qoj-`、`hdu-` | `cses-2132` |
| 自作 | `self-` | `self-gf2-64-pow` |

id は `results` ブランチの記録のファイル名と保管庫のアセット名になるので、あとから変えるときは記録を新しい id へ移さないと全部測り直しになり、保管庫のアセットも孤児になります (移し方は「問題を消す」の節)。付けるときに決めます。

Library Checker の問題を、自分のライブラリと手書きの実装で比べる形の例です。置き場所は `problems/yosupo/unionfind/` です。

```toml
id = "yosupo-unionfind"
title = "Unionfind"

[limits]
tle_sec = 5.0
mle_mb = 1024

[harness]
kind = "base"

[testdata]
source = "library_checker"
name = "data_structure/unionfind"

[compare]
kind = "checker"
```

自作のテストデータで速さを比べる形の例です。置き場所は `problems/self/gf2-64/pow/` です。

```toml
id = "self-gf2-64-pow"
title = "GF(2^64) の冪"

[limits]
tle_sec = 10.0
mle_mb = 512

[harness]
kind = "base"

[testdata]
source = "local"
generator = "gen.py"
count = 7
reference = "submissions/reference.hpp"

[compare]
kind = "tokens"
```

`title` は表示にだけ使います。判定サイトから取る問題は `uv run pj problems titles --problem <id> --fix` で判定サイトの名前に揃えます。手で書くと違う名前になりがちです。`local` や `manual` や `none` の問題には判定サイトの名前が無いので手で付けます。`url` は元の問題のページで、`source` が `none` か `manual` の問題だけに書きます。ほかは `source` と `name` から組めます。

`[limits]` の `tle_sec` はケースごとの実時間の上限で、超えたら kill して TLE にします。`mle_mb` はピーク RSS の後判定です。入力を全部メモリに読むハーネスの形なので、元の判定サイトの制限に合わせる意味はなく、このハーネスでの制限として決めます。RSS には実行ファイルと libc のぶんで何もしないプログラムでも数 MB が乗るので、きつくしすぎないでください。既定は 5 秒と 256 MB です。

`[harness]` の `kind` は `base` か `raw` です。`base` は問題が `base.cpp` を持ち、提出はそれが決めたインターフェースを実装します。入出力はハーネスが担当し、計測区間の時間 (algo 時間) が順位表の基準になります。`raw` は提出が `main()` ごと持ち、判定サイトの入出力をそのまま読み書きします。実装が 1 本しか無い verify の置き場で、計測区間が無いので順位表にはなりません。

`[testdata]` の `source` はテストデータの取得元です。

| source | 説明 | 追加の項目 |
| --- | --- | --- |
| `library_checker` | yosupo06/library-checker-problems を `testdata.toml` のコミットで clone して生成します | `name` に問題のパス |
| `aoj` | judgedat の API から取ります | `name` に問題 ID |
| `yukicoder` | API から取ります。`YUKICODER_TOKEN` が要ります | `name` に問題 ID |
| `loj` | API から取ります | `name` に問題の番号 |
| `manual` | 手で取り込んで保管庫に置いたものだけを使います | `name` に識別子 (通常は id) |
| `local` | リポジトリ内のジェネレータと参照実装で作ります | `generator`、`count`、`reference` |
| `none` | テストデータを使いません | なし |

`[compare]` の `kind` は出力の比べ方です。

| kind | 説明 |
| --- | --- |
| `tokens` | 空白と改行を無視してトークン列を比べます。既定です |
| `float` | トークン比較で数値の誤差を許します。`abs_tol` か `rel_tol` を書きます |
| `checker` | チェッカに委ねます。Library Checker の問題は同梱のものを使い、それ以外は問題のディレクトリに `checker.cpp` を置きます |
| `exit_code` | 期待出力を使わず、終了コードが 0 なら AC です。`source = "none"` の自己検証用です |
| `compile_only` | 実行せず、コンパイルが通れば AC です。テストデータが公開されていない AtCoder の問題はこれにします |

書いたら `uv run pj problems check --problem <id>` で検証します。id とディレクトリ名の不一致や、`source` と接頭辞の食い違いはここで分かります。

### 2. ハーネス base.cpp

`kind = "base"` の問題は `base.cpp` を書きます。入力を全部読んでから計測区間に入り、提出が実装する型か関数を呼び、出力は文字列に溜めて最後に書き、末尾で `report_metrics` に計測区間のナノ秒を渡します。

```cpp
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/naive.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<array<int, 3>> qs(q);
  for (auto &e : qs) must_scan(scanf("%d %d %d", &e[0], &e[1], &e[2]), 3);

  Solver uf(n);
  string out;
  auto t0 = chrono::steady_clock::now();
  for (auto &e : qs) {
    if (e[0] == 0) uf.unite(e[1], e[2]);
    else out += uf.same(e[1], e[2]) ? "1\n" : "0\n";
  }
  auto t1 = chrono::steady_clock::now();

  fputs(out.c_str(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
```

`SUBMISSION_HPP` は `pj` がコンパイルのとき `-D` で提出ごとに差し替えます。`#ifndef` の既定はエディタで単体表示したときの補完のためです。

インターフェースは問題ごとに決めますが、形は 2 つに寄せます。クエリを順に処理する問題は、構築に初期状態だけを渡して計測区間の中でクエリを 1 つずつ渡す `Solver` にします。先の入力を構築へ渡すと、オフラインの前処理を計測区間の外に置ける実装だけが有利になるからです。1 回の計算で答えが出る問題は、構築と `run()` と `answer()` の 3 段に分けます。内部表現への変換が計測区間の外に出ます。関数 1 本で足りる問題は、構造体の静的メンバ関数にせず、自由関数 `run` を実装させます (`vector<u64> run(const vector<u64>& a)` のような形)。

ハーネスからは `mylib/...` を include しません。ライブラリを取れなかった回に問題ごと止まるのと、ライブラリを直しただけで手書きの実装まで測り直しになるのを避けるためです。剰余を扱う問題でも入出力は素の整数でやりとりして、提出が自分の型に直します。同じ問題の提出だけで共有したいもの (作用素の定義など) は `common.hpp` に置きます。こちらはライブラリを include してかまいません。

`harness/pj.hpp` には `must_scan`、`read_token`、`read_ints`、`print_all`、`report_metrics` があります。ここを変えると全問題が測り直しになるので、問題ごとの事情は `common.hpp` に書きます。

### 3. テストデータ

判定サイトから取る取得元 (`library_checker`、`aoj`、`yukicoder`、`loj`) は何もしなくてよいです。CI が最初に測るとき原本から取って保管庫へ上げ、以後は保管庫から取ります。手元で先に確かめるなら `uv run pj fetch --problem <id>` です。

`local` は `gen.py` と参照実装を書きます。`gen.py` は seed を 1 つ引数に取り、そのケースの入力を stdout に出します。`count` 個の seed を 0 から順に使うので生成は決定的です。`uv run --script` で動かすので、依存があれば PEP 723 のメタデータで書きます。参照実装は `kind = "base"` なら提出と同じ形の `.hpp` で、`submissions/reference.hpp` に置いて `reference` にそのパスを書けば、期待出力を作るものがそのまま順位表の 1 行になります。ジェネレータかハーネスか参照実装を直せば、期待出力も作り直されます。手元で作って中身を見るなら `uv run pj fetch --problem <id>` で、置き場が表示されます。

判定サイトがテストケースを公開していない問題 (AtCoder) も、`local` でテストデータを自作します。公式のケースは真似ず、1 問ごとに次の 4 種類を `gen.py` に入れます。小さいランダム、角のケース (N = 1、最小と最大の値、全部同じなど)、制約いっぱいのランダム、遅くなりやすい形 (木ならパスやスター、重複、ハッシュ潰しなど) です。seed の 0 から順に、例、角のケース、ランダムの順に並べます。

参照実装は、問題のディレクトリの `reference.cpp` に置きます。中身は、今ある提出 (`submissions/lib.cpp` など) を `pj bundle` で展開して固定したものです。Library を include しないので、Library を直しても期待出力は変わらず、直したあとの提出がこれと比べられます。参照実装が間違っていないかは、別の考え方で書いた遅い愚直解 (`brute.cpp`、提出ではない) と、小さい入力で突き合わせて確かめます。`gen.py` は 1000 以上の seed で、愚直解が解ける小さい入力を出す決まりにします。

```
uv run pj testdata crosscheck --problem <id> --brute brute.cpp                 # seed 1000 から 1299
uv run pj testdata crosscheck --problem <id> --brute brute.cpp --seeds 0:5     # 本番のケースのうち小さいもの
```

食い違ったケースは、入力と両方の出力の場所を出します。記録もテストデータも書きません。`compare.kind = "checker"` の問題では、seed ごとに参照実装の出力と愚直解の出力の両方をチェッカで判定し、どちらかが拒否されたら食い違いと数えます。チェッカに渡す期待出力は、判定する側の反対の出力です。参照実装の出力を正解として固定せず、どちらの出力も「もう一方を期待出力とした提出」として見るためです。

答えが 1 つに決まらない問題は、`compare.kind = "checker"` にして、問題のディレクトリに `checker.cpp` を置きます。引数は入力、提出の出力、期待出力の順で、終了コードが 0 なら AC です。stderr に書いた文言は、WA のときの説明に載ります。チェッカの中身も記録のキーに入るので、直せば測り直しになります。

`manual` は手元で `.in` と `.out` を同じ名前で 1 つのディレクトリに並べ、取り込んで保管庫へ上げます。保管庫に無い `manual` の問題は CI が測らないので、push の前に上げます。ケース名は記録のキーに入るので、あとから変えません。

```
uv run pj testdata import --problem <id> --dir <ディレクトリ>
uv run pj mirror push --problem <id>
```

`none` はテストデータを使いません。自己検証の提出 (assert で自分を検証して 0 で終わるもの) は `compare.kind = "exit_code"` にします。入力を読む提出でテストデータが無いもの (AtCoder で、まだ自作していないもの) は `compare.kind = "compile_only"` にします。

### 4. 提出を置く

問題のディレクトリの `submissions/` にファイルを置きます。`base` の提出はハーネスから include されるので `.hpp`、`raw` の提出はそれ自体が翻訳単位なので `.cpp` です。先頭が `_` のファイルは提出として扱いません。

自分のライブラリを使う提出は `#include "mylib/data_structure/UnionFind.hpp"` のように `lib/` からの相対パスで書きます。全環境のフラグに `-Ilib` が入っています。`libraries.toml` に `dir` を持つほかのライブラリも、その置き場からの相対パスで書きます (NeoLibrary なら `#include "neo/base/core/algebra/GF2p64.hpp"`)。その置き場は探索パスの最後に入り、キーの材料には入りません (DESIGN.md の「2 つ目のライブラリを足した記録」)。手元のヘッダは必ず引用符で読んでください。山括弧で書いても `-I` があるので組めますが、閉包に入らないので、そのヘッダを直しても測り直されず、`pj bundle` も展開しません。`pj problems check` は、山括弧で読んでいる手元のヘッダを警告します。慣習として、ライブラリを使う提出は `lib.hpp`、同じ問題に複数あれば `lib-<実装>.hpp`、手書きの素朴な実装は `naive.hpp` と名付けますが、`pj` はこの名前に意味を持たせません。ライブラリとの紐付けは include の一覧から作ります。

提出ではない共通のヘッダは 3 つの置き方があり、どれも名前ではなく置き場所で区別します。その問題の提出だけで共有するものは `problems/<グループ>/<名前>/common.hpp` のように `submissions/` の外に置きます。問題のディレクトリが `-I` に入っているので、提出からは `#include "common.hpp"` で引けます。`submissions/` の中に置くなら先頭を `_` にします (`submissions/_impl.hpp`)。問題をまたいで使うものは `problems/_shared/<名前>/` に置き、`-Iproblems` が入っているので `#include "_shared/gf2-64/_common.hpp"` の形でどの問題からも同じ書き方で引けます。`common.hpp` という名前自体に意味はなく、慣習です。

提出のパスはそのまま識別子です。順位表と提出ページとライブラリ側のサイトからのリンクがこのパスを指すので、リネームすると別の提出として測り直しになります。

x64 の環境は、土台の命令をコンパイラのオプションで渡します。x86-64-v3 の命令 (AVX2、BMI2、FMA、popcnt など) に pclmul と vpclmulqdq を足したもので、フラグは `-march=x86-64-v3 -mpclmul -mvpclmulqdq` です。土台の命令は、提出で宣言しなくても使えます。判定サイトへ出すときは、`pj bundle` (「判定サイトへ出す」の節) が、同じ一覧の `#pragma GCC target` を提出の先頭に入れます。宣言は Library の `include/isa-pragma.hpp` にあり、algo-workspace のバンドラも同じものを読みます。GCC 13 と 14 のバグを避けるため、その前に `<bits/allocator.h>` だけを読みます。一覧と理由は DESIGN.md の「土台の命令をオプションに戻しました」にあります。vpclmulqdq は土台に入っていますが、Codeforces の判定機は持ちません。Library で使うときは `__builtin_cpu_supports` で実行時に経路を分けます。分け方は CI の fallback のジョブが確かめます (「6. push すると起きること」)。

vpclmulqdq を使うコードは、`__builtin_cpu_supports("vpclmulqdq")` で実行時に分け、持たない CPU 向けの経路も書いてください。Codeforces の判定機が vpclmulqdq を持たないためです。vpclmulqdq の intrinsics はすべて分岐の内側に置き、分岐はループの外に置いて判定を 1 回で済ませます。GitHub の x64 ランナーはどれも vpclmulqdq を持つので、持たない側の経路は procon-judge では測られません。

土台に無い命令 (AVX-512 や GFNI) を使う提出は、使う命令をソースで宣言してください。宣言しないと CE になるか、遅い経路で測られます。宣言した命令は土台に足されます。これらの提出は、その命令を持つ CPU でだけ走ります。x64 のランナーの EPYC 7763 はどちらも持たないので、そこに当たると RE になります。

関数ごとに宣言するなら、`[[gnu::target("avx512f")]]` を関数に付けます。GCC でも clang でも効きます。小さい関数に付けるときは、呼び出す側のループにも同じものを付けてください。付けないとインライン展開されず、1 回ずつの呼び出しになります。

ファイルごとに宣言するなら、`#pragma GCC target("avx512f")` を書きます。ただしこれは GCC にしか効きません。clang 向けには `#pragma clang attribute push(__attribute__((target("avx512f"))), apply_to = function)` を並べます。push は同じ翻訳単位の中で pop します。Library Checker の写しの先頭と末尾に例があります。clang の push は `__AVX512F__` などのマクロを立てないので、マクロで経路を分けるコードは、x86 かどうかを `__x86_64__` で見る形にします。

ハーネスは提出より先に標準ライブラリを読むので、提出で宣言した命令は標準ライブラリの関数には付きません。std::sort に渡したラムダがソートの中へ展開されないなど、判定サイトで先頭に宣言した場合より遅く測られることがあります。

gf2-64 の家族の提出は、土台の命令を宣言しません。土台に無い命令 (gfni など) を使う提出だけが、`#define GF2_64_EXTRA_TARGETS "gfni"` のように書きます。書く場所は、共通ヘッダ `_shared/gf2-64/_common.hpp` を初めて include するより前です。共通ヘッダがその命令の領域を開き、各問題の base.cpp の最後で閉じます。include したあとで `#pragma clang attribute push` を重ねても、clang は一番外側の target だけを使うので効きません。

CI の 4 環境は、constexpr の評価の上限を判定サイトの最小に揃えて組みます。GCC は `-fconstexpr-ops-limit=2097152`、Clang は `-fconstexpr-steps=524288` で、AtCoder の C++23 と同じ値です。ほかの判定サイトは、調べた範囲では既定のままです。CI で組めれば、GCC と Clang で組む判定サイトでは、この上限で CE になることはありません。上限は 1 回の定数式の評価ごとに数えるので、大きい表は constexpr の変数をいくつかに分けると収まることがあります。`local` には付けません。`c++` が macOS では Apple clang、CI の test のジョブでは GCC になり、片方にしか通らないフラグを書けないためです (`pj bundle --check` は付けます)。調べた判定サイトの一覧は DESIGN.md の「constexpr の上限を判定サイトの最小に揃える記録」にあります。

### 5. 手元で確かめる

```
uv run pj problems check --problem <id>
uv run pj run --env local --problem <id> --dry-run
uv run pj run --env local --problem <id>
uv run pj repro --problem <id> --submission submissions/<name>.hpp --case <ケース名>
uv run pj repro --problem <id> --submission submissions/<name>.hpp --cases 3
```

`--dry-run` は走らせる対象を出すだけです。`pj run` は記録を `.results/` に書くので、別の場所に書きたければ `--out` を渡します。`pj repro` はテストデータを取って手元のコンパイラで組み、そのケースだけ走らせて、完全な差分と入力、期待出力、実際の出力のファイルの場所を出します。記録は書きません。`--case` の代わりに `--cases N` を付けると、ケースを名前順に並べた先頭から N ケースだけを走らせます。CI を待つ前に、組めていくつかのケースが通るかを手早く見るときに使います。テストデータは問題ごとにまとめて取るので、取る量は変わりません。

判定をせずに、自分で用意した入力や問題のテストケースで走らせたいときは、下の「手元で試し書きを走らせる」の `pj try` を使います。

macOS の `local` は Apple clang と libc++ なので、CI の 4 環境 (どれも libstdc++) と結果が同じとは限りません。`std::__lg` を使う提出 (Library Checker の写しなど) は、手元では CE になります。

サイトを手元で見るなら `uv run pj site build --out /tmp/pj-site` で作り、そのディレクトリを `python3 -m http.server` などで開きます。

### 6. push すると起きること

main に push すると `judge.yml` が動きます。`test` が `pj` 自身の pytest を回し、`plan` が組 (x64 と arm) ごとにジョブの本数を決めます。`run` のジョブはそれぞれ CPU モデルを検出して、問題を 1 つずつ宣言しては測ります。`collect` が記録を `results` ブランチに追記してサイトを Pages に出します。同じ問題を同じ CPU モデルで二重に測ることはありません。

run にはモードが 2 つあります。push と Library の dispatch は網羅モードで、(問題, 環境) ごとに今の全提出が現行になっている CPU モデルが 1 つでもあれば飛ばし、無ければ宣言を取ったジョブが乗ったモデルで測ります。環境ごとに 1 モデルだけが新しくなるので、1 問の push なら組ごとに 1 本のジョブで、5 分から 10 分で順位表に出ます。他のモデルは 1 日 2 回の schedule (全モデルモード) が埋めます。順位表の CPU モデルの既定は揃っているものになり、揃っていないモデルには選択肢に欠けの数が付きます。

測り直しになるのは、ソース (提出とその include 閉包、ハーネス、problem.toml) とテストデータと環境と CPU モデルから作るキーの記録が無いものだけです。整形やコメントの変更ではキーが変わりません。問題のディレクトリを `problems/` の下で動かしてもキーは変わりません。`base` の問題は (問題, 環境, CPU モデル) を束として扱い、1 本でも未計測なら全提出を同じジョブで測り直します。同じ CPU モデルでも VM ごとに速さが 2 割ほど違うので、順位表は同じジョブで測った記録どうしでだけ比べます。提出を 1 本足すと、その問題の他の提出も測り直されるのはこのためです。`raw` の問題はキーごとに測ります。

ライブラリ (hashiryo/Library の master と hashiryo/NeoLibrary の main) への push もこちらを起こし、変わったヘッダを閉包に持つ提出だけが測り直されます。取りこぼしは 1 日 2 回の schedule が拾います。

run と並べて、fallback のジョブが Library の実行時の分岐を確かめます。対象は、閉包にある Library のヘッダが `__builtin_cpu_supports` か、Codeforces の判定機に無い命令 (vpclmulqdq、GFNI、AVX-512) を使っている提出です。x64-gcc と同じフラグで組み、Codeforces と同じ命令の CPU を QEMU で真似て全ケース走らせます。分岐を書き忘れて CPU が持たない命令に当たれば SIGILL の RE、代わりの経路の答えが違えば WA で、どちらも run を失敗にします。結果は、順位表では提出の名前の横の「CF 相当 AC」などの印に、提出ページでは「Codeforces 相当の CPU」の節に出ます。手元で対象を見るなら `uv run pj fallback --list` です。走らせるには x86_64 の Linux と qemu-user が要ります。手元の Mac では、docker の amd64 のコンテナに g++ と qemu-user を入れて `python3 -m pj.cli fallback` と走らせます。コンテナの中の uv は QEMU の上で落ちるので使いません。中身は DESIGN.md の「代わりの経路をエミュレーションで確かめる記録」にあります。

結果はサイトの問題一覧と順位表、提出ページに出ます。順位表は環境と CPU モデルを選んで見ます。参考の印が付いた行は測ってからソースが変わったもので、次の計測で入れ替わります。

順位表と提出ページの algo 合計の列は、ケースごとの計測区間の時間を足したものです。順位表の並びの既定は algo 最大のままで、見出しを押すと合計で並べ替わります。

順位表と提出ページのコンパイルの列は、コンパイラを起動してから終わるまでの実時間です。LTO のリンクを含み、runner の混み具合で揺れるので、目安として見てください。コンパイル メモリの列は、コンパイラとその子 (cc1plus、lto1、リンカ) のうち、いちばん大きいもののピーク RSS です。どちらも 2026-09-29 より前の記録には無く、「-」になります。順位表の列は、表の上のチェックボックスで出し入れできます。選んだ列はブラウザが覚えます。

## 既存の問題に提出を足す

問題のディレクトリの `submissions/` にファイルを置いて push するだけです。`base` の問題なら、`base.cpp` が呼ぶ型と関数を実装します。手元で `uv run pj run --env local --problem <id> --submission submissions/<name>.hpp` と 1 本だけ走らせて確かめられます。1 本だけ指定したときは束を作らないので、手元の記録が順位表を乱すことはありません。

## 手元で試し書きを走らせる

`pj try` は、判定も記録もせずに、手元で組んで走らせるだけの口です。Library の実装を printf デバッグしながら書くときに使います。

```
uv run pj try scratch/a.cpp                                    # 標準入力は端末から
uv run pj try scratch/a.cpp --input in.txt                     # ファイルを標準入力に
uv run pj try scratch/a.cpp --problem <id> --case <ケース名>     # 問題のテストケースを標準入力に
uv run pj try --problem <id> --submission submissions/<name>.hpp --case <ケース名>
```

1 ファイルの形は、どこに置いた .cpp でも、`local` 環境と同じコンパイラとフラグ、提出と同じ探索パスで組みます。`lib/` を Library の作業ツリーへのリンクにしておけば、まだ commit していないヘッダもそのまま include できます。`scratch/` は git に入らないので、試し書きの置き場に使えます。最後の形は、提出をハーネスごと組みます。

どちらの形でも `-D__LOCAL` を立て、Library の `include/` を探索パスの最後に足します。そのため `#include "debug.hpp"` の 1 行で、次のマクロが使えます。Apple clang に無い `bits/stdc++.h` も、Library のシムで読めます。

| マクロ | 出すもの |
| --- | --- |
| `debug(a, b, ...)` | 変数名と値。vector や map、pair、tuple などは中身まで出します |
| `checkpoint()` | そこを通ったこと |
| `debugArray(x, n)` | 配列 x の先頭 n 個 |
| `debugMatrix(x, h, w)` | 2 次元配列 x の h 行 w 列 |

どれも、関数名と行番号とファイル名を添えて stderr に出します。

stdout と stderr は捕まえずに、そのまま画面に出します。最後に終了コードと実行時間を出します。`--case` を付けたときは、テストデータが手元に無ければ取ってきます。判定はしませんが、最後に期待出力のファイルの場所を出すので、見比べられます。`--case` に無いケース名を渡すと、ケース名の例を並べます。

```cpp
// scratch/a.cpp
#include "debug.hpp"
#include "mylib/algebra/ModInt.hpp"
int main() {
  using Mint = ModInt<998244353>;
  int k;
  std::cin >> k;
  Mint b = Mint(3).pow(k);
  std::vector<int> v = {1, 2, 3};
  debug(k, b, v);
  std::cout << b << '\n';
}
```

```
$ echo 10 | uv run pj try scratch/a.cpp
c++ でコンパイルします
コンパイル完了 (4.4s)
k, b, v = 10, 59049, [1, 2, 3] in main (L9) .../scratch/a.cpp
59049

終了コード 0 (560 ms)
```

## 判定サイトへ出す

`pj bundle` は、提出とハーネスとライブラリを 1 ファイルに展開します。判定サイトの提出欄にそのまま貼れます。

```
uv run pj bundle --problem <id> --submission submissions/<name>.hpp --copy
uv run pj bundle --problem <id> --submission submissions/<name>.hpp --check
uv run pj bundle --problem <id> --submission submissions/<name>.hpp > a.cpp
```

入口は、base の問題なら base.cpp の `#ifndef SUBMISSION_HPP` から `#include SUBMISSION_HPP` までを提出を読む 1 行に置き換えたもの、raw の問題なら提出そのものです。そこから引用符の include を辿って、その場に中身を入れます。探す順はコンパイルの `-I` と同じで、キーの材料にしている閉包とも同じです。読み込む側のディレクトリ、`lib/`、問題のディレクトリ、`harness/`、`problems/`、`third_party/simde/`、`lib/` のほかのライブラリの置き場の順に探します。同じファイルは 1 回だけ入れ、`#pragma once` の行は落とします。山括弧の include はそのまま残すので、ライブラリや共通のヘッダは引用符で読んでください。先頭には Library の `include/isa-pragma.hpp` を置きます。

展開したものは `.cache/bundle/<id>/<提出の名前>.cpp` に書き、標準出力にも出します。書き先は `--out FILE` で変えられます。`--copy` を付けると、標準出力へは出さず、クリップボード (pbcopy) に入れます。書いた場所と大きさは stderr に出るので、標準出力はそのまま貼れます。元の問題が Codeforces か AtCoder のときは、ソースの大きさの上限 (64 KB と 512 KiB) を超えると警告を出します。提出欄に貼ったソースはブラウザが改行を CRLF にして送るので、大きさは改行を 2 バイトで数えます。

`--check` を付けると、展開したファイルを 1 つで組み、手元のテストケースを名前順の先頭から 3 ケース走らせます。ケースの数は `--cases N` で変えられ、比べ方は `pj repro` と同じです。組むときは `-I` も `-march` も付けず、環境のコンパイラに `-std=gnu++23 -O2` と環境の `-D` だけを渡すので、include の取りこぼしがあれば CE になります。constexpr の上限は CI と同じ最小の値を付けます。`local` はコンパイラの版の文字列を見て、GCC なら `-fconstexpr-ops-limit=2097152`、Clang なら `-fconstexpr-steps=524288` を選びます。`local` と arm の環境は `-DUSE_SIMDE` で x86 の intrinsics を SIMDe に読み替えているので、そのときだけ SIMDe の `-I` を足します。

macOS の `local` で組めても、判定サイトで組めるとは限りません。手元は arm の Apple clang と libc++ です。x86 の GCC でだけ通る経路 (先頭の宣言や x86 の intrinsics) は試されず、`ext/pb_ds` のように libstdc++ にしか無いヘッダは組めません。判定サイトごとの命令とコンパイラの違いは DESIGN.md の「判定サイトへ出す bundle の実装の記録」にあります。送信は手で行います。

## 問題を消す

問題のディレクトリを消しても、`results` ブランチの記録は残ります。サイトは記録のある問題も一覧に出すので、ディレクトリを消しただけでは、その問題が判定の無いまま残ります。サイトから消すときは、`results` ブランチの `problems/<id>.jsonl` も手で消して push します。

```
git clone --depth 1 --branch results "$(git remote get-url origin)" /tmp/results
cd /tmp/results
git rm problems/<id>.jsonl
git commit -m "<id> の記録を消す"
git push origin results
```

サイトに反映されるのは、次に collect が走ったとき (main への push か schedule) です。collect の push と重なって弾かれたら、pull し直してから押します。問題の id を変えたときも、古い id の記録は同じように残ります。記録のキーに id は入りません。jsonl の名前を `problems/<新しい id>.jsonl` へ変え、各行の `"problem"` を新しい id へ書き換えれば、測り直しは起きず、記録がそのまま引き継がれます。results への push は main の push より前にします。main の push で立つ run の plan は results を読むので、逆の順だと新しい id の記録が見つからず、全部を測り直します。移す前に始まった run が残っていると、その run は終わったときに古い id のまま記録を書き戻します。全モデルモードの run は数時間かかるので、`gh run list --status in_progress` で走っている run が無いことを確かめてから移します。書き戻されたときは、その行の `"problem"` を新しい id に書き換えて新しい id のファイルの末尾へ足し、古いファイルを消せば、測った分は失われません。提出を消すだけなら、サイトは消えた提出の記録を隠すので、`results` に触る必要はありません。

## コマンド一覧

| コマンド | 何をするか |
| --- | --- |
| `pj problems list` | 問題の一覧。`--json` で機械向けの形 |
| `pj problems check [--problem ID]` | problem.toml の検証。手元のヘッダを山括弧で読んでいる提出にも警告を出す |
| `pj problems titles [--problem ID] [--fix]` | 題名を判定サイトの名前と突き合わせる |
| `pj submissions list [--problem ID]` | 提出の一覧 |
| `pj fetch --problem ID [--refresh] [--from-origin]` | テストデータを取る。`--refresh` はキャッシュを無視し、`--from-origin` は保管庫も飛ばして原本から取る |
| `pj testdata import --problem ID --dir PATH` | 手元で落としたテストデータを取り込む |
| `pj testdata crosscheck --problem ID --brute FILE [--seeds A:B]` | `local` の参照実装を、愚直解と小さい入力で突き合わせる |
| `pj mirror status [--problem ID]` | 保管庫の状態 |
| `pj mirror push --problem ID [--force]` | 保管庫へ上げる。`--force` は取り直したデータに入れ替えるとき用 |
| `pj run --env ENV [--problem ID] [--submission PATH] [--dry-run] [--out DIR]` | 実行して記録を出す |
| `pj repro --problem ID --submission PATH [--case NAME \| --cases N]` | 1 提出を手元で走らせて差分を見る。`--cases N` は名前順の先頭 N ケースだけ |
| `pj try FILE [--input F \| --problem ID --case NAME]` | 1 ファイルを提出と同じ探索パスで組み、判定せずに走らせる (printf デバッグ用) |
| `pj try --problem ID --submission PATH [--input F \| --case NAME]` | 提出をハーネスごと組み、判定せずに走らせる |
| `pj bundle --problem ID --submission PATH [--out FILE] [--copy] [--check [--cases N]]` | 判定サイトへ貼れる 1 ファイルに展開する。`--check` は `-I` も `-march` も付けずに組み、手元のケースを先頭から走らせる |
| `pj fallback [--problem ID] [--list] [--out FILE] [--summary FILE]` | Library の実行時の分岐を、Codeforces と同じ命令の CPU (QEMU) で代わりの経路まで確かめる。x86_64 の Linux と qemu-user が要る。`--list` は対象を出すだけ |
| `pj libs fetch [--shas JSON] [--github-output FILE] [--strict]` | `libraries.toml` のライブラリを置き場に取る。置き場が既にあれば触らない。CI は plan で取った commit を `--shas` で後ろのジョブに渡す |
| `pj records list` | 記録の一覧 |
| `pj records append DIR...` | ほかの jsonl を記録に取り込む |
| `pj site build [--out DIR] [--store DIR]` | 記録からサイトを作る |
| `pj plan` | CI の matrix を出す |
| `pj problems import PATH...` | competitive-verifier 形式の test を raw の問題として取り込む。移行の道具 |

`uv run pj <コマンド> --help` で引数が出ます。
