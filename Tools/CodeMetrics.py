#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""GunfireLike コード指標の測定（フェーズI1。M19で、パスによる例外の自動分類を追加。M22で、規約チェックを追加）。

C++のソース（.h / .cpp）を静的に読み、規約02の13節の基準に対する超過を一覧にする。
  - 関数: 本体の行数、ネストの深さ、引数の数
  - クラス・構造体: 本体の行数、メンバー変数の数
  - ファイル: 物理行数（500行上限）
  - 重複: 10行以上の同じ並び（識別子と数値の違いを無視）
さらに、M22で、規約01〜03の、機械で検出できる範囲（RuleChecks.py）を検査する。
  - 整形（タブ・180文字・連続した空行）、{}の省略、条件・繰り返しの先頭コメント
  - include（並び・見出し・標準とWindowsの用途コメント・相対パス）
  - Getter・Setterのcpp定義、Header内の複数文の関数
  - コメントの内容（仮値・既存維持・経緯・工程名・将来予定・規約外の例外の主張）
  - 命名（規約03）、使用箇所のない可能性、依存の向き
ソースは変更しない。出力は、CSV 5つとMarkdownのレポート1つ。

例外の自動分類（規約02の13.10。コード指標だけに適用する。規約チェックの規則には、適用しない）:
  - 基準を超えた項目のうち、例外のパスにあるものを「例外」、それ以外を「解消が必要」と分ける。
  - 既定の例外のパス: Source/main.cpp、Source/Debug/ 以下。末尾が / のパスは、フォルダー（以下の全て）。
  - 重複は、全ての場所が例外のパスにある場合だけ、例外とする（1か所でも例外でない場所があれば、解消が必要）。
  - エディター（別ソリューション）を測る時は、--source にエディターのソースのフォルダーを渡し、
    --exception でエディターの main.cpp とデバッグ用フォルダーを足す。

使い方（リポジトリーのルートで）:
  python Tools/CodeMetrics.py
  python Tools/CodeMetrics.py --root . --source Source --out Tools/CodeMetricsOutput
  python Tools/CodeMetrics.py --fail-on-violation   （解消が必要な超過があれば、終了コード2）
  python Tools/CodeMetrics.py --baseline Tools/CodeMetricsOutput/rules_baseline.csv --fail-on-rule
      （基準の rules.csv にない、重要度 error の規則違反があれば、終了コード3）
  python Tools/CodeMetrics.py --no-rule-checks   （規約チェックを行わない）

簡易的な字句解析で数えるため、結果は目安。数え方の限界は、レポートの末尾に記す。
"""

import argparse
import csv
import re
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import RuleChecks  # noqa: E402

# 規約02の13節の基準。引数で変更できる。
DEFAULTS = {
    "max_function_lines": 50,
    "max_nesting": 3,
    "max_parameters": 4,
    "max_class_lines": 400,
    "max_class_members": 15,
    "max_file_lines": 500,
    "duplicate_lines": 10,
    "max_line_length": 180,
}
# 規約02の13.10の例外のパス（リポジトリーのルートからの相対パス）。末尾が / のパスは、フォルダー。
DEFAULT_EXCEPTION_PATHS = ["Source/main.cpp", "Source/Debug/"]
SOURCE_SUFFIXES = {".h", ".hpp", ".cpp"}
DEFAULT_EXCLUDES = ["Imgui"]  # 外部ライブラリー（Dear ImGui）のフォルダー名
CONTROL_WORDS = re.compile(r"\b(if|for|while|switch|do)\b")
LAMBDA_HEAD = re.compile(r"\[[^\]]*\]\s*(\([^)]*\))?\s*(mutable\s*)?(noexcept\s*)?(->\s*[\w:<>,\s\*&]+)?\s*$")
NOT_FUNCTION_WORDS = {"if", "for", "while", "switch", "catch", "return", "sizeof", "decltype", "alignas", "static_assert"}
KEYWORDS = {
    "alignas", "auto", "bool", "break", "case", "catch", "char", "class", "const", "constexpr", "continue", "default",
    "delete", "do", "double", "else", "enum", "explicit", "extern", "false", "final", "float", "for", "friend", "if",
    "inline", "int", "long", "namespace", "new", "noexcept", "nullptr", "operator", "override", "private", "protected",
    "public", "return", "short", "signed", "sizeof", "static", "struct", "switch", "template", "this", "true",
    "try", "typedef", "typename", "union", "unsigned", "using", "virtual", "void", "volatile", "while",
}
NOT_DECLARATION_WORDS = ("using", "typedef", "friend", "static_assert", "class", "struct", "enum", "public", "private", "protected", "template")


def normalize_exception_paths(paths):
    """例外のパスを、/ 区切りへそろえる。フォルダーは、末尾の / で区別する。"""
    result = []
    for path in paths:
        text = path.replace("\\", "/").strip()
        while text.startswith("./"):
            text = text[2:]
        if text:
            result.append(text)
    return result


def is_exception_path(rel, exception_paths):
    """相対パスが、例外のパス（ファイルの完全一致、またはフォルダー以下）に当たるか。"""
    for path in exception_paths:
        if path.endswith("/"):
            if rel.startswith(path):
                return True
        elif rel == path:
            return True
    return False


def strip_source(text):
    """コメント・文字列・文字・プリプロセッサ行を空白にする。行の数と位置は保つ。"""
    out = []
    i, n = 0, len(text)
    line_start = True
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if line_start and c in " \t":
            out.append(c)
            i += 1
            continue
        if line_start and c == "#":
            # プリプロセッサ行（行末の\\で続く場合は、続きも含める）
            while i < n:
                if text[i] == "\n":
                    if i > 0 and text[i - 1] == "\\":
                        out.append("\n")
                        i += 1
                        continue
                    break
                out.append(" ")
                i += 1
            line_start = False
            continue
        line_start = False
        if c == "/" and nxt == "/":
            while i < n and text[i] != "\n":
                out.append(" ")
                i += 1
        elif c == "/" and nxt == "*":
            out.append("  ")
            i += 2
            while i < n and not (text[i] == "*" and i + 1 < n and text[i + 1] == "/"):
                out.append("\n" if text[i] == "\n" else " ")
                i += 1
            out.append("  ")
            i += 2
        elif c in "\"'":
            out.append(c)
            i += 1
            while i < n and text[i] != c and text[i] != "\n":
                if text[i] == "\\" and i + 1 < n:
                    out.append("  ")
                    i += 2
                    continue
                out.append(" ")
                i += 1
            if i < n and text[i] == c:
                out.append(c)
                i += 1
        else:
            out.append(c)
            if c == "\n":
                line_start = True
            i += 1
    return "".join(out)


def split_top_level(text):
    """最上位のカンマで分けた、各部分の文字列を返す。"""
    parts, depth, current = [], 0, ""
    for ch in text:
        if ch in "(<[{":
            depth += 1
        elif ch in ")>]}":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(current)
            current = ""
        else:
            current += ch
    parts.append(current)
    return parts


def split_parameters(param_text):
    """括弧の中身を、最上位のカンマで分け、引数の数を返す。(void)と空は0個。"""
    body = param_text.strip()
    if body in ("", "void"):
        return 0
    return len(split_top_level(body))


def parameter_names(param_text):
    """引数の名前の一覧（型だけで名前のない引数は除く）。"""
    body = param_text.strip()
    if body in ("", "void"):
        return []
    names = []
    for part in split_top_level(body):
        part = re.sub(r"\[[^\]]*\]", "", part.split("=")[0])
        identifiers = re.findall(r"[A-Za-z_]\w*", part)
        if len(identifiers) >= 2:
            names.append(identifiers[-1])
    return names


def parse_function_head(head):
    """関数の頭（{の直前の文）から、名前・引数の数・引数の文字列を取り出す。関数でなければNone。"""
    for match in re.finditer(r"([~\w:]+(?:<[^<>()]*>)?(?:::~?\w+)*|operator\s*\S+?)\s*\(", head):
        name = match.group(1)
        if name in NOT_FUNCTION_WORDS:
            continue
        depth = 0
        start = match.end()
        for k in range(start, len(head)):
            if head[k] == "(":
                depth += 1
            elif head[k] == ")":
                if depth == 0:
                    return name, split_parameters(head[start:k]), head[start:k]
                depth -= 1
        return None
    return None


def find_matching_brace(code, open_index):
    """open_indexの{に対応する}の位置を返す。見つからなければ-1。"""
    depth = 0
    for k in range(open_index, len(code)):
        if code[k] == "{":
            depth += 1
        elif code[k] == "}":
            depth -= 1
            if depth == 0:
                return k
    return -1


def count_code_lines(lines, first, last):
    """first〜last行（0始まり、両端を含む）のうち、空でない行の数。"""
    return sum(1 for k in range(first, last + 1) if lines[k].strip())


def statement_head(statement):
    """文のうち、初期化子（= や {）より前の部分。"""
    return re.sub(r"\{.*", "", statement.split("=")[0], flags=re.S)


def record_class_statement(decls, rel, scope, text, line):
    """クラス・構造体の直下の文から、メンバー変数と、関数の宣言を記録する（命名・未使用の検査用）。"""
    words = text.split()
    if not words or words[0] in NOT_DECLARATION_WORDS:
        return
    head = statement_head(text)
    plain_head = re.sub(r"<[^<>]*>", "", head)  # テンプレート引数の中の括弧（std::function<void()> など）を、関数の括弧と区別する。
    if "(" in plain_head:
        before = plain_head.split("(")[0]
        identifiers = re.findall(r"~?[A-Za-z_]\w*", before)
        if identifiers and "operator" not in before and identifiers[-1] != scope["name"]:
            decls["function_decls"].append({"file": rel, "name": identifiers[-1], "line": line})
        return
    identifiers = re.findall(r"[A-Za-z_]\w*", re.sub(r"\[[^\]]*\]", "", head))
    if len(identifiers) < 2:
        return
    is_const = "constexpr" in text or bool(re.search(r"\bstatic\b", text) and re.search(r"\bconst\b", text))
    decls["members"].append({"file": rel, "class": scope["name"], "keyword": scope["keyword"], "name": identifiers[-1],
                             "is_const": is_const, "line": line})


def record_namespace_statement(decls, rel, scope, text, line):
    """namespace直下・グローバルの、定数（constexpr・const）の宣言を記録する（命名の検査用）。"""
    words = text.split()
    if not words or words[0] in NOT_DECLARATION_WORDS or not re.search(r"\b(constexpr|const)\b", text):
        return
    head = statement_head(text)
    if "(" in head:
        return
    identifiers = re.findall(r"[A-Za-z_]\w*", re.sub(r"\[[^\]]*\]", "", head))
    if len(identifiers) < 2:
        return
    decls["constants"].append({"file": rel, "name": identifiers[-1], "line": line,
                               "where": "namespace" if scope else "global", "space": scope.get("name", "") if scope else ""})


def record_enum(decls, rel, head_one, body, line):
    """enumの名前と、列挙子を記録する（命名の検査用）。"""
    name_match = re.search(r"\benum\s+(?:class\s+|struct\s+)?(\w+)", head_one)
    items = []
    for part in body.split(","):
        item = re.match(r"\s*([A-Za-z_]\w*)", part)
        if item:
            items.append(item.group(1))
    decls["enums"].append({"file": rel, "name": name_match.group(1) if name_match else "?", "line": line, "enumerators": items})


def analyze_file(path, rel):
    """1ファイルを走査し、関数・クラス・ファイルの指標と、宣言の記録（規約チェック用）を返す。"""
    raw = path.read_text(encoding="utf-8-sig", errors="replace")
    physical_lines = raw.count("\n") + (0 if raw.endswith("\n") or raw == "" else 1)
    code = strip_source(raw)
    lines = code.split("\n")
    decls = {"raw": raw, "code_lines": lines, "enums": [], "namespaces": [], "constants": [], "members": [],
             "function_decls": [], "classes": []}
    line_of = []  # 文字位置→行番号（0始まり）
    for number, text in enumerate(lines):
        line_of.extend([number] * (len(text) + 1))
    functions, classes = [], []
    scopes = []  # {kind, level, open, name, head_start, members}
    head_start = 0
    function_info = None
    paren_depth = 0
    i = 0
    n = len(code)
    while i < n:
        c = code[i]
        if c == "(":
            paren_depth += 1
        elif c == ")":
            paren_depth = max(0, paren_depth - 1)
        elif c == ";" and paren_depth > 0:
            pass  # for文の括弧内の;は、文の区切りではない
        elif c == ";":
            scope = scopes[-1] if scopes else None
            line_number = line_of[min(i, len(line_of) - 1)] + 1
            if scope and scope["kind"] == "class":
                statement = re.sub(r"\b(public|private|protected)\s*:", "", code[head_start:i])
                stripped = re.sub(r"<[^<>]*>", "", statement)  # テンプレート引数内の括弧を除く
                first_word = (statement.split() or [""])[0]
                if (stripped.strip() and "(" not in stripped and first_word not in
                        ("using", "typedef", "friend", "static_assert", "class", "struct", "enum", "public", "private", "protected")):
                    scope["members"] += 1
                record_class_statement(decls, rel, scope, statement.strip(), line_number)
            elif not scopes or scope["kind"] == "namespace":
                record_namespace_statement(decls, rel, scope, code[head_start:i].strip(), line_number)
            head_start = i + 1
        elif c == "{":
            head = code[head_start:i]
            head_one = " ".join(head.split())
            scope = scopes[-1] if scopes else None
            in_function = any(s["kind"] in ("function", "block") for s in scopes)
            if in_function:
                parent_level = scope["level"]
                level = parent_level
                if CONTROL_WORDS.search(head_one) or re.search(r"\belse\b", head_one) or LAMBDA_HEAD.search(head_one):
                    level = parent_level + 1
                scopes.append({"kind": "block", "level": level, "open": i})
                function_info["max_level"] = max(function_info["max_level"], level)
                head_start = i + 1
            elif re.search(r"\bnamespace\b", head_one) or re.match(r'^extern\s+"', head_one):
                space_match = re.search(r"\bnamespace\s+(\w+)", head_one)
                scopes.append({"kind": "namespace", "open": i, "name": space_match.group(1) if space_match else ""})
                if space_match:
                    decls["namespaces"].append({"file": rel, "name": space_match.group(1), "line": line_of[i] + 1})
                head_start = i + 1
            elif re.search(r"\b(class|struct|union)\b", head_one) and "(" not in head_one and not re.search(r"\benum\b", head_one):
                name_match = re.search(r"\b(?:class|struct|union)\s+(?:\w+\s+)*?(\w+)\s*(?:final\s*)?(?::[^{]*)?$", head_one)
                keyword = re.search(r"\b(class|struct|union)\b", head_one).group(1)
                class_name = name_match.group(1) if name_match else "?"
                nested = any(s["kind"] == "class" for s in scopes)
                scopes.append({"kind": "class", "open": i, "name": class_name, "members": 0, "keyword": keyword, "nested": nested})
                decls["classes"].append({"file": rel, "name": class_name, "keyword": keyword, "line": line_of[i] + 1, "nested": nested})
                head_start = i + 1
            elif re.search(r"\benum\b", head_one):
                end = find_matching_brace(code, i)
                record_enum(decls, rel, head_one, code[i + 1:end] if end >= 0 else "", line_of[i] + 1)
                i = end if end >= 0 else n
                head_start = i + 1
            elif ("(" in re.sub(r"<[^<>]*>", "", head_one) and parse_function_head(head_one)
                  and not (re.search(r"\)\s*:", head_one) and re.search(r"\w\s*$", head_one))):
                # コンストラクターの初期化リスト内の m_b{2} は、本体ではないため、上の条件で除く。
                name, parameter_count, parameter_text = parse_function_head(head_one)
                function_info = {"name": name, "params": parameter_count, "max_level": 0, "open": i, "param_text": parameter_text,
                                 "in_class": bool(scope and scope["kind"] == "class")}
                scopes.append({"kind": "function", "level": 0, "open": i})
                head_start = i + 1
            else:
                # メンバー変数などの初期化子（float m_x{};）。中身を空白にして、文の続きとして扱う。
                end = find_matching_brace(code, i)
                if end < 0:
                    end = n - 1
                blanked = "".join("\n" if ch == "\n" else " " for ch in code[i + 1:end])
                code = code[:i + 1] + blanked + code[end:]
                i = end
        elif c == "}":
            if scopes:
                scope = scopes.pop()
                first_line, last_line = line_of[scope["open"]], line_of[min(i, len(line_of) - 1)]
                if scope["kind"] == "function":
                    body = (count_code_lines(lines, first_line + 1, last_line - 1) if last_line > first_line else 1)
                    functions.append({
                        "file": rel, "name": function_info["name"], "line": first_line + 1, "lines": body,
                        "nesting": function_info["max_level"], "params": function_info["params"],
                        "end_line": last_line + 1, "body": code[scope["open"] + 1:i], "in_class": function_info["in_class"],
                        "param_names": parameter_names(function_info["param_text"])})
                    function_info = None
                elif scope["kind"] == "class":
                    body = count_code_lines(lines, first_line + 1, last_line - 1) if last_line > first_line else 1
                    classes.append({"file": rel, "name": scope["name"], "line": first_line + 1, "lines": body,
                                    "members": scope["members"], "nested": scope["nested"]})
            head_start = i + 1
        i += 1
    return {"file": rel, "physical": physical_lines,
            "code": sum(1 for t in lines if t.strip())}, functions, classes, lines, decls


def normalize_for_duplicates(lines):
    """識別子と数値を記号へ置き換え、変数名・定数だけが違う並びを同じと見なす。"""
    result = []
    for number, text in enumerate(lines):
        stripped = text.strip()
        if not stripped or stripped in ("{", "}", "};"):
            continue
        normalized = re.sub(r"\b\d[\w.]*\b", "N", stripped)
        normalized = re.sub(r"\b[A-Za-z_]\w*\b", lambda m: m.group(0) if m.group(0) in KEYWORDS else "I", normalized)
        result.append((number + 1, re.sub(r"\s+", "", normalized)))
    return result


def find_duplicates(file_lines, window):
    """windowの行数以上の、同じ並びを探す。戻り値は、{位置の一覧, 行数}の一覧。"""
    sequences = {rel: normalize_for_duplicates(lines) for rel, lines in file_lines.items()}
    buckets = defaultdict(list)
    for rel, seq in sequences.items():
        for k in range(len(seq) - window + 1):
            chunk = tuple(item[1] for item in seq[k:k + window])
            if len(set(chunk)) >= 4:  # 同じ行ばかり（表の行など）の並びは除く
                buckets[chunk].append((rel, k))
    covered = defaultdict(set)
    groups = []
    for chunk, places in sorted(buckets.items(), key=lambda kv: (kv[1][0][0], kv[1][0][1])):
        if len(places) < 2:
            continue
        places = [p for p in places if p[1] not in covered[p[0]]]
        if len(places) < 2:
            continue
        base_rel, base_k = places[0]
        base = sequences[base_rel]
        length = window
        while all(k + length < len(sequences[r]) and base_k + length < len(base)
                  and sequences[r][k + length][1] == base[base_k + length][1] for r, k in places[1:]):
            length += 1
        spans = [(r, k) for r, k in places]
        overlapping = any(r1 == r2 and abs(k1 - k2) < length for a, (r1, k1) in enumerate(spans) for (r2, k2) in spans[a + 1:])
        for r, k in places:
            covered[r].update(range(k, k + length - window + 1))
        if overlapping:
            continue
        groups.append({"length": length, "places": [(r, sequences[r][k][0]) for r, k in spans]})
    return sorted(groups, key=lambda g: -g["length"])


def mark_exceptions(files, functions, classes, duplicates, exception_paths):
    """各項目に、例外のパスにあるか（is_exception: 1か0）を付ける。重複は、全ての場所が例外のパスの時だけ、例外。"""
    for item in files + functions + classes:
        item["is_exception"] = 1 if is_exception_path(item["file"], exception_paths) else 0
    for group in duplicates:
        group["is_exception"] = 1 if all(is_exception_path(rel, exception_paths) for rel, _ in group["places"]) else 0


def write_csv(path, rows, fields):
    with open(path, "w", newline="", encoding="utf-8-sig") as handle:
        writer = csv.DictWriter(handle, fieldnames=fields, extrasaction="ignore")
        writer.writeheader()
        writer.writerows(rows)


def table(rows, headers):
    if not rows:
        return "（なし）\n"
    lines = ["| " + " | ".join(headers) + " |", "|" + "---|" * len(headers)]
    lines += ["| " + " | ".join(str(v) for v in row) + " |" for row in rows]
    return "\n".join(lines) + "\n"


def collect_over_limit(limits, files, functions, classes, duplicates):
    """基準を超えた項目を、指標ごとに集める（超過の多い順）。"""
    return {
        "function": sorted([f for f in functions if f["lines"] > limits["max_function_lines"]], key=lambda f: -f["lines"]),
        "nesting": sorted([f for f in functions if f["nesting"] > limits["max_nesting"]], key=lambda f: -f["nesting"]),
        "parameter": sorted([f for f in functions if f["params"] > limits["max_parameters"]], key=lambda f: -f["params"]),
        "class": sorted([c for c in classes if c["lines"] > limits["max_class_lines"] or c["members"] > limits["max_class_members"]],
                        key=lambda c: -c["lines"]),
        "file": sorted([f for f in files if f["physical"] > limits["max_file_lines"]], key=lambda f: -f["physical"]),
        "duplicate": list(duplicates),
    }


def split_by_exception(items):
    """解消が必要な項目と、例外の項目に分ける。"""
    return [x for x in items if not x["is_exception"]], [x for x in items if x["is_exception"]]


def build_exception_rows(over):
    """例外の項目を、1つの表の行にする。"""
    rows = []
    for f in over["function"]:
        rows.append(("関数の行数", f["file"], f["name"], f"{f['lines']}行"))
    for f in over["nesting"]:
        rows.append(("ネストの深さ", f["file"], f["name"], f"{f['nesting']}段"))
    for f in over["parameter"]:
        rows.append(("引数の数", f["file"], f["name"], f"{f['params']}個"))
    for c in over["class"]:
        rows.append(("クラス・構造体", c["file"], c["name"], f"{c['lines']}行・{c['members']}個"))
    for f in over["file"]:
        rows.append(("ファイルの物理行数", f["file"], "", f"{f['physical']}行"))
    for g in over["duplicate"]:
        rows.append(("重複", "<br>".join(f"{r}:{n}" for r, n in g["places"]), "", f"{g['length']}行"))
    return rows


def build_report(limits, files, functions, classes, duplicates, exception_paths):
    over_all = collect_over_limit(limits, files, functions, classes, duplicates)
    must, exception = {}, {}
    for key, items in over_all.items():
        must[key], exception[key] = split_by_exception(items)
    out = ["# コード指標レポート（I1。M19で、例外の自動分類を追加。M22で、規約チェックを追加）", "",
           f"対象: ファイル {len(files)} 個、関数 {len(functions)} 個、クラス・構造体 {len(classes)} 個", "",
           "例外のパス（規約02の13.10）: " + "、".join(f"`{p}`" for p in exception_paths), "",
           "## 1. 基準を超えた件数", "",
           table([("関数の本体の行数", f"{limits['max_function_lines']}行", len(must["function"]), len(exception["function"])),
                  ("ネストの深さ", f"{limits['max_nesting']}段", len(must["nesting"]), len(exception["nesting"])),
                  ("関数の引数の数", f"{limits['max_parameters']}個", len(must["parameter"]), len(exception["parameter"])),
                  ("クラスの行数・メンバー数", f"{limits['max_class_lines']}行・{limits['max_class_members']}個",
                   len(must["class"]), len(exception["class"])),
                  ("ファイルの物理行数", f"{limits['max_file_lines']}行", len(must["file"]), len(exception["file"])),
                  ("重複（同じ並び）", f"{limits['duplicate_lines']}行以上", len(must["duplicate"]), len(exception["duplicate"]))],
                 ["項目", "基準", "解消が必要", "例外（パスで分類）"]), "",
           "「解消が必要」は、例外のパス以外の超過。以下の2〜7章は、「解消が必要」の項目だけを載せる。例外は、9章に載せる。", "",
           "## 2. 関数の本体の行数（上位30）", "",
           table([(f["file"], f["name"], f["line"], f["lines"]) for f in must["function"][:30]], ["ファイル", "関数", "行", "本体の行数"]), "",
           "## 3. ネストの深さ（上位30）", "",
           table([(f["file"], f["name"], f["line"], f["nesting"]) for f in must["nesting"][:30]], ["ファイル", "関数", "行", "深さ"]), "",
           "## 4. 引数の数（上位30）", "",
           table([(f["file"], f["name"], f["line"], f["params"]) for f in must["parameter"][:30]], ["ファイル", "関数", "行", "引数"]), "",
           "## 5. クラス・構造体", "",
           table([(c["file"], c["name"], c["line"], c["lines"], c["members"]) for c in must["class"][:30]],
                 ["ファイル", "名前", "行", "本体の行数", "メンバー数"]), "",
           "## 6. ファイルの物理行数", "",
           table([(f["file"], f["physical"], f["code"]) for f in must["file"]], ["ファイル", "物理行数", "コードの行数"]), "",
           "## 7. 重複（上位30）", ""]
    rows = [(g["length"], "<br>".join(f"{r}:{n}" for r, n in g["places"])) for g in must["duplicate"][:30]]
    out += [table(rows, ["行数", "場所（ファイル:開始行）"]), "",
            "## 8. 数え方の限界", "",
            "- 字句解析による簡易的な測定。マクロや特殊な書き方では、関数・クラスを取り違えることがある。",
            "- 関数の本体の行数は、{ と } を含む行を除き、コメントと空行を除いて数える。",
            "- ネストは、波括弧を持つ if・else・for・while・do・switch・Lambda を数える。波括弧のない制御文は数えない。",
            "- 引数は、最上位のカンマの数から求める。仮想関数のoverride・外部APIの形に合わせた宣言も含める。例外は、パスだけで分類し（規約02の13.10）、個別の例外はない。",
            "- メンバー数は、クラス直下の、括弧を含まない文を数える（static・定数メンバーを含む）。",
            "- 重複は、識別子と数値を無視して比較する。全ての場所が例外のパスにある重複だけを、例外とする。",
            "- 例外の分類は、パスだけで行う。例外にした項目の理由は、該当のコメントと、例外台帳に記す（規約02の13.10）。", "",
            "## 9. 例外（例外のパスにある超過）", "",
            table(build_exception_rows(exception), ["項目", "ファイル", "名前", "内容"]), ""]
    return "\n".join(out), must


def collect_files(source_root, excludes):
    found = []
    for path in sorted(source_root.rglob("*")):
        if path.suffix.lower() in SOURCE_SUFFIXES and not any(part in excludes for part in path.relative_to(source_root).parts):
            found.append(path)
    return found


def main():
    parser = argparse.ArgumentParser(description="GunfireLikeのコード指標と規約チェックを測定する。")
    parser.add_argument("--root", default=str(Path(__file__).resolve().parent.parent), help="リポジトリーのルート")
    parser.add_argument("--source", default="Source", help="ルートからのソースのフォルダー")
    parser.add_argument("--out", default="Tools/CodeMetricsOutput", help="ルートからの出力フォルダー")
    parser.add_argument("--exclude", nargs="*", default=DEFAULT_EXCLUDES, help="除外するフォルダー名")
    parser.add_argument("--exception", action="append", default=[],
                        help="例外のパスを足す（ルートからの相対パス。末尾が / ならフォルダー）。何回でも指定できる")
    parser.add_argument("--fail-on-violation", action="store_true", help="解消が必要な超過があれば、終了コード2で終える")
    parser.add_argument("--no-rule-checks", action="store_true", help="規約チェック（RuleChecks.py）を行わない")
    parser.add_argument("--baseline", default="", help="基準にする、以前の rules.csv のパス（これにない違反を、新規として数える）")
    parser.add_argument("--fail-on-rule", action="store_true",
                        help="重要度 error の規約違反（基準があれば、基準にないもの）があれば、終了コード3で終える")
    for key, value in DEFAULTS.items():
        parser.add_argument("--" + key.replace("_", "-"), type=int, default=value)
    args = parser.parse_args()
    limits = {key: getattr(args, key) for key in DEFAULTS}
    exception_paths = normalize_exception_paths(DEFAULT_EXCEPTION_PATHS + args.exception)
    root = Path(args.root)
    source_root = root / args.source
    if not source_root.is_dir():
        print(f"ソースのフォルダーが見つかりません: {source_root}", file=sys.stderr)
        return 1
    files, functions, classes, file_lines, decls_by_file = [], [], [], {}, {}
    for path in collect_files(source_root, set(args.exclude)):
        rel = path.relative_to(root).as_posix()
        file_info, file_functions, file_classes, lines, decls = analyze_file(path, rel)
        files.append(file_info)
        functions += file_functions
        classes += file_classes
        file_lines[rel] = lines
        decls_by_file[rel] = decls
    duplicates = find_duplicates(file_lines, limits["duplicate_lines"])
    mark_exceptions(files, functions, classes, duplicates, exception_paths)
    out_dir = root / args.out
    out_dir.mkdir(parents=True, exist_ok=True)
    write_csv(out_dir / "files.csv", files, ["file", "physical", "code", "is_exception"])
    write_csv(out_dir / "functions.csv", functions, ["file", "name", "line", "lines", "nesting", "params", "is_exception"])
    write_csv(out_dir / "classes.csv", classes, ["file", "name", "line", "lines", "members", "is_exception"])
    write_csv(out_dir / "duplicates.csv", [{"length": g["length"], "places": " | ".join(f"{r}:{n}" for r, n in g["places"]),
                                           "is_exception": g["is_exception"]} for g in duplicates],
              ["length", "places", "is_exception"])
    report, must = build_report(limits, files, functions, classes, duplicates, exception_paths)
    must_count = sum(len(items) for items in must.values())
    over_count = sum(len(items) for items in collect_over_limit(limits, files, functions, classes, duplicates).values())
    print(f"ファイル {len(files)} 個、関数 {len(functions)} 個、クラス {len(classes)} 個、重複 {len(duplicates)} 件")
    print(f"基準を超えた項目 {over_count} 件: 解消が必要 {must_count} 件、例外（パスで分類） {over_count - must_count} 件")
    new_error_count = 0
    if not args.no_rule_checks:
        results = RuleChecks.run_rule_checks(files, functions, classes, decls_by_file, limits["max_line_length"], exception_paths,
                                             args.source, lambda rel: is_exception_path(rel, exception_paths))
        baseline = RuleChecks.load_baseline(args.baseline) if args.baseline else None
        new_items = RuleChecks.split_new(results, baseline)
        RuleChecks.write_rules_csv(out_dir / "rules.csv", results)
        report += "\n" + RuleChecks.build_rule_report(results, new_items, baseline is not None, len(files))
        errors = [item for item in results if item["severity"] == "error"]
        new_error_count = sum(1 for item in new_items if item["severity"] == "error")
        print(f"規約チェック {len(results)} 件: error {len(errors)} 件（新規 {new_error_count if baseline is not None else '-'}）、"
              f"warn {sum(1 for r in results if r['severity'] == 'warn')} 件、info {sum(1 for r in results if r['severity'] == 'info')} 件")
    (out_dir / "CodeMetrics_Report.md").write_text(report, encoding="utf-8")
    print(f"出力: {out_dir}")
    if args.fail_on_violation and must_count > 0:
        return 2
    if args.fail_on_rule and new_error_count > 0:
        return 3
    return 0


if __name__ == "__main__":
    sys.exit(main())
