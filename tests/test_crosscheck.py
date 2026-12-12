"""pj testdata crosscheck。参照実装を愚直解と小さい入力で突き合わせる。"""

import dataclasses
import io
from pathlib import Path

import pytest

from pj import cli
from pj import crosscheck as crosscheck_mod
from pj import environment as env_mod
from tests.test_local import make

# 和の 2 倍を、参照実装とは別の書き方で出す。
BRUTE = """#include <iostream>
int main() {
  int n; std::cin >> n;
  long long s = 0;
  while (n--) { long long x; std::cin >> x; s += x + x; }
  std::cout << s << "\\n";
}
"""
# n = 3 のときだけ 1 ずれる。
WRONG = BRUTE.replace('std::cout << s', 'std::cout << s + (s == 6)')
CRASH = "int main() { return 3; }\n"

# --- checker の問題 ---------------------------------------------------------
# 出題は 2 つの数で、その和が入力の和の 2 倍なら受ける。期待出力は読まない。
# cses-3355 のように、答えが 1 つに決まらないので入力を手がかりに判定する形。
SUM_CHECKER = """#include <cstdio>

int main(int argc, char** argv) {
  if (argc < 4) return 2;
  FILE* in = fopen(argv[1], "r");
  FILE* out = fopen(argv[2], "r");
  if (!in || !out) return 2;
  int n;
  if (fscanf(in, "%d", &n) != 1) return 2;
  long long s = 0;
  for (int i = 0; i < n; ++i) {
    int x;
    if (fscanf(in, "%d", &x) != 1) return 2;
    s += x;
  }
  long long a, b;
  if (fscanf(out, "%lld %lld", &a, &b) != 2) {
    fprintf(stderr, "2 つの数を読めません\\n");
    return 1;
  }
  if (a + b != 2 * s) {
    fprintf(stderr, "和が %lld と違います\\n", 2 * s);
    return 1;
  }
  return 0;
}
"""
# 最初のトークン (正準の値) だけを期待出力と比べる。typical90-by の Yes / No や
# TREEBAL の最小費用のように、期待出力から答えの 1 つに決まる部分だけを読む形。
CANON_CHECKER = """#include <cstdio>
#include <string>

int main(int argc, char** argv) {
  if (argc < 4) return 2;
  FILE* out = fopen(argv[2], "r");
  FILE* ans = fopen(argv[3], "r");
  if (!out || !ans) return 2;
  char got[64], want[64];
  if (fscanf(out, "%63s", got) != 1) {
    fprintf(stderr, "出力を読めません\\n");
    return 1;
  }
  if (fscanf(ans, "%63s", want) != 1) return 2;
  if (std::string(got) != want) {
    fprintf(stderr, "期待出力の %s と違います\\n", want);
    return 1;
  }
  return 0;
}
"""
# 2 つの数の和が入力の和の 2 倍になる形で、和を先に書く。
CHECKER_REFERENCE = """#include <cstdio>
int main() {
  int n; if (scanf("%d", &n) != 1) return 1;
  long long s = 0;
  for (int i = 0; i < n; i++) { int x; if (scanf("%d", &x) != 1) return 1; s += x; }
  printf("%lld 0\\n", s * 2);
}
"""
# 同じ正解を、2 つの数の順番を入れ替えて出す。
CHECKER_BRUTE_SWAPPED = """#include <cstdio>
int main() {
  int n; if (scanf("%d", &n) != 1) return 1;
  long long s = 0;
  for (int i = 0; i < n; i++) { int x; if (scanf("%d", &x) != 1) return 1; s += x; }
  printf("0 %lld\\n", s * 2);
}
"""
# 和が 1 ずれる。
CHECKER_BRUTE_WRONG = """#include <cstdio>
int main() {
  int n; if (scanf("%d", &n) != 1) return 1;
  long long s = 0;
  for (int i = 0; i < n; i++) { int x; if (scanf("%d", &x) != 1) return 1; s += x; }
  printf("%lld 1\\n", s * 2);
}
"""


@pytest.fixture(autouse=True)
def cache_in_tmp(tmp_path, monkeypatch):
    monkeypatch.setattr(crosscheck_mod, "CROSSCHECK_CACHE_DIR", tmp_path / "crosscheck")


def run(problem, brute_text, seeds=range(5)):
    (problem.dir / "brute.cpp").write_text(brute_text)
    out = io.StringIO()
    code = crosscheck_mod.crosscheck(
        problem, Path("brute.cpp"), env_mod.load("local"), seeds=seeds, out=out
    )
    return code, out.getvalue()


def test_agreeing_outputs_pass(tmp_path):
    code, out = run(make(tmp_path), BRUTE)
    assert code == 0, out
    assert "5 ケース中 5 件一致 / 食い違い 0 件 / 落ちた 0 件" in out


def test_a_mismatch_names_the_seed(tmp_path):
    # seed 2 の入力は 0 1 2 で、和の 2 倍が 6 になる。
    code, out = run(make(tmp_path), WRONG)
    assert code == 1
    assert "seed_0002: 食い違い" in out
    assert "食い違い 1 件" in out


def test_a_crash_is_counted(tmp_path):
    code, out = run(make(tmp_path), CRASH, seeds=range(2))
    assert code == 1
    assert "brute が落ちました" in out
    assert "落ちた 2 件" in out


def test_checker_accepts_different_valid_outputs(tmp_path):
    # 2 つの数の順番が違っても、チェッカが受ける答えなら食い違いにしない。
    problem = make(tmp_path, reference=CHECKER_REFERENCE, checker=SUM_CHECKER)
    code, out = run(problem, CHECKER_BRUTE_SWAPPED)
    assert code == 0, out
    assert "checker.cpp を" in out
    assert "5 ケース中 5 件一致 / 食い違い 0 件 / 落ちた 0 件" in out


def test_checker_counts_a_rejected_output_as_a_mismatch(tmp_path):
    problem = make(tmp_path, reference=CHECKER_REFERENCE, checker=SUM_CHECKER)
    code, out = run(problem, CHECKER_BRUTE_WRONG)
    assert code == 1
    # seed 2 の入力は 0 1 2 で、和の 2 倍は 6。愚直解は 6 1 を出すので和が 7 になる。
    assert "seed_0002: 食い違い (愚直解が拒否されました" in out
    assert "和が 6 と違います" in out
    assert "参照実装が拒否されました" not in out
    assert "食い違い 5 件" in out


def test_checker_compares_with_the_other_output(tmp_path):
    # 期待出力には、判定する側の反対の出力を渡す。正準の値が違えば、両方の側で食い違う。
    # seed 0 はどちらの出力も 0 0 なので一致する。
    problem = make(tmp_path, reference=CHECKER_REFERENCE, checker=CANON_CHECKER)
    code, out = run(problem, CHECKER_BRUTE_SWAPPED)
    assert code == 1
    assert "seed_0000" not in out
    assert "参照実装が拒否されました" in out
    assert "愚直解が拒否されました" in out
    assert "食い違い 4 件" in out


def test_a_checker_problem_without_checker_cpp_is_an_error(tmp_path):
    problem = make(tmp_path, checker=SUM_CHECKER)
    (problem.dir / "checker.cpp").unlink()
    with pytest.raises(crosscheck_mod.CrosscheckError, match="checker.cpp"):
        run(problem, BRUTE)


def test_only_local_problems_can_be_checked(tmp_path):
    problem = make(tmp_path)
    manual = dataclasses.replace(problem, testdata=dataclasses.replace(problem.testdata, source="manual"))
    with pytest.raises(crosscheck_mod.CrosscheckError, match="local"):
        run(manual, BRUTE)


def test_seeds_are_a_half_open_range():
    assert crosscheck_mod.parse_seeds("1000:1003") == range(1000, 1003)
    assert crosscheck_mod.parse_seeds("7") == range(7, 8)
    with pytest.raises(crosscheck_mod.CrosscheckError):
        crosscheck_mod.parse_seeds("5:5")
    with pytest.raises(crosscheck_mod.CrosscheckError):
        crosscheck_mod.parse_seeds("a:b")


def test_cli_runs_the_crosscheck(tmp_path, monkeypatch, capsys):
    problem = make(tmp_path)
    (problem.dir / "brute.cpp").write_text(BRUTE)
    monkeypatch.setattr(cli.problem_mod, "load_by_id", lambda pid: problem)
    assert cli.main([
        "testdata", "crosscheck", "--problem", problem.id, "--brute", "brute.cpp", "--seeds", "0:3",
    ]) == 0
    assert "3 ケース中 3 件一致" in capsys.readouterr().out
