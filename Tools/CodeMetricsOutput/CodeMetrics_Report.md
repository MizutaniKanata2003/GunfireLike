# コード指標レポート（I1。M19で、例外の自動分類を追加。M22で、規約チェックを追加）

対象: ファイル 215 個、関数 950 個、クラス・構造体 222 個

例外のパス（規約02の13.10）: `Source/main.cpp`、`Source/Debug/`

## 1. 基準を超えた件数

| 項目 | 基準 | 解消が必要 | 例外（パスで分類） |
|---|---|---|---|
| 関数の本体の行数 | 50行 | 0 | 1 |
| ネストの深さ | 3段 | 0 | 0 |
| 関数の引数の数 | 4個 | 0 | 0 |
| クラスの行数・メンバー数 | 400行・15個 | 0 | 1 |
| ファイルの物理行数 | 500行 | 0 | 0 |
| 重複（同じ並び） | 10行以上 | 14 | 1 |


「解消が必要」は、例外のパス以外の超過。以下の2〜7章は、「解消が必要」の項目だけを載せる。例外は、9章に載せる。

## 2. 関数の本体の行数（上位30）

（なし）


## 3. ネストの深さ（上位30）

（なし）


## 4. 引数の数（上位30）

（なし）


## 5. クラス・構造体

（なし）


## 6. ファイルの物理行数

（なし）


## 7. 重複（上位30）

| 行数 | 場所（ファイル:開始行） |
|---|---|
| 22 | Source/Framework/3D/CPP/SkinnedModelLoader.cpp:328<br>Source/Framework/3D/CPP/StaticModelLoader.cpp:69 |
| 20 | Source/Scene/ResultScene/CPP/ResultScene.cpp:15<br>Source/Scene/TitleScene/CPP/TitleScene.cpp:18 |
| 17 | Source/Framework/DirectX/CPP/RenderStateSet.cpp:146<br>Source/Framework/DirectX/CPP/ShadowPass.cpp:142 |
| 16 | Source/Debug/CPP/GameDebugController.cpp:47<br>Source/Scene/Common/Combat/CPP/PlayerCombatController.cpp:40<br>Source/Scene/GameScene/CPP/SessionDamageFlow.cpp:33 |
| 14 | Source/Scene/ResultScene/H/ResultScene.h:20<br>Source/Scene/TitleScene/H/TitleScene.h:20 |
| 13 | Source/Scene/GameScene/H/GameScene.h:18<br>Source/Scene/ResultScene/H/ResultScene.h:11<br>Source/Scene/TitleScene/H/TitleScene.h:11 |
| 12 | Source/Framework/3D/CPP/SkinnedAnimationLoader.cpp:32<br>Source/Framework/3D/CPP/SkinnedModelLoader.cpp:45<br>Source/Framework/3D/CPP/StaticModelLoader.cpp:48 |
| 12 | Source/Scene/Common/Weapon/CPP/ShotController.cpp:73<br>Source/Scene/GameScene/CPP/SessionDamageFlow.cpp:23 |
| 11 | Source/Framework/DirectX/CPP/TextureLoader.cpp:227<br>Source/Framework/DirectX/CPP/TextureLoader.cpp:274 |
| 11 | Source/Scene/Common/Enemy/CPP/AreaTelegraph.cpp:15<br>Source/Scene/GameScene/CPP/EffectController.cpp:98 |
| 10 | Source/Scene/Common/Enemy/CPP/BossController.cpp:44<br>Source/Scene/GameScene/CPP/SessionEconomyFlow.cpp:34 |
| 10 | Source/Framework/3D/CPP/BasicColorPipeline.cpp:40<br>Source/Framework/3D/CPP/ShadowLitPipeline.cpp:138 |
| 10 | Source/Framework/3D/CPP/ObjModelRenderer.cpp:345<br>Source/Framework/3D/CPP/SkinnedModelRenderer.cpp:281 |
| 10 | Source/Framework/3D/CPP/SkinnedModelLoader.cpp:430<br>Source/Framework/3D/CPP/StaticModelLoader.cpp:243 |


## 8. 数え方の限界

- 字句解析による簡易的な測定。マクロや特殊な書き方では、関数・クラスを取り違えることがある。
- 関数の本体の行数は、{ と } を含む行を除き、コメントと空行を除いて数える。
- ネストは、波括弧を持つ if・else・for・while・do・switch・Lambda を数える。波括弧のない制御文は数えない。
- 引数は、最上位のカンマの数から求める。仮想関数のoverride・外部APIの形に合わせた宣言も含める。例外は、パスだけで分類し（規約02の13.10）、個別の例外はない。
- メンバー数は、クラス直下の、括弧を含まない文を数える（static・定数メンバーを含む）。
- 重複は、識別子と数値を無視して比較する。全ての場所が例外のパスにある重複だけを、例外とする。
- 例外の分類は、パスだけで行う。例外にした項目の理由は、該当のコメントと、例外台帳に記す（規約02の13.10）。

## 9. 例外（例外のパスにある超過）

| 項目 | ファイル | 名前 | 内容 |
|---|---|---|---|
| 関数の行数 | Source/main.cpp | WinMain | 102行 |
| クラス・構造体 | Source/Debug/H/GameDebugUi.h | GAME_DEBUG_INFO | 28行・28個 |
| 重複 | Source/Debug/CPP/GameDebugUi.cpp:18<br>Source/Debug/CPP/GameDebugUi.cpp:54<br>Source/Debug/CPP/GameDebugUi.cpp:82 |  | 10行 |


## 10. 規約チェック（形式・コメント・命名・include・依存）

対象ファイル 215 個。全件は `rules.csv`。重要度: error＝規約の明文の検出、warn＝目安（要確認）、info＝判断の材料。
「新規」は、`--baseline` で渡した以前の `rules.csv` にない件数（基準なしは「-」）。

| 規則 | 重要度 | 内容 | 根拠 | 件数 | 新規 |
|---|---|---|---|---|---|
| F1 | error | タブ文字がある | 規約02の2節 | 0 | 0 |
| F2 | error | 1行が180文字を超える | 規約02の2節 | 0 | 0 |
| F3 | error | 関数の中に、連続した空行（2行以上）がある | 規約02の7節 | 1 | 0 |
| B1 | error | 本体が1文で1行に収まる条件・繰り返しに、{}を付けている | 規約02の4節 | 112 | 0 |
| C1 | error | 条件・繰り返しの直前に、コメントがない | 規約02の9節 | 347 | 0 |
| C2 | warn | case・defaultの直前に、コメントがない | 規約02の9節 | 16 | 0 |
| I1 | error | includeの並びが、規約の順でない | 規約02の3節 | 21 | 0 |
| I2 | error | includeグループの見出しコメントがない | 規約02の3節 | 7 | 0 |
| I3 | error | C++標準・Windows Headerの、用途コメントがない | 規約02の3節・9節 | 9 | 0 |
| I4 | warn | 対応Header以外の、相対パスのinclude | 規約02の3節 | 3 | 0 |
| H1 | warn | Getter・Setterに近い1文の関数を、cppに定義している | 規約02の8節 | 33 | 0 |
| H2 | warn | Header内の関数に、制御構造または複数文がある | 規約02の8節 | 59 | 0 |
| T1 | error | 暫定のコメント（仮値など） | 規約02の9節 | 72 | 0 |
| T2 | error | 既存維持・互換性のための維持を書くコメント | 規約02の9節（2026-12-03） | 57 | 0 |
| T3 | warn | 変更しない・追加しない旨の宣言のコメント | 規約02の9節（2026-12-03） | 67 | 0 |
| T4 | error | 経緯・作成過程のコメント | 規約02の9節（2026-12-03） | 183 | 0 |
| T5 | warn | 工程名・タスクIDらしい記述のコメント | 規約02の9節（2026-12-03） | 13 | 0 |
| T6 | warn | 将来の予定のコメント | 規約02の9節（2026-12-03） | 6 | 0 |
| T7 | error | 13.10の範囲外で、例外を主張するコメント | 規約02の13.10 | 11 | 0 |
| T8 | warn | 別プロジェクトの具体物・メートルの断定のコメント | 規約02の9節 | 8 | 0 |
| N1 | error | 列挙型名が、アッパースネークケースでない | 規約03の2節 | 4 | 0 |
| N2 | error | 列挙子が、e_ + アッパースネークケースでない | 規約03の2節 | 4 | 0 |
| N3 | error | 構造体名がアッパースネークケースでない／クラス名がアッパーキャメルケースでない | 規約03の2節 | 0 | 0 |
| N4 | error | メンバー変数・フィールドの名前が、規約と合わない | 規約03の2節 | 6 | 0 |
| N5 | error | 関数・メソッド名が、アッパーキャメルケースでない | 規約03の2節 | 2 | 0 |
| N6 | error | 名前付きnamespaceが、アッパースネークケースでない | 規約03の2節 | 1 | 0 |
| N7 | error | namespace内の定数に、ns_ がない（または形が違う） | 規約03の2節 | 5 | 0 |
| N8 | error | 略語が、大文字で維持されていない | 規約03の3節 | 77 | 0 |
| N9 | warn | 関数の引数名が、ローワーキャメルケースでない | 規約03の2節 | 0 | 0 |
| U1 | warn | 使用箇所のない可能性（要確認。全検索で確かめる） | 規約02の13.4 | 69 | 0 |
| D1 | error | 依存の向きが逆（下位から上位へのinclude） | 06の依存関係 | 6 | 0 |
| D2 | info | Scene/Commonから、Debugへの依存 | 判断が必要 | 1 | 0 |

### F3 関数の中に、連続した空行（2行以上）がある（1件）

上位のファイル: `Source/Debug/CPP/GameDebugController.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/CPP/GameDebugController.cpp | 101 | GameDebugController::UpdateCommands |  |

### B1 本体が1文で1行に収まる条件・繰り返しに、{}を付けている（112件）

上位のファイル: `Source/Framework/3D/CPP/SkinnedModelLoader.cpp` 7件、`Source/Scene/Common/Enemy/CPP/EnemyController.cpp` 7件、`Source/Scene/GameScene/CPP/GameHudShop.cpp` 6件、`Source/Scene/Common/Combat/CPP/PlayerCombatController.cpp` 5件、`Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp` 5件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/CPP/CollisionDebugDrawer.cpp | 186 | for(const LINE_BATCH& batch : m_batches){ |  |
| Source/Debug/CPP/CollisionDebugDrawer.cpp | 198 | if(batch.color.x == color.x && batch.color.y == color.y && b |  |
| Source/Debug/CPP/CollisionDebugView.cpp | 139 | if(m_shotTraceRemainingSeconds > 0.0f){ |  |
| Source/Debug/CPP/GameDebugUi.cpp | 143 | if(info.isEnemyAlive){ |  |
| Source/Framework/3D/CPP/ObjModelRenderer.cpp | 167 | for(const OBJ_INDEX& OBJ_index : triangle){ |  |
| Source/Framework/3D/CPP/ObjModelRenderer.cpp | 312 | while(std::getline(file,line)){ |  |
| Source/Framework/3D/CPP/PrimitiveMeshFactory.cpp | 199 | for(const FACE_SPEC& face : faces){ |  |
| Source/Framework/3D/CPP/SkinnedAnimationLoader.cpp | 83 | for(unsigned int channel_index = 0; channel_index < animatio |  |
| Source/Framework/3D/CPP/SkinnedAnimationLoader.cpp | 98 | if(!channel.rotationKeys.empty()){ |  |
| Source/Framework/3D/CPP/SkinnedAnimationPlayer.cpp | 94 | for(std::size_t channel_index = 0; channel_index < clip.chan |  |
| Source/Framework/3D/CPP/SkinnedAnimationPlayer.cpp | 112 | for(const SKINNED_BONE& bone : model.bones){ |  |
| Source/Framework/3D/CPP/SkinnedAnimationPlayer.cpp | 211 | if(name.size() >= suffix.size() && name.compare(name.size()  |  |

### C1 条件・繰り返しの直前に、コメントがない（347件）

上位のファイル: `Source/Framework/3D/CPP/SkinnedModelLoader.cpp` 29件、`Source/Framework/3D/CPP/SkinnedAnimationPlayer.cpp` 25件、`Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp` 23件、`Source/Scene/Common/Shop/H/ShopController.h` 22件、`Source/Framework/3D/CPP/StaticModelLoader.cpp` 20件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/CPP/FreeCamera.cpp | 83 | if(direction_length <= ns_MIN_DIRECTION_LENGTH)return; |  |
| Source/Debug/CPP/ShadowDepthViewer.cpp | 42 | if(!CreateShaders(*device) \|\| !m_constantBuffer.Init(device, |  |
| Source/Debug/CPP/ShadowDepthViewer.cpp | 76 | if(viewport_count == 0)return; |  |
| Source/Debug/CPP/ShadowDepthViewer.cpp | 109 | if(!ShaderBinaryLoader::Load(ns_VERTEX_SHADER_CSO_PATH,verte |  |
| Source/Debug/CPP/ShadowDepthViewer.cpp | 113 | if(FAILED(vertex_result)){ |  |
| Source/Debug/CPP/ShadowDepthViewer.cpp | 120 | if(!ShaderBinaryLoader::Load(ns_PIXEL_SHADER_CSO_PATH,pixel_ |  |
| Source/Debug/CPP/ShadowDepthViewer.cpp | 124 | if(FAILED(pixel_result)){ |  |
| Source/Framework/2D/CPP/HudRenderer.cpp | 246 | if(!ShaderBinaryLoader::Load(ns_HUD_PIXEL_SHADER_PATH,pixel_ |  |
| Source/Framework/2D/CPP/HudSpriteRenderer.cpp | 74 | if(rectangle.width <= 0.0f \|\| rectangle.height <= 0.0f \|\| vi |  |
| Source/Framework/2D/CPP/HudSpriteRenderer.cpp | 75 | if(texture == 0 \|\| texture > m_textures.size())return; |  |
| Source/Framework/3D/CPP/ObjModelRenderer.cpp | 133 | if(OBJIndex.UVIndex > 0){ |  |
| Source/Framework/3D/CPP/ObjModelRenderer.cpp | 136 | if(UV_index < 0 \|\| UV_index >= static_cast<int>(state.UVs.si |  |

### C2 case・defaultの直前に、コメントがない（16件）

上位のファイル: `Source/Framework/3D/CPP/BasicMeshRenderer.cpp` 4件、`Source/main.cpp` 4件、`Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp` 4件、`Source/Scene/GameScene/CPP/GameHudShop.cpp` 3件、`Source/Scene/GameScene/CPP/ShopFlow.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/3D/CPP/BasicMeshRenderer.cpp | 188 | case TextureType::Floor: |  |
| Source/Framework/3D/CPP/BasicMeshRenderer.cpp | 190 | case TextureType::Wall: |  |
| Source/Framework/3D/CPP/BasicMeshRenderer.cpp | 192 | case TextureType::Object: |  |
| Source/Framework/3D/CPP/BasicMeshRenderer.cpp | 194 | case TextureType::Color: |  |
| Source/main.cpp | 75 | case WM_SIZE: |  |
| Source/main.cpp | 84 | case WM_IME_SETCONTEXT: |  |
| Source/main.cpp | 88 | case WM_DESTROY: |  |
| Source/main.cpp | 93 | default: |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 70 | case ENEMY_CLIP::e_WALK: |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 73 | case ENEMY_CLIP::e_HIT: |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 76 | case ENEMY_CLIP::e_DOWN: |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 79 | case ENEMY_CLIP::e_GET_UP: |  |

### I1 includeの並びが、規約の順でない（21件）

上位のファイル: `Source/pch.h` 11件、`Source/Framework/DirectX/CPP/TextureLoader.cpp` 2件、`Source/Framework/3D/CPP/SkinnedAnimationLoader.cpp` 1件、`Source/Framework/3D/CPP/SkinnedModelLoader.cpp` 1件、`Source/Framework/3D/CPP/StaticModelLoader.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/3D/CPP/SkinnedAnimationLoader.cpp | 10 | windows.h | 順位2が、順位3の後にある |
| Source/Framework/3D/CPP/SkinnedModelLoader.cpp | 13 | windows.h | 順位2が、順位3の後にある |
| Source/Framework/3D/CPP/StaticModelLoader.cpp | 18 | windows.h | 順位2が、順位3の後にある |
| Source/Framework/3D/H/SkinnedModelRenderer.h | 12 | vector | 順位3が、順位4の後にある |
| Source/Framework/DirectX/CPP/TextureLoader.cpp | 11 | string | 順位3が、順位4の後にある |
| Source/Framework/DirectX/CPP/TextureLoader.cpp | 12 | vector | 順位3が、順位4の後にある |
| Source/Framework/DirectX/H/MeshBuffers.h | 11 | cstddef | 順位3が、順位4の後にある |
| Source/Framework/Etc/CPP/Logger.cpp | 10 | string | 順位3が、順位4の後にある |
| Source/Framework/Etc/H/MathTypes.h | 10 | wrl/client.h | 順位2が、順位4の後にある |
| Source/main.cpp | 8 | objbase.h | 順位2が、順位4の後にある |
| Source/pch.h | 14 | wrl/client.h | 順位2が、順位4の後にある |
| Source/pch.h | 18 | algorithm | 順位3が、順位4の後にある |

### I2 includeグループの見出しコメントがない（7件）

上位のファイル: `Source/Framework/Etc/H/MathTypes.h` 2件、`Source/main.cpp` 2件、`Source/pch.h` 2件、`Source/pch.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/Etc/H/MathTypes.h | 10 | wrl/client.h |  |
| Source/Framework/Etc/H/MathTypes.h | 11 | SpriteBatch.h |  |
| Source/main.cpp | 7 | imm.h |  |
| Source/main.cpp | 8 | objbase.h |  |
| Source/pch.cpp | 1 | pch.h |  |
| Source/pch.h | 14 | wrl/client.h |  |
| Source/pch.h | 15 | DirectXMath.h |  |

### I3 C++標準・Windows Headerの、用途コメントがない（9件）

上位のファイル: `Source/Framework/Audio/CPP/AudioSystem.cpp` 3件、`Source/main.cpp` 2件、`Source/Scene/Common/Core/CPP/SceneManager.cpp` 2件、`Source/Framework/Audio/H/AudioSystem.h` 1件、`Source/Scene/Common/Core/H/SceneManager.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/Audio/CPP/AudioSystem.cpp | 7 | windows.h |  |
| Source/Framework/Audio/CPP/AudioSystem.cpp | 10 | exception |  |
| Source/Framework/Audio/CPP/AudioSystem.cpp | 11 | memory |  |
| Source/Framework/Audio/H/AudioSystem.h | 7 | memory |  |
| Source/main.cpp | 6 | windows.h |  |
| Source/main.cpp | 8 | objbase.h |  |
| Source/Scene/Common/Core/CPP/SceneManager.cpp | 6 | memory |  |
| Source/Scene/Common/Core/CPP/SceneManager.cpp | 7 | utility |  |
| Source/Scene/Common/Core/H/SceneManager.h | 7 | memory |  |

### I4 対応Header以外の、相対パスのinclude（3件）

上位のファイル: `Source/Framework/Etc/CPP/GameTimer.cpp` 1件、`Source/Scene/Common/Core/H/SceneManager.h` 1件、`Source/Scene/GameScene/CPP/GameHudShop.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/Etc/CPP/GameTimer.cpp | 10 | ../H/AppConfig.h |  |
| Source/Scene/Common/Core/H/SceneManager.h | 13 | IScene.h |  |
| Source/Scene/GameScene/CPP/GameHudShop.cpp | 1 | ../H/GameHud.h |  |

### H1 Getter・Setterに近い1文の関数を、cppに定義している（33件）

上位のファイル: `Source/Framework/2D/CPP/HudCanvas.cpp` 3件、`Source/Scene/Common/Player/CPP/PlayerController.cpp` 3件、`Source/Scene/Common/Stage/CPP/RoomController.cpp` 3件、`Source/Scene/Common/Stage/CPP/StageController.cpp` 3件、`Source/Framework/3D/CPP/ShadowLitPipeline.cpp` 2件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/CPP/CollisionDebugView.cpp | 72 | CollisionDebugView::Update |  |
| Source/Debug/CPP/FreeCamera.cpp | 122 | FreeCamera::GetRight |  |
| Source/Debug/CPP/ShadowDepthViewer.cpp | 61 | ShadowDepthViewer::IsValid |  |
| Source/Framework/2D/CPP/HudCanvas.cpp | 40 | HudCanvas::ToScreenPosition |  |
| Source/Framework/2D/CPP/HudCanvas.cpp | 48 | HudCanvas::ToScreenSize |  |
| Source/Framework/2D/CPP/HudCanvas.cpp | 55 | HudCanvas::ToScreenScale |  |
| Source/Framework/3D/CPP/BasicColorPipeline.cpp | 63 | BasicColorPipeline::IsValid |  |
| Source/Framework/3D/CPP/BasicMeshRenderer.cpp | 176 | BasicMeshRenderer::LoadTextures |  |
| Source/Framework/3D/CPP/ObjModelRenderer.cpp | 323 | ObjModelRenderer::LoadTextureFromFile |  |
| Source/Framework/3D/CPP/ShadowLitPipeline.cpp | 161 | ShadowLitPipeline::IsValid |  |
| Source/Framework/3D/CPP/ShadowLitPipeline.cpp | 298 | ShadowLitPipeline::CreateConstantBuffers |  |
| Source/Framework/3D/CPP/SkinnedAnimationPlayer.cpp | 200 | SkinnedAnimationPlayer::GetDurationSeconds |  |

### H2 Header内の関数に、制御構造または複数文がある（59件）

上位のファイル: `Source/Scene/Common/Weapon/H/WeaponInventory.h` 9件、`Source/Scene/Common/Enemy/H/EnemyManager.h` 8件、`Source/Scene/Common/Shop/H/ShopController.h` 7件、`Source/Framework/Etc/H/FrameMonitor.h` 6件、`Source/Scene/Common/Reward/H/RewardController.h` 6件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/DirectX/H/GraphicsSystem.h | 69 | ClearDepth |  |
| Source/Framework/DirectX/H/ViewportArea.h | 38 | Calculate |  |
| Source/Framework/Etc/H/FrameMonitor.h | 59 | Initialize |  |
| Source/Framework/Etc/H/FrameMonitor.h | 72 | BeginFrame |  |
| Source/Framework/Etc/H/FrameMonitor.h | 80 | EndPhase |  |
| Source/Framework/Etc/H/FrameMonitor.h | 87 | EndFrame |  |
| Source/Framework/Etc/H/FrameMonitor.h | 118 | UpdateTitle |  |
| Source/Framework/Etc/H/FrameMonitor.h | 132 | WriteSlowFrameLog |  |
| Source/Framework/Etc/H/InitCheck.h | 25 | Succeeded |  |
| Source/Framework/Input/H/InputSystem.h | 55 | GetCursorClientPosition |  |
| Source/Scene/Common/Combat/H/PlayerCombatController.h | 82 | SetFollowUpStrike |  |
| Source/Scene/Common/Enemy/H/EnemyManager.h | 37 | SpawnWave |  |

### T1 暫定のコメント（仮値など）（72件）

上位のファイル: `Source/Scene/Common/Enemy/H/EnemyAnimationTable.h` 14件、`Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp` 10件、`Source/Scene/Common/Reward/H/RewardController.h` 6件、`Source/Scene/GameScene/CPP/GameHudScreenEffect.cpp` 6件、`Source/Scene/Common/Camera/CPP/CameraFovController.cpp` 5件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/CPP/GameDebugController.cpp | 92 | F7が押された瞬間は、回避とジャスト回避の確認のため、一定時間後に当たる攻撃を予告する。敵の攻撃の実 |  |
| Source/Debug/CPP/GameDebugController.cpp | 95 | F8が押された瞬間は、回復アイテムを1個増やす。入手の実装までの暫定の操作。上限を超えない。 |  |
| Source/Framework/Etc/H/FrameMonitor.h | 40 | この値より低いFPSに相当する長いフレーム（1000 / この値 ミリ秒より長いフレーム）を、低FP |  |
| Source/Framework/Input/H/FpsCamera.h | 21 | 既定値は、D1より前の固定値（企画書で未確定の仮値）と同じ。 |  |
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 3 | 読込の工程の順次の実行、表示の進み具合の更新、確認待ちの完了判定、右下のバーと文字の描画を実装する。 |  |
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 15 | 読込の画面の画像・配置・動きの数値をまとめる。見た目を確認して調整する仮値。 |  |
| Source/Scene/Common/Camera/CPP/CameraFovController.cpp | 14 | 構えている時の垂直方向の視野角。単位は度。通常より狭くして、拡大して見える。企画書で未確定の仮値。 |  |
| Source/Scene/Common/Camera/CPP/CameraFovController.cpp | 16 | ダッシュ中の垂直方向の視野角。単位は度。通常より広くして、速さを出す。仮値。 |  |
| Source/Scene/Common/Camera/CPP/CameraFovController.cpp | 18 | スライディング中の垂直方向の視野角。単位は度。ダッシュよりさらに広くして、滑る速さと低さを出し、しゃ |  |
| Source/Scene/Common/Camera/CPP/CameraFovController.cpp | 20 | しゃがみ中の垂直方向の視野角。単位は度。通常より少し狭くして、慎重な状態を示し、スライディングとの違 |  |
| Source/Scene/Common/Camera/CPP/CameraFovController.cpp | 22 | 視野角が目標値へ近づく速さ。1秒あたりに差の何倍を縮めるかを表し、大きいほど速い。仮値。 |  |
| Source/Scene/Common/Camera/H/CameraFovController.h | 4 | 視野角の値を保持するだけで、投影行列の生成・Clip面の距離・描画は担当しない。数値は企画書で未確定 |  |

### T2 既存維持・互換性のための維持を書くコメント（57件）

上位のファイル: `Source/main.cpp` 7件、`Source/Framework/Etc/H/AppConfig.h` 5件、`Source/Framework/DirectX/CPP/RenderStateSet.cpp` 4件、`Source/Framework/DirectX/CPP/TextureLoader.cpp` 4件、`Source/Framework/2D/H/HudCanvas.h` 3件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/2D/CPP/HudRenderer.cpp | 57 | 照準・現在HPのAlpha0.95。既存外観を維持する。 |  |
| Source/Framework/2D/CPP/HudRenderer.cpp | 168 | RGB1の白に前景Alphaを適用する。線の交点で2Quadが重なる既存構成を維持する。 |  |
| Source/Framework/2D/CPP/HudTextRenderer.cpp | 64 | 回転0ラジアン・原点(0,0)の既存設定で描く。Font・Batchの所有はメンバーへ残し、文字列参 |  |
| Source/Framework/2D/H/HudCanvas.h | 16 | 公開名VIRTUAL_WIDTHは既存参照との互換性のため維持し、m_付き定数名への移行は今回行わな |  |
| Source/Framework/2D/H/HudCanvas.h | 18 | 基準高さ720。幅と合わせた基準比率は16:9。具体値の採用経緯は未確認のため既存設定を維持する。 |  |
| Source/Framework/2D/H/HudCanvas.h | 19 | 公開名VIRTUAL_HEIGHTも維持する。AppConfigの起動サイズと自動連動する定数ではな |  |
| Source/Framework/2D/H/HudRenderer.h | 19 | 固定の単位Quadを、矩形・色の定数転送で配置するHUD Renderer。公開名HudRender |  |
| Source/Framework/2D/H/HudTextRenderer.h | 21 | ImGuiに依存せず文字を描くRenderer。公開名HudTextRendererは既存参照との互 |  |
| Source/Framework/3D/CPP/BasicMeshRenderer.cpp | 162 | Vertex Bufferの指定。ByteWidthは配列の総バイト数。DEFAULT・頂点用途、C |  |
| Source/Framework/3D/CPP/ObjModelRenderer.cpp | 302 | 出力は呼出側が空にする前提。先頭でclearせず、既存データへの追記動作を維持する。 |  |
| Source/Framework/3D/CPP/ObjModelRenderer.cpp | 336 | Index Bufferの指定。unsigned intの要素幅とR32_UINTを対応させる。総バ |  |
| Source/Framework/3D/CPP/SkinnedModelLoader.cpp | 220 | 反転を含まなければ、既存の三角形の頂点順を維持する。 |  |

### T3 変更しない・追加しない旨の宣言のコメント（67件）

上位のファイル: `Source/Framework/3D/CPP/ObjModelRenderer.cpp` 7件、`Source/Framework/DirectX/CPP/GraphicsSystem.cpp` 5件、`Source/Framework/DirectX/CPP/ShaderBinaryLoader.cpp` 3件、`Source/Framework/DirectX/CPP/TextureLoader.cpp` 3件、`Source/Framework/2D/CPP/HudRenderer.cpp` 2件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/CPP/CollisionDebugDrawer.cpp | 80 | 色のまとまりを取得する。この後に別のまとまりを追加しないため、参照を使い続けてよい。 |  |
| Source/Debug/CPP/FreeCamera.cpp | 56 | Pitchだけを上下限へ収める。Yawの累積値や周期は変更しない。 |  |
| Source/Framework/2D/CPP/HudCanvas.cpp | 4 | 既存の定数、float変換、演算順を維持し、整数pixelへの丸めや範囲制限は追加しない。 |  |
| Source/Framework/2D/CPP/HudRenderer.cpp | 158 | Alpha<1ならBlend有効、それ以外は無効。Alpha0の省略や値のclamp、Depth/C |  |
| Source/Framework/2D/CPP/HudRenderer.cpp | 244 | VS・PSバイナリの読込失敗なら、falseを返す。読込済みCPU配列はローカルの寿命で解放する。例 |  |
| Source/Framework/2D/CPP/HudTextRenderer.cpp | 43 | Batchがあれば開始する。多重Beginや未初期化Fontを別途検査する処理は追加しない。 |  |
| Source/Framework/2D/CPP/HudTextRenderer.cpp | 85 | BatchがあればEndを渡す。未開始Endの抑止や例外捕捉は追加しない。 |  |
| Source/Framework/2D/H/HudSpriteRenderer.h | 4 | BasicColorのShader・定数Bufferは、BasicColorPipelineが所有す |  |
| Source/Framework/2D/H/HudTextRenderer.h | 47 | scale: Font元寸法に掛ける倍率。0以下なら(0,0)、既定は1。追加の有限性検証は行わない |  |
| Source/Framework/3D/CPP/BasicColorPipeline.cpp | 89 | 転置済みのLocal→World行列とRGBA色を、b1の配置へ保存する。色のclampやAlpha |  |
| Source/Framework/3D/CPP/BasicMeshRenderer.cpp | 4 | 原本の頂点・Index・UV・API設定と失敗経路を維持し、描画Stateの復元や新機能は追加しない |  |
| Source/Framework/3D/CPP/BasicMeshRenderer.cpp | 128 | Floor・Wall・Objectは画像を使い、Colorと未定義値は画像を使わない単色経路とする。 |  |

### T4 経緯・作成過程のコメント（183件）

上位のファイル: `Source/Scene/GameScene/H/GameHudScreenEffect.h` 10件、`Source/Framework/Input/H/InputSystem.h` 7件、`Source/Framework/Input/CPP/InputSystem.cpp` 6件、`Source/Scene/GameScene/CPP/GameHudScreenEffect.cpp` 6件、`Source/Framework/Etc/H/FrameMonitor.h` 5件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/CPP/CollisionDebugView.cpp | 47 | 線描画Rendererを初期化し、表示状態を既定へ戻す。 |  |
| Source/Debug/CPP/CollisionDebugView.cpp | 50 | 表示状態と蓄えた線を既定へ戻す。 |  |
| Source/Debug/CPP/CollisionDebugView.cpp | 143 | 壁面と同じ位置のAABBが深度比較でちらつかないよう、深度比較を切って描画し、描画後に既定へ戻す。 |  |
| Source/Debug/CPP/GameDebugController.cpp | 72 | 確認用の攻撃の判定と、直近の判定結果を、初期状態へ戻す。 |  |
| Source/Debug/CPP/GameDebugController.cpp | 89 | F6が押された瞬間は、プレイヤーのHPを満タンへ戻す。 |  |
| Source/Debug/H/CollisionDebugView.h | 25 | 線描画Rendererを初期化し、表示状態を非表示へ戻す。 |  |
| Source/Debug/H/CollisionDebugView.h | 47 | 表示中だけ、登録中のColliderと視線のRay・弾道を、深度比較なしで描画する。描画後は深度比較 |  |
| Source/Debug/H/GameDebugController.h | 58 | 確認用の攻撃の判定と、直近の判定結果を、初期状態へ戻す。参照先は変えない。 |  |
| Source/Debug/H/ShadowDepthViewer.h | 26 | 表示する位置と大きさ、深度を距離へ戻す範囲。Drawの引数の数を減らす。 |  |
| Source/Framework/2D/CPP/HudRenderer.cpp | 220 | メンバーの所有参照を解放し、描画数も初期状態へ戻す。 |  |
| Source/Framework/2D/CPP/HudRenderer.cpp | 233 | 全生成成功後のIndex数を残さず、0へ戻す。 |  |
| Source/Framework/2D/CPP/HudSpriteRenderer.cpp | 132 | Index数を0へ戻す。 |  |

### T5 工程名・タスクIDらしい記述のコメント（13件）

上位のファイル: `Source/Scene/Common/Stage/H/StageLayout.h` 2件、`Source/Scene/Common/Weapon/H/WeaponTable.h` 2件、`Source/Framework/2D/CPP/HudRenderer.cpp` 1件、`Source/Framework/3D/CPP/SkinnedModelLoader.cpp` 1件、`Source/Framework/3D/CPP/StaticModelLoader.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/2D/CPP/HudRenderer.cpp | 108 | 幅・高さが0以下なら描かない。HP0の現在値バーなどもこの条件で省略する。 |  |
| Source/Framework/3D/CPP/SkinnedModelLoader.cpp | 91 | ボーン名による共有を、H4a-2a-4適用前の実装へ戻す。 |  |
| Source/Framework/3D/CPP/StaticModelLoader.cpp | 7 | 理由は、SkinnedModelLoader.cppが500行の上限に近く、共通化のために、既存の読 |  |
| Source/Framework/DirectX/CPP/RenderStateSet.cpp | 138 | AlphaToCoverageなし、独立Blendなし。RT0のRGBはSrc*SrcAlpha + |  |
| Source/Framework/Input/H/FpsCamera.h | 21 | 既定値は、D1より前の固定値（企画書で未確定の仮値）と同じ。 |  |
| Source/Scene/Common/Combat/H/FlinchJudge.h | 15 | 「ダメージ ÷ 敵の最大HP」に掛ける倍率。確率の基本の値になる。接近型（最大HP100）に、1発1 |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 43 | モデル空間での、モデルの正面の向きのZ成分。モデルは-Zを向く（H8dの実測）。足が体に対して後ろへ |  |
| Source/Scene/Common/Enemy/H/EnemyAnimationTable.h | 47 | 死亡の動きが終わった後に、倒れたままの最後のポーズを見せ続ける時間。単位は秒。過ぎたら、描画をやめる |  |
| Source/Scene/Common/Stage/CPP/StageField.cpp | 88 | 床は、白色・UV10倍のFloor Textureで描く。壁は、不透明な白（Texture本来の色を |  |
| Source/Scene/Common/Stage/H/StageLayout.h | 4 | 以前のStageFieldが持っていた配置・倍率・色・描画順を、値を変えずに表へ移したもの。壁のUV |  |
| Source/Scene/Common/Stage/H/StageLayout.h | 26 | 床: 中心(0,-0.6,8)、X・Zとも20の広さでY方向の厚みは0.2。Floor画像をUV10 |  |
| Source/Scene/Common/Weapon/H/WeaponTable.h | 71 | 反動の体感を調整する値を、ここへ集める。基準の値は、D1より前の固定値（1.0が基準）。武器の追加や |  |

### T6 将来の予定のコメント（6件）

上位のファイル: `Source/Framework/3D/CPP/ShadowModel.cpp` 1件、`Source/Framework/3D/CPP/StaticModelLoader.cpp` 1件、`Source/Framework/3D/H/StaticMeshData.h` 1件、`Source/Framework/Etc/H/AppConfig.h` 1件、`Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/3D/CPP/ShadowModel.cpp | 129 | 自発光色は、画像を持たない材質だけ使う。画像つきの材質（ライトなど）の自発光は、発光の画像を扱う工程 |  |
| Source/Framework/3D/CPP/StaticModelLoader.cpp | 7 | 理由は、SkinnedModelLoader.cppが500行の上限に近く、共通化のために、既存の読 |  |
| Source/Framework/3D/H/StaticMeshData.h | 4 | 値を持つだけで、生成・読込・GPU Buffer・描画は担当しない。PrimitiveMeshFac |  |
| Source/Framework/Etc/H/AppConfig.h | 11 | 今回は改名せず、namespaceのアッパースネークケース化と定数のns_追加は参照更新を伴う別工程 |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 15 | プレイヤーに発覚する距離。単位はワールド距離単位。この距離の内にいる間は、移動の動きを再生する。現在 |  |
| Source/Scene/GameScene/H/GameScene.h | 4 | 初期化・更新・描画・終了の中身は、GameSessionが担当する。読込画面の部品は、Loading |  |

### T7 13.10の範囲外で、例外を主張するコメント（11件）

上位のファイル: `Source/Debug/CPP/GameDebugController.cpp` 1件、`Source/Debug/CPP/GameDebugUi.cpp` 1件、`Source/Debug/H/GameDebugUi.h` 1件、`Source/Framework/3D/CPP/StaticModelLoader.cpp` 1件、`Source/main.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/CPP/GameDebugController.cpp | 31 | 13.8の例外：参照先の検査と登録の並びは、PlayerCombatController::Init |  |
| Source/Debug/CPP/GameDebugUi.cpp | 9 | 3つの関数は、列挙型の値ごとにcaseで名前を返す同じ形になり、重複として検出されるが、例外とする（ |  |
| Source/Debug/H/GameDebugUi.h | 15 | 13.3の例外：デバッグ表示の値を運ぶだけの構造体で、振る舞いを持たない。メンバーは28個で15個を |  |
| Source/Framework/3D/CPP/StaticModelLoader.cpp | 6 | 画像のファイルを探す補助関数は、SkinnedModelLoader.cppと同じ作りになり、重複と |  |
| Source/main.cpp | 101 | 13.1の例外：COM・Class登録・Window生成・Graphics・Audio・ImGuiの |  |
| Source/Scene/Common/Combat/CPP/PlayerCombatController.cpp | 27 | 13.8の例外：参照先の検査と登録の並びは、GameDebugController::Initial |  |
| Source/Scene/GameScene/H/GameScene.h | 23 | IScene実装の骨組み（4つの前方宣言・同じ4つの参照を受ける生成関数・5つのoverride宣言 |  |
| Source/Scene/ResultScene/CPP/ResultScene.cpp | 10 | 重複の例外（規約02の13.8）: このファイルとTitleScene・ResultSceneのもう |  |
| Source/Scene/ResultScene/H/ResultScene.h | 16 | IScene実装の骨組み（4つの前方宣言・同じ4つの参照を受ける生成関数・5つのoverride宣言 |  |
| Source/Scene/TitleScene/CPP/TitleScene.cpp | 13 | 重複の例外（規約02の13.8）: このファイルとTitleScene・ResultSceneのもう |  |
| Source/Scene/TitleScene/H/TitleScene.h | 16 | IScene実装の骨組み（4つの前方宣言・同じ4つの参照を受ける生成関数・5つのoverride宣言 |  |

### T8 別プロジェクトの具体物・メートルの断定のコメント（8件）

上位のファイル: `Source/Debug/H/FreeCamera.h` 2件、`Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp` 2件、`Source/Framework/3D/H/ShadowModel.h` 1件、`Source/Framework/3D/H/StaticModelData.h` 1件、`Source/Framework/DirectX/H/ShadowConstants.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/H/FreeCamera.h | 4 | 影のジオラマや、GunfireLikeのデバッグ表示で、ゲームの操作とは独立して視点を動かすために使 |  |
| Source/Debug/H/FreeCamera.h | 61 | 通常の移動速度。単位は、1秒あたりのワールド距離。ワールド距離を、根拠なくメートルとは呼ばない。 |  |
| Source/Framework/3D/H/ShadowModel.h | 59 | モデルの空間での、最も高い（Yが最大の）頂点の位置を返す。デスクライトの頭の位置を推定する起点に使う |  |
| Source/Framework/3D/H/StaticModelData.h | 3 | 影のジオラマで使う、静的モデル（ボーンを持たないモデル）の、CPU側のデータを定義する。 |  |
| Source/Framework/DirectX/H/ShadowConstants.h | 17 | 1つの場面で、同時に扱える影付きの光の最大数。デスクライト1灯とモニター2灯と、部屋の光1灯の、計4 |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 24 | 倍率0.01は、Mixamoのセンチメートルを、メートルへ直し、高さ約2.0にする。足元の補正-1. |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 51 | 左足の、腰から見た、モデルの正面方向の位置。単位はモデルの空間の単位（センチメートル）。 |  |
| Source/Scene/Common/Enemy/H/EnemyModelLibrary.h | 65 | モデルの空間（Mixamoはセンチメートル）から、ワールドへの倍率。0.01で、1センチメートルが0 |  |

### N1 列挙型名が、アッパースネークケースでない（4件）

上位のファイル: `Source/Framework/Etc/H/Logger.h` 2件、`Source/Framework/3D/H/BasicMeshRenderer.h` 1件、`Source/Framework/DirectX/H/RenderStateSet.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/3D/H/BasicMeshRenderer.h | 26 | TextureType |  |
| Source/Framework/DirectX/H/RenderStateSet.h | 19 | e_RenderPass |  |
| Source/Framework/Etc/H/Logger.h | 12 | e_LogLevel |  |
| Source/Framework/Etc/H/Logger.h | 20 | e_LogCategory |  |

### N2 列挙子が、e_ + アッパースネークケースでない（4件）

上位のファイル: `Source/Framework/3D/H/BasicMeshRenderer.h` 4件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/3D/H/BasicMeshRenderer.h | 26 | Floor | TextureType |
| Source/Framework/3D/H/BasicMeshRenderer.h | 26 | Wall | TextureType |
| Source/Framework/3D/H/BasicMeshRenderer.h | 26 | Object | TextureType |
| Source/Framework/3D/H/BasicMeshRenderer.h | 26 | Color | TextureType |

### N4 メンバー変数・フィールドの名前が、規約と合わない（6件）

上位のファイル: `Source/Framework/2D/H/HudCanvas.h` 2件、`Source/Framework/Audio/H/AudioSystem.h` 2件、`Source/Scene/Common/Enemy/H/EnemyModelLibrary.h` 1件、`Source/Scene/Common/Object/H/ModelRegistry.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/2D/H/HudCanvas.h | 17 | VIRTUAL_WIDTH | HudCanvas |
| Source/Framework/2D/H/HudCanvas.h | 20 | VIRTUAL_HEIGHT | HudCanvas |
| Source/Framework/Audio/H/AudioSystem.h | 23 | operator | AudioSystem |
| Source/Framework/Audio/H/AudioSystem.h | 27 | operator | AudioSystem |
| Source/Scene/Common/Enemy/H/EnemyModelLibrary.h | 106 | operator | EnemyModelLibrary |
| Source/Scene/Common/Object/H/ModelRegistry.h | 29 | operator | ModelRegistry |

### N5 関数・メソッド名が、アッパーキャメルケースでない（2件）

上位のファイル: `Source/Framework/2D/H/HudRenderer.h` 1件、`Source/Framework/DirectX/H/ConstantBuffer.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/2D/H/HudRenderer.h | 84 | static_assert |  |
| Source/Framework/DirectX/H/ConstantBuffer.h | 23 | static_assert |  |

### N6 名前付きnamespaceが、アッパースネークケースでない（1件）

上位のファイル: `Source/Framework/Etc/H/AppConfig.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/Etc/H/AppConfig.h | 13 | Config |  |

### N7 namespace内の定数に、ns_ がない（または形が違う）（5件）

上位のファイル: `Source/Framework/Etc/H/AppConfig.h` 5件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/Etc/H/AppConfig.h | 17 | WINDOW_WIDTH | Config |
| Source/Framework/Etc/H/AppConfig.h | 20 | WINDOW_HEIGHT | Config |
| Source/Framework/Etc/H/AppConfig.h | 23 | WINDOW_CLASS_NAME | Config |
| Source/Framework/Etc/H/AppConfig.h | 25 | WINDOW_TITLE | Config |
| Source/Framework/Etc/H/AppConfig.h | 32 | MAX_DELTA_TIME | Config |

### N8 略語が、大文字で維持されていない（77件）

上位のファイル: `Source/Framework/Audio/CPP/AudioSystem.cpp` 6件、`Source/Framework/Audio/H/AudioSystem.h` 6件、`Source/Framework/Collision/CPP/CollisionMath.cpp` 4件、`Source/Scene/GameScene/H/GameHud.h` 4件、`Source/Scene/Common/Camera/H/CameraFovController.h` 3件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/CPP/CollisionDebugDrawer.cpp | 113 | aabb | CollisionDebugDrawer::AddAABB |
| Source/Debug/CPP/GameDebugController.cpp | 129 | DrawUi |  |
| Source/Debug/H/GameDebugController.h | 76 | DrawUi |  |
| Source/Debug/H/GameDebugUi.h | 91 | GameDebugUi |  |
| Source/Framework/2D/CPP/HudCanvas.cpp | 12 | HudCanvas |  |
| Source/Framework/2D/H/HudCanvas.h | 12 | HudCanvas |  |
| Source/Framework/2D/H/HudRenderer.h | 21 | HudRenderer |  |
| Source/Framework/2D/H/HudSpriteRenderer.h | 40 | HudSpriteRenderer |  |
| Source/Framework/2D/H/HudTextRenderer.h | 23 | HudTextRenderer |  |
| Source/Framework/3D/CPP/PrimitiveMeshFactory.cpp | 33 | uvScale |  |
| Source/Framework/3D/CPP/PrimitiveMeshFactory.cpp | 207 | uvRepeat | PrimitiveMeshFactory::CreatePlane |
| Source/Framework/3D/H/BasicColorPipeline.h | 31 | uvTiling |  |

### U1 使用箇所のない可能性（要確認。全検索で確かめる）（69件）

上位のファイル: `Source/Framework/Audio/CPP/AudioSystem.cpp` 9件、`Source/Framework/3D/H/ShadowModel.h` 4件、`Source/Debug/H/ShadowDepthViewer.h` 3件、`Source/Framework/DirectX/H/ShadowLight.h` 3件、`Source/Framework/Etc/H/GameObject.h` 3件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/H/FreeCamera.h | 16 | FreeCamera | 他のファイルに、名前の出現がない |
| Source/Debug/H/ShadowDepthViewer.h | 17 | DEPTH_VIEW_CONSTANTS | 他のファイルに、名前の出現がない |
| Source/Debug/H/ShadowDepthViewer.h | 28 | DEPTH_VIEW_PARAMS | 他のファイルに、名前の出現がない |
| Source/Debug/H/ShadowDepthViewer.h | 43 | ShadowDepthViewer | 他のファイルに、名前の出現がない |
| Source/Framework/2D/H/HudRenderer.h | 21 | HudRenderer | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/PrimitiveMeshFactory.h | 13 | PrimitiveMeshFactory | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/ShadowLitPipeline.h | 23 | SHADOW_MATERIAL_CONSTANTS | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/ShadowModel.h | 23 | ShadowModel | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/SkinnedAnimationPlayer.h | 26 | ANIMATION_NODE_POSE | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/SkinnedModelRenderer.h | 27 | BONE_CONSTANTS | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/StaticModelLoader.h | 15 | StaticModelLoader | 他のファイルに、名前の出現がない |
| Source/Framework/DirectX/H/GraphicsConstants.h | 67 | POST_PROCESS_CONSTANTS | 他のファイルに、名前の出現がない |

### D1 依存の向きが逆（下位から上位へのinclude）（6件）

上位のファイル: `Source/Scene/GameScene/CPP/GameScene.cpp` 2件、`Source/Scene/Common/Core/CPP/SceneManager.cpp` 1件、`Source/Scene/Common/UI/CPP/ButtonMenuView.cpp` 1件、`Source/Scene/ResultScene/CPP/ResultScene.cpp` 1件、`Source/Scene/TitleScene/CPP/TitleScene.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/Core/CPP/SceneManager.cpp | 16 | Scene/TitleScene/H/TitleScene.h | Scene/Common→Scene/TitleScene |
| Source/Scene/Common/UI/CPP/ButtonMenuView.cpp | 23 | Scene/GameScene/H/GameInputHelper.h | Scene/Common→Scene/GameScene |
| Source/Scene/GameScene/CPP/GameScene.cpp | 14 | Scene/ResultScene/H/ResultScene.h | Scene/GameScene→Scene/ResultScene |
| Source/Scene/GameScene/CPP/GameScene.cpp | 15 | Scene/TitleScene/H/TitleScene.h | Scene/GameScene→Scene/TitleScene |
| Source/Scene/ResultScene/CPP/ResultScene.cpp | 8 | Scene/TitleScene/H/TitleScene.h | Scene/ResultScene→Scene/TitleScene |
| Source/Scene/TitleScene/CPP/TitleScene.cpp | 11 | Scene/GameScene/H/GameScene.h | Scene/TitleScene→Scene/GameScene |

### D2 Scene/Commonから、Debugへの依存（1件）

上位のファイル: `Source/Scene/Common/Weapon/CPP/ShotController.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/Weapon/CPP/ShotController.cpp | 9 | Debug/H/CollisionDebugView.h | Scene/Common→Debug |

## 11. 規約チェックの限界

- 字句解析による簡易的な検査。マクロ・特殊な書き方・テンプレートでは、取り違えることがある。
- B1: 本体が1文（`;` が1つで、波括弧を含まない）で、1行（180文字）に収まり、elseを伴わない if・for・while を検出する。条件が複数行の場合は、対象外。
- C1・C2: 直前の空でない行が、コメントだけの行かを見る。行末のコメントは、直前のコメントに数えない（規約02の9節の「直前」）。同じ処理を共有する連続したcaseは、1つの説明で足りる。
- I1〜I4: 対応Header・Windows・C++標準・外部・Debug・Framework・Sceneの順位で比べる。`<名前>` で `.` を含まないものを標準、含むものを外部（Windows Headerの一覧を除く）と判断する。外部ライブラリの用途コメントは、検査しない。
- H1: cppの、`クラス::関数` の形で、本体が `return …;` または `代入;` の1文のものを挙げる（目安）。H2: Headerのクラス内の関数のうち、制御構造・2文以上のものを挙げる。テンプレートを含むHeaderは、除く。
- T1〜T8: コメントの本文の、語句の一致。誤検出を含む（例: 「変更しない」が、動作の契約の説明である場合）。T7は、13.10の範囲にあるファイルで、本文に13.10がある場合は、除く。T5は、1〜2文字の英大文字と数字の語（F+数字を除く）を挙げるため、略語を含むことがある。
- N1〜N9: 宣言された名前だけを検査する（型・列挙子・メンバー・関数・namespace・namespace内の定数・関数の引数）。ローカル変数は、対象外。クラスの定数メンバーは、`constexpr`、または `static` かつ `const` のものを、定数と見なす。外部ライブラリの識別子は、宣言の位置が、自作のファイルのものだけを検査する。
- U1: 全ファイルの識別子の出現数による。同じ名前の別の関数・変数があると、使用箇所を見逃す。名前が、コメントや文字列の中だけにある場合は、数えない。仮想関数のoverrideの呼出しは、基底クラスの宣言の出現で、使われているものと見なされる。結果は、全検索で確かめる。
- D1・D2: `Framework`→`Debug`・`Scene` と、`Scene/<名前>` どうし（`Scene/Common` への依存を除く）を、D1（error）、`Scene/Common`→`Debug` を、D2（info）とする。層の判断は、includeの文字列による。
