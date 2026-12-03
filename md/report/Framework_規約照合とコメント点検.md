# Framework 規約照合・コメント点検（全89ファイル読了。2026-12-03 規約の再読込による訂正済み。同日、M22の規約チェックの結果と照合済み）

作成日: 2026-12-03 / 基準: GitHub `MizutaniKanata2003/GunfireLike` ブランチ `ShadowTask`（基準コミットSHAは未確定）
照合した規約: 規約01_運用ルール_v2.0、規約02_コーディング規約_v2.0、規約03_命名規則_v2.0（2026-12-01版。規約02は、2026-12-03に、9節へ「コメントに書かない内容」を追加）。**訂正版は、3文書の本文を再読込して照合した**（初版は、記憶で照合したため、誤りがあった）。
本書は点検の記録であり、コード・企画書・規約の変更を含まない。対応は、ユーザーの承認後に、別タスクとして行う。
読んだ内容は、リポジトリの `ShadowTask` ブランチの本文で、ビルド・実機の確認は行っていない。

## 訂正の記録（2026-12-03）

| 初版の記述 | 規約の本文 | 訂正 |
|---|---|---|
| C4: Assimpなど外部ライブラリのincludeに、用途コメントがない | 規約02の3節・9節: 用途を書くのは、C++標準ライブラリとWindows Header | 外部ライブラリの指摘を削除 |
| C4: includeグループの並びは、要照合 | 規約02の3節: Windows → C++標準 → 外部ライブラリ → Debug → Framework → Scene | 違反として確定（`MeshBuffers.h`・`SkinnedModelRenderer.h`） |
| C6: 型の別名（`BoneMatrixArray`・`CameraConstants` など）は、CamelCaseで規約と異なる | 規約03の2節: 型エイリアスは、アッパーキャメルケース | 適合。削除 |
| C6: 略語始まりのローカル変数（`HUD_canvas`・`HP_ratio`・`OBJ_index`・`UV_index`）は、不統一 | 規約03の3節: 略語から始まる場合も、大文字を維持（例: `UI_state`） | 適合。削除 |
| A35・C6: `UV` を `uv` へそろえる | 規約03の3節: 略語は大文字を維持 | 逆。`UV`・`UVTiling` が適合で、`uv`・`uvTiling` が違反 |
| C6: クラスの定数の名前は、要照合 | 規約03の2節: 定数メンバーは、`m_` + アッパースネークケース | `HudCanvas::VIRTUAL_WIDTH` が違反、`ViewportFit::m_ASPECT_WIDTH` が適合 |
| C9: `[[nodiscard]]` の不統一 | 規約に規定がない | 規約違反ではなく、規約の抜け。C9を「規約外の提案」へ移す |
| 2章の冒頭: 規約が、経緯・工程名・将来の予定の記述を禁じる | 規約02の9節が禁じるのは、「仮値」などの暫定の説明。規約01の3章7節は、実装と矛盾する古い説明がないことを確認する。経緯・工程名・将来予定の明文の禁止は、現行の本文にない（2026-12-03に、規約02の9節へ追加する） | 2章を、「実態と矛盾する（違反）」と、「新しい規定の対象」に分ける |
| C3: 欠落を見つけていないファイルに、`ObjModelRenderer.cpp`・`ShadowLitPipeline.cpp`・`PrimitiveMeshFactory.cpp` を挙げた | M22の規約チェック（`rules.csv` のC1）が、`ObjModelRenderer.cpp` に6件、`ShadowLitPipeline.cpp` に4件、`PrimitiveMeshFactory.cpp` に3件を検出 | 誤り。3章のC3を訂正した |
| C4: includeの並びの違反は、`MeshBuffers.h`・`SkinnedModelRenderer.h` の2件 | M22のI1が、8件を検出（`windows.h` がC++標準より後にある3つのcpp、`TextureLoader.cpp` の2件、`Logger.cpp`、`MeshBuffers.h`、`SkinnedModelRenderer.h`） | 漏れ。3章のC4へ追加した |
| C5: cppの1文の関数は、`CollisionWorld::Clear` だけ | M22のH1が、`BasicColorPipeline::IsValid`・`ShadowLitPipeline::IsValid` も検出 | 漏れ。3章のC5へ追加した |
| C6: N8（略語）は、`uv`・`uvTiling` だけ | M22のN8が、`PrimitiveMeshFactory.cpp` の `uvScale`・`uvRepeat`、`BasicColorPipeline.h` の `uvTiling` も検出 | 漏れ。3章のC6へ追加した |

## 0. 読込状況

`Source/Framework/` は、`Tools/CodeMetricsOutput/files.csv` で、89ファイル（`Imgui/` の外部ライブラリ、`Shaders/` のHLSLは含まない）。**全89ファイルを読了した**（cpp・Headerとも）。

- `SceneParts`（4）: `LoadingScreen`・`FadeOverlay`（cpp・h）
- `Etc`（9）: `Logger`（cpp・h）・`GameTimer`（cpp・h）・`FrameMonitor.h`・`MathTypes.h`・`GameObject.h`・`InitCheck.h`・`AppConfig.h`
- `Audio`（2）: `AudioSystem`（cpp・h）
- `Input`（4）: `InputSystem`・`FpsCamera`（cpp・h）
- `Collision`（7）: `CollisionWorld`・`CollisionMath`・`CollisionResolver`（cpp・h）・`CollisionShapes.h`
- `2D`（9）: `HudCanvas`・`HudRenderer`・`HudSpriteRenderer`・`HudTextRenderer`（cpp・h）・`HudRect.h`
- `DirectX`（26）: `GraphicsSystem`・`RenderStateSet`・`TextureLoader`・`GraphicsErrorLog`・`ShadowPass`・`ShadowMap`・`ShadowLight`・`MeshBuffers`・`ShaderBinaryLoader`・`SamplerFactory`（cpp・h）、`GraphicsConstants.h`・`ShadowConstants.h`・`ConstantBuffer.h`・`ViewportArea.h`・`VertexFormat.h`
- `3D`（28）: `BasicColorPipeline`・`BasicMeshRenderer`・`ObjModelRenderer`・`PrimitiveMeshFactory`・`ShadowLitPipeline`・`ShadowModel`・`ShadowModelRenderer`・`SkinnedAnimationLoader`・`SkinnedAnimationPlayer`・`SkinnedModelLoader`・`SkinnedModelRenderer`・`StaticModelLoader`（cpp・h）、`CameraMatrices.h`・`SkinnedAnimationData.h`・`SkinnedModelData.h`・`StaticMeshData.h`・`StaticModelData.h`
- 対象外: `Imgui/`（外部ライブラリ）、`Shaders/`（HLSL）。`ImGuiManager` の所在は、未確認

注意: GitHubのコード検索（`search_code`）は、既定ブランチ（旧い構成）を検索するため、`ShadowTask` ブランチの内容を反映しない。使用箇所の確認は、リポジトリを手元でフォルダー全体検索して行うこと。

M22の規約チェック（`Tools/CodeMetrics.py`。`RuleChecks.py` 第3版。`rules.csv`）との照合結果は、各項目へ反映し、7章に表にまとめた。`rules.csv` のうち、レポートに載るのは、各規則の先頭12件だけのため、全件の照合は、未実施。

## 1. 挙動・設計に関わる点

| ID | 重要度 | 内容 | 根拠 | 対応案 |
|---|---|---|---|---|
| A1 | 中 | `Logger::Write` が、改行を付けていない可能性が高い | `Logger.cpp`: 実際の連結は `log_message += L"";`（空文字列）。`Logger.h`（「末尾に改行を一つ追加して出力する」「空文字列でも接頭辞と改行を出力する」）と `Logger.cpp`（「本文、改行の順で連結」）の、両方のコメントは、改行を付けると書く。`OutputDebugStringW` は改行を付けないため、出力ウィンドウで、複数のログが1行につながる可能性がある（実機の確認は未実施。`AudioSystem` は、各文字列の末尾に `\n` を付けて、`OutputDebugStringW` を直接呼ぶ） | 意図を確認し、`L"\n"` にする（コメントと実装を合わせる） |
| A2 | 中 | `AudioSystem` が、`Logger` を通さず、`OutputDebugString` を直接呼ぶ（約15か所） | `AudioSystem.cpp` の `Initialize`・`Update`。分類・重要度のない、書式の異なるログになる | `Logger::Write`（`e_AUDIO`）へそろえる |
| A3 | 中 | `AudioSystem.cpp` に、ほぼ同じ形の関数が11個ある | BGM 4つ（`PlayTitleBgm` ほか）が、音声データ・音量だけ違う同一手順。SE 7つも同様。規約02の13.8（`CodeMetrics` の重複14件の候補） | 表（音声・音量の組）と、共通の補助関数にする |
| A4 | 低 | 未使用の可能性のある音声関数 | `PlayShopBgm`・`PlayResultBgm`（`ResultScene` は、`ButtonMenuFlow` 経由で、タイトルのBGMを使う）。`PlayWarpSe`・`PlayPurchaseSe`・`PlayDamageSe`・`PlaySpecialSe`・`PlayEnemyDefeatSe`・`PlayLowHpSe` も、Scene側の読込範囲で、呼出しを見つけていない（リポジトリ全体の検索は、未実施） | 全検索し、未使用の関数と音声ファイルの扱い（β版の音の整理）を、ユーザーが判断 |
| A5 | 低 | 起動時に、全音声（BGM 4＋SE 7）を、同期で読み込む。1つでも失敗すると、起動が失敗する（`main.cpp` は、Audio失敗で-4） | `AudioSystem::Initialize` | 現状の仕様として、05に記載。起動時間の実測は、未実施 |
| A6 | 中 | `FadeOverlay::Initialize` は、画像（`FadeBlack.png`）の読込に失敗すると、`false` を返す。`LoadingScreen::Initialize` は、画像が読めなくても、`true` を返す | `FadeOverlay.cpp` と `LoadingScreen.cpp` の違い。`FadeOverlay.h` は、「falseの場合も、フェードの進行と完了の判定は動作する。Drawは何も描かない」と書く。呼出側（`main.cpp`・`SceneManager`）が、`false` を起動の失敗にするかは、未確認 | どちらかにそろえる（判断が必要）。呼出側の扱いを、確認 |
| A7 | 低 | `FadeOverlay::StartFadeOut` / `StartFadeIn` は、現在のAlphaの連続性を保たない（切替の瞬間に、Alphaが0または1へ飛ぶ） | コメントに「現在Alphaの連続性は保持しない」 | 現状の仕様として、05へ記載。見た目に違和感があれば、改善 |
| A8 | 低 | 経過時間の初期化に、Alphaの定数を使っている | `FadeOverlay.cpp`: `m_elapsedTime = ns_FULLY_TRANSPARENT_ALPHA;`。名前と用途が合わない（規約02の13.4） | 0の定数を、別に用意する |
| A9 | 低 | FPSを測る処理が、2つある | `GameTimer`（`GetFrameRate`。1秒ごとの平均）と、`FrameMonitor`（0.5秒ごとの平均をタイトルへ表示）。`GetFrameRate` の呼出し元は、未確認 | 全検索し、未使用なら削除 |
| A10 | 低 | `GameObject.h` が、未使用の可能性がある | Sceneの派生は `IScene` で、`GameObject` の派生クラスを、読んだ範囲に見つけていない（`Scene/Common` 全79ファイル・`GameScene`・`TitleScene`・`ResultScene` を読了）。`Initialize`・`Init` の両方を持つ | 全検索し、未使用なら削除（規約02の13.4。vcxprojの更新を伴う） |
| A11 | 中 | `MathTypes.h` が、DirectXTKの `Audio.h`・`SpriteBatch.h`・`SpriteFont.h` を、全ての利用ファイルへ、持ち込む | `MathTypes.h` のinclude。数学だけが必要なファイルも、音声・文字のHeaderに依存する。ビルド時間と依存の広がりに影響 | 分割案（数学・COM・描画・音声）を、別タスクで判断 |
| A12 | 低 | `InputSystem`: フォーカスを失うと、マウスのCaptureが解除され、自動では戻らない | `OnWindowMessage` の `WM_KILLFOCUS`。再開は、F1（`GameSession`）か、Sceneの再開始 | 現状の仕様として、05に記載 |
| A13 | 低 | `ns_TWO_PI` が、3か所に定義されている | `LoadingScreen.cpp`・`EnemyAnimationTable.h`・`WeaponSystem.cpp`。`MathTypes.h` は `XM_2PI` を公開している（`PrimitiveMeshFactory.cpp` は、`XM_2PI` を使っている） | `XM_2PI` を使う |
| A14 | 中 | `GraphicsSystem::Resize` が、旧い描画先のBindを解除せずに、`ResizeBuffers` を呼ぶ | `GraphicsSystem.cpp`: `ReleaseRenderTargets`（メンバーのViewだけを解放）の後に `ResizeBuffers`。`BeginFrame` が `OMSetRenderTargets` でBindしたViewへの参照が、Context側に残るため、Direct3D 11では、`ResizeBuffers` が失敗し得る（ウィンドウのサイズ変更時の実機確認は、未実施）。失敗すると、保持サイズが0になり、以後、描画されない | ウィンドウのサイズを変えて確認する。必要なら、`OMSetRenderTargets(0,…)` で解除してから、Resizeする（承認後） |
| A15 | 中 | `HudTextRenderer::Initialize` は、Fontの読込失敗（ファイルがない場合）で、例外が出ると、捕捉されず、異常終了する可能性がある。また、失敗時に、自分で解放しない。`Initialize` の契約が、Rendererごとに異なる | `HudTextRenderer.cpp`: `std::make_unique<SpriteFont>(device,ns_HUD_FONT_PATH)` を、例外の捕捉なしで呼ぶ。`HudTextRenderer.h`・`HudRenderer.h` は、「再初期化前はUninitを呼ぶこと」と、呼出側に求める。`HudSpriteRenderer`・`BasicMeshRenderer`・`FadeOverlay`・`LoadingScreen` は、先頭で `Uninit` し、失敗時も、`Uninit` して `false` を返す | 他のRendererと同じ契約にそろえる（判断が必要） |
| A16 | 低 | `HudRenderer` の `DrawCrosshair`・`DrawPlayerHealthBar`・`DrawLowHealthWarning` が、`GameHud` が描く画像のHUDと、機能が重複している可能性がある | `HudRenderer.cpp`（302行）。現行の呼出し元は、未確認（05の12章のHUDの記述は `GameHud.cpp` による） | 全検索し、未使用なら削除 |
| A17 | 低 | 基準Canvas（1280×720）の数値が、複数の場所にある | `HudCanvas::VIRTUAL_WIDTH/HEIGHT`、`HudRenderer.cpp` の `ns_SCREEN_WIDTH/HEIGHT`、`FadeOverlay.cpp` の `ns_FADE_RECT`、`AppConfig.h` の `WINDOW_WIDTH/HEIGHT`（起動時のWindowの大きさで、別の意味） | `HudCanvas` の定数を参照する |
| A18 | 低 | `RenderStateSet` の `e_SKY`・`e_TRANSPARENT` の使用箇所が、未確認 | `Apply` の分岐に、Sky（Depth無効・Cullなし）と、半透明3D（Depth読取専用・Alpha Blend）がある。`Assets/Models/Sky` は、ユーザーが未使用と確認済み（H・I） | 全検索し、未使用ならPassと `m_depthReadOnlyState` を整理 |
| A19 | 低 | `HudTextRenderer::DrawText` の名前が、Win32のマクロ `DrawText`（`DrawTextW` へ置換）と、衝突し得る | `windows.h` をincludeした翻訳単位（例: `ButtonMenuView.cpp`）では、マクロの置換で、関数名が変わって見える。現状は、宣言側・呼出側が同じ置換を受けて、動作している可能性が高い（未確認） | `DrawString` など、別の名前を検討 |
| A20 | 低 | 単位Quadの生成が、2つのRendererで、同じ形になっている | `HudRenderer.cpp`・`HudSpriteRenderer.cpp`: `ns_QUAD_INDICES`（同じ配列）と `CreateQuadBuffers`。規約02の13.8。`PrimitiveMeshFactory` は、頂点の形が違うため、そのままは流用できない | 共通の部品（頂点の形ごと）へまとめる案を、別タスクで判断 |
| A21 | 低 | `ns_FULLY_OPAQUE_ALPHA`（Alphaの定数）を、HPバーの比率の上限に流用している | `HudRenderer.cpp`: `std::clamp(currentHP / maxHP,0.0f,ns_FULLY_OPAQUE_ALPHA)`。同名の定数が `FadeOverlay.cpp` にもある。A8と同じ型の問題 | 比率の上限の定数を、別に用意する |
| A22 | 低 | 近接判定の計算が、2か所にある | 「球の中心に最も近いAABB上の点」の計算が、`CollisionMath::IntersectSphereAABB` と `CollisionResolver::PushOutSphereFromAABB` にある。`AddSphere`・`AddAABB`（`CollisionWorld.cpp`）も、ほぼ同じ形 | 小さな重複。判断は、後回しでよい |
| A23 | 中 | 3つのModel Loaderの、補助関数が、重複していて、コメントが、規約にない「例外」を主張している | `StaticModelLoader.cpp` の先頭: 「…重複として検出されるが、例外とする（規約02の13.8）」。重複は、`SkinnedModelLoader.cpp` と `StaticModelLoader.cpp` の間の `ToUtf8`・`ToWide`・`ExtractEmbeddedImage`・`ReadFileBytes`・`LoadExternalImage`・`FindDiffuseTexturePath` の6関数と `ns_TEXTURE_FOLDER_NAME`、さらに、`SkinnedAnimationLoader.cpp` にも、`ToUtf8`・`ToWide` の同じ実装がある（3か所。例外台帳の#1・#7・#15）。規約02の13.10は、例外を `main.cpp`・`Debug/`・エディターに限り、「例外を追加せず、規約を改定する」と定める。13.8に、例外の規定はない。「共通化は、Framework整理（S22）で別に扱う」と書くが、`S22` は、現行のタスク一覧に見つかっていない | 重複解消のR1〜R9へ組み込み、共通の部品にまとめる。コメントの「例外」は、解消の時に、削除 |
| A24 | 低 | `HRESULT` を文字列にする関数が、2つの実装で、重複している | `TextureLoader.cpp` の `GetHRESULTText`（桁を手作業で並べる）と、`GraphicsErrorLog.cpp` の `GetHRESULTText`（`wostringstream`）。同じ出力。`TextureLoader.cpp` の `WriteTextureAssetError` と `WriteTextureGraphicsError` も、分類だけが違う、同じ本体（例外台帳の#9は、別の重複） | `GraphicsErrorLog` へ寄せる |
| A25 | 中 | `SkinnedModelLoader::Load` の失敗メッセージが、原因と合わない場合がある。Headerの失敗理由の一覧にも、1つ欠けている | `AppendMesh` が `false` を返す原因は、3つ（ボーン数の上限・対応ノードなし・座標補正の不一致）。座標補正の不一致は、先に、専用のログ（メッシュ名つき）を出すが、`Load` は、いずれも、「ボーンの数が上限(128)を超えたか、ボーンに対応するノードがありません。」と記録する。上限の数値128は、`SKINNED_MODEL::ns_MAX_BONE_COUNT` を使わず、文字列に直書き。`SkinnedModelLoader.h` の失敗の理由の一覧にも、座標補正の不一致が、ない | 原因を区別して記録し、上限は定数から作る。Headerの一覧へ、座標補正の不一致を加える |
| A26 | 低 | 床・壁・Objectの画像（Cube用）は、Mipなしで読まれる | `BasicMeshRenderer.cpp` は `TextureLoader::LoadWicTexture`（Mipなし）。敵・銃の画像は、`generateMips=true` で、Mipあり。床のUVは(10,10)、壁は(6,1)で、遠方の繰返しの模様に、ちらつきが出る可能性。さらに、`SamplerFactory::CreateLinear` は、異方性フィルタを使わないため、斜めから見る床は、ぼやける可能性（いずれも実機の確認は、未実施） | H1a（床・壁の画像の差替え）の時に、あわせて判断 |
| A27 | 低 | 光の設定が、Rendererの中に、直書きされている | `SkinnedModelRenderer.cpp`: 向き(0.2,-0.7,0.7)、平行光の強さ0.8、環境光0.45、色(1.0,0.97,0.92)。`Cube`（`BasicMeshRenderer`）には、光の設定がない | 05へ記載。光を使うモデルが増える時に、まとめる |
| A28 | 低 | `SkinnedModelLoader.cpp` が、474物理行で、上限（500）に近い | `files.csv`。次の追加の前に、分割が必要 | A23の共通化で、行数にも余裕ができる |
| A29 | 中 | `ObjModelRenderer` の解析が、不正なOBJで、例外のまま異常終了する可能性がある。また、使用箇所が、未確認 | `ObjModelRenderer.cpp`: `std::stoi` の例外を、捕捉しない。負の相対参照・`usemtl`・グループ分割・法線に、対応しない。H5で、FBX/Assimpを採用済みで、静的モデルは `StaticModelLoader`＋`ShadowModel` がある。既定ブランチ（旧構成）のコード検索では、`SkyDome`・`EnemyVisual`・`GameScene.h` が、`ObjModelRenderer` を使っていた。`ShadowTask` ブランチでの呼出し元は、未確認（SceneCommon版のA21と同じ） | 手元で全検索し、未使用なら削除。使用中なら、例外の扱いを決める（承認後） |
| A30 | 低 | CSOの読込とShader生成が、複数の場所で、同じ形になっている | `HudRenderer::CreateShaders`、`SkinnedModelRenderer::CreateShader`、`BasicColorPipeline::CreateShaders`、`ShadowLitPipeline.cpp` の無名namespaceの `CreateVertexShader`・`CreatePixelShader`・`InitConstantBuffer`、`ShadowDepthViewer`（Debug）。定数Bufferの生成も、同じ形。規約02の13.8 | 共通の補助へ（`ShaderBinaryLoader` の拡張など）。判断は、別タスク |
| A31 | 低 | `ShadowModel::CreateMaterialTextures` が、画像の読込の失敗を、戻り値で扱わない | `static_cast<void>(TextureLoader::LoadWicTextureFromMemory(...))`。`ShadowModel.h` は、「画像の生成に失敗した材質は、その材質の色だけで描き、全体の失敗にはしない」と明記しているため、仕様 | 仕様として、05へ記載 |
| A32 | 低 | 影の描画は、静的モデル用の経路だけで、動くモデルは、影のPassを持たない | `ShadowLitPipeline`・`ShadowModel`・`ShadowModelRenderer` は、`STATIC_MESH_VERTEX` を使う。`SkinnedModelRenderer` は、影のPassを持たず、平行光と環境光だけを使う | 05に、影の対象を、「静的モデルのみ」と記載（A36の確認後に確定） |
| A33 | 低 | 文字コードの変換が、統一されていない | `ShaderBinaryLoader.cpp`（`WriteShaderAssetError`）と `ShadowModel.cpp`（`std::wstring(path.begin(),path.end())`）は、`char` を `wchar_t` へ、1文字ずつ代入する。UTF-8の日本語のパスでは、ログの文字列が、文字化けする。`ToWide`（UTF-8を、正しく変換する）は、3つのLoaderに、別々に複製されている（A23）。現行のパスは、ASCIIだけ | 共通の変換関数へまとめる（A23と同じ作業） |
| A34 | 低 | `ViewportFit::Calculate` のコメントと、結果が、合わない場合がある | `ViewportArea.h`: コメントは「幅と高さは1以上」だが、`targetWidth` が0の場合、`area.width` は0のまま。`GraphicsSystem::Resize` は、幅か高さが0なら何もしないが、`GraphicsSystem::Init` は、0を弾かない | 呼出し前の条件（1以上）を、コメントへ明記するか、0を弾く |
| A35 | 低 | `BasicColorPipeline::Bind` が、定数Bufferのスロット番号を、直接、書いている。頂点・材質のメンバー名の `uv` が、規約03の略語の規則に合わない | `BasicColorPipeline.cpp`: `VSSetConstantBuffers(0〜2)`・`PSSetConstantBuffers(1〜2)`。`ShadowLitPipeline.cpp` は、`ns_CAMERA_SLOT` などの名前つきの定数。規約03の3節は、略語を大文字で維持する。`BASIC_COLOR_VERTEX::UV`・`BasicMeshRenderer::CUBE_APPEARANCE::UVTiling` は、適合。`SKINNED_VERTEX::uv`・`STATIC_MESH_VERTEX::uv`・`MATERIAL_CONSTANTS::uvTiling`・`OBJECT_CONFIG::uvTiling`・`SHADOW_DRAW_PARAMS::uvTiling` が、改名の候補（HLSLの入力との対応は、改名時に確認） | スロットを、名前つきの定数にする。`uv`・`uvTiling` の改名は、別タスク（規約03の6節） |
| A36 | 中 | 影の関連の一式の、ゲーム本体からの使用が、未確認。別の試作（「影のジオラマ」）に由来するとみられる記述がある | `StaticModelData.h` の先頭に「影のジオラマで使う、静的モデル」、`ShadowConstants.h` に「デスクライト1灯とモニター2灯と、部屋の光1灯の、計4灯」、`ShadowModel.h` に「デスクライトの頭の位置」「机の上に置く時」「モニターの画面など」、`PrimitiveMeshFactory.h` に「机・床・壁・柱など」と書かれる。既定ブランチ（旧構成）のコード検索では、`StaticModelLoader` は0件、`Scene` 配下の `ShadowModel` も0件で、これらは、`ShadowTask` ブランチで、追加された作業の可能性が高い。ゲーム側（`Scene/Common`・`GameScene`・`TitleScene`・`ResultScene`。全て読了）で、`ShadowModel`・`ShadowPass`・`ShadowLight`・`ShadowLitPipeline`・`StaticModelLoader` を使う箇所を、見つけていない。該当は、約13ファイル・約2,000行。`md/ShadowDiorama_引継ぎ書.md` と `md/07_影の基盤_役割と依存関係.md` が、リポジトリにある（今回は未読。先に読むと、経緯が確認できる） | 上の2つのmdを読み、ブランチの目的を確認する。使う予定がある場合は、コメントの具体物を、本ゲームの内容へ直し、未使用の間は、その旨を、05に記載。使わない場合は、削除（vcxprojの更新を伴う）。判断が必要 |
| A37 | 低 | `GraphicsConstants.h` の記述が、実態と合わない | `LIGHT_CONSTANTS` を「未接続のShader」「ShaderCommon.hlslのb3は用途の記述だけで、このcbuffer宣言はない」と書くが、`SkinnedModelRenderer.cpp` は、`LIGHT_CONSTANTS` を、Pixel Shaderのb3へ接続して、使っている。`POST_PROCESS_CONSTANTS` と、末尾の別名5つ（`CameraConstants` など。規約03に適合する名前）は、使用箇所が、未確認 | 実態に合わせて、コメントを直す。別名と `POST_PROCESS_CONSTANTS` は、全検索し、未使用なら削除 |
| A38 | 低 | `VERTEX_FORMAT` と `GetVertexFormat()` の使用箇所が、未確認 | `VertexFormat.h`（4つの識別値）、`HudRenderer.h`・`BasicMeshRenderer.h`・`ObjModelRenderer.h` の `GetVertexFormat()`。呼出し元は、読んだ範囲に、見つけていない | 全検索し、未使用なら削除 |
| A39 | 低 | 2Dの層が、3Dの層のHeaderに、依存している | `HudSpriteRenderer.h` が `Framework/3D/H/BasicColorPipeline.h` をinclude。`FadeOverlay.h`・`LoadingScreen.h` は、`HudSpriteRenderer.h` を使う。層の依存が、06の記述と合うかは、未確認 | 06の依存関係へ記載 |
| A40 | 中 | `ShadowLitPipeline.h` のコメントの数値が、実装と合わない | 「影付きの光の転送型（400バイト）」と書くが、`SHADOW_SCENE_CONSTANTS` は、`static_assert` で528バイト。`BindShadowMaps` の説明が「光0〜2のSRV」だが、光の最大数は4で、添字は0〜3 | コメントを、528バイト・光0〜3へ直す |
| A41 | 低 | `SkinnedModelRenderer` は、`BasicColorPipeline` の Shader・Layout を生成しても、使わない | `SkinnedModelRenderer::BindAndDraw` は、`m_pipeline.Bind` の後、Input Layout・VS・PSを、全て、スキニング用へ上書きする。使うのは、Camera・Object・Materialの定数Bufferだけ。`SkinnedModelRenderer.h` の先頭と `m_pipeline` のコメントは、「Pixel Shader…を借りて共用する」と書くが、実際は、Pixel Shaderも使わない | コメントを、実態に合わせる。構造の分離は、別タスクで判断 |
| A42 | 低 | 使用箇所が、未確認の関数 | `CollisionMath::IntersectAABBAABB`、`HUD_RECT::FromPositionAndSize`、`FpsCamera::GetPitch`・`GetYaw`・`GetRight`、`InputSystem::ConsumeMouseWheelDelta`。Scene側の読込範囲で、呼出しを見つけていない | 全検索し、未使用なら削除 |

## 2. コメントの問題

### 2-1 実態と矛盾する・古い記述（違反。規約01の3章7節「古い説明が残っていない」、規約02の9節「仮値」の禁止）

| ID | ファイル | 内容 |
|---|---|---|
| B16 | `GraphicsSystem.cpp` | `Init` の中のコメント「ログ後（CreateDevice内）に部分ResourceをUninitしてfalseを返す」は、`CreateDevice` のコメント「部分Resourceの解放は、呼出側が行う」と、実態（`Init` 側が `Uninit`）が合わない |
| B23 | `BasicColorPipeline.h` | 「描画するRenderer（DebugLineRenderer・BasicMeshRenderer・ObjModelRenderer）が、…使う」は、`HudSpriteRenderer`・`SkinnedModelRenderer` を欠く |
| B27 | `GraphicsConstants.h` | `LIGHT_CONSTANTS` を「未接続」と書くが、使われている（A37） |
| B31 | `ShadowLitPipeline.h` | 「（400バイト）」（実際は528）、「光0〜2のSRV」（実際は0〜3）（A40） |
| B32 | `StaticMeshData.h` | 「将来の静的モデルの読込が、この型へ変換して渡す」（読込の `StaticModelLoader` は、既にある） |
| B33 | `SkinnedModelRenderer.h`・`SkinnedModelLoader.h` | 「Pixel Shader…を借りて共用する」（A41）。失敗理由の一覧に、座標補正の不一致が、ない（A25） |
| B8 | `MathTypes.h` | 関数のコメントに、「HudTextRendererでは…」「スキニングで…」と、利用先を書く。利用先が変わると、実態と合わなくなる |
| B17 | `SkinnedModelLoader.cpp` | `FindOrAddBone` の関数コメントの、`bone:`・`boneLookup:`・`model:`・`戻り値:` の行は、先頭の空白が、1つ（字下げは2つ）。H・Iの記録では、H4a-2a-4は、撤回済みで、採用コードではない |
| B3-1 | `Logger.cpp`・`Logger.h` | 改行を付けると書くが、実装は付けていない可能性が高い（A1） |

### 2-2 新しい規定の対象（2026-12-03に、規約02の9節へ追加する「コメントに書かない内容」）
次の記述は、現行の規約の本文では、違反と言えない。ただし、承認済みの新しい規定（既存維持・経緯・工程名・将来予定を、コメントに書かない）の、対象になる。コメントの修正は、挙動を変えない。

| ID | ファイル | 記述の種類 |
|---|---|---|
| B1 | `GameTimer.cpp`・`GameTimer.h` | 「既存方式を維持」「差を取る前のキャストには変更しない」「演算型、キャスト位置、適用順、集計区間のリセット方式は変更しない」 |
| B2 | `AppConfig.h` | 「公開名・型・値は変更しない」「既存設定」「既存値を維持」「1280×720を採用した経緯は未確認」「0.1の採用経緯は未確認」「今回は改名せず…別工程」 |
| B3 | `Logger.cpp` | 「重要度・分類・出力文字列を維持し、整形とコメントだけを整理する」「既存の英字表記」「既存のUnknown表記」 |
| B4 | `InputSystem.cpp` | 「既存の処理順と副作用を説明する」「既存方式を維持」「既存の整数中央」 |
| B5 | `AudioSystem.h`・`AudioSystem.cpp` | 「既存順序で終了」「既存実装を維持」「既存のデバッグ出力」「既存どおりResetを試行」「既存の音量・Pitch 0・Pan 0」 |
| B6 | `FadeOverlay.cpp`・`FadeOverlay.h` | 「既存の数値・計算式を維持し」「既存制限」「既存コード」「所要秒数の初期値0.35を維持する」「0.35という具体値の採用経緯は未確認」「列挙順と暗黙値は変更しない」 |
| B7 | `GraphicsSystem.h` | 「Flip Modelへの変更は今回行わない」 |
| B9 | `LoadingScreen.h`・`.cpp` | 「…を仮値」（C1と重複。暫定のコメントは、現行の規約でも違反） |
| B10 | `GameObject.h` | 「統合・削除する変更もしない」「破棄要求フラグのリセットは行わない」など、実装していないことの列挙 |
| B11 | `HudTextRenderer.cpp` | 「誤置換前の文字描画実装を基準に…」「復元元 `d65e80e61cbddaf9b076465163b7beb19bffad1c` の処理を維持し」（コミットSHAを含む、作成の経緯） |
| B12 | `HudCanvas.h`・`HudCanvas.cpp` | 「公開名VIRTUAL_WIDTHは既存参照との互換性のため維持し、m_付き定数名への移行は今回行わない」「具体値の採用経緯は未確認のため既存設定を維持する」「既存の定数、float変換、演算順を維持し」 |
| B13 | `FpsCamera.h`・`FpsCamera.cpp` | 「公開クラス名は既存参照との互換性のため維持する」「既定値は、D1より前の固定値（企画書で未確定の仮値）と同じ」（工程名と暫定表記）。「89という具体値の採用経緯は未確認」「既存Pitch制限を維持し」 |
| B14 | `HudRenderer.cpp` | 「配置・色・判定・生成失敗時の終了順は維持し」「既存外観を維持する」「既存の赤寄りの色」「既存構成を維持する」 |
| B15 | `GraphicsSystem.cpp`・`RenderStateSet.cpp`・`BasicMeshRenderer.cpp`・`HudSpriteRenderer.cpp` | 「既存設定・API順・失敗経路を維持し、Flip Model化やResizeのBind解除などの修正は混ぜない」「既存のBlt Model」「原本の頂点・Index・UV・API設定と失敗経路を維持し」 |
| B17-2 | `SkinnedModelLoader.cpp` | 「ボーン名による共有を、H4a-2a-4適用前の実装へ戻す。」「従来のデータ構造と共有方法へ戻し、前回変更による登録数の増加を取り消す。」「Loadの既存処理」「既存の読込失敗処理へ戻す」（工程ID・撤回の経緯） |
| B18 | `StaticModelLoader.cpp` | 「例外とする（規約02の13.8）」（A23。規約と矛盾する主張。違反）、「Framework整理（S22）で別に扱う」（参照先の不明な工程ID） |
| B19 | `TextureLoader.cpp`・`TextureLoader.h`・`GraphicsErrorLog.cpp` | 「既存の形式・設定・条件・ログ・出力Reset順を維持する」「既存の桁表記を維持」「公開名LoadWicTextureは既存参照との互換性のため維持する」 |
| B20 | `ObjModelRenderer.cpp` | 「新しい検証・例外捕捉・復旧処理は追加しない」「既存順で追加する」「既存式を維持し」「既存データへの追記動作を維持する」 |
| B21 | `ShadowModel.cpp` | 将来の予定: 「画像つきの材質（ライトなど）の自発光は、発光の画像を扱う工程で、別に扱う」。この「工程」は、現行のタスク一覧に見つからない |
| B22 | `ShadowPass.cpp`・`ShadowPass.h` | 「FrontCounterClockwiseは既存と同じくFALSE」「既存のs0（画像用）と衝突しないよう、4を使う」 |
| B23-2 | `BasicColorPipeline.cpp`・`.h` | 「既存のShaderパス・Input Layoutの属性・定数Bufferのslot・失敗時のログのAPI名を維持する」「外部略語UVを維持する」 |
| B24 | `MeshBuffers.cpp`・`ShaderBinaryLoader.cpp`・`ShaderBinaryLoader.h`・`SamplerFactory.cpp`・`ConstantBuffer.h` | 「既存のBuffer記述…を維持し、新しい検証や例外捕捉は追加しない」「既存の単純キャストを維持する」「既存方式」「設定値は、各Rendererが個別に持っていた設定…と同じ」（統合前の経緯） |
| B25 | `Logger.h` | 「公開型名e_LogLevelは既存参照との互換性のため維持し、列挙順・暗黙値も変更しない」 |
| B28 | `ShadowConstants.h`・`ShadowModel.h`・`StaticModelData.h`・`PrimitiveMeshFactory.h` | ゲームの内容と関係のない、具体物への言及: 「影のジオラマで使う」「デスクライト…」「机の上に置く時」「モニターの画面など」（A36）。`ShadowConstants.h` の「GraphicsConstants.hの既存の型は、変更せず」 |
| B29 | `HudRenderer.h`・`HudTextRenderer.h` | 「公開名HudRendererは既存参照との互換性のため維持する」「交点の重複描画も維持する」「外部型XMVECTORF32を維持し」 |
| B30 | `VertexFormat.h` | 「列挙名・列挙順・暗黙値は維持する」。「定義の存在だけで…実装済みとは扱わない」などの、否定の列挙 |
| B34 | `RenderStateSet.h` | 「公開名e_RenderPass、列挙順と暗黙値を互換性のため維持する」「Alpha成分自体はONE・ONEの加算設定を維持する」 |

## 3. 規約違反

### C1 暫定的なコメント（規約02の9節・規約01の2章。違反）
`LoadingScreen.cpp`（「数値と画像の配置は、このファイルの定数にまとめた仮値」「見た目を確認して調整する仮値」）、`FrameMonitor.h`（`ns_LOW_FPS` の「仮値」）、`FpsCamera.h`（`RECOIL_PROFILE` の既定値が「企画書で未確定の仮値」）。M22のT1が、`LoadingScreen.cpp:3・15`・`FrameMonitor.h:40`・`FpsCamera.h:21` を検出し、一致する。

### C2 `{}` の省略（規約02の4節。2026-12-01の改訂後の未適用。既存差異）
本体が1文で、1行に収まる条件・繰り返しに、`{}` を付けている。
- `FrameMonitor::EndFrame` の `if(...){ UpdateTitle(); }` と `if(...){ WriteSlowFrameLog(...); }`、`WriteSlowFrameLog` の `if(...){ longest_index = phase_index; }`。
- `InitCheck::Succeeded` の `if(!isSuccess){ Logger::Write(...); }`。
- `LoadingScreen::Update` の `if{...}else if{...}`（各分岐が1文。else if を伴うため、規約どおり `{}` が必要な形か、確認が必要）。
- `CollisionMath.cpp` の `ClipSlab`（`if(std::fabs(...)){ return ...; }`・`if(slab_far < ...){ ... }`）と `RaycastAABB`（`if(!ClipSlab(...)...){ return false; }`）。
- `CollisionWorld::OverlapSphere` の `if(is_overlapping){ hits.push_back(...); }`。
- `SkinnedModelLoader.cpp`: `AppendNode` の子の繰返し、`AppendMesh` の `if(mesh.HasNormals()){...}`・`if(mesh.HasTextureCoords(0)){...}`、`AppendMaterials` の `if(material.diffuseImageData.empty()){...}`、`NormalizeWeights` の内側の繰返し。
- `StaticModelLoader.cpp`: `ConvertMaterial` の `if(material.Get(...)){...}`・`if(!result.diffuseImageData.empty()){...}`、`AppendPart` の `if(mesh.HasNormals()){...}`・`if(mesh.HasTextureCoords(0)){...}`。
- `SkinnedAnimationPlayer.cpp`: `ComputeGlobalTransforms` の `if(static_cast<int>(node_index) == lock_node_index){ ApplyHorizontalLock(...); }`、`FindNodeIndexBySuffix` の `if(...){ return ...; }`。
- `ShadowPass.cpp`: `End` の `if(m_hasSavedViewport){ context.RSSetViewports(...); }`、`CreateComparisonSampler` の `for(...){ sampler_desc.BorderColor[...] = ...; }`。
- `SkinnedAnimationLoader.cpp`: `LogSummary` の `if(!channel.rotationKeys.empty()){ ... }`。
- `PrimitiveMeshFactory.cpp`: `CreateBox` の `for(...){ AppendFace(mesh,face); }`、`AppendCylinderCap` の最後の `for(...){ AppendTriangle(...); }`（M22のB1: 199行 `for(const FACE_SPEC& face : faces){`）。
- M22のB1が検出した、上の一覧にない行（今回追加）: `ObjModelRenderer.cpp:167`（`for(const OBJ_INDEX& OBJ_index : triangle){`）・`312`（`while(std::getline(file,line)){`）、`SkinnedAnimationLoader.cpp:83`（`for(unsigned int channel_index = 0; ...){`）、`SkinnedAnimationPlayer.cpp:94`（`for(std::size_t channel_index = 0; ...){`）・`112`（`for(const SKINNED_BONE& bone : model.bones){`）。
- M22のB1は、`SkinnedModelLoader.cpp` に7件を検出している（全体の1位）。**`AppendMesh` の `if(mesh.HasNormals()){...}`・`if(mesh.HasTextureCoords(0)){...}` と、`StaticModelLoader.cpp` の `ConvertMaterial`・`AppendPart` の記載は、本体が1文か複数行かを、コードで再確認する**（レポートの一覧に、これらの行がないため、確認できていない）。複数行の場合は、B1の対象外で、この章から削除する。

### C3 条件・繰り返しの先頭コメントの欠落（規約02の9節。違反）
- `AudioSystem.cpp`: 各 `Play...Bgm` の `if(!m_impl->m_BGMInstance)return;`。
- `LoadingScreen.cpp`: `Update` の `if(m_state == ...)`・`else if`。
- `SkinnedModelLoader.cpp`: `ToUtf8`・`ToWide` の `if(text.empty())`、`FindNodeIndex` の繰返しと `if`、`AppendMesh` の `if(!mesh.HasPositions() ...)` と各繰返し、`ReadFileBytes`・`ExtractEmbeddedImage` の `if`。
- `StaticModelLoader.cpp`: 同じ種類の `if`・繰返し（`ToUtf8`・`ToWide`・`AppendPart` の `if(!mesh.HasPositions() ...)` ほか）。
- `SkinnedAnimationLoader.cpp`: `ToUtf8`・`ToWide` の `if(text.empty())`、`ReadSceneWithAnimations` の `if(scene == nullptr)`・`if(!scene->HasAnimations())`。
- `SkinnedAnimationPlayer.cpp`: `Initialize` の `if(model.nodes.empty())`・`if(found == ...)continue;`・`if(matched_node_count == 0)`、`Evaluate` の `if(m_model == nullptr)return;` ほか。
- `SkinnedModelRenderer.cpp`: `CreateMissingTextureView` の `if(FAILED(...))` 2つ、`CreateMaterialTextures` の `if(material.diffuseImageData.empty())continue;`・`if(found != ...)`・`if(view)continue;`、`Initialize` の `if(device == nullptr)return false;`。
- `TextureLoader.cpp`: `LoadWicTextureFromMemory` の `if(device == nullptr)`・`if(image.data == nullptr ...)`・`if(!OpenFirstFrameFromMemory(...))` など、メモリ版の関数のほぼ全ての分岐（ファイル版の関数には、コメントがある）。
- `ShadowModel.cpp`: `CalculateAxisShift` の `if` 2つ、`FindTopPoint` の `if(vertex.position.y <= top_height)continue;`、`CreateMaterialTextures` の `if(material.diffuseImageData.empty())continue;`、`Initialize` の `if(!draw_part.renderer.Initialize(device,part.mesh))`。
- M22のC1が検出した、上の一覧にない欠落（今回追加）: `ObjModelRenderer.cpp` 6件（133行 `if(OBJIndex.UVIndex > 0){`、136行 `if(UV_index < 0 || UV_index >= ...` ほか）、`ShadowLitPipeline.cpp` 4件、`PrimitiveMeshFactory.cpp` 3件、`HudRenderer.cpp:246`（`if(!ShaderBinaryLoader::Load(ns_HUD_PIXEL_SHADER_PATH,pixel_...`）、`HudSpriteRenderer.cpp:74・75`（`if(rectangle.width <= 0.0f || ...`・`if(texture == 0 || texture > m_textures.size())return;`）。
- 件数の目安（M22のC1の全体の上位）: `SkinnedModelLoader.cpp` 29件、`SkinnedAnimationPlayer.cpp` 25件、`StaticModelLoader.cpp` 20件。
- `switch` の `case`・`default` の先頭コメントの欠落（M22のC2。今回追加）: `BasicMeshRenderer.cpp` の188・190・192・194行（`TextureType` の4つのcase）。
- 欠落を見つけていないファイル（初版の目視。M22のC1の全件との照合は、未実施）: `ShadowPass.cpp`・`ShadowMap.cpp`・`ShadowLight.cpp`・`BasicColorPipeline.cpp`・`ShadowModelRenderer.cpp`・`MeshBuffers.cpp`・`ShaderBinaryLoader.cpp`・`SamplerFactory.cpp`・`HudCanvas.cpp`。（初版が挙げていた `ObjModelRenderer.cpp`・`ShadowLitPipeline.cpp`・`PrimitiveMeshFactory.cpp` は、上のとおり、欠落があるため、削除した。）

### C4 includeの用途コメントと、並び（規約02の3節・9節。違反）
- 用途コメントの欠落（C++標準ライブラリ・Windows Headerだけが対象。M22のI3: `AudioSystem.h:7`、`AudioSystem.cpp:7・10・11` と一致）: `AudioSystem.h` の `#include <memory>`、`AudioSystem.cpp` の `<windows.h>`・`<exception>`・`<memory>`。外部ライブラリ（Assimp・DirectXTKの `Audio.h` など）は、対象外（初版の誤りを訂正）。
- 並びの違反（Windows → C++標準 → 外部ライブラリ → Debug → Framework → Scene）: `MeshBuffers.h`・`SkinnedModelRenderer.h` は、外部ライブラリ（`d3d11.h`）が、C++標準より先。M22のI1は、次の8件を検出している（今回、6件を追加）:
  - `SkinnedAnimationLoader.cpp:10`・`SkinnedModelLoader.cpp:13`・`StaticModelLoader.cpp:18`: `windows.h` が、C++標準ライブラリより後にある。
  - `TextureLoader.cpp:11・12`: `string`・`vector` が、外部ライブラリより後にある。
  - `Logger.cpp:10`: `string` が、外部ライブラリより後にある。
  - `MeshBuffers.h:11`: `cstddef`、`SkinnedModelRenderer.h:12`: `vector` が、外部ライブラリより後にある（初版の記載と一致）。
- 相対パス: `GameTimer.cpp` の `#include "../H/AppConfig.h"`。他は `Framework/...` の完全なパス（規約02の3節は、cppの対応Headerだけを、相対パスの例にしている。他は、規定がなく、確認が必要）。

### C5 Header内のロジックと、cppの1文の関数（規約02の8節。違反）
- Header内に、条件分岐・繰り返し・計算・複数文を含む関数がある: `FrameMonitor.h`（クラス全体。cppがなく、183物理行）、`InputSystem.h`（`IsKeyTriggered`・`GetCursorClientPosition`）、`GraphicsSystem.h`（`ClearDepth`）、`InitCheck.h`（`Succeeded`）、`GameTimer.h`（`SetTimeScale`）、`ViewportArea.h`（`ViewportFit::Calculate`）、`FadeOverlay.h`（`IsFadeOutFinished`）、`ShadowMap.h`（`GetTexelSize`）。`ConstantBuffer.h` は、テンプレートのため、Headerに実装を置く。
- cppに、1文だけの関数がある（Headerへ移す）: `CollisionWorld::Clear`（`m_colliders.clear();` だけ）。M22のH1は、`BasicColorPipeline::IsValid`（`BasicColorPipeline.cpp:63`）と `ShadowLitPipeline::IsValid`（`ShadowLitPipeline.cpp:161`）を検出している（今回追加）。H1が検出するのは、`return 値;` または `メンバー = 値;` の1文で、計算・大小の比較・関数の呼出しを含まないものだけのため、`CollisionWorld::Clear`（メンバーの関数の呼出し）は、検出されない。範囲に含めるかは、判断が必要（SceneCommon版のC4と同じ）。
- Header内の関数のM22のH2（全体59件）の上位: `FrameMonitor.h` 6件（`Initialize`・`BeginFrame`・`EndPhase`・`EndFrame`・`UpdateTitle`・`WriteSlowFrameLog`）、`GraphicsSystem.h:69`（`ClearDepth`）、`ViewportArea.h:38`（`Calculate`）、`InitCheck.h:25`（`Succeeded`）、`InputSystem.h:55`（`GetCursorClientPosition`）。上の記載と一致する。
cppへの移動・Headerへの移動は、別タスク（ファイル追加と、プロジェクト登録を伴う）。

### C6 命名（規約03。訂正後）
- 違反: `e_LogLevel`・`e_LogCategory`・`e_RenderPass`（列挙型名は、アッパースネークケース。`LOG_LEVEL` など）。`BasicMeshRenderer::TextureType`（型名）と列挙子 `Floor`・`Wall`・`Object`・`Color`（列挙子は、`e_` + アッパースネークケース）。`HudCanvas::VIRTUAL_WIDTH`・`VIRTUAL_HEIGHT`（定数メンバーは、`m_` + アッパースネークケース）。`AppConfig.h` の `Config`（名前付きnamespaceは、アッパースネークケース）と、`ns_` のない定数。`SKINNED_VERTEX::uv`・`STATIC_MESH_VERTEX::uv`・`MATERIAL_CONSTANTS::uvTiling` ほか（A35）。`SkinnedModelLoader.cpp` の `UpdateMeshCorrection` の中の `constexpr float MATRIX_COMPARE_TOLERANCE`（`ns_` なし。関数内のconstexprの扱いは、規約03に明記がなく、確認が必要）。
- M22のN8（warn。略語の一覧は、規約03になく、ツールの仮定）が、上の `uv`・`uvTiling` に加えて、`PrimitiveMeshFactory.cpp:33` の `uvScale`、同 `:207` の `uvRepeat`（`CreatePlane` の引数）、`BasicColorPipeline.h:31` の `uvTiling` を検出している（今回追加。A35の改名の候補へ含める）。`HudCanvas`・`HudRenderer`・`HudSpriteRenderer`・`HudTextRenderer`・`ObjModelRenderer` の型名（`Hud`・`Obj`）も検出されるが、「HUD」・「OBJ」を略語として扱うかは、規約03に一覧がないため、判断が必要。
- M22の他の命名の規則は、本文と一致する: N1（4件。`TextureType`・`e_RenderPass`・`e_LogLevel`・`e_LogCategory`）、N2（4件。`Floor`・`Wall`・`Object`・`Color`）、N4（2件。`VIRTUAL_WIDTH`・`VIRTUAL_HEIGHT`）、N6（`Config`）、N7（5件。`AppConfig.h`）。
- コメントが、命名の例外を、自己宣言している: `AppConfig.h`・`HudCanvas.h`・`BasicMeshRenderer.h`・`Logger.h`・`RenderStateSet.h`（「公開名…は互換性のため維持する」）。規約03の6節は、改名を、別タスクとする。例外を認める条文は、ない。
- 規約03に規定のない事項: `Initialize` と `Init` の使い分け（`IScene.h` のコメントだけが区別を定める。Frameworkでは、`GraphicsSystem::Init` と、他の `Initialize` が混在する）。引数が、`GraphicsSystem&`・`ID3D11Device*`・`ID3D11Device&` の3通り。
- 適合（初版の誤りを訂正）: 型エイリアス（`BoneMatrixArray`・`HudTextureHandle`・`CameraConstants` など）、略語始まりのローカル変数（`HUD_canvas`・`HP_ratio`・`OBJ_index`・`UV_index`）、`ViewportFit::m_ASPECT_WIDTH`、`BASIC_COLOR_VERTEX::UV`・`CUBE_APPEARANCE::UVTiling`。

### C7 重複（規約02の13.8。違反。例外台帳の「解消する14件」と重なる）
A3（`AudioSystem` の11関数）、A13（`ns_TWO_PI`）、A20（単位Quad）、A21（`ns_FULLY_OPAQUE_ALPHA`）、A22（最近点の計算）、A17（基準Canvasの数値）、A23（3つのLoaderの補助関数）、A24（`GetHRESULTText`・`Write...Error`）、A30（CSOの読込とShader生成・定数Bufferの生成）、A33（文字コードの変換）。`SkinnedAnimationPlayer.cpp` の `Evaluate` と `EvaluateBlended` の、単位行列で埋める前処理も、同じ形（小さな重複）。

### C8 規模（規約02の13節）
読んだファイルは、全て、基準内。最大は、`SkinnedModelLoader.cpp` 474物理行（上限500に近い。A28）、`TextureLoader.cpp` 377物理行、`ObjModelRenderer.cpp` 369物理行、`AudioSystem.cpp` 359物理行、`GraphicsSystem.cpp` 336物理行、`SkinnedAnimationPlayer.cpp` 325物理行。関数の長さ・ネスト・引数の数は、`Tools/CodeMetrics.py` の結果（超過0件）による。

### C9 規約外の提案（規約の抜け）
- `[[nodiscard]]`: 成否を返す関数の多くは付けるが、`GraphicsSystem::Init`・`AudioSystem::Initialize`・`BasicMeshRenderer::Initialize`・`HudRenderer::Initialize`・`HudTextRenderer::Initialize`・`ObjModelRenderer::Initialize` などは、付けない。規約に規定がないため、違反ではない。規約へ加えるかは、判断が必要。
- 略語の一覧（`Id`・`Fov`・`OBJ` の扱い）と、`Initialize`・`Init` の使い分けも、規約に規定がない。

## 4. 良い点（記録）
- `CollisionWorld`・`CollisionShapes`・`CollisionMath`・`CollisionResolver`: 形状・レイヤー・結果の型と、問い合わせの契約が、Header・cppの両方で、明確で、コメントと実態が一致している。
- `HudSpriteRenderer`・`HudCanvas`: 失敗の契約、座標変換、画像の識別値（1から始まり、0が無効）が、明確。
- `LoadingScreen`: 状態の遷移、「工程の間に、必ず1回描画する」規則、失敗時のログが、ヘッダーに、明記されている。
- `SkinnedAnimationPlayer`・`SkinnedModelData`・`SkinnedAnimationData`: 補間・合成の順序、水平位置の固定、ボーンの上限（128）と、1頂点あたりのボーン数（4）の根拠が、コメントで、明確。
- `SkinnedModelRenderer`: 画像のない材質を、灰色の1画素の画像で補う理由と、条件が、明記されている。
- `ShadowPass`・`ShadowMap`・`ShadowLight`・`ShadowLitPipeline`・`ShadowConstants`: 影の数値の意味と補正範囲、深度パスの前後の状態の保存と復元、転送型の総サイズと各フィールドの位置の `static_assert` が、明確（`ShadowLitPipeline.h` の数値の直し忘れは、A40）。
- `PrimitiveMeshFactory`・`ShadowModelRenderer`・`ConstantBuffer`: 入力の下限と検査、16バイト単位の `static_assert` が、明確。
- `SkinnedAnimationLoader`・`StaticModelLoader`（Header）・`CameraMatrices`・`HudRect`・`SamplerFactory`・`GraphicsErrorLog`・`MeshBuffers`（Header）: 役割・引数・戻り値・失敗時の扱いが、簡潔で、実態と一致している。

## 5. 05_現状リファレンスへの反映が必要な点
- 音声: BGM 4種（Title・Shop・Game・Result）、SE 7種（Gun・Warp・LowHp・Purchase・Damage・Special・EnemyDefeat）。音量は、BGMが0.40〜0.45、SEが0.65〜0.80。起動時に全て同期で読み込む（失敗すると、起動に失敗）。
- ログ: `Logger` は、`OutputDebugStringW` だけに書き、ファイルへは保存しない（G3の記載と一致）。重要度は3段階（Info・Warning・Error）、分類は6種（Asset・Graphics・Scene・Audio・Input・Game）。末尾の改行は、付けていない可能性が高い（A1）。
- 低FPSのログ: 1フレームが30FPS相当（約33.3ms）より長い時、段階ごとの内訳をWarningで出す。出力は、最短1秒に1回。FPSは、0.5秒ごとにWindowのタイトルへ表示する。
- 描画基盤: Direct3D 11、Feature Levelは11_0だけ。SwapChainは、Buffer 2枚・RGBA各8bit・Windowed・`DXGI_SWAP_EFFECT_DISCARD`、`Present(1,0)`（垂直同期あり）。Debug構成では、Debug Layer付きの生成を試し、失敗すると通常生成へ再試行する。深度は `D24_UNORM_S8_UINT`。3D・HUD・文字は、BackBufferの内側の16:9の領域（幅いっぱいか高さいっぱいで、収まる最大の領域。端数は切り捨て）へ描き、比率が違うWindowでは、領域の外を黒帯にする。
- Render Pass（`e_RenderPass`）: `OPAQUE`（既定Depth・背面Cull・Blendなし）、`TRANSPARENT`（Depth読取専用・Alpha Blend・背面Cull）、`SKY`（Depth無効・Cullなし・Blendなし）、`SCREEN_UI`（Depth無効・Cullなし・Alpha Blend）。以前のStateは、保存・復元しない。
- 実行時に読むファイル（作業ディレクトリ基準の相対パス）: 画像 `Assets/Textures/Floor.png`・`Wall.png`・`Object.png`・`FadeBlack.png`・`UI/LoadingBar*.png`・`UI/LoadingLabel*.png`、フォント `Assets/Fonts/GunfireFont.spritefont`、音声 `Assets/Audio/BGM/Bgm_*.wav`・`Assets/Audio/SE/Se_*.wav`、シェーダー `Shaders/HudVS.cso`・`HudPS.cso`・`BasicColorVS.cso`・`BasicColorPS.cso`・`SkinnedVS.cso`・`SkinnedPS.cso`・`ShadowDepthVS.cso`・`ShadowLitVS.cso`・`ShadowLitPS.cso`（`Debug` の `ShadowDepthViewVS.cso`・`ShadowDepthViewPS.cso` も）。単独起動の確認は、未実施。
- Window設定: 初期のクライアント領域は1280×720、タイトルは「GunfireLike DX11」。1フレームの経過時間の上限は0.1秒（`TimeScale` を掛ける前）。
- フェード（`FadeOverlay`）: 黒い画像（`FadeBlack.png`）の不透明度を、線形に、0〜1で変える。最小0.01秒。初期の所要秒数は0.35だが、開始のたびに、引数で上書きされる。完了後は、端点（黒または透明）を保つ。
- HUDの座標: 基準Canvas 1280×720。縦横共通の倍率で、描画先へ収め、余白を均等に配る。位置には倍率とOffset、大きさには倍率だけを掛ける。
- 入力: キーは `GetKeyboardState`、マウスのボタンもキー状態で判定する。Captureが有効な間は、カーソルを隠し、中央へ戻す。フォーカスを失うと、Captureは解除される。
- 視点（`FpsCamera`）: マウス感度は、1pixelあたり0.0025ラジアン。Pitchは、±89度に制限。反動は、目標（上限: Pitch 12度・Yaw 6度）へ、1秒あたり差の16倍の割合で近づく。戻りは、待ち時間0.15秒の後、1秒あたり残りの6倍の割合。制御方式は2つ（`e_TIMED_RETURN`・`e_HOLD_UNTIL_RELEASE`）。数値は、武器の表（`WeaponTable`）が渡す。
- 衝突（`Collision`）: レイヤーは5つ（STATIC・PLAYER・ENEMY・PLAYER_ATTACK・ENEMY_ATTACK）。形状は、球とAABB。問い合わせは、全Colliderの線形探索。球とAABBの押し戻しは、最大4回の繰り返し。
- 読込画面: 右下のバー（420×28）。表示は、最大で、1秒に満タンの2倍の速さ。確認待ちの文字は、1.2回/秒で点滅。
- FBXの読込（`SkinnedModelLoader`）: Assimpで、三角形化・同じ頂点の統合・ボーンの影響を4本までに制限・法線の生成・左手系への変換を行う。ボーン数の上限は128。Pivotは、保持しない。画像は、FBXに埋め込まれたものを先に探し、なければ、FBXのフォルダー、その中の `Textures`、親フォルダーの中の `Textures` の順に、ファイル名だけで探す。メッシュごとの座標系の差は、頂点を補正して合わせる（ボーンは、名前で共有し、増やさない）。同一メッシュで補正が一致しない場合は、読込を失敗にする。
- アニメーションの読込（`SkinnedAnimationLoader`）: 左手系への変換だけを行い、Pivotは保持しない。時刻は、目盛りから秒へ変換する（1秒あたりの目盛りが、ファイルにない場合は25）。`Load` は先頭の1本、`LoadAll` は、全てを読む。アニメーションがないFBXは、失敗。
- 静的モデルの読込（`StaticModelLoader`）: 階層を頂点へ反映し、材質ごとにメッシュをまとめる。Y方向の厚みが0.0001以下の水平な部品は、描かずに除く。ゲーム本体での使用は、未確認（A36）。
- OBJの読込（`ObjModelRenderer`）: `v`・`vt`・`f` だけを解析する。Vを反転し、法線は、使わない。面は、先頭を固定した扇形で三角形にする。`std::stoi` の例外は、捕捉しない。
- 図形の生成（`PrimitiveMeshFactory`）: 箱・板・円柱（分割数は3以上）。0以下の寸法は、空のメッシュ。三角形は、外側から見て時計回り（左手系）。
- アニメーション（`SkinnedAnimationPlayer`）: 位置・拡大は直線補間、回転は球面補間。最後のキー以降は、最後の値で止める。2つの動きの混ぜ合わせ（クロスフェード）に対応。指定したノードの水平位置を、原点に固定できる。
- スキニングの描画（`SkinnedModelRenderer`）: ボーン行列は、定数バッファのスロットb5。光は、スロットb3の `LIGHT_CONSTANTS` で、向き(0.2,-0.7,0.7)、平行光の強さ0.8、環境光0.45。画像は、WICで読み、Mipを生成する。画像のない材質は、灰色の1画素の画像で描く。`BasicColorPipeline` からは、定数Bufferだけを共用する（A41）。
- 3D描画の共通部（`BasicColorPipeline`）: 定数バッファは、VSのb0=Camera、VS/PSのb1=Object、VS/PSのb2=Material。`BasicMeshRenderer`・`ObjModelRenderer`・`HudSpriteRenderer`・`SkinnedModelRenderer`・`DebugLineRenderer` が使う。
- 画像の読込（`TextureLoader`）: WICで、先頭のフレームを、32bit BGRAへ変換して、GPUのTextureにする。Samplerは、Linear補間（異方性なし）。
- 定数バッファ（`ConstantBuffer`）: サイズは、16バイト単位。DEFAULT・`UpdateSubresource` で、全体を更新する。
- 影（静的モデル。ゲーム本体での使用は未確認。A36）: Spot光（最大4灯。円錐の外側の半角は1〜85度）。シャドウマップは、`R32_TYPELESS`（書込用はD32_FLOAT、読取用はR32_FLOAT）。深度のBiasは、固定1000、傾きに比例する分1.5。比較Sampler（`LESS_EQUAL`・PCF）、範囲外は影なし。定数バッファ: b6=影の光（528バイト）、b7=自発光（16バイト）。シャドウマップのSRVは、t4〜t7、比較Samplerは、s4。影の対象は、静的モデルだけ。
- 接地面（`ShadowModel`）: モデルの底面から高さ2%以内の頂点の、XZの範囲。

## 6. 推奨する進め方
1. 手元の全検索（A4・A9・A10・A16・A18・A29・A36〜A38・A42）と、`ShadowDiorama_引継ぎ書.md`・`07_影の基盤_役割と依存関係.md` の確認。A36（約2,000行）が最優先。
2. 承認が必要な判断: A1・A6・A11・A14・A15・A23・A25・A29・A36、C6（命名の例外の扱い、`uv` の改名）、C9（`[[nodiscard]]`・略語の一覧）。
3. コメントの修正（挙動を変えない）: 2-1の全て（違反）を先に、次に2-2（新しい規定の対象）。コードファイルが5ファイル以上になる場合は、規約01の2章により、4ファイル以内ずつに分ける。
4. 整形・重複の解消（別タスク。本書がその記録）: C2〜C5、A3・A13・A20〜A24・A30・A33（`重複解消_細分化タスク一覧.md` のR1〜R9と対応）。整形・命名の既存差異は、本書と、SceneCommon・TitleScene・ResultScene・Debugの点検mdに記録済みのため、別の台帳は作らない（ユーザー判断、2026-12-03）。
5. 先頭コメントの追加（C3）と、includeの並びの修正（C4。`windows.h` の位置）は、挙動を変えない修正に属する。ファイルが多いため、Frameworkの `3D/`・`DirectX/`・`2D/` 単位で、4ファイル以内ごとのタスクに分ける（規約01の2章）。
6. `RuleChecks.py` 第4版へ差し替え、基準を取り直した後は、`--baseline` と `--fail-on-rule` で、新規のerrorがないことを確認する。

## 7. M22の規約チェックとの照合（2026-12-03。`rules.csv`、`RuleChecks.py` 第3版）

`Source/Framework/` について、レポートの一覧で確認できた分を、本書と照合した。

| 規則 | `Framework/` の該当（一覧で確認できた分） | 本書 |
|---|---|---|
| B1 | `ObjModelRenderer.cpp` 2件、`PrimitiveMeshFactory.cpp:199`、`SkinnedAnimationLoader.cpp` 2件、`SkinnedAnimationPlayer.cpp` 4件、`SkinnedModelLoader.cpp` 7件ほか | C2（`ObjModelRenderer.cpp`・`SkinnedAnimationLoader.cpp:83`・`SkinnedAnimationPlayer.cpp:94・112` は、今回追加。`AppendMesh`・`ConvertMaterial` は、要再確認） |
| C1 | `SkinnedModelLoader.cpp` 29件・`SkinnedAnimationPlayer.cpp` 25件・`StaticModelLoader.cpp` 20件、`ObjModelRenderer.cpp` 6件・`ShadowLitPipeline.cpp` 4件・`PrimitiveMeshFactory.cpp` 3件ほか | C3（後者3ファイルは、今回追加） |
| C2（case） | `BasicMeshRenderer.cpp` 4件 | C3（`BasicMeshRenderer.cpp` は、今回追加） |
| I1 | 8件 | C4（6件は、今回追加） |
| I3・I4 | `AudioSystem.h:7`・`AudioSystem.cpp:7・10・11`／`GameTimer.cpp:10` | C4と一致 |
| H1 | `BasicColorPipeline::IsValid`・`ShadowLitPipeline::IsValid` | C5（今回追加） |
| H2 | `FrameMonitor.h` 6件・`GraphicsSystem.h:69`・`ViewportArea.h:38`・`InitCheck.h:25`・`InputSystem.h:55` ほか | C5と一致 |
| T1 | `LoadingScreen.cpp:3・15`・`FrameMonitor.h:40`・`FpsCamera.h:21` | C1と一致 |
| T2〜T6・T8 | `HudRenderer.cpp`・`HudCanvas.h`・`AppConfig.h`・`GraphicsSystem.cpp`・`HudTextRenderer.cpp`・`SkinnedModelLoader.cpp` ほか | 2-2（B1〜B34）と一致。`FpsCamera.cpp:67`・`FpsCamera.h:13` の「元の視線へ戻す」は、第3版の誤検出（第4版で解消） |
| T7 | `StaticModelLoader.cpp:6` | B18・A23と一致 |
| N1・N2・N4・N6・N7 | 4・4・2・1・5件 | C6と一致 |
| N8 | `PrimitiveMeshFactory.cpp:33・207`・`BasicColorPipeline.h:31`・`Hud`・`Obj` を含む型 | C6（今回追加。warn） |
| U1 | `HudRenderer`・`PrimitiveMeshFactory`・`ShadowModel`・`StaticModelLoader`・`SHADOW_MATERIAL_CONSTANTS`・`ANIMATION_NODE_POSE`・`BONE_CONSTANTS`・`POST_PROCESS_CONSTANTS` ほか | A10・A16・A36・A37と同じ方向の指摘。手元の全検索で確認する |
| D1・D2 | `Framework/` に該当なし | 依存の向きは、06の記述と矛盾しない（A39の `2D`→`3D` は、`Framework` の内部） |
| F1・F2 | 該当なし | 適合 |

重複（`CodeMetrics_Report.md` の7章）: A23は #1（22行）・#7（12行）・#15（10行）、A24は #9（11行）、A3・A20は `RenderStateSet.cpp:146`・`ShadowPass.cpp:142`（#3。17行）、`BasicColorPipeline.cpp:40`・`ShadowLitPipeline.cpp:138`（#13。10行）、`ObjModelRenderer.cpp:345`・`SkinnedModelRenderer.cpp:281`（#14。10行）と、台帳（`コード指標_例外台帳.md` の3章）が対応する。

