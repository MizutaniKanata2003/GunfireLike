# 影のジオラマ 展開メモと既知の制限

作成日: 2026-11-30 JST / 基準: GitHub `ShadowTask` ブランチ、コミット a208aa1（「S21 完了」）/ 状態: 現状の記録。コードの変更はない。

## 1. 現在の構成

| 区分 | ファイル | 役割 |
|---|---|---|
| Framework/DirectX | ShadowConstants.h | b6の転送型。光の最大数は4（528バイト） |
| Framework/DirectX | ShadowMap / ShadowPass / ShadowLight | 深度Texture / 深度パスの開始・終了と比較Sampler / 光の行列と定数 |
| Framework/3D | ShadowLitPipeline / ShadowModelRenderer / ShadowModel | 影付き描画のShader・定数 / メッシュ描画 / 材質つきの静的モデル |
| Framework/3D | ShadowLampGlow / ShadowDust | デスクライトの電球・光の筋 / 光の根本で光るほこり |
| Framework/3D | StaticModelLoader | Assimpによる静的モデルの読込（FBXは材質の自発光を読まない） |
| Shaders | ShadowCommon.hlsl / ShadowLitVS・PS / ShadowDepthVS / ShadowBeamPS / ShadowDustPS | 影の判定・Spot減衰 / 本描画 / 深度 / 光の筋 / ほこり |
| Debug | FreeCamera / ShadowDepthViewer | 自由カメラ / 深度マップの表示 |
| Scene | ShadowDioramaScene（本体）・Layout・Room・RoomLight・Ghost・DebugUi | 本体 / 置き方と光の位置 / 部屋の板 / 部屋の光 / 影だけの人影 / ImGui |

## 2. 光と操作

| 光 | 番号 | 強さ | 備考 |
|---|---|---|---|
| デスクライト | 0 | 1.5 | 明滅あり。ImGuiで基準値を編集 |
| モニター | 1・2 | 0.5 | 部屋の光が強いほど弱まる |
| 部屋の光 | 最後 | 白いLED（100・50・30%）／常夜灯0.3／夜空0.2 | R=ON/OFF、B=LEDの明るさ、N=種類。切替は補間（4秒・種類は6秒）で、途中はキーを受け付けない |

その他のキー: H=深度マップ、L=デスクライト、M=モニター、Tab=マウス操作、F2=タイトル。

## 3. 他のSceneから使う時の呼出順（Framework API）

1. 生成: `ShadowLitPipeline::Initialize` → 光の数だけ `ShadowMap::Initialize(device,解像度)` → `ShadowPass::Initialize(device,Cull)`。
2. 光の設定: `ShadowLight::SetSettings`（位置・向き・円錐・射程・色・強さ）。
3. 毎フレーム、光ごとに: `ShadowPass::Begin(context,shadowMap)` → `ShadowLitPipeline::BeginDepthPass(context,光のView・Projection)` → モデルを描く → `ShadowPass::End`。
4. 本描画: `SetRenderPass(e_OPAQUE)` → `BeginLitPass(context,カメラ,SHADOW_SCENE_CONSTANTS)` → `BindShadowMaps` → `BindComparisonSampler` → モデルを描く。
5. 半透明（光の筋・ほこり）は、`SetRenderPass(e_TRANSPARENT)` で描く。
6. 最後に `ShadowPass::UnbindShadowMaps` で、シャドウマップのSRVを解除する。

HLSLのslot: b6=光の定数、b7=自発光、t4〜t7=シャドウマップ、s4=比較Sampler。

## 4. GunfireLikeへ展開する時の作業（別承認の別工程）

- 影を落とす対象が、スキニングモデル（敵・銃）の場合は、深度用のスキニングVSが必要（ジオラマは静的モデル専用）。
- FreeCameraのGameSceneへの接続。
- 光の数・シャドウマップの解像度の見直し（4灯で、深度パスが4回）。性能は、実機で測る。
- ShadowCommon.hlslの、既存PS（SkinnedPS）からのinclude。
- 既存のRenderer・構造体は変更しない方針を守り、変更が必要なら、理由と影響範囲を先に示す。

## 5. 既知の制限・要確認

| 項目 | 内容 |
|---|---|
| 光の強さの順の食い違い | 固定した順は、LED100% > 50% > 30% > デスクライト(1.5) > モニター(0.5) > 常夜灯(0.3) > 夜空(0.2)。リポジトリの現状は、LED 2.1・1.6・1.2 で、30%（1.2）が、デスクライト（1.5）より弱い。意図した変更か、順を守るかを決める。`ShadowDioramaRoomLight.cpp` 内のコメントの数値（3.4・2.1・1.6）も、現状と合わない |
| 補間中の表示 | ImGuiの部屋の光の表示は、目標の状態。補間の途中は示さない |
| 部屋の光の影 | シャドウマップが1024で、広い円錐のため、影が粗く見える場合がある |
| ほこり | 1粒ごとに描画を呼ぶ（約500回）。重い場合は、粒を減らす |
| モニターの画面 | 色は、光と同じ色で固定。画面に画像を貼る機能はない |
| ライトのモデルの発光 | `Lamp_emission.png` は未使用。電球は、円盤で代用している |
| 光の筋 | カメラが、円錐の内側に入ると、見えなくなる |
| 4ファイル上限 | 複数の工程で、5〜6ファイルを出力した（Shader・クラス・Sceneが一体の変更のため） |
| 500行上限 | `ShadowDioramaScene.cpp` が499行。次に機能を足す前に、光の動き（明滅・倍率）を別ファイルへ分ける |

## 6. 残りの工程

| ID | 内容 | 担当 |
|---|---|---|
| S23 | `python Tools/CodeMetrics.py` を実行し、レポートをリポジトリへ出す。基準（500行・50行・引数4個・ネスト3段・重複）を確認 | ユーザーが実行、結果をAIが確認 |
| S24 | Debug/Release x64のビルド、ウィンドウの大きさ変更・最小化・Alt-Tab、D3D11の診断、GameSceneの退行（敵・銃・HUD）の確認 | ユーザー |
| S25 | CREDITS.mdの整理（下記）、説明用mdの整理 | AIが案を作る |

## 7. CREDITS.md への追記案（要確認）

| 素材 | 入手元・ライセンス | 状態 |
|---|---|---|
| 机・モニター・キーボード・マウス・PCのモデル（OBJ） | mtlに「Created by Kenney (www.kenney.nl)」とある。ライセンスは、配布元のページで確認 | 要確認 |
| デスクライトのモデル（FBX） | 入手元・作者・ライセンスは、リポジトリから読み取れない | 要記入 |
| 床・壁の画像 | 生成画像を使用。生成に使ったツールと、利用条件 | 要記入 |
| 本ジオラマで作ったもの | シェーダー・C++コード・人影のメッシュ | 本プロジェクトの著作物 |

## 8. 更新履歴

| 日付 | 内容 |
|---|---|
| 2026-11-30 | 初版。S21完了時点の構成・API・制限・残りの工程を記録 |
