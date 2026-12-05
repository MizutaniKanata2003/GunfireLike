# 06-4 Scene共通（Camera・Combat・Object・Stage） 役割と依存関係

基準: GitHub `ShadowTask` ブランチ。各Headerの先頭コメントと、include・公開APIの宣言から記述する。
範囲: `Source/Scene/Common/Camera`（1ファイル）、`Combat`（6）、`Object`（6）、`Stage`（4）。`Enemy`・`Player`・`Weapon`・`Reward`・`Shop` は06-5に、`GameScene` など各Sceneと依存の総括は06-6に載せる。
記述の根拠: Headerを全て読んだ。cppは読んでいない。cppだけが持つ依存は、06-6の総括で、`rules.csv` のD1・D2と照合する。

## 1. 構成と依存の向き

| 系統 | 役割 | ファイル |
|---|---|---|
| Camera | 動作の状態に応じた視野角の補間 | `CameraFovController` |
| Combat | 近接攻撃の判定、怯みの確率、ジャスト回避、ヒットストップとスロー、プレイヤーの戦闘面、戦闘の数値表 | `CombatResolver`、`CombatTable`、`FlinchJudge`、`JustDodgeJudge`、`PlayerCombatController`、`TimeScaleController` |
| Object | 設定表から作る3D Objectと、共有Renderer | `ObjectConfig`、`SceneObject`、`SceneObjectFactory`、`Transform`、`ModelRegistry`、`CubeRendererRef` |
| Stage | 床と壁、出口、Collision、部屋とウェーブの進行 | `StageLayout`、`StageController`、`ExitDoor`、`RoomController` |

- 依存の方向（Header）: `StageController` → `ModelRegistry`・`SceneObject`・`ExitDoor`・`RoomController`・`CollisionWorld`。`SceneObject` → `Transform`・`ObjectConfig`。`SceneObjectFactory` → `SceneObject`・`ObjectConfig`・`CollisionWorld`。`ObjectConfig`・`ModelRegistry` → `Framework/3D/H/BasicMeshRenderer.h`。`StageLayout` → `ObjectConfig`・`CollisionShapes`。
- `Scene/Common` の中では、`CameraFovController` が `Player/H/PlayerController.h` に依存する。他のクラス（`Enemy`・`PlayerController`・`PlayerHealth` など）は、前方宣言で参照する。
- 3つのController（`PlayerCombatController`・`GameDebugController`・`StageController` など）は、参照先を、`*_LINKS` 構造体または引数で借用し、所有しない。

## 2. Camera

### 2.1 CameraFovController

- **役割**: 動作の状態（通常・ダッシュ・しゃがみ・スライディング・構え）に応じて、垂直方向の視野角の目標値を決め、現在の視野角を、目標値へ滑らかに近づける。単位は度。
- **主なAPI**: `Reset`（通常時の60度へ戻す）、`Update(deltaTime,actionState,isAiming)`、`GetFOVDegrees`。
- **契約**: 視野角の値を保持するだけで、投影行列の生成・Clip面の距離・描画は担当しない。`deltaTime` は実時間。構えを、しゃがみより優先する（スライディングとダッシュを除く）。
- **依存**: `Scene/Common/Player/H/PlayerController.h`（`PLAYER_ACTION_STATE` を使うため）。

## 3. Combat

### 3.1 一覧

| ファイル | 種別 | 役割 |
|---|---|---|
| `CombatTable.h` | namespace `COMBAT_TABLE` | 戦闘の数値（プレイヤーの最大HP、殴打、接近型の攻撃、ヒットストップ、怯み、回復アイテム、スロー、デバッグ） |
| `CombatResolver.h/.cpp` | 静的クラス | `IsEnemyInMeleeReach(eyePosition,forward,enemy)`。視点と視線から、敵が近接攻撃の射程と範囲に入るかを判定する。死亡した敵は範囲の外 |
| `FlinchJudge.h` | namespace `FLINCH_JUDGE` | 射撃で命中した敵が、怯むかの確率の判定。`CalculateChance(damage,maxHP,isHeadshot)`、`Roll(chance)`。Header内に実装を持つ |
| `JustDodgeJudge.h/.cpp` | enum・クラス | 敵の攻撃が当たる瞬間の、無敵とジャスト回避の判定。`DODGE_JUDGE_RESULT`（`e_NONE`・`e_HIT`・`e_DODGED`・`e_JUST_DODGED`） |
| `TimeScaleController.h/.cpp` | 構造体・クラス | ヒットストップとスローの残り時間を管理し、1回の更新ごとに、プレイヤー側と、敵・判定側の経過時間を返す |
| `PlayerCombatController.h/.cpp` | 構造体・クラス | プレイヤーの戦闘面（殴打の当たり、接触の反応、スライディングの転倒、回復アイテム、被弾の反応） |

### 3.2 主な契約

- **`COMBAT_TABLE`**: 数値の定義だけを持つ。例として、プレイヤーの最大HPは100、殴打のダメージは20、近接攻撃の射程は2.5、接近型の攻撃は、予告から命中まで1.0秒・次の予告まで2.0秒・ダメージ10、回復アイテムの回復量は30（初期2個・上限5個）、スローは1.5秒・速度の倍率0.3。
- **`FlinchJudge`**: 敵の状態（すでに怯んでいるか、耐性中か）は見ない。呼出側が、怯められる状態の敵だけを渡す。殴打の怯みは、確率にしない。乱数の生成器は、スレッドごとに1つ（`thread_local`）。
- **`JustDodgeJudge`**: `Initialize`・`StartIncomingAttack(secondsUntilHit)`・`Update(deltaTime,isInvincible,secondsSinceDodgeStart)`（`[[nodiscard]]`）・`HasIncomingAttack`。攻撃の発生・ダメージの適用・スローの演出は担当しない。
- **`TimeScaleController`**: `Reset`・`RequestHitStop(seconds)`（長い方の残り時間にする）・`StartSlowMotion`・`Advance(deltaTime)`（`TIME_SCALE_DELTAS` を返す）・`IsHitStopActive`・`IsSlowMotionActive`。ヒットストップ中は、どちらの時間も0。スロー中は、敵・判定側（`worldDeltaTime`）だけが遅くなり、プレイヤー側（`gameplayDeltaTime`）は影響を受けない。時間の使い道は担当しない。
- **`PlayerCombatController`**: `Initialize(links)`（`[[nodiscard]]`）・`Uninit`・`Reset`・`Update(gameplayDeltaTime)`・`ApplyHitReaction(damage,hitStopSeconds)`・`GetAttackDamage(baseDamage,target)`・`ToggleOneHitKill`・`IsOneHitKillEnabled`・`ClearSlideKnockdownRecord`・`SetFollowUpStrike(damageScale,durationSeconds)`。
- **`PLAYER_COMBAT_LINKS`**: `playerController`・`playerHealth`・`healItems`・`enemyManager`・`collisionWorld`・`camera`（`const FPSCamera*`）・`inputSystem`・`onHitStopRequested`（`std::function<void(float)>`。空のままでは `Initialize` が失敗する）。
- **担当しないこと（`PlayerCombatController`）**: 位置・動作の状態の更新、射撃・リロード、敵の行動、ヒットストップとスローの時間管理。ヒットストップは、通知先へ求めるだけで、残り時間は持たない。

## 4. Object

### 4.1 一覧

| ファイル | 種別 | 役割 |
|---|---|---|
| `ObjectConfig.h` | 構造体 `OBJECT_CONFIG` | 3D Object1個分の生成設定（Cubeの画像選択・位置・回転・倍率・色・UV倍率・Collisionレイヤー） |
| `Transform.h/.cpp` | クラス | 位置・Euler角・倍率を保持し、S*R*Tの順の World 行列を返す（`GetWorldMatrix`）。親子階層・範囲の制限・転置は担当しない |
| `SceneObject.h/.cpp` | クラス | 設定表から作る3D Object1個分。Transform・色・UV倍率と、共有Rendererの借用ポインターを持つ |
| `SceneObjectFactory.h/.cpp` | 静的クラス | `Build(configList,registry,collisionWorld,objects)`。設定表から `SceneObject` を順に作り、指定された場合は、AABB Colliderも登録する |
| `ModelRegistry.h/.cpp` | クラス | 全Objectが共有する `BasicMeshRenderer`（Cube用）を1個所有する。コピー禁止 |
| `CubeRendererRef.h/.cpp` | クラス | `ModelRegistry` が所有するCube用Rendererを、借用して保持する小さな部品 |

### 4.2 主な契約

- **`OBJECT_CONFIG`**: 設定表の1行。AABBは `position ± scale/2` から作り、`rotation` は反映しない。`collisionLayer` が0なら、Colliderを登録しない。
- **`SceneObject`**: `Initialize(config,registry)`（戻り値の `[[nodiscard]]` なし）・`Draw(graphicsSystem,viewMatrix,projectionMatrix)`・`GetTransform`。借用ポインターがなければ、何も描かない。`ModelRegistry` が解放された後は、借用ポインターが無効になるため、先にObjectを破棄すること。
- **`SceneObjectFactory::Build`**: 全件成功した場合だけ `objects` の末尾へ追加する。失敗時は、この呼出で登録したColliderを全て解除する。追加順が描画順になる。`OBJECT_CONFIG_LIST`（`configs`・`configCount`）で、引数を束ねる。
- **`ModelRegistry`**: `Initialize(GraphicsSystem&)`（戻り値の `[[nodiscard]]` なし）・`Uninit`・`GetCubeRenderer`。Resourceの生成は、初期化の時点だけで、描画中は行わない。
- **`CubeRendererRef`**: `Acquire(ModelRegistry&)`（`[[nodiscard]]`）・`Release`・`Get`。借用元の `ModelRegistry` が `Uninit` される前に、`Release` を呼ぶ。

## 5. Stage

### 5.1 一覧

| ファイル | 種別 | 役割 |
|---|---|---|
| `StageLayout.h` | namespace `STAGE_LAYOUT` | 固定ステージ（床と4面の壁）を、`OBJECT_CONFIG` の表として定義する。描画順は、床→左壁→右壁→手前壁→奥壁。全行が `COLLISION_LAYER::ns_STATIC` のAABB |
| `StageController.h/.cpp` | クラス | ステージの世界（共有Renderer・床と壁・出口・`CollisionWorld`・部屋とウェーブの進行）を所有し、初期化・解放・進行の更新・描画・出口の通過判定を行う |
| `ExitDoor.h/.cpp` | 名前空間・クラス | 戦闘部屋の出口。閉じている間は、赤い扉のAABB Colliderで通行を止め、開放後は、床の緑の目印を描く。通過範囲の判定を持つ |
| `RoomController.h/.cpp` | 列挙型・クラス | 部屋とウェーブの進行（`ROOM_PHASE`: `e_NEEDS_SPAWN`・`e_FIGHTING`・`e_EXIT_OPEN`・`e_COMPLETE`） |

### 5.2 StageController

- **主なAPI**: `Initialize`（進行状態を戻す）、`Init(GraphicsSystem&)`（共有Renderer→床と壁→出口の順に初期化。最初の失敗で止める）、`Uninit`（出口→Object→共有Renderer→Colliderの順に解放）、`Restart`、`ShouldSpawnWave`、`RecordSpawnResult`、`NotifyWaveSpawned`、`UpdateProgress(hasLivingEnemies)`、`TryPassExit(position)`、`DrawObjects`、`DrawExit`、`GetRoomNumber`・`GetWaveNumber`・`HasWaveSpawnFailed`・`GetRoomController`・`GetModelRegistry`・`GetCollisionWorld`。
- **契約**: 敵の生成・敵の全滅の判定・プレイヤーの位置の戻し・描画Passの設定は担当しない。呼出側が結果を通知する。生成に失敗したウェーブは、`Restart` まで再試行しない。`m_modelRegistry` は、`m_stageObjects`・`m_exitDoor`、敵の弾・予告が借用するため、先に宣言し、後に破棄する。
- **所有**: `ModelRegistry`・`CollisionWorld`・`std::vector<SceneObject>`・`ExitDoor`・`RoomController`。Getter（`GetModelRegistry`・`GetCollisionWorld`・`GetRoomController`）で、他のクラスへ借用させる。

### 5.3 ExitDoor・RoomController

- **`ExitDoor`**: `Initialize(registry,collisionWorld)`（`[[nodiscard]]`）・`Uninit(collisionWorld)`・`SetOpen(isOpen,collisionWorld)`・`Draw`・`IsOpen`・`IsInPassZone(position)`。位置・大きさ・色は、namespace `EXIT_DOOR` の定数。敵の全滅判定・部屋の遷移は担当しない。
- **`RoomController`**: `Initialize`・`NotifyWaveSpawned`・`Update(hasLivingEnemies)`・`TryAdvanceRoom`（`[[nodiscard]]`）・`GetRoomNumber`・`GetWaveNumber`・`GetPhase`。部屋とウェーブの数は、敵の編成表 `ENEMY_WAVE_TABLE` に従う（`Enemy` の表。06-5）。敵の生成と出口の描画・衝突は担当しない。

## 6. 既知の差異（Headerの記述と現行コード）

| 場所 | 内容 | 対応の工程 |
|---|---|---|
| `CameraFovController.h` | クラス名は `CameraFOVController` で、ファイル名は `Fov`（略語の表記が不一致） | M39（ファイル名の改名） |
| `ModelRegistry.h`・`StageController.h` | `StageController` の `m_modelRegistry` のコメントが「Cube・OBJの共有Renderer」。`ModelRegistry` は、Cube用のRendererだけを持つ。ObjModelRendererは削除済み | コメントの修正 |
| `CubeRendererRef.h` | `ExitDoor`・`SceneObject` は、`BasicMeshRenderer*` を直接持っている。`CubeRendererRef` の利用者は、Headerからは確認できない | 06-6の総括で、使用箇所を確認 |
| `ModelRegistry::Initialize`・`SceneObject::Initialize` | 戻り値に `[[nodiscard]]` が付いていない | M41 |
| `FlinchJudge.h` | 関数の実装を、Header内に持つ（`inline`）。規約02の、Headerの実装の扱いとの照合が必要 | 確認の後、判断 |
