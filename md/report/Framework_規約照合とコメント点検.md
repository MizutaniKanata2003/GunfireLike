# Framework 規約照合・コメント点検（全89ファイル読了）

作成日: 2026-12-03（追記: 同日、7回目の読込で、読込を完了） / 基準: GitHub `MizutaniKanata2003/GunfireLike` ブランチ `ShadowTask`（基準コミットSHAは未確定）
照合した規約: 規約01_運用ルール_v2.0、規約02_コーディング規約_v2.0、規約03_命名規則_v2.0（規約の本文は、今回は再読込していない。以前の点検で用いた基準に従う。規約03の個別の条文との照合が必要な項目は、「要照合」と記す）
本書は点検の記録であり、コード・企画書・規約の変更を含まない。対応は、ユーザーの承認後に、別タスクとして行う。

## 0. 読込状況

`Source/Framework/` は、`Tools/CodeMetricsOutput/files.csv` で、89ファイル（`Imgui/` の外部ライブラリ、`Shaders/` のHLSLは含まない）。**全89ファイルを読了した**（cpp・Headerとも）。ビルド・実機の確認は行っていない。読んだ内容は、リポジトリの `ShadowTask` ブランチの本文で、コミットSHAは未確定。

- `SceneParts`（4）: `LoadingScreen`・`FadeOverlay`（cpp・h）
- `Etc`（9）: `Logger`（cpp・h）・`GameTimer`（cpp・h）・`FrameMonitor.h`・`MathTypes.h`・`GameObject.h`・`InitCheck.h`・`AppConfig.h`
- `Audio`（2）: `AudioSystem`（cpp・h）
- `Input`（4）: `InputSystem`・`FpsCamera`（cpp・h）
- `Collision`（7）: `CollisionWorld`・`CollisionMath`・`CollisionResolver`（cpp・h）・`CollisionShapes.h`
- `2D`（9）: `HudCanvas`・`HudRenderer`・`HudSpriteRenderer`・`HudTextRenderer`（cpp・h）・`HudRect.h`
- `DirectX`（26）: `GraphicsSystem`・`RenderStateSet`・`TextureLoader`・`GraphicsErrorLog`・`ShadowPass`・`ShadowMap`・`ShadowLight`・`MeshBuffers`・`ShaderBinaryLoader`・`SamplerFactory`（cpp・h）、`GraphicsConstants.h`・`ShadowConstants.h`・`ConstantBuffer.h`・`ViewportArea.h`・`VertexFormat.h`
- `3D`（28）: `BasicColorPipeline`・`BasicMeshRenderer`・`ObjModelRenderer`・`PrimitiveMeshFactory`・`ShadowLitPipeline`・`ShadowModel`・`ShadowModelRenderer`・`SkinnedAnimationLoader`・`SkinnedAnimationPlayer`・`SkinnedModelLoader`・`SkinnedModelRenderer`・`StaticModelLoader`（cpp・h）、`CameraMatrices.h`・`SkinnedAnimationData.h`・`SkinnedModelData.h`・`StaticMeshData.h`・`StaticModelData.h`
- 対象外: `Imgui/`（外部ライブラリ）、`Shaders/`（HLSL）。`ImGuiManager` の所在は、未確認

注意: GitHubのコード検索（`search_code`）は、既定ブランチ（旧い構成）を検索するため、`ShadowTask` ブランチの内容を反映しない。使用箇所の確認（未使用の候補）は、リポジトリを手元でフォルダー全体検索して行うこと。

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
| A8 | 低 | 経過時間の初期化に、Alphaの定数を使っている | `FadeOverlay.cpp`: `m_elapsedTime = ns_FULLY_TRANSPARENT_ALPHA;`（コメントは、「経過時間を0へ戻す代入にも既存コードで使う」）。名前と用途が合わない（規約02の13.4・規約03） | 0の定数を、別に用意する |
| A9 | 低 | FPSを測る処理が、2つある | `GameTimer`（`GetFrameRate`。1秒ごとの平均）と、`FrameMonitor`（0.5秒ごとの平均をタイトルへ表示）。`GetFrameRate` の呼出し元は、未確認 | 全検索し、未使用なら削除 |
| A10 | 低 | `GameObject.h` が、未使用の可能性がある | Sceneの派生は `IScene` で、`GameObject` の派生クラスを、読んだ範囲に見つけていない（`Scene/Common` 全79ファイル・`GameScene`・`TitleScene`・`ResultScene` を読了）。`Initialize`・`Init` の両方を持つ。コメントは、「二つの入口を統合・削除する変更もしない」 | 全検索し、未使用なら削除（規約02の13.4。vcxprojの更新を伴う） |
| A11 | 中 | `MathTypes.h` が、DirectXTKの `Audio.h`・`SpriteBatch.h`・`SpriteFont.h` を、全ての利用ファイルへ、持ち込む | `MathTypes.h` のincludeと、コメント「依存分割・外部識別子の改名は今回のコメント整理に含めない」。数学だけが必要なファイルも、音声・文字のHeaderに依存する。ビルド時間と依存の広がりに影響 | 分割案（数学・COM・描画・音声）を、別タスクで判断 |
| A12 | 低 | `InputSystem`: フォーカスを失うと、マウスのCaptureが解除され、自動では戻らない | `OnWindowMessage` の `WM_KILLFOCUS`。再開は、F1（`GameSession`）か、Sceneの再開始 | 現状の仕様として、05に記載 |
| A13 | 低 | `ns_TWO_PI` が、3か所に定義されている | `LoadingScreen.cpp`・`EnemyAnimationTable.h`・`WeaponSystem.cpp`。`MathTypes.h` は `XM_2PI` を公開している（`PrimitiveMeshFactory.cpp` は、`XM_2PI` を使っている） | `XM_2PI` を使う |
| A14 | 中 | `GraphicsSystem::Resize` が、旧い描画先のBindを解除せずに、`ResizeBuffers` を呼ぶ | `GraphicsSystem.cpp`: `ReleaseRenderTargets`（メンバーのViewだけを解放）の後に `ResizeBuffers`。コメントに、「Contextの旧Bind参照解除はここでは行わない既存構成」。`BeginFrame` が `OMSetRenderTargets` でBindしたViewへの参照が、Context側に残るため、Direct3D 11では、`ResizeBuffers` が失敗し得る（ウィンドウのサイズ変更時の実機確認は、未実施）。失敗すると、保持サイズが0になり、以後、描画されない | ウィンドウのサイズを変えて確認する。必要なら、`OMSetRenderTargets(0,…)` で解除してから、Resizeする（承認後） |
| A15 | 中 | `HudTextRenderer::Initialize` は、Fontの読込失敗（ファイルがない場合）で、例外が出ると、捕捉されず、異常終了する可能性がある。また、失敗時に、自分で解放しない。`Initialize` の契約が、Rendererごとに異なる | `HudTextRenderer.cpp`: `std::make_unique<SpriteFont>(device,ns_HUD_FONT_PATH)` を、例外の捕捉なしで呼ぶ。`HudTextRenderer.h`・`HudRenderer.h` は、「再初期化前はUninitを呼ぶこと」と、呼出側に求める。`HudSpriteRenderer`・`BasicMeshRenderer`・`FadeOverlay`・`LoadingScreen` は、先頭で `Uninit` し、失敗時も、`Uninit` して `false` を返す | 他のRendererと同じ契約にそろえる（判断が必要） |
| A16 | 低 | `HudRenderer` の `DrawCrosshair`・`DrawPlayerHealthBar`・`DrawLowHealthWarning` が、`GameHud` が描く画像のHUDと、機能が重複している可能性がある | `HudRenderer.cpp`（302行）。照準・HPバー・低HP警告の枠を、色付きのQuadで描く。現行の呼出し元は、未確認（05の12章のHUDの記述は `GameHud.cpp` による） | 全検索し、未使用なら削除 |
| A17 | 低 | 基準Canvas（1280×720）の数値が、複数の場所にある | `HudCanvas::VIRTUAL_WIDTH/HEIGHT`、`HudRenderer.cpp` の `ns_SCREEN_WIDTH/HEIGHT`、`FadeOverlay.cpp` の `ns_FADE_RECT`、`AppConfig.h` の `WINDOW_WIDTH/HEIGHT`（起動時のWindowの大きさで、別の意味）。`HudCanvas.h` のコメントは、「AppConfigの起動サイズと自動連動する定数ではない」 | `HudCanvas` の定数を参照する |
| A18 | 低 | `RenderStateSet` の `e_SKY`・`e_TRANSPARENT` の使用箇所が、未確認 | `Apply` の分岐に、Sky（Depth無効・Cullなし）と、半透明3D（Depth読取専用・Alpha Blend）がある。`Assets/Models/Sky` は、ユーザーが未使用と確認済み（H・I） | 全検索し、未使用ならPassと `m_depthReadOnlyState` を整理 |
| A19 | 低 | `HudTextRenderer::DrawText` の名前が、Win32のマクロ `DrawText`（`DrawTextW` へ置換）と、衝突し得る | `windows.h` をincludeした翻訳単位（例: `ButtonMenuView.cpp`）では、マクロの置換で、関数名が変わって見える。現状は、宣言側・呼出側が同じ置換を受けて、動作している可能性が高い（未確認） | `DrawString` など、別の名前を検討 |
| A20 | 低 | 単位Quadの生成が、2つのRendererで、同じ形になっている | `HudRenderer.cpp`・`HudSpriteRenderer.cpp`: `ns_QUAD_INDICES`（同じ配列）と `CreateQuadBuffers`。規約02の13.8。`PrimitiveMeshFactory` は、`STATIC_MESH_VERTEX`（位置・法線・UV）の箱・板・円柱を作る部品で、`BASIC_COLOR_VERTEX`・`VERTEX` とは、頂点の形が違うため、そのままは流用できない | 共通の部品（頂点の形ごと）へまとめる案を、別タスクで判断 |
| A21 | 低 | `ns_FULLY_OPAQUE_ALPHA`（Alphaの定数）を、HPバーの比率の上限に流用している | `HudRenderer.cpp`: `std::clamp(currentHP / maxHP,0.0f,ns_FULLY_OPAQUE_ALPHA)`、コメントは「既存コードではHP比率の上限1にも使用する」。同名の定数が `FadeOverlay.cpp` にもある。A8と同じ型の問題 | 比率の上限の定数を、別に用意する |
| A22 | 低 | 近接判定の計算が、2か所にある | 「球の中心に最も近いAABB上の点」の計算が、`CollisionMath::IntersectSphereAABB` と `CollisionResolver::PushOutSphereFromAABB` にある。`AddSphere`・`AddAABB`（`CollisionWorld.cpp`）も、ほぼ同じ形 | 小さな重複。判断は、後回しでよい |
| A23 | 中 | 3つのModel Loaderの、補助関数が、重複していて、コメントが、規約にない「例外」を主張している | `StaticModelLoader.cpp` の先頭: 「画像のファイルを探す補助関数は、SkinnedModelLoader.cppと同じ作りになり、重複として検出されるが、例外とする（規約02の13.8）」。重複は、`SkinnedModelLoader.cpp` と `StaticModelLoader.cpp` の間の `ToUtf8`・`ToWide`・`ExtractEmbeddedImage`・`ReadFileBytes`・`LoadExternalImage`・`FindDiffuseTexturePath` の6関数と `ns_TEXTURE_FOLDER_NAME`、さらに、`SkinnedAnimationLoader.cpp` にも、`ToUtf8`・`ToWide` の同じ実装がある（3か所）。規約02の13.10は、例外を `main.cpp`・`Debug/` に限り、例外を追加しない。理由に、「`SkinnedModelLoader.cpp` が500行の上限に近い」と書き、「共通化は、Framework整理（S22）で別に扱う」と書くが、`S22` は、現行のタスク一覧（`md整理_細分化タスク一覧.md`・`重複解消_細分化タスク一覧.md`・`H・I_細分化タスク一覧.md`）に見つかっていない | 重複解消のR1〜R9へ組み込み、共通の部品（例: 文字列の変換、モデル読込の補助）にまとめる。コメントの「例外」は、解消か規約の改定の後に、削除（C1と同じ判断） |
| A24 | 低 | `HRESULT` を文字列にする関数が、2つの実装で、重複している | `TextureLoader.cpp` の `GetHRESULTText`（桁を手作業で並べる）と、`GraphicsErrorLog.cpp` の `GetHRESULTText`（`wostringstream`）。同じ出力。`TextureLoader.cpp` の `WriteTextureAssetError` と `WriteTextureGraphicsError` も、分類だけが違う、同じ本体 | `GraphicsErrorLog` へ寄せる（`TextureLoader` は、分類つきの記録を持つため、引数で分類を受ける形） |
| A25 | 中 | `SkinnedModelLoader::Load` の失敗メッセージが、原因と合わない場合がある。Headerの失敗理由の一覧にも、1つ欠けている | `AppendMesh` が `false` を返す原因は、3つ（ボーン数の上限・対応ノードなし・座標補正の不一致）。座標補正の不一致は、先に、専用のログ（メッシュ名つき）を出すが、`Load` は、いずれも、「ボーンの数が上限(128)を超えたか、ボーンに対応するノードがありません。」と記録する。上限の数値128は、`SKINNED_MODEL::ns_MAX_BONE_COUNT`（`SkinnedModelData.h` に定義）を使わず、文字列に直書き。`SkinnedModelLoader.h` の失敗の理由の一覧（ファイルがない・形式が不正・ボーンの上限超え・ノードが見つからない）にも、座標補正の不一致が、ない | 原因を区別して記録し、上限は定数から作る。Headerの一覧へ、座標補正の不一致を加える |
| A26 | 低 | 床・壁・Objectの画像（Cube用）は、Mipなしで読まれる | `BasicMeshRenderer.cpp` は `TextureLoader::LoadWicTexture`（Mipなし。`TextureLoader.h` も「単一Mip」と明記）。敵・銃の画像は、`LoadWicTextureFromMemory`（`generateMips=true`）で、Mipあり。床のUVは(10,10)、壁は(6,1)で、遠方の繰返しの模様に、ちらつきが出る可能性。さらに、`SamplerFactory::CreateLinear` は、異方性フィルタを使わない（`MaxAnisotropy` を設定しない）ため、斜めから見る床は、ぼやける可能性（いずれも実機の確認は、未実施） | H1a（床・壁の画像の差替え）の時に、あわせて判断 |
| A27 | 低 | 光の設定が、Rendererの中に、直書きされている | `SkinnedModelRenderer.cpp`: 向き(0.2,-0.7,0.7)、平行光の強さ0.8、環境光0.45、色(1.0,0.97,0.92)。`Cube`（`BasicMeshRenderer`）には、光の設定がない。シーンの光を、1か所で持つ構造ではない | 05へ記載。光を使うモデルが増える時に、まとめる |
| A28 | 低 | `SkinnedModelLoader.cpp` が、474物理行で、上限（500）に近い | `files.csv`。`StaticModelLoader.cpp` のコメントは、この近さを、共通化しない理由にしている（A23）。次の追加の前に、分割が必要 | A23の共通化で、行数にも余裕ができる |
| A29 | 中 | `ObjModelRenderer` の解析が、不正なOBJで、例外のまま異常終了する可能性がある。また、使用箇所が、未確認 | `ObjModelRenderer.cpp`: `std::stoi` の例外を、捕捉しない（コメントも、「stoiが投げる例外は、ここで捕捉しない」）。負の相対参照・`usemtl`・グループ分割・法線に、対応しない。H5で、FBX/Assimpを採用済みで、静的モデルは `StaticModelLoader`＋`ShadowModel` がある。既定ブランチ（旧構成）のコード検索では、`SkyDome`・`EnemyVisual`・`GameScene.h` が、`ObjModelRenderer` を使っていた。`ShadowTask` ブランチでの呼出し元は、未確認 | 手元で全検索し、未使用なら削除。使用中なら、例外の扱いを決める（承認後） |
| A30 | 低 | CSOの読込とShader生成が、複数の場所で、同じ形になっている | `HudRenderer::CreateShaders`、`SkinnedModelRenderer::CreateShader`、`BasicColorPipeline::CreateShaders`、`ShadowLitPipeline.cpp` の無名namespaceの `CreateVertexShader`・`CreatePixelShader`・`InitConstantBuffer`。定数Bufferの生成（`Init` と `GraphicsErrorLog::Write`）も、`BasicColorPipeline`・`HudRenderer`・`SkinnedModelRenderer` で、同じ形。規約02の13.8 | 共通の補助へ（`ShaderBinaryLoader` の拡張など）。判断は、別タスク |
| A31 | 低 | `ShadowModel::CreateMaterialTextures` が、画像の読込の失敗を、戻り値で扱わない | `static_cast<void>(TextureLoader::LoadWicTextureFromMemory(...))`。`ShadowModel.h` は、「画像の生成に失敗した材質は、その材質の色だけで描き、全体の失敗にはしない」と明記しているため、仕様。失敗のログは、`TextureLoader` が記録する | 仕様として、05へ記載 |
| A32 | 低 | 影の描画は、静的モデル用の経路だけで、動くモデルは、影のPassを持たない | `ShadowLitPipeline`・`ShadowModel`・`ShadowModelRenderer` は、`STATIC_MESH_VERTEX`（位置・法線・UV）を使う。`SkinnedModelRenderer` は、影のPassを持たず、平行光と環境光だけを使う | 05に、影の対象を、「静的モデルのみ」と記載（A36の確認後に確定） |
| A33 | 低 | 文字コードの変換が、統一されていない | `ShaderBinaryLoader.cpp`（`WriteShaderAssetError`）と `ShadowModel.cpp`（`std::wstring(path.begin(),path.end())`）は、`char` を `wchar_t` へ、1文字ずつ代入する（コメント: 「既存の単純キャストを維持」。`ShaderBinaryLoader.h` も「既存方式」と明記）。UTF-8の日本語のパスでは、ログの文字列が、文字化けする。`ToWide`（UTF-8を、正しく変換する）は、3つのLoaderに、別々に複製されている（A23）。現行のパスは、ASCIIだけ | 共通の変換関数へまとめる（A23と同じ作業） |
| A34 | 低 | `ViewportFit::Calculate` のコメントと、結果が、合わない場合がある | `ViewportArea.h`: コメントは「幅と高さは1以上」だが、`targetWidth` が0の場合、`area.width` は0のまま（`std::max(1u,…)` は、高さを基準にする場合と、`height_by_width` にだけ適用）。`GraphicsSystem::Resize` は、幅か高さが0なら何もしないが、`GraphicsSystem::Init` は、0を弾かない | 呼出し前の条件（1以上）を、コメントへ明記するか、0を弾く |
| A35 | 低 | `BasicColorPipeline::Bind` が、定数Bufferのスロット番号を、直接、書いている。頂点の `UV` のメンバー名が、他と異なる | `BasicColorPipeline.cpp`: `VSSetConstantBuffers(0〜2)`・`PSSetConstantBuffers(1〜2)`。`ShadowLitPipeline.cpp` は、`ns_CAMERA_SLOT` などの名前つきの定数。`BasicColorPipeline.h` の `BASIC_COLOR_VERTEX::UV`（コメント: 「外部略語UVを維持する」）は、`SKINNED_VERTEX`・`STATIC_MESH_VERTEX` の `uv` と不統一 | スロットを、名前つきの定数にする。メンバー名を、`uv` にそろえる（使用箇所の更新を伴う） |
| A36 | 中 | 影の関連の一式の、ゲーム本体からの使用が、未確認。別の試作（「影のジオラマ」）に由来するとみられる記述がある | `StaticModelData.h` の先頭に「影のジオラマで使う、静的モデル」、`ShadowConstants.h` に「デスクライト1灯とモニター2灯と、部屋の光1灯の、計4灯」、`ShadowModel.h` に「デスクライトの頭の位置」「机の上に置く時」「モニターの画面など」、`PrimitiveMeshFactory.h` に「机・床・壁・柱など」と書かれる。既定ブランチ（旧構成）のコード検索では、`StaticModelLoader` は0件、`Scene` 配下の `ShadowModel` も0件で、これらは、`ShadowTask` ブランチで、追加された作業の可能性が高い。ゲーム側（`Scene/Common`・`GameScene`・`TitleScene`・`ResultScene`。全て読了）で、`ShadowModel`・`ShadowPass`・`ShadowLight`・`ShadowLitPipeline`・`StaticModelLoader` を使う箇所を、見つけていない。該当は、約13ファイル・約2,000行（`Shadow*`・`StaticModel*`・`StaticMeshData`・`PrimitiveMeshFactory` ほか） | ブランチの目的（影の機能を、企画のどの機能に使うか）を、確認する。使う予定がある場合は、コメントの具体物（デスクライト・モニター・机）を、本ゲームの内容へ直し、未使用の間は、その旨を、05に記載。使わない場合は、削除（vcxprojの更新を伴う。規約02の13.4）。判断が必要 |
| A37 | 低 | `GraphicsConstants.h` の記述が、実態と合わない。型の別名が、規約の型名の表記と異なる | `LIGHT_CONSTANTS` を「未接続のShader」「ShaderCommon.hlslのb3は用途の記述だけで、このcbuffer宣言はない」と書くが、`SkinnedModelRenderer.cpp` は、`LIGHT_CONSTANTS` を、Pixel Shaderのb3へ接続して、使っている。`POST_PROCESS_CONSTANTS` は、使用箇所が、未確認。末尾の別名5つ（`CameraConstants`・`ObjectConstants`・`MaterialConstants`・`LightConstants`・`PostProcessConstants`）は、CamelCaseの型名で、使用箇所が、未確認 | 実態に合わせて、コメントを直す。別名と `POST_PROCESS_CONSTANTS` は、全検索し、未使用なら削除 |
| A38 | 低 | `VERTEX_FORMAT` と `GetVertexFormat()` の使用箇所が、未確認 | `VertexFormat.h`（4つの識別値。「定義の存在だけで…実装済みとは扱わない」と書く推測の記述が多い）、`HudRenderer.h`・`BasicMeshRenderer.h`・`ObjModelRenderer.h` の `GetVertexFormat()`（いずれも、識別値を返すだけ）。呼出し元は、読んだ範囲に、見つけていない | 全検索し、未使用なら削除 |
| A39 | 低 | 2Dの層が、3Dの層のHeaderに、依存している | `HudSpriteRenderer.h` が `Framework/3D/H/BasicColorPipeline.h` をinclude（画像のHUDは、3D用のShaderを使い回す）。`FadeOverlay.h`・`LoadingScreen.h` は、`HudSpriteRenderer.h` を使う。層の依存が、06の記述と合うかは、未確認 | 06の依存関係へ記載。層を分ける場合は、`BasicColorPipeline` の置き場所を、判断 |
| A40 | 中 | `ShadowLitPipeline.h` のコメントの数値が、実装と合わない | 「影付きの光の転送型（400バイト）」と書くが、`ShadowConstants.h` の `SHADOW_SCENE_CONSTANTS` は、`static_assert` で528バイト。`BindShadowMaps` の `views` の説明が「光0〜2のSRV」だが、光の最大数は4（`SHADOW_LIGHT::ns_MAX_LIGHT_COUNT`）で、添字は0〜3。光が3灯から4灯へ増えた時の、直し忘れとみられる | コメントを、528バイト・光0〜3へ直す |
| A41 | 低 | `SkinnedModelRenderer` は、`BasicColorPipeline` の Shader・Layout を生成しても、使わない | `SkinnedModelRenderer::BindAndDraw` は、`m_pipeline.Bind` の後、Input Layout・VS・PSを、全て、スキニング用へ上書きする。使うのは、Camera・Object・Materialの定数Bufferだけ。`SkinnedModelRenderer.h` の先頭と `m_pipeline` のコメントは、「Pixel Shader…を借りて共用する」「BasicColorのPixel Shader・定数Bufferを所有する。Vertex Shaderは使わない」と書くが、実際は、Pixel Shaderも使わない（`m_pixelShader` が、スキニング用のPSを持つ）。モデルごとに、不要なShader・Layoutを生成している | コメントを、実態に合わせる。定数Bufferだけを、共用する構造への分離は、別タスクで判断 |
| A42 | 低 | 使用箇所が、未確認の関数 | `CollisionMath::IntersectAABBAABB`（球とAABBは、`CollisionResolver` が使う）、`HUD_RECT::FromPositionAndSize`、`FpsCamera::GetPitch`・`GetYaw`・`GetRight`、`InputSystem::ConsumeMouseWheelDelta`。Scene側の読込範囲で、呼出しを見つけていない | 全検索し、未使用なら削除 |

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
| B11 | `HudTextRenderer.cpp` | ファイルの先頭に、「誤置換前の文字描画実装を基準に…」「復元元 `d65e80e61cbddaf9b076465163b7beb19bffad1c` の処理を維持し」と、コミットSHAを含む作成の経緯が書かれている。「既存の順」の記述もある |
| B12 | `HudCanvas.h`・`HudCanvas.cpp` | 「公開名VIRTUAL_WIDTHは既存参照との互換性のため維持し、m_付き定数名への移行は今回行わない」「具体値の採用経緯は未確認のため既存設定を維持する」「既存の定数、float変換、演算順を維持し」 |
| B13 | `FpsCamera.h`・`FpsCamera.cpp` | 「公開クラス名は既存参照との互換性のため維持する」「既定値は、D1より前の固定値（企画書で未確定の仮値）と同じ」（工程名と暫定表記）。「89という具体値の採用経緯は未確認」「既存Pitch制限を維持し」「感度・回転符号・Pitch制限・外積順・行列生成を維持し、…補完する」 |
| B14 | `HudRenderer.cpp` | 「配置・色・判定・生成失敗時の終了順は維持し」「既存外観を維持する」「既存の赤寄りの色」「既存コードではHP比率の上限1にも使用する」「既存構成を維持する」 |
| B15 | `GraphicsSystem.cpp`・`RenderStateSet.cpp`・`BasicMeshRenderer.cpp`・`HudSpriteRenderer.cpp` | 「既存設定・API順・失敗経路を維持し、Flip Model化やResizeのBind解除などの修正は混ぜない」「既存のBlt Model」「既存の設定値・生成順…を維持する」「原本の頂点・Index・UV・API設定と失敗経路を維持し」「既存値」 |
| B16 | `GraphicsSystem.cpp` | `Init` の中のコメント「ログ後（CreateDevice内）に部分ResourceをUninitしてfalseを返す」は、`CreateDevice` のコメント「部分Resourceの解放は、呼出側が行う」と、実態（`Init` 側が `Uninit`）が合わない。どちらも、`Init` が `Uninit` する、が正しい |
| B17 | `SkinnedModelLoader.cpp` | 「ボーン名による共有を、H4a-2a-4適用前の実装へ戻す。」「従来のデータ構造と共有方法へ戻し、前回変更による登録数の増加を取り消す。」「FindOrAddBoneは復旧後の名前による共有版を使う」「Loadの既存処理」「既存の読込失敗処理へ戻す」。工程ID（H4a-2a-4）と、撤回の経緯が、コードのコメントに残っている。`FindOrAddBone` の関数コメントの、`bone:`・`boneLookup:`・`model:`・`戻り値:` の行は、先頭の空白が、1つ（規約の字下げは2つ）。H・Iの記録では、H4a-2a-4は、撤回済みで、採用コードではない |
| B18 | `StaticModelLoader.cpp` | 「例外とする（規約02の13.8）」（A23）、「共通化のために、既存の読込を変更すると、スキニングのモデル（敵・銃）の回帰を招くこと」「Framework整理（S22）で別に扱う」。例外の主張と、参照先の不明な工程ID |
| B19 | `TextureLoader.cpp`・`TextureLoader.h`・`GraphicsErrorLog.cpp` | 「既存の形式・設定・条件・ログ・出力Reset順を維持する」「既存の桁表記を維持」「既存のUINT乗算のままでオーバーフロー検証はしない」「既存設定を維持する」「公開名LoadWicTextureは既存参照との互換性のため維持する」 |
| B20 | `ObjModelRenderer.cpp` | 「新しい検証・例外捕捉・復旧処理は追加しない」「既存順で追加する」「総バイト数のUINT変換は既存式を維持し」「既存データへの追記動作を維持する」「Shader側で二重に反転する変更もしない」 |
| B21 | `ShadowModel.cpp` | 将来の予定の記述: 「画像つきの材質（ライトなど）の自発光は、発光の画像を扱う工程で、別に扱う」。規約は、将来の予定をコメントに書かないと定める。この「工程」は、現行のタスク一覧に見つかっていない |
| B22 | `ShadowPass.cpp`・`ShadowPass.h` | 「FrontCounterClockwiseは既存と同じくFALSE」「既存のs0（画像用）と衝突しないよう、4を使う」 |
| B23 | `BasicColorPipeline.cpp`・`BasicColorPipeline.h` | 「既存のShaderパス・Input Layoutの属性・定数Bufferのslot・失敗時のログのAPI名を維持する」「外部略語UVを維持する」。`BasicColorPipeline.h` の「描画するRenderer（DebugLineRenderer・BasicMeshRenderer・ObjModelRenderer）が、…使う」は、`HudSpriteRenderer`・`SkinnedModelRenderer` を欠き、利用先の列挙が、実態と合わない（B8と同じ型） |
| B24 | `MeshBuffers.cpp`・`ShaderBinaryLoader.cpp`・`ShaderBinaryLoader.h`・`SamplerFactory.cpp`・`ConstantBuffer.h` | 「既存のBuffer記述…を維持し、新しい検証や例外捕捉は追加しない」「既存の条件・戻り値・ログ・出力消去のタイミングを維持し、安全策や文字コード変換は追加しない」「既存の単純キャストを維持する」「既存方式」「既存ログ文言は変更しない」「設定値は、各Rendererが個別に持っていた設定…と同じ」（統合前の経緯）「DEFAULTは既存の使用法」 |
| B25 | `Logger.h` | 「公開型名e_LogLevelは既存参照との互換性のため維持し、列挙順・暗黙値も変更しない」「公開型名e_LogCategoryと既存の列挙順・暗黙値を維持する」 |
| B26 | `FadeOverlay.h` | 「所要秒数の初期値0.35を維持する」「0.35という具体値の採用経緯は未確認」「列挙順と暗黙値は変更しない」 |
| B27 | `GraphicsConstants.h` | 「フィールドの追加・削除・並べ替え、型・初期値・配置の変更は今回行わない」「既存パラメーター」「既存の総サイズ」「既存Renderer向け型エイリアス」「旧参照名を維持する」。実態との不一致も（A37） |
| B28 | `ShadowConstants.h`・`ShadowModel.h`・`StaticModelData.h`・`PrimitiveMeshFactory.h` | ゲームの内容と関係のない、具体物への言及: 「影のジオラマで使う」「デスクライト1灯とモニター2灯と、部屋の光1灯の、計4灯」「デスクライトの頭の位置」「机の上に置く時」「モニターの画面など」「机・床・壁・柱など」。`ShadowConstants.h` の「GraphicsConstants.hの既存の型は、変更せず」も、経緯の記述（A36） |
| B29 | `HudRenderer.h`・`HudTextRenderer.h` | 「公開名HudRendererは既存参照との互換性のため維持する」「公開名HudTextRendererは既存参照との互換性のため維持する」「交点の重複描画も維持する」「四隅の重なりとState変更を維持する」「外部型XMVECTORF32を維持し」 |
| B30 | `VertexFormat.h` | 「列挙名・列挙順・暗黙値は維持する」。「定義の存在だけで、この形式に対応するRendererやShaderが実装済みとは扱わない」「OBJの法線値読込やLighting処理が実装済みであることを意味しない」などの、否定の列挙 |
| B31 | `ShadowLitPipeline.h` | 実態と合わない数値（A40）: 「（400バイト）」（実際は528）、「光0〜2のSRV」（実際は0〜3）。光が増えた時の、直し忘れ |
| B32 | `StaticMeshData.h` | 将来の予定: 「将来の静的モデルの読込が、この型へ変換して渡す」（読込の `StaticModelLoader` は、既にある）。「既存のRasterizer Stateの背面Cullに合わせる」 |
| B33 | `SkinnedModelRenderer.h` | 「Pixel Shader・Camera・Object・Materialの定数Bufferは、BasicColorPipelineを借りて共用する」「BasicColorのPixel Shader・定数Bufferを所有する」は、実態と合わない（A41）。`SkinnedModelLoader.h` の失敗理由の一覧に、座標補正の不一致が、ない（A25） |
| B34 | `RenderStateSet.h` | 「公開名e_RenderPass、列挙順と暗黙値を互換性のため維持する」「Alpha成分自体はONE・ONEの加算設定を維持する」 |

## 3. 規約違反

### C1 暫定的なコメント（規約02の9節）
`LoadingScreen.cpp`（「数値と画像の配置は、このファイルの定数にまとめた仮値」「見た目を確認して調整する仮値」）、`FrameMonitor.h`（`ns_LOW_FPS` の「仮値」）、`FpsCamera.h`（`RECOIL_PROFILE` の既定値が「企画書で未確定の仮値」）。

### C2 `{}` の省略（規約02の4節。12月1日の改訂後の未適用）
本体が1文で、1行に収まる条件・繰り返しに、`{}` を付けている。
- `FrameMonitor::EndFrame` の `if(...){ UpdateTitle(); }` と `if(...){ WriteSlowFrameLog(...); }`、`WriteSlowFrameLog` の `if(...){ longest_index = phase_index; }`。
- `InitCheck::Succeeded` の `if(!isSuccess){ Logger::Write(...); }`。
- `LoadingScreen::Update` の `if{...}else if{...}`（各分岐が1文）。
- `CollisionMath.cpp` の `ClipSlab`（`if(std::fabs(...)){ return ...; }`・`if(slab_far < ...){ ... }`）と `RaycastAABB`（`if(!ClipSlab(...)...){ return false; }`）。
- `CollisionWorld::OverlapSphere` の `if(is_overlapping){ hits.push_back(...); }`。
- `SkinnedModelLoader.cpp`: `AppendNode` の子の繰返し、`AppendMesh` の `if(mesh.HasNormals()){...}`・`if(mesh.HasTextureCoords(0)){...}`、`AppendMaterials` の `if(material.diffuseImageData.empty()){...}`、`NormalizeWeights` の内側の繰返し。
- `StaticModelLoader.cpp`: `ConvertMaterial` の `if(material.Get(...)){...}`・`if(!result.diffuseImageData.empty()){...}`、`AppendPart` の `if(mesh.HasNormals()){...}`・`if(mesh.HasTextureCoords(0)){...}`。
- `SkinnedAnimationPlayer.cpp`: `ComputeGlobalTransforms` の `if(static_cast<int>(node_index) == lock_node_index){ ApplyHorizontalLock(...); }`、`FindNodeIndexBySuffix` の `if(...){ return ...; }`。
- `ShadowPass.cpp`: `End` の `if(m_hasSavedViewport){ context.RSSetViewports(...); }`、`CreateComparisonSampler` の `for(...){ sampler_desc.BorderColor[...] = ...; }`。
- `SkinnedAnimationLoader.cpp`: `LogSummary` の `if(!channel.rotationKeys.empty()){ ... }`。
- `PrimitiveMeshFactory.cpp`: `CreateBox` の `for(...){ AppendFace(mesh,face); }`、`AppendCylinderCap` の最後の `for(...){ AppendTriangle(...); }`。

### C3 先頭コメントの欠落（規約02の9節）
- `AudioSystem.cpp`: 各 `Play...Bgm` の `if(!m_impl->m_BGMInstance)return;`。
- `LoadingScreen.cpp`: `Update` の `if(m_state == ...)`・`else if`。
- `SkinnedModelLoader.cpp`: `ToUtf8`・`ToWide` の `if(text.empty())`、`FindNodeIndex` の繰返しと `if`、`AppendMesh` の `if(!mesh.HasPositions() ...)` と各繰返し、`ReadFileBytes`・`ExtractEmbeddedImage` の `if`。
- `StaticModelLoader.cpp`: 同じ種類の `if`・繰返し（`ToUtf8`・`ToWide`・`AppendPart` の `if(!mesh.HasPositions() ...)` ほか）。
- `SkinnedAnimationLoader.cpp`: `ToUtf8`・`ToWide` の `if(text.empty())`、`ReadSceneWithAnimations` の `if(scene == nullptr)`・`if(!scene->HasAnimations())`。
- `SkinnedAnimationPlayer.cpp`: `Initialize` の `if(model.nodes.empty())`・`if(found == ...)continue;`・`if(matched_node_count == 0)`、`Evaluate` の `if(m_model == nullptr)return;` ほか。
- `SkinnedModelRenderer.cpp`: `CreateMissingTextureView` の `if(FAILED(...))` 2つ、`CreateMaterialTextures` の `if(material.diffuseImageData.empty())continue;`・`if(found != ...)`・`if(view)continue;`、`Initialize` の `if(device == nullptr)return false;`。
- `TextureLoader.cpp`: `LoadWicTextureFromMemory` の `if(device == nullptr)`・`if(image.data == nullptr ...)`・`if(!OpenFirstFrameFromMemory(...))` など、メモリ版の関数のほぼ全ての分岐（ファイル版の関数には、コメントがある）。
- `ShadowModel.cpp`: `CalculateAxisShift` の `if` 2つ、`FindTopPoint` の `if(vertex.position.y <= top_height)continue;`、`CreateMaterialTextures` の `if(material.diffuseImageData.empty())continue;`、`Initialize` の `if(!draw_part.renderer.Initialize(device,part.mesh))`。
- `ObjModelRenderer.cpp`・`ShadowLitPipeline.cpp`・`ShadowPass.cpp`・`ShadowMap.cpp`・`ShadowLight.cpp`・`BasicColorPipeline.cpp`・`ShadowModelRenderer.cpp`・`PrimitiveMeshFactory.cpp`・`MeshBuffers.cpp`・`ShaderBinaryLoader.cpp`・`SamplerFactory.cpp`・`HudCanvas.cpp`: 欠落は、見つけていない。

### C4 includeの用途コメントと、並び（規約02の3節・9節）
- 用途コメントの欠落: `AudioSystem.h` の `#include <memory>`、`AudioSystem.cpp` の `<windows.h>`・`<exception>`・`<memory>`・`<Audio.h>`、`SkinnedModelLoader.cpp`・`SkinnedAnimationLoader.cpp` のAssimpの4つのHeader（`Importer.hpp`・`config.h`・`postprocess.h`・`scene.h`）、`StaticModelLoader.cpp` の同じ4つと `material.h`。
- 相対パス: `GameTimer.cpp` の `#include "../H/AppConfig.h"`。他は `Framework/...` の完全なパス。
- グループの並びの不統一: 多くのファイルは、「C++標準ライブラリ」→「外部ライブラリ」→「Framework」の順だが、`MeshBuffers.h`・`SkinnedModelRenderer.h`・`ConstantBuffer.h` などは、「外部ライブラリ」が先（並びの規定との照合が必要）。

### C5 Header内のロジックと、cppの1文の関数（規約02の8節）
- Header内に、条件分岐・繰り返し・計算・複数文を含む関数がある: `FrameMonitor.h`（クラス全体。cppがなく、183物理行、うち、コードは106行）、`InputSystem.h`（`IsKeyTriggered`・`GetCursorClientPosition`）、`GraphicsSystem.h`（`ClearDepth`）、`InitCheck.h`（`Succeeded`）、`GameTimer.h`（`SetTimeScale`）、`ViewportArea.h`（`ViewportFit::Calculate`。分岐と計算を含む）、`FadeOverlay.h`（`IsFadeOutFinished`。2つの条件の組合せ）、`ShadowMap.h`（`GetTexelSize`。三項演算子と除算）。`ConstantBuffer.h` は、テンプレートのため、Headerに実装を置く（コメントで明記）。
- cppに、1文だけの関数がある（Headerへ移す）: `CollisionWorld::Clear`（`m_colliders.clear();` だけ）。
cppへの移動・Headerへの移動は、別タスク（ファイル追加と、プロジェクト登録を伴う）。

### C6 命名（規約03。要照合）
- `AppConfig.h`: 名前空間 `Config`（大文字始まりのCamelCase）と、`ns_` のない定数（`WINDOW_WIDTH` など）。コメントは、「命名例外」と宣言している。
- `BasicMeshRenderer.h`: `TextureType`（CamelCase）と、列挙子 `Floor`・`Wall`・`Object`・`Color`（`e_` なし、大文字でもない）。コメントは、「呼出側との互換性のため命名例外として維持する」と宣言している。`AppConfig.h`・`HudCanvas.h` と同じ種類の、自己宣言の命名の例外。
- クラスの定数の名前の不統一: `HudCanvas::VIRTUAL_WIDTH`・`VIRTUAL_HEIGHT`（接頭辞なし）に対して、`ViewportFit::m_ASPECT_WIDTH`・`m_ASPECT_HEIGHT`（`m_` つき）。`HudCanvas.h` のコメントは、「m_付き定数名への移行は今回行わない」と書き、規約が、`m_` つきを定めることを示唆する。規約に、命名の例外を認める条文があるかの照合が必要（コード指標の例外は、`main.cpp` と `Debug/` だけ。規約02の13.10）。
- 列挙型の名前: `e_LogLevel`・`e_LogCategory`・`e_RenderPass` は、型名に `e_` が付く。他の列挙型は、`FRAME_PHASE`・`LOADING_STATE`・`COLLISION_SHAPE_TYPE`・`RECOIL_CONTROL`・`VERTEX_FORMAT` などの大文字。型名の表記が不統一。
- 型の別名: `GraphicsConstants.h` の `CameraConstants`・`ObjectConstants`・`MaterialConstants`・`LightConstants`・`PostProcessConstants` は、CamelCaseの型名（他の転送型は、`CAMERA_CONSTANTS` などの大文字）。`BoneMatrixArray`・`HudTextureHandle`・`ColliderHandle`・`LoadingStepFunction` も、CamelCase。型の別名の表記の規定との照合が必要。
- 初期化関数の名前: `GraphicsSystem::Init`（成否を返す）に対して、`AudioSystem::Initialize`・`LoadingScreen::Initialize`・`FadeOverlay::Initialize`・`HudRenderer::Initialize`・`HudSpriteRenderer::Initialize`・`HudTextRenderer::Initialize`・`BasicMeshRenderer::Initialize`・`ObjModelRenderer::Initialize`・`SkinnedModelRenderer::Initialize`・`SkinnedAnimationPlayer::Initialize`・`BasicColorPipeline::Initialize`・`ShadowLitPipeline::Initialize`・`ShadowModel::Initialize`・`ShadowModelRenderer::Initialize`・`ShadowPass::Initialize`・`ShadowMap::Initialize`（いずれも成否を返す）、`InputSystem::Initialize`（`void`）。`ConstantBuffer::Init` は、成否を返す。`IScene.h` のコメントは、`Initialize` を「失敗しない初期状態の準備」、`Init` を「失敗する可能性のある初期化」と定義している。この区別が、Frameworkと `Scene/Common` の一部（`ModelRegistry`・`ExitDoor`）で、守られていない。引数も、`GraphicsSystem&` を受けるもの（`HudRenderer` ほか）と、`ID3D11Device*` を受けるもの（`BasicColorPipeline`・`ShadowLitPipeline`・`ShadowModel`・`ShadowModelRenderer`）、`ID3D11Device&` を受けるもの（`ShadowPass`・`ShadowMap`）が混在する。
- ローカル変数・引数の、略語始まり: `HudRenderer.cpp` の `HUD_canvas`・`HUD_buffer`・`HUD_buffer_result`・`HP_ratio`、`HudTextRenderer.cpp` の `HUD_canvas`、`ObjModelRenderer.cpp` の `OBJ_index`・`UV_index`・`OBJIndex`（引数）・`UV`（変数）、`ObjModelRenderer.h` の `OBJFilePath`（引数）。スネークケースの先頭に、大文字の略語を使い、引数の `OBJIndex` は、lowerCamelの先頭が大文字で、不統一。`OBJ_INDEX` のメンバー `UVIndex` も、略語始まり。
- メンバー名の不統一: `BasicMeshRenderer::CUBE_APPEARANCE` の `UVTiling` と、`OBJECT_CONFIG`・`MATERIAL_CONSTANTS` の `uvTiling`。`BASIC_COLOR_VERTEX` の `UV` と、`SKINNED_VERTEX`・`STATIC_MESH_VERTEX` の `uv`。
- 関数内の定数: `SkinnedModelLoader.cpp` の `UpdateMeshCorrection` の中の `constexpr float MATRIX_COMPARE_TOLERANCE`（`ns_` なし。無名namespaceの定数ではない）。同じ関数で、絶対値を、`std::fabs` を使わず、条件演算子で手計算している。

### C7 重複（規約02の13.8）
A3（`AudioSystem` の11関数）、A13（`ns_TWO_PI`）、A20（単位Quad）、A21（`ns_FULLY_OPAQUE_ALPHA`）、A22（最近点の計算）、A17（基準Canvasの数値）、A23（3つのLoaderの補助関数）、A24（`GetHRESULTText`・`Write...Error`）、A30（CSOの読込とShader生成・定数Bufferの生成）、A33（文字コードの変換）。`SkinnedAnimationPlayer.cpp` の `Evaluate` と `EvaluateBlended` の、単位行列で埋める前処理も、同じ形（小さな重複）。`PrimitiveMeshFactory.cpp` の `AppendCylinderSide` は、`segment / segmentCount` の式を、4回、繰り返している（小さな重複）。

### C8 規模（規約02の13節）
読んだファイルは、全て、基準内。最大は、`SkinnedModelLoader.cpp` 474物理行（上限500に近い。A28）、`TextureLoader.cpp` 377物理行、`ObjModelRenderer.cpp` 369物理行、`AudioSystem.cpp` 359物理行、`GraphicsSystem.cpp` 336物理行、`SkinnedAnimationPlayer.cpp` 325物理行。関数の長さ・ネスト・引数の数は、`Tools/CodeMetrics.py` の結果（超過0件）による。

### C9 `[[nodiscard]]` の不統一（規約の有無は、要照合）
成否を返す関数の多くは、`[[nodiscard]]` を付けるが、次は付けない: `GraphicsSystem::Init`、`AudioSystem::Initialize`、`BasicMeshRenderer::Initialize`、`HudRenderer::Initialize`、`HudTextRenderer::Initialize`、`ObjModelRenderer::Initialize`・`LoadOBJFile`・`LoadTextureFromFile`、`ShaderBinaryLoader::Load`、`TextureLoader::LoadWicTexture`・`LoadWicTextureFromMemory`、`CollisionWorld::Remove`・`UpdateSphere`・`UpdateAABB`。戻り値の無視を防ぐ点で、不統一。

## 4. 良い点（記録）
- `CollisionWorld`・`CollisionShapes`・`CollisionMath`・`CollisionResolver`: 形状・レイヤー・結果の型と、問い合わせの契約（命中の同距離の扱い、識別値を再利用しないこと、更新の失敗条件、slab法の入口・出口の扱い）が、Header・cppの両方で、明確で、コメントと実態が一致している。作成の経緯の記述が、ほぼない。
- `HudSpriteRenderer`・`HudCanvas`: 失敗の契約（`false`・部分解放）、座標変換、画像の識別値（1から始まり、0が無効）が、Header・cppの両方で、明確。
- `LoadingScreen`: 状態の遷移（開始前・読込中・確認待ち・完了・失敗）、「工程の間に、必ず1回描画する」規則、失敗時のログが、ヘッダーに、明記されている。05の記述（スペースか10秒で完了）と一致。
- `SkinnedAnimationPlayer`・`SkinnedModelData`・`SkinnedAnimationData`: 姿勢の補間・合成の順序、水平位置の固定、「親が先に並ぶ」前提、ボーンの上限（128）と、1頂点あたりのボーン数（4）の根拠が、コメントで、明確。作成の経緯の記述が、ほぼない。
- `SkinnedModelRenderer`: 画像のない材質が、透明になって消えないよう、灰色の1画素の画像で補う理由と、条件（画像が1枚でもあるモデルだけ）が、明記されている。
- `ShadowPass`・`ShadowMap`・`ShadowLight`・`ShadowLitPipeline`・`ShadowConstants`: 影の数値（Bias・円錐の角度・近Clip・射程）の意味と補正範囲、深度パスの前後で、描画先・Depth State・Rasterizer・Viewportを、保存して戻す設計、TYPELESSのTextureを書込用と読取用で別のViewにする理由、転送型の総サイズと各フィールドの位置を、`static_assert` で、検査していることが、明確（`ShadowLitPipeline.h` の数値の直し忘れは、A40）。
- `PrimitiveMeshFactory`: 三角形の向きを、法線との内積で決める理由と、入力の下限（0以下は空のメッシュ、分割数は3以上）が、明確。`XM_2PI` を使っている。経緯の記述がない。
- `ShadowModelRenderer`: メッシュを、Bufferへ変換する前に、頂点・Indexの数、3の倍数、範囲を、検査する。経緯の記述がない。
- `ConstantBuffer`: 16バイト単位を、`static_assert` で、検査する。生成・更新・Bindが、別の操作であることが、明記されている。
- `SkinnedAnimationLoader`・`StaticModelLoader`（Header）・`CameraMatrices`・`HudRect`・`SamplerFactory`・`GraphicsErrorLog`・`MeshBuffers`（Header）: 役割・引数・戻り値・失敗時の扱いが、簡潔で、実態と一致している。
- `InitCheck`: 失敗を、1か所でログへ出す補助。`ButtonMenuView::Initialize` が使っている。

## 5. 05_現状リファレンスへの反映が必要な点
- 音声: BGM 4種（Title・Shop・Game・Result）、SE 7種（Gun・Warp・LowHp・Purchase・Damage・Special・EnemyDefeat）。音量は、BGMが0.40〜0.45、SEが0.65〜0.80。起動時に全て同期で読み込む（失敗すると、起動に失敗）。
- ログ: `Logger` は、`OutputDebugStringW`（デバッガーの出力）だけに書き、ファイルへは保存しない（G3の記載と一致）。重要度は3段階（Info・Warning・Error）、分類は6種（Asset・Graphics・Scene・Audio・Input・Game）。Headerのコメントは、末尾に改行を付けると書くが、実装は、付けていない可能性が高い（A1）。
- 低FPSのログ: 1フレームが30FPS相当（約33.3ms）より長い時、段階ごとの内訳をWarningで出す。出力は、最短1秒に1回。FPSは、0.5秒ごとにWindowのタイトルへ表示する。
- 描画基盤: Direct3D 11、Feature Levelは11_0だけ。SwapChainは、Buffer 2枚・RGBA各8bit・Windowed・`DXGI_SWAP_EFFECT_DISCARD`、`Present(1,0)`（垂直同期あり）。Debug構成では、Debug Layer付きの生成を試し、失敗すると通常生成へ再試行する。深度は `D24_UNORM_S8_UINT`。3D・HUD・文字は、BackBufferの内側の16:9の領域（Viewport。幅いっぱいか高さいっぱいで、収まる最大の領域。端数は切り捨て）へ描き、比率が違うWindowでは、領域の外を黒帯にする。
- Render Pass（`e_RenderPass`）: `OPAQUE`（既定Depth・背面Cull・Blendなし）、`TRANSPARENT`（Depth読取専用・Alpha Blend・背面Cull）、`SKY`（Depth無効・Cullなし・Blendなし）、`SCREEN_UI`（Depth無効・Cullなし・Alpha Blend）。以前のStateは、保存・復元しない。
- 実行時に読むファイル（作業ディレクトリ基準の相対パス）: 画像 `Assets/Textures/Floor.png`・`Wall.png`・`Object.png`・`FadeBlack.png`・`UI/LoadingBar*.png`・`UI/LoadingLabel*.png`、フォント `Assets/Fonts/GunfireFont.spritefont`、音声 `Assets/Audio/BGM/Bgm_*.wav`・`Assets/Audio/SE/Se_*.wav`、シェーダー `Shaders/HudVS.cso`・`HudPS.cso`・`BasicColorVS.cso`・`BasicColorPS.cso`・`SkinnedVS.cso`・`SkinnedPS.cso`・`ShadowDepthVS.cso`・`ShadowLitVS.cso`・`ShadowLitPS.cso`。シェーダーは、`ShaderBinaryLoader` が、相対パスで、読む（開けない・空・読込失敗は、`false` とログ）。単独起動の確認は、未実施（G3の項目の裏付け）。
- Window設定: 初期のクライアント領域は1280×720、タイトルは「GunfireLike DX11」。1フレームの経過時間の上限は0.1秒（`TimeScale` を掛ける前）。
- フェード（`FadeOverlay`）: 黒い画像（`FadeBlack.png`）の不透明度を、線形に、0〜1で変える。最小0.01秒。初期の所要秒数は0.35だが、開始のたびに、引数で上書きされる。完了後は、端点（黒または透明）を保つ。
- HUDの座標: 基準Canvas 1280×720。縦横共通の倍率で、描画先へ収め、余白を均等に配る。位置には倍率とOffset、大きさには倍率だけを掛ける。
- 入力: キーは `GetKeyboardState`、マウスのボタンもキー状態（`VK_LBUTTON` など）で判定する。Captureが有効な間は、カーソルを隠し、中央へ戻す。フォーカスを失うと、Captureは解除される。ホイールの回転量を取得する関数は、あるが、使用箇所は、未確認。
- 視点（`FpsCamera`）: マウス感度は、1pixelあたり0.0025ラジアン。Pitchは、±89度に制限。回転量に、経過時間は掛けない。反動は、目標（上限: Pitch 12度・Yaw 6度）へ、実際のずれが、1秒あたり差の16倍の割合で近づく。戻りは、待ち時間0.15秒の後、1秒あたり残りの6倍の割合。制御方式は2つ（`e_TIMED_RETURN`: 最後の反動から待つ。`e_HOLD_UNTIL_RELEASE`: 射撃をやめてから待つ）。数値は、武器の表（`WeaponTable`）が渡す。
- 衝突（`Collision`）: レイヤーは5つ（STATIC・PLAYER・ENEMY・PLAYER_ATTACK・ENEMY_ATTACK）。形状は、球とAABB。問い合わせは、全Colliderの線形探索（Rayの命中・球の重なり）。球とAABBの押し戻しは、最大4回の繰り返し。
- 読込画面: 右下のバー（420×28）。表示は、最大で、1秒に満タンの2倍の速さ（最短0.5秒で満タン）。確認待ちの文字は、1.2回/秒で点滅。
- FBXの読込（`SkinnedModelLoader`）: Assimpで、三角形化・同じ頂点の統合・ボーンの影響を4本までに制限・法線の生成・左手系への変換を行う。ボーン数の上限は128（`SKINNED_MODEL::ns_MAX_BONE_COUNT`）。FBXの軸の補助ノード（Pivot）は、保持しない。画像は、FBXに埋め込まれたものを先に探し、なければ、FBXのフォルダー、その中の `Textures`、親フォルダーの中の `Textures` の順に、ファイル名だけで探す。メッシュごとの座標系の差は、頂点を補正して合わせる（ボーンは、名前で共有し、増やさない）。同一メッシュで補正が一致しない場合は、読込を失敗にする。
- アニメーションの読込（`SkinnedAnimationLoader`）: 左手系への変換だけを行い、Pivotは保持しない。時刻は、目盛りから秒へ変換する（1秒あたりの目盛りが、ファイルにない場合は25）。`Load` は先頭の1本、`LoadAll` は、全てを読む（銃のように、1ファイルに複数の動きがある場合）。アニメーションがないFBXは、失敗。
- 静的モデルの読込（`StaticModelLoader`）: 階層を頂点へ反映し、材質ごとにメッシュをまとめる。Y方向の厚みが0.0001以下の水平な部品（足元の板など）は、描かずに除く。材質の自発光色は、FBX以外（OBJのmtlなど）だけ読む。ゲーム本体での使用は、未確認（A36）。
- OBJの読込（`ObjModelRenderer`）: `v`・`vt`・`f` だけを解析する。Vを反転し、法線は、使わない（共有の判定にだけ使う）。面は、先頭を固定した扇形で三角形にする。1メッシュにまとめ、グループ・材質の分割や、負の相対参照には、対応しない。`std::stoi` の例外は、捕捉しない。
- 図形の生成（`PrimitiveMeshFactory`）: 箱・板（XZ平面、UVの繰返しを指定）・円柱（Y軸中心、分割数は3以上）。0以下の寸法は、空のメッシュ。三角形は、外側から見て時計回り（左手系）。
- アニメーション（`SkinnedAnimationPlayer`）: 位置・拡大は直線補間、回転は球面補間。最後のキー以降は、最後の値で止める。2つの動きの混ぜ合わせ（クロスフェード）に対応。指定したノード（接近型は、腰＝名前の末尾が `Hips`）の水平位置（XとZ）を、原点に固定できる。
- スキニングの描画（`SkinnedModelRenderer`）: ボーン行列は、定数バッファのスロットb5。光は、スロットb3の `LIGHT_CONSTANTS` で、向き(0.2,-0.7,0.7)、平行光の強さ0.8、環境光0.45。画像は、WICで読み、Mipを生成する（モデルの画像）。画像のない材質は、灰色（不透明）の1画素の画像で描く。`BasicColorPipeline` からは、Camera・Object・Materialの定数Bufferだけを共用し、VS・PS・Input Layoutは、スキニング用に上書きする（A41）。Cubeの画像（床・壁・Object）は、Mipなし。
- 3D描画の共通部（`BasicColorPipeline`）: `BasicColorVS/PS` を使い、定数バッファは、VSのb0=Camera、VS/PSのb1=Object、VS/PSのb2=Material。頂点は、位置（float3）とUV（float2）。`BasicMeshRenderer`・`ObjModelRenderer`・`HudSpriteRenderer`・`SkinnedModelRenderer`・`DebugLineRenderer` が使う。
- 画像の読込（`TextureLoader`）: WICで、先頭のフレームを、32bit BGRAへ変換して、GPUのTextureにする。Samplerは、Linear補間（異方性なし）、LODは0〜最大、アドレス指定は、呼出し側が指定（WRAPまたはCLAMP）。
- 定数バッファ（`ConstantBuffer`）: サイズは、16バイト単位（`static_assert`）。DEFAULT・`UpdateSubresource` で、全体を更新する。生成・更新・Bindは、別の操作。
- 影（静的モデル。ゲーム本体での使用は未確認。A36）: Spot光（最大4灯。円錐の外側の半角は1〜85度、内側は外側以下、近Clipは0.01以上、射程は近Clip＋0.1以上）。シャドウマップは、`R32_TYPELESS`のTexture（書込用はD32_FLOAT、読取用はR32_FLOAT）で、解像度は、設定で指定する。深度のBiasは、固定1000、傾きに比例する分1.5。本描画は、比較Sampler（`LESS_EQUAL`・線形補間によるPCF）で読み、範囲外は、影なし（白）。深度パスは、描画先・Depth State・Rasterizer・Viewportを保存し、終了時に戻す。定数バッファのスロット: b0=Camera、b1=Object、b2=Material、b6=影の光（528バイト）、b7=自発光（16バイト）。シャドウマップのSRVは、t4〜t7、比較Samplerは、s4。影の対象は、静的モデルだけ（`SkinnedModelRenderer` は、影のPassを持たない。A32）。
- 接地面（`ShadowModel`）: モデルの底面から高さ2%以内の頂点の、XZの範囲を、接地面とする。配置の範囲へ収めるための移動量を、ワールドへ変換して計算できる。自発光色は、画像のない材質だけ使う。`ShadowModelRenderer` は、頂点・Indexの数、3の倍数、範囲を検査してから、IMMUTABLEのBufferにする。

## 6. 推奨する進め方

読込は、完了した。次は、対応の判断と、タスクへの分解。`md整理_細分化タスク一覧.md` へ、次の4つの工程の追加を提案する（追加は、承認後）。

1. **使用箇所の確認（手元の全検索）**: A4・A9・A10・A16・A18・A29・A36・A37・A38・A42。結果で、削除する対象と、保持する対象が決まる。A36（影の一式）は、約2,000行に関わるため、最優先。
2. **承認が必要な判断**: A1（ログの改行）、A6（フェードの画像の失敗の扱い）、A11（`MathTypes.h` の分割）、A14（Resizeの実機確認）、A15（Rendererの `Initialize` の契約）、A23（3つのLoaderの重複と「例外」）、A25（失敗メッセージ）、A29（`ObjModelRenderer` の要否）、A36（影の一式の要否・目的）、C6（命名の例外・クラスの定数の名前・型の別名・初期化関数の命名）。
3. **コメントの修正（挙動を変えない）**: B1〜B34と、A40・A41・A37・A25（Header）のコメントの直し。コードファイルが5ファイル以上になる場合は、規約01の2章により、4ファイル以内ずつに分ける。先に直すと効果が大きいのは、実態と合わない記述（A37・A40・A41・B31・B33）と、経緯・将来予定の記述（B11・B17・B18・B21・B32）。
4. **整形・重複の解消（別タスク）**: C2〜C5・C9（`{}`・先頭コメント・include・Header内のロジック・`[[nodiscard]]`）、A3・A13・A20〜A24・A30・A33（重複の解消。`重複解消_細分化タスク一覧.md` のR1〜R9と対応）。
