# 06-6 Weapon・Reward・Shop 役割と依存関係

基準: GitHub `ShadowTask` ブランチ。各Headerの先頭コメントと、include・公開APIの宣言から記述する。
範囲: `Source/Scene/Common/Weapon`（5ファイル）、`Reward`（1）、`Shop`（1）。`Enemy` は06-7に、`GameScene` は06-8に、`TitleScene`・`ResultScene`・`main` と依存の総括は06-9に載せる。
記述の根拠: Headerを全て読んだ。cppは読んでいない。cppだけが持つ依存は、06-9の総括で、`rules.csv` のD1・D2と照合する。

## 1. 構成と依存の向き

| 系統 | 役割 | ファイル |
|---|---|---|
| Weapon | 武器の性能値の表、武器1丁の射撃の状態、射撃の更新と命中の反映、所持と強化の記録、強化後の性能値 | `WeaponTable`、`WeaponSystem`、`ShotController`、`WeaponInventory`、`WeaponUpgrade` |
| Reward | 部屋のクリア後の報酬（特殊強化）のカード選択と、取得数 | `RewardController` |
| Shop | 武器・弾薬の購入、武器の売却、武器の強化の画面の状態 | `ShopController` |

- Weapon内の依存: `ShotController` → `WeaponSystem` → `WeaponTable` → `Framework/Input/H/FPSCamera.h`（`RECOIL_PROFILE` を使うため）。`WeaponUpgrade` → `WeaponTable`。`WeaponInventory` → `WeaponTable`・`WeaponUpgrade`。
- Shopの依存: `ShopController` → `UIButton`・`UILayout`（06-3）、`WeaponInventory`・`WeaponTable`・`WeaponUpgrade`。`SHOP_LAYOUT` の数と、`SHOP_TABLE` の数は、`static_assert` で一致を検証する。
- Rewardの依存: `RewardController` → `RoomController`（06-4。`ROOM_PHASE`）・`UIButton`・`UILayout`。`REWARD_LAYOUT::ns_CARD_COUNT` と `REWARD_TABLE::ns_CARD_COUNT` は、`static_assert` で一致を検証する。
- `ShotController` は、`CollisionWorld`・`EnemyManager`・`FPSCamera`・`InputSystem`・`PlayerCombatController`・`PlayerController` を、前方宣言で参照する（所有しない）。`Debug` 構成では、`CollisionDebugView` も前方宣言する（`#ifdef _DEBUG`）。
- 3つのController（`ShotController`・`RewardController`・`ShopController`）は、通貨の増減・武器の装備・画面の表示・時間の停止を担当しない。結果を、呼出側（`GameSession`・`ShopFlow`・`SessionEconomyFlow`。06-8）へ返す。

## 2. Weapon

### 2.1 WeaponTable

- **`WEAPON_TYPE`**: `e_PISTOL`（拳銃。初期武器）・`e_SHOTGUN`（散弾銃）・`e_SCAR`（連射銃）・`e_MAGNUM`（単発高威力銃）。値は、表 `WEAPON_TABLE::ns_WEAPONS` の添字と同じ。
- **`WEAPON_DATA`**: 武器1種類の性能値（発射間隔・ダメージ・射程・通常と構え射撃の散布・反動の上と左右・装弾数・初期予備弾薬・リロード時間・`RECOIL_PROFILE`・表示名・弾の数 `pelletCount`・連射できるか `isAutomatic`）。
- **`WEAPON_TABLE`**: 反動の倍率（1発ごとの反動量1.5、上限1.25）、1回の発射の弾の数の上限（12）、単発武器の先行入力の時間（0.15秒）、反動の制御3種（連射武器・単発武器・散弾銃）、武器4種の性能値、`ns_WEAPONS`・`ns_WEAPON_COUNT`。
- **契約**: 武器の動作や状態は担当しない。性能値を1か所に集約する。

### 2.2 WeaponSystem

- **役割**: 武器1丁の弾薬・連射間隔・リロードの状態を保持し、射撃の入力に応じて、Rayによる命中判定（HitScan）と、視線の反動を行う。弾ごとに、独立した方向のRayで判定する。
- **主なAPI**: `Initialize(weaponData)`、`Update(request,input,camera,collisionWorld)`（`[[nodiscard]]`。`WEAPON_UPDATE_RESULT` を返す）、`CancelReload`、`AddReserveAmmo`、`SetAmmo`、`ReplaceWeaponData`、`ToggleInfiniteAmmo`、`GetWeaponData`・`GetMagazineAmmo`・`GetReserveAmmo`・`GetMagazineSize`・`IsReloading`・`IsInfiniteAmmoEnabled`・`GetReloadProgress`。
- **結果の型**: `SHOT_PELLET_RESULT`（弾ごとのRay・命中・命中点・命中したColliderの情報）、`WEAPON_UPDATE_RESULT`（`didFire`・`pelletCount`・`pellets`）、`WEAPON_UPDATE_REQUEST`（`deltaTime`・`isAiming`・`isShootingAllowed`）。
- **契約**: ダメージの適用や敵の状態更新は担当しない。連射しない武器は、左クリックを押した瞬間を、先行入力の時間だけ覚える。リロードは、`R` キーと、弾切れ（射撃が許可されている間）で始まる。武器の切替・購入・強化は担当しないが、予備弾薬の加算・性能値の差し替え・持ち替えた時の弾薬の復元は、受け付ける。
- **乱数**: `std::mt19937`（固定の初期値）。再現性は不要という理由が、コメントにある。

### 2.3 ShotController

- **役割**: 射撃の更新（弾薬・連射・リロードの進行と、命中判定の結果の反映）と、命中表示を担当する。`WeaponSystem` を所有する。敵レイヤーへ命中した場合に、敵へダメージと怯みを与える。弾道の終点を、Collisionの可視化へ伝える（`Debug` 構成だけ）。
- **主なAPI**: `Initialize(links)`（`[[nodiscard]]`）、`Uninit`、`Reset`、`Update(gameplayDeltaTime)`、`UpdateHitMarker(deltaTime)`、`CancelReload`、`EquipWeapon(type)`・`EquipWeapon(type,data)`、`ApplyUpgradedData`、`SetAmmo`、`AddReserveAmmo`、`ToggleInfiniteAmmo`、`SetFlinchScale`、`ActivateDamageBoost(damageScale,durationSeconds)`、`TryTakeShotResult(outResult)`（`[[nodiscard]]`）、`GetWeaponSystem`・`GetEquippedWeaponType`・`IsHitMarkerActive`・`IsInfiniteAmmoEnabled`・`IsDamageBoostActive`。
- **`SHOT_CONTROLLER_LINKS`**: `playerController`・`camera`・`inputSystem`・`collisionWorld`・`enemyManager`・`playerCombat`・`collisionDebugView`（`_DEBUG` のときだけ）。1つでも欠けていると、`Initialize` は何も登録せず `false`。
- **契約**: 発射した更新の結果（弾ごとの方向・命中点）を、1回分だけ保持し、`TryTakeShotResult` で取り出させる（演出の生成に使う）。特殊強化の効果（怯み時間の倍率、ジャスト回避の後のダメージの増加）は、呼出側から受け取る。強化の取得数は管理しない。武器の切替の入力・所持・購入・強化の段階の管理は、`ShopFlow`（06-8）が行う。
- **依存**: `WeaponSystem.h` だけをincludeする。

### 2.4 WeaponInventory・WeaponUpgrade

- **`WeaponInventory`**: 所持している武器の記録と、武器ごとの強化の段階・強化に使った費用・持ち替えで保存した弾薬を持つ。`Initialize`（拳銃だけを所持）、`TryAdd`・`TryRemove`・`TryUpgrade(type,itemIndex,price)`（いずれも `[[nodiscard]]`）、`SaveAmmo`、`AddSavedReserve`、`IsOwned`・`CanRemove`・`FindFirstOwnedIndex`・`GetUpgradeLevels`・`GetUpgradeLevel`・`GetUpgradeSpent`・`HasSavedAmmo`・`GetSavedAmmo`・`GetCount`・`IsFull`。所持数は、1丁以上、2丁以下（`WEAPON_INVENTORY_TABLE`）。
- **`WeaponUpgrade`**: 強化の5項目（威力・連射速度・反動抑制・リロード速度・装弾数）と、段階の上限（3）、項目名、基本の価格（60・60・50・40・50）、段階あたりの効果の割合、`GetPrice(itemIndex,currentLevel)`。`BuildUpgradedWeaponData(baseData,levels)` が、強化後の性能値を返す。`WEAPON_UPGRADE_LEVELS` は、5項目の段階の配列。
- **契約**: どちらも、購入・売却・強化の判断、武器の装備、弾薬の消費は担当しない。呼出側が、流れを行う。

## 3. Reward

- **`RewardController`**: 部屋のクリア（`ROOM_PHASE` が、戦闘中から出口の開放へ変わった更新）で、報酬選択へ入り、カードを選ぶと抜ける。報酬（特殊強化）の取得数を持つ。
- **主なAPI**: `Initialize`、`Reset`、`Update(currentPhase,cursorCanvasPosition,isClickTriggered,keyChoiceIndex)`（`[[nodiscard]]`。`REWARD_UPDATE_RESULT`: `e_NONE`・`e_STARTED`・`e_FINISHED`）、`UpdateInputGuard(isLeftButtonPressed)`（`[[nodiscard]]`）、`IsSelecting`・`GetHoveredIndex`・`GetLastChosenIndex`・`WasLastChoiceCapped`・`GetAcquiredCounts`・`GetSuppressiveFlinchScale`・`GetCounterDodgeDamageScale`・`GetFollowUpDamageScale`。
- **`REWARD_TABLE`**: 報酬の種類（`REWARD_TYPE`: 制圧射撃・回避反撃・殴打追撃）、レベルの上限（3）、上限に達した場合の通貨（50）、レベルごとの効果の倍率の表、効果の時間（回避反撃4.0秒、殴打追撃5.0秒）、カードの見出しと説明（`REWARD_DEFINITION`）。
- **契約**: カードの当たりとホバーは `UIButton` で判定する。時間の停止・入力の切替・画面の表示は、呼出側が行う。選び終えた直後の入力は、`UpdateInputGuard` で、左クリックが離されるまで止める。強化の効果を使う側（`ShotController`・`PlayerCombatController`）へ値を渡すのは、呼出側が行う。

## 4. Shop

- **`ShopController`**: 武器と弾薬の購入・武器の売却・武器の強化を行う画面の、開閉・ページ・ボタンの当たりとホバー・各操作ができる状態の判定を管理する。価格の表（`SHOP_TABLE`）も持つ。
- **主なAPI**: `Initialize`、`Close`、`Open`、`Update(input,context,inventory)`（`[[nodiscard]]`。`SHOP_UPDATE_RESULT` を返す）、`IsOpen`・`GetPage`・`GetHoveredIndex`・`GetLastPurchaseIndex`・`GetRowStates`・`GetSellPrices`・`GetAmmoStates`・`GetUpgradeStates`。
- **型**: `SHOP_PAGE`（`e_TRADE`・`e_UPGRADE`）、`SHOP_ROW_STATE`、`SHOP_AMMO_STATE`、`SHOP_UPGRADE_STATE`、`SHOP_UPDATE_RESULT`（`e_PURCHASE_REQUESTED`・`e_SELL_REQUESTED`・`e_AMMO_PURCHASE_REQUESTED`・`e_UPGRADE_REQUESTED`・`e_CLOSED`）、`SHOP_INPUT`（カーソル・クリック・キー）、`SHOP_CONTEXT`（所持額・装備中の武器・武器ごとの予備弾薬）。
- **`SHOP_TABLE`**: 武器の行数（4）、強化の行数（5）、ボタンの数（15）、武器の価格（40・100・100・150）、売却の基本の価格（20・50・50・75）、`GetSellPrice(weaponIndex,upgradeSpent)`（基本の価格＋強化費用の半分）、弾薬1回の購入の数・価格・予備弾薬の上限、`IsButtonOnPage`。
- **契約**: 通貨の増減・武器の所持と強化の記録・武器の装備・弾薬の加算・画面の表示・時間の停止は担当しない。購入・売却・強化が決まったことを、結果として呼出側へ返す。売却は、同じボタンを2回押して確定する。

## 5. 既知の差異（Headerの記述と現行コード）

| 場所 | 内容 | 対応の工程 |
|---|---|---|
| `ShopController.h` | `SHOP_AMMO_STATE::e_NOT_EQUIPPED` が、「現在は発生しない。HUDの文字の整理（`GameHud.cpp`）で、この値の参照を外してから、削除する」という、削除待ちの値 | 参照を外した後に削除（参照の有無は、`GameHud.cpp`・`GameHudShop.cpp` を、検索して確認する。コメントの `GameHud.cpp` は、実際のcpp名と一致する） |
| `WeaponTable.h`・`WeaponInventory.h`・`RewardController.h`・`ShopController.h` | コメントが、「企画書」の記述を根拠にしている箇所が複数ある（企画書の記述との照合は、Headerからは確認できない） | 確認（コメントの根拠の方針） |
| `Reward`・`Shop` | `UIButton`・`UILayout` の大文字のincludeが、実際のファイル名（`UiButton.h`・`UiLayout.h`）と、大文字小文字が違う | M39（ファイル名の改名） |
| `WeaponTable.h`・`PlayerSuite.h`（06-5） | `FPSCamera.h` の大文字のincludeが、実際のファイル名（06-1の `FpsCamera.h`）と、大文字小文字が違う | M39（ファイル名の改名） |
