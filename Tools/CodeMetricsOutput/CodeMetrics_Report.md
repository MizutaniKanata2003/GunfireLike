# コード指標レポート（I1。M19で、例外の自動分類を追加。M22で、規約チェックを追加）

対象: ファイル 224 個、関数 944 個、クラス・構造体 223 個

例外のパス（規約02の13.10）: `Source/main.cpp`、`Source/Debug/`

## 1. 基準を超えた件数

| 項目 | 基準 | 解消が必要 | 例外（パスで分類） |
|---|---|---|---|
| 関数の本体の行数 | 50行 | 0 | 1 |
| ネストの深さ | 3段 | 0 | 0 |
| 関数の引数の数 | 4個 | 0 | 0 |
| クラスの行数・メンバー数 | 400行・15個 | 0 | 1 |
| ファイルの物理行数 | 500行 | 0 | 0 |
| 重複（同じ並び） | 10行以上 | 0 | 1 |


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

（なし）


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
| 関数の行数 | Source/main.cpp | WinMain | 100行 |
| クラス・構造体 | Source/Debug/H/GameDebugUi.h | GAME_DEBUG_INFO | 26行・26個 |
| 重複 | Source/Debug/CPP/GameDebugUi.cpp:18<br>Source/Debug/CPP/GameDebugUi.cpp:54<br>Source/Debug/CPP/GameDebugUi.cpp:82 |  | 10行 |


## 10. 規約チェック（形式・コメント・命名・include・依存）

対象ファイル 224 個。全件は `rules.csv`。重要度: error＝規約の明文の検出、warn＝目安（要確認）、info＝判断の材料。
「新規」は、`--baseline` で渡した以前の `rules.csv` にない件数（基準なしは「-」）。

| 規則 | 重要度 | 内容 | 根拠 | 件数 | 新規 |
|---|---|---|---|---|---|
| F1 | error | タブ文字がある | 規約02の2節 | 0 | - |
| F2 | error | 1行が180文字を超える | 規約02の2節 | 1 | - |
| F3 | error | 関数の中に、連続した空行（2行以上）がある | 規約02の7節 | 0 | - |
| B1 | error | 本体が1文で1行に収まる条件・繰り返しに、{}を付けている | 規約02の4節 | 48 | - |
| C1 | error | 条件・繰り返しの直前に、コメントがない | 規約02の9節 | 112 | - |
| C2 | warn | case・defaultの直前に、コメントがない | 規約02の9節 | 8 | - |
| I1 | error | includeの並びが、規約の順でない | 規約02の3節 | 3 | - |
| I2 | error | includeグループの見出しコメントがない | 規約02の3節 | 0 | - |
| I3 | error | C++標準・Windows Headerの、用途コメントがない | 規約02の3節・9節 | 3 | - |
| I4 | warn | 対応Header以外の、相対パスのinclude | 規約02の3節 | 1 | - |
| H1 | warn | Getter・Setterに近い1文の関数を、cppに定義している | 規約02の8節 | 7 | - |
| H2 | warn | Header内の関数に、制御構造または複数文がある | 規約02の8節 | 49 | - |
| T1 | error | 暫定のコメント（仮値・調整する値・調整対象など） | 規約02の9節（2026-12-04に検査語を拡張） | 66 | - |
| T2 | error | 既存維持・互換性のための維持を書くコメント | 規約02の9節（2026-12-03） | 7 | - |
| T3 | warn | 今回は行わない・新しい処理は追加しない旨の宣言のコメント | 規約02の9節（2026-12-03） | 2 | - |
| T4 | error | 経緯・作成過程のコメント | 規約02の9節（2026-12-03） | 3 | - |
| T5 | warn | 工程名・タスクIDらしい記述のコメント | 規約02の9節（2026-12-03） | 4 | - |
| T6 | warn | 将来の予定のコメント | 規約02の9節（2026-12-03） | 1 | - |
| T7 | error | 13.10の範囲外で、例外を主張するコメント | 規約02の13.10 | 0 | - |
| T8 | warn | 別プロジェクトの具体物・メートルの断定のコメント | 規約02の9節 | 3 | - |
| N1 | error | 列挙型名が、アッパースネークケースでない | 規約03の2節 | 0 | - |
| N2 | error | 列挙子が、e_ + アッパースネークケースでない | 規約03の2節 | 0 | - |
| N3 | error | 構造体名がアッパースネークケースでない／クラス名がアッパーキャメルケースでない | 規約03の2節 | 0 | - |
| N4 | error | メンバー変数・フィールドの名前が、規約と合わない | 規約03の2節 | 0 | - |
| N5 | error | 関数・メソッド名が、アッパーキャメルケースでない | 規約03の2節 | 0 | - |
| N6 | error | 名前付きnamespaceが、アッパースネークケースでない | 規約03の2節 | 0 | - |
| N7 | error | namespace内の定数に、ns_ がない（または形が違う） | 規約03の2節 | 0 | - |
| N8 | warn | 略語（規約03の3節の一覧）が、大文字で維持されていない | 規約03の3節 | 10 | - |
| N9 | warn | 関数の引数名が、ローワーキャメルケースでない | 規約03の2節 | 0 | - |
| U1 | warn | 使用箇所のない可能性（要確認。全検索で確かめる） | 規約02の13.4 | 68 | - |
| D1 | error | 依存の向きが逆（下位から上位へのinclude。Sceneの遷移先のincludeを除く） | 06の依存関係 | 1 | - |
| D2 | info | Scene配下から、Debugへの依存（`#ifdef _DEBUG` の外） | 規約02の10節 | 0 | - |

### F2 1行が180文字を超える（1件）

上位のファイル: `Source/Framework/3D/CPP/SkinnedAnimationPlayer.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/3D/CPP/SkinnedAnimationPlayer.cpp | 128 | [&channel_index_by_node](const SKINNED_BONE& bone){ return c | 200文字 |

### B1 本体が1文で1行に収まる条件・繰り返しに、{}を付けている（48件）

上位のファイル: `Source/Scene/GameScene/CPP/GameHudShop.cpp` 6件、`Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp` 5件、`Source/Scene/Common/Enemy/H/EnemyManager.h` 5件、`Source/Scene/Common/Shop/H/ShopController.h` 5件、`Source/Scene/Common/Reward/H/RewardController.h` 4件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/CPP/CollisionDebugDrawer.cpp | 194 | for(LINE_BATCH& batch : m_batches){ |  |
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 101 | for(const LOADING_STEP& step : m_steps){ |  |
| Source/Scene/Common/Enemy/CPP/EnemyCorpseFader.cpp | 66 | for(const CORPSE& corpse : m_corpses){ |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 112 | for(const bool has_clip : assets.hasClip){ |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 172 | for(int offset = -ns_SMOOTH_HALF_WIDTH; offset <= ns_SMOOTH_ |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 193 | for(float& speed : speeds){ |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 199 | for(std::size_t index = 0; index < speeds.size(); ++index){ |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 235 | for(SkinnedAnimationPlayer& player : assets.players){ |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 173 | if(next_clip != m_clip \|\| (is_telegraph_start && next_clip = |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 314 | if(m_blend.elapsedSeconds >= m_blend.durationSeconds){ |  |
| Source/Scene/Common/Enemy/CPP/EnemyProjectile.cpp | 82 | if(AdvanceProjectile(projectile,input,collisionWorld,results |  |
| Source/Scene/Common/Enemy/H/EnemyManager.h | 72 | for(Enemy& enemy : m_enemies){ |  |

### C1 条件・繰り返しの直前に、コメントがない（112件）

上位のファイル: `Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp` 23件、`Source/Scene/Common/Shop/H/ShopController.h` 22件、`Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp` 19件、`Source/Scene/Common/Weapon/H/WeaponInventory.h` 10件、`Source/Scene/Common/Enemy/CPP/EnemyCorpseFader.cpp` 9件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/2D/CPP/HudRenderer.cpp | 246 | if(!ShaderBinaryLoader::Load(ns_HUD_PIXEL_SHADER_PATH,pixel_ |  |
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 101 | for(const LOADING_STEP& step : m_steps){ |  |
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 119 | if(m_state == LOADING_STATE::e_LOADING){ |  |
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 122 | else if(m_state == LOADING_STATE::e_READY){ |  |
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 132 | if(!is_visible)return; |  |
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 174 | if(m_hasDrawnSinceStep)RunNextStep(); |  |
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 193 | if(isConfirmPressed \|\| is_auto_proceed)m_state = LOADING_STA |  |
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 205 | if(!is_succeeded){ |  |
| Source/Scene/Common/Core/CPP/SceneManager.cpp | 114 | if(!is_next_scene_initialized){ |  |
| Source/Scene/Common/Enemy/CPP/EnemyCorpseFader.cpp | 14 | if(corpse.isActive)continue; |  |
| Source/Scene/Common/Enemy/CPP/EnemyCorpseFader.cpp | 27 | for(CORPSE& corpse : m_corpses){ |  |
| Source/Scene/Common/Enemy/CPP/EnemyCorpseFader.cpp | 39 | for(CORPSE& corpse : m_corpses){ |  |

### C2 case・defaultの直前に、コメントがない（8件）

上位のファイル: `Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp` 4件、`Source/Scene/GameScene/CPP/GameHudShop.cpp` 3件、`Source/Scene/GameScene/CPP/ShopFlow.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 70 | case ENEMY_CLIP::e_WALK: |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 73 | case ENEMY_CLIP::e_HIT: |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 76 | case ENEMY_CLIP::e_DOWN: |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 79 | case ENEMY_CLIP::e_GET_UP: |  |
| Source/Scene/GameScene/CPP/GameHudShop.cpp | 64 | case SHOP_ROW_STATE::e_AVAILABLE: return L" " + std::to_wstr |  |
| Source/Scene/GameScene/CPP/GameHudShop.cpp | 84 | case SHOP_AMMO_STATE::e_AVAILABLE: return L" " + std::to_wst |  |
| Source/Scene/GameScene/CPP/GameHudShop.cpp | 102 | case SHOP_UPGRADE_STATE::e_AVAILABLE: return L" " + std::to_ |  |
| Source/Scene/GameScene/CPP/ShopFlow.cpp | 71 | case SHOP_UPDATE_RESULT::e_PURCHASE_REQUESTED: ApplyPurchase |  |

### I1 includeの並びが、規約の順でない（3件）

上位のファイル: `Source/Framework/3D/CPP/AssimpModelSupport.cpp` 1件、`Source/Framework/3D/CPP/StaticModelLoader.cpp` 1件、`Source/Framework/Etc/CPP/Logger.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/3D/CPP/AssimpModelSupport.cpp | 10 | windows.h | 順位2が、順位3の後にある |
| Source/Framework/3D/CPP/StaticModelLoader.cpp | 14 | windows.h | 順位2が、順位3の後にある |
| Source/Framework/Etc/CPP/Logger.cpp | 9 | string | 順位3が、順位4の後にある |

### I3 C++標準・Windows Headerの、用途コメントがない（3件）

上位のファイル: `Source/Scene/Common/Core/CPP/SceneManager.cpp` 2件、`Source/Scene/Common/Core/H/SceneManager.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/Core/CPP/SceneManager.cpp | 6 | memory |  |
| Source/Scene/Common/Core/CPP/SceneManager.cpp | 7 | utility |  |
| Source/Scene/Common/Core/H/SceneManager.h | 7 | memory |  |

### I4 対応Header以外の、相対パスのinclude（1件）

上位のファイル: `Source/Scene/Common/Core/H/SceneManager.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/Core/H/SceneManager.h | 13 | IScene.h |  |

### H1 Getter・Setterに近い1文の関数を、cppに定義している（7件）

上位のファイル: `Source/Scene/Common/Stage/CPP/RoomController.cpp` 3件、`Source/Scene/Common/Camera/CPP/CameraFovController.cpp` 1件、`Source/Scene/Common/Stage/CPP/StageController.cpp` 1件、`Source/Scene/ResultScene/CPP/ResultScene.cpp` 1件、`Source/Scene/TitleScene/CPP/TitleScene.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/Camera/CPP/CameraFovController.cpp | 29 | CameraFOVController::Reset |  |
| Source/Scene/Common/Stage/CPP/RoomController.cpp | 63 | RoomController::GetRoomNumber |  |
| Source/Scene/Common/Stage/CPP/RoomController.cpp | 69 | RoomController::GetWaveNumber |  |
| Source/Scene/Common/Stage/CPP/RoomController.cpp | 75 | RoomController::GetPhase |  |
| Source/Scene/Common/Stage/CPP/StageController.cpp | 69 | StageController::RecordSpawnResult |  |
| Source/Scene/ResultScene/CPP/ResultScene.cpp | 23 | ResultScene::GetMenuConfig |  |
| Source/Scene/TitleScene/CPP/TitleScene.cpp | 22 | TitleScene::GetMenuConfig |  |

### H2 Header内の関数に、制御構造または複数文がある（49件）

上位のファイル: `Source/Scene/Common/Weapon/H/WeaponInventory.h` 9件、`Source/Scene/Common/Enemy/H/EnemyManager.h` 8件、`Source/Scene/Common/Shop/H/ShopController.h` 7件、`Source/Scene/Common/Reward/H/RewardController.h` 6件、`Source/Scene/Common/Player/H/HealItems.h` 4件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/Combat/H/PlayerCombatController.h | 82 | SetFollowUpStrike |  |
| Source/Scene/Common/Enemy/H/EnemyManager.h | 37 | SpawnWave |  |
| Source/Scene/Common/Enemy/H/EnemyManager.h | 70 | Clear |  |
| Source/Scene/Common/Enemy/H/EnemyManager.h | 80 | Update |  |
| Source/Scene/Common/Enemy/H/EnemyManager.h | 91 | SeparateEnemies |  |
| Source/Scene/Common/Enemy/H/EnemyManager.h | 112 | FindMeleeTarget |  |
| Source/Scene/Common/Enemy/H/EnemyManager.h | 139 | HasLivingEnemies |  |
| Source/Scene/Common/Enemy/H/EnemyManager.h | 166 | FindLivingEnemy |  |
| Source/Scene/Common/Enemy/H/EnemyManager.h | 182 | SeparatePair |  |
| Source/Scene/Common/Player/H/HealItems.h | 15 | Initialize |  |
| Source/Scene/Common/Player/H/HealItems.h | 25 | Update |  |
| Source/Scene/Common/Player/H/HealItems.h | 39 | TryUse |  |

### T1 暫定のコメント（仮値・調整する値・調整対象など）（66件）

上位のファイル: `Source/Scene/Common/Enemy/H/EnemyAnimationTable.h` 14件、`Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp` 10件、`Source/Scene/Common/Reward/H/RewardController.h` 7件、`Source/Scene/GameScene/CPP/GameHudScreenEffect.cpp` 6件、`Source/Scene/Common/Camera/CPP/CameraFovController.cpp` 5件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 3 | 読込の工程の順次の実行、表示の進み具合の更新、確認待ちの完了判定、右下のバーと文字の描画を実装する。 |  |
| Source/Framework/SceneParts/CPP/LoadingScreen.cpp | 15 | 読込の画面の画像・配置・動きの数値をまとめる。見た目を確認して調整する仮値。 |  |
| Source/Scene/Common/Camera/CPP/CameraFovController.cpp | 14 | 構えている時の垂直方向の視野角。単位は度。通常より狭くして、拡大して見える。企画書で未確定の仮値。 |  |
| Source/Scene/Common/Camera/CPP/CameraFovController.cpp | 16 | ダッシュ中の垂直方向の視野角。単位は度。通常より広くして、速さを出す。仮値。 |  |
| Source/Scene/Common/Camera/CPP/CameraFovController.cpp | 18 | スライディング中の垂直方向の視野角。単位は度。ダッシュよりさらに広くして、滑る速さと低さを出し、しゃ |  |
| Source/Scene/Common/Camera/CPP/CameraFovController.cpp | 20 | しゃがみ中の垂直方向の視野角。単位は度。通常より少し狭くして、慎重な状態を示し、スライディングとの違 |  |
| Source/Scene/Common/Camera/CPP/CameraFovController.cpp | 22 | 視野角が目標値へ近づく速さ。1秒あたりに差の何倍を縮めるかを表し、大きいほど速い。仮値。 |  |
| Source/Scene/Common/Camera/H/CameraFovController.h | 4 | 視野角の値を保持するだけで、投影行列の生成・Clip面の距離・描画は担当しない。数値は企画書で未確定 |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 23 | 見た目ごとの読込元と補正値。添字は、ENEMY_APPEARANCEの値。数値は、見た目を確認して、 |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 45 | 速度の表を滑らかにする、移動平均の、片側の幅（サンプル数）。足を持ち替える瞬間の、速度の飛びをならす |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 3 | 敵1体のモデルの動きの選択（発覚しているかによる、待機と移動の切替を含む）・時刻の進行・動きの切替の |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 11 | 動きの切替と、発覚、移動速度、死亡時の高さの補正と、死体のフェードの数値をまとめる。見た目を確認して |  |

### T2 既存維持・互換性のための維持を書くコメント（7件）

上位のファイル: `Source/Framework/2D/CPP/HudRenderer.cpp` 2件、`Source/Framework/2D/H/HudRenderer.h` 1件、`Source/Framework/SceneParts/CPP/FadeOverlay.cpp` 1件、`Source/Scene/Common/Core/CPP/SceneManager.cpp` 1件、`Source/Scene/Common/Core/H/SceneManager.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/2D/CPP/HudRenderer.cpp | 57 | 照準・現在HPのAlpha0.95。既存外観を維持する。 |  |
| Source/Framework/2D/CPP/HudRenderer.cpp | 168 | RGB1の白に前景Alphaを適用する。線の交点で2Quadが重なる既存構成を維持する。 |  |
| Source/Framework/2D/H/HudRenderer.h | 19 | 固定の単位Quadを、矩形・色の定数転送で配置するHUD Renderer。公開名HudRender |  |
| Source/Framework/SceneParts/CPP/FadeOverlay.cpp | 4 | 既存の数値・計算式を維持し、Scene切替や入力制御は追加しない。 |  |
| Source/Scene/Common/Core/CPP/SceneManager.cpp | 70 | 現在Sceneとフェードを既存順序で描画する。 |  |
| Source/Scene/Common/Core/H/SceneManager.h | 36 | Scene更新、遷移開始、フェード更新、黒画面での切替を既存順序で行う。 |  |
| Source/Scene/Common/UI/CPP/ButtonMenuView.cpp | 111 | 呼出前のPassへ戻す方式には変えず、既存どおりOPAQUEを明示的に設定する。 |  |

### T3 今回は行わない・新しい処理は追加しない旨の宣言のコメント（2件）

上位のファイル: `Source/Framework/SceneParts/CPP/FadeOverlay.cpp` 1件、`Source/Framework/SceneParts/H/FadeOverlay.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/SceneParts/CPP/FadeOverlay.cpp | 94 | 比率0で透明、1で黒となる線形の変化。イージング等の新しい式は追加しない。 |  |
| Source/Framework/SceneParts/H/FadeOverlay.h | 31 | duration: 指定する秒数。std::maxで最小0.01秒を適用する。値の追加の有限性検証は |  |

### T4 経緯・作成過程のコメント（3件）

上位のファイル: `Source/Framework/SceneParts/H/FadeOverlay.h` 1件、`Source/Scene/Common/Combat/CPP/JustDodgeJudge.cpp` 1件、`Source/Scene/Common/Combat/H/JustDodgeJudge.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Framework/SceneParts/H/FadeOverlay.h | 72 | 0.35という具体値の採用経緯は未確認。初期停止状態なので、値があるだけで自動再生は始まらない。 |  |
| Source/Scene/Common/Combat/CPP/JustDodgeJudge.cpp | 16 | 予告を取り消す。 |  |
| Source/Scene/Common/Combat/H/JustDodgeJudge.h | 20 | 予告中の攻撃を取り消す。 |  |

### T5 工程名・タスクIDらしい記述のコメント（4件）

上位のファイル: `Source/Scene/Common/Weapon/H/WeaponTable.h` 2件、`Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp` 1件、`Source/Scene/Common/Enemy/H/EnemyAnimationTable.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 43 | モデル空間での、モデルの正面の向きのZ成分。モデルは-Zを向く（H8dの実測）。足が体に対して後ろへ |  |
| Source/Scene/Common/Enemy/H/EnemyAnimationTable.h | 47 | 死亡の動きが終わった後に、倒れたままの最後のポーズを見せ続ける時間。単位は秒。過ぎたら、描画をやめる |  |
| Source/Scene/Common/Weapon/H/WeaponTable.h | 71 | 反動の体感を調整する値を、ここへ集める。基準の値は、D1より前の固定値（1.0が基準）。武器の追加や |  |
| Source/Scene/Common/Weapon/H/WeaponTable.h | 93 | 最後の発砲から待ち時間が過ぎると、元へ戻る。追従・待ち時間・復帰の速さは、D1より前の固定値と同じ。 |  |

### T6 将来の予定のコメント（1件）

上位のファイル: `Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/Enemy/CPP/EnemyModelPlayback.cpp | 15 | プレイヤーに発覚する距離。単位はワールド距離単位。この距離の内にいる間は、移動の動きを再生する。現在 |  |

### T8 別プロジェクトの具体物・メートルの断定のコメント（3件）

上位のファイル: `Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp` 2件、`Source/Scene/Common/Enemy/H/EnemyModelLibrary.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 24 | 倍率0.01は、Mixamoのセンチメートルを、メートルへ直し、高さ約2.0にする。足元の補正-1. |  |
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 51 | 左足の、腰から見た、モデルの正面方向の位置。単位はモデルの空間の単位（センチメートル）。 |  |
| Source/Scene/Common/Enemy/H/EnemyModelLibrary.h | 65 | モデルの空間（Mixamoはセンチメートル）から、ワールドへの倍率。0.01で、1センチメートルが0 |  |

### N8 略語（規約03の3節の一覧）が、大文字で維持されていない（10件）

上位のファイル: `Source/Scene/Common/Enemy/H/Enemy.h` 2件、`Source/Scene/GameScene/H/GameHud.h` 2件、`Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp` 1件、`Source/Scene/Common/Enemy/H/EnemyModelPlayback.h` 1件、`Source/Scene/Common/UI/H/UiButton.h` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/Enemy/CPP/EnemyModelLibrary.cpp | 261 | enemyId | EnemyModelLibrary::TryGetAppearance |
| Source/Scene/Common/Enemy/H/Enemy.h | 210 | m_enemyId |  |
| Source/Scene/Common/Enemy/H/Enemy.h | 147 | GetEnemyId |  |
| Source/Scene/Common/Enemy/H/EnemyModelPlayback.h | 27 | enemyId |  |
| Source/Scene/Common/UI/H/UiButton.h | 11 | UiButton |  |
| Source/Scene/GameScene/CPP/WeaponView.cpp | 213 | DrawTuningUi |  |
| Source/Scene/GameScene/H/GameHud.h | 215 | m_hpFrameTexture |  |
| Source/Scene/GameScene/H/GameHud.h | 217 | m_hpFillTexture |  |
| Source/Scene/GameScene/H/GameHudScreenEffect.h | 65 | m_lowHpWarningTexture |  |
| Source/Scene/GameScene/H/WeaponView.h | 59 | DrawTuningUi |  |

### U1 使用箇所のない可能性（要確認。全検索で確かめる）（68件）

上位のファイル: `Source/Framework/Audio/CPP/AudioSystem.cpp` 9件、`Source/Framework/3D/H/ShadowModel.h` 4件、`Source/Debug/H/ShadowDepthViewer.h` 3件、`Source/Framework/DirectX/H/ShadowLight.h` 3件、`Source/Framework/Etc/H/GameObject.h` 3件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Debug/H/FreeCamera.h | 16 | FreeCamera | 他のファイルに、名前の出現がない |
| Source/Debug/H/ShadowDepthViewer.h | 17 | DEPTH_VIEW_CONSTANTS | 他のファイルに、名前の出現がない |
| Source/Debug/H/ShadowDepthViewer.h | 28 | DEPTH_VIEW_PARAMS | 他のファイルに、名前の出現がない |
| Source/Debug/H/ShadowDepthViewer.h | 43 | ShadowDepthViewer | 他のファイルに、名前の出現がない |
| Source/Framework/2D/H/HudRenderer.h | 21 | HUDRenderer | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/PrimitiveMeshFactory.h | 13 | PrimitiveMeshFactory | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/ShadowLitPipeline.h | 23 | SHADOW_MATERIAL_CONSTANTS | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/ShadowModel.h | 23 | ShadowModel | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/SkinnedAnimationPlayer.h | 26 | ANIMATION_NODE_POSE | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/SkinnedModelRenderer.h | 27 | BONE_CONSTANTS | 他のファイルに、名前の出現がない |
| Source/Framework/3D/H/StaticModelLoader.h | 15 | StaticModelLoader | 他のファイルに、名前の出現がない |
| Source/Framework/DirectX/H/GraphicsConstants.h | 67 | POST_PROCESS_CONSTANTS | 他のファイルに、名前の出現がない |

### D1 依存の向きが逆（下位から上位へのinclude。Sceneの遷移先のincludeを除く）（1件）

上位のファイル: `Source/Scene/Common/UI/CPP/ButtonMenuView.cpp` 1件

| ファイル | 行 | 名前・該当の行 | 補足 |
|---|---|---|---|
| Source/Scene/Common/UI/CPP/ButtonMenuView.cpp | 23 | Scene/GameScene/H/GameInputHelper.h | Scene/Common→Scene/GameScene |

## 11. 規約チェックの限界

- 字句解析による簡易的な検査。マクロ・特殊な書き方・テンプレートでは、取り違えることがある。
- B1: 本体が1文（`;` が1つで、波括弧を含まない）で、1行（180文字）に収まり、elseを伴わない if・for・while を検出する。条件が複数行の場合は、対象外。
- C1・C2: 直前の空でない行が、コメントだけの行かを見る。行末のコメントは、直前のコメントに数えない（規約02の9節の「直前」）。同じ処理を共有する連続したcaseは、1つの説明で足りる。
- I1〜I4: 対応Header・Windows・C++標準・外部・Debug・Framework・Sceneの順位で比べる。`<名前>` で `.` を含まないものを標準、含むものを外部（Windows Headerの一覧を除く）と判断する。`wincodec.h`・`wrl/client.h` は、外部として扱う。外部ライブラリの用途コメントは、検査しない。cppの最初の `../H/` のincludeは、対応Headerとして扱う。`pch.h`・`pch.cpp` は、対象外。
- H1: cppの、`クラス::関数` の形で、本体が `return 値;`（値は、メンバー・`==`・`!=`・論理積・論理和程度。計算・大小の比較・関数の呼出しを含まない）または `メンバー = 値;` の1文のものを挙げる。H2: Headerのクラス内の関数のうち、制御構造・2文以上のものを挙げる。テンプレートを含むHeaderは、除く。
- T1〜T8: コメントの本文の、語句の一致。誤検出を含む。T1は、「仮値」「未確定」「暫定」「後で調整」「調整する値」「調整対象」「調整予定」「確認して調整」「プレイ確認後」に限る（2026-12-04に拡張。「調整画面」は、対象外）。T3は、「今回は〜しない」「新しい〜は追加しない」「機能・修正・変更を混ぜない」に限る（動作の契約の説明は、対象外）。T4は、採用経緯・復元元・撤回・前回の変更・工程名の適用前・以前や従来の実装へ戻す・元の実装や処理へ戻す、に限る（「初期状態へ戻す」「元の視線へ戻す」「前回との差分」は、動作の説明のため、対象外）。T5は、1〜2文字の英大文字と数字の語（F・VKなどの、技術用語を除く）を挙げる。T7は、13.10の範囲にあるファイルで、本文に13.10がある場合は、除く。
- N1〜N9: 宣言された名前だけを検査する（型・列挙子・メンバー・関数・namespace・namespace内の定数・関数の引数）。ローカル変数は、対象外。`operator` の宣言は、除く。N8の略語の一覧は、規約03の3節の一覧と同じ（`RuleChecks.py` の `ABBREVIATIONS`。一覧を変えたときは、両方を更新する）。クラスの定数メンバーは、`constexpr`、または `static` かつ `const` のものを、定数と見なす。
- U1: 全ファイルの識別子の出現数による。同じ名前の別の関数・変数があると、使用箇所を見逃す。名前が、コメントや文字列の中だけにある場合は、数えない。クラス・構造体は、他のファイルに名前がないものを挙げる（自分のファイルの中だけで使うものを含む）。仮想関数のoverrideの呼出しは、基底クラスの宣言の出現で、使われているものと見なされる。結果は、全検索で確かめる。
- D1・D2: `Framework`→`Debug`・`Scene` と、`Scene/<名前>` どうし（`Scene/Common` への依存を除く）を、D1（error）、`Scene/<名前>`→`Debug` を、D2（info）とする。ただし、cppが、遷移先のSceneのHeader（`Scene/<名前>/H/<名前>.h`。Headerの名前が、Sceneの名前と同じもの）をincludeする場合は、Sceneの遷移（`RequestSceneChange<T>()` が、テンプレートで、遷移先の完全な型を必要とする）のため、D1から除く（M24の案A）。`SceneManager.cpp` が、最初のSceneをincludeする場合も、同じ。`GameInputHelper.h` のように、Headerの名前が、Sceneの名前と違うものは、D1に残す（置き場所を直して、解消する。2026-12-04の決定）。`#ifdef _DEBUG` から、次の `#endif`・`#else`・`#elif` までの、Debugのincludeは、D2に数えない（規約02の10節。入れ子にしない前提）。層の判断は、includeの文字列による。
