# 06-3 Debug・Scene共通（Core・UI） 役割と依存関係

基準: GitHub `ShadowTask` ブランチ。各Headerの先頭コメントと、include・公開APIの宣言から記述する。
範囲: `Source/Debug`（7ファイル）、`Source/Scene/Common/Core`、`Source/Scene/Common/UI`。`Scene/Common` の `Camera`・`Combat`・`Object`・`Stage` は06-4に、`Enemy`・`Player`・`Weapon`・`Reward`・`Shop` は06-5に、`GameScene`・`TitleScene`・`ResultScene`・`main` と依存の総括は06-6に載せる。
記述の根拠: Headerを読んだ範囲。`FreeCamera`・`ShadowDepthViewer` は、Headerを今回は読まず、旧 `07_影の基盤_役割と依存関係.md`（cppを読んだ記録。2026-12-05版）による。cppだけが持つ依存は、06-6の総括で、`rules.csv` のD1・D2と照合する。

## 1. 層と依存の向き

- `Debug` は、`Framework`・`Scene` の一部に依存する。`GameDebugController`・`GameDebugUi` は、`Scene/Common` のHeader（`JustDodgeJudge`・`PlayerController`・`RoomController`）をincludeする。
- `Scene` は、`#ifdef _DEBUG` の中でだけ `Debug` をincludeする（規約02の10節。規約チェックのD2は、`#ifdef` の外のincludeを数える）。
- `Scene/Common/Core` は、`Framework/SceneParts/H/FadeOverlay.h` に依存する。`Scene/Common/UI` は、`Framework` の2D・DirectX・Input に依存する。
- `Framework` は、`Debug`・`Scene` をincludeしない。

## 2. Debug

### 2.1 一覧

| ファイル | 種別 | 役割 |
|---|---|---|
| `DebugLineRenderer.h/.cpp` | クラス | 線分の組を、Line Listで描画する。`BasicColorPipeline` を所有する |
| `CollisionDebugDrawer.h/.cpp` | クラス | Collisionの形状・Rayなどを、色ごとの線分の端点へ変換して蓄え、`DebugLineRenderer` で描画する |
| `CollisionDebugView.h/.cpp` | クラス | Collisionの可視化（登録中のColliderの線・視線のRayの結果・直近の弾道）の表示の切替と描画 |
| `GameDebugController.h/.cpp` | クラス・構造体 | デバッグ操作（F3・F5・F6・F9・F11・Insert）、直近の判定結果の記録、デバッグUIの情報の組立 |
| `GameDebugUi.h/.cpp` | クラス・構造体 | ゲーム画面のデバッグ情報を、ImGuiで、読み取り専用の一覧として表示する |
| `FreeCamera.h/.cpp` | クラス | 自由に飛び回るデバッグ用カメラ（旧07による） |
| `ShadowDepthViewer.h/.cpp` | クラス | シャドウマップの深度を、画面の隅の正方形へ描く（旧07による） |

### 2.2 線の描画と可視化

- **`DebugLineRenderer`**: `Initialize(GraphicsSystem&)`、`DrawLines(graphicsSystem,points,color,camera)`、`Uninit`。2点ずつを1本の線分とし、描画ごとに1色。動的な頂点Bufferを、容量ごとに分けて描く。Render Pass・Depth・Blendは、呼出側が設定する。`Initialize` の戻り値に、`[[nodiscard]]` が付いていない。
- **`CollisionDebugDrawer`**: `Clear`・`AddLine`・`AddSphere`（3つの大円）・`AddAABB`（12本の辺）・`AddCross`・`AddWorld(CollisionWorld)`・`Draw(graphicsSystem,lineRenderer,view,projection)`。毎フレーム `Clear` して作り直す使い方を想定する。
- **`CollisionDebugView`**: `Initialize(GraphicsSystem&)`（`[[nodiscard]]`）、`Uninit`、`Update(deltaTime)`、`UpdateRay(FPSCamera,CollisionWorld)`、`NotifyShot(traceEnd)`、`ToggleVisible`、`Draw(graphicsSystem,collisionWorld,camera,cameraMatrices)`、`IsVisible`・`HasRayHit`・`GetRayHit`・`GetRayHitInfo`。表示中だけ、視線のRayと、直近の弾道を描く。描画後は、深度比較を既定へ戻す。
- **依存**: `Debug` 内の `CollisionDebugView` → `CollisionDebugDrawer`・`DebugLineRenderer`。`Framework` の `Collision`・`3D`・`Etc` に依存し、`FPSCamera`・`CollisionWorld`・`GraphicsSystem` は前方宣言で参照する。

### 2.3 GameDebugController・GameDebugUI

- **`GameDebugController`**: `Initialize(links)`（`[[nodiscard]]`）、`Uninit`、`Reset`、`UpdateCommands`（F11が押されたかを返す）、`RecordJudgeResult(result)`、`DrawUI(hasWaveSpawnFailed)`。ゲームの進行・Scene遷移・Capture切替・F4の再開は担当しない。F11のウェーブを飛ばす操作は、要求を呼出側へ返す。F10・F12は割り当てない。
- **`GAME_DEBUG_CONTROLLER_LINKS`**: 借用する参照先の束。`inputSystem`・`collisionDebugView`・`playerController`・`playerHealth`・`healItems`・`playerCombat`・`roomController`・`enemyController`・`shotController`・`timeScale`。1つでも欠けていると、`Initialize` は何も登録せず `false`。
- **`GameDebugUI`**（静的）: `Draw(const GAME_DEBUG_INFO&)`。状態を持たない。ImGuiのフレーム開始後、描画データ確定前に呼ぶ。
- **`GAME_DEBUG_INFO`**: 表示する値の束（プレイヤー・敵・状態・部屋の進行・デバッグ操作・判定結果・Collision可視化）。メンバーは26個で、規約02の13.10（Debug以下の例外）に、コメントで根拠を書いている。
- **依存**: `GameDebugController.h` は、`Scene/Common/Combat/H/JustDodgeJudge.h` をincludeし、他のクラスは前方宣言。`GameDebugUi.h` は、`Scene/Common/Combat`・`Player`・`Stage` のHeaderをincludeする。

### 2.4 FreeCamera・ShadowDepthViewer（旧07による）

- **`FreeCamera`**: マウスで向きを、キーで位置を更新する。`Update(input,deltaTime)`・`GetPosition`・`GetYaw`・`GetPitch`・`GetForward`・`GetRight`・`GetViewMatrix`・`SetPosition`・`SetRotation`・`SetMoveSpeed`。操作は、W/S前後、A/D左右、E/Q上下、左Shiftで加速。マウスCaptureが有効な間だけ受け付ける。`FPSCamera` の状態には触れない。
- **`ShadowDepthViewer`**: `Initialize(device)`・`Uninit`・`IsValid`・`Draw(context,depthView,DEPTH_VIEW_PARAMS)`。頂点Bufferなしの全画面三角形で描く。Shaderは `ShadowDepthViewVS.cso`・`ShadowDepthViewPS.cso`。
- どちらも、呼出し元がない。使う予定のために残す（`UNUSED_ACCEPTED`）。

## 3. Scene/Common/Core

| ファイル | 種別 | 役割 |
|---|---|---|
| `IScene.h` | 抽象クラス | `SceneManager` が、Sceneの初期化・更新・描画・終了を呼び出すための共通インターフェース |
| `SceneManager.h/.cpp` | クラス | 現在Sceneと遷移予約Sceneを所有し、更新・描画・フェードを伴う切替・終了を管理する |

### 3.1 IScene

- **ライフサイクル**: `Initialize`（失敗しない初期状態の準備。戻り値なし）、`Init`（Assetの読込など、失敗しうる初期化。成否をboolで返す）、`Update(deltaTime)`、`Draw`、`Finalize`。規約03の7節の契約と同じ。
- **契約**: `Init` が `false` を返した後も、`SceneManager` は `Finalize` を呼ぶ。部分初期化の状態から、終了できること。デストラクターは仮想で、`Finalize` を自動では呼ばない。

### 3.2 SceneManager

- **主なAPI**: `Initialize(inputSystem,graphicsSystem,audioSystem)`、`Update(deltaTime)`、`Draw`、`Finalize`、`RequestSceneChange<TScene>()`（テンプレート）。
- **契約**: Sceneの予約と、実際の切替を分ける。`RequestSceneChange` は、`TScene(*this,input,graphics,audio)` を生成して予約するだけで、`Initialize`・`Init` は実行しない。`Update` は、Scene更新・遷移開始・フェード更新・黒画面での切替を、この順で行う。フェードの再生中は、現在Sceneの `Update` を呼ばない。遷移先の `Init` が `false` の場合は、一時Sceneを `Finalize` し、現在Sceneを保持して、フェードインを開始する。
- **所有**: 現在Scene・予約Sceneを `std::unique_ptr<IScene>` で所有する。Input・Graphics・Audioは、所有せず、Sceneへ渡す参照先として保持する。`FadeOverlay`（`Framework/SceneParts`）をメンバーとして持つ。
- **依存**: `FadeOverlay.h`、`IScene.h`、`<memory>`。`AudioSystem`・`GraphicsSystem`・`InputSystem` は前方宣言。
- **注意**: 遷移先のSceneのHeaderは、各Sceneのcppが、`RequestSceneChange<T>()` のために include する（規約チェックのD1の許可。M24）。

## 4. Scene/Common/UI

### 4.1 一覧

| ファイル | 種別 | 役割 |
|---|---|---|
| `ButtonMenuScene.h/.cpp` | クラス | ボタン1つのメニュー画面のSceneの共通部分。`IScene` の各関数の実装と、`ButtonMenuFlow` の所有を持つ。`TitleScene`・`ResultScene` が基底として使う |
| `ButtonMenuFlow.h/.cpp` | クラス | メニュー画面の初期化・決定の入力の判定・描画・終了の流れ。初期化の成功後に、マウスキャプチャの解除とタイトルBGMの再生を行う |
| `ButtonMenuView.h/.cpp` | クラス・構造体 | 背景・見出し・ボタン1つの画像と、操作の案内の文字の、描画Resourceと、ボタンの判定・描画 |
| `UiButton.h/.cpp` | クラス `UIButton` | 矩形のボタン1つの、当たり・ホバー・クリックの判定（基準Canvas座標） |
| `UiLayout.h` | 構造体・定数 | 画像で描くUIの配置表。HUD・報酬・ショップ・タイトル・リザルトの画像のパスと、位置・大きさ |
| `GameInputHelper.h` | namespace `GAME_INPUT_HELPER` | カーソルの座標変換と、数字キーの判定。報酬選択・ショップ・武器の持ち替え・メニューが共有する |

### 4.2 ボタン1つのメニュー

- **`ButtonMenuScene`**（基底クラス）: 画面ごとの違いは、2つの純粋仮想関数だけ。`GetMenuConfig`（画面の構成 `BUTTON_MENU_CONFIG` を返す）と、`RequestNextScene`（決定された時の遷移先の予約）。コンストラクターで、`SceneManager`・`InputSystem`・`GraphicsSystem`・`AudioSystem` の非所有参照を受ける。`Init` は、メニュー画面の初期化に成功した後で、マウスキャプチャを解除し、BGMを再生する。失敗した場合は、`Finalize` の後に `false`。
- **`ButtonMenuFlow`**: `Init(graphics,input,audio,config)`（`[[nodiscard]]`）、`Uninit`、`Update(input,graphics)`（決定されたかを返す。ボタンのクリック、または `Enter` のトリガー）、`Draw`。タイトルとリザルトは、同じタイトルBGMを使う。継承は使わず、`ButtonMenuView` をメンバーとして持つ。
- **`ButtonMenuView`**: `Initialize(graphics,config)`（`[[nodiscard]]`）、`Uninit`、`UpdateButton`、`Draw`。`HUDSpriteRenderer`・`HUDTextRenderer` を所有する。画像の読込の失敗は、その画像だけを描かず、全体の失敗にはしない。描画後は、Render Passを `e_OPAQUE` へ設定する。
- **`BUTTON_MENU_CONFIG`**: `sceneName`・`background`・`logo`・`button`（`UI_IMAGE_LAYOUT`）、`buttonHoverPath`、`guideText`。文字列は、静的な文字列定数を指す。

### 4.3 配置表と入力補助

- **`UI_IMAGE_LAYOUT`**: `texturePath`・`position`・`size`。基準Canvas（1280×720）の座標。
- **配置の namespace**: `HUD_LAYOUT`（照準・HPバー・弾薬・通貨・低HP警告・速度線・被弾のフラッシュ）、`REWARD_LAYOUT`（背景・カード3枚）、`SHOP_LAYOUT`（パネル・行・ボタン15個）、`TITLE_LAYOUT`、`RESULT_LAYOUT`。画像は、`Assets/Textures/UI/`。
- **`GAME_INPUT_HELPER`**: `ConvertCursorToCanvas(input,graphics)`（描画先の大きさが無効なら、Canvasの外の位置を返す）、`FindTriggeredNumberKey(input,count)`（数字キー `1` から順に調べる）、`ns_SHOP_SWITCH_KEY`（`U`）。
- **依存**: `GameInputHelper.h` は、`HUDCanvas.h`・`GraphicsSystem.h`・`InputSystem.h`・`MathTypes.h`。`ButtonMenuView.h` は、`HUDSpriteRenderer.h`・`HUDTextRenderer.h`・`UIButton.h`・`UILayout.h`。

## 5. 既知の差異（Headerの記述と現行コード）

| 場所 | 内容 | 対応の工程 |
|---|---|---|
| `UiButton.h`・`UiLayout.h`・`GameDebugUi.h` | クラス名は `UIButton`・`GameDebugUI`、構造体の名前空間は `HUD_LAYOUT` で、ファイル名が `Ui`。includeは `UIButton.h`・`UILayout.h` の大文字で、実際のファイル名と、大文字小文字が違う | M39（ファイル名の改名） |
| `DebugLineRenderer::Initialize` | 戻り値に `[[nodiscard]]` が付いていない | M41 |
| `GameInputHelper.h` | `HudCanvas` と書いたコメントがある（現行のクラス名は `HUDCanvas`） | コメントの修正 |
| `ButtonMenuFlow::Init`・`GameDebugController::Initialize` ほか | 名前が規約03の7節と合う（Scene以外は `Initialize`）かの確認が必要。`ButtonMenuFlow::Init`・`ButtonMenuView` は `Init`／`Initialize` が混在する | M39（改名） |
