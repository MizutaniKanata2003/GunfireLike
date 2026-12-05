# 06-1 Framework基盤 役割と依存関係

基準: GitHub `ShadowTask` ブランチ。各Headerの先頭コメントと、include・公開APIの宣言から記述する。
範囲: `Source/Framework/DirectX`（影の4ファイルを除く）、`Etc`、`Input`、`Audio`、`Collision`、`Imgui`、`SceneParts`。影のファイルは、06-2の影の章に載せる。`2D`・`3D`・`Shaders` は、06-2に載せる。
記述の根拠: Headerを読んだ範囲。cppは、`AudioSystem.cpp` だけを読んだ。cppだけが持つ依存は、06-9の依存の総括で、`rules.csv` のD1・D2と照合する。参照元の一覧は、06-9では作っていない（必要になった時に、検索で作る）。

## 1. 層と依存の向き

| 層 | 依存先 |
|---|---|
| Etc | `MathTypes.h` は外部ライブラリ（DirectXMath・WRL・DirectXTK）だけに依存する。`InitCheck` は `Logger` に依存する。他のEtcのファイルは、Frameworkの他のファイルに依存しない |
| DirectX | `MathTypes.h`（Etc）と、DirectX内の `RenderStateSet`（`GraphicsSystem` が使う）に依存する |
| Input | `FPSCamera` が `MathTypes.h` に依存し、`InputSystem` を前方宣言する。`InputSystem` は、Win32のHeaderだけに依存する |
| Audio | `AudioSystem.h` は標準ライブラリだけ。cppは、`Audio.h`・`MathTypes.h` を使う |
| Collision | `CollisionShapes` が `MathTypes.h` に依存する。`CollisionMath`・`CollisionWorld` が `CollisionShapes` に、`CollisionResolver` が `CollisionWorld` に依存する |
| Imgui | `GraphicsSystem` を前方宣言する（Headerの範囲。cppのincludeは未確認） |
| SceneParts | `Framework/2D/H/HUDSpriteRenderer.h` に依存する（`FadeOverlay`・`LoadingScreen`）。`GraphicsSystem` は前方宣言 |

- Frameworkは、`Scene`・`Debug` をincludeしない（規約チェックのD1）。
- `MathTypes.h` が、`ComPtr`・`XMFLOAT*`・`SpriteBatch`・`AudioEngine` などの共通の名前を提供するため、多くのHeaderが、これをincludeする。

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
| `VertexFormat.h` | 列挙型 | 頂点属性の組合せを識別する `VERTEX_FORMAT`。使用箇所はない（全検索で確認済み） |
| `ViewportArea.h/.cpp` | 静的クラス・構造体 | BackBufferに収まる最大の16:9の描画領域の計算 |

### 2.2 GraphicsSystem

- **役割**: Device・即時Context・SwapChain・描画先View（RTV・DSV）・描画State（`RenderStateSet`）を所有する。3D・HUD・文字は、BackBufferの内側に収めた16:9の描画領域（Viewport）へ描く。比率が違うWindowでは、領域の外を黒帯にする。Windowは所有しない。
- **主なAPI**: `Init`・`BeginFrame`・`EndFrame`・`Resize`・`Uninit`、`GetDevice`・`GetContext`・`GetRenderWidth`・`GetRenderHeight`、`SetRenderPass`・`SetAlphaBlendEnabled`・`SetDepthTestEnabled`・`ClearDepth`。
- **所有**: `m_device`・`m_context`・`m_swapChain`・`m_renderTargetView`・`m_depthStencilView`・`m_renderStates`、描画領域の位置と大きさ（`m_renderWidth`・`m_renderHeight`・`m_viewportLeft`・`m_viewportTop`）。
- **依存**: `RenderStateSet.h`（`RENDER_PASS` を使う）、`MathTypes.h`、`windows.h`、`d3d11.h`。
- **契約**: `Init` は、旧Resourceを `Uninit` してから生成する。失敗は、ログを記録して `Uninit` し、`false` を返す。`Uninit` は、未初期化・部分初期化・終了済みでも呼べる。`Resize` は、先にContextのRender Targetの設定を外す。Debug構成では、Debug Layer付きの生成に失敗した場合、通常の生成を再試行する。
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
- **型と大きさ**: `CAMERA_CONSTANTS`（64バイト。VS b0）、`OBJECT_CONSTANTS`（80バイト。VS・PS b1）、`MATERIAL_CONSTANTS`（32バイト。VS・PS b2。`UVTiling`・`useTexture`・`padding` を持つ）、`LIGHT_CONSTANTS`（32バイト。`SkinnedModelRenderer` がPS b3で使う）、`POST_PROCESS_CONSTANTS`（32バイト。Shaderに未接続）。サイズは、`static_assert` で検証する。
- **別名**: `CameraConstants` などの旧名の型エイリアスが、末尾にある。
- **依存**: `MathTypes.h` だけ。

### 2.6 補助の静的クラス

| クラス | 主なAPI | 契約 |
|---|---|---|
| `MeshBuffers` | `Create(device,source,output)`。`MESH_BUFFER_SOURCE`（`data`・`byteWidth`・`usage`・`bindFlags`・`errorName`）を渡す | 出力先のComPtrが所有する。失敗は、`errorName` とHRESULTをログへ記録して `false`。失敗後の解放・再試行は担当しない |
| `SamplerFactory` | `CreateLinear(device,addressMode,output)` | Linear補間で、U・V・Wに同じアドレス指定を使う。失敗は、ログへ記録して `false` |
| `TextureLoader` | `LoadWicTexture(device,filePath,textureView)`、`LoadWicTextureFromMemory(device,image,textureView)`。`ENCODED_IMAGE_VIEW`（`data`・`size`・`name`・`generateMips`） | 先頭フレームを32bit BGRAへ変換する。COMの初期化は、呼出側が済ませる。失敗は、画像ならAsset、GPU生成ならGraphicsの分類へ記録し、出力先は空にする |
| `ShaderBinaryLoader` | `Load(filePath,binaryData)` | CSOの内容は検証しない。失敗は、出力先を空にして `false` |
| `GraphicsErrorLog` | `Write(functionName,result)`、`CheckResult(functionName,result)` | 失敗の記録と、「成功ならtrue」の判定を、1行で書くために使う。後始末は担当しない |
| `ViewportFit` | `Calculate(targetWidth,targetHeight)` が `VIEWPORT_AREA`（`left`・`top`・`width`・`height`）を返す | 16:9の最大の領域を求め、余白を均等に配る。端数は切り捨て。幅・高さは1以上 |

- 上の静的クラスは、全て、インスタンス生成を禁止している（`= delete`）。
- 依存は、`d3d11.h`・`windows.h`・`MathTypes.h`・標準ライブラリだけ。

### 2.7 VertexFormat

- `VERTEX_FORMAT` は、`e_POSITION`・`e_POSITION_COLOR`・`e_POSITION_TEXTURE`・`e_POSITION_NORMAL_TEXTURE` の4つを持つ識別値。成分数・Format・Offset・Strideは、決めない。
- 他のファイルから使われていない。`BasicMeshRenderer.h` が、このHeaderをincludeしている。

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
- **注意**: `GetTotalTime`・`GetFrameRate`・`SetTimeScale` は、呼出し元がない。基盤のAPIとして残す（`UNUSED_ACCEPTED_FUNCTIONS`）。

### 3.4 Logger・InitCheck

- **`Logger::Write(logLevel,logCategory,message)`**: `[重要度][分類] メッセージ` の形で、末尾に改行を付けて、デバッグ出力へ書く。ファイルへの保存・出力の抑制は、行わない。
- **`LOG_LEVEL`**: `e_INFO`・`e_WARNING`・`e_ERROR`。
- **`LOG_CATEGORY`**: `e_ASSET`・`e_GRAPHICS`・`e_SCENE`・`e_AUDIO`・`e_INPUT`・`e_GAME`。
- **`InitCheck::Succeeded(isSuccess,logCategory,failureMessage)`**: `&&` で初期化をつなぐ時に使う。失敗した時だけ、エラーログへ記録し、`isSuccess` をそのまま返す。後始末は、担当しない。依存は `Logger.h`。

### 3.5 MathTypes

- **役割**: `XMFLOAT2/3/4`・`XMFLOAT4X4`・`XMVECTOR`・`XMMATRIX`・`ComPtr`・`SpriteBatch`・`SpriteFont`・`AudioEngine`・`SoundEffect`・`SoundEffectInstance` などの別名と、行列・ベクトル・クォータニオンの関数の `using` を、まとめて提供する。独自の演算は、行わない。
- **依存**: `Audio.h`・`DirectXMath.h`・`wrl/client.h`・`SpriteBatch.h`・`SpriteFont.h`。数学だけでなく、描画・音声のHeaderにも依存する。このHeaderをincludeするファイルは、全て、これらの外部Headerに間接的に依存する。分割は、しない（判断事項J14）。

## 4. Input（入力・視点）

| ファイル | 種別 | 役割 |
|---|---|---|
| `InputSystem.h/.cpp` | クラス | キーの押下・立ち上がり、FPS操作用のマウス差分・ホイール回転量、カーソルの表示・中央固定・領域制限 |
| `FpsCamera.h/.cpp` | クラス・列挙型・構造体 | 一人称視点の位置・Yaw・Pitchと、射撃の反動のずれ。方向ベクトルとView行列の生成 |

### 4.1 InputSystem

- **主なAPI**: `Initialize(windowHandle)`、`Update`、`Uninit`、`OnWindowMessage(message,wParam,lParam)`、`IsKeyPressed`・`IsKeyTriggered`、`ConsumeMouseDelta`・`ConsumeMouseWheelDelta`、`IsMouseCaptureEnabled`、`GetCursorClientPosition`、`SetMouseCaptureEnabled`。
- **契約**: Windowは所有しない。メッセージ転送（`OnWindowMessage`）とフレームごとの `Update` は、呼出側が行う。Win32 APIの成否は検証しない。キーの判定（押下・立ち上がり）は、判定結果を消費しない。マウス差分とホイール回転量は、`Consume` で取り出すと0へ戻る。
- **Capture**: `SetMouseCaptureEnabled(true)` で、カーソルを非表示にし、中央へ固定し、領域を制限する。設定変更の時に、差分とホイール回転量を破棄する。OSの `SetCapture` は使わない。
- **依存**: `windows.h`・`windowsx.h` だけ。Frameworkの他のファイルには依存しない。
- **注意**: `ConsumeMouseWheelDelta` は、呼出し元がない。基盤のAPIとして残す。

### 4.2 FPSCamera

- **主なAPI**: `Update(InputSystem&)`、`UpdateRecoil(deltaTime)`、`ApplyRecoil(yawRadians,pitchRadians)`、`GetPosition`・`GetYaw`・`GetPitch`・`GetForward`・`GetRight`・`GetViewMatrix`、`SetPosition`・`SetRecoilProfile`・`SetRecoilHold`。
- **反動**: `RECOIL_PROFILE`（制御方式 `RECOIL_CONTROL`・追従の速さ・復帰の待ち時間と速さ・Pitch・Yawの上限）を、武器ごとの表（`WeaponTable`）から受け取る。`RECOIL_CONTROL` は、`e_TIMED_RETURN`（最後の反動から一定時間後に戻る）と、`e_HOLD_UNTIL_RELEASE`（射撃をやめてから一定時間後に戻る）の2つ。
- **契約**: 位置の追従は、呼出側が `SetPosition` で反映する。`GetYaw`・`GetPitch` は、反動のずれを含まない。`GetForward`・`GetViewMatrix` は、反動のずれを含む。`SetRecoilHold` の値は、`UpdateRecoil` で使い切るため、毎フレーム伝える。Pitchは、`Update` で±89度に制限する。
- **依存**: `MathTypes.h`。`InputSystem` は、前方宣言で参照する。移動位置の決定と描画は、担当しない。

## 5. Audio（音声）

- **役割**: `AudioSystem` が、DirectXTKの `AudioEngine` と音声データを所有し、BGMの切替・Engineの更新・終了を提供する。実装は、`Impl` クラスに隠す。COMの初期化と、どの場面で再生するかの判断は、呼出側が担当する。
- **現行の範囲**: 読み込むBGMは2種類（Title・Game）。SEは、読み込まない。
- **主なAPI**: `Initialize`（戻り値はbool）、`Update`、`Uninit`、`PlayTitleBGM`、`PlayGameBGM`、`StopBGM`。
- **契約**: `Initialize` は、旧Resourceを `Uninit` してから生成する。`std::exception` を捕捉した場合は、部分解放して `false`。他の例外は、捕捉しない。`Uninit` は、未初期化・部分初期化・終了済みでも呼べる。BGMの開始関数は、現在のBGMを止めて、Instanceを作り直す（同じ曲でも、最初から再生する）。
- **依存**: Headerは `<memory>` だけ。cppは、`windows.h`・`Audio.h`・`MathTypes.h` を使う。
- **注意**: `Assets/Audio/` の、Shop・ResultのBGMと、`Se_*` のファイルは、コードから読み込まない。

## 6. Collision（衝突判定）

| ファイル | 種別 | 役割 |
|---|---|---|
| `CollisionShapes.h` | 型の定義 | 形状（球・AABB・Ray）、レイヤー、問い合わせ結果、登録されるColliderの型 |
| `CollisionMath.h/.cpp` | 静的クラス | 形状同士の交差判定と、Rayの命中の計算 |
| `CollisionWorld.h/.cpp` | クラス | Colliderの登録・更新・解除と、Ray・球による問い合わせ |
| `CollisionResolver.h/.cpp` | 静的クラス | 球をAABBから押し戻して、重ならない位置を求める |

### 6.1 CollisionShapes

- **識別値**: `ColliderHandle`（`std::uint32_t`）。0は無効（`COLLIDER_HANDLE::ns_INVALID`）。登録のたびに、1から増える値を割り当て、再利用しない。
- **レイヤー**: `COLLISION_LAYER` のbit。`ns_STATIC`・`ns_PLAYER`・`ns_ENEMY`・`ns_PLAYER_ATTACK`・`ns_ENEMY_ATTACK`。全てを対象にするマスクは、`ns_ALL`。
- **形状**: `COLLISION_SPHERE`（`center`・`radius`）、`COLLISION_AABB`（`minPoint`・`maxPoint`。回転した箱は表せない）、`COLLISION_RAY`（`origin`・`direction`。directionは単位ベクトル）。
- **結果**: `COLLISION_RAY_HIT`（`distance`・`point`・`normal`）、`COLLISION_HIT_INFO`（`handle`・`layer`・`userData`）。
- **登録の型**: `COLLISION_SHAPE_TYPE`（`e_SPHERE`・`e_AABB`）、`COLLIDER_ENTRY`。
- **依存**: `MathTypes.h`、`<cstdint>`。座標は、全てワールド空間。

### 6.2 CollisionMath・CollisionWorld・CollisionResolver

| クラス | 主なAPI | 契約 |
|---|---|---|
| `CollisionMath` | `IntersectSphereSphere`・`IntersectSphereAABB`・`IntersectAABBAABB`、`RaycastSphere`・`RaycastAABB` | 状態を持たない。接する場合も、重なりとする。Rayは、始点が内側ならdistance 0の命中。引数の有限値と形状の正しさは、検証しない |
| `CollisionWorld` | `AddSphere`・`AddAABB`・`Remove`・`Clear`、`UpdateSphere`・`UpdateAABB`、`Raycast`（引数は `COLLISION_RAY_QUERY`）、`OverlapSphere`、`GetColliders` | 登録数が少ない前提で、問い合わせは、全Colliderを順に調べる（線形探索）。同じ距離なら、先に登録したColliderを採用する。`GetColliders` の参照は、登録・解除・`Clear` の後で、無効になる |
| `CollisionResolver` | `PushOutSphereFromAABB`、`ResolveSphere(world,sphere,layerMask)` | `CollisionWorld` を、読み取るだけ。球のColliderは、対象にしない。複数のAABBの角では、一定の回数だけ繰り返すため、回数を超えた重なりは、残り得る |

- **依存の向き**: `CollisionShapes` ← `CollisionMath`・`CollisionWorld` ← `CollisionResolver`。描画・Gameの進行・Colliderの移動は、担当しない。
- **注意**: `IntersectAABBAABB`・`UpdateAABB`・`OverlapSphere` は、呼出し元がない。基盤のAPIとして残す。

## 7. Imgui（デバッグUIの基盤）

- **`ImGuiManager.h/.cpp`**: Dear ImGuiの本体Contextと、Win32・DirectX 11のバックエンドの、初期化・フレーム制御・終了を提供する。
- **主なAPI**: `Init(void* windowHandle,GraphicsSystem& graphics)`（戻り値はbool）、`Uninit`、`BeginFrame`、`EndFrame`。
- **契約**: 初期化の順は、本体Context→Win32→DX11。失敗した場合は、成功済みの段階を終了する。`Uninit` は、DX11→Win32→本体Contextの順。デストラクターでの自動終了はなく、`GraphicsSystem` の終了前に、利用側が呼ぶ。`BeginFrame` と `EndFrame` は、対にして呼ぶ。描画先の準備と `Present` は、利用側が行う。
- **担当しないこと**: UIの内容、Windowメッセージの転送、Render Targetの準備。WindowとGraphicsSystemは、所有しない。
- **依存**: `GraphicsSystem` を、前方宣言で参照する。

## 8. SceneParts（Sceneから使う部品）

| ファイル | 種別 | 役割 |
|---|---|---|
| `FadeOverlay.h/.cpp` | クラス | 全画面を覆う黒い画像のAlphaと、フェードの進行・描画 |
| `LoadingScreen.h/.cpp` | クラス・構造体・列挙型 | 読込の工程を、1フレームに1工程ずつ実行し、進み具合を、右下のプログレスバーで表示する |

### 8.1 FadeOverlay

- **主なAPI**: `Initialize(GraphicsSystem&)`（`[[nodiscard]]`）、`Uninit`、`StartFadeOut(duration)`・`StartFadeIn(duration)`、`Update(deltaTime)`、`Draw(GraphicsSystem&)`、`IsPlaying`・`IsFadeOutFinished`。
- **契約**: スプライト描画の基盤を生成できたら `true`。黒い画像（`Assets/Textures/FadeBlack.png`）の読込に失敗しても `true` で、画像がない間は、`Draw` が何も描かない（フェードの進行と完了の判定は動作する）。開始時は、現在のAlphaを引き継がず、端点（フェードアウトは透明、フェードインは黒）から始める。所要時間は、最小0.01秒。
- **描画**: `HUDSpriteRenderer` で、Canvas全体へ貼る。描画の前に、Render PassをScreen UIへ設定する（描画後は戻さない）。ImGuiは使わない。画像は、ImGuiのウィンドウより下に描かれる。
- **依存**: `Framework/2D/H/HUDSpriteRenderer.h`。Sceneの生成・切替と、入力の停止は、担当しない。

### 8.2 LoadingScreen

- **主なAPI**: `Initialize(GraphicsSystem&,settings)`（`[[nodiscard]]`）、`Uninit`、`Begin(steps)`、`Update(deltaTime,isConfirmPressed)`、`Draw(GraphicsSystem&)`、`GetState`・`IsFinished`・`HasFailed`・`GetProgress`。
- **型**: `LOADING_STEP`（`run`・`weight`）、`LOADING_SCREEN_SETTINGS`（`autoProceedSeconds` 既定10秒）、`LOADING_STATE`（`e_IDLE`・`e_LOADING`・`e_READY`・`e_FINISHED`・`e_FAILED`）。工程の関数は、`LoadingStepFunction`（`std::function<bool()>`）。
- **契約**: 読込中は、前回の更新の後に、1回以上描画されていれば、次の工程を1つだけ実行する。全工程が終わり、表示が満タンになったら、確認待ちへ進む。確認の入力か、自動の時間（既定10秒）で、完了になる。工程が1つ失敗したら、状態を失敗にし、以後の工程は実行しない。完了の後も、呼出側が画面を切り替えるまで、最後の見た目を描き続ける。
- **`Initialize`**: スプライト描画の基盤を生成できたら `true`。画像4枚（バーの枠・バーの中身・「読込中」・「確認待ち」）の読込の失敗は、ログだけで `true`。
- **依存**: `Framework/2D/H/HUDSpriteRenderer.h`、`<functional>`・`<vector>`・`<cstddef>`。Sceneの種類・入力の基盤・音声には、依存しない。工程の中身（何を読み込むか）と、確認の入力は、呼出側が決める。

## 9. 既知の差異（Headerの記述と現行コード）

| 場所 | 内容 | 対応の工程 |
|---|---|---|
| `VertexFormat.h` | 使用箇所がない（ユーザーが全検索で確認）。コメントが、削除済みの `HudRenderer`・`ObjModelRenderer` を指している | `VertexFormat.h` の削除と、`BasicMeshRenderer.h` のincludeの削除 |
| `GameTimer.h` | `GetDeltaTime` のコメントが `Config::MAX_DELTA_TIME` と書いている。現行の名前は `APP_CONFIG::ns_MAX_DELTA_TIME` | コメントの修正 |
| `GraphicsConstants.h` | `POST_PROCESS_CONSTANTS` は、Shaderに未接続（`LIGHT_CONSTANTS` は、`SkinnedModelRenderer` がPS b3で使う）。旧名の型エイリアスが残る。古いコメントの修正は、別の作業 | 使用箇所の確認の後に、判断 |
| `GraphicsSystem::Init`・`ConstantBuffer::Init`・`ImGuiManager::Init` | Scene以外のクラスの、失敗しうる初期化の名前は、規約03の7節で `Initialize` | M39（改名） |
| `FpsCamera.h` | クラス名が `FPSCamera` で、ファイル名が `FpsCamera.h`。規約03の3節では、略語 `FPS` は大文字 | M39（ファイル名の改名） |
| `FadeOverlay.h`・`LoadingScreen.h` | `Framework/2D/H/HUDSpriteRenderer.h` をincludeしている。06-2の層の記述（`HUDSpriteRenderer` は3Dの `BasicColorPipeline` に依存し、`SceneParts` は、さらに上位）に従う | 対応なし（06-2で確認済み） |
