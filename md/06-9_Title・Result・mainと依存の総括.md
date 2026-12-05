# 06-9 Title・Result・main と依存の総括

基準: GitHub `ShadowTask` ブランチ。各Header・`main.cpp` の先頭コメントと、include・公開APIの宣言から記述する。
範囲: `Source/Scene/TitleScene`・`ResultScene`（各1 Header）、`Source/main.cpp`、`Source/pch.h`・`pch.cpp`。06-1〜06-8 の層の総括と、反映した訂正の一覧を加える。
記述の根拠: 上記のHeaderと `main.cpp` を全て読んだ。他のcppは読んでいない。`rules.csv` のD1・D2との照合は、CodeMetricsの実行結果が必要で、このアシスタントは実行していない。照合は、ユーザーが行う。

## 1. TitleScene・ResultScene

- **`TitleScene`**（`TitleScene.h/.cpp`）: `ButtonMenuScene`（06-3）を継承する。`TITLE_SCENE_CONFIG::ns_MENU_CONFIG`（`BUTTON_MENU_CONFIG`）で、Sceneの名前・背景・ロゴ・開始ボタンの画像（`TITLE_LAYOUT`）・操作の案内の文字列を与える。`GetMenuConfig`（`override`）で構成を返し、`RequestNextScene`（`override`。cppで定義）で、`GameScene` への遷移を予約する。生成関数は、基底のものを `using` で使う。
- **`ResultScene`**（`ResultScene.h/.cpp`）: 同じ構造。`RESULT_SCENE_CONFIG::ns_MENU_CONFIG` で、背景（`TITLE_LAYOUT` と同じ画像）・見出し・タイトルへ戻るボタン（`RESULT_LAYOUT`）を与え、`RequestNextScene` で `TitleScene` への遷移を予約する。プレイの結果の数値は表示しない。リザルト専用のBGMはなく、基底が再生するBGMは、タイトルのBGMになる。
- **契約**: ISceneの各関数・画像と文字の描画Resource・ボタンの判定・開始時の入力とBGMの設定は、基底の `ButtonMenuScene` と `ButtonMenuFlow` が担当する。Scene切替とフェードは `SceneManager` に任せ、共有Systemは所有しない。
- **確認できた構造**: `GameScene` は、`ButtonMenuScene` を使わず、`IScene` を直接継承する。

## 2. main.cpp・pch

### 2.1 main.cpp

- **役割**: Windowsアプリケーションの起動・メッセージ転送・フレーム処理・明示的な終了を担当する。`GraphicsSystem`・`InputSystem`・`AudioSystem`・`GameTimer`・`ImGuiManager`・`FrameMonitor`・`SceneManager` を、`WinMain` のローカルで保持する。
- **`WindowProcedure`**: 入力 → ImGui（`Capture` 中は転送しない）→ `WM_SIZE`（`GraphicsSystem::Resize`）・`WM_IME_SETCONTEXT`（IMEの表示の抑止）・`WM_DESTROY` の順に処理する。`WINDOW_CONTEXT`（`inputSystem`・`graphicsSystem`）を、`GWLP_USERDATA` に登録する。
- **初期化の順序**: COM → IME無効 → Class登録 → Window生成 → `GraphicsSystem::Init` → `InputSystem::Initialize` → `AudioSystem::Initialize` → `WINDOW_CONTEXT` 登録 → `GameTimer` → `ImGuiManager::Init` → `ShowWindow` → `FrameMonitor` → `SceneManager::Initialize`。失敗の戻り値は、COM -100、Class登録 -1、Window -2、Graphics -3、Audio -4、ImGui -5。
- **フレームの順序**: メッセージ → `GameTimer`・`InputSystem`・`AudioSystem` の更新 → `Esc` で終了 → `SceneManager::Update` → `BeginFrame`（描画とImGui） → `SceneManager::Draw` → `ImGuiManager::EndFrame` → `GraphicsSystem::EndFrame`。
- **終了の順序**: `SceneManager::Finalize` → `ImGuiManager::Uninit` → `GWLP_USERDATA` 解除 → `InputSystem`・`AudioSystem`・`GraphicsSystem` の `Uninit` → Window破棄 → Class解除 → COM。
- **規約との関係**: 関数の先頭のコメントに、規約02の13.10の例外（本体が50行を超える）が、理由とともに明記されている。

### 2.2 pch.h

- 外部の重いHeader（Windows・Direct3D 11・DXGI・`wrl/client.h`・DirectXMath・C++標準ライブラリの一部）だけを入れる。自作のHeaderは入れない。設定は、`pch.cpp` を「作成」、他を「使用」、「必ず使用されるインクルード ファイル」に `pch.h` を指定する。ソースの先頭に、`#include "pch.h"` は書かない。ImGuiのソースは、PCHを使わない。

## 3. 全体の層と依存の向き

Headerの記述から確認できた、層の依存の向きは、次のとおり（上が下に依存する）。

| 層 | 内容 | 文書 |
|---|---|---|
| `main` | Window・各System・`SceneManager` の生成と、フレームの処理 | 06-9 |
| Scene | `GameScene`・`TitleScene`・`ResultScene` | 06-8・06-9 |
| GameSceneの部品 | `GameSession` と、その仲介・描画の部品 | 06-8 |
| Scene共通 | `Player`・`Enemy`・`Weapon`・`Reward`・`Shop`・`Stage`・`Combat`・`Object`・`Camera`・`UI`・`Debug`・`Core` | 06-3〜06-7 |
| Framework | 描画・`Input`・`Audio`・`Collision`・`SceneParts`・`Imgui`・`Etc` | 06-1・06-2 |

- Framework から Scene への依存は、06-1〜06-2 で読んだ Header の範囲では、確認していない（全 Header の include の網羅的な検索は、未実施）。
- Scene共通の `Weapon` は、`Framework/Input/H/FPSCamera.h`（反動の `RECOIL_PROFILE`）に依存する。`Shop`・`Reward` は、`UI` と `Weapon` または `Stage`（`RoomController`）に依存する。
- `Enemy` は、`Combat/H/JustDodgeJudge.h`・`Object/H/Transform.h`・`Object/H/CubeRendererRef.h` に依存し、`Player` は、前方宣言で参照するだけ（読み取り専用）。
- `GameScene` の部品は、`Common` の各系統を、借用で結ぶ。`Common` の系統どうしの直接の依存は、上に挙げたもののほか、`Wallet.h`（`Player`）が `EnemyWaveTable.h`（`Enemy`）に依存する（06-5・06-7）。他の組合せの網羅的な確認は、未実施。
- `Debug` への依存は、`#ifdef _DEBUG` の中だけにある（`GameSession`・`GameRenderer`・`SessionDamageFlow`・`ShotController` で確認）。

## 4. 06-1〜06-8 に反映した訂正

| 文書 | 反映した内容 |
|---|---|
| 06-1 | 「`LIGHT_CONSTANTS` はShader未接続」は誤り。`SkinnedModelRenderer` が、PS b3で使う。旧い参照（06-5の総括）を、06-9へ直した。`FadeOverlay`・`LoadingScreen` の行は、06-2の層の記述に従う |
| 06-6 | 「`ShotController.h` が指す `ShopFlow` が、現行にない」は誤り。`ShopFlow` は `GameScene/H` にあり、コメントは正しい。この行を削除し、契約に `ShopFlow`（06-8）を明記した。呼出側を、`GameSession`・`ShopFlow`・`SessionEconomyFlow` へ直した。`e_NOT_EQUIPPED` の参照の確認先を、`GameHud.cpp`・`GameHudShop.cpp` と明記した |
| 06-7 | 「3部屋×2ウェーブ」のコメントは、`StageController.h` だけ（`RoomController.h` は正しい）。`ns_SLOT_COUNT` のコメントは、攻撃状態の配列を `GameSession` のものと書くが、現行では `EnemyController` が持つ。呼出側を、`SessionDamageFlow` へ直した |
| 06-8 | 実際のcppは、`GameHud.cpp`・`GameHudShop.cpp`・`GameHudScreenEffect.cpp`。Headerのコメントの `GameHUD.cpp`・`GameHUDShop.cpp` は、大文字小文字が違う |

## 5. 未確認の項目

| 項目 | 状態 |
|---|---|
| `rules.csv` のD1・D2との照合 | 未実施。CodeMetricsの実行結果が必要で、ユーザーが行う |
| `WeaponView::DrawTuningUI` の呼出し元 | 未確認（cppを読んでいない）。`GameSession.cpp`・`GameRenderer.cpp` を、検索で確認する |
| `e_NOT_EQUIPPED` の参照 | 未確認。実在する `GameHud.cpp`・`GameHudShop.cpp` を、検索で確認する |
| `FreeCamera.h`・`ShadowDepthViewer.h` | 06-3で未読のまま。本文に、未読と記載済み |
| 06-3・06-4・06-5 の旧い参照 | 「06-5の依存の総括」「06-8の総括」のような旧い参照が残っていないか、検索で確認する（今回、本文を再確認していない） |
| cppの内容 | 06-1の `AudioSystem.cpp` を除き、未読。cppだけが持つ依存は、本文に反映されていない |
