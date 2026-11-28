# 影のジオラマ 細分化タスク一覧（暗い部屋のPCデスク）

作成日: 2026-11-29 JST
基準: GitHub `ShadowTask` ブランチ、コミット a8997002c66fe4d8f47af95eb6a2031b37e07862（2026-11-28 20:29 UTC）
上位文書: `md/ShadowDiorama_企画改訂_暗い部屋PCデスク_2026-11-29.md`（企画確定）
参照規約: 規約01_運用ルール_v2-0 / 規約02_コーディング規約_v2-0 / 規約03_命名規則_v2-0
参照資料: H・I_細分化タスク一覧 / H4a_銃モデル導入_失敗記録 / 05_現状リファレンス / 06_cpp_h別_役割と依存関係 / GunfireLike_引継ぎ書_2026-11-29
状態: 本書は工程の設計。**コードは未出力**。

## 1. 本書の位置づけと根拠

- 企画は確定。本書は「細分化」の成果で、実装の順序・対象ファイル・完了条件を定める。
- S1（実コード確認）の一部を実施した。読んだのは、ShadowTaskブランチの次のHeaderの本文。
  GraphicsSystem.h / GraphicsConstants.h / RenderStateSet.h / SkinnedModelData.h / SkinnedModelRenderer.h
  および Source/Framework/3D/H・DirectX/H のファイル一覧。
- **未読**（着手前に読む）: 各cpp、Shaders配下のHLSL、SkinnedModelLoader、BasicColorPipeline、SceneManager、TitleScene、Source/Debug配下、vcxproj/filters、main.cpp。
- AIはMSVC・GPU実機を実行できない。コード生成・静的確認・ユーザーのビルド・実機確認を区別して報告する。
- md/05・06は11-12時点のスナップショットで、実コードと異なる（例: 現行は5ステージ構成ではない）。実コードを優先する。

### 1.1 ブランチの注意
- 引継ぎ書は作業基準を `β` と書くが、今回のリポジトリは **ShadowTask**。ShadowTaskのHEADを基準にする。
- ファイル取得は `ref=refs/heads/ShadowTask` を指定する（指定しないと既定ブランチを読む）。
- 前提コミットを毎工程の前に取り直し、基準SHAを報告に書く。

### 1.2 未回答（引継ぎ書7.1）
| 項目 | 状態 |
|---|---|
| GunfireLikeのリポジトリ内に作る | 確定（ShadowTaskブランチ） |
| 使用API | DirectX 11（既存基盤）で進める |
| 規約の適用 | 適用（規約01〜03の参照を指示済み） |
| 提出形式・締切 | **未確認**。マスター計画の最終期限（2027年1月末）とは別の課題期限があれば教えてほしい |

## 2. S1で確認できた既存の実態

| 項目 | 実態 | 影響 |
|---|---|---|
| GraphicsSystem | Device/Context/SwapChain、BackBuffer RTV、DSVを内部に持つ。RTV・DSVの**Getterなし**。Viewportは16:9領域 | 深度パスの前後で、現在のRTV/DSV/Viewportを `OMGetRenderTargets` / `RSGetViewports` で保存して復元する（ShadowPass内に閉じる）。GraphicsSystemへ追加するのは最小限にする |
| RenderStateSet | Blend1＋Depth2＋Rasterizer2。DepthBiasなし | 影用のRasterizer State（DepthBias・SlopeScaledDepthBias）はShadowMap側で自前生成する。RenderStateSetは変更しない |
| e_RenderPass | e_SKY / e_OPAQUE / e_TRANSPARENT / e_SCREEN_UI。**自動復元なし** | 深度パス後に `SetRenderPass(e_OPAQUE)` を呼び直す |
| GraphicsConstants | CAMERA 64B(b0) / OBJECT 80B(b1) / MATERIAL 32B(b2) / LIGHT 32B(b3)。LIGHT・POST_PROCESSの**フィールド変更は禁止**の旨がコメントにある | 既存の構造体は変更しない。影用の定数型は**新規ファイル**に追加する |
| Skinned系の光 | SkinnedModelRendererが `LIGHT_CONSTANTS`（平行光＋環境光）をPS b3へ設定。ボーンはVS b5 | b3・b5は使用済み。新しい影用cbufferは**b6**、影のテクスチャは**t4〜t6**、比較Samplerは**s4**へ割り当てる（既存と衝突しない） |
| SKINNED_VERTEX | position / normal / uv / boneIndices / boneWeights。法線あり | 法線付きの読込は既に実装済み。骨なしFBXを `SKINNED_MODEL_DATA` で読めるかは、SkinnedModelLoader.cppを読んで確認する（474行で余裕26行。**追記しない**） |
| SkinnedModelRenderer | BasicColorPipelineを借りる。スキニングVS上書き。画像はMip付き、材質ごとに切替 | 影付きの静的モデル描画は、新規の `ShadowModelRenderer`（またはDiorama用Renderer）として作る。SkinnedModelRendererは変更しない |
| GraphicsSystem::ClearDepth | あり（銃のオーバーレイ用） | 影の深度パスでは使わない（専用DSVを使う） |
| 500行上限 | SkinnedModelLoader.cpp 474行、GameSession.cpp 約470行 | 該当ファイルへは機能を足さない |

### 2.1 設計判断（S1の結果）
1. 影の機能は Framework に新規ファイルで追加し、既存のRenderer・構造体を変更しない（既存の回帰を避ける）。
2. ジオラマは**静的モデル専用**とする。スキニングモデルの影（深度用のスキニングVS）は**対象外**。GunfireLikeへの展開で必要になったら別工程にする（H4a失敗記録の「共通基盤の回帰」を避けるため）。
3. 影の判定シェーダーは `ShadowCommon.hlsl` に置き、スキニング側のPSからもincludeできる形にする（将来の展開用）。
4. 新規HLSLは**BOMなしUTF-8**。新規のcpp/hはBOM付きUTF-8。
5. 光は3灯（デスクライトSpot＋モニターSpot×2）。影付きライトの数は定数で持ち、デスクライトのみへ縮退できる。

## 3. リソース割当（確定案）

| 種別 | スロット | 内容 | 備考 |
|---|---|---|---|
| cbuffer | b0 | CAMERA_CONSTANTS（既存） | 変更なし |
| cbuffer | b1 | OBJECT_CONSTANTS（既存） | 変更なし |
| cbuffer | b2 | MATERIAL_CONSTANTS（既存） | 変更なし |
| cbuffer | b3 | LIGHT_CONSTANTS（既存・Skinned用） | ジオラマでは使わない |
| cbuffer | b5 | BONE_CONSTANTS（既存） | 使わない |
| cbuffer | **b6** | SHADOW_SCENE_CONSTANTS（新規） | 3灯分のLight行列・位置・色・減衰・Bias・環境光 |
| texture | t0 | 拡散色画像（既存） | 変更なし |
| texture | **t4〜t6** | シャドウマップ（R32_FLOAT SRV）×3 | 灯0=デスクライト、灯1・2=モニター |
| sampler | s0 | 画像用（既存） | 変更なし |
| sampler | **s4** | 比較Sampler（COMPARISON_LESS_EQUAL・BORDER=白） | 範囲外は「影なし」 |

SHADOW_SCENE_CONSTANTSの形（実装時にサイズと16バイト境界を再確認する）:
- 灯ごと: Light View*Projection（64B）、位置＋射程（16B）、方向＋内角cos（16B）、色＋強さ（16B）、外角cos・Bias・テクセルサイズ・影の有効フラグ（16B）＝128B。
- 全体: 灯×3＝384B、環境光色（16B）、灯の数など（16B）＝416B。`static_assert` でサイズを検証する。

## 4. ファイル配置（案）

| 区分 | ファイル | 置き場所 |
|---|---|---|
| Framework | ShadowMap | Source/Framework/DirectX/H・CPP |
| Framework | ShadowPass | Source/Framework/DirectX/H・CPP |
| Framework | ShadowConstants（b6の型） | Source/Framework/DirectX/H |
| Framework | ShadowLight（行列計算） | Source/Framework/3D/H・CPP |
| Framework | ShadowModelRenderer | Source/Framework/3D/H・CPP |
| Shader | ShadowCommon.hlsl / ShadowDepthVS.hlsl / ShadowLitVS.hlsl / ShadowLitPS.hlsl | Source/Framework/Shaders |
| Debug | FreeCamera | Source/Debug/H・CPP |
| Scene | ShadowDioramaScene と部品 | Source/Scene/ShadowDioramaScene/H・CPP |

## 5. 工程一覧

1回の出力は新規・全体置換・部分置換を合わせて4ソースファイル以内。各工程はビルド可能にする。ShaderとvcxprojのHLSL登録の案内は毎回行う。状態は全て **未着手**。

### フェーズA：準備と基盤

| ID | 内容 | 出力ファイル（目安） | 完了条件 |
|---|---|---|---|
| S1-2 | 未読ファイルの確認：Shaders配下、BasicColorPipeline、SkinnedModelLoader.cpp、SceneManager、TitleScene、Debug配下、vcxproj/filters | 読込のみ。結果を本書へ追記 | 骨なしFBXの読込可否、Titleからの遷移方法、Debug配下の既存物を確定 |
| S2 | FreeCamera新規（Debug）。位置・Yaw・Pitch、WASD・Q/E・Shift加速、マウス回転、View行列取得。FpsCameraは変更しない | FreeCamera.h/.cpp（2） | 単体でビルド成功。InputSystemのAPIだけに依存 |
| S3 | ShadowConstants新規。SHADOW_SCENE_CONSTANTSと灯ごとの構造体、サイズassert | ShadowConstants.h（1） | static_assert通過 |
| S4 | ShadowMap新規。R32_TYPELESSのTexture、D32_FLOAT DSV、R32_FLOAT SRV、比較Sampler、影用Rasterizer State（DepthBias・SlopeScaledDepthBias）。解像度は生成時引数。失敗はログ＋部分解放 | ShadowMap.h/.cpp（2） | 生成・解放が単体でできる |
| S5 | ShadowLight新規。位置・向き・内外角・射程からView*Projection（透視）を作る。Directional用の正射影も用意 | ShadowLight.h/.cpp（2） | 固定値で行列が出る |
| S6 | ShadowPass新規。開始時に現在のRTV/DSV/Viewportを保存してShadowMapのDSVへ切替・Clear、終了時に復元 | ShadowPass.h/.cpp（2） | 開始→終了で描画先が元へ戻る |
| S7-1 | ShadowDepthVS.hlsl（位置のみ・Light空間へ変換）とShadowCommon.hlsl（b6・t4〜t6・s4の宣言、Spot減衰、CalcShadowFactor・PCF3×3） | HLSL 2 | CSOが生成される。BOMなし |
| S7-2 | ShadowLitVS/PS.hlsl：Lambert＋Spot減衰＋影係数＋Emissive＋環境光。法線はVS入力を使う | HLSL 2 | CSOが生成される |

### フェーズB：最小デモ（部屋なし・床と立方体）

| ID | 内容 | 出力ファイル（目安） | 完了条件 |
|---|---|---|---|
| S8 | ShadowModelRenderer新規：SKINNED_MODEL_DATA相当のメッシュ（位置・法線・UV）と、プリミティブ（板・箱・円柱）からBuffer生成。深度パス用の描画関数と本描画用の描画関数 | ShadowModelRenderer.h/.cpp（2。超える場合は分割） | 箱と板が描ける |
| S9 | ShadowDioramaScene骨組み：IScene実装（Initialize/Init/Update/Draw/Finalize）。FreeCamera接続。床＋箱1個＋Spot1灯で深度パス→本描画 | Scene新規 2〜3 | 影が床に出る |
| S10 | Titleからの遷移（デバッグキー）。Escで戻る | TitleScene.cpp（部分置換）ほか | 遷移できる。本編の挙動に変化なし |
| S11 | ImGuiでBias・PCF・光位置を調整。Hキーで深度マップ表示（画面隅） | Scene 1〜2 | アクネ・浮きを確認して値を決める |

### フェーズC：作り込み

| ID | 内容 | 完了条件 |
|---|---|---|
| S12 | モデル入手：机・PC・モニター・デスクライトのFBX/GLB（企画書5章）。ライセンスと作者を記録し、CREDITS.mdの追記案を作る | 4種類が揃い、ライセンスが確定 |
| S13-1 | 静的FBXの読込確認（骨なしモデルを既存ローダーで読めるか、S1-2の結果に従う）。読めなければ新規の静的ローダーを設計 | 1モデルが表示できる |
| S13-2 | 4モデルの配置とスケール調整。H4aの教訓に従い、読込成功→相対姿勢→縮尺→位置の順に確認し、値は保存して再起動で再現する | 机上に正しく並ぶ |
| S14 | 部屋：壁4枚と床（テクスチャ付き板）。UVタイリング、画像はH1aの候補を流用または別途入手 | 四方が囲まれる |
| S15 | デスクライトSpotの影付き描画（灯0） | 机・壁へ影が出る |
| S16 | モニターのEmissive画面と、モニター光Spot×2（灯1・2、影付き） | 3灯の影が独立して出る |
| S17 | 複数灯の深度パス（灯の数だけ繰り返し）と、b6・t4〜t6の更新 | 3灯の合成が正しい |
| S18 | 光の動き：デスクライト首振り・明滅、モニター色変化、環境光は暗い青 | 影と光色がリアルタイムに変化 |
| S19 | 影だけの人影（Caster Onlyの板）の横切り演出 | 本体は描かず影だけ映る |
| S20 | カメラ：自動周回／固定／フリーの切替、場面（光のパターン）切替 | 全操作が動作 |
| S21 | 見た目の調整：PCF拡張、法線オフセットBias、暗さ、簡易フォグ | 暗い部屋で影が分かりやすい |

### フェーズD：展開と確認

| ID | 内容 | 完了条件 |
|---|---|---|
| S22 | Framework APIの整理：ShadowMap/ShadowLight/ShadowPass/ShadowCommon.hlslの使い方をジオラマ以外から呼べる形にする。GunfireLikeへの接続（FreeCameraのGameScene接続、スキニング影）は**別承認の別工程**として一覧化 | 展開時の作業が一覧化される |
| S23 | 規約チェックとコード指標の再測定（Tools/CodeMetrics.py）。500行・50行・引数4個・ネスト3段・コメント・命名 | 例外を除き基準内 |
| S24 | Debug/Release x64の確認、リサイズ、最小化、Alt-Tab、D3D11診断。GameSceneへの退行がないこと（敵・銃・HUD） | ユーザー確認 |
| S25 | 説明用md、既知の制限、CREDITSの整理 | md出力 |

## 6. 先行確認が必要な事項（S1-2で解決）

| 項目 | 確認方法 |
|---|---|
| 骨なしFBXを既存SkinnedModelLoaderで読めるか | SkinnedModelLoader.cppを全文取得して、ボーン0本・重みなし頂点の扱いを確認。H4aの「重みなし頂点」の記述（正の重みがないボーンは共有表へ追加しない）と照合 |
| 材質に画像がない場合の扱い | 画像なし材質は、H4aで不透明灰色1画素にした経緯がある。Rendererの現行処理を確認 |
| Shader登録方法 | vcxprojのHLSL設定（シェーダーモデル5.0、出力先 Shaders/、Assetsコピー）を確認 |
| TitleSceneの遷移処理 | ButtonMenuFlow導入後の構造を確認し、デバッグキーの追加位置を決める |
| Debug配下 | 既存のDebugPlayerとFreeCameraの役割が重ならないか確認 |
| InputSystem | マウス差分・Capture・キー取得のAPI名を確認（FreeCameraが使う） |

## 7. リスクと対策

| リスク | 対策 |
|---|---|
| 描画先の復元漏れで画面が真っ黒になる | ShadowPassで保存・復元をまとめ、S6で単独確認する |
| SRVとDSVの同時Bind警告 | 深度パスの前にt4〜t6を必ず解除する |
| RTVなし（深度のみ）の描画でPSが必要になる | 深度パスはPixelShaderをnullptrにする。RTVも空で設定 |
| 影が出ない／全面が影になる | 比較Samplerの向き、行列の転置、Light空間のUV変換（Yの反転）を順に確認。Hキーの深度表示で切り分ける |
| アクネ・Peter Panning | スロープスケールBias、法線オフセット、前面Cullを比較。UIで調整 |
| 既存の回帰 | 既存Renderer・GraphicsSystem・構造体は原則変更しない。変更する場合は理由と影響範囲を明記 |
| 1出力4ファイルを超える | S8のように、先に準備APIを入れて段階分割する |
| ライセンス | CC BYの素材はCREDITSへ作者・URL・版・変更内容を記載。版は取得時に確認する |

## 8. 次の工程

1. **S1-2**：未読ファイルを読み、本書の6章を埋める（コード出力なし）。
2. 続けて **S2（FreeCamera）** → S3 → S4 の順に、実コードを照合してから出力する。
3. ユーザーがビルドして「正常動作確認」と報告した工程から、状態を完了とする。出力済み・コミット済み・確認済みを区別する。

## 9. 更新履歴

| 日付 | 内容 |
|---|---|
| 2026-11-29 | 初版。S1の一部を実施し、リソース割当・ファイル配置・工程S1-2〜S25を定義 |
