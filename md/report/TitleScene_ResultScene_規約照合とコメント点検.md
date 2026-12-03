# TitleScene・ResultScene 規約照合・コメント点検（2026-12-03。同日、M22の規約チェックの結果と照合済み）

作成日: 2026-12-03 / 基準: GitHub `MizutaniKanata2003/GunfireLike` ブランチ `ShadowTask`（基準コミットSHAは未確定）
照合した規約: 規約01_運用ルール_v2.0、規約02_コーディング規約_v2.0、規約03_命名規則_v2.0（いずれも2026-12-01版。規約02は、2026-12-03に、9節へ「コメントに書かない内容」を追加）
本書は点検の記録であり、コード・企画書・規約の変更を含まない。対応は、ユーザーの承認後に、別タスクとして行う。

## 0. 対象・方法・限界

### 読んだファイル（4ファイル。全て全文）
- `Source/Scene/TitleScene/H/TitleScene.h`、`Source/Scene/TitleScene/CPP/TitleScene.cpp`
- `Source/Scene/ResultScene/H/ResultScene.h`、`Source/Scene/ResultScene/CPP/ResultScene.cpp`
両フォルダーとも、この4ファイルだけである（フォルダーの一覧で確認）。両Sceneが使う `ButtonMenuFlow`・`ButtonMenuView`・`UiLayout` は、`SceneCommon_規約照合とコメント点検.md` で点検済み。

### 照合できていないこと
ビルド・実機は未実施。1行180文字以内・タブ文字・includeの用途コメントは、M22の規約チェック（`rules.csv`。F1・F2・I3）で測定した結果、この4ファイルに該当がない（6章）。`rules.csv` の全件のうち、B1・C1・H1・H2・N8の、この4ファイルの行は、確認していない（レポートの一覧は、各規則の先頭12件だけ）。

## 1. 挙動・仕様の確認

| ID | 重要度 | 内容 | 根拠 |
|---|---|---|---|
| A1 | 低 | リザルトは、プレイの結果の数値を表示しない。見出し・ボタン1つ・案内の文字だけの画面 | `ResultScene.h`: 「プレイの結果の数値は、表示しない」。`RESULT_LAYOUT` は、ロゴとボタンだけ |
| A2 | 低 | リザルトへ進むのは、最終部屋のクリア後だけ。死亡時は、リザルトを経ずに、新しい `GameScene` へやり直す | `GameScene.h` の説明と整合。ゲームオーバー専用の画面は、ない |
| A3 | 低 | タイトルの終了は、案内文に「ESC: QUIT」とある。Escapeの処理は、Sceneではなく `main.cpp` が行う（そのフレームのScene更新・描画を省く） | `TitleScene.cpp` の案内文と、`main.cpp` のフレーム処理。リザルトの案内文には、ESCの記載がないが、同じく終了する |
| A4 | 低 | タイトルとリザルトは、同じBGM（タイトルBGM）を使う | `ButtonMenuFlow::Init`: 専用のBGMがないため |
| A5 | 中 | Sceneどうしの遷移が、遷移先のSceneのHeaderのincludeを必要とする。`TitleScene.cpp` が `GameScene.h` を、`ResultScene.cpp` が `TitleScene.h` を、includeする。`GameScene.cpp` も、`ResultScene.h`・`TitleScene.h` を、`SceneManager.cpp` も、`TitleScene.h` を、includeする | M22の結果（D1の6件のうち、この4ファイルに関わる5件）。原因は、`SceneManager::RequestSceneChange<TScene>()` が、テンプレートで、呼出側が、遷移先の完全な型を、必要とするため（`std::make_unique<TScene>` を、呼出側で展開する）。includeは、cppにだけあり、Header間の循環はない |

05には、これらを現状として記載する（05の「Enter等」を、「開始ボタンのクリックまたはEnter」に直す）。企画書との差は、見つけていない（企画書は、今回は未参照）。A5は、判断が必要（M24。`md整理_細分化タスク一覧.md`）。

## 2. 古い・実態と合わないコメント

| ID | 場所 | 現在の記述 | 実態・問題 |
|---|---|---|---|
| B1 | `TitleScene.h`・`TitleScene.cpp`・`ResultScene.h`・`ResultScene.cpp`（と `GameScene.h`） | 重複の例外（規約02の13.8）／例外とする（規約02の13.8） | 規約02の13.10は、例外を、`main.cpp`・`Debug/`・エディターに限り、「例外を追加せず、規約を改定する」と定める。13.8にも、例外の規定がない。コメントが、存在しない例外を主張している（C1参照）。M22のT7が、4ファイルの4か所（`ResultScene.cpp:10`・`ResultScene.h:16`・`TitleScene.cpp:13`・`TitleScene.h:16`）と、`GameScene.h:23` を検出している |
| B2 | `TitleScene.cpp`・`ResultScene.cpp` の、重複の例外のコメント | このファイルとTitleScene・ResultSceneのもう一方の.cppは… | 「TitleScene・ResultSceneのもう一方」は、自分自身を含む言い方で、分かりにくい。また、3行のコメントが、どの宣言にも付かず、浮いている |
| B3 | `TitleScene.cpp`・`ResultScene.cpp` の `Init` の関数コメント | メニュー画面の準備ができた場合だけ、タイトル用（リザルト用）の共有System設定へ切り替える | 実際は、`ButtonMenuFlow::Init` が、マウスキャプチャの解除とタイトルBGMの再生を行うだけ。「共有System設定へ切り替える」は、何を指すか分からない |
| B4 | `TitleScene.cpp`・`ResultScene.cpp` の `Initialize` | 初期化処理の共通呼出順を維持し、Resource生成はInitで行う | 処理が空であることの理由が、規約でなく、慣習の説明になっている。コメントは、事実（空である理由）だけにする。「維持し」は、規約02の9節（2026-12-03の追加）の、「既存維持」の記述にも当たる（M22のT2・T3は、この行を検出していない） |
| B5 | `TitleScene.h` の `Init` | 下位処理の例外は捕捉しない | 事実と一致（問題なし） |

## 3. 規約違反・気になった点

### C1 規約と矛盾する「例外」の主張（規約02の13.8・13.10）
`TitleScene.cpp` と `ResultScene.cpp` は、構成表の内容と遷移先を除き、同じ構造（構成表・コンストラクター・`Initialize`・`Init`・`Update`・`Draw`・`Finalize`）である。両ファイルは、`CodeMetrics` が重複として検出する（`CodeMetrics_Report.md` の7章: 20行〔`ResultScene.cpp:15`・`TitleScene.cpp:18`〕。例外台帳の#2・R4）。
各クラスのHeaderも、同じ形である（4つの前方宣言・同じ4つの参照・5つのoverride・同じ4つのメンバー参照）。重複は、14行〔`ResultScene.h:20`・`TitleScene.h:20`。台帳の#5〕と13行〔`GameScene.h:18`・`ResultScene.h:11`・`TitleScene.h:11`。台帳の#6〕で、`GameScene.h` も、同じ骨組みを持つ。
コメントは、「共通の基底や部品へまとめる案は、所有を優先する13.4に反し…採用しない」と、例外とする理由を述べる。しかし、規約02の13.10は、例外を認める範囲を限定している。この場合の対応は、「例外を追加せず」、解消するか、規約を改定するか、のどちらかである。
解消の案（判断が必要）:
- A案: `ButtonMenuScene`（構成表と、遷移先の生成関数を受け取る1つのクラス）を作り、タイトルとリザルトは、その設定だけにする。遷移先は、テンプレート引数にする案が考えられる（`RequestSceneChange<T>()` がテンプレートのため）。所有を優先する13.4には反しない（メンバーとして持つ）。
- B案: 規約02を改定し、IScene実装の骨組みの重複を、例外として明記する。
- どちらを選んでも、4ファイル（と `GameScene.h`）の「13.8の例外」のコメントは、削除または書き換えが必要。

### C2 `{}` の省略（規約02の4節。12月1日の改訂後の未適用）
`TitleScene::Update` と `ResultScene::Update` の `if(m_menuFlow.Update(...)){ m_sceneManager.RequestSceneChange<...>(); }` は、本体が1文で、1行に収まる。`{}` を付けず、1行にする対象。

### C3 includeの整理（規約02の3節・規約01の3章4節）
- `TitleScene.cpp` は `Framework/Input/H/InputSystem.h` をincludeするが、`ResultScene.cpp` は、しない。どちらも、`InputSystem` の参照を渡すだけで、本文中に `InputSystem` のメンバーを呼ぶ箇所がない（参照の受け渡しだけなら、前方宣言で足りる）。不要なincludeの可能性がある。削除は、影響の確認後（規約02の9節）。
- 両cppは、`Scene/Common/UI/H/UiLayout.h` をincludeし、`TITLE_LAYOUT`・`RESULT_LAYOUT` を使う。用途は、表の参照で、適切。
- 両Headerの `Scene/Common/Core/H/IScene.h` は、完全なパスで書かれている（`SceneManager.h` だけが、相対パスの `"IScene.h"`。M22のI4）。
- include の並び・グループの見出し・標準とWindows Headerの用途コメントは、M22の結果（I1〜I4）に、この4ファイルの該当がない（適合）。

### C4 構造の基準（規約02の13節）
- 関数の長さ・ネスト・引数の数・クラスの大きさは、基準内（各関数は10行以内、メンバー変数は5個）。
- `Initialize()` が、両Sceneで空である。`IScene` が、`Initialize` と `Init` の2段階を要求するため。実装が空でも、基底の契約として必要（`IScene.h` の説明どおり）。`IScene` の契約そのものの見直し（`Initialize` の廃止）は、別の判断。

### C5 命名・書式（規約03）
- クラス名・関数名・メンバー名・引数名・定数名（`ns_MENU_CONFIG`）は、規約に沿っている。M22の結果（N1〜N9）にも、この4ファイルの該当がない。
- `class TitleScene final: public IScene` の `final:` は、継承のコロン直前に空白を入れない設定（規約02の5節）に沿っている。
- 読んだ範囲で、規約03に反する識別子は、見つけていない。

### C6 コメントの粒度（規約02の9節）
- 各 `if` の先頭コメント、各関数の説明、各メンバーの説明は、揃っている（M22のC1・C2に、この4ファイルの該当がない）。
- 全体として、コメントの量が、コードに対して多い（例外のコメントが3行で、構成表のコメントより長い）。事実の説明と、設計上の議論（なぜ例外とするか）を、混ぜない（規約02の9節: 実装の動作を読み上げるだけの冗長コメントは避ける）。設計上の議論は、規約・設計資料へ移す。

### C7 暫定的なコメント（規約02の9節・規約01の2章）
両Sceneのファイルには、「仮値」「未確定」の記述はない（M22のT1に、この4ファイルの該当がない）。

### C8 依存の向き（M22のD1）
- `TitleScene.cpp:11` が `Scene/GameScene/H/GameScene.h` を、`ResultScene.cpp:8` が `Scene/TitleScene/H/TitleScene.h` を、includeする。M22は、`Scene/<名前>` どうしのincludeを、D1（依存の向きが逆）として検出する。
- 実態は、遷移先の型が、テンプレートの展開に必要なためのinclude（A5）。ゲームの規則に関する依存ではない。cppにだけあり、Header間の循環は、ない。
- 扱いは、M24（ユーザーの判断待ち）。案: A 遷移先のincludeを許可し、D1から除く、B Sceneの識別値と生成の仕組みを作り、Sceneどうしを独立させる、C 現状のまま、D1に残す。

## 4. 05_現状リファレンスへの反映が必要な点
- タイトル: 背景・ロゴ・開始ボタンの画面。開始ボタンのクリックまたはEnterで、`GameScene` へ遷移を予約する。案内の文字は、「CLICK OR ENTER: START    ESC: QUIT」。開始時に、マウスのキャプチャを解除し、タイトルBGMを流す。
- リザルト: 背景（タイトルと同じ画像）・見出し・タイトルへ戻るボタンの画面。ボタンのクリックまたはEnterで、`TitleScene` へ遷移を予約する。案内の文字は、「CLICK OR ENTER: BACK TO TITLE」。結果の数値は、表示しない。タイトルBGMを使う。
- 遷移: `Title` → `Game`（フェード0.35秒）→ クリア時 `Result` → `Title`。死亡時は、新しい `GameScene` へ。

## 5. 推奨する進め方
1. 承認が必要な判断: C1（重複の解消か、規約の改定か）、C8・A5（Scene間のincludeの扱い。M24）。
2. 承認が不要なコメントの修正: B1〜B4（コードの挙動を変えない）。B1は、C1の判断の後。
3. 別タスク: C2（整形）、C3（不要なincludeの確認）。

## 6. M22の規約チェックとの照合（2026-12-03。`rules.csv`、`RuleChecks.py` 第3版）

| 規則 | この4ファイルの該当 | 本書 |
|---|---|---|
| T7 | 4（`ResultScene.cpp:10`・`ResultScene.h:16`・`TitleScene.cpp:13`・`TitleScene.h:16`） | B1・C1と一致 |
| D1 | 2（`TitleScene.cpp:11`・`ResultScene.cpp:8`） | C8・A5（今回追加） |
| F1・F2・I1〜I4・C1・C2・N1〜N9・T1 | 0 | C3・C5・C6・C7と矛盾しない（180文字・用途コメントは、未測定だったが、適合と確認） |
| B1・H1・H2・N8・U1 | 一覧に表示されていない | 未確認（`rules.csv` の全件で確認が必要） |

重複（`CodeMetrics_Report.md` の7章）: `ResultScene.cpp:15`・`TitleScene.cpp:18`（20行）、`ResultScene.h:20`・`TitleScene.h:20`（14行）、`GameScene.h:18`・`ResultScene.h:11`・`TitleScene.h:11`（13行）。C1と一致。
