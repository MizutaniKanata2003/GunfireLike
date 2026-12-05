# 06-5 Player 役割と依存関係

基準: GitHub `ShadowTask` ブランチ。各Headerの先頭コメントと、include・公開APIの宣言から記述する。
範囲: `Source/Scene/Common/Player`（6ファイル）。`Weapon`・`Reward`・`Shop` は06-6に、`Enemy` は06-7に、各Scene・`main` と依存の総括は06-8に載せる。
記述の根拠: Headerを全て読んだ。cppは読んでいない。cppだけが持つ依存は、06-8の総括で、`rules.csv` のD1・D2と照合する。

## 1. 構成と依存の向き

| ファイル | 種別 | 役割 |
|---|---|---|
| `PlayerController.h/.cpp` | 列挙型・構造体・クラス | プレイヤーの位置・姿勢・動作の状態の保持と更新。壁のColliderからの押し戻し |
| `PlayerActionTable.h` | namespace `PLAYER_ACTION_TABLE` | 移動速度・動作の長さ・無敵の時間・視点の高さ・体の大きさ・キー割り当ての数値 |
| `PlayerHealth.h/.cpp` | クラス | プレイヤーのHP（ダメージ・回復・満タン・死亡の判定） |
| `HealItems.h/.cpp` | クラス | 回復アイテムの所持数と、連続使用の間隔 |
| `Wallet.h/.cpp` | 名前空間・クラス | 通貨の所持と、通貨の数値の表（`ECONOMY_TABLE`） |
| `PlayerSuite.h/.cpp` | 構造体・クラス | プレイヤー側一式の所有と、初期化・解放・更新・開始位置への復帰 |

- `PlayerSuite` は、`PlayerController`・`PlayerHealth`・`HealItems`・`FPSCamera`・`PlayerCombatController`（06-4）・`ShotController`（06-6）・`CameraFOVController`（06-4）を、メンバーとして所有する。
- `PlayerController` は、`Framework/Collision` と `MathTypes.h` だけをincludeし、`CollisionWorld`・`FPSCamera`・`InputSystem` を前方宣言で参照する。
- `Wallet.h` は、`Scene/Common/Enemy/H/EnemyWaveTable.h` をincludeする（`ENEMY_KIND` ごとの撃破報酬を、表で引くため）。`Player` から `Enemy` への依存になる。
- `Player` の他のクラス（`PlayerHealth`・`HealItems`）は、他のファイルをincludeしない。

## 2. PlayerController

- **役割**: プレイヤーの位置・姿勢・動作の状態（通常・ダッシュ・しゃがみ・スライディング・回避・殴打）を保持する。カメラの向きを基準にした水平移動、構え、動作の切替、被弾時の怯み、殴打の当たりの通知、壁のColliderからの押し戻しを行う。
- **動作の状態 `PLAYER_ACTION_STATE`**: `e_NORMAL`・`e_DASH`・`e_CROUCH`・`e_SLIDE`・`e_DODGE`・`e_PUNCH`。同時に1つだけ取る。
- **主なAPI**: `Initialize(startPosition)`、`Update(deltaTime,input,camera,collisionWorld)`、`ApplyFlinch(seconds)`、`TryConsumeMeleeImpact`（`[[nodiscard]]`。1回の殴打につき1度だけ `true`）、`GetPosition`・`GetBodySphere`・`IsAiming`・`GetActionState`・`IsInvincible`・`IsShootingAllowed`・`IsFlinching`・`GetSecondsSinceDodgeStart`・`GetFixedDirection`。
- **契約**: 入力がなくても、押し戻しは行う。回避・殴打の間は、他の入力で状態を変えず、途中でやめられない。回避・殴打の、無敵の時間の内だけ `IsInvincible` が `true`。回避・殴打の間は、射撃できない。近接攻撃のダメージ・敵への効果・視線の更新・射撃・描画は担当しない。
- **移動の補助型**: `PLAYER_MOVE_INPUT`（移動方向と、水平な前方向）、`PLAYER_MOTION`（移動方向・速度・目標の視点の高さ）。
- **依存**: `CollisionShapes.h`、`MathTypes.h`。

## 3. PlayerActionTable

- 数値の定義だけを持つ。キー割り当て（しゃがみは `C`）、体の大きさ（球の半径0.4、1回の最大の移動距離0.2）、移動速度（通常6.0、ダッシュ9.0、構え・しゃがみは0.5倍、怯み中は0.4倍）、スライディング（0.8秒、開始10.0から終了4.0へ減速）、回避（0.3秒、速度12.0、無敵0.25秒）、殴打（0.5秒、当たりまで0.15秒、無敵0.35秒、踏み込み0.25秒・速度3.0）、視点の高さ（立ち1.6、しゃがみ1.05、スライディング0.55、回避1.3、殴打1.5）。
- 動作の判断や状態は担当しない。

## 4. PlayerHealth・HealItems・Wallet

- **`PlayerHealth`**: `Initialize(maxHP)`、`ApplyDamage`、`Heal`、`HealFull`、`GetCurrentHP`・`GetMaxHP`・`IsDead`・`IsFull`。HPは、0以上で最大HP以下に保つ。被弾の判定・演出・死亡後の進行は担当しない。
- **`HealItems`**: `Initialize(initialCount,maxCount)`、`Update(deltaTime)`、`TryUse(cooldownSeconds)`、`Add(count)`、`GetCount`。使った効果（HPの回復）は担当せず、使えたかどうかだけを返す。入手・購入・ドロップは担当しない。
- **`Wallet`**: `Initialize(initialBalance)`、`Add(amount)`、`TrySpend(amount)`（`[[nodiscard]]`）、`GetBalance`。報酬を与える条件・購入の判断・表示は担当しない。
- **`ECONOMY_TABLE`**（`Wallet.h`）: 開始時の所持額0、上限99999、敵の種類ごとの撃破報酬（接近型10・射撃型15・範囲攻撃型20）、`GetKillReward(ENEMY_KIND)`。

## 5. PlayerSuite

- **役割**: プレイヤー側一式を所有し、初期化・解放・更新・開始位置への復帰を担当する。
- **主なAPI**: `Initialize`（既定へ戻す）、`Init(links)`（`[[nodiscard]]`。参照先を登録し、戦闘と射撃へ渡す）、`Uninit`、`UpdateTimers(deltaTime,gameplayDeltaTime)`、`UpdateMovement(gameplayDeltaTime)`、`UpdateView(deltaTime)`、`UpdateCombat(gameplayDeltaTime)`、`ReturnToStart`。Getterは、`GetPlayerController`・`GetPlayerHealth`・`GetHealItems`・`GetPlayerCombat`・`GetShotController`・`GetCamera`・`GetFOVDegrees`。
- **`PLAYER_SUITE_LINKS`**: `inputSystem`・`collisionWorld`・`enemyManager`・`collisionDebugView`（`_DEBUG` のときだけ）・`onHitStopRequested`。1つでも欠けていると、`Init` は失敗する。
- **更新の分割**: `UpdateMovement` と `UpdateView` と `UpdateCombat` を分けているのは、呼出側が、移動の後に、出口の通過を判定するため。`UpdateTimers` は、Captureに関係なく呼び、`UpdateMovement`・`UpdateCombat` は、Capture中だけ呼ぶ。
- **契約**: 敵の生成と更新・ステージ・時間（ヒットストップとスロー）の管理・描画・デバッグ操作は担当しない。ヒットストップは、通知先へ求めるだけで、残り時間は持たない。
- **依存**: `Framework/Input/H/FPSCamera.h`、`CameraFOVController.h`、`PlayerCombatController.h`、`HealItems.h`、`PlayerController.h`、`PlayerHealth.h`、`ShotController.h`。`CollisionDebugView` は、`#ifdef _DEBUG` の中で前方宣言する。`CollisionWorld`・`EnemyManager`・`InputSystem` も前方宣言。

## 6. 既知の差異（Headerの記述と現行コード）

| 場所 | 内容 | 対応の工程 |
|---|---|---|
| `PlayerSuite.h` | includeが `CameraFOVController.h`・`FPSCamera.h` の大文字で、実際のファイル名（`CameraFovController.h`・`FpsCamera.h`）と、大文字小文字が違う | M39（ファイル名の改名） |
| `PlayerActionTable.h` | `ns_BODY_RADIUS` などのコメントが、旧 `DebugPlayer` の値を根拠にしている（現行のコードに存在するかは、Headerからは確認できない） | コメントの確認 |
| `Wallet.h` | `Player` が、`Enemy/H/EnemyWaveTable.h` に依存する。通貨の表と `ENEMY_KIND` の結び付き | 確認の後、判断 |
| `HealItems::TryUse` | 戻り値が `bool` で、`[[nodiscard]]` が付いていない | M41 |
