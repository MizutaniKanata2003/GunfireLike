# 06-8 GameScene 役割と依存関係

基準: GitHub `ShadowTask` ブランチ。各Headerの先頭コメントと、include・公開APIの宣言から記述する。
範囲: `Source/Scene/GameScene/H` の15ファイル（`GameHudStyle.h` と `GameHUDStyle.h` は同じ内容の重複で、1つとして記述する）。`TitleScene`・`ResultScene`・`main`・`pch` と、依存の総括は06-9に載せる。
記述の根拠: Headerを全て読んだ。cppは読んでいない（cppのファイル名だけ、ディレクトリの一覧で確認した）。cppだけが持つ依存は、06-9の総括で、`rules.csv` のD1・D2と照合する。

## 1. 構成と依存の向き

| 系統 | 役割 | ファイル |
|---|---|---|
| Scene本体 | Sceneのライフサイクル、読込画面、暗転、結果に応じた遷移の予約 | `GameScene` |
| プレイの流れ | 1回のプレイの初期化・更新・描画・終了、プレイの状態、初期化の工程 | `GameSession`、`RunController`、`SessionInitPlan` |
| 仲介の部品 | 被弾とジャスト回避の反映、報酬選択とショップの入力の受渡し、通貨と報酬、ショップと武器の所持 | `SessionDamageFlow`、`SessionEconomyFlow`、`EconomyController`、`ShopFlow` |
| 描画 | 3Dのワールドと銃、画像のHUD、演出の粒、HUDの状態の組立 | `GameRenderer`、`GameHud`、`GameHudScreenEffect`、`GameHudStyle`、`EffectController`、`WeaponView`、`HUDStateBuilder` |

- `GameScene` → `GameSession`（メンバーとして所有）、`LoadingScreen`・`FadeOverlay`（`Framework/SceneParts`）、`IScene`（06-3）。
- `GameSession` は、次をメンバーとして所有する。`PlayerSuite`（06-5）、`EnemyController`（06-7）、`TimeScaleController`（06-4）、`StageController`（06-4）、`EconomyController`、`ShopFlow`、`SessionEconomyFlow`、`GameRenderer`、`RunController`、`SessionDamageFlow`、`GameDebugController`（06-3。`_DEBUG` のときだけ）。
- 宣言の順序が、借用の依存を表す（コメントに明記されている）。`SessionEconomyFlow` は `EconomyController`・`ShopFlow` を借用するため、その後に宣言する。`SessionDamageFlow` は、時間・演出・プレイヤー・報酬・デバッグを借用するため、それらの後に宣言する。
- `Scene` から `Debug` へのincludeは、`GameSession.h`・`GameRenderer.h` とも、`#ifdef _DEBUG` の中にある。`SessionDamageFlow.h` の `GameDebugController` の前方宣言も、`#ifdef _DEBUG` の中にある。
- `GameScene/H` の部品は、`Scene/Common` の `Combat`・`Enemy`・`Player`・`Stage`・`Reward`・`Shop`・`Weapon`・`Object`・`UI` と、`Framework` の `2D`・`3D`・`SceneParts`・`Etc` に依存する。

## 2. GameScene

- **役割**: 1回のプレイを行うScene。担当は、Sceneのライフサイクルと、読込画面（工程ごとの初期化と、スペースか10秒での開始）、読込からプレイへの暗転（フェードアウト・フェードイン）、死亡後のやり直しの暗転とプレイの再開、プレイの結果に応じた遷移の予約（タイトルへ戻る・クリア後の遷移）だけ。
- **主なAPI**: `GameScene(SceneManager&,InputSystem&,GraphicsSystem&,AudioSystem&)`、`Initialize`、`Init`、`Update(deltaTime)`、`Draw`、`Finalize`。`final: public IScene`。
- **内部**: `BuildLoadingSteps`（`[[nodiscard]]`。`LOADING_STEP` の列を作る）、`UpdateLoading`、`UpdateRestart`。
- **状態**: `m_isPlaying`・`m_isFadingOut`・`m_isRestarting`・`m_hasRequestedExit`。`FadeOverlay` は、`SceneManager` の暗転とは別に、このSceneが所有する。
- **契約**: `Init` は、読込画面を準備できなければ `false`（`SceneManager` が現在のSceneを維持する）。暗転の画像の準備に失敗した場合は、画像が描かれないだけで `true`。読込の工程が失敗したら、タイトルへの遷移を予約する。死亡後のやり直しは、遷移せず、読み込み済みのモデルを残して、プレイを初期状態へ戻す。

## 3. プレイの流れ

### 3.1 GameSession

- **役割**: 1回のプレイの流れを担当する。初期化・更新・描画・終了の中で、ステージ・プレイヤー側一式・敵・時間・通貨と報酬・ショップと武器の所持・プレイの終了・デバッグ・描画の順序と仲介を行う。移動・戦闘・射撃などの個別の規則は、各クラスが持つ。
- **主なAPI**: `GameSession(InputSystem&,GraphicsSystem&,AudioSystem&)`、`Initialize`、`GetInitStepCount`（静的・`constexpr`）、`GetInitStepWeight(stepIndex)`（静的）、`RunInitStep(stepIndex)`（`[[nodiscard]]`）、`StartPlay`、`RestartRun`、`Update(deltaTime)`（`[[nodiscard]]`。`GAME_SESSION_RESULT` を返す）、`Draw`、`Finalize`。
- **`GAME_SESSION_RESULT`**: `e_CONTINUE`・`e_RETURN_TO_TITLE`（`F2`）・`e_RETRY`（死亡して待ち時間が過ぎた）・`e_CLEARED`（最終部屋のクリアで待ち時間が過ぎた）。Scene遷移は担当せず、要求を返す。
- **初期化の工程**: 0はステージと描画、その後、敵の見た目ごとのモデルと動き、武器の種類ごとの一人称の銃のモデル、敵の更新への参照の登録、プレイヤー側・ショップ・報酬とショップの入力の受渡し・被弾の反映・デバッグ操作の登録、第1部屋の敵の生成、の順。順序は、後の対象が前の対象の参照を借用するため、変えない。敵のモデルと銃のモデルの読込の失敗は、警告を出して続ける（敵はCubeで描き、銃は描かない）。
- **更新の順序**: `F2`・`F1`・`F4` の入力とデバッグ操作を処理し、時間・部屋の進行・撃破の報酬の順に更新して、プレイの終了を判定し、続けて報酬選択・ショップ・武器の切替・プレイヤー・戦闘・敵の順に更新する。報酬選択中とショップが開いている間は、時間を進めない。プレイが終了した後は、終了の判定より後の更新を止める。最終部屋のクリアでは、報酬選択もショップも開かない。
- **デバッグ**（`_DEBUG` のときだけ）: `GameDebugController` の所有、`F11` のウェーブを飛ばす操作 `SkipCurrentWave`。

### 3.2 RunController・SessionInitPlan

- **`RunController`**: 1回のプレイ（新規開始から、死亡または最終部屋のクリアで終わるまで）の状態 `RUN_STATE`（`e_PLAYING`・`e_DEAD`・`e_CLEARED`）と、終了した後の待ち時間（`RUN_TABLE::ns_END_DELAY_SECONDS` は2.0秒、実時間）を管理する。`Initialize`・`Update(deltaTime,isPlayerDead,roomNumber,roomPhase)`・`GetState`・`IsPlaying`・`HasEndDelayElapsed`。死亡とクリアが同じ更新で起きた場合は、死亡を優先する。終了の状態は、`Initialize` まで変わらない。
- **`SessionInitPlan`**: 初期化の工程の並びと、読込画面のバーの進み具合への重みを定める。`SESSION_INIT_STEP_KIND`（`e_RENDER`・`e_ENEMY_MODEL`・`e_WEAPON_MODEL`・`e_ENEMY_CONTROLLER`・`e_PLAYER`・`e_FIRST_WAVE`）、`SESSION_INIT_STEP`（`kind`・`itemIndex`）。`constexpr` の生成関数、`GetStepCount`（敵の見た目の数＋武器の種類の数＋4）、`Classify`、`GetStepWeight`。各工程の実行と、ゲームの状態は担当しない。

## 4. 仲介の部品

| クラス | 役割 | 主なAPI |
|---|---|---|
| `SessionDamageFlow` | 敵の攻撃の結果を、プレイヤーへの被弾と、ジャスト回避の効果（スロー・演出・回避反撃）へ反映する | `Link(links)`（`[[nodiscard]]`）、`Unlink`、`ApplyEnemyAttackEvent(attackEvent)`。`SESSION_DAMAGE_FLOW_LINKS` |
| `SessionEconomyFlow` | 報酬選択とショップへの、入力の受渡しと、状態の変化に伴うCaptureの切替 | `Link`（`[[nodiscard]]`）、`Unlink`、`UpdateReward(currentPhase)`、`UpdateShop`。`SESSION_ECONOMY_FLOW_LINKS` |
| `EconomyController` | 通貨（`Wallet`）、報酬選択（`RewardController`）、敵の枠ごとの生死の記録を所有し、撃破報酬を通貨へ加え、上限に達した報酬を通貨へ置き換える | `Initialize`、`UpdateReward`（`[[nodiscard]]`）、`UpdateKillRewards(enemyManager)`、`SyncEnemyAliveFlags`、`ResetRewardSelection`、`GetWallet`・`GetReward` |
| `ShopFlow` | 武器の所持（`WeaponInventory`）とショップの画面（`ShopController`）を所有し、購入・売却・強化の結果を、通貨と射撃へ反映し、数字キーによる持ち替えを行う | `Initialize`、`Link`（`[[nodiscard]]`）、`Unlink`、`Open`、`Close`、`Update(input)`（`[[nodiscard]]`）、`UpdateWeaponSwitch`、`FillHUDState`、`IsOpen`。`SHOP_FLOW_LINKS`・`SHOP_FLOW_INPUT` |

- 4つとも、参照先は、借用で、所有しない。`Link` は、1つでも欠けていると、何も登録せず `false`。
- 時間の停止・Captureの切替・ショップを開く条件・部屋の進行は、`GameSession` が決める（`EconomyController`・`ShopFlow` は担当しない）。

## 5. 描画

### 5.1 GameRenderer

- **役割**: ゲーム中の描画（3Dのワールド、一人称の銃、画像のHUD、Collisionの可視化）をまとめる。`GameHUD`・`CollisionDebugView`（`_DEBUG` のときだけ）・`EffectController`・`WeaponView` を所有する。
- **主なAPI**: `Initialize(graphicsSystem,links)`（`[[nodiscard]]`）、`Uninit`、`LoadWeaponStep(graphicsSystem,weaponIndex)`、`DrawWorld(graphicsSystem,view,projection)`、`DrawHUD(graphicsSystem,hudState)`、`GetCollisionDebugView`（`_DEBUG`）、`GetEffectController`、`GetMuzzleOffset`。`GAME_RENDERER_LINKS`（`stage`・`enemyController`・`camera`・`shotController`）。
- **契約**: `DrawWorld` は、床と壁・範囲の予告・出口・敵・敵の弾・演出・Collisionの線・一人称の銃を、この順に描く。`DrawWorld` の中で、Render Passを不透明用へ、`DrawHUD` の中で、画面UI用へ設定する。HUDの状態の決定・ゲームの進行・入力・演出を出す場面の判断は担当しない。

### 5.2 GameHUD・GameHUDScreenEffect・GameHUDStyle

- **`GameHUD`**: ゲーム中のHUD（照準・HPバー・弾薬・リロード表示・回復アイテム数・通貨・低HP警告）、報酬選択のカード、ショップを、画像と文字で描く。`Initialize(graphicsSystem)`（`[[nodiscard]]`）、`Draw(graphicsSystem,state)`、`Uninit`。描画する値は、`GAME_HUD_STATE`（`vitals`・`ammo`・`reward`・`shop`・`isAiming`・`isSliding`・`currency`）として受け取る。画像の配置は、`UILayout`（06-3）の表から読む。値の決定・ゲームの進行・クリックの判定は担当しない。
- **`GameHUDScreenEffect`**: 画面全体に重ねる画像（暗幕・低HP警告・スライディングの速度線・被弾の赤いフラッシュ）を描く。`GameHUD` が所有する画像用Rendererを借用する。`Initialize(graphicsSystem,spriteRenderer)`・`Uninit`・`DrawBackdrop`・`DrawOverlays(graphicsSystem,isSliding,isLowHealth,currentHP)`。速度線とフラッシュの濃さは、描画のたびの実時間（`std::chrono`）の差で進める。
- **`GameHUDStyle`**: 文字を置く領域の型 `HUD_TEXT_AREA`（`position`・`size`・`targetHeight`）と、複数の画面で共通の色と補助関数（namespace `GAME_HUD_STYLE`）。描画の処理は持たない。

### 5.3 その他

- **`HUDStateBuilder`**（namespace `HUD_STATE_BUILDER`）: `Build(player,economy,shopFlow)`（`[[nodiscard]]`）。プレイヤー側・通貨と報酬・ショップの現在の値から、`GAME_HUD_STATE` を組み立てる。読み取りだけを行う。`PlayerSuite` の取得関数が非constのため、非constの参照で受け取る。
- **`EffectController`**: 演出（小さなCubeの粒）を、固定長（64個）の配列で保持し、生成・更新・描画する。発砲のマズルフラッシュ、命中の火花、撃破の破片、ジャスト回避の広がり、スライディングの砂煙を、`Spawn...` で出す。`Initialize(registry)`（`[[nodiscard]]`）・`Uninit`・`Clear`・`Spawn`・`Update`・`Draw`・`SpawnMuzzleFlash`・`SpawnHitSparks`・`SpawnShotEffects`・`SpawnDefeatEffects`・`SpawnJustDodgeEffect`・`UpdateSlideDust`。Cube Rendererは、`CubeRendererRef` で、共有Registryから借用する。どの場面で出すかは担当しない。
- **`WeaponView`**: 一人称の銃（腕を含む）を表示する。4種の武器のモデルと待機の動きを、武器ごとに読み込み、カメラの前に置いて描く。`Prepare`・`Uninit`・`SelectWeapon`・`Draw`・`DrawTuningUI`・`LoadWeapon`（`[[nodiscard]]`）・`GetMuzzleOffset`。`WEAPON_VIEW_PLACEMENT`（`scale`・`rotationDegrees`・`offset`・`muzzleOffset`）。動きの再生（発砲・リロード・持ち替え）は担当せず、待機の姿勢を止めたまま描く。

## 6. 既知の差異（Headerの記述と現行コード）

| 場所 | 内容 | 対応の工程 |
|---|---|---|
| `GameHudStyle.h`・`GameHUDStyle.h` | 同じ内容（同じSHA）のHeaderが、大文字小文字だけが違う名前で、2つある。includeは `GameHUDStyle.h`（`GameHud.h`）。Windowsでは、同じパスとして扱われるため、片方は不要。大文字小文字を区別する環境では、チェックアウトの時に衝突する | 一方を削除（includeと一致する名前を残す） |
| `GameHud.h`・`GameHudScreenEffect.h` | クラス名は `GameHUD`・`GameHUDScreenEffect`（includeも `GameHUD.h` など）。ファイル名は `Hud`（includeと、大文字小文字が違う） | M39（ファイル名の改名） |
| `GameHudScreenEffect.h` | コメントの `HudTextureHandle` が、現行の型名 `HUDTextureHandle` と違う | コメントの修正 |
| `GameHud.h` | コメントが、実装を `GameHUD.cpp`・`GameHUDShop.cpp` に分けると書く。実際のcppは、`GameHud.cpp`・`GameHudShop.cpp`（`GameHudScreenEffect.cpp` も同じ表記）で、コメントと、大文字小文字が違う | コメントの修正（または、cppの改名） |
| `ShopController.h`（06-6） | `SHOP_AMMO_STATE::e_NOT_EQUIPPED` のコメントが、「HUDの文字の整理（`GameHud.cpp`）で、参照を外してから削除する」と書く。cpp名 `GameHud.cpp` は、実際と一致する。参照の有無は、Headerからは確認できない | 検索で確認する |
| `EnemyWaveTable.h`（06-7） | `ns_SLOT_COUNT` のコメントが、「`GameSession` の攻撃状態の配列」と書く。現行では、攻撃予告と再攻撃待ちの配列は、`EnemyController` が持つ | コメントの修正 |
| `WeaponView.h` | `DrawTuningUI` は、「調整の間だけ使い、値が決まったら、呼出しを削除する」という調整用の関数。呼出し元は、Headerからは確認できない | 検索で、呼出し元を確認する |
