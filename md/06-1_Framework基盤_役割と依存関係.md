# 06-1 Framework基盤 役割と依存関係

基準: GitHub `ShadowTask` ブランチ。各Headerの先頭コメントと、include・公開APIの宣言から記述する。
範囲: `Source/Framework/DirectX`（影の4ファイルを除く）、`Source/Framework/Etc`。影のファイルは、06-2の影の章に載せる。`Input`・`Audio`・`Collision`・`Imgui`・`SceneParts` は、同じ文書の後続の章に載せる。
記述の根拠: Headerを読んだ範囲。cppだけが持つ依存は、cppを読んだ範囲に限って記す。参照元の一覧は、06-5の依存の総括にまとめる。

## 1. 層と依存の向き

| 層 | 下位から上位への依存 |
|---|---|
| Etc | `MathTypes.h` は外部ライブラリ（DirectXMath・WRL・DirectXTK）だけに依存する。`InitCheck` は `Logger` に依存する。他のEtcのファイルは、Framework内の他のファイルに依存しない |
| DirectX | `MathTypes.h`（Etc）と、DirectXの他のファイル（`GraphicsSystem` が `RenderStateSet` を使う）に依存する。Scene・Debugには依存しない |

- Frameworkは、`Scene`・`Debug` をincludeしない（規約チェックのD1）。
- `MathTypes.h` が、`ComPtr`・`XMFLOAT*`・`SpriteBatch`・`AudioEngine` などの共通の名前を提供するため、DirectXの各Headerは、これをincludeして型を使う。

## 2. DirectX（描画基盤）

### 2.1 一覧

| ファイル | 種別 | 役割 |
|---|---|---|
| `GraphicsSystem.h/.cpp` | クラス | Device・即時Context・SwapChain・描画先View・描画Stateを所有する描画基盤 |
| `RenderStateSet.h/.cpp` | クラス・列挙型 | Blend・Depth・Rasterizerの5つのStateの所有と、Passごとの設定 |
| `ConstantBuffer.h` | テンプレート | 転送型ごとの定数Bufferの所有・生成・更新（実装はHeader内） |
| `GraphicsConstants.h` | 構造体 | Camera・Object・Materialなど、Shaderへ転送するCPU側のデータ型 |
| `MeshBuffers.h/.cpp` | 静的クラス・構造体 | 頂点Buffer・Index Bufferの生成の補助 |
| `SamplerFactory.h/.cpp` | 静的クラス | Linear補間のSampler Stateの生成の補助 |
| `TextureLoader.h/.cpp` | 静的クラス・構造体 | WICによる画像の読込と、Texture・SRVの生成 |
| `ShaderBinaryLoader.h/.cpp` | 静的クラス | コンパイル済みShader（CSO）のファイルを、バイト列へ読む |
| `GraphicsErrorLog.h/.cpp` | 静的クラス | D3D・DXGIの失敗を、API名とHRESULT付きで、Graphics分類のログへ記録する |
| `VertexFormat.h` | 列挙型 | 頂点属性の組合せを識別する `VERTEX_FORMAT` |
| `ViewportArea.h/.cpp` | 静的クラス・構造体 | BackBufferに収まる最大の16:9の描画領域の計算 |

### 2.2 GraphicsSystem

- **役割**: Device・即時Context・SwapChain・描画先View（RTV・DSV）・描画State（`RenderStateSet`）を所有する。3D・HUD・文字は、BackBufferの内側に収めた16:9の描画領域（Viewport）へ描く。比率が違うWindowでは、領域の外を黒帯にする。Windowは所有しない。
- **主なAPI**: `Init`・`BeginFrame`・`EndFrame`・`Resize`・`Uninit`、`GetDevice`・`GetContext`・`GetRenderWidth`・`GetRenderHeight`、`SetRenderPass`・`SetAlphaBlendEnabled`・`SetDepthTestEnabled`・`ClearDepth`。
- **所有**: `m_device`・`m_context`・`m_swapChain`・`m_renderTargetView`・`m_depthStencilView`・`m_renderStates`、描画領域の位置と大きさ（`m_renderWidth`・`m_renderHeight`・`m_viewportLeft`・`m_viewportTop`）。
- **依存**: `RenderStateSet.h`（`RENDER_PASS`を使う）、`MathTypes.h`、`windows.h`、`d3d11.h`。
- **契約**: `Init` は、旧Resourceを `Uninit` してから生成する。失敗は、ログを記録して `Uninit` し、`false` を返す。`Uninit` は、未初期化・部分初期化・終了済みでも呼べる。`Resize` は、先にContextのRender Target のBindを外す。Debug構成では、Debug Layer付きの生成に失敗した場合、通常の生成を再試行する。
- **注意**: `GetDevice`・`GetContext` は借用ポインターで、`Uninit`・再初期化の後の使用は、利用側が管理する。`EndFrame` の `Present` の失敗は、ログだけで、呼出元へ返さない。

### 2.3 RenderStateSet

- **役割**: Alpha Blend・Depth無効・Depth読取専用・背面Cull・Cullなしの5つのStateを所有し、`RENDER_PASS` ごとの組合せをContextへ設定する。
- **`RENDER_PASS`**: `e_SKY`（DepthとCullを無効、Blendなし）、`e_OPAQUE`（既定Depth・背面Cull・Blendなし）、`e_TRANSPARENT`（Depth比較を維持して書込を止め、Alpha Blend・背面Cull）、`e_SCREEN_UI`（DepthとCullを無効、Alpha Blend）。
- **主なAPI**: `Create(ID3D11Device&)`（戻り値は `[[nodiscard]]`）、`Release`、`Apply`、`SetAlphaBlendEnabled`、`SetDepthTestEnabled`。
- **依存**: `windows.h`、`d3d11.h`、`MathTypes.h`。Deviceの生成・Contextの所有・描画先Viewの生成は担当しない。`GraphicsSystem` が、メンバーとして所有する。
- **契約**: `Create` は、最初に失敗したStateの、API名とHRESULTをログへ記録して `false`。生成済みのStateは、呼出側が `Release` で解放する。以前の設定は、保存も復元もしない。

### 2.4 ConstantBuffer（テンプレート）

- **役割**: `TValue`（16バイトの倍数の、CPU転送型）ごとの、定数Bufferを所有する。`static_assert` で、サイズが16の倍数であることを検証する。
- **主なAPI**: `Init(device,result)`、`Update(context,data)`、`Uninit`、`IsValid`、`Get`。
- **依存**: `d3d11.h`、`MathTypes.h`。ShaderへのBind・Stage・slotの選択・行列の転置は、利用側が行う。
- **契約**: `Init` は、`HRESULT&` へ結果を出し、成功ならtrue。ログは記録しない。`Update` は、`UpdateSubresource` による全体更新で、成否を返さない。

### 2.5 GraphicsConstants

- **役割**: Shaderへ転送するCPU側の型を定義する。Resourceの生成・更新・Bind・行列の計算は、行わない。
- **型と大きさ**: `CAMERA_CONSTANTS`（64バイト。VS b0）、`OBJECT_CONSTANTS`（80バイト。VS・PS b1）、`MATERIAL_CONSTANTS`（32バイト。VS・PS b2。`UVTiling`・`useTexture`・`padding` を持つ）、`LIGHT_CONSTANTS`（32バイト。Shaderに未接続）、`POST_PROCESS_CONSTANTS`（32バイト。Shaderに未接続）。サイズは、`static_assert` で検証する。
- **別名**: `CameraConstants` などの旧名の型エイリアスが、末尾にある。
- **依存**: `MathTypes.h` だけ。

### 2.6 補助の静的クラス

| クラス | 主なAPI | 契約 |
|---|---|---|
| `MeshBuffers` | `Create(device,source,output)`。`MESH_BUFFER_SOURCE`（`data`・`byteWidth`・`usage`・`bindFlags`・`errorName`）を渡す | 出力先のComPtrが所有する。失敗は、`errorName` とHRESULTをログへ記録して `false`。失敗後の解放・再試行は担当しない |
| `SamplerFactory` | `CreateLinear(device,addressMode,output)` | Linear補間で、U・V・Wに同じアドレス指定を使う。失敗は、ログへ記録して `false` |
| `TextureLoader` | `LoadWicTexture(device,filePath,textureView)`、`LoadWicTextureFromMemory(device,image,textureView)`。`ENCODED_IMAGE_VIEW`（`data`・`size`・`name`・`generateMips`） | 先頭フレームを32bit BGRAへ変換する。COMの初期化は、呼出側が済ませる。失敗は、画像ならAsset、GPU生成ならGraphicsの分類へ記録し、出力先は空にする |
| `ShaderBinaryLoader` | `Load(filePath,binaryData)` | CSOの内容は検証しない。失敗は、出力先を空にして `false` |
| `GraphicsErrorLog` | `Write(functionName,result)`、`CheckResult(functionName,result)` | 失敗の記録と、`成功ならtrue` の判定を、1行で書くために使う。後始末は担当しない |
| `ViewportFit` | `Calculate(targetWidth,targetHeight)` が `VIEWPORT_AREA`（`left`・`top`・`width`・`height`）を返す | 16:9の最大の領域を求め、余白を均等に配る。端数は切り捨て。幅・高さは1以上 |

- 上の静的クラスは、全て、インスタンス生成を禁止している（`= delete`）。
- 依存は、`d3d11.h`・`windows.h`・`MathTypes.h`・標準ライブラリだけ。

### 2.7 VertexFormat

- `VERTEX_FORMAT` は、`e_POSITION`・`e_POSITION_COLOR`・`e_POSITION_TEXTURE`・`e_POSITION_NORMAL_TEXTURE` の4つを持つ識別値。成分数・Format・Offset・Strideは、決めない。
- `BasicMeshRenderer.h` が、このHeaderをincludeしている。2026-12-05に、`BasicMeshRenderer::GetVertexFormat` を削除したため、列挙子を返す関数は、なくなった。使用箇所は、全検索で確認する（既知の差異の表を参照）。

## 3. Etc（共通の基盤）

### 3.1 一覧

| ファイル | 種別 | 役割 |
|---|---|---|
| `AppConfig.h` | namespace `APP_CONFIG` | Window設定（幅1280・高さ720・Class名・タイトル）と、ゲーム時間の上限（`ns_MAX_DELTA_TIME` 0.1秒）を、コンパイル時の定数にする |
| `FrameMonitor.h/.cpp` | クラス・列挙型 | 1フレームの処理時間を、段階ごとに測り、FPSをWindowのタイトルへ表示して、低FPSをログへ出す |
| `GameTimer.h/.cpp` | クラス | 高精度カウンターの差分から、ゲーム時間・累積時間・平均FPSを保持する |
| `InitCheck.h/.cpp` | 静的クラス | 初期化の結果を判定し、失敗の時だけ、エラーログへ記録する |
| `Logger.h/.cpp` | 静的クラス・列挙型 | 重要度と分類を付けて、デバッグ出力へ書く |
| `MathTypes.h` | 別名・using宣言 | DirectXMath・WRL・DirectXTKの型・関数を、共通の名前で参照できるようにする |

### 3.2 FrameMonitor

- **段階**: `FRAME_PHASE`（`e_MESSAGE`・`e_SYSTEM`・`e_SCENE_UPDATE`・`e_DRAW`・`e_PRESENT`）。値は、段階ごとの配列の添字と同じ。
- **主なAPI**: `Initialize(windowHandle,baseTitle)`、`BeginFrame`、`EndPhase(phase)`、`EndFrame`。メインループの先頭で `BeginFrame`、各段階の終わりに `EndPhase`、画面表示の直後に `EndFrame` を呼ぶ。
- **数値**: 低FPSの基準は30、ログの最短の間隔は1.0秒、タイトルの更新の間隔は0.5秒（`FRAME_MONITOR_TABLE`）。
- **依存**: `windows.h`、標準ライブラリ。フレームレートの制限や待機は、行わない。`GameTimer`（ゲーム時間）とは独立に、実時間で測る。

### 3.3 GameTimer

- **主なAPI**: `Initialize`、`Update`、`GetDeltaTime`、`GetTotalTime`、`GetFrameRate`、`SetTimeScale`。
- **契約**: 実時間を `APP_CONFIG` の上限（0.1秒）以下に制限してから、`TimeScale` を掛けて、ゲームの経過秒数にする。倍率が1より大きいと、最終値が上限を超えることがある。FPSは、制限と倍率を掛ける前の、実時間で集計する。
- **注意**: `GetTotalTime`・`GetFrameRate`・`SetTimeScale` は、2026-12-05の時点で、呼出し元がない。基盤のAPIとして、残す（`UNUSED_ACCEPTED_FUNCTIONS`）。

### 3.4 Logger・InitCheck

- **`Logger::Write(logLevel,logCategory,message)`**: `[重要度][分類] メッセージ` の形で、末尾に改行を付けて、デバッグ出力へ書く。ファイルへの保存・出力の抑制は、行わない。
- **`LOG_LEVEL`**: `e_INFO`・`e_WARNING`・`e_ERROR`。
- **`LOG_CATEGORY`**: `e_ASSET`・`e_GRAPHICS`・`e_SCENE`・`e_AUDIO`・`e_INPUT`・`e_GAME`。
- **`InitCheck::Succeeded(isSuccess,logCategory,failureMessage)`**: `&&` で初期化をつなぐ時に使う。失敗した時だけ、エラーログへ記録し、`isSuccess` をそのまま返す。後始末は、担当しない。依存は `Logger.h`。

### 3.5 MathTypes

- **役割**: `XMFLOAT2/3/4`・`XMFLOAT4X4`・`XMVECTOR`・`XMMATRIX`・`ComPtr`・`SpriteBatch`・`SpriteFont`・`AudioEngine`・`SoundEffect`・`SoundEffectInstance` などの別名と、行列・ベクトル・クォータニオンの関数の `using` を、まとめて提供する。独自の演算は、行わない。
- **依存**: `Audio.h`・`DirectXMath.h`・`wrl/client.h`・`SpriteBatch.h`・`SpriteFont.h`。数学だけでなく、描画・音声のHeaderにも依存する。このHeaderをincludeするファイルは、全て、これらの外部Headerに間接的に依存する。分割は、しない（判断事項J14）。

## 4. 既知の差異（Headerの記述と現行コード）

| 場所 | 内容 | 対応の工程 |
|---|---|---|
| `GraphicsSystem::Init`・`ConstantBuffer::Init` | Scene以外のクラスの、失敗しうる初期化の名前は、規約03の7節で `Initialize` | M39（改名） |
| `VertexFormat.h` | `e_POSITION` のコメントが、削除済みの `HudRenderer` を、`e_POSITION_TEXTURE` のコメントが、削除済みの `ObjModelRenderer` を、参照している。`GetVertexFormat` の削除で、列挙型の使用箇所がなくなった可能性がある | コードの確認（全検索）の後に、コメントの修正または削除 |
| `GameTimer.h` | `GetDeltaTime` のコメントが、`Config::MAX_DELTA_TIME` と書いている。現行の名前は `APP_CONFIG::ns_MAX_DELTA_TIME` | コメントの修正 |
| `GraphicsConstants.h` | `LIGHT_CONSTANTS`・`POST_PROCESS_CONSTANTS` は、Shaderに未接続。旧名の型エイリアスが残る | 使用箇所の確認の後に、判断 |
| `FrameMonitor.h`・`ConstantBuffer.h` | Header内に、1文より多い関数が、ない（H2の対象外）。`FrameMonitor::ToMilliseconds` は、private の静的関数 | 差異なし |
