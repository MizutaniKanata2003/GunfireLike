#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""mdの本文中の、日付つきのファイル名を、日付なしのファイル名へ置換する（M21。一回限りの作業用）。

背景: 2026-12-03に、mdのファイル名から日付を削除した。本文中の参照には、日付つきの古い名前が残っている。
  - 置換の対象は、`md/` 以下の .md ファイルの本文。ファイル名の拡張子の前の部分（日付つきの名前）を、日付なしの名前へ置き換える。
  - 既定では、何も書き換えない（確認だけ）。--apply を付けた時だけ、書き換える。
  - 改行コード・BOMは、そのまま保つ。
  - 置換しないファイル（既定）: md診断レポート.md（診断時点の記録）、規約_変更履歴.md（改名の履歴を含む）、
    md整理_細分化タスク一覧.md（置換の対応表を含む）。--include-all で、これらも対象にする。
  - 置換の後に、日付の形（_YYYY-MM-DD）が本文に残っている箇所を、一覧にする（置換の対象外の名前の確認用）。

使い方（リポジトリーのルートで）:
  python Tools/RenameMdReferences.py            （確認だけ。書き換えない）
  python Tools/RenameMdReferences.py --apply    （書き換える）
"""

import argparse
import re
import sys
from pathlib import Path

# 旧（日付つき。拡張子なし）→ 新（日付なし）。長い名前を先に置換するため、長い順に並べて使う。
RENAMES = {
    "コード指標_例外台帳_2026-12-01": "コード指標_例外台帳",
    "重複解消_細分化タスク一覧_2026-12-01": "重複解消_細分化タスク一覧",
    "H・I_細分化タスク一覧_2026-11-23": "H・I_細分化タスク一覧",
    "md整理_細分化タスク一覧_2026-12-01": "md整理_細分化タスク一覧",
    "ShadowDiorama_引継ぎ書_2026-12-01_最終": "ShadowDiorama_引継ぎ書",
    "07_影の基盤_役割と依存関係_2026-12-01": "07_影の基盤_役割と依存関係",
    "フィールドツール_企画書_2026-12-01": "フィールドツール_企画書",
    "オプション画面_要件定義_2026-11-19": "オプション画面_要件定義",
    "md診断レポート_2026-12-01": "md診断レポート",
    "G3_既知の不具合と未実装一覧_2026-11-22": "G3_既知の不具合と未実装一覧",
    "I16_最終コード指標レポート_2026-11-24": "I16_最終コード指標レポート",
    "規約01_運用ルール_v2-0_2026-11-19": "規約01_運用ルール_v2.0",
    "規約02_コーディング規約_v2-0_2026-11-19": "規約02_コーディング規約_v2.0",
    "規約03_命名規則_v2-0_2026-11-19": "規約03_命名規則_v2.0",
    "H4a_銃モデル導入_失敗記録と対処手順_2026-11-26": "3Dモデル失敗記録と対処手順",
}
DEFAULT_SKIP = {"md診断レポート.md", "規約_変更履歴.md", "md整理_細分化タスク一覧.md"}
DATE_PATTERN = re.compile(r"_\d{4}-\d{2}-\d{2}")


def replace_names(text):
    """本文中の旧名を新名へ置換し、(置換後の本文, 置換した回数)を返す。"""
    total = 0
    for old in sorted(RENAMES, key=len, reverse=True):
        count = text.count(old)
        if count:
            text = text.replace(old, RENAMES[old])
            total += count
    return text, total


def find_remaining_dates(text):
    """日付の形が残っている行を、(行番号, 行の内容)の一覧で返す。"""
    found = []
    for number, line in enumerate(text.split("\n"), start=1):
        if DATE_PATTERN.search(line):
            found.append((number, line.strip()))
    return found


def main():
    parser = argparse.ArgumentParser(description="mdの本文中の、日付つきのファイル名を、日付なしへ置換する。")
    parser.add_argument("--root", default=str(Path(__file__).resolve().parent.parent), help="リポジトリーのルート")
    parser.add_argument("--md", default="md", help="ルートからのmdのフォルダー")
    parser.add_argument("--apply", action="store_true", help="書き換える（付けなければ、確認だけ）")
    parser.add_argument("--include-all", action="store_true", help="既定で置換しないファイルも、対象にする")
    args = parser.parse_args()
    md_root = Path(args.root) / args.md
    if not md_root.is_dir():
        print(f"mdのフォルダーが見つかりません: {md_root}", file=sys.stderr)
        return 1
    changed_files, replaced_total, remaining = 0, 0, []
    for path in sorted(md_root.rglob("*.md")):
        rel = path.relative_to(md_root).as_posix()
        if path.name in DEFAULT_SKIP and not args.include_all:
            print(f"対象外: {rel}")
            continue
        original = path.read_bytes().decode("utf-8")
        updated, count = replace_names(original)
        if count:
            changed_files += 1
            replaced_total += count
            print(f"{'置換' if args.apply else '置換予定'}: {rel}（{count}か所）")
            if args.apply:
                path.write_bytes(updated.encode("utf-8"))
        for number, line in find_remaining_dates(updated):
            remaining.append((rel, number, line))
    print(f"\n{'書き換えたファイル' if args.apply else '書き換える予定のファイル'}: {changed_files} 個、置換 {replaced_total} か所")
    print("\n日付の形（_YYYY-MM-DD）が残っている行（対象外のファイルは、含まない）:")
    if not remaining:
        print("  なし")
    for rel, number, line in remaining:
        print(f"  {rel}:{number}: {line[:120]}")
    if not args.apply:
        print("\n確認だけです。書き換えるには、--apply を付けて、もう一度実行します。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
