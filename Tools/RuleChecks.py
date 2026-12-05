#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""GunfireLike 規約チェック（M22。CodeMetrics.py から呼ぶ）。第7版。

コード指標（規約02の13節）に加えて、規約01〜03の、機械で検出できる範囲を検査する。
ソースは変更しない。結果は、rules.csv と、CodeMetrics_Report.md の10章・11章へ出す。

検査の一覧（RULES を参照）:
  F: 整形（タブ・180文字・連続した空行）
  B: `{}` の省略（規約02の4節）
  C: 条件・繰り返し・caseの先頭コメント（規約02の9節）
  I: include（並び・見出し・標準とWindowsの用途コメント・相対パス）（規約02の3節）
  H: Getter・Setterのcpp定義、Header内の複数文の関数（規約02の8節）
  T: コメントの内容（仮値・既存維持・工程名・将来予定・規約外の例外の主張）（規約02の9節）
  N: 命名（規約03）
  U: 使用箇所のない可能性（全ファイルの識別子の出現数による）
  D: 依存の向き（includeによる）。Sceneの遷移先のincludeは、許可する（M24の案A）。`#ifdef _DEBUG` の中のDebugのincludeは、D2から除く（規約02の10節）。

重要度: error＝規約の明文の違反の検出、warn＝目安（要確認）、info＝判断の材料。
簡易的な字句解析のため、結果は目安。限界は、レポートの11章に記す。
"""

import csv
import re
from collections import Counter, defaultdict
from pathlib import Path

RULES = {
    "F1": ("error", "タブ文字がある", "規約02の2節"),
    "F2": ("error", "1行が180文字を超える", "規約02の2節"),
    "F3": ("error", "関数の中に、連続した空行（2行以上）がある", "規約02の7節"),
    "B1": ("error", "本体が1文で1行に収まる条件・繰り返しに、{}を付けている", "規約02の4節"),
    "C1": ("error", "条件・繰り返しの直前に、コメントがない", "規約02の9節"),
    "C2": ("warn", "case・defaultの直前に、コメントがない", "規約02の9節"),
    "I1": ("error", "includeの並びが、規約の順でない", "規約02の3節"),
    "I2": ("error", "includeグループの見出しコメントがない", "規約02の3節"),
    "I3": ("error", "C++標準・Windows Headerの、用途コメントがない", "規約02の3節・9節"),
    "I4": ("warn", "対応Header以外の、相対パスのinclude", "規約02の3節"),
    "H1": ("warn", "Getter・Setterに近い1文の関数を、cppに定義している", "規約02の8節"),
    "H2": ("warn", "Header内の関数に、制御構造または複数文がある", "規約02の8節"),
    "T1": ("error", "暫定のコメント（仮値・調整する値・調整対象など）", "規約02の9節（2026-12-04に検査語を拡張）"),
    "T2": ("error", "既存維持・互換性のための維持を書くコメント", "規約02の9節（2026-12-03）"),
    "T3": ("warn", "今回は行わない・新しい処理は追加しない旨の宣言のコメント", "規約02の9節（2026-12-03）"),
    "T4": ("error", "経緯・作成過程のコメント", "規約02の9節（2026-12-03）"),
    "T5": ("warn", "工程名・タスクIDらしい記述のコメント", "規約02の9節（2026-12-03）"),
    "T6": ("warn", "将来の予定のコメント", "規約02の9節（2026-12-03）"),
    "T7": ("error", "13.10の範囲外で、例外を主張するコメント", "規約02の13.10"),
    "T8": ("warn", "別プロジェクトの具体物・メートルの断定のコメント", "規約02の9節"),
    "N1": ("error", "列挙型名が、アッパースネークケースでない", "規約03の2節"),
    "N2": ("error", "列挙子が、e_ + アッパースネークケースでない", "規約03の2節"),
    "N3": ("error", "構造体名がアッパースネークケースでない／クラス名がアッパーキャメルケースでない", "規約03の2節"),
    "N4": ("error", "メンバー変数・フィールドの名前が、規約と合わない", "規約03の2節"),
    "N5": ("error", "関数・メソッド名が、アッパーキャメルケースでない", "規約03の2節"),
    "N6": ("error", "名前付きnamespaceが、アッパースネークケースでない", "規約03の2節"),
    "N7": ("error", "namespace内の定数に、ns_ がない（または形が違う）", "規約03の2節"),
    "N8": ("warn", "略語（規約03の3節の一覧）が、大文字で維持されていない", "規約03の3節"),
    "N9": ("warn", "関数の引数名が、ローワーキャメルケースでない", "規約03の2節"),
    "U1": ("warn", "使用箇所のない可能性（要確認。全検索で確かめる）", "規約02の13.4"),
    "D1": ("error", "依存の向きが逆（下位から上位へのinclude。Sceneの遷移先のincludeを除く）", "06の依存関係"),
    "D2": ("info", "Scene配下から、Debugへの依存（`#ifdef _DEBUG` の外）", "規約02の10節"),
}

# 略語（規約03の3節の一覧。2026-12-04に SE・DSV・RTV・AABB を加えた）。単語として、全て大文字で書く。
ABBREVIATIONS = {"UV", "UI", "HP", "GPU", "CPU", "FPS", "ID", "FOV", "OBJ", "SRV", "DSV", "RTV", "BGM", "HUD", "SE", "AABB"}
# 外部が決める関数名・予約語のような名前（命名の検査から除く）
EXTERNAL_FUNCTION_NAMES = {"main", "WinMain", "wWinMain", "WndProc", "DllMain", "static_assert", "decltype", "sizeof", "alignas"}
# 使用箇所の検査から除く名前
UNUSED_EXCLUDE = EXTERNAL_FUNCTION_NAMES
# 今のコードに呼出しがなくても、GameSceneで使う部品として残す、と判断した型（U1から除く）。
UNUSED_ACCEPTED = {"FreeCamera", "ShadowDepthViewer", "DEPTH_VIEW_CONSTANTS", "DEPTH_VIEW_PARAMS", "ShadowModel", "StaticModelLoader",
                   "ShadowLight", "SHADOW_LIGHT_SETTINGS", "ShadowPass", "PrimitiveMeshFactory"}
# 使う予定のために残す機能のファイル名（拡張子なし）。ここにあるファイルの関数は、U1から除く。
UNUSED_ACCEPTED_STEMS = {"FreeCamera", "ShadowDepthViewer", "PrimitiveMeshFactory", "ShadowLitPipeline", "ShadowModel", "ShadowLight",
                         "ShadowPass", "ShadowMap", "StaticModelLoader"}
# 基盤の部品として残す、と判断した関数の名前（U1から除く）。衝突・時間・入力のAPI。
UNUSED_ACCEPTED_FUNCTIONS = {"IntersectAABBAABB", "UpdateAABB", "OverlapSphere", "GetTotalTime", "GetFrameRate", "SetTimeScale",
                             "ConsumeMouseWheelDelta"}
# 名前付きnamespaceの検査から除く、外部のnamespace
EXTERNAL_NAMESPACES = {"std", "DirectX", "Microsoft", "Assimp"}
# 別プロジェクトの具体物（T8）
PROJECT_WORDS = ["ジオラマ", "デスクライト", "メートル"]
# Windows Header（規約02の3節の「Windows」の群）。wincodec.h・wrl/client.h は、外部ライブラリとして扱う。
WINDOWS_HEADERS = {"windows.h", "windowsx.h", "shellapi.h", "mmsystem.h", "objbase.h", "combaseapi.h", "imm.h", "shlobj.h", "dwmapi.h",
                   "timeapi.h"}
# includeの検査から除くファイル（プリコンパイル済みHeader）
PCH_FILES = {"pch.h", "pch.cpp"}
# 工程名らしい語から除く、技術用語（HP0・RT0・UV10など）
TECHNICAL_TOKENS = {"HP", "RT", "UV", "PS", "VS", "SM", "VK", "XM", "IA", "OM", "RS", "CS", "GS", "DS", "HS", "BC", "SE", "UI", "X", "Y", "Z",
                    "W", "U", "V", "T"}

PROCESS_ID = re.compile(r"(?<![A-Za-z0-9_])(?![FfVv]\d)([A-Z]{1,2})\d{1,3}[a-z]?(?:-\d{1,3}[a-z]?)*(?![A-Za-z0-9_])")
COMMENT_PATTERNS = [
    ("T1", re.compile(r"仮値|未確定|暫定|後で調整|調整する値|調整対象|調整予定|確認して調整|プレイ確認後")),
    ("T2", re.compile(r"既存[^。、]{0,16}維持|既存[^。、]{0,8}(?:どおり|のまま|方式|設定|順序|処理順)|互換性のため|公開名[^。]*維持")),
    ("T3", re.compile(r"今回は[^。]{0,20}(?:行わない|しない|含めない)|(?:新しい|追加の)[^。]{0,16}(?:追加しない|行わない)"
                      r"|(?:機能|修正|変更)[^。]{0,8}混ぜない")),
    ("T4", re.compile(r"採用経緯|経緯は未確認|復元元|前回(?:の)?(?:変更|修正|実装)|撤回|復旧後|[A-Z]\d\w*適用前|適用前の実装"
                      r"|(?:以前|従来)の[^。、]{0,12}(?:へ|に)戻す|元の(?:実装|処理|コード)[^。、]{0,8}(?:へ|に)戻す|取り消す|誤置換")),
    ("T5", PROCESS_ID),
    ("T6", re.compile(r"将来|今後|別に扱う|別工程|予定")),
    ("T7", re.compile(r"例外とする|の例外[：:]|例外にする|13\.\d+の例外")),
    ("T8", re.compile("|".join(PROJECT_WORDS))),
]
CONTROL_LINE = re.compile(r"^\s*(?:\}\s*)?(else\s+if|if|for|while|switch|do|else)\b")
CASE_LINE = re.compile(r"^\s*(?:case\b[^:]*|default)\s*:")
INCLUDE_LINE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]\s*(//.*)?$')
HEADING_LINE = re.compile(r"^\s*//=+.*インクルード.*=+")
# `#ifdef _DEBUG` の開始と、その終わり（`#endif`・`#else`・`#elif`）。規約02の10節により、入れ子にしない。
DEBUG_BLOCK_START = re.compile(r"^\s*#\s*(?:ifdef\s+_DEBUG\b|if\s+defined\s*\(\s*_DEBUG\s*\)|if\s+defined\s+_DEBUG\b)")
DEBUG_BLOCK_END = re.compile(r"^\s*#\s*(?:endif|else|elif)\b")
# includeの行から、includeするファイルの名前を取り出す（U1で、Headerが他のファイルから読まれているかを調べる）。
INCLUDE_NAME = re.compile(r'#\s*include\s*[<"]([^>"]+)[>"]')
UPPER_SNAKE = re.compile(r"^[A-Z][A-Z0-9]*(?:_[A-Z0-9]+)*$")
UPPER_CAMEL = re.compile(r"^[A-Z][A-Za-z0-9]*$")
SEGMENT = re.compile(r"[A-Z]+(?![a-z])|[A-Z]?[a-z]+|\d+")
# Getter・Setterに近い1文（値を返す／値を代入するだけ。計算・大小の比較・関数の呼出しを含まない）
SIMPLE_VALUE = r"!?[\w.]+(?:->\w+)*(?:\(\))?"
GETTER_BODY = re.compile(rf"^return\s+{SIMPLE_VALUE}(?:\s*(?:&&|\|\||==|!=)\s*{SIMPLE_VALUE})*;$")
SETTER_BODY = re.compile(rf"^[\w.]+(?:->\w+)*\s*=\s*{SIMPLE_VALUE};$")


def snippet(text, limit=60):
    """検出した行の、目印にする文字列（行番号が変わっても同じになる）。"""
    return re.sub(r"\s+", " ", text.strip())[:limit]


def extract_comments(raw):
    """コメントを、(行番号（1始まり）, 本文) の一覧で返す。文字列の中の // は、無視する。"""
    result = []
    i, n, line = 0, len(raw), 1
    while i < n:
        c = raw[i]
        nxt = raw[i + 1] if i + 1 < n else ""
        if c == "\n":
            line += 1
            i += 1
        elif c == "/" and nxt == "/":
            j = raw.find("\n", i)
            j = n if j < 0 else j
            result.append((line, raw[i + 2:j]))
            i = j
        elif c == "/" and nxt == "*":
            j = raw.find("*/", i + 2)
            j = n if j < 0 else j
            block = raw[i + 2:j]
            for k, text in enumerate(block.split("\n")):
                result.append((line + k, text))
            line += block.count("\n")
            i = j + 2
        elif c in "\"'":
            i += 1
            while i < n and raw[i] != c and raw[i] != "\n":
                if raw[i] == "\\":
                    i += 1
                i += 1
            i += 1
        else:
            i += 1
    return result


def is_comment_only(raw_line, code_line):
    """コメントだけの行か（コードが空で、プリプロセッサ行でもない）。"""
    return bool(raw_line.strip()) and not code_line.strip() and not raw_line.lstrip().startswith("#")


def previous_nonblank(raw_lines, index):
    """index行より前の、空でない最初の行の番号（なければ-1）。"""
    k = index - 1
    while k >= 0 and not raw_lines[k].strip():
        k -= 1
    return k


def add(results, rule, file, line, name, detail=""):
    results.append({"rule": rule, "severity": RULES[rule][0], "file": file, "line": line, "name": name, "detail": detail})


def check_format(rel, raw_lines, code_lines, functions, results, line_limit):
    """F1・F2・F3: タブ・行の長さ・関数内の連続した空行。"""
    for number, text in enumerate(raw_lines, start=1):
        if "\t" in text:
            add(results, "F1", rel, number, snippet(text))
        if len(text) > line_limit:
            add(results, "F2", rel, number, snippet(text), f"{len(text)}文字")
    for function in functions:
        first, last = function["line"], function["end_line"]
        blank_run = 0
        for number in range(first + 1, last):
            if number - 1 < len(raw_lines) and not raw_lines[number - 1].strip():
                blank_run += 1
                if blank_run == 2:
                    add(results, "F3", rel, number, function["name"])
            else:
                blank_run = 0


def find_close(code, open_index):
    depth = 0
    for k in range(open_index, len(code)):
        if code[k] == "{":
            depth += 1
        elif code[k] == "}":
            depth -= 1
            if depth == 0:
                return k
    return -1


def check_braces(rel, code_lines, results, line_limit):
    """B1: if・for・whileの本体が1文で、1行に収まる場合に、{}を付けている箇所。elseを伴うもの（間にコメントがあっても）は除く。"""
    code = "\n".join(code_lines)
    offsets, total = [], 0
    for text in code_lines:
        offsets.append(total)
        total += len(text) + 1
    for index, text in enumerate(code_lines):
        match = re.match(r"^(\s*)(if|for|while)\b", text)
        if not match or not text.rstrip().endswith("{") or text.count("(") != text.count(")"):
            continue
        open_index = offsets[index] + len(text.rstrip()) - 1
        close_index = find_close(code, open_index)
        if close_index < 0:
            continue
        body = code[open_index + 1:close_index]
        if "{" in body or body.count(";") != 1 or not body.strip().endswith(";"):
            continue
        if re.match(r"\s*else\b", code[close_index + 1:]):
            continue  # コメントは、空白になっている。elseまでの距離に、制限はない。
        one_line = len(text.rstrip()[:-1].rstrip()) + len(re.sub(r"\s+", " ", body.strip()))
        if one_line <= line_limit:
            add(results, "B1", rel, index + 1, snippet(text))


def check_control_comments(rel, raw_lines, code_lines, results):
    """C1・C2: 条件・繰り返し・switch・case・defaultの直前の行が、コメントか。"""
    for index, text in enumerate(code_lines):
        control = CONTROL_LINE.match(text)
        is_case = CASE_LINE.match(text)
        if not control and not is_case:
            continue
        if control and control.group(1) == "while" and text.rstrip().endswith(";"):
            continue  # do-whileの末尾の while(...); は、対象にしない。
        before = previous_nonblank(raw_lines, index)
        if before >= 0 and is_comment_only(raw_lines[before], code_lines[before]):
            continue
        if is_case and before >= 0 and CASE_LINE.match(code_lines[before]):
            continue  # 同じ処理を共有する複数のラベルは、まとめて説明できる。
        add(results, "C2" if is_case else "C1", rel, index + 1, snippet(text))


def classify_include(kind, name, rel):
    """includeの順位（規約02の3節）: 2=Windows、3=C++標準、4=外部、5=Debug、6=Framework、7=Scene、0=相対パス等。"""
    if kind == "<":
        if name in WINDOWS_HEADERS:
            return 2
        return 3 if "." not in name else 4
    if name.startswith("Debug/"):
        return 5
    if name.startswith("Framework/"):
        return 6
    if name.startswith("Scene/"):
        return 7
    if "/" not in name and "." in name and not name.startswith("."):
        return 4 if not re.match(r"^[A-Z]", name) else 0
    if name.startswith("../") or name.startswith("./"):
        return 0
    return 4


def check_includes(rel, raw_lines, results):
    """I1〜I4: includeの並び・見出し・用途コメント・相対パス。cppの最初のincludeが `../H/` の場合は、対応Headerとして扱う。"""
    if Path(rel).name in PCH_FILES:
        return
    includes = []
    for index, text in enumerate(raw_lines):
        match = INCLUDE_LINE.match(text)
        if match:
            includes.append((index, match.group(1), match.group(2), match.group(3) or ""))
    previous_rank, previous_group = 0, 0
    is_cpp = rel.lower().endswith(".cpp")
    for position, (index, kind, name, trailing) in enumerate(includes):
        rank = classify_include(kind, name, rel)
        if is_cpp and position == 0 and kind == '"' and name.startswith("../H/"):
            previous_rank = 1
            continue
        if rank == 0:
            add(results, "I4", rel, index + 1, name)
            continue
        if rank < previous_rank:
            add(results, "I1", rel, index + 1, name, f"順位{rank}が、順位{previous_rank}の後にある")
        before = previous_nonblank(raw_lines, index)
        before_text = raw_lines[before] if before >= 0 else ""
        if rank != previous_group and not HEADING_LINE.match(before_text):
            add(results, "I2", rel, index + 1, name)
        if rank in (2, 3):
            has_trailing = len(trailing.replace("//", "").strip()) >= 6
            has_before = before >= 0 and before_text.strip().startswith("//") and not HEADING_LINE.match(before_text)
            if not has_trailing and not has_before:
                add(results, "I3", rel, index + 1, name)
        previous_rank = max(previous_rank, rank)
        previous_group = rank


def check_headers(rel, functions, code, results):
    """H1・H2: cppのGetter・Setterに近い関数と、Header内の複数文・制御構造のある関数。"""
    is_header = rel.lower().endswith((".h", ".hpp"))
    control = re.compile(r"\b(if|for|while|switch|do)\b")
    for function in functions:
        body = function["body"].strip()
        if not is_header and "::" in function["name"]:
            parts = function["name"].split("::")
            if parts[-1].startswith("~") or parts[-1] == parts[-2] or control.search(body) or body.count(";") != 1:
                continue
            if GETTER_BODY.match(body) or SETTER_BODY.match(body):
                add(results, "H1", rel, function["line"], function["name"])
        elif is_header and function["in_class"] and not re.search(r"\btemplate\s*<", code):
            if control.search(body) or body.count(";") > 1:
                add(results, "H2", rel, function["line"], function["name"])


def process_id_found(text):
    """工程名らしい語（技術用語を除く）があるか。"""
    return any(match.group(1) not in TECHNICAL_TOKENS for match in PROCESS_ID.finditer(text))


def check_comments(rel, raw, in_exception_paths, results):
    """T1〜T8: コメントの内容。"""
    for number, text in extract_comments(raw):
        for rule, pattern in COMMENT_PATTERNS:
            if not pattern.search(text):
                continue
            if rule == "T5" and not process_id_found(text):
                continue
            if rule == "T7" and in_exception_paths and "13.10" in text:
                continue
            add(results, rule, rel, number, snippet(text, 50))


def abbreviation_problem(identifier):
    """識別子の中の、小文字を含む略語の語（例: Ui・uv）を返す。なければ空。"""
    for part in identifier.split("_"):
        for segment in SEGMENT.findall(part):
            if segment.upper() in ABBREVIATIONS and segment != segment.upper():
                return segment
    return ""


def check_naming(rel, functions, decls, results):
    """N1〜N9: 規約03の命名。宣言された名前だけを検査する（ローカル変数は、対象外）。"""
    for enum in decls["enums"]:
        if not UPPER_SNAKE.match(enum["name"]):
            add(results, "N1", rel, enum["line"], enum["name"])
        for item in enum["enumerators"]:
            if not re.match(r"^e_[A-Z0-9]+(?:_[A-Z0-9]+)*$", item):
                add(results, "N2", rel, enum["line"], item, enum["name"])
            elif abbreviation_problem(item):
                add(results, "N8", rel, enum["line"], item)
    for cls in decls["classes"]:
        name, keyword = cls["name"], cls["keyword"]
        if name == "?":
            continue
        if keyword == "class" and not UPPER_CAMEL.match(name):
            add(results, "N3", rel, cls["line"], name, "クラス")
        if keyword in ("struct", "union") and not UPPER_SNAKE.match(name):
            add(results, "N3", rel, cls["line"], name, "構造体")
        if abbreviation_problem(name):
            add(results, "N8", rel, cls["line"], name)
    for member in decls["members"]:
        name = member["name"]
        if name.startswith("operator"):
            continue  # `operator=` などの宣言を、メンバー変数と取り違えた場合を除く。
        if member["keyword"] == "class":
            ok = bool(re.match(r"^m_[A-Z0-9]+(?:_[A-Z0-9]+)*$", name)) if member["is_const"] else bool(re.match(r"^m_[A-Za-z0-9]+$", name))
        elif member["is_const"]:
            ok = True
        else:
            ok = bool(re.match(r"^[A-Za-z][A-Za-z0-9]*$", name))
        if not ok:
            add(results, "N4", rel, member["line"], name, member["class"])
        elif abbreviation_problem(name):
            add(results, "N8", rel, member["line"], name)
    names = [(f["name"], f["line"]) for f in functions] + [(f["name"], f["line"]) for f in decls["function_decls"]]
    for full_name, line in names:
        short = full_name.split("::")[-1]
        if short in EXTERNAL_FUNCTION_NAMES or short.startswith("~") or short.startswith("operator") or not re.match(r"^\w+$", short):
            continue
        if not UPPER_CAMEL.match(short):
            add(results, "N5", rel, line, short)
        elif abbreviation_problem(short):
            add(results, "N8", rel, line, short)
    for space in decls["namespaces"]:
        if space["name"] not in EXTERNAL_NAMESPACES and not UPPER_SNAKE.match(space["name"]):
            add(results, "N6", rel, space["line"], space["name"])
    for constant in decls["constants"]:
        name = constant["name"]
        if constant["where"] == "namespace":
            if not re.match(r"^ns_[A-Z0-9]+(?:_[A-Z0-9]+)*$", name):
                add(results, "N7", rel, constant["line"], name, constant["space"])
        elif not UPPER_SNAKE.match(name):
            add(results, "N7", rel, constant["line"], name, "グローバル")
        if abbreviation_problem(name.replace("ns_", "", 1)):
            add(results, "N8", rel, constant["line"], name)
    for function in functions:
        for parameter in function["param_names"]:
            if "_" in parameter or parameter.startswith("m_"):
                add(results, "N9", rel, function["line"], parameter, function["name"])
            elif abbreviation_problem(parameter):
                add(results, "N8", rel, function["line"], parameter, function["name"])


def layer_of(rel, source):
    """ファイルの層。Framework・Debug・Scene/<名前>・main。"""
    prefix = source.rstrip("/") + "/"
    path = rel[len(prefix):] if rel.startswith(prefix) else rel
    parts = path.split("/")
    if parts[0] == "Scene" and len(parts) > 2:
        return "Scene/" + parts[1]
    return parts[0] if len(parts) > 1 else "main"


def is_scene_transition_include(rel, name, target):
    """Sceneの遷移先のincludeか。cppが、遷移先のSceneのHeader（`Scene/<名前>/H/<名前>.h`）をincludeする場合。
    `RequestSceneChange<T>()` がテンプレートで、呼出側が遷移先の完全な型を必要とするため、許可する（M24の案A）。"""
    return rel.lower().endswith(".cpp") and Path(name).stem == target.split("/")[-1]


def check_dependencies(rel, raw_lines, source, results):
    """D1・D2: includeによる、層をまたぐ依存。`#ifdef _DEBUG` の中の、Sceneから Debug へのincludeは、D2に数えない（規約02の10節）。"""
    mine = layer_of(rel, source)
    is_debug_block = False
    for index, text in enumerate(raw_lines):
        if DEBUG_BLOCK_START.match(text):
            is_debug_block = True
            continue
        if is_debug_block and DEBUG_BLOCK_END.match(text):
            is_debug_block = False
            continue
        match = INCLUDE_LINE.match(text)
        if not match or match.group(1) != '"':
            continue
        name = match.group(2)
        if name.startswith("Scene/"):
            parts = name.split("/")
            target = "Scene/" + parts[1] if len(parts) > 2 else "Scene"
        elif name.startswith("Framework/"):
            target = "Framework"
        elif name.startswith("Debug/"):
            target = "Debug"
        else:
            continue
        if mine == "Framework" and target != "Framework":
            add(results, "D1", rel, index + 1, name, f"{mine}→{target}")
        elif mine.startswith("Scene/") and target.startswith("Scene/") and mine != target and target != "Scene/Common":
            if not is_scene_transition_include(rel, name, target):
                add(results, "D1", rel, index + 1, name, f"{mine}→{target}")
        elif mine.startswith("Scene/") and target == "Debug" and not is_debug_block:
            add(results, "D2", rel, index + 1, name, f"{mine}→{target}")


def is_accepted_function(function, short):
    """残す判断をした機能（ファイル名・関数名で指定）の関数か。"""
    return Path(function["file"]).stem in UNUSED_ACCEPTED_STEMS or short in UNUSED_ACCEPTED_FUNCTIONS


def check_unused(function_rows, classes, tokens_by_file, includes_by_file):
    """U1: 全ファイルの識別子の出現数から、使用箇所のない可能性のある、クラス・構造体と関数を挙げる。
    function_rows: 関数の一覧。classes: クラス・構造体の一覧（keywordを持つ）。tokens_by_file: ファイルごとの識別子の出現数。
    includes_by_file: ファイルごとの、includeしているファイルの名前（拡張子なし）の集合。"""
    results = []
    total = Counter()
    for counter in tokens_by_file.values():
        total.update(counter)

    # 他のファイルから、includeされているHeaderの名前を集める。自分のファイルからのincludeは、数えない。
    # includeの文字列とファイル名で、大文字小文字が違う場合（GameHUD.h と GameHud.h）があるため、小文字で比べる。
    included_stems = set()
    for rel, stems in includes_by_file.items():
        included_stems.update({name.lower() for name in stems} - {Path(rel).stem.lower()})

    for cls in classes:
        if cls["nested"] or cls["name"] == "?" or not cls["file"].lower().endswith((".h", ".hpp")) or cls["name"] in UNUSED_ACCEPTED:
            continue
        stem = Path(cls["file"]).stem
        outside = sum(counter[cls["name"]] for rel, counter in tokens_by_file.items() if Path(rel).stem != stem)
        if outside > 0:
            continue

        # 構造体が、同じ名前のファイルの中で、定義の他にも使われ、そのHeaderが他のファイルからincludeされている場合は、親の型の部品として使われていると見なす。
        inside = sum(counter[cls["name"]] for rel, counter in tokens_by_file.items() if Path(rel).stem == stem)
        if cls.get("keyword") == "struct" and inside >= 2 and stem.lower() in included_stems:
            continue
        add(results, "U1", cls["file"], cls["line"], cls["name"], "他のファイルに、名前の出現がない")
    for function in function_rows:
        full_name = function["name"]
        short = full_name.split("::")[-1]
        parts = full_name.split("::")
        if (short in UNUSED_EXCLUDE or short.startswith("~") or short.startswith("operator") or not re.match(r"^\w+$", short)
                or (len(parts) > 1 and parts[-1] == parts[-2]) or is_accepted_function(function, short)):
            continue
        limit = 2 if "::" in full_name else 1
        if total[short] <= limit:
            add(results, "U1", function["file"], function["line"], full_name, f"全体の出現数 {total[short]}")
    return results


def run_rule_checks(files, functions, classes, decls_by_file, line_limit, exception_paths, source, is_exception):
    """全ファイルを検査し、結果の一覧を返す。"""
    results = []
    functions_by_file = defaultdict(list)
    for function in functions:
        functions_by_file[function["file"]].append(function)
    tokens_by_file = {}
    includes_by_file = {}
    for file_info in files:
        rel = file_info["file"]
        decls = decls_by_file[rel]
        raw = decls["raw"]
        raw_lines = raw.replace("\r", "").split("\n")
        code_lines = decls["code_lines"]
        mine = functions_by_file.get(rel, [])
        tokens_by_file[rel] = Counter(re.findall(r"[A-Za-z_]\w*", "\n".join(code_lines)))
        includes_by_file[rel] = {Path(name).stem for name in INCLUDE_NAME.findall(raw)}
        check_format(rel, raw_lines, code_lines, mine, results, line_limit)
        check_braces(rel, code_lines, results, line_limit)
        check_control_comments(rel, raw_lines, code_lines, results)
        check_includes(rel, raw_lines, results)
        check_headers(rel, mine, "\n".join(code_lines), results)
        check_comments(rel, raw, is_exception(rel), results)
        check_naming(rel, mine, decls, results)
        check_dependencies(rel, raw_lines, source, results)

    # 指標用のクラスの一覧には、class・structの区別がないため、宣言の記録から、(ファイル, 名前, 行) で引いて足す。見つからない場合は、classとして扱う。
    keyword_by_class = {(rel, c["name"], c["line"]): c["keyword"] for rel, d in decls_by_file.items() for c in d["classes"]}
    unused_classes = [dict(c, nested=c.get("nested", False), keyword=keyword_by_class.get((c["file"], c["name"], c["line"]), "class")) for c in classes]
    results += check_unused(functions, unused_classes, tokens_by_file, includes_by_file)
    return results


def result_key(item):
    return (item["rule"], item["file"], item["name"])


def load_baseline(path):
    """以前の rules.csv を読み、(規則, ファイル, 名前) ごとの件数を返す。"""
    if not Path(path).is_file():
        raise SystemExit(f"基準のファイルが見つかりません: {path}\n先に、--baseline なしで実行し、できた rules.csv を、この名前でコピーしてください。")
    counts = Counter()
    with open(path, newline="", encoding="utf-8-sig") as handle:
        for row in csv.DictReader(handle):
            counts[(row["rule"], row["file"], row["name"])] += 1
    return counts


def split_new(results, baseline):
    """基準（以前の rules.csv）にない項目を、新規として返す。基準がなければ、全て新規。"""
    if baseline is None:
        return list(results)
    remaining = Counter(baseline)
    new_items = []
    for item in results:
        key = result_key(item)
        if remaining[key] > 0:
            remaining[key] -= 1
        else:
            new_items.append(item)
    return new_items


def write_rules_csv(path, results):
    fields = ["rule", "severity", "file", "line", "name", "detail"]
    with open(path, "w", newline="", encoding="utf-8-sig") as handle:
        writer = csv.DictWriter(handle, fieldnames=fields)
        writer.writeheader()
        writer.writerows(results)


def build_rule_report(results, new_items, has_baseline, file_count):
    """レポートの10章・11章（Markdown）を返す。"""
    by_rule = defaultdict(list)
    for item in results:
        by_rule[item["rule"]].append(item)
    new_counter = Counter(item["rule"] for item in new_items)
    rows = []
    for rule, (severity, title, reference) in RULES.items():
        count = len(by_rule.get(rule, []))
        rows.append(f"| {rule} | {severity} | {title} | {reference} | {count} | {new_counter[rule] if has_baseline else '-'} |")
    out = ["## 10. 規約チェック（形式・コメント・命名・include・依存）", "",
           f"対象ファイル {file_count} 個。全件は `rules.csv`。重要度: error＝規約の明文の検出、warn＝目安（要確認）、info＝判断の材料。",
           "「新規」は、`--baseline` で渡した以前の `rules.csv` にない件数（基準なしは「-」）。", "",
           "| 規則 | 重要度 | 内容 | 根拠 | 件数 | 新規 |", "|---|---|---|---|---|---|"] + rows + [""]
    for rule in RULES:
        items = by_rule.get(rule, [])
        if not items:
            continue
        per_file = Counter(item["file"] for item in items).most_common(5)
        out += [f"### {rule} {RULES[rule][1]}（{len(items)}件）", "",
                "上位のファイル: " + "、".join(f"`{name}` {count}件" for name, count in per_file), "",
                "| ファイル | 行 | 名前・該当の行 | 補足 |", "|---|---|---|---|"]
        for item in items[:12]:
            name = item["name"].replace("|", "\\|")
            out.append(f"| {item['file']} | {item['line']} | {name} | {item['detail']} |")
        out.append("")
    out += ["## 11. 規約チェックの限界", "",
            "- 字句解析による簡易的な検査。マクロ・特殊な書き方・テンプレートでは、取り違えることがある。",
            "- B1: 本体が1文（`;` が1つで、波括弧を含まない）で、1行（180文字）に収まり、elseを伴わない if・for・while を検出する。条件が複数行の場合は、対象外。",
            "- C1・C2: 直前の空でない行が、コメントだけの行かを見る。行末のコメントは、直前のコメントに数えない（規約02の9節の「直前」）。同じ処理を共有する連続したcaseは、1つの説明で足りる。",
            "- I1〜I4: 対応Header・Windows・C++標準・外部・Debug・Framework・Sceneの順位で比べる。`<名前>` で `.` を含まないものを標準、含むものを外部（Windows Headerの一覧を除く）と判断する。`wincodec.h`・`wrl/client.h` は、外部として扱う。外部ライブラリの用途コメントは、検査しない。cppの最初の `../H/` のincludeは、対応Headerとして扱う。`pch.h`・`pch.cpp` は、対象外。",
            "- H1: cppの、`クラス::関数` の形で、本体が `return 値;`（値は、メンバー・`==`・`!=`・論理積・論理和程度。計算・大小の比較・関数の呼出しを含まない）または `メンバー = 値;` の1文のものを挙げる。H2: Headerのクラス内の関数のうち、制御構造・2文以上のものを挙げる。テンプレートを含むHeaderは、除く。",
            "- T1〜T8: コメントの本文の、語句の一致。誤検出を含む。T1は、「仮値」「未確定」「暫定」「後で調整」「調整する値」「調整対象」「調整予定」「確認して調整」「プレイ確認後」に限る（2026-12-04に拡張。「調整画面」は、対象外）。T3は、「今回は〜しない」「新しい〜は追加しない」「機能・修正・変更を混ぜない」に限る（動作の契約の説明は、対象外）。T4は、採用経緯・復元元・撤回・前回の変更・工程名の適用前・以前や従来の実装へ戻す・元の実装や処理へ戻す、に限る（「初期状態へ戻す」「元の視線へ戻す」「前回との差分」は、動作の説明のため、対象外）。T5は、1〜2文字の英大文字と数字の語（F・VKなどの、技術用語を除く）を挙げる。T7は、13.10の範囲にあるファイルで、本文に13.10がある場合は、除く。",
            "- N1〜N9: 宣言された名前だけを検査する（型・列挙子・メンバー・関数・namespace・namespace内の定数・関数の引数）。ローカル変数は、対象外。`operator` の宣言は、除く。N8の略語の一覧は、規約03の3節の一覧と同じ（`RuleChecks.py` の `ABBREVIATIONS`。一覧を変えたときは、両方を更新する）。クラスの定数メンバーは、`constexpr`、または `static` かつ `const` のものを、定数と見なす。",
            "- U1: 全ファイルの識別子の出現数による。同じ名前の別の関数・変数があると、使用箇所を見逃す。名前が、コメントや文字列の中だけにある場合は、数えない。クラス・構造体は、他のファイルに名前がないものを挙げる（自分のファイルの中だけで使うものを含む）。ただし、構造体は、同じ名前のファイルの中で、定義の他にも使われ、そのHeaderが他のファイルからincludeされている場合（includeの名前は、大文字小文字を区別せず比べる）は、親の型の部品として使われていると見なし、挙げない。使う予定のために残すと判断した型と関数は、`RuleChecks.py` の `UNUSED_ACCEPTED`・`UNUSED_ACCEPTED_STEMS`・`UNUSED_ACCEPTED_FUNCTIONS` に載せ、挙げない。仮想関数のoverrideの呼出しは、基底クラスの宣言の出現で、使われているものと見なされる。結果は、全検索で確かめる。",
            "- D1・D2: `Framework`→`Debug`・`Scene` と、`Scene/<名前>` どうし（`Scene/Common` への依存を除く）を、D1（error）、`Scene/<名前>`→`Debug` を、D2（info）とする。ただし、cppが、遷移先のSceneのHeader（`Scene/<名前>/H/<名前>.h`。Headerの名前が、Sceneの名前と同じもの）をincludeする場合は、Sceneの遷移（`RequestSceneChange<T>()` が、テンプレートで、遷移先の完全な型を必要とする）のため、D1から除く（M24の案A）。`SceneManager.cpp` が、最初のSceneをincludeする場合も、同じ。`GameInputHelper.h` のように、Headerの名前が、Sceneの名前と違うものは、D1に残す（置き場所を直して、解消する。2026-12-04の決定）。`#ifdef _DEBUG` から、次の `#endif`・`#else`・`#elif` までの、Debugのincludeは、D2に数えない（規約02の10節。入れ子にしない前提）。層の判断は、includeの文字列による。", ""]
    return "\n".join(out)
