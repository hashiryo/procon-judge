"""サイト生成。記録の畳み方と、書き出したファイルの形。"""

from __future__ import annotations

import json

import pytest

from pj import build as build_mod
from pj import environment as env_mod
from pj import key as key_mod
from pj import problem as problem_mod
from pj.freshness import Freshness
from pj.site import build as site_build
from pj.store import Store


def rec(**over):
    base = {
        "key": "k1",
        "problem": "p",
        "submission": "submissions/a.hpp",
        "status": "AC",
        "env": "x64-gcc",
        "cpu_arch": "x86_64",
        "cpu_model": "EPYC",
        "compiler_version": "g++-15",
        "cxxflags": "-O2 -Ilib",
        "cases_hash": "h",
        "case_count": 3,
        "submission_hash": "s",
        "includes": [],
        "library_sha": None,
        "judge_sha": None,
        "time_max_ms": 100,
        "time_total_ms": 200,
        "algo_time_max_ns": 1000,
        "algo_time_total_ns": 2000,
        "memory_max_kb": 1024,
        "source_bytes": 10,
        "binary_bytes": 20,
        "failed_case": None,
        "timestamp": "2026-01-01T00:00:00Z",
    }
    base.update(over)
    return base


def store_with(tmp_path, records, problem_id="p"):
    store = Store(tmp_path / "results")
    for record in records:
        store.append_raw(problem_id, json.dumps(record))
    return store


# --- collapse --------------------------------------------------------------


def test_one_cell_per_submission_env_and_cpu():
    cells = site_build.collapse(
        [
            rec(),
            rec(env="arm-gcc", cpu_model="Neoverse-N2"),
            rec(submission="submissions/b.hpp"),
        ]
    )
    assert len(cells) == 3


def test_only_the_newest_key_counts():
    """ソースを書き換えるとキーが変わる。古い測定を順位に混ぜない。"""
    cells = site_build.collapse(
        [
            rec(key="old", time_max_ms=10, algo_time_max_ns=10, timestamp="2026-01-01T00:00:00Z"),
            rec(key="new", time_max_ms=90, algo_time_max_ns=900, timestamp="2026-02-01T00:00:00Z"),
        ]
    )
    assert len(cells) == 1
    assert cells[0].wall_ms == 90
    assert cells[0].algo_ns == 900
    assert cells[0].samples == 1


def test_the_same_key_takes_the_minimum():
    """同じ条件を何度か測ったら最小値を採る。標本の数も出す。"""
    cells = site_build.collapse(
        [
            rec(time_max_ms=120, algo_time_max_ns=1200, memory_max_kb=2048),
            rec(time_max_ms=100, algo_time_max_ns=900, memory_max_kb=1024,
                timestamp="2026-01-02T00:00:00Z"),
        ]
    )
    assert (cells[0].wall_ms, cells[0].algo_ns, cells[0].rss_kb) == (100, 900, 1024)
    assert cells[0].samples == 2


def test_algo_may_be_missing():
    cells = site_build.collapse([rec(algo_time_max_ns=None, algo_time_total_ns=None)])
    assert cells[0].algo_ns is None
    assert cells[0].algo_total_ns is None


def test_algo_total_takes_the_minimum_apart_from_the_maximum():
    """合計も同じキーの最小。最大とは別に採るので、最大を出した記録の値とは限らない。"""
    cells = site_build.collapse(
        [
            rec(algo_time_max_ns=900, algo_time_total_ns=5000),
            rec(algo_time_max_ns=1200, algo_time_total_ns=4000,
                timestamp="2026-01-02T00:00:00Z"),
        ]
    )
    assert (cells[0].algo_ns, cells[0].algo_total_ns) == (900, 4000)
    payload = site_build.problem_payload("p", None, cells, "now")
    assert payload["rows"][0]["algo_total_ns"] == 4000


def test_submission_page_shows_the_algo_total_next_to_the_maximum():
    ac = site_build.collapse(
        [rec(algo_time_max_ns=12_340_000, algo_time_total_ns=110_401_030_000)]
    )[0]
    page = site_build.submission_html(page_for([ac]), "")
    assert "<th class=\"n\">algo 合計</th>" in page
    assert '<td class="n">12.34 ms</td><td class="n">110401.03 ms</td>' in page
    # 打ち切られた実行の合計は通ったケースまでの和なので、最大と同じく落として出す。
    tle = site_build.collapse(
        [rec(status="TLE", algo_time_max_ns=1_000_000, algo_time_total_ns=3_000_000)]
    )[0]
    page = site_build.submission_html(page_for([tle]), "")
    assert '<td class="n dim">1.00 ms</td><td class="n dim">3.00 ms</td>' in page


def test_compile_time_takes_the_minimum_of_the_records_that_have_it():
    """コンパイル時間も同じキーの最小。欄の無い古い記録は数えない。"""
    cells = site_build.collapse(
        [
            rec(compile_ms=9000),
            rec(timestamp="2026-01-02T00:00:00Z"),
            rec(compile_ms=8700, timestamp="2026-01-03T00:00:00Z"),
        ]
    )
    assert cells[0].compile_ms == 8700
    payload = site_build.problem_payload("p", None, cells, "now")
    assert payload["rows"][0]["compile_ms"] == 8700


def test_compile_time_is_none_for_old_records():
    cell = site_build.collapse([rec()])[0]
    assert cell.compile_ms is None
    page = site_build.submission_html(page_for([cell]), "")
    assert "<th class=\"n\">コンパイル</th>" in page


def test_submission_page_shows_the_compile_time_in_seconds():
    cell = site_build.collapse([rec(status="CE", compile_ms=64900)])[0]
    page = site_build.submission_html(page_for([cell]), "")
    assert '<td class="n">64.9 s</td>' in page


def test_compile_memory_takes_the_minimum_and_shows_in_megabytes():
    cells = site_build.collapse(
        [
            rec(compile_rss_kb=500 * 1024),
            rec(timestamp="2026-01-02T00:00:00Z"),
            rec(compile_rss_kb=485 * 1024, timestamp="2026-01-03T00:00:00Z"),
        ]
    )
    assert cells[0].compile_rss_kb == 485 * 1024
    payload = site_build.problem_payload("p", None, cells, "now")
    assert payload["rows"][0]["compile_rss_kb"] == 485 * 1024
    page = site_build.submission_html(page_for(cells), "")
    assert '<td class="n">485.0 MB</td>' in page
    assert "<th class=\"n\">コンパイル メモリ</th>" in page


def test_submission_page_rows_have_as_many_cells_as_the_header():
    import re

    cell = site_build.collapse([rec(compile_ms=100, compile_rss_kb=2048)])[0]
    page = site_build.submission_html(page_for([cell]), "")
    table = page[page.index('<table class="fixed submission">'):page.index("</table>")]
    head = len(re.findall(r"<th\b", table))
    assert len(re.findall(r"<col\b", table)) == head
    body = table[table.index("<tbody>"):]
    # 記録のある x64-gcc の行と、記録の無い arm-gcc の行。
    rows = re.findall(r"<tr[^>]*>(.*?)</tr>", body, re.S)
    assert len(rows) == 2
    assert all(len(re.findall(r"<td\b", row)) == head for row in rows)


def test_the_failed_case_is_trimmed():
    cells = site_build.collapse(
        [
            rec(
                status="WA",
                failed_case={"name": "random_00", "status": "WA", "time_ms": 1,
                             "memory_kb": 1, "detail": "x" * 3000},
            )
        ]
    )
    assert cells[0].failed["name"] == "random_00"
    assert len(cells[0].failed["detail"]) == site_build.DETAIL_CHARS


# --- build -----------------------------------------------------------------


@pytest.fixture
def no_problem_dirs(monkeypatch):
    """記録だけがあって問題の定義が無い状態にする。"""
    monkeypatch.setattr(problem_mod, "all_problem_dirs", list)


def test_build_writes_a_page_and_a_json_per_problem(tmp_path, no_problem_dirs):
    store = store_with(tmp_path, [rec(), rec(submission="submissions/b.hpp")])
    out = tmp_path / "site"
    summary = site_build.build(store, out)

    assert summary.problems == 1
    assert summary.records == 2
    for name in ("index.html", "index.js", "problem.js", "style.css",
                 "data/index.json", "data/problems/p.json", "problems/p.html"):
        assert (out / name).is_file(), name


def test_the_html_points_at_the_hash_of_the_json(tmp_path, no_problem_dirs):
    """Pages のキャッシュを避けるため、参照側の URL に中身のハッシュを混ぜる。"""
    out = tmp_path / "site"
    site_build.build(store_with(tmp_path, [rec()]), out)
    page = (out / "problems" / "p.html").read_text()
    data = (out / "data" / "problems" / "p.json").read_text()

    import hashlib

    digest = hashlib.sha256(data.encode()).hexdigest()[:12]
    assert f"p.json?v={digest}" in page


def test_no_placeholder_is_left_in_the_pages(tmp_path, no_problem_dirs):
    out = tmp_path / "site"
    site_build.build(store_with(tmp_path, [rec()]), out)
    for page in ("index.html", "problems/p.html"):
        assert "{{" not in (out / page).read_text(), page


def test_index_counts_the_holes(tmp_path, no_problem_dirs):
    """提出 2 本 × 組み合わせ 2 つで 4 枠、記録は 3 つなので 1 つ空く。"""
    store = store_with(
        tmp_path,
        [
            rec(),
            rec(submission="submissions/b.hpp"),
            rec(env="arm-gcc", cpu_model="Neoverse-N2"),
        ],
    )
    out = tmp_path / "site"
    site_build.build(store, out)
    index = json.loads((out / "data" / "index.json").read_text())
    row = index["problems"][0]
    assert (row["submissions"], row["measured"], row["pending"]) == (2, 3, 1)


def test_build_does_not_wipe_a_directory_it_did_not_make(tmp_path, no_problem_dirs):
    out = tmp_path / "somewhere"
    out.mkdir()
    (out / "大事なもの.txt").write_text("消さないで")
    with pytest.raises(site_build.SiteError):
        site_build.build(store_with(tmp_path, [rec()]), out)
    assert (out / "大事なもの.txt").is_file()


def test_build_replaces_its_own_previous_output(tmp_path, no_problem_dirs):
    out = tmp_path / "site"
    site_build.build(store_with(tmp_path, [rec()]), out)
    stale = out / "problems" / "gone.html"
    stale.write_text("古いページ")
    site_build.build(store_with(tmp_path, [rec()]), out)
    assert not stale.exists()


def test_ids_that_would_escape_the_directory_are_skipped(tmp_path, no_problem_dirs):
    store = store_with(tmp_path, [rec(problem="../evil")], problem_id="../evil")
    out = tmp_path / "site"
    summary = site_build.build(store, out)
    assert summary.problems == 0


# --- ソースへのリンク ------------------------------------------------------


def test_rows_carry_the_commit_that_was_measured(tmp_path, no_problem_dirs):
    """リンク先はいまの main ではなく、その数字を出したコミット。"""
    out = tmp_path / "site"
    site_build.build(store_with(tmp_path, [rec(judge_sha="abc123")]), out)
    data = json.loads((out / "data" / "problems" / "p.json").read_text())
    assert data["rows"][0]["judge_sha"] == "abc123"


MOVED_FLAGS = "-O2 -Ilib -Iproblems/old/p -Iharness -Iproblems -Ithird_party/simde"


def test_the_measured_directory_comes_from_the_problem_include():
    assert site_build.measured_dir(MOVED_FLAGS) == "problems/old/p"
    assert site_build.measured_dir("-O2 -Ilib -Iproblems") == ""
    assert site_build.measured_dir("") == ""


def test_links_of_a_moved_problem_use_the_directory_at_that_commit(
    tmp_path, no_problem_dirs, monkeypatch
):
    """問題を動かしても測り直しは起きない。前に測った記録のリンクは前の場所を指す。"""
    monkeypatch.setenv("GITHUB_REPOSITORY", "owner/repo")
    monkeypatch.delenv("GITHUB_SERVER_URL", raising=False)
    out = tmp_path / "site"
    records = [
        rec(judge_sha="abc123", cxxflags=MOVED_FLAGS),
        rec(key="k2", env="arm-gcc", judge_sha="def456",
            cxxflags="-O2 -Ilib -Iproblems/p -Iharness -Iproblems"),
    ]
    site_build.build(store_with(tmp_path, records), out)
    data = json.loads((out / "data" / "problems" / "p.json").read_text())
    dirs = {row["env"]: row["dir"] for row in data["rows"]}
    # 今の場所 (problems/p) と同じなら入れない。
    assert dirs == {"x64-gcc": "problems/old/p", "arm-gcc": None}
    page = (out / "submissions" / "p" / "a.html").read_text()
    assert "/blob/abc123/problems/old/p/submissions/a.hpp" in page
    assert "/blob/def456/problems/p/submissions/a.hpp" in page


def test_repo_url_comes_from_the_ci_environment(monkeypatch):
    monkeypatch.setenv("GITHUB_REPOSITORY", "owner/repo")
    monkeypatch.delenv("GITHUB_SERVER_URL", raising=False)
    assert site_build.repo_url() == "https://github.com/owner/repo"


def make_repo(tmp_path, remote):
    import subprocess

    subprocess.run(["git", "init", "-q"], cwd=tmp_path, check=True)
    subprocess.run(["git", "remote", "add", "origin", remote], cwd=tmp_path, check=True)
    return tmp_path


def test_repo_url_survives_an_ssh_alias(tmp_path, monkeypatch):
    """remote の host は別名が挟まるので当てにしない。owner/repo だけ拾う。"""
    monkeypatch.delenv("GITHUB_REPOSITORY", raising=False)
    root = make_repo(tmp_path, "git@github.com.hashiryo:hashiryo/procon-judge.git")
    assert site_build.repo_url(root) == "https://github.com/hashiryo/procon-judge"


def test_repo_url_is_none_when_the_remote_is_not_github(tmp_path, monkeypatch):
    monkeypatch.delenv("GITHUB_REPOSITORY", raising=False)
    root = make_repo(tmp_path, "git@ghe.example.invalid:team/thing.git")
    assert site_build.repo_url(root) is None


# --- 現行 / 参考 の判定 ----------------------------------------------------

FRESH_TOML = """
id = "tmp-fresh"
title = "t"

[harness]
kind = "raw"

[testdata]
source = "none"

[compare]
kind = "compile_only"
"""

SOURCE = "int main() { return 0; }\n"


@pytest.fixture
def envs():
    return env_mod.load_all()


def fresh_problem(tmp_path):
    directory = tmp_path / "tmp-fresh"
    directory.mkdir()
    (directory / "problem.toml").write_text(FRESH_TOML)
    (directory / "submissions").mkdir()
    (directory / "submissions" / "a.cpp").write_text(SOURCE)
    return problem_mod.load(directory)


def rewrite(problem, text):
    (problem.dir / "submissions" / "a.cpp").write_text(text)


def record_for(problem, env, submission="submissions/a.cpp"):
    """今のソースをその環境で測ったことにした記録。"""
    search = build_mod.include_dirs(problem)
    cxxflags = build_mod.effective_cxxflags(env, problem)
    # キーの材料は問題のディレクトリの -I を印に置き換えたもの。記録の欄は実際のフラグ。
    key_flags = build_mod.key_cxxflags(env, problem)
    sub = key_mod.submission_hash(problem.dir / submission, search)
    key = key_mod.compute(
        submission=submission,
        submission_hash=sub.submission_hash,
        harness_hash=key_mod.harness_hash(problem, search),
        problem_hash=key_mod.problem_hash(problem),
        cases_hash="h",
        env=env.name,
        compiler_version="g++-15",
        cxxflags=key_flags,
        cpu_model="EPYC",
    )
    return rec(key=key, submission=submission, env=env.name, cxxflags=cxxflags)


def test_a_record_of_the_current_source_is_current(tmp_path, envs):
    problem = fresh_problem(tmp_path)
    record = record_for(problem, envs[0])
    assert Freshness(problem, envs).current(record) is True


def test_editing_the_submission_makes_the_record_stale(tmp_path, envs):
    problem = fresh_problem(tmp_path)
    record = record_for(problem, envs[0])
    rewrite(problem, "int main() { return 1; }\n")
    assert Freshness(problem, envs).current(record) is False


def test_reformatting_keeps_the_record_current(tmp_path, envs):
    problem = fresh_problem(tmp_path)
    record = record_for(problem, envs[0])
    rewrite(problem, "\nint main() { return 0; }   \n\n")
    assert Freshness(problem, envs).current(record) is True


def test_an_unresolvable_include_cannot_be_judged(tmp_path, envs):
    """lib/ を取っていない回に、表が丸ごと参考になっては困る。"""
    problem = fresh_problem(tmp_path)
    record = record_for(problem, envs[0])
    rewrite(problem, '#include "nowhere/missing.hpp"\n' + SOURCE)
    assert Freshness(problem, envs).current(record) is None


def test_a_deleted_submission_cannot_be_judged(tmp_path, envs):
    problem = fresh_problem(tmp_path)
    record = record_for(problem, envs[0])
    (problem.dir / "submissions" / "a.cpp").unlink()
    assert Freshness(problem, envs).current(record) is None


def test_a_record_from_an_unknown_env_cannot_be_judged(tmp_path, envs):
    problem = fresh_problem(tmp_path)
    record = record_for(problem, envs[0])
    assert Freshness(problem, envs).current({**record, "env": "gone"}) is None


def test_collapse_marks_the_cell(tmp_path, envs):
    problem = fresh_problem(tmp_path)
    record = record_for(problem, envs[0])
    assert site_build.collapse([record], Freshness(problem, envs))[0].current is True
    rewrite(problem, "int main() { return 1; }\n")
    assert site_build.collapse([record], Freshness(problem, envs))[0].current is False


def test_collapse_without_a_judge_leaves_the_cell_unknown():
    assert site_build.collapse([rec()])[0].current is None


def test_collapse_prefers_the_current_key_over_the_newest(tmp_path, envs):
    """書き換えたものを元に戻すと、現行のキーの記録が最新ではなくなる。"""
    problem = fresh_problem(tmp_path)
    before = record_for(problem, envs[0])
    rewrite(problem, "int main() { return 1; }\n")
    after = record_for(problem, envs[0])
    after["timestamp"] = "2026-02-01T00:00:00Z"
    after["algo_time_max_ns"] = 9999
    rewrite(problem, SOURCE)

    cells = site_build.collapse([before, after], Freshness(problem, envs))
    assert len(cells) == 1
    assert cells[0].current is True
    assert cells[0].algo_ns == 1000


# --- 提出ページ ------------------------------------------------------------


def test_submission_page_is_the_leaderboard_transposed(tmp_path, no_problem_dirs):
    """1 提出を固定して (環境, CPU モデル) を並べる。記録の無い CI の環境も行に出す。"""
    out = tmp_path / "site"
    site_build.build(
        store_with(
            tmp_path,
            [rec(), rec(env="arm-gcc", cpu_model="Neoverse-N2", status="TLE")],
        ),
        out,
    )
    page = (out / "submissions" / "p" / "a.html").read_text()
    assert "EPYC" in page and "Neoverse-N2" in page
    assert "st-AC" in page and "st-TLE" in page
    assert "未計測" in page  # x64-clang と arm-clang には記録が無い
    assert "{{" not in page


def test_submission_page_name_drops_the_prefix_and_the_suffix():
    assert site_build.submission_page("p", "submissions/lib-a.hpp") == "submissions/p/lib-a.html"
    assert site_build.submission_page("p", "submissions/x/y.cpp") == "submissions/p/x/y.html"
    assert site_build.submission_page("p", "submissions/../evil.hpp") is None
    assert site_build.submission_page("../p", "submissions/a.hpp") is None


def test_problem_payload_maps_submissions_to_their_pages(tmp_path, no_problem_dirs):
    out = tmp_path / "site"
    site_build.build(store_with(tmp_path, [rec()]), out)
    data = json.loads((out / "data" / "problems" / "p.json").read_text())
    assert data["pages"] == {"submissions/a.hpp": "submissions/p/a.html"}


def test_render_tolerates_braces_in_the_values():
    """提出のソースには {{1}} のような並びが普通に出る。埋めた値は見ない。"""
    page = site_build._render(
        "submission.html",
        {
            "TITLE": "t", "STYLE_V": "", "PROBLEM_HTML": "p.html", "PROBLEM_TITLE": "P",
            "NAME": "a", "SUBTITLE": "", "META": "", "ROWS": "", "REASONS": "",
            "FALLBACK": "", "FAILURES": "", "INCLUDES": "", "SOURCE": "<pre>int x{{1}};</pre>",
            "GENERATED": "",
        },
    )
    assert "int x{{1}};" in page


def test_render_rejects_an_unknown_value():
    with pytest.raises(site_build.SiteError):
        site_build._render("index.html", {"DATA_V": "", "STYLE_V": "", "SCRIPT_V": "", "X": ""})


def test_describe_diff_names_files_and_settings():
    from pj.freshness import Diff

    assert site_build.describe_diff(None) is None
    assert site_build.describe_diff(Diff()) == "理由は記録に無い"
    text = site_build.describe_diff(
        Diff(changed=("a.hpp",), added=("b.hpp",), removed=("c.hpp",), settings=("problem",))
    )
    assert text == "変更 a.hpp / 追加 b.hpp / 削除 c.hpp / problem.toml が変わった"


def test_problem_url_knows_the_judges(tmp_path):
    def with_source(source, name):
        directory = tmp_path / f"q-{name.replace('/', '-')}"
        directory.mkdir()
        (directory / "problem.toml").write_text(
            FRESH_TOML.replace('source = "none"', f'source = "{source}"\nname = "{name}"')
            .replace('id = "tmp-fresh"', f'id = "{directory.name}"')
        )
        (directory / "submissions").mkdir()
        return problem_mod.load(directory)

    assert (
        site_build.problem_url(with_source("library_checker", "tree/lca"))
        == "https://judge.yosupo.jp/problem/lca"
    )
    assert (
        site_build.problem_url(with_source("aoj", "DSL_2_B"))
        == "https://onlinejudge.u-aizu.ac.jp/problems/DSL_2_B"
    )
    assert (
        site_build.problem_url(with_source("yukicoder", "274"))
        == "https://yukicoder.me/problems/no/274"
    )
    assert site_build.problem_url(with_source("loj", "2419")) == "https://loj.ac/p/2419"
    assert site_build.problem_url(None) is None


# --- include の欄と、ヘッダごとの逆引き ---------------------------------------


@pytest.fixture
def fake_library(tmp_path, monkeypatch):
    """tmp の lib/ を探索パスの先頭に置き、その接頭辞をライブラリとして登録する。"""
    lib = tmp_path / "lib"
    (lib / "mylib" / "internal").mkdir(parents=True)
    (lib / "mylib" / "internal" / "helper.hpp").write_text("int helper();\n")
    (lib / "mylib" / "Tree.hpp").write_text(
        '#include "mylib/internal/helper.hpp"\nstruct Tree { int n = helper(); };\n'
    )
    from pj import libraries as lib_mod
    from pj.paths import HARNESS_DIR, SIMDE_DIR

    monkeypatch.setattr(
        build_mod, "include_dirs", lambda problem: [lib, problem.dir, HARNESS_DIR, SIMDE_DIR]
    )
    monkeypatch.setattr(
        lib_mod,
        "load_all",
        lambda path=None: [
            lib_mod.Library(
                name="Library",
                prefix="mylib/",
                page="https://lib.invalid/{stem}.html",
                source="https://github.com/x/Library/blob/{sha}/mylib/{path}",
            )
        ],
    )
    return lib


def lib_problem(tmp_path):
    directory = tmp_path / "tmp-lib"
    directory.mkdir()
    (directory / "problem.toml").write_text(FRESH_TOML.replace("tmp-fresh", "tmp-lib"))
    (directory / "common.hpp").write_text("int shared();\n")
    (directory / "submissions").mkdir()
    (directory / "submissions" / "lib-tree.cpp").write_text(
        '#include "common.hpp"\n#include "mylib/Tree.hpp"\nint main() { Tree t; return t.n; }\n'
    )
    (directory / "submissions" / "plain.cpp").write_text("int main() { return 0; }\n")
    return problem_mod.load(directory)


def test_include_links_split_direct_from_via(tmp_path, fake_library):
    problem = lib_problem(tmp_path)
    from pj import libraries as lib_mod

    links = site_build.include_links(
        problem, "submissions/lib-tree.cpp", lib_mod.load_all(),
        repo="https://github.com/x/judge", sha="abc", lib_shas={"Library": "lib123"},
    )
    by_label = {link.label: link for link in links}
    assert set(by_label) == {"common.hpp", "mylib/Tree.hpp", "mylib/internal/helper.hpp"}
    assert by_label["mylib/Tree.hpp"].direct is True
    assert by_label["mylib/internal/helper.hpp"].direct is False
    assert by_label["mylib/Tree.hpp"].href == "https://lib.invalid/Tree.html"
    assert by_label["mylib/Tree.hpp"].source_href.endswith("/blob/lib123/mylib/Tree.hpp")
    assert by_label["mylib/Tree.hpp"].library == "Library"
    # このリポジトリのファイルは GitHub の blob へ。
    assert by_label["common.hpp"].library is None
    assert by_label["common.hpp"].href is None or "/blob/abc/" in by_label["common.hpp"].href


def test_include_links_report_unresolved_includes(tmp_path, fake_library):
    problem = lib_problem(tmp_path)
    (problem.dir / "submissions" / "plain.cpp").write_text('#include "nowhere.hpp"\n')
    links = site_build.include_links(
        problem, "submissions/plain.cpp", [], repo=None, sha=None, lib_shas={}
    )
    assert [(l.label, l.missing) for l in links] == [("nowhere.hpp", True)]


def test_include_links_are_none_without_the_file(tmp_path, fake_library):
    problem = lib_problem(tmp_path)
    assert (
        site_build.include_links(
            problem, "submissions/gone.cpp", [], repo=None, sha=None, lib_shas={}
        )
        is None
    )


def test_build_writes_one_json_per_library_header(tmp_path, fake_library, monkeypatch):
    problem = lib_problem(tmp_path)
    monkeypatch.setattr(problem_mod, "all_problem_dirs", lambda: [problem.dir])
    store = store_with(
        tmp_path,
        [rec(problem="tmp-lib", submission="submissions/lib-tree.cpp")],
        problem_id="tmp-lib",
    )
    out = tmp_path / "site"
    summary = site_build.build(store, out)

    assert summary.headers == 2
    assert summary.submission_pages == 2
    tree = json.loads((out / "data" / "headers" / "mylib" / "Tree.hpp.json").read_text())
    helper = json.loads(
        (out / "data" / "headers" / "mylib" / "internal" / "helper.hpp.json").read_text()
    )
    # 問題ごとの common.hpp は名前が問題をまたいで衝突するので、逆引きは出さない。
    assert not (out / "data" / "headers" / "common.hpp.json").exists()

    # リポジトリをまたぐ契約なので版を持つ。
    assert tree["schema"] == 1
    (entry,) = tree["submissions"]
    assert entry["problem"] == "tmp-lib"
    assert entry["submission"] == "submissions/lib-tree.cpp"
    assert entry["direct"] is True
    assert entry["page"] == "submissions/tmp-lib/lib-tree.html"
    assert helper["submissions"][0]["direct"] is False
    assert tree["environments"] == [e.name for e in env_mod.load_all() if e.runs_on != "self"]

    page = (out / "submissions" / "tmp-lib" / "lib-tree.html").read_text()
    assert "https://lib.invalid/Tree.html" in page
    assert "直接 include しているもの" in page and "間接" in page
    assert "Tree t;" in page  # ソースを埋め込む


def test_env_summary_folds_models_into_environments():
    """現行の記録が 1 本あれば、他のモデルの参考は数えない。網羅モードの run は環境ごとに
    1 モデルしか新しくしないので、参考が残っている間もヘッダの印が落ちないようにする。"""
    cells = [
        rec_cell(env="x64-gcc", cpu_model="A", status="AC", current=True),
        rec_cell(env="x64-gcc", cpu_model="B", status="TLE", current=False),
        rec_cell(env="arm-gcc", cpu_model="N2", status="AC", current=True),
    ]
    summary = {row["env"]: row for row in site_build.env_summary(cells, ["x64-gcc", "arm-gcc", "arm-clang"])}
    assert summary["x64-gcc"]["status"] == "AC"
    assert summary["x64-gcc"]["current"] is True
    assert summary["x64-gcc"]["models"] == 1
    assert summary["arm-gcc"] == {"env": "arm-gcc", "status": "AC", "current": True, "models": 1, "algo_ns": 1000}
    assert summary["arm-clang"]["status"] is None


def test_env_summary_reports_a_failure_on_any_current_model():
    """現行の記録どうしでは、1 モデルでも落ちていれば落ちている。"""
    cells = [
        rec_cell(env="x64-gcc", cpu_model="A", status="AC", current=True),
        rec_cell(env="x64-gcc", cpu_model="B", status="RE", current=True),
    ]
    row = site_build.env_summary(cells, ["x64-gcc"])[0]
    assert row["status"] == "RE"
    assert row["current"] is True
    assert row["models"] == 2


def test_env_summary_falls_back_to_the_stale_records():
    """現行の記録が 1 本も無ければ、参考の記録で状態を出して current は False。"""
    cells = [
        rec_cell(env="x64-gcc", cpu_model="A", status="AC", current=False),
        rec_cell(env="x64-gcc", cpu_model="B", status="TLE", current=False),
        rec_cell(env="arm-gcc", cpu_model="N2", status="AC", current=None),
    ]
    summary = {row["env"]: row for row in site_build.env_summary(cells, ["x64-gcc", "arm-gcc"])}
    assert summary["x64-gcc"]["status"] == "TLE"
    assert summary["x64-gcc"]["current"] is False
    assert summary["x64-gcc"]["models"] == 2
    # 判定できない (None) ものは現行と同じ扱い。
    assert summary["arm-gcc"]["current"] is None
    assert summary["arm-gcc"]["status"] == "AC"


def rec_cell(**over):
    """collapse を通した Cell に current だけ上書きしたもの。"""
    from dataclasses import replace

    current = over.pop("current", None)
    return replace(site_build.collapse([rec(**over)])[0], current=current)


# --- 問題一覧 --------------------------------------------------------------


def test_origin_is_the_known_prefix_or_own():
    assert site_build.origin_of("yosupo-lca") == "yosupo"
    assert site_build.origin_of("aoj-DSL_2_B") == "aoj"
    assert site_build.origin_of("yuki-274") == "yuki"
    assert site_build.origin_of("cses-2132") == "cses"
    assert site_build.origin_of("joisc-2019-examination") == "joisc"
    assert site_build.origin_of("gf2-64") == "自作"
    assert site_build.origin_of("warshall-floyd") == "自作"
    assert site_build.origin_of("self-gf2-64-pow") == "自作"


def test_index_counts_problems_per_origin(tmp_path, no_problem_dirs):
    store = Store(tmp_path / "results")
    for pid in ("yosupo-a", "yosupo-b", "aoj-1", "gf2-64"):
        store.append_raw(pid, json.dumps(rec(problem=pid)))
    out = tmp_path / "site"
    site_build.build(store, out)
    index = json.loads((out / "data" / "index.json").read_text())
    assert index["origins"] == {"yosupo": 2, "aoj": 1, "自作": 1}
    page = (out / "index.html").read_text()
    assert 'id="filter"' in page
    # 実装が 1 本の raw の問題を外して順位表のある問題だけを見る口。
    assert 'id="multi"' in page


# --- テストデータの注意書き ------------------------------------------------

LOCAL_TOML = """
id = "tmp-local"
title = "own cases"

[harness]
kind = "raw"

[testdata]
source = "local"
count = 3
generator = "gen.py"
reference = "ref.py"

[compare]
kind = "tokens"
"""

NONE_TOML = FRESH_TOML.replace("tmp-fresh", "tmp-none")


def local_problem(tmp_path):
    directory = tmp_path / "tmp-local"
    directory.mkdir()
    (directory / "problem.toml").write_text(LOCAL_TOML)
    (directory / "gen.py").write_text("print(1)\n")
    (directory / "ref.py").write_text("print(1)\n")
    (directory / "submissions").mkdir()
    (directory / "submissions" / "a.cpp").write_text(SOURCE)
    return problem_mod.load(directory)


def none_problem(tmp_path):
    directory = tmp_path / "tmp-none"
    directory.mkdir()
    (directory / "problem.toml").write_text(NONE_TOML)
    (directory / "submissions").mkdir()
    (directory / "submissions" / "a.cpp").write_text(SOURCE)
    return problem_mod.load(directory)


def test_own_testdata_gets_a_caution_note(tmp_path):
    problem = local_problem(tmp_path)
    payload = site_build.problem_payload("tmp-local", problem, [], "2026-01-01T00:00:00Z")
    assert payload["source_label"] == "自作"
    assert payload["official"] is False
    assert payload["caution"] is True
    assert "自作" in payload["note"] and "AC" in payload["note"]
    assert payload["generator"] == "problems/tmp-local/gen.py"
    assert payload["reference"] == "problems/tmp-local/ref.py"


def test_compile_only_says_so(tmp_path):
    problem = none_problem(tmp_path)
    payload = site_build.problem_payload("tmp-none", problem, [], "2026-01-01T00:00:00Z")
    assert payload["source_label"] == "無し (コンパイルのみ)"
    assert payload["caution"] is True
    assert "コンパイル" in payload["note"]
    assert payload["generator"] is None


def test_exit_code_says_so(tmp_path):
    problem = none_problem(tmp_path)
    (problem.dir / "problem.toml").write_text(
        NONE_TOML.replace('kind = "compile_only"', 'kind = "exit_code"')
    )
    problem = problem_mod.load(problem.dir)
    payload = site_build.problem_payload("tmp-none", problem, [], "2026-01-01T00:00:00Z")
    assert payload["source_label"] == "無し (自己検証)"
    assert payload["caution"] is True
    assert "終了コード" in payload["note"]


def test_judge_testdata_has_no_note(tmp_path, envs):
    problem = fresh_problem(tmp_path)
    directory = problem.dir
    (directory / "problem.toml").write_text(
        FRESH_TOML.replace('source = "none"', 'source = "aoj"\nname = "0629"')
        .replace('kind = "compile_only"', 'kind = "tokens"')
    )
    problem = problem_mod.load(directory)
    payload = site_build.problem_payload("tmp-fresh", problem, [], "2026-01-01T00:00:00Z")
    assert payload["source_label"] == "AOJ"
    assert payload["official"] is True
    assert payload["caution"] is False
    assert payload["note"] is None


def test_notes_reach_the_pages_and_the_header_json(tmp_path, fake_library, monkeypatch):
    problem = local_problem(tmp_path)
    (problem.dir / "submissions" / "a.cpp").write_text(
        '#include "mylib/Tree.hpp"\nint main() { Tree t; return t.n; }\n'
    )
    problem = problem_mod.load(problem.dir)
    monkeypatch.setattr(problem_mod, "all_problem_dirs", lambda: [problem.dir])
    store = store_with(
        tmp_path, [rec(problem="tmp-local", submission="submissions/a.cpp")],
        problem_id="tmp-local",
    )
    out = tmp_path / "site"
    site_build.build(store, out)

    page = (out / "submissions" / "tmp-local" / "a.html").read_text()
    assert 'class="notice warn"' in page and "テストケースは自作です" in page
    assert "取得元 自作" in page
    index = json.loads((out / "data" / "index.json").read_text())
    assert index["problems"][0]["source_label"] == "自作"
    assert index["problems"][0]["caution"] is True
    tree = json.loads((out / "data" / "headers" / "mylib" / "Tree.hpp.json").read_text())
    (entry,) = tree["submissions"]
    assert entry["testdata"] == "local" and entry["official"] is False


# --- 参考の理由と失敗の節 ---------------------------------------------------

from dataclasses import replace as _replace

from pj.freshness import Diff as _Diff


def page_for(cells, problem_id="p", submission="submissions/a.hpp"):
    return site_build.SubmissionPage(
        problem_id=problem_id, title="P", url=None, source="aoj", submission=submission,
        cells=cells, env_names=["x64-gcc", "arm-gcc"], includes=None, source_text=None,
        repo=None, sha=None, generated_at="2026-01-01T00:00:00Z",
    )


def test_stale_rows_keep_the_chip_and_list_the_reasons_below():
    a = _replace(site_build.collapse([rec()])[0], current=False, reason=_Diff(changed=("a.hpp",)))
    b = _replace(
        site_build.collapse([rec(env="arm-gcc", cpu_model="Neoverse-N2")])[0],
        current=False, reason=_Diff(changed=("a.hpp",)),
    )
    page = site_build.submission_html(page_for([a, b]), "")
    assert '<td><span class="chip" title="変更 a.hpp">参考</span></td>' in page
    assert "参考の理由" in page
    assert "変更 a.hpp" in page and "x64-gcc EPYC、arm-gcc Neoverse-N2" in page
    assert 'class="reason"' not in page


def test_current_rows_have_no_reason_list():
    cell = _replace(site_build.collapse([rec()])[0], current=True)
    page = site_build.submission_html(page_for([cell]), "")
    assert "参考の理由" not in page and "<h2>失敗</h2>" not in page


def test_failures_section_shows_the_case_the_detail_and_the_repro_command():
    record = rec(
        status="WA",
        failed_case={"name": "b", "status": "WA", "time_ms": 1, "memory_kb": 1,
                     "detail": "token 0: expected '2', found '0'"},
        failed_cases=["b", "c"],
    )
    cell = site_build.collapse([record])[0]
    assert cell.failed_cases == ("b", "c")
    page = site_build.submission_html(page_for([cell]), "")
    assert "<h2>失敗</h2>" in page
    assert 'ケース <span class="mono">b</span>' in page
    assert "ほかに 1 件: c" in page
    assert "token 0: expected &#x27;2&#x27;, found &#x27;0&#x27;" in page
    assert "pj repro --problem p --submission submissions/a.hpp --case b" in page


def test_problem_payload_carries_the_failed_cases():
    cell = site_build.collapse([rec(status="RE", failed_cases=["x", "y"])])[0]
    payload = site_build.problem_payload("p", None, [cell], "2026-01-01T00:00:00Z")
    assert payload["rows"][0]["failed_cases"] == ["x", "y"]



def test_collapse_keeps_the_fastest_time_of_each_case():
    """record.case_times の問題。同じキーの記録が複数あれば、ケースごとに最小を採る。"""
    first = rec(case_algo_ns={"seed_000": 5, "seed_001": 9})
    second = rec(case_algo_ns={"seed_000": 7, "seed_001": 3}, timestamp="2026-01-02T00:00:00Z")
    cell = site_build.collapse([first, second])[0]
    assert cell.case_ns == {"seed_000": 5, "seed_001": 3}


def test_problem_payload_carries_the_case_times():
    cell = site_build.collapse([rec(case_algo_ns={"seed_001": 2, "seed_000": 1})])[0]
    payload = site_build.problem_payload("p", None, [cell], "2026-01-01T00:00:00Z")
    assert payload["case_names"] == ["seed_000", "seed_001"]
    assert payload["rows"][0]["case_ns"] == {"seed_000": 1, "seed_001": 2}


def test_problem_payload_without_case_times_keeps_its_rows_small():
    """case_times でない問題の行には case_ns を書かない。"""
    cell = site_build.collapse([rec()])[0]
    assert cell.case_ns is None
    payload = site_build.problem_payload("p", None, [cell], "2026-01-01T00:00:00Z")
    assert payload["case_names"] == []
    assert "case_ns" not in payload["rows"][0]

def test_problem_url_prefers_the_written_url(tmp_path):
    from pj import problem as problem_mod

    directory = tmp_path / "atcoder-abc1-a"
    directory.mkdir()
    (directory / "problem.toml").write_text(
        'id = "atcoder-abc1-a"\ntitle = "A"\nurl = "https://atcoder.jp/contests/abc1/tasks/abc1_a"\n'
        '\n[harness]\nkind = "raw"\n\n[testdata]\nsource = "none"\n\n[compare]\nkind = "compile_only"\n'
    )
    assert site_build.problem_url(problem_mod.load(directory)) == (
        "https://atcoder.jp/contests/abc1/tasks/abc1_a"
    )


def test_origin_of_knows_the_manual_judges():
    assert site_build.origin_of("cf-1140-f") == "cf"
    assert site_build.origin_of("ojuz-APIO16_fireworks") == "ojuz"
    assert site_build.origin_of("luogu-P5055") == "luogu"
    assert site_build.origin_of("spoj-AFS3") == "spoj"
    assert site_build.origin_of("dmoj-dmopc19c3p6") == "dmoj"
    assert site_build.origin_of("mat-unit-test") == site_build.OWN_ORIGIN


def test_records_of_removed_submissions_are_hidden(tmp_path, monkeypatch):
    """raw から base へ作り替えると lib.cpp が消える。測り直せない記録は順位表に並べない。"""
    directory = tmp_path / "p"
    (directory / "submissions").mkdir(parents=True)
    (directory / "problem.toml").write_text(
        'id = "p"\ntitle = "P"\n\n[harness]\nkind = "raw"\n\n[testdata]\nsource = "none"\n\n'
        '[compare]\nkind = "compile_only"\n'
    )
    (directory / "submissions" / "a.cpp").write_text("int main() {}\n")
    monkeypatch.setattr(problem_mod, "all_problem_dirs", lambda: [directory])
    store = store_with(
        tmp_path,
        [rec(submission="submissions/a.cpp"), rec(key="k2", submission="submissions/gone.cpp")],
    )
    out = tmp_path / "site"
    summary = site_build.build(store, out)
    payload = json.loads((out / "data" / "problems" / "p.json").read_text())
    assert payload["submissions"] == ["submissions/a.cpp"]
    assert {r["submission"] for r in payload["rows"]} == {"submissions/a.cpp"}
    assert summary.records == 1
    assert not (out / "submissions" / "p" / "gone.html").exists()


# --- ヘッダの要約とゲート ---------------------------------------------------


def _entry(problem, submission, envs, *, direct=True, compare="tokens"):
    """header_entry が出す形のうち、要約が見る項目だけ。"""
    return {
        "problem": problem,
        "submission": submission,
        "direct": direct,
        "compare": compare,
        "envs": [
            {"env": env, "status": status, "current": current, "models": 1, "algo_ns": None}
            for env, (status, current) in envs.items()
        ],
    }


def test_header_index_counts_current_ac_per_environment():
    envs = ["x64-gcc", "arm-gcc"]
    headers = {
        "mylib/A.hpp": [
            _entry("p", "submissions/a.hpp", {"x64-gcc": ("AC", True), "arm-gcc": ("AC", False)}),
            _entry("q", "submissions/b.hpp", {"x64-gcc": ("WA", True), "arm-gcc": (None, None)}, direct=False),
        ],
        "mylib/B.hpp": [
            _entry("p", "submissions/a.hpp", {"x64-gcc": ("AC", True), "arm-gcc": ("AC", None)}),
        ],
    }
    index = site_build.header_index(headers, {"mylib/A.hpp": "Library", "mylib/B.hpp": "Library"}, envs)

    a = index["headers"]["mylib/A.hpp"]
    assert (a["submissions"], a["direct"], a["compile_only"]) == (2, 1, False)
    x64, arm = a["envs"]
    assert x64 == {"env": "x64-gcc", "verified": True, "ac": 1, "failing": 1, "stale": 0, "missing": 0}
    # arm は AC が参考に落ちているだけで、現行の AC は無い。
    assert arm == {"env": "arm-gcc", "verified": False, "ac": 0, "failing": 0, "stale": 1, "missing": 1}
    assert a["verified"] is False

    b = index["headers"]["mylib/B.hpp"]
    # 判定できない (current が None) AC は現行と同じ扱い。
    assert [row["verified"] for row in b["envs"]] == [True, True]
    assert b["verified"] is True
    assert index["gate"] == {"verified": 1, "total": 2}


def test_header_index_ignores_compile_only_unless_that_is_all_there_is():
    envs = ["x64-gcc"]
    headers = {
        # 本物の判定の提出があるので、compile_only の AC は数えない。
        "mylib/A.hpp": [
            _entry("p", "submissions/a.cpp", {"x64-gcc": ("AC", True)}, compare="compile_only"),
            _entry("q", "submissions/b.hpp", {"x64-gcc": ("AC", False)}),
        ],
        # compile_only しか無いヘッダは、コンパイルが通ることで読み替える。
        "mylib/B.hpp": [
            _entry("p", "submissions/a.cpp", {"x64-gcc": ("AC", True)}, compare="compile_only"),
        ],
    }
    index = site_build.header_index(headers, {}, envs)
    assert index["headers"]["mylib/A.hpp"]["verified"] is False
    assert index["headers"]["mylib/A.hpp"]["compile_only"] is False
    assert index["headers"]["mylib/B.hpp"]["verified"] is True
    assert index["headers"]["mylib/B.hpp"]["compile_only"] is True
    assert index["gate"] == {"verified": 1, "total": 2}


def test_build_writes_the_header_index_with_the_gate(tmp_path, fake_library, monkeypatch):
    problem = lib_problem(tmp_path)
    monkeypatch.setattr(problem_mod, "all_problem_dirs", lambda: [problem.dir])
    store = store_with(
        tmp_path,
        [rec(problem="tmp-lib", submission="submissions/lib-tree.cpp")],
        problem_id="tmp-lib",
    )
    out = tmp_path / "site"
    summary = site_build.build(store, out)
    index = json.loads((out / "data" / "headers" / "index.json").read_text())
    assert index["schema"] == site_build.HEADERS_SCHEMA == 1
    assert set(index["headers"]) == {"mylib/Tree.hpp", "mylib/internal/helper.hpp"}
    assert index["environments"] == [e.name for e in env_mod.load_all() if e.runs_on != "self"]
    assert index["gate"]["total"] == 2
    # 記録は 1 環境 1 モデルだけなので、全環境には揃っていない。
    assert index["gate"]["verified"] == 0
    assert summary.verified_headers == 0
    tree = index["headers"]["mylib/Tree.hpp"]
    assert tree["library"] == "Library"
    assert tree["submissions"] == 1 and tree["direct"] == 1
    rows = {row["env"]: row for row in tree["envs"]}
    # 合成した記録は今のソースのキーと合わないので参考 (stale) に数える。他の環境は記録なし。
    assert rows["x64-gcc"]["ac"] + rows["x64-gcc"]["stale"] == 1
    assert all(row["missing"] == 1 for env, row in rows.items() if env != "x64-gcc")
    # 逆引きの各行にも比較の種別が載る。
    per_header = json.loads((out / "data" / "headers" / "mylib" / "Tree.hpp.json").read_text())
    assert per_header["submissions"][0]["compare"] == "compile_only"


# --- 束 ---------------------------------------------------------------------


def test_batched_collapse_shows_only_the_newest_batch():
    """束をまたいで最小値を採ると、行ごとに違う VM の値が混ざる。最新の束だけ。"""
    old = rec(key="k1", batch="r1/x64/0", timestamp="2026-01-01T00:00:00Z", algo_time_max_ns=500)
    new = rec(key="k1", batch="r2/x64/1", timestamp="2026-01-02T00:00:00Z", algo_time_max_ns=1000)
    cells = site_build.collapse([old, new], batched=True)
    assert len(cells) == 1
    assert cells[0].batch == "r2/x64/1"
    assert cells[0].algo_ns == 1000
    assert cells[0].samples == 1
    assert cells[0].outside is False
    # 従来の畳み方 (raw) なら同じキーの最小値。
    assert site_build.collapse([old, new])[0].algo_ns == 500


def test_a_submission_missing_from_the_newest_batch_is_outside():
    a_new = rec(key="ka", submission="submissions/a.hpp", batch="r2/x64/1",
                timestamp="2026-01-02T00:00:00Z")
    b_old = rec(key="kb", submission="submissions/b.hpp", batch="r1/x64/0",
                timestamp="2026-01-01T00:00:00Z")
    cells = {c.submission: c for c in site_build.collapse([a_new, b_old], batched=True)}
    assert cells["submissions/a.hpp"].outside is False
    assert cells["submissions/a.hpp"].batch == "r2/x64/1"
    assert cells["submissions/b.hpp"].outside is True
    assert cells["submissions/b.hpp"].batch is None


def test_without_any_batch_the_batched_collapse_is_the_old_one():
    rows = [rec(key="k1", algo_time_max_ns=500), rec(key="k1", algo_time_max_ns=300)]
    cells = site_build.collapse(rows, batched=True)
    assert cells[0].algo_ns == 300
    assert cells[0].batch is None
    assert cells[0].outside is False


def test_batches_are_chosen_per_environment_and_model():
    epyc = rec(key="k1", batch="r1/x64/0", timestamp="2026-01-01T00:00:00Z")
    xeon = rec(key="k2", cpu_model="Xeon", batch="r1/x64/1", timestamp="2026-01-01T00:00:00Z")
    cells = {c.cpu_model: c for c in site_build.collapse([epyc, xeon], batched=True)}
    assert cells["EPYC"].batch == "r1/x64/0"
    assert cells["Xeon"].batch == "r1/x64/1"
    assert not any(c.outside for c in cells.values())


def test_problem_payload_carries_the_batch():
    cells = site_build.collapse(
        [
            rec(key="k1", batch="r2/x64/1", timestamp="2026-01-02T00:00:00Z"),
            rec(key="kb", submission="submissions/b.hpp", batch="r1/x64/0",
                timestamp="2026-01-01T00:00:00Z"),
        ],
        batched=True,
    )
    payload = site_build.problem_payload("p", None, cells, "now")
    combo = payload["combos"][0]
    assert combo["batch"] == "r2/x64/1"
    assert combo["batch_time"] == "2026-01-02T00:00:00Z"
    rows = {r["submission"]: r for r in payload["rows"]}
    assert rows["submissions/a.hpp"]["batch"] == "r2/x64/1"
    assert rows["submissions/a.hpp"]["outside"] is False
    assert rows["submissions/b.hpp"]["outside"] is True
    assert payload["batched"] is False


# --- 置き場所 ---------------------------------------------------------------


def test_problem_payload_carries_the_directory(tmp_path):
    directory = tmp_path / "problems" / "yuki" / "1234"
    directory.mkdir(parents=True)
    (directory / "problem.toml").write_text(FRESH_TOML.replace('id = "tmp-fresh"', 'id = "yuki-1234"'))
    (directory / "submissions").mkdir()
    (directory / "submissions" / "a.cpp").write_text(SOURCE)
    problem = problem_mod.load(directory)
    payload = site_build.problem_payload("yuki-1234", problem, [], "now")
    # ROOT の外なので相対にできず、平らに置いたときの場所を仮に返す。
    assert payload["dir"] == "problems/yuki-1234"
    assert site_build.problem_dir_rel(None, "p") == "problems/p"


def test_problem_dir_rel_is_relative_to_the_repository():
    problem = problem_mod.load_by_id("yosupo-point-add-range-sum")
    rel = site_build.problem_dir_rel(problem, problem.id)
    assert rel.startswith("problems/") and rel.endswith("point-add-range-sum")


def test_problem_payload_says_whether_a_model_is_complete():
    """既定の CPU モデルは揃っているものから選ぶ。欠けは未計測と参考と束の外の合計。"""
    cells = site_build.collapse(
        [
            rec(key="k1", cpu_model="EPYC", batch="r2/x64/1", timestamp="2026-01-02T00:00:00Z"),
            rec(key="kb", submission="submissions/b.hpp", cpu_model="EPYC", batch="r2/x64/1",
                timestamp="2026-01-02T00:00:00Z"),
            rec(key="k1", cpu_model="Xeon", batch="r1/x64/0", timestamp="2026-01-01T00:00:00Z"),
        ],
        batched=True,
    )
    payload = site_build.problem_payload("p", None, cells, "now")
    combos = {c["cpu_model"]: c for c in payload["combos"]}
    assert combos["EPYC"]["complete"] is True
    assert combos["EPYC"]["holes"] == 0
    assert combos["Xeon"]["complete"] is False
    assert combos["Xeon"]["holes"] == 1


# --- 代わりの経路 (pj fallback) ------------------------------------------------


def fallback_report(*results):
    return {
        "schema": 1,
        "cpu": "QEMU Haswell-noTSX",
        "generated_at": "2026-10-07T11:38:44Z",
        "library_sha": "6f8462e9c564",
        "results": [
            {
                "problem": "p", "submission": "submissions/a.hpp",
                "headers": ["mylib/X.hpp"], "status": "AC", "case_count": 6,
                "failed_cases": [], "failed_case": None, **r,
            }
            for r in results
        ],
    }


def test_fallback_results_are_picked_per_problem():
    report = fallback_report({}, {"problem": "q"}, {"submission": "submissions/gone.hpp"})
    picked = site_build.fallback_for(report, "p", ["submissions/a.hpp", "submissions/b.hpp"])
    assert list(picked["results"]) == ["submissions/a.hpp"]
    assert picked["cpu"] == "QEMU Haswell-noTSX"
    assert site_build.fallback_for(report, "r", ["submissions/a.hpp"]) is None
    assert site_build.fallback_for(None, "p", ["submissions/a.hpp"]) is None


def test_submission_page_shows_the_fallback_only_for_targets():
    cells = site_build.collapse([rec()])
    fallback = site_build.fallback_for(fallback_report({}), "p", ["submissions/a.hpp"])
    page = site_build.submission_html(_replace(page_for(cells), fallback=fallback), "")
    assert "<h2>Codeforces 相当の CPU</h2>" in page
    assert '全 6 ケースが <span class="st st-AC">AC</span>' in page
    assert "mylib/X.hpp" in page and "2026-10-07 11:38 UTC" in page and "Library 6f8462e" in page
    other = page_for(cells, submission="submissions/b.hpp")
    assert "Codeforces 相当の CPU" not in site_build.submission_html(
        _replace(other, fallback=fallback), ""
    )


def test_the_fallback_lists_the_commit_of_every_library():
    cells = site_build.collapse([rec()])
    report = {
        **fallback_report({}),
        "library_shas": {"Library": "6f8462e9c564", "NeoLibrary": "0123456789ab"},
    }
    fallback = site_build.fallback_for(report, "p", ["submissions/a.hpp"])
    page = site_build.submission_html(_replace(page_for(cells), fallback=fallback), "")
    assert "Library 6f8462e" in page and "NeoLibrary 0123456" in page


def test_a_failing_fallback_shows_the_case_and_the_detail():
    failed = {
        "status": "RE", "failed_cases": ["c1", "c2"],
        "failed_case": {"name": "c1", "status": "RE", "detail": "SIGILL: CPU に無い命令を実行しました"},
    }
    fallback = site_build.fallback_for(fallback_report(failed), "p", ["submissions/a.hpp"])
    page = site_build.submission_html(
        _replace(page_for(site_build.collapse([rec()])), fallback=fallback), ""
    )
    assert '<span class="st st-RE">RE</span> になりました' in page
    assert '<span class="mono">c1</span>' in page and "ほかに 1 件: c2" in page
    assert "SIGILL: CPU に無い命令を実行しました" in page


def test_the_report_is_read_only_in_a_known_shape(tmp_path):
    assert site_build.load_fallback(tmp_path / "nope.json") is None
    (tmp_path / "old.json").write_text(json.dumps({**fallback_report({}), "schema": 2}))
    assert site_build.load_fallback(tmp_path / "old.json") is None
    (tmp_path / "broken.json").write_text("{")
    assert site_build.load_fallback(tmp_path / "broken.json") is None
    (tmp_path / "ok.json").write_text(json.dumps(fallback_report({})))
    assert site_build.load_fallback(tmp_path / "ok.json")["results"][0]["status"] == "AC"


def test_header_index_counts_the_fallback_of_marked_headers():
    envs = ["x64-gcc"]
    ok = {"x64-gcc": ("AC", True)}
    headers = {
        "mylib/X.hpp": [
            {**_entry("p", "submissions/a.hpp", ok), "fallback": "AC"},
            {**_entry("q", "submissions/b.hpp", ok), "fallback": "RE"},
            {**_entry("r", "submissions/c.hpp", ok), "fallback": "SKIP"},
        ],
        "mylib/Y.hpp": [{**_entry("p", "submissions/a.hpp", ok), "fallback": None}],
    }
    index = site_build.header_index(headers, {}, envs)
    assert index["headers"]["mylib/X.hpp"]["fallback"] == {
        "checked": 3, "ac": 1, "failing": 1, "skipped": 1,
    }
    assert index["headers"]["mylib/Y.hpp"]["fallback"] is None


def test_build_reads_the_report_next_to_the_records(tmp_path, no_problem_dirs):
    store = store_with(tmp_path, [rec(), rec(submission="submissions/b.hpp")])
    report = store.root / site_build.FALLBACK_REPORT
    report.parent.mkdir(parents=True)
    report.write_text(json.dumps(fallback_report({"status": "RE"})))
    out = tmp_path / "site"
    summary = site_build.build(store, out)
    payload = json.loads((out / "data" / "problems" / "p.json").read_text())
    assert list(payload["fallback"]["results"]) == ["submissions/a.hpp"]
    assert (summary.fallback_checked, summary.fallback_failing) == (1, 1)
    page = (out / "submissions" / "p" / "a.html").read_text()
    assert "Codeforces 相当の CPU" in page


def test_without_a_report_the_payload_has_no_fallback(tmp_path, no_problem_dirs):
    out = tmp_path / "site"
    summary = site_build.build(store_with(tmp_path, [rec()]), out)
    payload = json.loads((out / "data" / "problems" / "p.json").read_text())
    assert payload["fallback"] is None
    assert summary.fallback_checked == 0
