# Debug 規約照合・コメント点検（全14ファイル読了。2026-12-03 規約の再読込による訂正済み）

作成日: 2026-12-03 / 対象: `Source/Debug/`（`CPP` 7ファイル・`H` 7ファイル） / 基準: GitHub `MizutaniKanata2003/GunfireLike` ブランチ `ShadowTask`（基準コミットSHAは未確定）
照合した規約: 規約01_運用ルール_v2.0、規約02_コーディング規約_v2.0、規約03_命名規則_v2.0（2026-12-01版）。**訂正版は、3文書の本文を再読込して照合した**。
本書は点検の記録であり、コード・企画書・規約の変更を含まない。ビルド・実機の確認は行っていない。
前提: 規約02の13.10は、コード指標の例外を、`Source/main.cpp` と `Source/Debug/` 以下に認める。例外にする場合は、理由を、該当箇所のコメントと、`コード指標_例外台帳.md` に記す。

## 訂正の記録（2026-12-03）

| 初版の記述 | 規約の本文 | 訂正 |
|---|---|---|
| D-C3: `switch` の `case` の字下げがないのは、違反の可能性 | 規約02の10節: 「caseラベル、case内部、caseの波括弧を追加インデントしない設定を用いる」 | 違反ではない。削除 |
| D-C4: `imgui.h` に、用途コメントがない | 規約02の3節・9節: 用途を書くのは、C++標準ライブラリとWindows Header | 違反ではない。削除 |
| D-C5: `[[nodiscard]]` の不統一 | 規約に規定がない | 違反ではなく、規約の抜け。D-C5を、「規約外の提案」へ移す |
| D-B2: `Debug/` の「例外」のコメントは、根拠が異なり、不要 | 規約02の13.10: `Debug/` の例外は、理由を、該当箇所のコメントと台帳に記す | コメントは必要。論点は、引く条文（13.3・13.8ではなく、13.10）だけ。D-B2を書き直す |
| D-C2: `if(cond) stmt;` の空白の不統一は、違反の可能性 | 規約02の4節の例は、`if(cond)stmt;`。`)` の直後の空白の規定は、ない | 軽微な書式の差へ格下げ |
| 2章の冒頭: 規約が、経緯・工程名・将来の予定の記述を禁じる | 規約02の9節が禁じるのは、「仮値」などの暫定の説明。経緯・工程名・将来予定の明文の禁止は、現行の本文にない（2026-12-03に、規約02の9節へ追加する） | 2章を、「実態と矛盾する（違反）」と、「新しい規定の対象」に分ける |

## 0. 読込状況

全14ファイルを読了した。

- `CollisionDebugDrawer`（cpp・h）: 球・AABB・十字を、色ごとの線分の端点へ変換して蓄える。
- `CollisionDebugView`（cpp・h）: Collision可視化の表示切替・視線のRay・弾道の線。
- `DebugLineRenderer`（cpp・h）: 線分を、動的頂点Bufferで、Line Listとして描く。
- `FreeCamera`（cpp・h）: 自由に飛び回るデバッグ用カメラ。
- `GameDebugController`（cpp・h）: F3・F5〜F9・F11・Insertのデバッグ操作、確認用の攻撃の判定、デバッグUIの情報の組立。
- `GameDebugUi`（cpp・h）: ImGuiでの読み取り専用の一覧表示。
- `ShadowDepthViewer`（cpp・h）: シャドウマップを、画面の隅へ、濃淡で表示する。

## 1. 挙動・設計に関わる点

| ID | 重要度 | 内容 | 根拠 | 対応案 |
|---|---|---|---|---|
| D-A1 | 中 | `FreeCamera` と `ShadowDepthViewer` は、影の試作（「影のジオラマ」）に由来するとみられ、ゲーム本体からの使用が未確認 | `FreeCamera.h` の先頭に「影のジオラマや、GunfireLikeのデバッグ表示で、…視点を動かすために使う」。`ShadowDepthViewer` は、`ShadowMap` のSRVを表示する。`Framework_規約照合とコメント点検.md` のA36と、同じ作業の流れ。`md/ShadowDiorama_引継ぎ書.md` と `md/07_影の基盤_役割と依存関係.md` が、リポジトリにある（未読） | 上の2つのmdを読み、手元で全検索し、呼出し元（`GameScene` など）を確認する。A36の判断と、あわせて決める |
| D-A2 | 中 | デバッグUIの操作案内が、実装と合わない | `GameDebugUi.cpp` の案内に、Insert（弾薬を消費しない設定の切替。`GameDebugController::UpdateCommands` が処理）がない。ウィンドウ名が「Minimal Game Scene」（最小構成の時代の名前）。「Room: %d / 3  Wave: %d / 2」の、部屋数3・ウェーブ数2が、直書き（部屋の表の値が変わると、実態と合わなくなる）。「R: Reload / Q: Heal / E: Punch」などの、ゲームの操作の案内が、現行の操作と合うかは、未確認（05の操作表との照合が必要） | Insertの案内を加える。ウィンドウ名と、部屋・ウェーブの数を、実態に合わせる |
| D-A3 | 低 | F7・F8のコメントの「暫定」が、古い可能性がある | `GameDebugController.cpp`: F7「敵の攻撃の実装までの暫定の操作」、F8「入手の実装までの暫定の操作」。一方、`GameDebugController.h` には、`RecordJudgeResult`（「敵の攻撃の結果を、直近の判定結果として記録する」）があり、敵の攻撃は、実装済みとみられる | 現状に合わせて書き直す。F7・F8を残すかは、判断が必要 |
| D-A4 | 低 | `FreeCamera` のコメントの「左Shift」と、実装の `VK_SHIFT` が合わない | `FreeCamera.h`・`FreeCamera.cpp`: 「左Shiftを押している間」と書くが、`VK_SHIFT` は、左右どちらのShiftでも、真になる | 「Shift」へ直す |
| D-A5 | 低 | `FreeCamera` と `FpsCamera` で、同じ定数・計算が重複している | `ns_MAX_PITCH_DEGREES`（89度）、`ns_MIN_DIRECTION_LENGTH`（0.0001。`ShadowLight.cpp` にも同じ値）、マウス感度0.0025、`GetForward`・`GetRight` の式 | `Debug/` は、コード指標の例外だが、定数の共有は、別タスクで判断 |
| D-A6 | 低 | `DebugLineRenderer::DrawLines` が、Camera・Object・Materialの定数を、手で組み立てている | `BasicColorPipeline::UpdateModelConstants` と同じ計算を、単位行列のWorldで、手書き | `UpdateModelConstants` を使う形への整理は、別タスクで判断 |
| D-A7 | 低 | `CollisionDebugDrawer.cpp` が、円周率を、自前で定義している | `ns_PI = 3.14159265358979f` と `2.0f * ns_PI`。`MathTypes.h` が、`XM_PI`・`XM_2PI` を公開している（Frameworkの A13 と同じ型の重複） | `XM_2PI` を使う |
| D-A8 | 低 | `CollisionDebugView::Draw` は、描画後に、深度比較を、必ず有効へ戻す | `SetDepthTestEnabled(false)` の後、`SetDepthTestEnabled(true)` 固定。呼出前が無効だった場合も、有効へ変わる。コメントは、「描画後に既定へ戻す」と、仕様として明記 | 現状の仕様として、05へ記載 |
| D-A9 | 低 | `ns_RAY_MAX_DISTANCE` のコメントが、ステージの寸法に依存している | `CollisionDebugView.cpp`: 「ステージの奥行き（約20）より十分長い値を使う」。ステージの寸法が変わると、実態と合わなくなる | 寸法への言及を、削除 |
| D-A10 | 低 | `GameDebugController::DrawUi` が、敵が0体の場合の扱いを、確認していない | `GetEnemyManager().GetFirstEnemy()` の戻り値を、参照で受け、すぐに `IsAlive()` などを呼ぶ。`GetFirstEnemy` の、敵が0体の時の動作は、`EnemyManager`（Scene側）の実装による。SceneCommon版のA12は、`GetFirstEnemy` を、未使用の可能性としているが、`DrawUi` が使っている | `EnemyManager::GetFirstEnemy` の契約を、確認する |
| D-A11 | 低 | `ShadowDepthViewer` が、CSOの読込とShader生成を、また、重複して持つ | `CreateShaders` が、`ShadowLitPipeline.cpp`・`HudRenderer`・`BasicColorPipeline` などと、同じ形（Frameworkの A30） | A30の共通化の時に、あわせて対象にする |
| D-A12 | 低 | `Debug` が、`Scene/Common` の具体的なクラスに、依存している。逆に、`Scene/Common` も、`Debug` に依存している | `GameDebugController.cpp` が、`Scene/Common` の11個のHeaderを、`GameDebugUi.h` が、`JustDodgeJudge.h` などをincludeする。SceneCommon版のC10は、`ShotController.cpp` が `Debug/H/CollisionDebugView.h` をincludeし、`PlayerSuite` が `collisionDebugView` を受け取ると記す。つまり、相互の依存 | 06の依存関係へ記載。リリース構成で、デバッグ機能を外せる構造かの判断が必要（SceneCommon版のC10・ユーザー記述「深堀する必要あり」） |

## 2. コメントの問題

### 2-1 実態と矛盾する・古い記述（違反）

| ID | ファイル | 内容 |
|---|---|---|
| D-B1 | `GameDebugController.cpp` | 「敵の攻撃の実装までの暫定の操作」「入手の実装までの暫定の操作」（D-A3）。暫定の説明は、規約02の9節が禁じる |
| D-B2 | `GameDebugController.cpp`・`GameDebugUi.cpp`・`GameDebugUi.h` | 「13.8の例外：…」「例外とする（13.8）」「13.3の例外：…メンバーは28個で15個を超えるが」。`Debug/` の例外は、規約02の13.10が認め、台帳（`GAME_DEBUG_INFO` と `GameDebugUi.cpp` の重複3か所）に記載済みで、理由のコメントは、必要。ただし、引く条文が、13.10ではなく、13.3・13.8になっている。`GameDebugController.cpp:47` の重複（16行）は、台帳の3章では、「解消する14件」の#4に入っており、`Debug/` の例外（台帳の2章）と、扱いが食い違う |
| D-B4 | `GameDebugUi.cpp` | ウィンドウ名「Minimal Game Scene」、部屋数・ウェーブ数の直書き、Insertの案内の欠落（D-A2） |
| D-B6 | `FreeCamera.h`・`FreeCamera.cpp` | 「左Shift」（D-A4） |
| D-B7 | `CollisionDebugView.cpp` | 「ステージの奥行き（約20）」（D-A9） |

### 2-2 新しい規定の対象（2026-12-03に、規約02の9節へ追加する「コメントに書かない内容」）

| ID | ファイル | 記述の種類 |
|---|---|---|
| D-B3 | `FreeCamera.h` | 「影のジオラマや、GunfireLikeのデバッグ表示で」（別の試作への言及）。「ワールド距離を、根拠なくメートルとは呼ばない」（規約02の9節の文を、そのまま写したもので、コードの説明ではない） |
| D-B5 | `DebugLineRenderer.cpp` | 「BasicMeshRendererと同じ手順にする」（他ファイルの実装との比較） |
| D-B6-2 | `FreeCamera.h`・`FreeCamera.cpp` | 「FpsCameraと同じ」（他クラスの値との対応づけ。D-A5） |
| D-B2-2 | `GameDebugController.cpp` | 「PlayerCombatController::Initializeと、メンバー名と型だけが違う」（`Scene` のファイルとの重複を、引き合いに出す記述） |

## 3. 規約違反

### D-C1 `{}` の省略（規約02の4節。2026-12-01の改訂後の未適用。既存差異）
- `CollisionDebugDrawer.cpp`: `Draw` の `for(...){ lineRenderer.DrawLines(...); }`、`FindOrAddBatch` の `if(...){ return batch.points; }`。
- `CollisionDebugView.cpp`: `Draw` の `if(m_shotTraceRemainingSeconds > 0.0f){ m_drawer.AddLine(...); }`。

### D-C2 1行の `if` の書式の差（軽微。規約に規定なし）
`GameDebugController.cpp` の `UpdateCommands`・`UpdateDodgeJudge`、`GameDebugUi.cpp` の `Draw` は、`if(cond) 文;`（`)` の後に空白）。規約02の4節の例と、`ShadowDepthViewer.cpp`・`FreeCamera.cpp` は、`if(cond)文;`（空白なし）。`GameDebugController.cpp` の `UpdateCommands` に、空行が、連続して2行ある（規約02の7節: 関数内で空行を2行以上続けない）。

### D-C3 先頭コメント・include・命名（規約02・03）
- 条件・繰り返しの先頭コメントの欠落は、見つけていない。
- includeの並び・標準・Windows Headerの用途コメントは、適合（`FreeCamera.cpp` は、Windows → C++標準 → Framework の順で、各行に用途コメントがある）。
- 命名: `GAME_DEBUG_INFO` の28個のメンバーは、全て、規約どおりの `lowerCamel`。`ns_` つきの定数は、規約どおり。`CollisionDebugDrawer.cpp` の `LAYER_COLOR` の `layer`・`color` は、構造体のフィールドとして、適合。

### D-C4 規約外の提案（規約の抜け）
`[[nodiscard]]`: `DebugLineRenderer::Initialize` は、成否を返すが、付けていない（`CollisionDebugView::Initialize` は、付けている）。規約に規定がないため、違反ではない。

## 4. 良い点（記録）
- `CollisionDebugDrawer`・`CollisionDebugView`・`DebugLineRenderer`・`ShadowDepthViewer`: 役割・引数・戻り値・失敗時の扱い・描画Stateの責務（呼出側か、このクラスか）が、Header・cppの両方で、明確。
- `DebugLineRenderer`: 奇数個の端点の扱い、頂点Bufferの容量での分割（偶数を保つ理由）、`Map` の `DISCARD` の理由が、明記されている。
- `ShadowDepthViewer`: `Viewport` と `t0` のSRVを、描画後に戻す理由が、明記されている。
- `GameDebugController`: 「読み取りだけを行う」参照と、変更する参照の区別、F10・F12を割り当てない理由が、明記されている。
- `switch` の字下げ（`case` を字下げしない）は、規約02の10節どおり。

## 5. 05・06への反映が必要な点
- デバッグ操作: F1（Capture）・F2（Title）・F3（Collision可視化）・F4（部屋の再開）・F5（確認用のダメージ）・F6（HP全回復）・F7（確認用の攻撃の予告）・F8（回復アイテム+1）・F9（一撃で倒す設定）・F11（現在のウェーブを飛ばす）・Insert（弾薬を消費しない設定）。F10・F12は、割り当てない。F1・F2・F4は、`GameDebugController` ではなく、呼出側が処理する。
- Collision可視化: レイヤーの色は、STATIC=緑、PLAYER=青、ENEMY=赤、PLAYER_ATTACK=黄、ENEMY_ATTACK=桃、その他=白。球は、3つの大円（各16分割）、AABBは、12本の辺。視線のRayは、最大100まで調べ、命中しない場合は、30の長さで表示。命中点に十字（中心から端まで0.2）と、法線（長さ0.5）。弾道は、0.15秒表示。描画中は、深度比較を切る。
- `DebugLineRenderer`: 動的頂点Buffer（最大2048頂点＝1024本）。色は、描画1回につき1色。Render Pass・Depth・Blendは、呼出側が設定する。
- `FreeCamera`: 移動速度6、Shiftで4倍（左右どちらでも）、W/Sで前後、A/Dで左右、E/Qで上下。初期位置は(0,2,-6)。Captureが有効な間だけ動く。
- `ShadowDepthViewer`: `Shaders/ShadowDepthViewVS.cso`・`ShadowDepthViewPS.cso` を読む。全画面三角形で、シャドウマップを、近いほど暗く、遠いほど明るく、画面の隅へ表示（既定256pixel四方）。
- 依存関係（06）: `Debug` は、`Framework` と `Scene/Common` に依存し、`Scene/Common` の一部（`ShotController.cpp`・`PlayerSuite`）も、`Debug` に依存する（相互の依存）。

## 6. 推奨する進め方
1. 手元の全検索と、`ShadowDiorama_引継ぎ書.md`・`07_影の基盤_役割と依存関係.md` の確認: D-A1。A36（影の一式）の判断と、あわせて決める。
2. コメントの修正（挙動を変えない）: 2-1（D-B1・D-B2・D-B4・D-B6・D-B7）を先に、次に2-2。`Debug` の4ファイル以内ずつに分ける（規約01の2章）。
3. 整形（別タスク）: D-C1・D-C2。
4. 承認が必要な判断: D-A3（F7・F8を残すか）、D-A12（Debugとの相互の依存）、D-A5・D-A6・D-A11（重複の整理を、Frameworkの重複解消とあわせて行うか）。
