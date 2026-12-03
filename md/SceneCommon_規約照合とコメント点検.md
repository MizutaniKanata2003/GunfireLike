# Scene/Common 規約照合・コメント点検（M10-1〜M10-4の範囲）

作成日: 2026-12-03 / 基準: GitHub `MizutaniKanata2003/GunfireLike` ブランチ `ShadowTask`（基準コミットSHAは未確定）
照合した規約: 規約01_運用ルール_v2.0、規約02_コーディング規約_v2.0、規約03_命名規則_v2.0（いずれも2026-12-01版）
本書は点検の記録であり、コード・企画書・規約の変更を含まない。対応は、ユーザーの承認後に、別タスクとして行う。
`GameScene` の点検は、`GameScene_規約照合とコメント点検.md` に記録済み。両方に共通する項目は、そちらのIDを参照する（例: GameScene版のC4）。

## 0. 対象・方法・限界

### 読み込み状況
`Source/Scene/Common/` は、全79ファイルである（`Tools/CodeMetricsOutput/files.csv` の一覧による）。今回までに読んだのは、53ファイル（未読26）である。
- 全文（cpp・h）を読んだ: `PlayerController`、`PlayerSuite`、`PlayerCombatController`、`Enemy`、`EnemyController`（cpp）、`BossController`、`ShotController`、`WeaponSystem`、`StageController`、`RoomController`、`SceneManager`、`CombatResolver`（cpp）、`JustDodgeJudge`（cpp）、`TimeScaleController`（cpp）。
- ヘッダーを読んだ: `HealItems`、`PlayerActionTable`、`PlayerHealth`、`Wallet`、`CombatTable`、`JustDodgeJudge`、`TimeScaleController`、`FlinchJudge`、`EnemyController`、`EnemyManager`、`EnemyApproach`、`EnemyAreaBehavior`、`EnemyRangedBehavior`、`EnemyTable`、`EnemyWaveTable`、`EnemyProjectile`、`AreaTelegraph`、`EnemyModelPlayback`、`EnemyModelLibrary`、`BossController`、`RoomController`、`StageController`、`StageLayout`、`ExitDoor`、`RewardController`、`ShopController`、`UiLayout`、`UiButton`、`WeaponTable`、`WeaponInventory`、`WeaponUpgrade`、`WeaponSystem`、`ShotController`、`ModelRegistry`、`SceneManager`。

### 未読（26ファイル。本書の対象外）
`CameraFovController`（cpp・h）、`CombatResolver.h`、`IScene.h`、`AreaTelegraph.cpp`、`EnemyCorpseFader`（cpp・h）、`EnemyModelLibrary.cpp`、`EnemyModelPlayback.cpp`、`EnemyProjectile.cpp`、`EnemyAnimationTable.h`、`ModelRegistry.cpp`、`ObjectConfig.h`、`SceneObject`（cpp・h）、`SceneObjectFactory`（cpp・h）、`Transform`（cpp・h）、`ExitDoor.cpp`、`StageField`（cpp・h）、`ButtonMenuFlow`（cpp・h）、`ButtonMenuView`（cpp・h）。
読み切れていないため、これらのファイルに関する指摘は含まない。読んだ後に、追記する。

### 照合できていないこと
1行180文字以内、includeの用途コメント、`DirectX::` の有無は、機械測定していない。ビルド・実機は未実施。区分の考え方は、GameScene版と同じ（「既存差異」は、12月1日の改訂前に書かれたコードの差）。

## 1. 挙動・設計に関わる点（要判断を含む）

| ID | 重要度 | 内容 | 根拠 | 対応案 |
|---|---|---|---|---|
| A1 | 高 | ジャスト回避が、回避の無敵中に当たった攻撃の全てで成立する。通常の回避成功（`e_DODGED`）は、回避では発生しない | `JustDodgeJudge.cpp` の `ns_JUST_DODGE_WINDOW_SECONDS` は0.3秒。回避の無敵は0.25秒（`PlayerActionTable.h` の `ns_DODGE_INVINCIBLE_SECONDS`）。回避の無敵中は、回避の開始から0.25秒以内なので、判定の窓（0.3秒）に必ず入る。`e_DODGED` になるのは、殴打の無敵だけ（呼出側が、回避の経過時間に、大きい値を渡すため） | 企画書は「攻撃直前の回避成功」。窓を無敵より短くするか、現状を仕様とするかを判断する（数値の変更は承認が必要） |
| A2 | 中 | ボスが、コード上は転倒の対象になる。`BossController` も、転倒で予告を取り消す処理を持つ | `Enemy::ApplyKnockdown` が除外するのは、範囲攻撃型だけ。殴打（`PlayerCombatController::UpdateMelee`）・スライディングの呼出し側に、除外がない。企画書は「ボスは転倒しない」 | GameScene版のA3と同じ。実機で確認し、判断する |
| A3 | 中 | 敵のモデルがあるのは、接近型だけ。射撃型・範囲攻撃型・ボスは、Cubeで描く | `ENEMY_APPEARANCE` が、`e_MELEE_A`・`e_MELEE_B` の2つだけ。`EnemyModelLibrary::TryGetAppearance` のコメントは、「まだ見た目がない種類は、Cubeで描く」 | 05に、現状として記載する。企画書のモデル計画との差は、判断が必要 |
| A4 | 中 | 装備中の武器を、表示名のポインター比較で判別している | GameScene版のA4と同じ。`WEAPON_DATA` が、自分の種類を持たない | `ShotController` が、装備中の `WEAPON_TYPE` を保持する |
| A5 | 中 | `StageField`（cpp・h）が、使われていない可能性がある | `StageLayout.h` は、「以前のStageFieldが持っていた配置を、表へ移したもの」と書く。`StageController.cpp` は、`SceneObjectFactory` と `STAGE_LAYOUT` を使い、`StageField` を参照しない（`StageField` 自体は未読） | 参照を確認し、未使用なら、削除する（プロジェクト登録の更新を伴う） |
| A6 | 中 | 接近型の攻撃で、「回避ではない」ことを表す値に、無関係の定数を使っている | `EnemyController::UpdateMeleeSlot` が、`dodge_age_seconds` に `COMBAT_TABLE::ns_ENEMY_MELEE_RECOVERY_SECONDS`（2.0）を渡す。他の3か所は、1000.0（`ns_NON_DODGE_AGE_SECONDS`）。2.0が窓（0.3）より大きいため、今は動くが、名前と用途が合わない（規約02の13.4） | 共通の定数1つ（例: `PLAYER_ACTION_TABLE::ns_SECONDS_WITHOUT_DODGE`）を使う |
| A7 | 中 | 「回避ではない」ことを表す同値の定数が、5か所にある | `BOSS_TABLE::ns_NON_DODGE_AGE_SECONDS`、`ENEMY_AREA::ns_NON_DODGE_AGE_SECONDS`、`ENEMY_RANGED::ns_UNUSED_DODGE_AGE_SECONDS`、`ENEMY_PROJECTILE::ns_NON_DODGE_AGE_SECONDS`（いずれも1000.0）、`PLAYER_ACTION_TABLE::ns_SECONDS_WITHOUT_DODGE`（1000.0） | A6と同じ定数へまとめる |
| A8 | 中 | `ENEMY_ANIMATION_STATE` が、アニメーション以外の状態を持つ | 怯みの耐性・向きの目標・プレイヤーとの距離・倒された演出の記録を含む。コメントは、「Enemyのメンバー変数の数を抑えるため、1つにまとめる」。`Enemy` のメンバー変数は、ちょうど15個（上限） | 名前を実態に合わせるか、責務ごとに分ける（規約02の13.3・13.4） |
| A9 | 低 | 弾切れでも、自動ではリロードしない | `WeaponSystem::Update`: Rキーだけがリロードを始める。装填弾数0で左クリックしても、何も起こらない | 仕様として05に記載する。企画書との差は、判断が必要 |
| A10 | 低 | 武器を持ち替える時の弾薬の保存で、デバッグ設定を戻す方法が不自然 | `ShotController::EquipWeapon` が、`Initialize` で無効に戻る「弾薬を消費しない」設定を、`ToggleInfiniteAmmo` で戻す | 設定を指定する関数（`SetInfiniteAmmo`）にする |
| A11 | 低 | 経済の数値と型が、`Player/` に置かれている | `Wallet.h` に `ECONOMY_TABLE`（撃破報酬の表）があり、`Enemy/H/EnemyWaveTable.h`（敵の種類）をincludeする。通貨が、敵の編成表に依存する | `Economy/` などへ移す。`ENEMY_KIND` を、単独のHeaderにする案もある |
| A12 | 低 | `EnemyManager::GetFirstEnemy` が、使われていない可能性がある | コメントは、「固定の試遊編成で、既存の単体敵処理を第1枠へ接続する」（過去の経緯）。今回読んだファイルに、呼出しがない | 呼出しを確認し、未使用なら削除する |
| A13 | 低 | 本番の表に、デバッグ用の数値がある | `CombatTable.h` の `ns_DEBUG_DAMAGE`・`ns_SIMULATED_ATTACK_DELAY_SECONDS`・`ns_SIMULATED_ATTACK_DAMAGE` | `Source/Debug/` 側へ移す |
| A14 | 低 | 同じ水平距離の補助関数が、2つのcppにある | `BossController.cpp` の `GetHorizontalDistance` と `EnemyController.cpp` の `CalculateHorizontalDistance`（同じ式） | 共通の関数にする |
| A15 | 低 | 敵の移動ループが、3つの名前空間に、ほぼ同じ形である | `ENEMY_APPROACH::MoveToward`、`ENEMY_RANGED::Move`、`ENEMY_AREA::Approach`。`ns_MAX_STEP_DISTANCE`（0.15）・`ns_MAX_UPDATE_SECONDS`（0.1）も、3か所にある | 規約02の13.8。`CodeMetrics` の重複14件との照合が必要 |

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
| B8 | `SceneManager.h` | 既存順序で行う | 「既存」への参照 |
| B9 | `EnemyController.h` の `ENEMY_CONTROLLER_LINKS::graphicsSystem` など | Initialize中だけ使い、保持しない | 実態と一致（問題なし） |

## 3. 規約違反

### C1 暫定的なコメント（規約02の9節・規約01の2章）
「仮値」「企画書で未確定」「試遊用」が残るファイル（Common側）: `Wallet.h`、`RewardController.h`、`EnemyTable.h`、`EnemyWaveTable.h`、`EnemyRangedBehavior.h`、`ExitDoor.h`、`WeaponUpgrade.h`、`AreaTelegraph.h`、`JustDodgeJudge.cpp`、`RunController.h`（GameScene）。
数値を、承認済みにするか、未確定として扱うかの判断が必要（GameScene版のC1と同じ）。

### C2 `{}` の省略（規約02の4節。12月1日の改訂後の未適用）
本体が1文で、1行に収まる条件・繰り返しに、`{}` を付けている。
例: `PlayerSuite::UpdateView`（`if(... PUNCH ...){ CancelReload }`）、`ShotController::EquipWeapon`（`if(was_infinite_ammo)`、`if(m_camera != nullptr)`）、`WeaponSystem::Update`（`if(!m_isInfiniteAmmo)`）、`RoomController::NotifyWaveSpawned`、`BossController::CancelAttack`、`EnemyController::StoreCorpses` と、`UpdateMeleeSlot` の末尾の `if(recovery_seconds <= 0.0f)`。

### C3 先頭コメントの欠落（規約02の9節）
- `ShotController.cpp` の `DecideShotFlinch` の `if`（関数の説明はあるが、`if` の直前にない）。
- `PlayerController.cpp`・`BossController.cpp`・`EnemyController.cpp`・`StageController.cpp` は、欠落を見つけていない。

### C4 Getter・Setterとそれに近いメソッドを、cppに書いている（規約02の8節）
値を返す・代入するだけの1文のメソッドは、Headerに書く。次は、cppに書かれている。
- `RoomController.cpp`: `GetRoomNumber`・`GetWaveNumber`・`GetPhase`。
- `StageController.cpp`: `ShouldSpawnWave`・`RecordSpawnResult`・`NotifyWaveSpawned`。
- `PlayerController.cpp`: `GetBodySphere`・`IsShootingAllowed`・`ApplyFlinch`。
- `Enemy.cpp`: `GetMaxHP`・`GetBodySphere`。
- `PlayerCombatController.cpp`: `GetAttackDamage`。
- `ShotController.cpp`: `UpdateHitMarker`・`TryTakeShotResult`（後者は2文のため対象外の可能性）。

### C5 Headerに書く範囲（規約02の8節。GameScene版のC4と同じ）
条件分岐・繰り返し・計算を含む関数を、Header内に持つ（Common側）: `RewardController.h`、`ShopController.h`、`WeaponInventory.h`、`WeaponUpgrade.h`、`Wallet.h`、`HealItems.h`、`PlayerHealth.h`、`FlinchJudge.h`、`EnemyManager.h`（`SpawnWave`・`SeparatePair` など）、`EnemyApproach.h`・`EnemyRangedBehavior.h`・`EnemyAreaBehavior.h`、`UiButton.h`（`Update`）。
cppへの移動は、別タスク（ファイル追加と、プロジェクト登録を伴う）。

### C6 include・書式
- `SceneManager.h`: `#include <memory>` に用途コメントがない（規約02の9節）。`#include "IScene.h"` が、相対パス（他は `Scene/Common/Core/H/...` の形）。
- `EnemyController.cpp`: `<chrono>` と `<algorithm>` の並びが、他のファイルと揃わない（同一グループ内の順序は、規約で未指定のため、違反ではない）。
- `EnemyModelPlayback.h`: `public:` の最後の関数と `private:` の間に、空行がない（規約02の7・8節）。

### C7 重複（規約02の13.8）
GameScene版のC6に加えて、Common側: `Link`・`Unlink` の同型の並び（`ShotController`・`PlayerCombatController`・`BossController`・`EnemyController`）、移動ループ3つと同値の定数（A15）、「回避ではない」を表す定数（A7）、水平距離の補助関数（A14）。

### C8 命名（規約03の3節・6節。既存差異。改名は別タスク）
- `Ui`: `UiButton`、`UiLayout`。
- `Fov`: `CameraFovController` と関連する名前（未読の `.cpp` を含む）。
- `Id`: `enemyId`・`m_enemyId`・`GetEnemyId`（多数）と、`enemyID`（`EnemyManager::FindLivingEnemy` の引数）が混在する。略語IDは、大文字で統一する。
- `Hp`: `WeaponView` など（GameScene側）。

### C9 構造の基準への近さ（規約02の13節）
- `Enemy`: メンバー変数が、ちょうど15個（上限）。`ENEMY_ANIMATION_STATE` にまとめて、数を抑えている（A8）。`Enemy.cpp` は481物理行（上限500）。
- `EnemyController.cpp`: 486物理行（上限500）。
- `PlayerController.cpp`: 431物理行。
- `ShopController.h`: 424物理行（クラス本体は基準内）。
次の追加で、500行を超える可能性が高い。

### C10 Commonが `Debug/` に依存している
`ShotController.cpp` が `Debug/H/CollisionDebugView.h` をincludeし、`PlayerSuite` が `collisionDebugView` を受け取る。GameScene版のC9と同じ。リリース構成で、デバッグ機能を外せる構造かの判断が必要。

## 4. 05_現状リファレンスへの反映が必要な点
- ジャスト回避の判定: 回避の無敵中に当たった攻撃は、全てジャスト回避になる（A1。窓0.3秒＞無敵0.25秒）。05は、「回避を始めてからの時間が、攻撃の直前であれば、ジャスト回避」と書いているが、現行の値では、区別がない。
- 射撃の怯み: 確率で決める。確率は、「ダメージ÷敵の最大HP×2.5」で、頭（命中点が球の中心より0.2以上高い）は、さらに2.5倍。怯んでいる間と、怯みの耐性中（0.5秒）は、怯まない。殴打の怯みは、必ず起きる。
- 敵の弾: 速度12、寿命3秒、ダメージ12、同時に最大16個、高さ1.7（立っている時だけ当たる。しゃがみ・スライディングは、当たらない）。当たりの球の半径は0.15。
- 範囲攻撃型の範囲: 一辺4（中心から±2.0）の正方形。予告を始めた時のプレイヤーの位置に固定。
- 敵の見た目: モデルがあるのは、接近型（A・Bの2種。識別値の偶数・奇数で決める）だけ。他は、Cube。
- 敵どうしは、互いに押し離す（半径の二乗の逆比で、重い方が、動きにくい）。
- 弾切れで、自動のリロードは、しない（A9）。
- 武器の持ち替えでは、持ち替える前の弾薬を保存し、同じ武器へ戻した時に、復元する。

## 5. 推奨する進め方
1. 承認が必要な判断: A1（ジャスト回避の窓）、A2（ボスの転倒）、A3（モデルの計画）、A9（弾切れ）、C1（数値の承認）、C10（Debug依存）。
2. 承認が不要な文書・コメントの修正: B1〜B8（コードの挙動を変えない）。コードファイルが5つ以上になる場合は、規約01の2章により、タスクを分ける。
3. 別タスク: C2〜C6（整形・コメント・Headerの整理）、C7・A6・A7・A14・A15（重複の解消。例外台帳R1〜R9と対応）、C8（改名）、A5・A12（未使用コードの確認）。
4. 未読の26ファイル: 読んだ後に、本書へ追記する。

ユーザー記述
回避の無敵中にはジャスト回避は発生しないようにする
ボスの転倒はしないようにする
モデルは今後追加していくので気にしない
弾切れで自動リロードは実装する
仮値の数値の承認する
Debug依存はよくわからないので深堀する必要あり