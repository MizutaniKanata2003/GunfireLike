# 06-2 Framework描画 役割と依存関係

基準: GitHub `ShadowTask` ブランチ。各Headerの先頭コメントと、include・公開APIの宣言から記述する。旧 `07_影の基盤_役割と依存関係.md`（版1.1。2026-12-05）の内容を、7章へ取り込んだ。
範囲: `Source/Framework/3D`、`Source/Framework/2D`、`Source/Framework/Shaders`、`Source/Framework/DirectX` の影の4ファイル。その他の `DirectX`・`Etc`・`Input`・`Audio`・`Collision`・`Imgui`・`SceneParts` は、06-1に載せた。
記述の根拠: Headerを読んだ範囲。cppは、`BasicMeshRenderer.cpp` だけ読んだ。7章の、cppに基づく依存と注意は、旧07（cppを読んだ記録）による。HLSLの本文は、`ShaderCommon.hlsl` だけ読んだ。他のHLSLは、ファイル名・旧07・C++側のコメントによる。

## 1. 構成と依存の向き

| 系統 | 役割 | ファイル |
|---|---|---|
| 基本のCube（BasicColor） | 床・壁・画像付きまたは単色のObjectを、Cubeで描く | `BasicMeshRenderer`、`BasicColorPipeline`、`CameraMatrices` |
| 2D（HUD） | Virtual Canvas上に、画像と文字を描く | `HudCanvas.h`、`HudRect.h`、`HudSpriteRenderer.h`、`HudTextRenderer.h` |
| 影付きの静的モデル | 光ごとのシャドウマップを使い、影付きで静的モデルを描く | `ShadowLitPipeline`、`ShadowModel`、`ShadowModelRenderer`、`StaticMeshData`、`StaticModelData`、`StaticModelLoader`、`PrimitiveMeshFactory`、DirectXの `ShadowMap`・`ShadowPass`・`ShadowLight`・`ShadowConstants` |
| スキニング付きモデル | FBXのボーン付きモデルを、ボーン行列で変形して描く | `SkinnedModelRenderer`、`SkinnedModelData`、`SkinnedModelLoader`、`SkinnedAnimationData`、`SkinnedAnimationLoader`、`SkinnedAnimationPlayer` |
| 共通 | Assimpの読込の補助 | `AssimpModelSupport` |

- 3D・2Dは、`Framework/DirectX/H` と `Framework/Etc/H/MathTypes.h` に依存する。`Scene`・`Debug` には依存しない。
- 2Dの `HUDSpriteRenderer` は、`Framework/3D/H/BasicColorPipeline.h` に依存する（BasicColorのShaderと定数Bufferを借りる）。したがって、2Dは3Dの上位の層である。
- `SceneParts`（06-1）の `FadeOverlay`・`LoadingScreen` は、`HUDSpriteRenderer` に依存する。
- `BasicMeshRenderer` → `BasicColorPipeline` → `ConstantBuffer`・`GraphicsConstants`。`SkinnedModelRenderer` も、`BasicColorPipeline` を借りる。
- `ShadowModel` → `ShadowModelRenderer` → `ShadowLitPipeline` → `ShadowConstants`。`StaticModelLoader` → `StaticModelData` → `StaticMeshData`。`SkinnedModelRenderer` → `SkinnedAnimationPlayer` → `SkinnedAnimationData`・`SkinnedModelData`。
- Headerで `assimp/` をincludeするのは、`AssimpModelSupport.h` だけ。

## 2. 基本のCube

### 2.1 BasicMeshRenderer

- **役割**: 各面に独立したUVを持つ固定Cube（24頂点・36Index）と、描画用のBuffer・画像SRV・Samplerを所有し、World行列と外観で描く。
- **主なAPI**: `Initialize(GraphicsSystem&)`、`DrawCube(graphicsSystem,worldMatrix,camera,appearance)`、`Uninit`。`CUBE_APPEARANCE`（`color`・`UVTiling`・`textureType`）、`TEXTURE_TYPE`（`e_FLOOR`・`e_WALL`・`e_OBJECT`・`e_COLOR`）。
- **画像**: `Assets/Textures/Floor.png`・`Wall.png`・`Object.png`。
- **契約**: `Initialize` は、旧Resourceを `Uninit` してから、Cube Buffer→`BasicColorPipeline`→画像→Samplerの順に生成し、最初の失敗で全て解放して `false`。描画のBind状態は、描画後も戻さない。Render Pass・Blend・Depth・Cullは、呼出側が設定する。
- **依存**: `BasicColorPipeline.h`、`CameraMatrices.h`、`MathTypes.h`。cppは、`GraphicsSystem`・`MeshBuffers`・`SamplerFactory`・`TextureLoader` を使う。

### 2.2 BasicColorPipeline・CameraMatrices

- **`BasicColorPipeline`**: BasicColorのShader（`BasicColorVS.cso`・`BasicColorPS.cso`）、位置とUVのInput Layout、Camera（VS b0）・Object（VS/PS b1）・Material（VS/PS b2）の3つの定数Bufferを所有する。頂点Buffer・画像・Sampler・描画の呼出しは担当しない。
- **主なAPI**: `Initialize(device)`（`[[nodiscard]]`）、`Uninit`、`IsValid`、`UpdateConstants`、`UpdateModelConstants(context,worldMatrix,camera,appearance)`、`Bind(context)`。頂点は `BASIC_COLOR_VERTEX`（`position`・`UV`）、見た目は `BASIC_COLOR_APPEARANCE`（`color`・`UVTiling`・`useTexture`）。
- **契約**: View×Projectionの順に合成し、Worldと共に転置して保存する。更新だけでは、Bindされない。
- **`CameraMatrices`**: `CAMERA_MATRICES`（`view`・`projection`）。描画関数の引数の数を減らすための値の束で、行列の計算・保持・転置は担当しない。

## 3. 2D（HUD）

| ファイル | 種別 | 役割 |
|---|---|---|
| `HudCanvas.h/.cpp` | クラス `HUDCanvas` | 1280×720のVirtual CanvasをRender Targetへ収める、位置・サイズ・文字倍率の変換 |
| `HudRect.h` | 構造体 `HUD_RECT` | Canvas基準の矩形（`x`・`y`・`width`・`height`）。`FromPositionAndSize` を持つ |
| `HudSpriteRenderer.h/.cpp` | クラス `HUDSpriteRenderer` | 画像を矩形のスプライトとして、Canvas上の位置と大きさで描画する |
| `HudTextRenderer.h/.cpp` | クラス `HUDTextRenderer` | `SpriteBatch`・`SpriteFont` を所有し、Canvas上の文字描画と計測を行う |

### 3.1 HUDCanvas

- 基準の大きさは、幅1280・高さ720（`m_VIRTUAL_WIDTH`・`m_VIRTUAL_HEIGHT`）。縦横共通の倍率と、中央寄せのOffsetを保持する。
- **主なAPI**: `HUDCanvas(renderWidth,renderHeight)`、`ToScreenPosition`・`ToScreenSize`・`ToScreenScale`、`GetScale`・`GetOffset`。
- **契約**: 作成時の描画先の大きさで変換値を確定し、Resizeを自動で追わない。新しい大きさでは、利用側が作り直す。どちらかの寸法が0なら、倍率は0。`AppConfig` の起動サイズとは、自動では連動しない。
- **依存**: `MathTypes.h` だけ。

### 3.2 HUDSpriteRenderer

- **主なAPI**: `Initialize(GraphicsSystem&)`（`[[nodiscard]]`）、`LoadTexture(graphicsSystem,filePath)`（識別値 `HUDTextureHandle` を返す。0は無効）、`DrawSprite(graphicsSystem,texture,rectangle,appearance)`、`Uninit`。`HUD_SPRITE_APPEARANCE`（`color`・`visibleWidthRatio`）。
- **契約**: 固定の単位Quad（4頂点・6Index）と `BasicColorPipeline`・Samplerを所有する。画像の左側の一部だけを描くことで、バーの表示割合も表せる。Render Target・Render Pass（`e_SCREEN_UI` を想定）・Blendは、呼出側が設定する。Bind状態は、描画後も戻さない。`LoadTexture` は、COMの初期化済みで、Scene初期化中にだけ呼ぶ。
- **依存**: `HUDCanvas.h`、`HudRect.h`、`BasicColorPipeline.h`（3D）、`MathTypes.h`。

### 3.3 HUDTextRenderer

- **主なAPI**: `Initialize(GraphicsSystem&)`（`[[nodiscard]]`）、`Begin`、`DrawText(text,position,color,scale)`、`MeasureText(text,scale)`、`End`、`Uninit`。
- **契約**: `Initialize` は、Batch→Fontの順に生成し、両方が成功した時だけ、描画先の大きさを取得するための `GraphicsSystem` の参照を登録する。Fontの読込が例外になった場合は、ログを記録して、生成済みのResourceを解放し、`false`。`Begin` と `End` は、利用側が対応させる。`MeasureText` は、Canvas倍率を含まない（実画面のpixel寸法とは区別する）。
- **依存**: `SpriteBatch.h`・`SpriteFont.h`（DirectXTK）、`HUDCanvas.h`、`MathTypes.h`。`GraphicsSystem` は前方宣言で、非所有。

## 4. 影付きの静的モデル（描画側）

### 4.1 データと読込

| ファイル | 役割 |
|---|---|
| `StaticMeshData.h` | `STATIC_MESH_VERTEX`（`position`・`normal`・`UV`）と、`STATIC_MESH_DATA`（`vertices`・`indices`）。座標系は左手系で、三角形は外側から見て時計回りを表とする |
| `StaticModelData.h` | `STATIC_MODEL_MATERIAL`（`diffuseColor`・`emissiveColor`・`diffuseTexturePath`・`diffuseImageData`）、`STATIC_MODEL_PART`（`mesh`・`materialIndex`）、`STATIC_MODEL_DATA`（`parts`・`materials`・`boundsMin`・`boundsMax`） |
| `StaticModelLoader.h/.cpp` | OBJ・FBXなどを、Assimpで読み、`STATIC_MODEL_DATA` へ変換する。`Load(filePath,outModel)`（`[[nodiscard]]`、`const`）。ボーン・アニメーションは扱わない。ノードの階層は頂点へ反映して消す。厚みのない水平な部品は、描かずに除く。自発光色は、FBX以外（OBJのmtlの `Ke`）だけ読む |
| `PrimitiveMeshFactory.h/.cpp` | 箱・板・円柱を、`STATIC_MESH_DATA` として生成する。`CreateBox(size)`・`CreatePlane(size,UVRepeat)`・`CreateCylinder(radius,height,segmentCount)`。引数が範囲外なら、空のメッシュを返す。呼出し元はないが、使う予定のために残す |

### 4.2 ShadowLitPipeline

- **役割**: 影付きの描画に必要な、Shader（深度用VS・影付きVS・影付きPS）・Input Layout・定数Buffer・画像用Samplerを所有する。全てのモデルが共用する前提で、1つのシーンに1つだけ持つ。
- **主なAPI**: `Initialize(device)`、`Uninit`、`IsValid`、`BeginDepthPass(context,lightCamera)`、`BeginLitPass(context,camera,scene)`、`BindShadowMaps(context,views)`、`UpdateObject(context,params)`。`SHADOW_DRAW_PARAMS`（`worldMatrix`・`color`・`UVTiling`・`useTexture`・`emissiveColor`・`emissiveStrength`）、`SHADOW_MATERIAL_CONSTANTS`（16バイト）。
- **依存**: `CameraMatrices.h`、`ConstantBuffer.h`、`GraphicsConstants.h`、`ShadowConstants.h`、`MathTypes.h`。cppは、`ShadowPass`（slot定数）・`SamplerFactory`・`ShaderBinaryLoader`・`GraphicsErrorLog` を使う（旧07）。
- **Shader**: `Shaders/ShadowDepthVS.cso`・`ShadowLitVS.cso`・`ShadowLitPS.cso`。
- **契約**: 深度パスの描画先・Viewport・Rasterizerは `ShadowPass` が設定する。本描画の描画先・Render Pass・Viewportは、呼出側が設定する。頂点Buffer・画像・Drawは担当しない。

### 4.3 ShadowModelRenderer・ShadowModel

- **`ShadowModelRenderer`**: `STATIC_MESH_DATA` 1つ分の頂点Buffer・Index Buffer（`unsigned int`）と、任意の拡散色のSRVを所有して描く。`Initialize(device,mesh)`・`Uninit`・`SetTexture`・`Draw(context,pipeline,params)`・`IsValid`。メッシュは、Indexが3の倍数で、範囲内であること。Pipelineは借用し、保持しない。
- **`ShadowModel`**: `STATIC_MODEL_DATA` 1つ分を、材質ごとの部品として所有して描く。`Initialize(device,data)`・`Uninit`・`Draw`・`IsValid`・`GetBoundsMin`・`GetBoundsMax`・`GetTopPoint`・`CalculateFootprintShift`。画像の生成に失敗した材質は、色だけで描く。
- **自発光**: 画像を持たない材質の自発光色は、部品の自発光として、いつも加える。`Draw` の `emissiveStrength` が0より大きい時は、光る面だけ、引数の色と強さに置き換える。
- **注意**: `GetBoundsMin`・`GetBoundsMax`・`GetTopPoint`・`CalculateFootprintShift` は、呼出し元がない。使う予定のために残す。

## 5. スキニング付きモデル

### 5.1 データと読込

| ファイル | 役割 |
|---|---|
| `SkinnedModelData.h` | `SKINNED_MODEL` の上限（頂点あたりのボーン4、モデルあたりのボーン128）、`SKINNED_VERTEX`、`SKINNED_SUBMESH`、`SKINNED_NODE`、`SKINNED_BONE`、`SKINNED_MATERIAL`、`SKINNED_MODEL_DATA`。行列は、DirectXMathと同じ向き（行ベクトル） |
| `SkinnedAnimationData.h` | `ANIMATION_VECTOR_KEY`・`ANIMATION_ROTATION_KEY`・`ANIMATION_CHANNEL`・`SKINNED_ANIMATION_CLIP`。時刻は秒。ノードは名前で対応づける |
| `SkinnedModelLoader.h/.cpp` | FBXを `SKINNED_MODEL_DATA` へ変換する。`Load(filePath,outModel)`。ボーン数が上限以内なら `true` |
| `SkinnedAnimationLoader.h/.cpp` | FBXのアニメーションを変換する。`Load`（先頭の1本）と `LoadAll`（全て、名前付き） |
| `AssimpModelSupport.h/.cpp` | 3つのローダーが共通で使う、namespace `ASSIMP_SUPPORT` の補助。`ToUtf8`・`ToWide`・`ReadScene`・`FindDiffuseTexturePath`・`LoadMaterialImage`。依存は、Assimp・`Logger`・Windows（文字列の変換）（旧07） |

### 5.2 SkinnedAnimationPlayer

- **役割**: モデル1つとアニメーション1本の組合せについて、指定した時刻の、全ボーンの最終の行列（`BoneMatrixArray`）を計算する。モデルとアニメーションは借用する。
- **主なAPI**: `Initialize(model,clip)`（`[[nodiscard]]`）、`Uninit`、`LockHorizontalMotion(nodeIndex)`、`NormalizeTime`、`Evaluate`、`EvaluateBlended(timeSeconds,blendInput,outBoneMatrices)`、`EvaluateNodePositions`、`GetDurationSeconds`、`FindNodeIndexBySuffix(suffix)`。`ANIMATION_BLEND_INPUT`（`previousPlayer`・`previousTimeSeconds`・`currentWeight`）。
- **契約**: クロスフェードは、ノードごとの位置・拡大の線形補間と、回転の球面補間で混ぜる（ボーン行列そのものは混ぜない）。再生の進行・GPUへの転送・描画は担当しない。時刻は、呼出側が持つ。

### 5.3 SkinnedModelRenderer

- **役割**: `SKINNED_MODEL_DATA` を、頂点Buffer・Index Buffer・ボーン行列の定数Buffer（VS b5）・スキニング用のVSで、変形して描く。材質ごとの拡散色の画像（Mip付き）を所有し、描画範囲ごとに切り替える。
- **主なAPI**: `Initialize(GraphicsSystem&,model)`（`[[nodiscard]]`）、`Uninit`、`Draw(graphicsSystem,camera,params)`。`SKINNED_DRAW_PARAMS`（`worldMatrix`・`boneMatrices`・`color`）、`BONE_CONSTANTS`。
- **所有**: スキニング用のVS・PS・Input Layout、頂点Buffer・Index Buffer、`ConstantBuffer<BONE_CONSTANTS>`、`ConstantBuffer<LIGHT_CONSTANTS>`（PS b3）、材質ごとのSRV、Sampler。
- **`BasicColorPipeline` の借用**: Camera・Object・Materialの定数Bufferを共用し、Bindの後に、スキニング用のVSへ上書きする。
- **契約**: アニメーションの時刻とボーン行列の計算は担当しない。描画先・Render Passは、呼出側が設定する。

## 6. 影の基盤（DirectX）

### 6.1 一覧

| ファイル | 役割 |
|---|---|
| `ShadowConstants.h` | 光の転送データ。`SHADOW_LIGHT_CONSTANTS`（光1灯、128バイト）、`SHADOW_SCENE_CONSTANTS`（光の配列・環境光・光の数、528バイト）。光の最大数 `SHADOW_LIGHT::ns_MAX_LIGHT_COUNT` は4。サイズとフィールドの位置は、`static_assert` で検証する |
| `ShadowLight.h/.cpp` | 影を落とすSpot光1灯の設定（`SHADOW_LIGHT_SETTINGS`）を保持し、光から見たView行列・Projection行列と、Shaderへ送る定数（`MakeConstants`）を作る |
| `ShadowMap.h/.cpp` | 光1灯分の、正方形の深度Textureを所有する。書込用のDSV（D32_FLOAT）と、読取用のSRV（R32_FLOAT）を、同じTextureから作る |
| `ShadowPass.h/.cpp` | 深度パスの開始と終了。開始時に、現在の描画先・Viewport・Depth State・Rasterizer Stateを保存し、終了時に戻す。深度パス用のRasterizer State（DepthBias付き）と、比較Samplerを所有する |

### 6.2 主なAPIと契約

- **`ShadowLight`**: `SetSettings`・`GetSettings`・`GetViewMatrix`・`GetProjectionMatrix`・`GetViewProjectionMatrix`・`MakeConstants(depthBias,shadowTexelSize,isShadowEnabled)`。設定は、向きの正規化、円錐の外側の角度は1〜85度、近Clipは0.01以上、射程は近Clipより大きく、に補正する。視野角は、外側の角度の2倍（縦横比1）。光の動きの決定は、担当しない。
- **`ShadowMap`**: `Initialize(device,resolution)`（`[[nodiscard]]`）、`Uninit`、`Clear`、`GetDepthStencilView`・`GetShaderResourceView`・`GetResolution`・`GetTexelSize`・`IsValid`。同じTextureを、書込と読取に同時にBindしてはならない。
- **`ShadowPass`**: `Initialize(device,cullMode)`、`Uninit`、`Begin(context,shadowMap)`、`End(context)`、`UnbindShadowMaps`（static）、`BindComparisonSampler`、`IsActive`。二重の `Begin` は `false`。`End` は、Vertex Shader・Pixel Shader・Input Layoutを復元しない。
- **slot**: `SHADOW_PASS::ns_FIRST_SHADOW_TEXTURE_SLOT`（4）、`ns_SHADOW_SAMPLER_SLOT`（4）。

### 6.3 1フレームの呼出順（呼出側の契約）

1. 光ごとに、`ShadowLight::SetSettings` で位置・向きを更新する。
2. 光ごとに、`ShadowPass::Begin(context,shadowMap)` → `ShadowLitPipeline::BeginDepthPass(context,光のView・Projection)` → 各モデルの `Draw`（深度パス）→ `ShadowPass::End(context)`。
3. Render Passを戻す（`SetRenderPass(e_OPAQUE)`）。
4. `ShadowLitPipeline::BeginLitPass(context,カメラ,SHADOW_SCENE_CONSTANTS)` → `BindShadowMaps` → `ShadowPass::BindComparisonSampler` → 各モデルの `Draw`（本描画）。
5. 必要なら、`ShadowDepthViewer::Draw`（Debug）で、シャドウマップを、画面の隅へ表示する。

### 6.4 リソースの割当

| 種別 | slot | 内容 |
|---|---|---|
| cbuffer | VS b0 | Camera（`CAMERA_CONSTANTS`）。深度パスでは、光のView*Projection |
| cbuffer | VS/PS b1 | Object |
| cbuffer | VS/PS b2 | Material |
| cbuffer | PS b3 | Light（`LIGHT_CONSTANTS`。`SkinnedModelRenderer` が使う） |
| cbuffer | VS b5 | ボーン行列（`BONE_CONSTANTS`。`SkinnedModelRenderer`） |
| cbuffer | PS b6 | `SHADOW_SCENE_CONSTANTS`（528バイト） |
| cbuffer | PS b7 | `SHADOW_MATERIAL_CONSTANTS`（16バイト。自発光） |
| texture | PS t0 | 拡散色の画像 |
| texture | PS t4〜 | シャドウマップのSRV。光iは t(4+i)。最大4枚 |
| sampler | PS s0 | 画像用（Linear・WRAP） |
| sampler | PS s4 | 影の比較Sampler（LESS_EQUAL・範囲外は白） |

### 6.5 Debugの部品（参考）

- `Source/Debug/H/FreeCamera.h`: 自由に飛び回るデバッグ用カメラ。`InputSystem` を前方宣言し、`MathTypes.h` に依存する。
- `Source/Debug/H/ShadowDepthViewer.h`: シャドウマップの深度を、画面の隅の正方形へ描く。`ShaderBinaryLoader`・`GraphicsErrorLog`・`ConstantBuffer` に依存する。Shaderは `ShadowDepthViewVS.cso`・`ShadowDepthViewPS.cso`。
- どちらも、使う予定のために残す（`UNUSED_ACCEPTED`）。Debugの章は、06-3に載せる。

## 7. Shaders（`Source/Framework/Shaders`）

| ファイル | 役割 | 根拠 |
|---|---|---|
| `ShaderCommon.hlsl` | BasicColorのVS・PSが共有する、定数バッファ（b0 Camera・b1 Object・b2 Material）と、頂点の入出力（`VSInput`・`VSOutput`）。b3（Light）・b4（Post Process）は、割当だけで、宣言・処理はない | 本文を読んだ |
| `BasicColorVS.hlsl`・`BasicColorPS.hlsl` | BasicColorのVSとPS。Materialの `useTexture` が0.5未満なら、画像を読まずObject色を返す | `ShaderCommon.hlsl`・C++側のコメント |
| `SkinnedVS.hlsl`・`SkinnedPS.hlsl` | スキニング用のVS（ボーン行列で変形）と、PS（拡散色に光を掛ける） | `SkinnedModelRenderer.h` のコメント |
| `ShadowCommon.hlsl` | b6・t4〜・s4の宣言。Spotの減衰と、影の判定 | 旧07 |
| `ShadowDepthVS.hlsl` | 位置だけを、光の空間へ変換する深度用VS | 旧07 |
| `ShadowLitVS.hlsl`・`ShadowLitPS.hlsl` | 影付きの描画用VSとPS。PSは、Lambert・Spotの減衰・影・自発光・環境光 | 旧07 |
| `ShadowDepthViewVS.hlsl`・`ShadowDepthViewPS.hlsl` | 深度の表示用。全画面三角形と、深度の可視化 | 旧07 |

- 新規のHLSLは、BOMなしUTF-8。シェーダーモデルは5.0。出力は、`Shaders/` へ `.cso`。
- HLSLの本文は、`ShaderCommon.hlsl` 以外は、読んでいない。

## 8. 変更時の更新方針

- 光の最大数を変える: `ns_MAX_LIGHT_COUNT`、HLSLの配列と繰り返し、SRVのslot数、`SHADOW_SCENE_CONSTANTS` のサイズ（`static_assert`）を、同時に更新する。
- slot番号を変える: `SHADOW_PASS` の定数と、HLSLの宣言を、同時に更新する。
- 追加・改名: 宣言・定義・include・`vcxproj`・`filters`・本書を、同時に照合する。

## 9. 既知の差異（Headerの記述と現行コード）

| 場所 | 内容 | 対応の工程 |
|---|---|---|
| `GraphicsConstants.h`・06-1の2.5 | `LIGHT_CONSTANTS` は、`SkinnedModelRenderer` が使っている。`GraphicsConstants.h` のコメント（「未接続」）と、06-1の記述が、現行と違う | コメントと06-1の修正 |
| `ShaderCommon.hlsl` | `VSInput` のコメントが、削除済みの `ObjModelRenderer` を指している | コメントの修正 |
| `ShadowLitPipeline.h` | `BindShadowMaps` のコメントが「光0〜2のSRV」。光の最大数は4 | コメントの修正 |
| `HudCanvas.h`・`HudRect.h`・`HudSpriteRenderer.h`・`HudTextRenderer.h` | クラス名・型名は `HUD`（大文字）だが、ファイル名は `Hud`。includeは `HUDCanvas.h` などの大文字で書かれ、実際のファイル名と、大文字小文字が違う（Windowsでは動くが、区別する環境ではビルドできない） | M39（ファイル名の改名） |
| `BasicMeshRenderer::Initialize` | 戻り値に `[[nodiscard]]` が付いていない（規約02の8節） | M41 |
| `ShadowModel.h` | `ShadowModelRenderer.h` と `ShadowLitPipeline.h` の両方をincludeする。後者は、前者の中でもincludeされる | 確認の後、整理を判断 |
