// 1 問題の順位表。data/problems/<id>.json だけを読む。
"use strict";

function el(tag, text, className) {
  const node = document.createElement(tag);
  if (text !== undefined && text !== null) node.textContent = String(text);
  if (className) node.className = className;
  return node;
}

// 題名の $...$ (Library Checker の題名の TeX) を KaTeX で描く。
// KaTeX は head で defer で読むので、まだ読めていなければ load のあとに描く。
// KaTeX が読めなかったときは、TeX の文字のまま残る。
function renderMath(node) {
  if (!node.textContent.includes("$")) return node;
  const run = () => {
    if (window.renderMathInElement)
      window.renderMathInElement(node, {
        delimiters: [{ left: "$", right: "$", display: false }],
        throwOnError: false,
      });
  };
  if (window.renderMathInElement || document.readyState === "complete") run();
  else window.addEventListener("load", run, { once: true });
  return node;
}

// 列幅に収める。秒と UTC は落として、元の値は title に残す。
function stamp(iso) {
  return iso ? iso.slice(0, 16).replace("T", " ") : "";
}

function ms(ns) {
  return ns === null || ns === undefined ? "-" : (ns / 1e6).toFixed(2) + " ms";
}

function mb(kb) {
  return kb ? (kb / 1024).toFixed(1) + " MB" : "-";
}

function bytes(n) {
  if (n === null || n === undefined) return "-";
  return n < 1024 ? n + " B" : (n / 1024).toFixed(1) + " KB";
}

function sec(ms) {
  return ms === null || ms === undefined ? "-" : (ms / 1000).toFixed(1) + " s";
}

// 既定の並びは algo の最大ケース。計測区間の外の I/O と整形を含まないので、
// 実装どうしを比べるならこちら。algo の無い記録は実時間で代用する。
function speed(row) {
  return row.algo_ns === null || row.algo_ns === undefined
    ? row.wall_ms * 1e6
    : row.algo_ns;
}

function linkCell(text, href, className) {
  const td = el("td", null, className);
  if (!href) {
    td.textContent = text;
    return td;
  }
  const a = el("a", text);
  a.href = href;
  td.append(a);
  return td;
}

// 測ってからソースが変わった行に付ける。順位には入れない。
// 何が変わったかは記録から分かるので title に出す。古い記録には無い。
function chip(reason) {
  const span = el("span", "参考", "chip");
  span.title =
    "測ってからソースが変わっています" +
    (reason ? " (" + reason + ")" : "") +
    "。次にこの CPU モデルのランナーが当たったら測り直します";
  return span;
}

// (環境, モデル) に束があるのに、この行はその束に無い。別のジョブ (別の VM) で測った
// 記録なので、同じ表の他の行とは比べられない。次の run が束ごと測り直す。
function outsideChip(row) {
  const span = el("span", "束の外", "chip");
  span.title =
    "この行だけ別のランナーで測った記録で、他の行と比べられません。" +
    "次の計測で束ごと測り直します" +
    (row.current === false ? "。測ってからソースも変わっています" : "");
  return span;
}

function mark(row) {
  if (row.outside) return outsideChip(row);
  if (row.current === false) return chip(row.reason);
  return null;
}

// Codeforces と同じ命令の CPU を QEMU で真似て、Library の実行時の分岐の代わりの経路を
// 走らせた結果 (pj fallback)。対象の提出にだけ付ける。CPU モデルの選択とは関係が無い。
function fallbackChip(submission) {
  const fallback = DATA.fallback;
  const result = fallback && fallback.results[submission];
  if (!result) return null;
  const skipped = result.status === "SKIP";
  const span = el(
    "span",
    "CF 相当 " + (skipped ? "未確認" : result.status),
    result.status === "AC" || skipped ? "chip" : "chip bad"
  );
  let verdict = "全 " + result.case_count + " ケース AC";
  if (skipped) verdict = "テストデータを用意できず、確かめられませんでした";
  else if (result.status !== "AC") {
    const failed = result.failed_case || {};
    verdict = result.status + " " + (failed.name || "") + " " + ((failed.detail || "").split("\n")[0]);
  }
  span.title = [
    "Codeforces 相当の CPU で代わりの経路を走らせた結果: " + verdict,
    fallback.cpu,
    "対象のヘッダ: " + result.headers.join("、"),
    fallback.generated_at ? stamp(fallback.generated_at) + " UTC" : "",
  ].filter((line) => line).join("\n");
  return span;
}

// 提出ページ。data/problems/<id>.json の pages に、サイトのルートからのパスで入る。
function pageHref(submission) {
  const page = DATA.pages && DATA.pages[submission];
  return page ? "../" + page : null;
}

// 提出はどれも submissions/ の下にある。全行で同じなので列では落とす。
// 元のパスは title と、ソースの列のリンクに残る。
function shortName(path) {
  return path.startsWith("submissions/") ? path.slice(12) : path;
}

// 提出の列。名前だけを詰めて、後ろの印が押し出されないようにする。flex は
// td ではなく中の div に掛ける。td を flex にすると table-cell でなくなり、
// 行の高さに伸びなくなって、この列だけ罫線がずれる。
function nameCell(path, className, ...marks) {
  const td = el("td");
  td.title = path;
  const wrap = el("div", null, "namecell");
  const href = pageHref(path);
  const name = el(href ? "a" : "span", shortName(path), className);
  if (href) name.href = href;
  wrap.append(name);
  for (const mark of marks) if (mark) wrap.append(mark);
  td.append(wrap);
  return td;
}

function statusCell(row) {
  const td = el("td", row.status, "st st-" + row.status);
  if (row.failed && row.failed.name) {
    let text = " " + row.failed.name;
    // WA と RE は最後まで走らせるので、落ちたケースが複数あることがある。
    const others = (row.failed_cases || []).filter((n) => n !== row.failed.name);
    if (others.length) text += " +" + others.length;
    td.append(el("span", text, "dim"));
  }
  if (row.failed && row.failed.detail) td.title = row.failed.detail;
  return td;
}

// その記録を測ったコミットのソース。いまの main ではない。
function sourceHref(row) {
  if (!DATA.repo || !row.judge_sha) return null;
  // 問題のディレクトリは problems/ の下で何段でも掘れるので、id から組まずに dir を使う。
  // 問題を動かす前に測った記録は、そのコミットでの場所 (row.dir) を持っている。
  const dir = row.dir || DATA.dir;
  return DATA.repo + "/blob/" + row.judge_sha + "/" + dir + "/" + row.submission;
}

const COLUMNS = [
  {
    // 幅を決めない列は残りをもらう。提出のパスがいちばん長い。
    id: "submission",
    label: "提出",
    text: true,
    always: true,
    value: (r) => r.submission,
    cell: (r) => nameCell(r.submission, "mono name", mark(r), fallbackChip(r.submission)),
  },
  {
    id: "status",
    label: "状態",
    text: true,
    always: true,
    // 状態と落ちたケース名。長いケース名は省略記号にして、詳細は title に残る。
    width: "110px",
    value: (r) => r.status,
    cell: statusCell,
  },
  {
    id: "algo",
    label: "algo 最大",
    // 制限が 17 秒の問題があるので、5 桁の ms (「16999.99 ms」) が入る幅。
    width: "115px",
    value: speed,
    // 打ち切られた実行の algo は通ったケースまでの値でしかない。数字は残すが、
    // 比べる根拠には見えないように落とす。
    cell: (r) => el("td", ms(r.algo_ns), r.status === "AC" ? "n" : "n dim"),
  },
  {
    // ケースごとの algo の和。最大は最大ケースだけで決まるので、ケース全体の速さはこちらで見る。
    id: "algo_total",
    label: "algo 合計",
    // 100 秒を超える問題がある (「110401.03 ms」) ので、最大の列より広く取る。
    width: "125px",
    value: (r) => (r.algo_total_ns === null || r.algo_total_ns === undefined ? -1 : r.algo_total_ns),
    // 打ち切られた実行の合計は通ったケースまでの和でしかない。最大と同じく AC でない行は落とす。
    cell: (r) => el("td", ms(r.algo_total_ns), r.status === "AC" ? "n" : "n dim"),
  },
  {
    id: "wall",
    label: "実時間 最大",
    width: "125px",
    value: (r) => r.wall_ms,
    cell: (r) => el("td", r.wall_ms + " ms", "n"),
  },
  {
    id: "rss",
    label: "メモリ",
    // 1 GB を超える提出があるので、4 桁の MB (「1086.9 MB」) が入る幅。
    width: "100px",
    value: (r) => r.rss_kb,
    cell: (r) => el("td", mb(r.rss_kb), "n"),
  },
  {
    id: "source",
    label: "ソース",
    // 表を埋め込んだ提出は 1 MB を超える (「1241.3 KB」)。書式が同じバイナリの列と揃える。
    width: "100px",
    value: (r) => r.source_bytes,
    cell: (r) => linkCell(bytes(r.source_bytes), sourceHref(r), "n"),
  },
  {
    id: "binary",
    label: "バイナリ",
    width: "100px",
    value: (r) => (r.binary_bytes === null ? -1 : r.binary_bytes),
    cell: (r) => el("td", bytes(r.binary_bytes), "n"),
  },
  {
    // コンパイルの実時間。CE の行にも入る。重い constexpr やテンプレートを見るための列。
    id: "compile",
    label: "コンパイル",
    width: "110px",
    value: (r) => (r.compile_ms === null || r.compile_ms === undefined ? -1 : r.compile_ms),
    cell: (r) => el("td", sec(r.compile_ms), "n"),
  },
  {
    // コンパイラとその子 (cc1plus、lto1、リンカ) のうち、いちばん大きいもののピーク RSS。
    // 判定サイトにはコンパイル中のメモリを 512 MB で切るものがある。
    id: "compile_rss",
    label: "コンパイル メモリ",
    width: "160px",
    value: (r) => (r.compile_rss_kb ? r.compile_rss_kb : -1),
    cell: (r) => el("td", mb(r.compile_rss_kb), "n"),
  },
  {
    id: "samples",
    label: "標本",
    width: "72px",
    value: (r) => r.samples,
    cell: (r) => el("td", r.samples, "n"),
  },
  {
    id: "measured",
    label: "計測 (UTC)",
    text: true,
    // 「2026-09-22 14:17」と並べ替えの印が欠けずに入る幅。
    width: "165px",
    value: (r) => r.timestamp,
    cell: (r) => {
      const td = el("td", stamp(r.timestamp), "dim");
      td.title = r.timestamp;
      return td;
    },
  },
];

let DATA = null;
let sortBy = "algo";
let ascending = true;

// 隠した列。選ぶたびに覚えて、次に開いたときも同じ列を出す。提出と状態は隠せない。
const HIDDEN_MEMORY = "pj.hidden-columns";

function rememberedHidden() {
  try {
    const value = JSON.parse(localStorage.getItem(HIDDEN_MEMORY) || "[]");
    return new Set(Array.isArray(value) ? value : []);
  } catch (e) {
    return new Set();
  }
}

function rememberHidden() {
  try {
    localStorage.setItem(HIDDEN_MEMORY, JSON.stringify([...hidden]));
  } catch (e) {
    // 保存できない環境では覚えないだけ。
  }
}

let hidden = rememberedHidden();

function shown() {
  return COLUMNS.filter((c) => c.always || !hidden.has(c.id));
}

// 提出の列に残す幅。固定幅の列を出すほど表の最小幅を広げ、提出の名前を削らない。
// 器に収まらなければ表の器 (.wrap) が横に送る。
const NAME_MIN_PX = 300;

// 列の出し入れ。見たい列だけを出せる。
function renderPicker() {
  const box = document.getElementById("columns");
  box.replaceChildren(el("span", "列"));
  for (const column of COLUMNS) {
    if (column.always) continue;
    const input = document.createElement("input");
    input.type = "checkbox";
    input.checked = !hidden.has(column.id);
    input.addEventListener("change", () => {
      if (input.checked) hidden.delete(column.id);
      else hidden.add(column.id);
      // 並べ替えの鍵にしていた列を隠したら、既定の並びに戻す。
      if (hidden.has(sortBy)) {
        sortBy = "algo";
        ascending = true;
      }
      rememberHidden();
      renderHead();
      render();
    });
    const label = el("label", null, "check");
    label.append(input, column.label);
    box.append(label);
  }
}

function envs() {
  return [...new Set(DATA.combos.map((c) => c.env))];
}

function modelsOf(env) {
  return DATA.combos.filter((c) => c.env === env).map((c) => c.cpu_model);
}

function fill(select, values, keep) {
  select.replaceChildren();
  for (const v of values) {
    const option = el("option", v);
    option.value = v;
    select.append(option);
  }
  if (keep && values.includes(keep)) select.value = keep;
}

// CPU モデルの選択肢。揃っていないモデルには欠けの数を添えて、既定がなぜそれかを見せる。
function fillModels(select, env) {
  select.replaceChildren();
  for (const c of DATA.combos.filter((c) => c.env === env)) {
    const option = el("option", c.holes ? c.cpu_model + " (欠け " + c.holes + ")" : c.cpu_model);
    option.value = c.cpu_model;
    select.append(option);
  }
}

const MODEL_MEMORY = "pj.model";

function rememberedModel() {
  try {
    return localStorage.getItem(MODEL_MEMORY);
  } catch (e) {
    return null;
  }
}

function rememberModel(model) {
  try {
    localStorage.setItem(MODEL_MEMORY, model);
  } catch (e) {
    // 保存できない環境では覚えないだけ。
  }
}

// 既定の CPU モデル。push の run は網羅モードで環境ごとに 1 モデルしか新しくならないので、
// 揃っている (今の全提出が現行の) モデルを出す。前回選んだものが揃っていればそれ、無ければ
// 並びの最初の揃っているもの、揃っているものが無ければ欠けの少ないもの。
function defaultModel(env) {
  const combos = DATA.combos.filter((c) => c.env === env);
  const complete = combos.filter((c) => c.complete);
  const remembered = rememberedModel();
  if (remembered && complete.some((c) => c.cpu_model === remembered)) return remembered;
  if (complete.length) return complete[0].cpu_model;
  return combos.reduce((best, c) => (best && best.holes <= c.holes ? best : c), null).cpu_model;
}

function compare(a, b, column) {
  const x = column.value(a);
  const y = column.value(b);
  return column.text ? String(x).localeCompare(String(y)) : x - y;
}

function sortRows(rows) {
  const column = COLUMNS.find((c) => c.id === sortBy);
  const sign = ascending ? 1 : -1;
  return [...rows].sort((a, b) => {
    // 束の外の行は別の VM で測っている。他の行と比べられないので下にまとめる。
    const off = (a.outside ? 1 : 0) - (b.outside ? 1 : 0);
    if (off !== 0) return off;
    // 参考は今のソースで測ったものではない。順位に混ぜず下にまとめる。
    const fresh = (a.current === false ? 1 : 0) - (b.current === false ? 1 : 0);
    if (fresh !== 0) return fresh;
    // どの列で並べても、通した実装が先。通っていないものを混ぜない。
    const passed = (a.status === "AC" ? 0 : 1) - (b.status === "AC" ? 0 : 1);
    if (passed !== 0) return passed;
    return sign * compare(a, b, column) || a.submission.localeCompare(b.submission);
  });
}

function renderHead() {
  const columns = shown();
  const cols = document.getElementById("cols");
  cols.replaceChildren();
  for (const column of columns) {
    const col = document.createElement("col");
    if (column.width) col.style.width = column.width;
    cols.append(col);
  }
  const fixed = columns.reduce((sum, c) => sum + (c.width ? parseInt(c.width, 10) : 0), 0);
  document.getElementById("table").style.minWidth = fixed + NAME_MIN_PX + "px";

  const tr = document.getElementById("head");
  tr.replaceChildren();
  for (const column of columns) {
    const th = el("th", column.label, column.text ? "sortable" : "n sortable");
    // 印は出ていないときも場所を取る。押すたびに見出しがずれないように。
    th.append(el("span", column.id === sortBy ? (ascending ? "▲" : "▼") : "", "mark"));
    th.addEventListener("click", () => {
      if (sortBy === column.id) ascending = !ascending;
      else {
        sortBy = column.id;
        ascending = true;
      }
      renderHead();
      render();
    });
    tr.append(th);
  }
}

function render() {
  const env = document.getElementById("env").value;
  const model = document.getElementById("model").value;
  const combo = DATA.combos.find((c) => c.env === env && c.cpu_model === model);
  document.getElementById("combo-meta").replaceChildren(
    el("span", combo ? combo.compiler_version : ""),
    el("span", DATA.cxxflags[env] || "", "flags mono")
  );

  const rows = DATA.rows.filter((r) => r.env === env && r.cpu_model === model);
  const measured = new Set(rows.map((r) => r.submission));
  const missing = DATA.submissions.filter((s) => !measured.has(s));
  const stale = rows.filter((r) => r.current === false).length;
  const outside = rows.filter((r) => r.outside).length;
  renderBatch(combo);

  const body = document.getElementById("rows");
  body.replaceChildren();
  const sorted = sortRows(rows);
  for (const row of sorted) {
    const tr = el("tr", null, row.outside ? "outside" : row.current === false ? "stale" : null);
    for (const column of shown()) tr.append(column.cell(row));
    body.append(tr);
  }
  for (const name of missing) body.append(missingLine(name));
  renderCases(sorted);

  // 参考と未計測はどちらもランナー待ち。表のどこまでが現行かをここで出す。
  const counts = [
    el("span", "現行 " + (rows.length - stale)),
    el("span", "参考 " + stale),
    el("span", "未計測 " + missing.length),
  ];
  if (DATA.batched) counts.push(el("span", "束の外 " + outside));
  document.getElementById("counts").replaceChildren(...counts);
}

// ケースごとの計測区間の時間の表 (problem.toml の record.case_times の問題だけ)。行は
// 順位表と同じ並びで、行ごとにいちばん長いケースを太字にする。順位は最大のケースで
// 決まるので、どのケースで順位が決まったか、どのケースで遅いかがここで分かる。
function renderCases(sorted) {
  const section = document.getElementById("cases");
  const names = DATA.case_names || [];
  const rows = sorted.filter((r) => r.case_ns);
  if (!names.length || !rows.length) {
    section.hidden = true;
    return;
  }
  section.hidden = false;
  document.getElementById("cases-note").textContent =
    "単位は ms です。行ごとに、いちばん長いケースを太字にしています。";
  document
    .getElementById("cases-head")
    .replaceChildren(el("th", "提出"), ...names.map((n) => el("th", n, "n")));
  const body = document.getElementById("cases-rows");
  body.replaceChildren();
  for (const row of rows) {
    const tr = el("tr", null, row.outside ? "outside" : row.current === false ? "stale" : null);
    tr.append(nameCell(row.submission, "mono name"));
    let slowest = null;
    for (const n of names) {
      const v = row.case_ns[n];
      if (v !== undefined && (slowest === null || v > row.case_ns[slowest])) slowest = n;
    }
    for (const n of names) {
      const v = row.case_ns[n];
      tr.append(
        el("td", v === undefined ? "-" : (v / 1e6).toFixed(2), n === slowest ? "n slowest" : "n")
      );
    }
    body.append(tr);
  }
}

// 束 (同じランナーで一度に測った記録の集合) の説明。同じ CPU モデルでも VM ごとに
// 速さが 2 割ほど違うので、順位は同じジョブで測った記録どうしでだけ比べる。
function renderBatch(combo) {
  const note = document.getElementById("batch-meta");
  note.replaceChildren();
  if (!DATA.batched) return;
  if (combo && combo.batch) {
    const span = el(
      "span",
      "この表は同じランナーで一度に測った記録です (" + stamp(combo.batch_time) + " UTC)"
    );
    span.title =
      "束 " + combo.batch + "。同じ CPU モデルでも VM ごとに速さが違うので、" +
      "順位は同じジョブで測った記録どうしでだけ比べます";
    note.append(span);
  } else {
    note.append(
      el(
        "span",
        "別々のランナーで測った記録が混ざっていて、行どうしを比べられません。次の計測で束になります"
      )
    );
  }
}

// 記録が無い提出。行ごと落とすと、まだそのランナーが当たっていないだけなのか、
// 提出が無いのかを見分けられない。行は残して値だけ空にする。
function missingLine(name) {
  const tr = el("tr", null, "missing");
  for (const column of shown()) {
    if (column.id === "submission") {
      tr.append(nameCell(name, "mono dim name", fallbackChip(name)));
    } else if (column.id === "status") {
      tr.append(el("td", "未計測", "dim"));
    } else {
      tr.append(el("td", "-", column.text ? "dim" : "n dim"));
    }
  }
  return tr;
}

// 判定サイトのテストデータでない問題の注意書き。自作なら作るファイルへ飛べる。
function renderNote() {
  if (!DATA.note) return;
  const p = el("p", DATA.note, DATA.caution ? "notice warn" : "notice");
  const files = [
    ["ジェネレータ", DATA.generator],
    ["参照実装", DATA.reference],
  ];
  let first = true;
  for (const [label, rel] of files) {
    if (!rel || !DATA.repo || !DATA.judge_sha) continue;
    p.append(first ? " " : " / ");
    first = false;
    const a = el("a", label);
    a.href = DATA.repo + "/blob/" + DATA.judge_sha + "/" + rel;
    p.append(a);
  }
  document.getElementById("meta").after(p);
}

async function main() {
  DATA = await (await fetch(document.body.dataset.src)).json();
  const heading = document.getElementById("title");
  heading.textContent = DATA.title || DATA.id;
  renderMath(heading);
  document.getElementById("sub").textContent = DATA.id;
  const meta = [
    el("span", "取得元 " + (DATA.source_label || DATA.source)),
    el("span", "比較 " + DATA.compare),
    el("span", "制限 " + DATA.tle_sec + " 秒 / " + DATA.mle_mb + " MB"),
    el("span", "ケース " + DATA.case_count),
    el("span", "提出 " + DATA.submissions.length),
  ];
  if (DATA.url) {
    const original = el("span");
    const a = el("a", "原題");
    a.href = DATA.url;
    original.append(a);
    meta.push(original);
  }
  // 問題のディレクトリ (problem.toml、ハーネス、提出) を GitHub で見る。
  if (DATA.repo) {
    const directory = el("span");
    const a = el("a", "ディレクトリ");
    a.href = DATA.repo + "/tree/" + (DATA.judge_sha || "main") + "/" + DATA.dir;
    a.title = "GitHub の " + DATA.dir;
    directory.append(a);
    meta.push(directory);
  }
  document.getElementById("meta").replaceChildren(...meta);
  renderNote();

  if (DATA.combos.length === 0) {
    document.getElementById("wrap").replaceChildren(
      el("p", "まだ記録がありません。", "empty")
    );
    document.getElementById("controls").style.display = "none";
    document.getElementById("columns").style.display = "none";
    return;
  }

  const envSelect = document.getElementById("env");
  const modelSelect = document.getElementById("model");
  fill(envSelect, envs());
  envSelect.value = DATA.combos[0].env;
  fillModels(modelSelect, envSelect.value);
  modelSelect.value = defaultModel(envSelect.value);

  envSelect.addEventListener("change", () => {
    // 環境を変えても、同じ CPU モデルがあれば選び直さない。無ければ既定に戻す。
    const before = modelSelect.value;
    fillModels(modelSelect, envSelect.value);
    modelSelect.value = modelsOf(envSelect.value).includes(before)
      ? before
      : defaultModel(envSelect.value);
    render();
  });
  modelSelect.addEventListener("change", () => {
    rememberModel(modelSelect.value);
    render();
  });
  renderPicker();
  renderHead();
  render();
}

main().catch((e) => {
  document.getElementById("sub").textContent = "読み込みに失敗しました: " + e;
});
