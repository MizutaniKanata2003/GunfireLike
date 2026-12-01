# 影のジオラマ 引継ぎ書（元のSpace向け・削除後の版）

作成日: 2026-12-01 JST
基準: GitHub `ShadowTask` ブランチ、HEAD コミット 8cf7172f101fd324214ec68e98f8eac70845568d「GameSceneに不要なスクリプト削除」（2026-12-01 13:57 JST）
状態: 課題は**提出済み**。ジオラマのScene・演出スクリプトを削除し、Debug・Releaseのビルドと、Titleから GameScene への遷移を、ユーザーが**正常と確認済み**。現在のブランチに、ジオラマのSceneは**存在しない**。

削除前の完成版（ジオラマが動く状態）は、コミット `341eb484b20354782cae91b482d090bb9dd2910b` で参照できる。作り直しの時に、旧コードを読む場合は、この SHA を `ref` に指定する。

## 1. 先に読むこと

- リポジトリ: https://github.com/MizutaniKanata2003/GunfireLike/tree/ShadowTask
- ファイル取得は、`ref=refs/heads/ShadowTask` を指定する（指定しないと、既定ブランチを読む）。GitHubのコード検索は、既定ブランチしか対象にならず、`ShadowTask` では 0件になる。ファイルを直接取得して確認する。
- 規約: `規約01_運用ルール_v2-0_2026-11-19.md`・`規約02_コーディング規約_v2-0_2026-11-19.md`・`規約03_命名規則_v2-0_2026-11-19.md`
- 資料: `05_現状リファレンス.md`・`06_cpp_h別_役割と依存関係.md`（11-12時点のスナップショット。**ジオラマの追加・削除を反映していない**。実コードを優先する）
- 企画・タスク: `md/ShadowDiorama_企画改訂_暗い部屋PCデスク_2026-11-29.md`・`md/ShadowDiorama_細分化タスク一覧_2026-11-29.md`（工程の状態欄は、初版のまま「未着手」。実際は、3章のとおり）
- 提出用の説明: `ShadowDiorama_説明と見どころ_2026-11-30`（md・txt。削除前の内容）

## 2. ユーザーとの進め方

- コードは、**ファイルとして出力**する。部分置換より、**全体置換**を好む。部分置換の時は、置換する箇所を、明示する。
- 見た目の確認を、重視する（影・光・色の見え方）。
- 1回の出力は、ソースファイル4個以内。新規cpp/hは、BOM付きUTF-8。新規HLSLは、BOMなしUTF-8。
- `vcxproj` と `vcxproj.filters` は、ユーザーが送ったファイルを基に、登録の追加・削除を行った全体置換の版を出す（XMLとして正しいことを確認する）。
- AIは、MSVCとGPUの実機を、実行できない。「コード生成」「静的確認」「ユーザーのビルド」「実機確認」を、区別して報告する。ユーザーが、ビルドして「正常動作確認」と報告した工程から、完了とする。
- ビルドは、`/MP` とプリコンパイル済みヘッダーで、Debug 14秒・Release 17秒。

## 3. 経過

| 区分 | 内容 |
|---|---|
| S2〜S25 | 影の基盤（ShadowMap・ShadowPass・ShadowLight・HLSL）、静的モデル、ジオラマのScene、光の補間、ほこり、光の筋、影だけの人影、説明の出力。提出済み。 |
| S23 | コード指標の測定と、引数の超過2件・重複の修正（`PrimitiveMeshFactory.cpp`・`ShadowLitPipeline.cpp`）。ビルド確認済み。 |
| MathTypes整理 | `MathTypes.h` の追加分12個の `using` に、コメントとグループ化を行った。反映済み（コミット 341eb48）。 |
| S26-1・S26-2 | 削除前の依存の洗い出し。`TitleScene.cpp` からF2遷移を削除。`vcxproj`・`filters` から、削除分の登録を外した。Scene・ほこり・光の筋を削除した（コミット 8cf7172）。正常動作を確認済み。 |

## 4. 現在のShadow関連ファイル

### 4.1 Framework（残している）

| 区分 | ファイル |
|---|---|
| 3D | `ShadowLitPipeline`・`ShadowModel`・`ShadowModelRenderer`・`StaticModelLoader`・`StaticModelData`・`PrimitiveMeshFactory` |
| DirectX | `ShadowMap`・`ShadowPass`・`ShadowLight`・`ShadowConstants` |
| Shader | `ShadowCommon.hlsl`・`ShadowDepthVS.hlsl`・`ShadowLitVS.hlsl`・`ShadowLitPS.hlsl`・`ShadowDepthViewVS.hlsl`・`ShadowDepthViewPS.hlsl` |
| 共通 | `MathTypes.h`（`XM_PI`・`XM_2PI`・回転行列・ベクトル演算などを追加整理済み） |

### 4.2 Debug（残している）

- `FreeCamera`（WASD・Q/E・Shift・マウス回転）
- `ShadowDepthViewer`（シャドウマップの深度を、画面の隅へ表示）

### 4.3 削除したもの（理由と、作り直す時の注意）

| 削除したもの | 理由 | 作り直す時の注意 |
|---|---|---|
| `Source/Scene/ShadowDioramaScene/` の全て（Scene・Layout・Room・RoomLight・Ghost・DebugUi） | Debug用に、作り直す方針 | 旧実装は、メンバーが29個で、規約02の上限（15個）を超えていた。光の管理を、別のクラスへ分けること。 |
| `ShadowDust`・`ShadowDustPS.hlsl`（ほこり） | 粒の範囲（机の周り・部屋の幅8）が、コードに固定されていた。GameSceneに不要 | 範囲・粒の数・乱数の種を、引数の構造体にする。 |
| `ShadowLampGlow`・`ShadowBeamPS.hlsl`（電球・光の筋） | Shaderが `lights[0]` と `t4` に固定。電球と光の筋が、1つのクラスにあった。GameSceneに不要 | 光の番号と寸法を、指定できる形にする。電球は、必要なら、別にする。 |

## 5. 設計の要点（残っている部分）

- 影は、深度バッファシャドウ。光ごとに、シャドウマップを持ち、深度パスの後に、本描画で比較する。
- 影付きの光の最大数は、`SHADOW_LIGHT::ns_MAX_LIGHT_COUNT`（4灯）。
- 定数Bufferは、VS b0=Camera・b1=Object・b2=Material、PS b6=影付きの光、PS b7=自発光。シャドウマップのSRVは、t4から。計画では、比較Samplerは s4。
- 既存のRenderer・`GraphicsSystem`・構造体は、変更しない方針。影の機能は、新規ファイルで追加した。
- 影の対象は、**静的モデルのみ**。スキニング（敵・銃）の影は、対象外。GameSceneへの展開は、別承認の別工程。
- 深度パスの前後で、描画先・Viewport・Stateを、保存・復元する（`ShadowPass`）。深度パス後に、`SetRenderPass(e_OPAQUE)` を呼び直す。
- 床と壁は、`PrimitiveMeshFactory::CreatePlane` の板を、回転して置く構成だった（天井はなかった）。

## 6. コード指標の状況

- 最後の測定（2026-11-30）: ファイル231個・関数1025個。関数の長さ1件（`WinMain` 102行）、引数2件、クラス2件、重複16件。
- その後の修正: `AppendTriangle`・`CreateVertexShader` の引数の超過、`ShadowLitPipeline` と `ShadowDepthViewer` の重複。`ShadowDioramaScene`（メンバー29個）は、削除済み。
- **削除後の再測定は、まだ報告されていません**。コマンド: `python Tools/CodeMetrics.py`（Windowsで `python` が動かない場合は、`py` を使う）。出力は `Tools/CodeMetricsOutput/`。
- 例外として扱う案（ユーザーの承認は、まだ）:
  - `SkinnedModelLoader`・`StaticModelLoader`・`SkinnedAnimationLoader` の、文字列変換・画像探索の重複（規約02の13.8。`StaticModelLoader.cpp` の先頭に、理由を記載済み）。
  - `RenderStateSet.cpp` と `ShadowPass.cpp` の、D3D Descの代入の列。
  - `BasicColorPipeline.cpp` と `ShadowLitPipeline.cpp` の、`Uninit` の解放の列。
- ジオラマ以外（`WinMain`、`GAME_DEBUG_INFO`、GameScene・TitleScene・ResultScene などの重複）は、元からのコード。

## 7. 未解決・要確認

| 項目 | 状態 |
|---|---|
| 素材のライセンス・CREDITS | **未確認**。机・モニター等のモデル（mtlに「Created by Kenney」）、デスクライトのモデル、床・壁の画像の入手元と条件。 |
| 削除後のコード指標 | 再測定が未実施。 |
| 例外の承認 | 6章の3件が、未確認。 |
| 05・06の資料 | ジオラマの追加・削除を、反映していない。更新が必要。 |
| 企画・細分化タスクの状態欄 | 初版のまま。更新が必要。 |
| ジオラマ用のAssets | 机・モニター・デスクライトのモデル、床・壁の画像が、リポジトリに残っているか、未確認。 |
| Debug用ジオラマの仕様 | **未定**。何を確認するためのSceneにするか（影のBiasと光の値の調整など）、Titleからの入口をどうするか。 |
| 提出後の扱い | 提出済み。提出形式・締切は、確認していない。 |

## 8. 次の工程の案

1. **S27**: 削除後のコード指標の再測定と、例外の承認。
2. **S28**: 05・06・企画・細分化タスクの更新（ジオラマの削除を反映）。
3. **S29**: CREDITS の整理（モデルと画像の入手元）。
4. **S30**: Debug用ジオラマの仕様決定と、作り直し。必要なら、ほこりと光の筋も、汎用の形で作り直す。
5. **別承認**: GameSceneへの影の展開（`FreeCamera` の接続、スキニングの影）。

## 9. 更新履歴

| 日付 | 内容 |
|---|---|
| 2026-12-01 | 初版。提出後の状態を記載 |
| 2026-12-01 | 削除後の版。コミット 8cf7172 を基準に、現在のファイル構成と、削除したものの理由を記載 |
