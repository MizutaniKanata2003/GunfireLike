# Debug 規約照合・コメント点検（全14ファイル読了）

作成日: 2026-12-03 / 対象: `Source/Debug/`（`CPP` 7ファイル・`H` 7ファイル） / 基準: GitHub `MizutaniKanata2003/GunfireLike` ブランチ `ShadowTask`（基準コミットSHAは未確定）
照合した規約: 規約01_運用ルール_v2.0、規約02_コーディング規約_v2.0、規約03_命名規則_v2.0（規約の本文は、今回は再読込していない。前回までの点検（`Framework_規約照合とコメント点検.md`）の基準に従う。規約の個別の条文との照合が必要な項目は、「要照合」と記す）
本書は点検の記録であり、コード・企画書・規約の変更を含まない。ビルド・実機の確認は行っていない。
前提: 規約02の13.10は、コード指標の例外を `main.cpp` と `Debug/` に限る、と記憶している（要照合）。このため、`Debug/` の中の、13.3・13.8を理由にした「例外」のコメントは、根拠の条文が異なる（D-B2）。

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
| D-A1 | 中 | `FreeCamera` と `ShadowDepthViewer` は、影の試作（「影のジオラマ」）に由来するとみられ、ゲーム本体からの使用が未確認 | `FreeCamera.h` の先頭に「影のジオラマや、GunfireLikeのデバッグ表示で、…視点を動かすために使う」。`ShadowDepthViewer` は、`ShadowMap` のSRVを表示する。`Framework` の影の一式（`Framework_規約照合とコメント点検.md` のA36）と、同じ作業の流れ。`Shaders/ShadowDepthViewVS.cso`・`ShadowDepthViewPS.cso` を読む | 手元で全検索し、呼出し元（`GameScene` など）を確認する。A36の判断（影の機能の要否）と、あわせて決める |
| D-A2 | 中 | デバッグUIの操作案内が、実装と合わない | `GameDebugUi.cpp` の案内に、Insert（弾薬を消費しない設定の切替。`GameDebugController::UpdateCommands` が処理）がない。ウィンドウ名が「Minimal Game Scene」（最小構成の時代の名前）。「Room: %d / 3  Wave: %d / 2」の、部屋数3・ウェーブ数2が、直書き（部屋の表の値が変わると、実態と合わなくなる）。「R: Reload / Q: Heal / E: Punch」などの、ゲームの操作の案内が、現行の操作と合うかは、未確認（05の操作表との照合が必要） | Insertの案内を加える。ウィンドウ名と、部屋・ウェーブの数を、実態に合わせる |
| D-A3 | 低 | F7・F8のコメントの「暫定」が、古い可能性がある | `GameDebugController.cpp`: F7「敵の攻撃の実装までの暫定の操作」、F8「入手の実装までの暫定の操作」。一方、`GameDebugController.h` には、`RecordJudgeResult`（「敵の攻撃の結果を、直近の判定結果として記録する」）があり、敵の攻撃は、実装済みとみられる（C1の暫定的なコメントにも該当） | 現状に合わせて書き直す。F7・F8を残すかは、判断が必要 |
| D-A4 | 低 | `FreeCamera` のコメントの「左Shift」と、実装の `VK_SHIFT` が合わない | `FreeCamera.h`・`FreeCamera.cpp`: 「左Shiftを押している間」と書くが、`VK_SHIFT` は、左右どちらのShiftでも、真になる | 「Shift」へ直す |
| D-A5 | 低 | `FreeCamera` と `FpsCamera` で、同じ定数・計算が重複している | `ns_MAX_PITCH_DEGREES`（89度）、`ns_MIN_DIRECTION_LENGTH`（0.0001。`ShadowLight.cpp` にも同じ値）、マウス感度0.0025、`GetForward`・`GetRight` の式。コメントも、「FpsCameraと同じ」と、重複を認めている | `Debug/` は、コード指標の例外だが、定数の共有は、別タスクで判断 |
| D-A6 | 低 | `DebugLineRenderer::DrawLines` が、Camera・Object・Materialの定数を、手で組み立てている | `BasicColorPipeline::UpdateModelConstants`（View*Projectionの転置・Worldの転置・色・画像使用値の組立）と同じ計算を、単位行列のWorldで、手書き。`BASIC_COLOR_VERTEX::UV` を使う（Frameworkの A35 と同じ） | `UpdateModelConstants` を使う形への整理は、別タスクで判断 |
| D-A7 | 低 | `CollisionDebugDrawer.cpp` が、円周率を、自前で定義している | `ns_PI = 3.14159265358979f` と `2.0f * ns_PI`。`MathTypes.h` が、`XM_PI`・`XM_2PI` を公開している（Frameworkの A13 と同じ型の重複） | `XM_2PI` を使う |
| D-A8 | 低 | `CollisionDebugView::Draw` は、描画後に、深度比較を、必ず有効へ戻す | `SetDepthTestEnabled(false)` の後、`SetDepthTestEnabled(true)` 固定。呼出前が無効だった場合も、有効へ変わる。コメントは、「描画後に既定へ戻す」と、仕様として明記 | 現状の仕様として、05へ記載 |
| D-A9 | 低 | `ns_RAY_MAX_DISTANCE` のコメントが、ステージの寸法に依存している | `CollisionDebugView.cpp`: 「ステージの奥行き（約20）より十分長い値を使う」。ステージの寸法が変わると、実態と合わなくなる（Frameworkの B8 と同じ型） | 寸法への言及を、削除 |
| D-A10 | 低 | `GameDebugController::DrawUi` が、敵が0体の場合の扱いを、確認していない | `GetEnemyManager().GetFirstEnemy()` の戻り値を、参照で受け、すぐに `IsAlive()` などを呼ぶ。敵が登録されていない時の、`GetFirstEnemy` の動作は、`EnemyManager`（Scene側）の実装による（読込済みの `Scene/Common` の記述では、常に1体以上いる前提とみられるが、未確認） | `EnemyManager::GetFirstEnemy` の契約を、確認する |
| D-A11 | 低 | `ShadowDepthViewer` が、CSOの読込とShader生成を、また、重複して持つ | `CreateShaders` が、`ShadowLitPipeline.cpp`・`HudRenderer`・`BasicColorPipeline` などと、同じ形（Frameworkの A30 の6か所目） | A30の共通化の時に、あわせて対象にする |
| D-A12 | 低 | `Debug` が、`Scene/Common` の具体的なクラスに、依存している | `GameDebugController.cpp` が、`Scene/Common` の11個のHeader（`CombatTable`・`PlayerController`・`EnemyManager`・`RoomController`・`ShotController` ほか）を、`GameDebugUi.h` が、`JustDodgeJudge.h`・`PlayerController.h`・`RoomController.h` をincludeする。デバッグ用のため、妥当だが、Sceneの内部の変更が、Debugへ波及する | 06の依存関係に、Debug→Sceneの依存を記載 |

## 2. 古い・実態と合わないコメント

| ID | ファイル | 記述の種類 |
|---|---|---|
| D-B1 | `GameDebugController.cpp` | 「敵の攻撃の実装までの暫定の操作」「入手の実装までの暫定の操作」（D-A3）。作成過程・将来の予定の記述 |
| D-B2 | `GameDebugController.cpp`・`GameDebugUi.cpp`・`GameDebugUi.h` | 「13.8の例外：参照先の検査と登録の並びは、PlayerCombatController::Initializeと、…だけが違う」「3つの関数は、…重複として検出されるが、例外とする（13.8）」「13.3の例外：…メンバーは28個で15個を超えるが」。規約02は、`Debug/` を、13.10で、コード指標の例外とするため（要照合）、13.8・13.3を理由にした例外の主張は、根拠が異なり、不要。`Scene` のファイルとの重複を、引き合いに出す点も、経緯の記述 |
| D-B3 | `FreeCamera.h` | 「影のジオラマや、GunfireLikeのデバッグ表示で」（別の試作への言及）。「ワールド距離を、根拠なくメートルとは呼ばない」（作成時の指示の転記とみられ、コードの説明ではない） |
| D-B4 | `GameDebugUi.cpp` | ウィンドウ名「Minimal Game Scene」、部屋数・ウェーブ数の直書き、Insertの案内の欠落（D-A2） |
| D-B5 | `DebugLineRenderer.cpp` | 「BasicMeshRendererと同じ手順にする」（他ファイルの実装との比較で、現在の事実の説明ではない） |
| D-B6 | `FreeCamera.h`・`FreeCamera.cpp` | 「左Shift」（D-A4）、「FpsCameraと同じ」（D-A5。他クラスの値との対応づけ） |
| D-B7 | `CollisionDebugView.cpp` | 「ステージの奥行き（約20）」（D-A9） |

## 3. 規約違反

### D-C1 `{}` の省略（規約02の4節。12月1日の改訂後の未適用）
- `CollisionDebugDrawer.cpp`: `Draw` の `for(...){ lineRenderer.DrawLines(...); }`、`FindOrAddBatch` の `if(...){ return batch.points; }`。
- `CollisionDebugView.cpp`: `Draw` の `if(m_shotTraceRemainingSeconds > 0.0f){ m_drawer.AddLine(...); }`。

### D-C2 1行の `if` の書式の不統一（規約02の4節。要照合）
- 同じ1文の条件でも、`if(cond)return;`（空白なし）と、`if(cond) 文;`（`)` の後に空白）が混在する。`GameDebugController.cpp` の `UpdateCommands`・`UpdateDodgeJudge`、`GameDebugUi.cpp` の `Draw` は、空白あり。`ShadowDepthViewer.cpp`・`FreeCamera.cpp` は、空白なし。
- `GameDebugController.cpp` の `UpdateCommands` に、空行が、連続して2行ある（F9とInsertの間）。

### D-C3 `switch` の字下げ（規約02。要照合）
- `CollisionDebugDrawer.cpp` の `AddWorld`、`GameDebugUi.cpp` の3つの関数（`GetActionStateName`・`GetJudgeResultName`・`GetRoomPhaseName`）: `case` が、`switch` と同じ字下げで、`case` の本文（`AddSphere(...)`・`return ...`・`break;`）も、字下げがない。コメントだけが、字下げされている。

### D-C4 includeの用途コメント（規約02の3節・9節）
- `GameDebugUi.cpp` の `#include "imgui.h"`: 用途コメントがない。外部ライブラリのincludeは、他のファイルで、用途を書いている。
- 先頭コメント・関数コメントの欠落は、見つけていない。

### D-C5 `[[nodiscard]]` の不統一（Frameworkの C9 と同じ）
`DebugLineRenderer::Initialize` と `CollisionDebugView::Initialize` は、成否を返すが、前者は `[[nodiscard]]` がない（後者は、ある）。

### D-C6 命名（規約03。要照合）
- `GAME_DEBUG_INFO` の28個のメンバーは、全て、規約どおりの `lowerCamel`。
- `CollisionDebugDrawer.cpp` の `ns_PI`・`ns_BOX_EDGES` などの、無名namespaceの定数は、`ns_` つきで、規約どおり。
- 略語始まりの変数・引数は、見つけていない。

## 4. 良い点（記録）
- `CollisionDebugDrawer`・`CollisionDebugView`・`DebugLineRenderer`・`ShadowDepthViewer`: 役割・引数・戻り値・失敗時の扱い・描画Stateの責務（呼出側か、このクラスか）が、Header・cppの両方で、明確。作成の経緯の記述が、ほぼない。
- `DebugLineRenderer`: 奇数個の端点の扱い、頂点Bufferの容量での分割（偶数を保つ理由）、`Map` の `DISCARD` の理由が、明記されている。
- `ShadowDepthViewer`: `Viewport` と `t0` のSRVを、描画後に戻す理由（深度パスで、同じTextureを書き込むため）が、明記されている。
- `GameDebugController`: 「読み取りだけを行う」参照と、変更する参照の区別、F10・F12を割り当てない理由が、明記されている。

## 5. 05・06への反映が必要な点
- デバッグ操作: F1（Capture）・F2（Title）・F3（Collision可視化）・F4（部屋の再開）・F5（確認用のダメージ）・F6（HP全回復）・F7（確認用の攻撃の予告）・F8（回復アイテム+1）・F9（一撃で倒す設定）・F11（現在のウェーブを飛ばす）・Insert（弾薬を消費しない設定）。F10・F12は、割り当てない。F1・F2・F4は、`GameDebugController` ではなく、呼出側が処理する。
- Collision可視化: レイヤーの色は、STATIC=緑、PLAYER=青、ENEMY=赤、PLAYER_ATTACK=黄、ENEMY_ATTACK=桃、その他=白。球は、3つの大円（各16分割）、AABBは、12本の辺。視線のRayは、最大100まで調べ、命中しない場合は、30の長さで表示。命中点に十字（中心から端まで0.2）と、法線（長さ0.5）。弾道は、0.15秒表示。描画中は、深度比較を切る。
- `DebugLineRenderer`: 動的頂点Buffer（最大2048頂点＝1024本）。色は、描画1回につき1色。Render Pass・Depth・Blendは、呼出側が設定する。
- `FreeCamera`: 移動速度6、Shiftで4倍（左右どちらでも）、W/Sで前後、A/Dで左右、E/Qで上下。初期位置は(0,2,-6)。Captureが有効な間だけ動く。
- `ShadowDepthViewer`: `Shaders/ShadowDepthViewVS.cso`・`ShadowDepthViewPS.cso` を読む。全画面三角形で、シャドウマップを、近いほど暗く、遠いほど明るく、画面の隅へ表示（既定256pixel四方）。
- 依存関係（06）: `Debug` は、`Framework`（Collision・DirectX・Input・3D）と、`Scene/Common`（Combat・Enemy・Player・Stage・Weapon）に、依存する。

## 6. 推奨する進め方
1. 手元の全検索: D-A1（`FreeCamera`・`ShadowDepthViewer` の呼出し元）。A36（影の一式）の判断と、あわせて決める。
2. コメントの修正（挙動を変えない）: D-B1〜D-B7、D-A2（案内文の更新）、D-A3・D-A4・D-A9。`Debug` の4ファイル以内ずつに分ける（規約01の2章）。
3. 整形（別タスク）: D-C1〜D-C5。D-C2・D-C3は、規約の書式の規定との照合が先。
4. 承認が必要な判断: D-A3（F7・F8を残すか）、D-A5・D-A6・D-A11（重複の整理を、Frameworkの重複解消とあわせて行うか）。
