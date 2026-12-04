#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""rules.csv を、ファイルごと・工程（4ファイル以内）ごとにまとめる（M54。CodeMetrics.py とは独立）。

使い方（リポジトリのルートで）:
  python Tools/RuleFileSummary.py
  python Tools/RuleFileSummary.py --exclude texturelooader,titlescene

出力: Tools/CodeMetricsOutput/rules_by_file.md と rules_by_file.csv。
工程の単位: 同じフォルダーの、同じ名前（拡張子を除く。大文字・小文字を区別しない）の .h と .cpp を、1つの組にする。
組を、フォルダー順に、1工程あたり4ファイル以内になるまで詰める（規約01の2章。5ファイル以上は分ける）。
U1（使用箇所のない可能性）だけのファイルは、工程に入れない（最後に、全検索の結果を受けて、まとめて扱う）。
--exclude に、構造を変える工程（R1〜R7・M44・M51）で出力するファイルの名前（拡張子なし）を渡すと、それらを工程から除く。
"""

import argparse
import csv
from collections import Counter, defaultdict
from pathlib import Path, PurePosixPath

# 構造を変える工程で、先に出力するファイルの名前（拡張子なし。小文字）。段階2の完了後は、--exclude で、空にする。
DEFAULT_EXCLUDE = {
    "textureloader", "areatelegraph", "effectcontroller", "bosscontroller", "sessioneconomyflow", "renderstateset", "shadowpass",
    "basiccolorpipeline", "shadowlitpipeline", "titlescene", "resultscene", "gamescene", "skinnedmodelloader", "staticmodelloader",
    "skinnedanimationloader", "hudrenderer", "buttonmenuview", "gameinputhelper",
}
BATCH_SIZE = 4


def load_rows(path):
    with open(path, newline="", encoding="utf-8-sig") as handle:
        return list(csv.DictReader(handle))


def folder_of(file):
    """Source/ と、末尾の H・CPP の階層を除いた、フォルダー名（例: Framework/3D）。"""
    parts = PurePosixPath(file).parts
    folder = list(parts[:-1])
    if folder and folder[-1].upper() in ("H", "CPP"):
        folder = folder[:-1]
    if folder and folder[0] == "Source":
        folder = folder[1:]
    return "/".join(folder) if folder else "(root)"


def build(rows, exclude):
    per_file = defaultdict(Counter)
    for row in rows:
        per_file[row["file"]][row["rule"]] += 1
    units = defaultdict(list)
    for file in per_file:
        stem = PurePosixPath(file).stem.lower()
        units[(folder_of(file), stem)].append(file)
    work, excluded, u1_only = [], [], []
    for (folder, stem), files in sorted(units.items()):
        counts = Counter()
        for file in files:
            counts.update(per_file[file])
        non_u1 = sum(n for rule, n in counts.items() if rule != "U1")
        if stem in exclude:
            excluded.append((folder, stem, sorted(files), counts))
        elif non_u1 == 0:
            u1_only.append((folder, stem, sorted(files), counts))
        else:
            work.append((folder, stem, sorted(files), counts))
    batches, current, size, current_folder = [], [], 0, None
    for unit in work:
        folder, files = unit[0], unit[2]
        if current and (folder != current_folder or size + len(files) > BATCH_SIZE):
            batches.append(current)
            current, size = [], 0
        current.append(unit)
        size += len(files)
        current_folder = folder
    if current:
        batches.append(current)
    return per_file, batches, excluded, u1_only


def summarize(counts):
    return "、".join(f"{rule} {n}" for rule, n in sorted(counts.items()))


def write_outputs(rows, per_file, batches, excluded, u1_only, md_path, csv_path):
    total = Counter(row["rule"] for row in rows)
    severity = Counter(row["severity"] for row in rows)
    lines = ["# 規約チェックの、ファイル別の工程案（自動生成。`Tools/RuleFileSummary.py`）", "",
             f"全件: {len(rows)}（error {severity['error']}・warn {severity['warn']}・info {severity['info']}）。",
             f"工程（4ファイル以内）: {len(batches)} 個。構造を変える工程で出力するファイル（除外）: {len(excluded)} 組。"
             f"U1だけのファイル: {len(u1_only)} 組。", "",
             "## 1. 工程の一覧", "", "| 工程 | フォルダー | ファイル | 件数 | 内訳 |", "|---|---|---|---|---|"]
    for number, batch in enumerate(batches, start=1):
        files = "<br>".join(PurePosixPath(f).name for unit in batch for f in unit[2])
        counts = Counter()
        for unit in batch:
            counts.update(unit[3])
        count = sum(n for rule, n in counts.items() if rule != "U1")
        lines.append(f"| F{number:02d} | {batch[0][0]} | {files} | {count} | {summarize(counts)} |")
    lines += ["", "## 2. 構造を変える工程で出力するファイル（除外）", "", "| フォルダー | 名前 | ファイル | 件数 |", "|---|---|---|---|"]
    for folder, stem, files, counts in excluded:
        lines.append(f"| {folder} | {stem} | {'<br>'.join(PurePosixPath(f).name for f in files)} | {sum(counts.values())} |")
    lines += ["", "## 3. U1だけのファイル（工程に入れない）", "", "| フォルダー | 名前 | ファイル | U1 |", "|---|---|---|---|"]
    for folder, stem, files, counts in u1_only:
        lines.append(f"| {folder} | {stem} | {'<br>'.join(PurePosixPath(f).name for f in files)} | {counts['U1']} |")
    lines += ["", "## 4. 規則ごとの件数", "", "| 規則 | 件数 |", "|---|---|"]
    lines += [f"| {rule} | {n} |" for rule, n in sorted(total.items())]
    Path(md_path).write_text("\n".join(lines) + "\n", encoding="utf-8")
    with open(csv_path, "w", newline="", encoding="utf-8-sig") as handle:
        writer = csv.writer(handle)
        writer.writerow(["file", "total", "non_U1", "rules"])
        for file, counts in sorted(per_file.items()):
            writer.writerow([file, sum(counts.values()), sum(n for r, n in counts.items() if r != "U1"), summarize(counts)])


def main():
    parser = argparse.ArgumentParser(description="rules.csv を、ファイル別・工程別にまとめる")
    parser.add_argument("--rules", default="Tools/CodeMetricsOutput/rules.csv")
    parser.add_argument("--out", default="Tools/CodeMetricsOutput/rules_by_file.md")
    parser.add_argument("--csv", default="Tools/CodeMetricsOutput/rules_by_file.csv")
    parser.add_argument("--exclude", default=None, help="工程から除く名前（拡張子なし。カンマ区切り。空文字で、除外なし）")
    args = parser.parse_args()
    exclude = DEFAULT_EXCLUDE if args.exclude is None else {name.strip().lower() for name in args.exclude.split(",") if name.strip()}
    rows = load_rows(args.rules)
    per_file, batches, excluded, u1_only = build(rows, exclude)
    write_outputs(rows, per_file, batches, excluded, u1_only, args.out, args.csv)
    print(f"工程 {len(batches)} 個、除外 {len(excluded)} 組、U1だけ {len(u1_only)} 組 -> {args.out}")


if __name__ == "__main__":
    main()
