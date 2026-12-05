# 06-7 Enemy 役割と依存関係

基準: GitHub `ShadowTask` ブランチ。各Headerの先頭コメントと、include・公開APIの宣言から記述する。
範囲: `Source/Scene/Common/Enemy`（15ファイル）。`GameScene` は06-8に、`TitleScene`・`ResultScene`・`main` と依存の総括は06-9に載せる。
記述の根拠: Headerを全て読んだ。cppは読んでいない。cppだけが持つ依存は、06-9の総括で、`rules.csv` のD1・D2と照合する。

## 1. 構成と依存の向き

| 系統 | 役割 | ファイル |
|---|---|---|
| 編成・数値の表 | 部屋ごと・ウェーブごとの編成、種類ごとの数値、簡易アニメーションの数値 | `EnemyWaveTable`、`EnemyTable`、`EnemyAnimationTable` |
| 敵1体と複数体 | 敵1体の状態と、ウェーブ内の敵の所有 | `Enemy`、`EnemyManager` |
| 種類別の行動 | 接近型・射撃型・範囲攻撃型の移動と数値、ボスの行動 | `EnemyApproach`、`EnemyRangedBehavior`、`EnemyAreaBehavior`、`BossController` |
| 攻撃の表示と弾 | 敵の弾、範囲の予告 | `EnemyProjectile`、`AreaTelegraph` |
| モデルの表示 | モデルと動きの共有の読込、1体の動きの選択と描画、死体のフェード | `EnemyModelLibrary`、`EnemyModelPlayback`、`EnemyCorpseFader` |
| 全体の更新 | 種類別の更新、弾、予告、ウェーブの生成、死体、描画 | `EnemyController` |

- `EnemyController` は、`EnemyManager`・`EnemyModelLibrary`・`EnemyCorpseFader`・`EnemyProjectileManager`・`AreaTelegraph`・`BossController` を、メンバーとして所有する。接近型・射撃型・範囲攻撃型の更新は、`EnemyController` が、`ENEMY_APPROACH`・`ENEMY_RANGED`・`ENEMY_AREA` の関数と数値を使って行う。
- `Enemy` は、`EnemyModelLibrary.h`・`EnemyModelPlayback.h`・`EnemyWaveTable.h`・`Object/H/Transform.h`（06-4）と、`Framework` の `CameraMatrices`・`CollisionShapes`・`MathTypes` に依存する。
- `EnemyModelLibrary` は、`Framework/3D` の `SkinnedAnimationData`・`SkinnedAnimationPlayer`・`SkinnedModelData`・`SkinnedModelRenderer`（06-2）に依存する。
- `AreaTelegraph` は、`Object/H/CubeRendererRef.h`（06-4）に依存する。`CubeRendererRef` の利用者として、確認できた。`EnemyProjectileManager` と `Enemy` は、`BasicMeshRenderer*` を直接持つ。
- `Combat/H/JustDodgeJudge.h`（06-4）は、`EnemyController`・`BossController`・`EnemyProjectile` が使う。`PlayerController`・`PlayerHealth` は、前方宣言で参照する（Player は、読み取りだけ）。
- `Player/H/Wallet.h`（06-5）は、`EnemyWaveTable.h` に依存する。`Debug/H/GameDebugController.h`（06-3）は、`EnemyController` を、前方宣言で参照する。

## 2. 編成と数値の表

- **`EnemyWaveTable.h`**: `ENEMY_KIND`（`e_MELEE`・`e_RANGED`・`e_AREA`・`e_BOSS`）、`ENEMY_SPAWN`（種類・位置）、`ENEMY_WAVE_TABLE`（出現枠の数4、部屋の数4、1部屋のウェーブの上限2、部屋ごとのウェーブの数 `{2,2,2,1}`、`WAVE_DEFINITION`、編成の表 `ns_ROOMS`、`GetWaveCount(roomNumber)`）。1〜3部屋目は2ウェーブ、4部屋目（ボスの部屋）は1ウェーブ。
- **`EnemyTable.h`**: `ENEMY_PARAMS`（最大HP・球の半径・表示のCubeの大きさ・通常の色）と、`ENEMY_TABLE` の種類ごとの表（接近型HP100・射撃型60・範囲攻撃型160・ボス600）、`GetParams(kind)`。未定義の値は、接近型として扱う。
- **`EnemyAnimationTable.h`**: 敵のCube描画の簡易アニメーション（待機の揺れ・怯みの傾き・予告の前傾・攻撃の突進）と、モデルの動きの再生の数値（動きごとの速さの倍率、死亡後の保持の時間3.0秒）。数値の定義だけを持つ。

## 3. 敵1体と複数体

### 3.1 Enemy

- **役割**: 敵1体の状態（種類・HP・怯み・転倒・射撃のダメージの印・攻撃予告の表示・生死・向き）と、球のColliderの登録、モデル（読み込めない時はCube）での表示を担当する。敵の行動（移動・攻撃）は持たない。
- **主なAPI**: `Initialize(registry,collisionWorld,initParams)`（`[[nodiscard]]`）、`Uninit(collisionWorld)`、`Update(deltaTime)`、`SetModelLibrary`、`TryMoveTo(targetPosition,collisionWorld)`（`[[nodiscard]]`）、`SetFacing`、`StartAttackLunge`、`TakeDefeatEffectNotice`（`[[nodiscard]]`）、`Draw`、`ApplyDamage(damage,collisionWorld,flinchScale,shouldFlinch)`、`ApplyKnockdown`、`ApplyShotDamageMark(damageScale,durationSeconds)`、`SetTelegraphing`。Getterは、`IsAlive`・`IsFlinching`・`IsFlinchImmune`・`IsKnockedDown`・`IsTelegraphing`・`IsShotDamageMarked`・`GetShotDamageScale`・`GetCurrentHP`・`GetMaxHP`・`GetKind`・`GetEnemyID`・`GetBodySphere`・`GetModelMoveSpeed`・`IsCorpse`・`GetPlayback`・`GetPlaybackState`。
- **補助型**: `ENEMY_INIT_PARAMS`（種類・位置・識別値）、`ENEMY_ANIMATION_STATE`（簡易アニメーション・向き・怯みの耐性の状態）。
- **契約**: 死亡時にColliderを解除する。転倒しない種類は、範囲攻撃型とボス。色は、通常は白、射撃のダメージの印は紫、攻撃の予告は黄、転倒は青みがかった灰色。共有の読込 `EnemyModelLibrary` は、`SetModelLibrary` で借用し、`Uninit` では変えない。

### 3.2 EnemyManager

- **役割**: 1ウェーブ分の敵とColliderの登録・解除を管理する。固定枠 `std::array<Enemy,ns_SLOT_COUNT>` を所有する。敵どうしの重なりを、互いに押し離す。
- **主なAPI**: `SpawnWave(roomNumber,waveNumber,registry,collisionWorld)`（`[[nodiscard]]`）、`Clear(collisionWorld)`、`Update(deltaTime)`、`SeparateEnemies(collisionWorld)`、`GetEnemies`（const・非const）、`FindMeleeTarget(eyePosition,forward)`、`HasLivingEnemies`、`GetFirstEnemy`、`FindLivingEnemy(enemyID)`。
- **契約**: 敵の攻撃と部屋の遷移は担当しない。終了時は、`Registry` と `CollisionWorld` の解放前に `Clear` を呼ぶ。番号が範囲外、または編成の敵の数が枠の数を超える場合は、旧状態のまま `false`。

## 4. 種類別の行動

| ファイル | 内容 |
|---|---|
| `EnemyApproach.h` | `ENEMY_APPROACH`。接近型の追従の数値（既定の速度0.6、停止距離1.5）と、共通の移動 `MoveToward(enemy,order,deltaTime,collisionWorld)`、接近型の追従 `Update`。速度は、モデルの歩きの速度の表があれば、足が滑らない速度を使う |
| `EnemyRangedBehavior.h` | `ENEMY_RANGED`。射撃型の距離維持（遠い9.0・近い5.0）、速度2.0、予告0.9秒・待ち時間2.0秒、`Move(enemy,request,collisionWorld)` |
| `EnemyAreaBehavior.h` | `ENEMY_AREA`。範囲攻撃型の攻撃を始める距離6.0、速度1.8、予告1.2秒・待ち時間2.5秒、ダメージ20、`Approach(enemy,targetPosition,deltaTime,collisionWorld)` |
| `BossController.h/.cpp` | `BOSS_TABLE`（速度2.0、停止距離3.2、振り下ろしの予告0.8秒・ダメージ20、叩きつけの予告1.5秒・ダメージ30）と、`BossController`。接近・攻撃の選択（`BOSS_ATTACK`: `e_SWING`・`e_SLAM`）・予告・判定を更新し、結果 `BOSS_UPDATE_RESULT` を返す。ボスの体力・怯み・Colliderは、`Enemy` が持つ。ボスは転倒しない |

- 3つの行動のHeader（`EnemyApproach`・`EnemyRangedBehavior`・`EnemyAreaBehavior`）は、関数の実装を、Header内（`inline`）に持つ。移動の数値の `ns_MAX_STEP_DISTANCE`・`ns_MAX_UPDATE_SECONDS` は、3つの名前空間に、同じ値で重複して定義されている。
- 弾の生成・命中判定・予告の状態管理は、これらの行動のHeaderは担当しない。

## 5. 攻撃の表示と弾

- **`EnemyProjectileManager`**（`EnemyProjectile.h/.cpp`）: 射撃型の敵が撃つ弾を管理する。`Initialize(registry)`（`[[nodiscard]]`）、`Uninit`、`Clear`、`Spawn(origin,targetPosition)`、`Update(input,collisionWorld,results)`、`Draw`、`GetCount`。弾は、生成時のプレイヤーの水平位置へ向かって直進し、追尾しない。壁（STATICレイヤー）と、プレイヤーの体の球へ命中を判定する。数値は、`ENEMY_PROJECTILE`（速度12.0、寿命3.0秒、ダメージ12、同時に16発まで）。ダメージ・HPの反映・ヒットストップ・スローは担当しない。
- **`AreaTelegraph`**（`AreaTelegraph.h/.cpp`）: 範囲攻撃型とボスの攻撃の予告として、床へ表示する正方形の範囲（辺の半分は2.0）を、敵の固定枠ごとに保持して描く。`Initialize(registry)`（`[[nodiscard]]`）、`Uninit`、`Clear`、`Begin(slotIndex,center)`、`End(slotIndex)`、`Draw`、`IsActive`、`GetCenter`。範囲の中心は、予告を始めた時点で固定し、動かさない。範囲の判定は担当しない。`CubeRendererRef` を使う。

## 6. モデルの表示

- **`EnemyModelLibrary`**（`EnemyModelLibrary.h/.cpp`）: 敵の見た目（スキニング付きのFBXモデルと、動きのFBX）を、見た目ごとに1組だけ読み込み、全ての敵で共有する。`ENEMY_APPEARANCE`（`e_MELEE_A`・`e_MELEE_B`）、`ENEMY_CLIP`（待機・移動・予告・攻撃・怯み・転倒・起き上がり・死亡）。`Initialize(graphicsSystem)`・`LoadAppearanceStep(graphicsSystem,appearanceIndex)`（読込画面が、工程を分けるために使う）・`IsAllLoaded`・`TryGetAppearance`（静的）・`GetParams`（静的）・`BuildWorldMatrix`（静的）・`IsLoaded`・`FindPlayer`・`FindRenderer`・`TryGetWalkSpeed`・`TryGetWalkSpeedAverage`。コピー禁止で、生成後にアドレスを変えない。読込は、Scene初期化中にだけ行う。接近型だけが、モデルの見た目を持つ。他の種類は、`TryGetAppearance` が `false` を返し、`Enemy` が、Cubeで描く。
- **`EnemyModelPlayback`**（`EnemyModelPlayback.h/.cpp`）: 敵1体の、モデルの動き（状態から動きを選ぶ・時刻を進める・動きの切替を補間する・ボーン行列を求めて描く）を担当する。共有の読込は、借用するだけ。`SetLibrary`・`Reset(startSeconds)`・`StartDeath`・`Update(state,deltaTime)`・`Draw(graphicsSystem,camera,state)`（`[[nodiscard]]`）・`GetMoveSpeed`・`IsCorpseGone`・`IsGettingUp`。`ENEMY_PLAYBACK_STATE`（種類・識別値・位置・向き・プレイヤーとの距離・生死・怯み・転倒・予告・色）、`ENEMY_CLIP_BLEND`。動きの優先順は、死亡、転倒、怯み、起き上がり、攻撃、発覚中の移動、発覚していない間の待機。
- **`EnemyCorpseFader`**（`EnemyCorpseFader.h/.cpp`）: 倒された敵の死体を預かり、ウェーブの切替で、敵の枠が解除された後も、死亡の動きの最後のポーズを、徐々に消えるまで描き続ける。`Add(playback,state)`・`Clear`・`Update(deltaTime)`・`Draw(graphicsSystem,camera)`・`GetCount`。同時に預かれる数は16。共有の読込は、コピーした動きの状態が、借用したまま持つため、このクラスより長く生存させる。

## 7. EnemyController

- **役割**: 敵の種類別の更新（接近型の追従と近接、射撃型の距離維持と発射、範囲攻撃型の接近と範囲の予告・判定、ボスの接近と2種類の攻撃）、敵の弾、範囲の予告、ウェーブの生成、倒された敵の死体、敵側の描画を担当する。
- **主なAPI**: `Initialize(links)`（`[[nodiscard]]`）、`Uninit`、`ResetAttackState`、`ClearWave`、`TrySpawnWave(roomNumber,waveNumber)`（`[[nodiscard]]`）、`Update(worldDeltaTime)`、`DrawAreaTelegraph`、`DrawEnemies`、`GetEnemyManager`（const・非const）、`GetModelLibrary`。
- **`ENEMY_CONTROLLER_LINKS`**: `modelRegistry`・`collisionWorld`・`graphicsSystem`・`playerController`・`playerHealth`・`onAttackEvent`。`onAttackEvent` が空のままでは、`Initialize` が失敗する。`graphicsSystem` は、`Initialize` 中だけ使い、保持しない。
- **`ENEMY_ATTACK_EVENT`**: 攻撃の結果1件（`result`・`damage`・`shouldRecordResult`・`shouldStartSlowMotion`）。ダメージ・スロー・判定結果の記録は、呼出側（`GameSession` が借用する `SessionDamageFlow`。06-8）が反映する。
- **契約**: プレイヤーの位置・状態とHPは、読み取るだけ。ダメージ・怯み・ヒットストップの反映、スローの開始、判定結果の記録、部屋の進行状態の更新、プレイヤーの攻撃による敵のダメージは担当しない。`Uninit` は、`CollisionWorld` と共有 `Registry` より先に呼ぶ。固定枠ごとの攻撃予告 `JustDodgeJudge` と、再攻撃待ちの時間を持つ。

## 8. 既知の差異（Headerの記述と現行コード）

| 場所 | 内容 | 対応の工程 |
|---|---|---|
| `StageController.h`（06-4） | `m_roomController` のコメントが「3部屋×2ウェーブ」。`RoomController.h` 自身のコメントは「敵の編成表に従う」で、正しい。`ENEMY_WAVE_TABLE` は、4部屋（ボスの部屋を含む）で、ウェーブの数は `{2,2,2,1}`。`StageController.h` の別のコメントも、「Cube・OBJの共有Renderer」と書く（OBJのRendererは、削除済み） | コメントの修正 |
| `EnemyWaveTable.h` | `ENEMY_KIND::e_BOSS` のコメントが「行動は、F4で追加するまで、立ったまま動かない」。現行には `BossController` があり、行動を持つ | コメントの修正 |
| `EnemyWaveTable.h` | `ns_SLOT_COUNT` のコメントが、「`GameSession` の攻撃状態の配列とIDの割り当ての上限」と書く。`GameSession` は存在するが、攻撃予告と再攻撃待ちの配列は、`EnemyController` が持つ | コメントの修正 |
| `BossController.h`・`EnemyRangedBehavior.h`・`EnemyAreaBehavior.h` | 「接近型の追従（2.4）」と書いたコメントがある。現行の `ENEMY_APPROACH::ns_SPEED` は0.6（モデルの歩きの速度の表がある場合は、その速度を使う） | コメントの修正 |
| `Wallet.h`（06-5） | 撃破報酬の表 `ns_KILL_REWARDS` は3つ（接近型・射撃型・範囲攻撃型）。`ENEMY_KIND` は4種類で、ボスの報酬は、表にない値として0になる | 意図の確認（ボスの報酬を0にするか） |
| `EnemyApproach.h`・`EnemyRangedBehavior.h`・`EnemyAreaBehavior.h` | 関数の実装を、Header内に持つ。`ns_MAX_STEP_DISTANCE`・`ns_MAX_UPDATE_SECONDS` が、3つの名前空間に、同じ値で重複する | 確認の後、判断 |
