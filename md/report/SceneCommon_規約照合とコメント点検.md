# Scene/Common 規約照合・コメント点検（M10-1〜M10-4の範囲）

作成日: 2026-12-03（追記: 同日、未読26ファイルを読み込み後） / 基準: GitHub `MizutaniKanata2003/GunfireLike` ブランチ `ShadowTask`（基準コミットSHAは未確定）
照合した規約: 規約01_運用ルール_v2.0、規約02_コーディング規約_v2.0、規約03_命名規則_v2.0（いずれも2026-12-01版）
本書は点検の記録であり、コード・企画書・規約の変更を含まない。対応は、ユーザーの承認後に、別タスクとして行う。
`GameScene` の点検は、`GameScene_規約照合とコメント点検.md` に記録済み。両方に共通する項目は、そちらのIDを参照する（例: GameScene版のC4）。

## 0. 対象・方法・限界

### 読み込み状況
`Source/Scene/Common/` は、全79ファイルである（`Tools/CodeMetricsOutput/files.csv` の一覧による）。**全79ファイルを読み込み済み**である。
- 初回に読んだ53ファイル: `PlayerController`・`PlayerSuite`・`PlayerCombatController`・`Enemy`・`EnemyController`・`BossController`・`ShotController`・`WeaponSystem`・`StageController`・`RoomController`・`SceneManager`・`CombatResolver`・`JustDodgeJudge`・`TimeScaleController` の cpp と、Table・Controller・Behavior・Layout 系のHeader（前版の記載のとおり）。
- 追記で読んだ26ファイル: `CameraFovController`（cpp・h）、`CombatResolver.h`、`IScene.h`、`AreaTelegraph.cpp`、`EnemyCorpseFader`（cpp・h）、`EnemyModelLibrary.cpp`、`EnemyModelPlayback.cpp`、`EnemyProjectile.cpp`、`EnemyAnimationTable.h`、`ModelRegistry.cpp`、`ObjectConfig.h`、`SceneObject`（cpp・h）、`SceneObjectFactory`（cpp・h）、`Transform`（cpp・h）、`ExitDoor.cpp`、`StageField`（cpp・h）、`ButtonMenuFlow`（cpp・h）、`ButtonMenuView`（cpp・h）。

### 照合できていないこと
1行180文字以内、includeの用途コメント、`DirectX::` の有無は、機械測定していない（読んだ範囲で目視した例だけを記す）。ビルド・実機は未実施。リポジトリ全体での「未使用」の確認（呼出しの全検索）は未実施のため、未使用の指摘は、「可能性」と記す。区分の考え方は、GameScene版と同じ（「既存差異」は、12月1日の改訂前に書かれたコードの差）。

### 重要度
高: 利用者に見える挙動、または規約の明確な違反。中: 実態と合わないコメント、設計上の弱点、判断が要る点。低: 整形・表記の差。

## 1. 挙動・設計に関わる点（要判断を含む）

| ID | 重要度 | 内容 | 根拠 | 対応案 |
|---|---|---|---|---|
| A1 | 高 | ジャスト回避が、回避の無敵中に当たった攻撃の全てで成立する。通常の回避成功（`e_DODGED`）は、回避では発生しない | `JustDodgeJudge.cpp` の `ns_JUST_DODGE_WINDOW_SECONDS` は0.3秒。回避の無敵は0.25秒（`PlayerActionTable.h` の `ns_DODGE_INVINCIBLE_SECONDS`）。回避の無敵中は、回避の開始から0.25秒以内なので、判定の窓（0.3秒）に必ず入る。`e_DODGED` になるのは、殴打の無敵だけ（呼出側が、回避の経過時間に、大きい値を渡すため） | 企画書は「攻撃直前の回避成功」。窓を無敵より短くするか、現状を仕様とするかを判断する（数値の変更は承認が必要） |
| A2 | 中 | ボスが、コード上は転倒の対象になる。`BossController` も、転倒で予告を取り消す処理を持つ | `Enemy::ApplyKnockdown` が除外するのは、範囲攻撃型だけ。殴打（`PlayerCombatController::UpdateMelee`）・スライディングの呼出し側に、除外がない。企画書は「ボスは転倒しない」 | GameScene版のA3と同じ。実機で確認し、判断する |
| A3 | 中 | 敵のモデルがあるのは、接近型だけ。射撃型・範囲攻撃型・ボスは、Cubeで描く | `ENEMY_APPEARANCE` が、`e_MELEE_A`・`e_MELEE_B` の2つだけ。`EnemyModelLibrary::TryGetAppearance` は、接近型以外に `false` を返す | 05に、現状として記載する。企画書のモデル計画との差は、判断が必要 |
| A4 | 中 | 装備中の武器を、表示名のポインター比較で判別している | GameScene版のA4と同じ。`WEAPON_DATA` が、自分の種類を持たない | `ShotController` が、装備中の `WEAPON_TYPE` を保持する |
| A5 | 中 | `StageField`（cpp・h）は、未使用の可能性が高い。データが `STAGE_LAYOUT` と重複し、一部が食い違っている | `StageField.cpp` の床・壁の位置・寸法は、`StageLayout.h` と同じ値。壁のUV倍率は、`StageField` が1×1、`StageLayout` が6×1（`StageLayout.h` のコメントは、H1bで変更したと書く）。`StageController`・`GameRenderer` など、読んだ範囲に、`StageField` を使う箇所がない | 参照を全検索し、未使用なら削除する（プロジェクト登録の更新を伴う） |
| A6 | 中 | 接近型の攻撃で、「回避ではない」ことを表す値に、無関係の定数を使っている | `EnemyController::UpdateMeleeSlot` が、`dodge_age_seconds` に `COMBAT_TABLE::ns_ENEMY_MELEE_RECOVERY_SECONDS`（2.0）を渡す。他の3か所は、1000.0。2.0が窓（0.3）より大きいため、今は動くが、名前と用途が合わない（規約02の13.4） | 共通の定数1つを使う |
| A7 | 中 | 「回避ではない」ことを表す同値の定数が、5か所にある | `BOSS_TABLE::ns_NON_DODGE_AGE_SECONDS`、`ENEMY_AREA::ns_NON_DODGE_AGE_SECONDS`、`ENEMY_RANGED::ns_UNUSED_DODGE_AGE_SECONDS`、`ENEMY_PROJECTILE::ns_NON_DODGE_AGE_SECONDS`（いずれも1000.0）、`PLAYER_ACTION_TABLE::ns_SECONDS_WITHOUT_DODGE`（1000.0） | A6と同じ定数へまとめる |
| A8 | 中 | `ENEMY_ANIMATION_STATE` が、アニメーション以外の状態を持つ | 怯みの耐性・向きの目標・プレイヤーとの距離・倒された演出の記録を含む。コメントは、「Enemyのメンバー変数の数を抑えるため、1つにまとめる」。`Enemy` のメンバー変数は、ちょうど15個（上限） | 名前を実態に合わせるか、責務ごとに分ける（規約02の13.3・13.4） |
| A9 | 低 | 弾切れでも、自動ではリロードしない | `WeaponSystem::Update`: Rキーだけがリロードを始める | 仕様として05に記載する。企画書との差は、判断が必要 |
| A10 | 低 | 武器を持ち替える時の弾薬を消費しない設定の復元が不自然 | `ShotController::EquipWeapon` が、`Initialize` で無効に戻る設定を、`ToggleInfiniteAmmo` で戻す | `SetInfiniteAmmo` にする |
| A11 | 低 | 経済の数値と型が、`Player/` に置かれている | `Wallet.h` に `ECONOMY_TABLE` があり、`EnemyWaveTable.h`（敵の種類）をincludeする | `Economy/` などへ移す。`ENEMY_KIND` を、単独のHeaderにする案もある |
| A12 | 低 | `EnemyManager::GetFirstEnemy` は、未使用の可能性がある | コメントは、「固定の試遊編成で、既存の単体敵処理を第1枠へ接続する」。読んだ範囲に、呼出しがない | 全検索し、未使用なら削除する |
| A13 | 低 | 本番の表に、デバッグ用の数値がある | `CombatTable.h` の `ns_DEBUG_DAMAGE`・`ns_SIMULATED_ATTACK_DELAY_SECONDS`・`ns_SIMULATED_ATTACK_DAMAGE` | `Source/Debug/` 側へ移す |
| A14 | 低 | 同じ水平距離の補助関数が、2つのcppにある | `BossController.cpp` の `GetHorizontalDistance` と `EnemyController.cpp` の `CalculateHorizontalDistance` | 共通の関数にする |
| A15 | 低 | 敵の移動ループが、3つの名前空間に、ほぼ同じ形である | `ENEMY_APPROACH::MoveToward`・`ENEMY_RANGED::Move`・`ENEMY_AREA::Approach`。`ns_MAX_STEP_DISTANCE`・`ns_MAX_UPDATE_SECONDS` も3か所 | 規約02の13.8。`CodeMetrics` の重複14件との照合が必要 |
| A16 | 中 | 敵の「発覚」の距離が、フィールドより大きく、待機の動きが、実質的に再生されない | `EnemyModelPlayback.cpp`: `ns_ALERT_DISTANCE`（40）・`ns_LOSE_ALERT_DISTANCE`（50）。フィールドは20×20で、プレイヤーとの水平距離は、最大でも約28。コメントは、「現在のフィールドは狭いため、常に発覚する大きさにした。将来、…小さくする」。出現時の `m_isAlert` も、発覚している状態から始まる | 将来の拡張点（規約02の13.4）。使わないなら、待機・発覚の切替を削除する。使うなら、仕様を決める |
| A17 | 低 | `ns_MODEL_WALK_MIN_SPEED`（0.3）が、未使用の可能性がある | `EnemyAnimationTable.h` にあり、読んだ `EnemyModelPlayback.cpp`・`Enemy.cpp` に使用箇所がない（動きの選択は、発覚の状態で行う） | 全検索し、未使用なら削除する |
| A18 | 低 | `IsLoopingClip` と `IsLocomotionClip` の本体が、同一である | `EnemyModelPlayback.cpp` の無名namespace。どちらも「待機または移動」を返す | 1つにまとめるか、意味を分けた名前にする |
| A19 | 低 | 敵の弾の判定のために、使い捨ての `JustDodgeJudge` を作っている | `EnemyProjectile.cpp` の `AdvanceProjectile`: `Initialize` → `StartIncomingAttack(0.0f)` → `Update(0.0f,…)` | 状態を持たない判定関数（無敵・回避の経過時間から結果を返す）を、`JustDodgeJudge` に用意する（規約02の13.4） |
| A20 | 中 | `Scene/Common/UI/` が、`Scene/GameScene/` に依存している（依存の向きが逆） | `ButtonMenuView.cpp` が `Scene/GameScene/H/GameInputHelper.h` をincludeし、`ConvertCursorToCanvas` を使う。`TitleScene`・`ResultScene` が使う部品が、`GameScene` の補助関数に依存する | `GameInputHelper.h` を `Common/UI/` へ移す |
| A21 | 中 | OBJモデルの描画経路が、現行のゲームで使われていない可能性がある | `OBJECT_MESH_KIND::e_OBJ`、`ModelRegistry::AcquireObjModel`、`SceneObject` のOBJの分岐、`SceneObjectFactory` の「Cube以外のCollider登録は未対応」。`STAGE_LAYOUT` の全行は、Cube | 使用箇所を確認し、使わないなら、先回りの汎用化として整理する（規約02の13.4）。`Framework/3D` の `ObjModelRenderer` も、同様に確認する |
| A22 | 低 | `CameraFovController.h` が、`PlayerController.h` の全体をincludeしている（`PLAYER_ACTION_STATE` を使うため） | `Camera/` が `Player/` に依存する | `PLAYER_ACTION_STATE` を単独のHeaderへ移す |
| A23 | 低 | 死体の保持の数値が、ファイルをまたいで散らばっている | `ns_MODEL_DEATH_HOLD_SECONDS`（3.0秒、`EnemyAnimationTable.h`）、`ns_CORPSE_FADE_SECONDS`（2.0秒、`EnemyModelPlayback.cpp`）、`ns_MAX_COUNT`（16、`EnemyCorpseFader.h`） | 05に、死体は約5秒（保持3.0＋消える2.0）残り、最大16体、と記載する |

## 2. 古い・実態と合わないコメント

GameScene版のB3〜B5・B7・B12（`StageController.h` の「3部屋×2ウェーブ」、「接近型の追従（2.4）」、`e_BOSS` の「F4で追加するまで」、「13.8の例外」、工程名・経緯を指すコメント）は、Scene/Commonのファイルが対象である。ここでは、重複を避け、新しく見つけたものだけを記す。

| ID | 場所 | 現在の記述 | 実態 |
|---|---|---|---|
| B1 | `ShotController.h` | 武器の切替の入力・所持・購入・強化の段階の管理は担当しない（GameSessionが行う） | `ShopFlow` が行う |
| B2 | `EnemyManager.h` の `GetFirstEnemy` | 固定の試遊編成で、既存の単体敵処理を第1枠へ接続する | 4枠の編成。呼出しなし（A12） |
| B3 | `EnemyManager.h` の `Update` | 第1枠だけでなく全ての敵の怯み・転倒を同じ時間で進める | 「第1枠だけ」だった過去の経緯 |
| B4 | `JustDodgeJudge.cpp` | ジャスト回避とみなす時間は、企画書で未確定のため、このファイルの仮値にまとめた | 暫定コメント（C1）。窓の値の問題は、A1 |
| B5 | `PlayerActionTable.h` | 旧DebugPlayerの設定と同じ（3か所） | 現行の値の意味を書く |
| B6 | `Enemy.cpp` の無名namespace | 検証用の敵の状態の数値と色 | 「検証用」は、現状と合わない |
| B7 | `SessionDamageFlow.h` の `economyController`（GameScene） | 読み取りだけを行う | ポインターが `const` でない |
| B8 | `SceneManager.h`・`Transform.cpp`・`StageField.cpp` | 既存順序で行う／既存の乗算順／既存の色・UV倍率…と順序で | 「既存」への参照 |
| B9 | `EnemyCorpseFader.h` の `Clear` | やり直し（F4）と、終了時に呼ぶ | F4では呼ばれない。`EnemyController::ResetAttackState` は、死体を消さない。呼出しは、`Uninit` だけ |
| B10 | `EnemyAnimationTable.h` の `ns_MODEL_DEATH_HOLD_SECONDS` | 過ぎたら、描画をやめる（H8e-3cで、徐々に消える形へ変える） | すでに、徐々に消える（`EnemyModelPlayback.cpp` の `CalculateCorpseAlpha`）。工程名の参照 |
| B11 | `EnemyAnimationTable.h` | Hit 2.17秒・Down 2.2秒・GetUp 6.0秒・待機の動き（4秒）など、素材の長さの数値 | 素材を差し替えると、実態と合わなくなる数値をコメントに書いている |
| B12 | `EnemyModelLibrary.cpp` | Mixamoのセンチメートルを、メートルへ直し、高さ約2.0にする／H8dの実測 | ワールド距離をメートルと断定している（規約02の9節）。工程名の参照 |
| B13 | `EnemyModelPlayback.cpp` | 将来、広いフィールドで、遠くの敵を待機にする時に、小さくする／平均0.35程度で、遅い | 将来の拡張点（A16）。素材に依存する数値をコメントに書いている |
| B14 | `EnemyModelLibrary.cpp` の `TryGetAppearance` | ほかの種類は、素材が揃った後に足す | 将来の予定の記述（規約01の2章） |
| B15 | `ButtonMenuView.cpp`・`ButtonMenuFlow.cpp` | 呼出前のPassへ戻す方式には変えず、既存どおりOPAQUEを明示的に設定する／メニュー画面用の共有System設定へ切り替える | 経緯の記述。後者は、何を指すか分からない（実際は、キャプチャの解除とBGMの再生） |
| B16 | `CameraFovController.h`・`.cpp` | 試遊用の仮値／仮値（5か所） | 暫定コメント（C1） |
| B17 | `CombatResolver.cpp` | （問題なし） | 実態と一致 |

## 3. 規約違反

### C1 暫定的なコメント（規約02の9節・規約01の2章）
「仮値」「企画書で未確定」「試遊用」が残るファイル（Common側）: `Wallet.h`、`RewardController.h`、`EnemyTable.h`、`EnemyWaveTable.h`、`EnemyRangedBehavior.h`、`ExitDoor.h`、`WeaponUpgrade.h`、`AreaTelegraph.h`、`JustDodgeJudge.cpp`、`CameraFovController.h`・`.cpp`、`EnemyAnimationTable.h`、`EnemyCorpseFader.h`、`EnemyModelPlayback.cpp`、`EnemyModelLibrary.cpp`、`RunController.h`（GameScene）。
数値を、承認済みにするか、未確定として扱うかの判断が必要（GameScene版のC1と同じ）。

### C2 `{}` の省略（規約02の4節。12月1日の改訂後の未適用）
本体が1文で、1行に収まる条件・繰り返しに、`{}` を付けている。
例: `PlayerSuite::UpdateView`、`ShotController::EquipWeapon`（2か所）、`WeaponSystem::Update`（`if(!m_isInfiniteAmmo)`）、`RoomController::NotifyWaveSpawned`、`BossController::CancelAttack`、`EnemyController::StoreCorpses` と `UpdateMeleeSlot` の末尾の `if`、`EnemyProjectileManager::Update`、`EnemyCorpseFader::Update`、`EnemyModelPlayback::AdvanceBlend`、`ExitDoor::Uninit`。

### C3 先頭コメントの欠落（規約02の9節）
- `ShotController.cpp` の `DecideShotFlinch` の `if`。
- `EnemyCorpseFader.cpp`: `Add`・`Clear`・`Update`・`Draw`・`GetCount` の `for` と `if`（ほぼ全て）。
- `EnemyModelLibrary.cpp`: `LoadClip` の `if`（2つ）、`LoadClips` の `if(!LoadClip…)`、`CountLoadedClips` の `for`・`if`、`LoadAppearanceStep` の2つ目の `if`、`FindPlayer`・`FindRenderer`・`TryGetWalkSpeed`・`TryGetWalkSpeedAverage` の `if`、`SmoothSpeedsCircular` の `for`（2つ）。
- `EnemyModelPlayback.cpp`: `AdvanceBlend` の `if`、`GetBlendSeconds` の `if`、`CalculateDeathLift` の `if`、`IsLoopingClip` ほか。
- 欠落を見つけていないファイル: `PlayerController.cpp`・`BossController.cpp`・`EnemyController.cpp`・`StageController.cpp`・`ExitDoor.cpp`・`SceneObject.cpp`・`SceneObjectFactory.cpp`・`ModelRegistry.cpp`・`AreaTelegraph.cpp`・`EnemyProjectile.cpp`。

### C4 Getter・Setterとそれに近いメソッドを、cppに書いている（規約02の8節）
値を返す・代入するだけの1文のメソッドは、Headerに書く。次は、cppに書かれている。
- `RoomController.cpp`: `GetRoomNumber`・`GetWaveNumber`・`GetPhase`。
- `StageController.cpp`: `ShouldSpawnWave`・`RecordSpawnResult`・`NotifyWaveSpawned`。
- `PlayerController.cpp`: `GetBodySphere`・`IsShootingAllowed`・`ApplyFlinch`。
- `Enemy.cpp`: `GetMaxHP`・`GetBodySphere`。
- `PlayerCombatController.cpp`: `GetAttackDamage`。
- `EnemyModelLibrary.cpp`: `IsAllLoaded`（1文）。
- `ShotController.cpp`: `UpdateHitMarker`。

### C5 Headerに書く範囲（規約02の8節。GameScene版のC4と同じ）
条件分岐・繰り返し・計算を含む関数を、Header内に持つ（Common側）: `RewardController.h`、`ShopController.h`、`WeaponInventory.h`、`WeaponUpgrade.h`、`Wallet.h`、`HealItems.h`、`PlayerHealth.h`、`FlinchJudge.h`、`EnemyManager.h`、`EnemyApproach.h`・`EnemyRangedBehavior.h`・`EnemyAreaBehavior.h`、`UiButton.h`（`Update`）。
cppへの移動は、別タスク（ファイル追加と、プロジェクト登録を伴う）。

### C6 include・書式
- `SceneManager.h`: `#include <memory>` に用途コメントがない。`#include "IScene.h"` が、相対パス。
- `EnemyModelPlayback.h`: `public:` の最後の関数と `private:` の間に、空行がない。
- `EnemyModelLibrary.cpp`: `<algorithm>` の用途コメントが、`std::minmax_element` だけで、`std::all_of`・`std::max` を含まない（規約02の9節: 使用する代表的な関数と用途を書く）。
- `EnemyModelLibrary.cpp` の `ns_APPEARANCE_TABLE`（`constexpr` の配列）で、表の初期化の継続行の字下げは、規約02の6節（波括弧の初期化の継続行）に沿っているか、目視で確認できていない。

### C7 重複（規約02の13.8）
GameScene版のC6に加えて、Common側: `Link`・`Unlink` の同型の並び（`ShotController`・`PlayerCombatController`・`BossController`・`EnemyController`）、移動ループ3つと同値の定数（A15）、「回避ではない」を表す定数（A7）、水平距離の補助関数（A14）、`IsLoopingClip` と `IsLocomotionClip`（A18）、`StageField` と `STAGE_LAYOUT` のデータ（A5）、`ns_WHITE`（`ButtonMenuView.cpp`）と `GAME_HUD_STYLE::ns_WHITE`、円周率の定義（`EnemyAnimationTable.h` の `ns_PI`・`ns_TWO_PI` と、`WeaponSystem.cpp` の `ns_TWO_PI`。`XM_PI` を使える）。

### C8 命名（規約03の3節・6節。既存差異。改名は別タスク）
- `Ui`: `UiButton`、`UiLayout`。
- `Fov`: `CameraFovController`、`GetFovDegrees`、`m_cameraFov`、`ns_FOV_DEGREES`（定数名は `FOV` のため、型・関数・メンバーだけ）。
- `Id`: `enemyId`・`m_enemyId`・`GetEnemyId`（多数）と、`enemyID`（`EnemyManager::FindLivingEnemy` の引数）が混在する。略語IDは、大文字で統一する。
- ローカル変数: `SceneObjectFactory.cpp` の `configCount`（スネークケースは `config_count`）。
- 定数名の不統一: `StageField.cpp` の `ns_FRONT_WALL_POSITION_X`（手前壁）と `ns_NEAR_WALL_POSITION_Z`（同じ壁）、`ns_BACK_WALL_POSITION_X` と `ns_FAR_WALL_POSITION_Z`。

### C9 構造の基準への近さ（規約02の13節）
- `Enemy`: メンバー変数が、ちょうど15個（上限）。`ENEMY_ANIMATION_STATE` にまとめて、数を抑えている（A8）。`Enemy.cpp` は481物理行（上限500）。
- `EnemyController.cpp`: 486物理行（上限500）。
- `PlayerController.cpp`: 431物理行。`EnemyModelLibrary.cpp`: 367物理行。`EnemyModelPlayback.cpp`: 336物理行。
- `ShopController.h`: 424物理行（クラス本体は基準内）。
次の追加で、500行を超える可能性が高い。

### C10 依存の向き
- Common → `Debug/`: `ShotController.cpp` が `Debug/H/CollisionDebugView.h` をincludeし、`PlayerSuite` が `collisionDebugView` を受け取る（GameScene版のC9と同じ）。リリース構成で、デバッグ機能を外せる構造かの判断が必要。
- Common → `Scene/GameScene/`: `ButtonMenuView.cpp` が `GameInputHelper.h` をinclude（A20）。
- Camera → Player: A22。
- Player → Enemy: `Wallet.h` が `EnemyWaveTable.h` をinclude（A11）。

### C11 責務・設計の良い点（参考）
読んだ範囲で、次の点は、規約に沿って整理されている。記録として残す。
- `ModelRegistry`・`SceneObject`・`SceneObjectFactory` は、所有（Registry）・借用（Object）・生成（Factory）に分かれ、失敗時の巻き戻しとログの記述が、規約02の9節（Resource生成と失敗経路）に沿っている。
- `IScene.h` は、`Init` が `false` を返した後に `Finalize` が呼ばれる契約を、コメントで示し、`SceneManager.cpp` の実装と一致している。

## 4. 05_現状リファレンスへの反映が必要な点
- ジャスト回避の判定: 回避の無敵中に当たった攻撃は、全てジャスト回避になる（A1。窓0.3秒＞無敵0.25秒）。05は、「回避を始めてからの時間が、攻撃の直前であれば、ジャスト回避」と書いているが、現行の値では、区別がない。
- 射撃の怯み: 確率で決める。確率は、「ダメージ÷敵の最大HP×2.5」で、頭（命中点が球の中心より0.2以上高い）は、さらに2.5倍。怯んでいる間と、怯みの耐性中（0.5秒）は、怯まない。殴打の怯みは、必ず起きる。
- 敵の弾: 速度12、寿命3秒、ダメージ12、同時に最大16個、高さ1.7（立っている時だけ当たる。しゃがみ・スライディングは、当たらない）。当たりの球の半径は0.15。
- 範囲攻撃型の範囲: 一辺4（中心から±2.0）の正方形。予告を始めた時のプレイヤーの位置に固定。
- 敵の見た目: モデルがあるのは、接近型（A・Bの2種。識別値の偶数・奇数で決める）だけ。他は、Cube。
- 敵のモデルの動き: 待機・移動・予告・攻撃・怯み・転倒・起き上がり・死亡の8種。移動は、歩きの動きの再生速度を1.7倍にし、移動速度は、歩きの動きの位相ごとの速度の表（下限は平均の30%）に合わせる。怯みは1.4倍、転倒と起き上がりは1.5倍の再生。動きの切替は、0.2秒の補間（怯み・転倒・死亡へは0.08秒、怯み・起き上がりから戻る時は0.5秒）。発覚の距離は40・解除は50で、現行のフィールドでは、常に発覚する（A16）。
- 死体: 死亡の動きの後、3.0秒保持し、2.0秒かけて、画素を市松状に抜いて消える。ウェーブの切替後も残り、最大16体。
- 敵どうしは、互いに押し離す（半径の二乗の逆比で、重い方が、動きにくい）。
- カメラの視野角（垂直）: 通常60度、構え45度、ダッシュ66度、スライディング78度、しゃがみ56度。1秒あたり、差の12倍の割合で目標へ近づく。構えは、しゃがみより優先する。
- タイトル・リザルト: 背景・見出し・ボタン1つの画面。ボタンのクリック、またはEnterで決定する。マウスのキャプチャを解除し、タイトルのBGMを流す（リザルトも同じBGM）。05の「Enter等」を、この記述に直す。
- ステージの出口: 開いている間は、床の緑の目印。閉じている間は、赤い扉（AABBで通行を止める）。
- 弾切れで、自動のリロードは、しない（A9）。
- 武器の持ち替えでは、持ち替える前の弾薬を保存し、同じ武器へ戻した時に、復元する。

## 5. 推奨する進め方
1. 承認が必要な判断: A1（ジャスト回避の窓）、A2（ボスの転倒）、A3（モデルの計画）、A9（弾切れ）、A16（発覚の仕様）、A21（OBJの経路）、C1（数値の承認）、C10（Debug依存）。
2. 承認が不要な文書・コメントの修正: B1〜B16（コードの挙動を変えない）。コードファイルが5つ以上になる場合は、規約01の2章により、タスクを分ける。
3. 別タスク: C2〜C6（整形・コメント・Headerの整理）、C7・A6・A7・A14・A15・A18・A19（重複・整理。例外台帳R1〜R9と対応）、C8（改名）、A5・A12・A17・A20・A22（未使用・依存の整理）。
4. 05の最終版（M10-5）: 本書の4章と、GameScene版の「05への反映」を、まとめて反映する。

ユーザー記述
回避の無敵中にはジャスト回避は発生しないようにする
ボスの転倒はしないようにする
モデルは今後追加していくので気にしない
弾切れで自動リロードは実装する
仮値の数値の承認する
Debug依存はよくわからないので深堀する必要あり