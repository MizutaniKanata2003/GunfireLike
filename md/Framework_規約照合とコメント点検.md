# Framework 規約照合・コメント点検（途中版：89ファイル中18ファイル読込）

作成日: 2026-12-03 / 基準: GitHub `MizutaniKanata2003/GunfireLike` ブランチ `ShadowTask`（基準コミットSHAは未確定）
照合した規約: 規約01_運用ルール_v2.0、規約02_コーディング規約_v2.0、規約03_命名規則_v2.0（規約の本文は、今回は再読込していない。以前の点検で用いた基準に従う。規約03の個別の条文との照合が必要な項目は、「要照合」と記す）
本書は点検の記録であり、コード・企画書・規約の変更を含まない。対応は、ユーザーの承認後に、別タスクとして行う。

## 0. 読込状況（重要）

`Source/Framework/` は、`Tools/CodeMetricsOutput/files.csv` で、89ファイル（`Imgui/` の外部ライブラリ、`Shaders/` のHLSLは含まない）。**今回読んだのは、18ファイルだけ**（約2割）。残りの71ファイルは、未読で、本書の指摘には含まれない。未読のファイルを、「問題なし」とは扱わない。

### 読んだ18ファイル
- `SceneParts`: `LoadingScreen.h`・`LoadingScreen.cpp`・`FadeOverlay.cpp`
- `Etc`: `Logger.cpp`・`FrameMonitor.h`・`MathTypes.h`・`GameTimer.h`・`GameTimer.cpp`・`GameObject.h`・`InitCheck.h`・`AppConfig.h`
- `Audio`: `AudioSystem.h`・`AudioSystem.cpp`
- `Input`: `InputSystem.h`・`InputSystem.cpp`
- `Collision`: `CollisionWorld.h`・`CollisionShapes.h`
- `DirectX`: `GraphicsSystem.h`

### 未読の71ファイル（ディレクトリ別）
- `2D`（9）: `HudCanvas`・`HudRect`・`HudRenderer`・`HudSpriteRenderer`・`HudTextRenderer`
- `3D`（29）: `BasicColorPipeline`・`BasicMeshRenderer`・`ObjModelRenderer`・`PrimitiveMeshFactory`・`ShadowLitPipeline`・`ShadowModel`・`ShadowModelRenderer`・`SkinnedAnimationLoader`・`SkinnedAnimationPlayer`・`SkinnedModelLoader`（474行）・`SkinnedModelRenderer`・`StaticModelLoader` の cpp・h、`CameraMatrices.h`・`SkinnedAnimationData.h`・`SkinnedModelData.h`・`StaticMeshData.h`・`StaticModelData.h`
- `Collision`（5）: `CollisionMath`・`CollisionResolver`（cpp・h）、`CollisionWorld.cpp`
- `DirectX`（24）: `GraphicsSystem.cpp`・`RenderStateSet`・`ShadowPass`・`ShadowMap`・`ShadowLight`・`TextureLoader`・`ShaderBinaryLoader`・`SamplerFactory`・`MeshBuffers`・`GraphicsErrorLog` の cpp・h、`ConstantBuffer.h`・`GraphicsConstants.h`・`ShadowConstants.h`・`VertexFormat.h`・`ViewportArea.h`
- `Etc`（1）: `Logger.h`
- `Input`（2）: `FpsCamera`（cpp・h）
- `SceneParts`（1）: `FadeOverlay.h`
- 対象外: `Imgui/`（外部ライブラリ）、`Shaders/`（HLSL）。`ImGuiManager` の所在は、未確認

## 1. 挙動・設計に関わる点

| ID | 重要度 | 内容 | 根拠 | 対応案 |
|---|---|---|---|---|
| A1 | 中 | `Logger::Write` が、改行を付けていない可能性がある | `Logger.cpp`: コメントは「[Level][Category] と半角空白、本文、改行の順で連結」と書くが、実際の連結は `log_message += L"";`（空文字列）。`OutputDebugStringW` は改行を付けないため、出力ウィンドウで、複数のログが1行につながる可能性がある（実機の確認は未実施。`AudioSystem` は、各文字列の末尾に `\n` を付けて、`OutputDebugStringW` を直接呼ぶ） | 意図を確認し、`L"\n"` にするか、コメントを直す |
| A2 | 中 | `AudioSystem` が、`Logger` を通さず、`OutputDebugString` を直接呼ぶ（約15か所） | `AudioSystem.cpp` の `Initialize`・`Update`。分類・重要度のない、書式の異なるログになる | `Logger::Write`（`e_AUDIO`）へそろえる |
| A3 | 中 | `AudioSystem.cpp` に、ほぼ同じ形の関数が11個ある | BGM 4つ（`PlayTitleBgm` ほか）が、音声データ・音量だけ違う同一手順。SE 7つも同様。規約02の13.8（`CodeMetrics` の重複14件の候補） | 表（音声・音量の組）と、共通の補助関数にする |
| A4 | 低 | 未使用の可能性のある音声関数 | `PlayShopBgm`・`PlayResultBgm`（`ResultScene` は、`ButtonMenuFlow` 経由で、タイトルのBGMを使う）。`PlayWarpSe`・`PlayPurchaseSe`・`PlayDamageSe`・`PlaySpecialSe`・`PlayEnemyDefeatSe`・`PlayLowHpSe` も、Scene側の読込範囲で、呼出しを見つけていない（リポジトリ全体の検索は、未実施） | 全検索し、未使用の関数と音声ファイルの扱い（β版の音の整理）を、ユーザーが判断 |
| A5 | 低 | 起動時に、全音声（BGM 4＋SE 7）を、同期で読み込む。1つでも失敗すると、起動が失敗する（`main.cpp` は、Audio失敗で-4） | `AudioSystem::Initialize` | 現状の仕様として、05に記載。起動時間の実測は、未実施 |
| A6 | 中 | `FadeOverlay::Initialize` は、画像（`FadeBlack.png`）の読込に失敗すると、全体を失敗にする。`LoadingScreen` は、画像が読めなくても、続行する | `FadeOverlay.cpp` と `LoadingScreen.cpp` の違い。`SceneManager` が、フェードの失敗で起動できなくなる | どちらかにそろえる（判断が必要） |
| A7 | 低 | `FadeOverlay::StartFadeOut` / `StartFadeIn` は、現在のAlphaの連続性を保たない（切替の瞬間に、Alphaが0または1へ飛ぶ） | コメントに「現在Alphaの連続性は保持しない」 | 現状の仕様として、05へ記載。見た目に違和感があれば、改善 |
| A8 | 低 | 経過時間の初期化に、Alphaの定数を使っている | `FadeOverlay.cpp`: `m_elapsedTime = ns_FULLY_TRANSPARENT_ALPHA;`（コメントは、「経過時間を0へ戻す代入にも既存コードで使う」）。名前と用途が合わない（規約02の13.4・規約03） | 0の定数を、別に用意する |
| A9 | 低 | FPSを測る処理が、2つある | `GameTimer`（`GetFrameRate`。1秒ごとの平均）と、`FrameMonitor`（0.5秒ごとの平均をタイトルへ表示）。`GetFrameRate` の呼出し元は、未確認 | 全検索し、未使用なら削除 |
| A10 | 低 | `GameObject.h` が、未使用の可能性がある | Sceneの派生は `IScene` で、`GameObject` の派生クラスを、読んだ範囲に見つけていない（`Scene/Common` 全79ファイル・`GameScene`・`TitleScene`・`ResultScene` を読了）。`Initialize`・`Init` の両方を持つ。コメントは、「二つの入口を統合・削除する変更もしない」 | 全検索し、未使用なら削除（規約02の13.4。vcxprojの更新を伴う） |
| A11 | 中 | `MathTypes.h` が、DirectXTKの `Audio.h`・`SpriteBatch.h`・`SpriteFont.h` を、全ての利用ファイルへ、持ち込む | `MathTypes.h` のincludeと、コメント「依存分割・外部識別子の改名は今回のコメント整理に含めない」。数学だけが必要なファイルも、音声・文字のHeaderに依存する。ビルド時間と依存の広がりに影響 | 分割案（数学・COM・描画・音声）を、別タスクで判断 |
| A12 | 低 | `InputSystem`: フォーカスを失うと、マウスのCaptureが解除され、自動では戻らない | `OnWindowMessage` の `WM_KILLFOCUS`。再開は、F1（`GameSession`）か、Sceneの再開始 | 現状の仕様として、05に記載 |
| A13 | 低 | `ns_TWO_PI` が、3か所に定義されている | `LoadingScreen.cpp`・`EnemyAnimationTable.h`・`WeaponSystem.cpp`。`MathTypes.h` は `XM_2PI` を公開している | `XM_2PI` を使う |

## 2. 古い・実態と合わないコメント（経緯・作成過程の記述）

規約01の2章・規約02の9節は、コメントを、現在の事実の説明にとどめ、作成過程・変更の経緯・将来の予定を書かないと定める。次のファイルに、該当する記述が多数ある。

| ID | ファイル | 記述の種類 |
|---|---|---|
| B1 | `GameTimer.cpp`・`GameTimer.h` | 「既存方式を維持」「差を取る前のキャストには変更しない」「演算型、キャスト位置、適用順、集計区間のリセット方式は変更しない」。変更しないことの宣言が、複数 |
| B2 | `AppConfig.h` | 「公開名・型・値は変更しない」「既存設定」「既存値を維持」「1280×720を採用した経緯は未確認」「0.1の採用経緯は未確認」「今回は改名せず…別工程」 |
| B3 | `Logger.cpp` | 「重要度・分類・出力文字列を維持し、整形とコメントだけを整理する」「既存の英字表記」「既存のUnknown表記」 |
| B4 | `InputSystem.cpp` | 「既存の処理順と副作用を説明する」「既存方式を維持」「既存の整数中央」 |
| B5 | `AudioSystem.h`・`AudioSystem.cpp` | 「既存順序で終了」「既存実装を維持」「既存のデバッグ出力」「既存どおりResetを試行」「既存の音量・Pitch 0・Pan 0」。各Play関数の先頭の説明が、ほぼ同文 |
| B6 | `FadeOverlay.cpp` | 「既存の数値・計算式を維持し」「既存制限」「既存コード」「既存値」「残るフェードイン経路では」 |
| B7 | `GraphicsSystem.h` | 「Flip Modelへの変更は今回行わない」 |
| B8 | `MathTypes.h` | 「今回のコメント整理に含めない」「元の外部型名を維持する別名」。関数のコメントに、「HudTextRendererでは…」「スキニングで…」と、利用先を書く（利用先が変わると、実態と合わなくなる） |
| B9 | `LoadingScreen.h`・`.cpp` | 「…を仮値」（C1）。H・Iの記録（表示の進行速度2.0/秒、完了までの動き）は、コードと一致 |
| B10 | `GameObject.h` | 「統合・削除する変更もしない」「破棄要求フラグのリセットは行わない」など、実装していないことの列挙が多い |

## 3. 規約違反

### C1 暫定的なコメント（規約02の9節）
`LoadingScreen.cpp`（「数値と画像の配置は、このファイルの定数にまとめた仮値」「見た目を確認して調整する仮値」）、`FrameMonitor.h`（`ns_LOW_FPS` の「仮値」）。

### C2 `{}` の省略（規約02の4節。12月1日の改訂後の未適用）
`FrameMonitor::EndFrame` の `if(...){ UpdateTitle(); }` と `if(...){ WriteSlowFrameLog(...); }`、`WriteSlowFrameLog` の `if(...){ longest_index = phase_index; }`、`InitCheck::Succeeded` の `if(!isSuccess){ Logger::Write(...); }`、`LoadingScreen::Update` の `if{...}else if{...}`（各分岐が1文）。

### C3 先頭コメントの欠落（規約02の9節）
- `AudioSystem.cpp`: 各 `Play...Bgm` の `if(!m_impl->m_BGMInstance)return;`。
- `LoadingScreen.cpp`: `Update` の `if(m_state == ...)`・`else if`。

### C4 includeの用途コメント（規約02の3節・9節）
- `AudioSystem.h`: `#include <memory>`。
- `AudioSystem.cpp`: `<windows.h>`・`<exception>`・`<memory>`・`<Audio.h>`。
- `GameTimer.h`: `<algorithm>` は、用途あり（`SetTimeScale`）。
- `GameTimer.cpp`: `#include "../H/AppConfig.h"` が、相対パス。他は `Framework/...` の完全なパス。

### C5 Header内のロジック（規約02の8節）
条件分岐・繰り返し・計算・複数文を含む関数が、Headerにある。
- `FrameMonitor.h`: クラス全体（`Initialize`・`BeginFrame`・`EndPhase`・`EndFrame`・`UpdateTitle`・`WriteSlowFrameLog`）が、Header内。cppがない（183物理行、うち、コードは106行）。
- `InputSystem.h`: `IsKeyTriggered`（2つの判定の組合せ）、`GetCursorClientPosition`（3文）。
- `GraphicsSystem.h`: `ClearDepth`（`if` と呼出し）。
- `InitCheck.h`: `Succeeded`（`if`）。
- `GameTimer.h`: `SetTimeScale`（`std::max` による計算）。
cppへの移動は、別タスク（ファイル追加と、プロジェクト登録を伴う）。

### C6 命名（規約03。要照合）
- `AppConfig.h`: 名前空間 `Config`（大文字始まりのCamelCase）と、`ns_` のない定数（`WINDOW_WIDTH` など）。コメントは、「命名例外」と宣言している。規約に、命名の例外を認める条文があるかの照合が必要（コード指標の例外は、`main.cpp` と `Debug/` だけ。規約02の13.10）。
- 列挙型の名前: `e_LogLevel`・`e_LogCategory`・`e_RenderPass` は、型名に `e_` が付く。他の列挙型は、`FRAME_PHASE`・`LOADING_STATE`・`COLLISION_SHAPE_TYPE` などの大文字。型名の表記が不統一。
- 初期化関数の名前: `GraphicsSystem::Init`（成否を返す）に対して、`AudioSystem::Initialize`・`LoadingScreen::Initialize`・`FadeOverlay::Initialize`・`InputSystem::Initialize`（`AudioSystem` と `LoadingScreen` は、成否を返す）。`IScene.h` のコメントは、`Initialize` を「失敗しない初期状態の準備」、`Init` を「失敗する可能性のある初期化」と定義している。この区別が、Frameworkと `Scene/Common` の一部（`ModelRegistry`・`ExitDoor`）で、守られていない。

### C7 重複（規約02の13.8）
A3（`AudioSystem` の11関数）、A13（`ns_TWO_PI`）。

### C8 規模（規約02の13節）
読んだファイルは、全て、基準内（最大は `AudioSystem.cpp` 359物理行）。関数の長さ・ネスト・引数の数は、基準内（`AudioSystem::Initialize` は、50行以内）。

## 4. 良い点（記録）
- `CollisionWorld.h`・`CollisionShapes.h`: 形状・レイヤー・結果の型と、問い合わせの契約（命中の同距離の扱い、識別値を再利用しないこと、更新の失敗条件）が、明確で、コメントと実態が一致している。
- `LoadingScreen`: 状態の遷移（開始前・読込中・確認待ち・完了・失敗）、「工程の間に、必ず1回描画する」規則、失敗時のログが、ヘッダーに、明記されている。05の記述（スペースか10秒で完了）と一致。
- `InitCheck`: 失敗を、1か所でログへ出す補助。`ButtonMenuView::Initialize` が使っている。

## 5. 05_現状リファレンスへの反映が必要な点
- 音声: BGM 4種（Title・Shop・Game・Result）、SE 7種（Gun・Warp・LowHp・Purchase・Damage・Special・EnemyDefeat）。音量は、BGMが0.40〜0.45、SEが0.65〜0.80。起動時に全て同期で読み込む（失敗すると、起動に失敗）。
- ログ: `Logger` は、`OutputDebugStringW`（デバッガーの出力）だけに書き、ファイルへは保存しない（G3の記載と一致）。重要度は3段階（Info・Warning・Error）、分類は6種（Asset・Graphics・Scene・Audio・Input・Game）。
- 低FPSのログ: 1フレームが30FPS相当（約33.3ms）より長い時、段階ごとの内訳をWarningで出す。出力は、最短1秒に1回。FPSは、0.5秒ごとにWindowのタイトルへ表示する。
- 描画: 3D・HUD・文字は、BackBufferの内側の16:9の領域（Viewport）へ描き、比率が違うWindowでは、領域の外を黒帯にする。`Present(1,0)`（垂直同期あり）。
- Window設定: 初期のクライアント領域は1280×720、タイトルは「GunfireLike DX11」。1フレームの経過時間の上限は0.1秒（`TimeScale` を掛ける前）。
- 入力: キーは `GetKeyboardState`、マウスのボタンもキー状態（`VK_LBUTTON` など）で判定する。Captureが有効な間は、カーソルを隠し、中央へ戻す。フォーカスを失うと、Captureは解除される。ホイールの回転量を取得する関数は、あるが、使用箇所は、未確認。
- 読込画面: 右下のバー（420×28）。表示は、最大で、1秒に満タンの2倍の速さ（最短0.5秒で満タン）。確認待ちの文字は、1.2回/秒で点滅。

## 6. 推奨する進め方
1. 残り71ファイルの点検の続行（今回は、約2割）。優先は、`2D`（HUD）、`3D` のレンダラー・Loader、`DirectX`（`GraphicsSystem.cpp`・`TextureLoader.cpp`）、`FpsCamera`、`CollisionMath`・`CollisionResolver`・`CollisionWorld.cpp`、`Logger.h`、`FadeOverlay.h`。
2. 承認が必要な判断: A1（ログの改行）、A6（フェードの画像の失敗の扱い）、A11（`MathTypes.h` の分割）、C6（命名の例外と初期化関数の命名）。
3. 承認が不要なコメントの修正: B1〜B10（コードの挙動を変えない）。コードファイルが5ファイル以上になる場合は、規約01の2章により、タスクを分ける。
4. 別タスク: C2〜C5（整形・コメント・Headerの整理）、A3・A13（重複の解消）、A4・A9・A10（未使用の確認と削除）。
