# 影のジオラマ 引継ぎ書（最終版・元のSpace向け）

作成日: 2026-12-01 JST
基準: GitHub `ShadowTask` ブランチ、HEAD コミット 87885b675e8a5188f12cdb459dacd45c8996090a「mdファイルの追加」（2026-12-01 14:17 JST）
状態: 課題は**提出済み**。ジオラマのScene・演出スクリプト・専用モデルを削除し、Debug・Releaseのビルドと、Titleから GameScene への遷移は、ユーザーが**正常と確認済み**。コード指標の再測定と、例外の承認も、完了。現在のブランチに、ジオラマのSceneは**存在しない**。

この版は、`md/ShadowDiorama_引継ぎ書_2026-12-01_削除後.md`（13:57時点）の内容を更新したもの。**この版で置き換えること**（古い版は、S27以降を「未実施」と書いている）。

削除前の完成版（ジオラマが動く状態）は、コミット `341eb484b20354782cae91b482d090bb9dd2910b` で参照できる。

## 1. 先に読むこと

- リポジトリ: https://github.com/MizutaniKanata2003/GunfireLike/tree/ShadowTask
- ファイル取得は、`ref=refs/heads/ShadowTask` を指定する（指定しないと、既定ブランチを読む）。GitHubのコード検索は、既定ブランチしか対象にならず、`ShadowTask` では 0件になる。ファイルを直接取得して確認する。
- 規約: `md/規約01_運用ルール_v2-0_2026-11-19.md`・`規約02_コーディング規約_v2-0_2026-11-19.md`・`規約03_命名規則_v2-0_2026-11-19.md`
- 資料:
  - `md/07_影の基盤_役割と依存関係_2026-12-01.md`: 影の基盤（Framework・Debug・HLSL）の役割・API・依存関係。**影の作業は、まずこれを読む**。
  - `md/05_現状リファレンス.md`・`md/06_cpp_h別_役割と依存関係.md`: 2026-11-12のスナップショット。影を含まず、その後の整理（`Scene/Common/Core` への移動、`ButtonMenuFlow` の導入など）と食い違う箇所がある。実コードを優先する。
- 削除済みの文書: `ShadowDiorama_企画改訂_暗い部屋PCデスク_2026-11-29.md` と `ShadowDiorama_細分化タスク一覧_2026-11-29.md` は、最新のコミットの `md/` にない。コミット 341eb48 で読める。
- 提出用の説明: `ShadowDiorama_説明と見どころ_2026-11-30`（md・txt。削除前の内容。リポジトリに置いたかは未確認）

## 2. ユーザーとの進め方

- コードは、**ファイルとして出力**する。部分置換より、**全体置換**を好む。部分置換の時は、置換する箇所を、明示する。
- 見た目の確認を、重視する（影・光・色の見え方）。
- 1回の出力は、ソースファイル4個以内。新規cpp/hは、BOM付きUTF-8。新規HLSLは、BOMなしUTF-8。
- `vcxproj` と `vcxproj.filters` は、ユーザーが送ったファイルを基に、登録の追加・削除を行った全体置換の版を出す（XMLとして正しいことを確認する）。
- AIは、MSVCとGPUの実機を、実行できない。「コード生成」「静的確認」「ユーザーのビルド」「実機確認」を区別して報告する。ユーザーが、ビルドして「正常動作確認」と報告した工程から、完了とする。
- ビルドは、`/MP` とプリコンパイル済みヘッダーで、Debug 14秒・Release 17秒。
- Pythonは、再インストールが必要になった（Python install managerで導入）。`python` が「Python」としか出ない場合は、アプリ実行エイリアスをオフにする。

## 3. 経過

| 区分 | 内容 |
|---|---|
| S2〜S25 | 影の基盤、静的モデル、ジオラマのScene、光の補間、ほこり、光の筋、影だけの人影、説明の出力。提出済み。 |
| S23 | コード指標の測定と、引数の超過2件・重複の修正（`PrimitiveMeshFactory.cpp`・`ShadowLitPipeline.cpp`）。 |
| MathTypes整理 | `MathTypes.h` の追加分12個の `using` に、コメントとグループ化を行った。 |
| S26 | 依存の洗い出し。`TitleScene.cpp` からF2遷移を削除。`vcxproj`・`filters` から削除分を外し、Scene・ほこり・光の筋・専用モデルを削除した（コミット 8cf7172・2f2d826）。正常動作を確認済み。 |
| S27 | 削除後のコード指標の再測定。例外2件を承認（6章）。**完了** |
| S28 | `07_影の基盤_役割と依存関係` を作成し、コミット済み（コミット 87885b6）。**完了**。ただし、05・06へ注記を貼る作業は、コミットに含まれていない（8章） |
| S29 | CREDITS：ジオラマの専用モデルを削除したため、**更新不要**（ユーザー判断）。現在の `CREDITS.md` は、銃のモデル4つ（Sketchfab、JUST）と、Assimpのみを記載している。 |

## 4. 現在のShadow関連ファイル

詳細は、`07` を参照。

| 区分 | ファイル |
|---|---|
| Framework 3D | `ShadowLitPipeline`・`ShadowModel`・`ShadowModelRenderer`・`StaticModelLoader`・`StaticModelData`・`PrimitiveMeshFactory` |
| Framework DirectX | `ShadowMap`・`ShadowPass`・`ShadowLight`・`ShadowConstants` |
| Shader | `ShadowCommon.hlsl`・`ShadowDepthVS.hlsl`・`ShadowLitVS.hlsl`・`ShadowLitPS.hlsl`・`ShadowDepthViewVS.hlsl`・`ShadowDepthViewPS.hlsl` |
| Debug | `FreeCamera`・`ShadowDepthViewer` |
| 共通 | `MathTypes.h` |

### 削除したもの（理由と、作り直す時の注意）

| 削除したもの | 理由 | 作り直す時の注意 |
|---|---|---|
| `Source/Scene/ShadowDioramaScene/` の全て | Debug用に、作り直す方針 | 旧実装は、メンバーが29個で、規約02の上限（15個）を超えていた。光の管理を、別のクラスへ分けること。 |
| `ShadowDust`・`ShadowDustPS.hlsl`（ほこり） | 粒の範囲が、コードに固定されていた。GameSceneに不要 | 範囲・粒の数・乱数の種を、引数の構造体にする。 |
| `ShadowLampGlow`・`ShadowBeamPS.hlsl`（電球・光の筋） | Shaderが `lights[0]` と `t4` に固定。電球と光の筋が1つのクラスにあった。GameSceneに不要 | 光の番号と寸法を、指定できる形にする。 |
| TitleScene のF2遷移 | ジオラマの入口 | Debug用ジオラマを作る時に、入口を、改めて決める。 |
| ジオラマ専用のモデル・画像 | 不要 | 旧コードは、341eb48 で読める。 |

## 5. 設計の要点

- 影は、深度バッファシャドウ。光ごとに、シャドウマップを持ち、深度パスの後に、本描画で比較する。
- 影付きの光の最大数は、`SHADOW_LIGHT::ns_MAX_LIGHT_COUNT`（4灯）。
- 定数Bufferは、VS b0=Camera・b1=Object・b2=Material、PS b6=影付きの光（528バイト）、PS b7=自発光（16バイト）。シャドウマップのSRVは、t4から。比較Samplerは、s4。
- 既存のRenderer・`GraphicsSystem`・構造体は、変更しない方針。影の機能は、新規ファイルで追加した。
- 影の対象は、**静的モデルのみ**。スキニング（敵・銃）の影は、対象外。GameSceneへの展開は、別承認の別工程。
- 深度パスの前後で、描画先・Viewport・Stateを、保存・復元する（`ShadowPass`）。深度パス後に、`SetRenderPass(e_OPAQUE)` を呼び直す。`ShadowPass::End` は、Vertex Shader・Pixel Shader・Input Layoutを、復元しない。
- `StaticModelLoader` は、**Assimp**を使う（OBJ・FBXなど。ボーンとアニメーションは、扱わない）。

## 6. コード指標（2026-12-01 の再測定）

| 項目 | 基準 | 超過 |
|---|---|---|
| 対象 | — | ファイル215個・関数950個・クラス251個 |
| 関数の本体の行数 | 50行 | 1（`WinMain` 102行） |
| ネストの深さ | 3段 | 0 |
| 関数の引数の数 | 4個 | **0** |
| クラスのメンバー数 | 15個 | 1（`GAME_DEBUG_INFO` 28個） |
| ファイルの行数 | 500行 | 0 |
| 重複 | 10行以上 | 15 |

- ジオラマ側で、直す必要のある超過は、**0件**。
- ユーザーが承認した例外（規約02の13.8）:
  - `RenderStateSet.cpp` と `ShadowPass.cpp` の17行（D3D Descの代入の列）。
  - `BasicColorPipeline.cpp` と `ShadowLitPipeline.cpp` の10行（`Uninit` の解放の列）。
  - `WinMain`（102行）と `GAME_DEBUG_INFO`（28メンバー）は、ジオラマとは無関係の、以前からのコードで、**今回の範囲外**として扱う。
- 記録済みの例外（ファイル先頭に理由あり）:
  - `SkinnedModelLoader`・`StaticModelLoader`・`SkinnedAnimationLoader` の重複（22・12・10行）。
  - `TitleScene` と `ResultScene` の重複（cpp 20行、h 14行・13行）。F2の遷移の削除で、14行から20行に増えた。
- 残りの重複は、ジオラマと無関係で、以前からのコード（`GameDebugController`・`GameScene`・`ShotController`・`AreaTelegraph`・`BossController`・`GameDebugUi`・`TextureLoader`・`ObjModelRenderer` など）。
- 測定コマンド: `python Tools/CodeMetrics.py`。出力は `Tools/CodeMetricsOutput/`（コミット 87885b6 で、削除後の値に更新済み）。

## 7. 作り直す場合の指針（Debug用ジオラマ）

- 仕様は、**未定**。何を確認するためのSceneにするか（影のBias・PCF・光の値の調整など）、Titleからの入口をどうするかを、ユーザーと決める。
- 規約02の基準（クラス400行・メンバー15個、関数50行、引数4個）を、最初から守る設計にする。旧実装の問題（メンバー29個）を、繰り返さない。
- 使える部品: `FreeCamera`（デバッグ用カメラ）、`ShadowDepthViewer`（深度の表示）、`PrimitiveMeshFactory`（箱・板・円柱）、`StaticModelLoader`（モデルの読込）。
- ほこりと光の筋は、必要になったら、範囲・光の番号を引数にして、作り直す。

## 8. 未解決・要確認

| 項目 | 状態 |
|---|---|
| 05・06への注記 | `07` を参照する旨の注記は、まだ貼られていない（コミット 87885b6 に、05・06 の変更はない）。貼る文面は、会話で提示済み。 |
| 古い引継ぎ書 | `md/ShadowDiorama_引継ぎ書_2026-12-01_削除後.md` は、この版で置き換える（S27以降を「未実施」と書いているため）。 |
| 引継ぎ書の参照 | `GunfireLike_引継ぎ書_2026-11-29.md` は、削除済みのShadow文書を参照している。更新するか、確認する。 |
| 銃のモデルのライセンス（GameScene用） | `CREDITS.md` の「版: 確認する」が、4つとも未記入。元のモデルのライセンス（mozberglog・DelthorGames）も、未確認。ジオラマとは無関係。 |
| Assimp | 配布する場合は、ライセンス文の同梱が必要（`CREDITS.md` に記載）。`vcxproj` での設定は、未確認。 |
| 提出後の扱い | 提出形式・締切は、確認していない。 |
| Debug用ジオラマの仕様 | 未定（7章）。 |
| GameSceneへの影の展開 | 別承認の別工程。未着手。 |

## 9. 次の工程の案

1. 05・06 へ、注記を貼る（ユーザー作業）。
2. 古い引継ぎ書を、この版で置き換える（ユーザー作業）。
3. Debug用ジオラマの仕様を決める。
4. 仕様に沿って、Sceneを作り直す（4ファイル以内ずつ）。
5. 別承認: GameSceneへの影の展開、`WinMain`・`GAME_DEBUG_INFO` の指標の改善、銃のモデルのライセンスの確認。

## 10. 更新履歴

| 日付 | 内容 |
|---|---|
| 2026-12-01 | 初版。提出後の状態を記載 |
| 2026-12-01 | 削除後の版。コミット 8cf7172 を基準に、削除したものの理由を記載 |
| 2026-12-01 | 最終版。コミット 87885b6 を基準に、S27〜S29の完了、コード指標の再測定、例外の承認を記載 |
