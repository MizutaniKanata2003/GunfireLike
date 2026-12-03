# GameScene 規約照合・コメント点検（M10-1〜M10-4の範囲。2026-12-03、M22の規約チェックの結果と照合済み）

作成日: 2026-12-03 / 基準: GitHub `MizutaniKanata2003/GunfireLike` ブランチ `ShadowTask`（基準コミットSHAは未確定）
照合した規約: 規約01_運用ルール_v2.0（2026-12-01）、規約02_コーディング規約_v2.0、規約03_命名規則_v2.0。規約02は、2026-12-03に、9節へ「コメントに書かない内容」を追加した。
本書は点検の記録であり、コード・企画書・規約の変更を含まない。対応は、ユーザーの承認後に、別タスクとして行う。

## 0. 対象・方法・限界

### 読み込んだファイル
- `Source/Scene/GameScene/` の全26ファイル（CPP 12・H 14）。
  - CPP: `EconomyController`、`EffectController`、`GameHud`、`GameHudScreenEffect`、`GameHudShop`、`GameRenderer`、`GameScene`、`GameSession`、`SessionDamageFlow`、`SessionEconomyFlow`、`ShopFlow`、`WeaponView`
  - H: `EconomyController`、`EffectController`、`GameHud`、`GameHudScreenEffect`、`GameHudStyle`、`GameInputHelper`、`GameRenderer`、`GameScene`、`GameSession`、`RunController`、`SessionDamageFlow`、`SessionEconomyFlow`、`ShopFlow`、`WeaponView`
- 周辺: `main.cpp`、`SceneManager.cpp`、M10-2〜M10-4で読んだ Player・Combat・Enemy・Stage・Weapon・Shop・Reward の各ファイル。
- 3規約の全文。

### 照合できていないこと
- ビルド・実機は未実施。
- 関連ファイル（`LoadingScreen`・`FadeOverlay`・`GameDebugController`・`UiLayout` など）は未読のため、これらに起因する点は含まない。
- 1行180文字以内、タブ文字、includeの用途コメントは、初版では未測定だった。M22の規約チェック（`rules.csv`）で測定し、`GameScene/` に、F1・F2・I1〜I3の該当がない（7章）。`DirectX::` の有無は、測定していない。
- 「既存差異」は、規約の改訂（2026-12-01）より前に書かれたコードの差である（規約01の4章: 改訂は、既存コードへの適用済みを意味しない）。今回の追加違反と区別するため、各項目に区分を付けた。
- `rules.csv` の `GameScene/` の行のうち、B1・C1・H1・H2の全件は、確認していない（レポートの一覧は、各規則の先頭12件だけ）。

### 重要度
- 高: 利用者に見える挙動、または規約の明確な違反。
- 中: 実態と合わないコメント、設計上の弱点、判断が要る点。
- 低: 整形・表記の差。

## 1. 挙動・設計に関わる点（要判断を含む）

| ID | 重要度 | 内容 | 根拠 | 対応案 |
|---|---|---|---|---|
| A1 | 高 | 銃の調整画面（ImGuiの「Weapon View (tuning)」）が、通常のプレイ中に常に出る | `GameRenderer::DrawWeaponView` が、毎フレーム `m_weaponView.DrawTuningUi()` を呼ぶ。コメントは「表示の位置が決まったら、この呼出しを削除する」。`WeaponView::Prepare` は、位置を「確認済みの値」へ設定している | 呼出しを削除するか、`Source/Debug/` へ移して、キーで切り替える。挙動が変わるため、承認が必要 |
| A2 | 中 | 死亡後のやり直しは、新しい `GameScene` を作るため、読込（銃約10秒＋敵のモデル）を毎回やり直す | `GameScene::Update` の `e_RETRY` → `RequestSceneChange<GameScene>()`。`GameSession::GetInitStepWeight` のコメントは、銃4種で約10秒 | 読込後の `GameSession` を保持して再初期化する案がある。判断が必要 |
| A3 | 中 | ボスが、コード上は転倒の対象になる | `Enemy::ApplyKnockdown` が除外するのは、範囲攻撃型だけ。殴打・スライディングの呼出し側（`PlayerCombatController.cpp`）にも、ボスの除外がない。企画書は「ボスは転倒しない」 | 実機で確認し、企画書に合わせるか、仕様を変えるかを判断する |
| A4 | 中 | 装備中の武器を、表示名の文字列ポインターの比較で判別している | `ShopFlow.cpp` の `FindWeaponIndex` と、`WeaponView::SelectWeapon` の2か所に同じ判別がある。`WEAPON_DATA` が、自分の種類（`WEAPON_TYPE`）を持たない | `ShotController` が、装備中の `WEAPON_TYPE` を保持して返す形にする（重複の解消にもなる） |
| A5 | 低 | 画面効果の濃さを、描画関数の中で、実時間（`std::chrono`）で進めている | `GameHudScreenEffect::DrawOverlays` → `MeasureDeltaSeconds`。規約01の3章8節「Draw中のゲーム進行変更」に当たる可能性がある（ゲームの進行には影響しない、見た目だけの状態） | 現状の仕様として記載するか、更新関数へ分けるかを判断する |
| A6 | 低 | ボスの撃破報酬が0（表にない） | `ECONOMY_TABLE::ns_KILL_REWARDS` が、接近型・射撃型・範囲攻撃型の3つだけ。`GetKillReward` は、範囲外を0にする | 企画書の「ボスの報酬」との差。判断が必要 |
| A7 | 低 | 報酬選択の案内文が、カードの数と独立している | `GameHud.cpp` の `L"CLICK A CARD  (OR PRESS 1 / 2 / 3)"` が固定文字列。`REWARD_TABLE::ns_CARD_COUNT` は3 | ショップの案内（`BuildTradeGuideText`）のように、数から作る |
| A8 | 低 | 初期化の工程の範囲の計算が、2か所にある | `GameSession::GetInitStepWeight` と `RunInitStep` が、同じ範囲の計算（`model_count`・`weapon_end`）を、別々に持つ。`GetInitStepCount` に、固定値の `+ 4` がある | 工程の表（種類・重み）を1つ作り、両方がそれを使う |

## 2. 古い・実態と合わないコメント

| ID | 場所 | 現在の記述 | 実態 |
|---|---|---|---|
| B1 | `ShopFlow.h` の `SHOP_FLOW_INPUT::numberKeyIndex` | 売買のページは、武器と弾薬のボタン（6個） | 武器4＋弾薬4で8個（`ns_UPGRADE_BUTTON_OFFSET` = 行数×2） |
| B2 | `SessionEconomyFlow.cpp` の `UpdateReward` | 回避反撃は、GameSessionのStartJustDodgeEffectsが渡す | `SessionDamageFlow::StartJustDodgeEffects` が渡す |
| B3 | `StageController.h` | 3部屋×2ウェーブの進行状態 | 4部屋（ウェーブ数は2・2・2・1） |
| B4 | `EnemyRangedBehavior.h`、`EnemyAreaBehavior.h`、`BossController.h` | 接近型の追従（2.4）より遅い | `ENEMY_APPROACH::ns_SPEED` は0.6（モデルの歩きから求めた速度が優先） |
| B5 | `EnemyWaveTable.h` の `ENEMY_KIND::e_BOSS` | 行動は、F4で追加するまで、立ったまま動かない | `BossController` が実装済み |
| B6 | `main.cpp` の `WinMain` | 13.1の例外 | 13.1に個別の例外はない。根拠は13.10（`main.cpp` の例外）。M22のT7が、`main.cpp:101` を検出している |
| B7 | `PlayerCombatController.cpp`、`GameScene.h` | 13.8の例外 | 13.10は個別の例外を認めない。重複は解消が必要（C6）。M22のT7が、`PlayerCombatController.cpp:27` と `GameScene.h:23` を検出している |
| B8 | `ShopController.h` の `SHOP_AMMO_STATE::e_NOT_EQUIPPED` | 現在は発生しない。参照を外してから削除する | `GameHudShop.cpp` の `GetAmmoButtonLabel` に、参照（`EQUIP FIRST`）が残る |
| B9 | `GameScene.h` | 将来、次のSceneへ渡す値が必要になった場合の取得関数も、このクラスへ追加する | 先回りの拡張点（規約02の13.4）。削除する。M22のT6が、`GameScene.h:4` を検出している |
| B10 | `GameScene.h` | クリア後の遷移先 | 実際は `ResultScene` |
| B11 | `WeaponView.cpp` の `DrawTuningUi` | 従来のスライダーの範囲には制限しない | 「従来」の参照先がない。調整画面そのものが、A1の対象 |
| B12 | `WeaponView.cpp` の無名namespace | `ns_TUNING_SCALE_MIN`・`ns_TUNING_SCALE_MAX`・`ns_TUNING_ROTATION_LIMIT_DEGREES`・`ns_TUNING_OFFSET_LIMIT`・`ns_QUARTER_TURN_DEGREES`・`ns_HALF_TURN_DEGREES` | 同ファイル内に使用箇所がない（未使用の定数の可能性） |
| B13 | `GameSession.cpp` | `CombatResolver.h`・`CombatTable.h` をinclude | 本文に参照がない（未使用includeの可能性。削除は、影響確認の後） |
| B14 | `Enemy.cpp` | 検証用の敵の状態の数値と色 | 「検証用」という位置づけは、現在の実装と合わない |
| B15 | `SessionDamageFlow.h` の `economyController` | 読み取りだけを行う | ポインターが `const` でない |

### 工程名・過去の経緯を指すコメント
読む人が、元の経緯を知らないと、意味が分からない。現行の仕様と数値の意味へ書き換える対象（規約02の9節「コメントに書かない内容」、2026-12-03の追加）。
- `WeaponTable.h`: 「D1より前の固定値」（M22のT5が、71・93行を検出）
- `StageLayout.h`: 「以前のStageFieldが持っていた配置」「H1bで」（T5が、4行を検出）
- `GameHudScreenEffect.h`、`SessionDamageFlow.h`、`SessionEconomyFlow.h`: 「…から、切り出したもの」
- `PlayerCombatController.cpp`: 「元のGameSceneと同じ順に」
- `PlayerActionTable.h`: 「旧DebugPlayer」
- `main.cpp`: 「既存の戻り値」「元の処理順」など、「既存」「元」への参照が多い（M22のT2が、`main.cpp` 7件を検出）

## 3. 規約違反

### C1 暫定的なコメント（規約02の9節・規約01の2章。今回の追加ではなく、12-01の改訂後の未適用）
「仮値」「企画書で未確定」「プレイ確認で調整する」などの記述がある。M22のT1（全体72件）の上位に、`GameHudScreenEffect.cpp` 6件が入る。
`ECONOMY_TABLE`（`Wallet.h`）、`REWARD_TABLE`（`RewardController.h`）、`RUN_TABLE`（`RunController.h`）、`EnemyTable.h`、`EnemyWaveTable.h`、`EnemyRangedBehavior.h`、`ExitDoor.h`、`WeaponUpgrade.h`、`GameHud.cpp`、`GameHudScreenEffect.cpp`、`GameHudStyle.h`、`EffectController.cpp`、`GameSession::GetInitStepWeight`（「見た目を確認して調整する」）。
これらの表の数値は、規約01の2章（数値が決まっていない項目に、値を作らない）にも関わる。数値を、承認済みにするか、未確定として扱うかの判断が必要（ユーザー記述: 仮値の数値は承認する）。

### C2 `{}` の省略（規約02の4節。12-01の改訂後の未適用）
本体が1文で、1行に収まる条件・繰り返しに、`{}` を付けている。M22のB1は、`GameHudShop.cpp` に6件を検出している（全体の上位3位）。
例: `GameHud::Draw`（報酬・ショップの `if`）、`GameHudShop.cpp` の `IsShopButtonPressable`、`EffectController::SpawnMuzzleFlash`、`EconomyController::UpdateKillRewards`、`GameInputHelper::FindTriggeredNumberKey`、`main.cpp` の `WM_QUIT` の `if`、`ShopFlow.cpp` の `FindWeaponIndex`。

### C3 条件・繰り返し・caseの先頭コメントの欠落（規約02の9節）
- `WeaponView.cpp`: `FindClipIndex` の `for` と `if`、`LogPoseBounds` の `for`（2つ）と `if`（2つ）。
- `GameHudScreenEffect.cpp`: `DrawSlideLines` と `DrawHitFlash` の `if(…<= 0.0f)return;`（直前のコメントが、別の処理の説明）。
- `switch` の `case`・`default` の直前にコメントがない（M22のC2。今回追加）: `GameHudShop.cpp` 3件、`ShopFlow.cpp` 1件。規約02の9節は、switchの各case・defaultの扱いの説明を求める（複数のラベルが同じ処理を共有する場合は、まとめて説明できる）。
- `GameScene.cpp` の `switch(m_session.Update(...))` の各caseには、コメントがある（適合）。

### C4 Headerに書く範囲（規約02の8節）
Headerに実装を書くのは、値を返す・代入するだけの1文のメソッドに限る。次のHeaderは、条件分岐・繰り返し・計算を含む関数を、Header内に持つ（M22のH2と、傾向が一致）。
`GameInputHelper.h`（2関数）、`RewardController.h`（`Update`・`UpdateSelection`・`UpdateInputGuard`）、`ShopController.h`（`Update`・`HandleButton`・`UpdateStates` など、約170行）、`WeaponInventory.h`、`WeaponUpgrade.h`（`BuildUpgradedWeaponData`）、`Wallet.h`、`HealItems.h`、`PlayerHealth.h`、`RunController.h`（`Update`）、`EnemyApproach.h`・`EnemyRangedBehavior.h`・`EnemyAreaBehavior.h`（移動の関数）。
cppへの移動は、別タスク（ファイル追加と、プロジェクト登録を伴う）。

### C5 空行・インデント
- `GameRenderer.cpp`: `LoadWeaponStep` の閉じ括弧の直後に、`//========= 描画関数=========` が続き、関数間の空行がない（規約02の7・8節）。
- `GameRenderer.h`: `Initialize`・`LoadWeaponStep`（一部）・`GetCollisionDebugView`・`GetEffectController` のコメント行が、4スペース（規約02の2節は、2スペース）。

### C6 重複（規約02の13.8。`Tools/CodeMetrics.py` の重複14件と照合済み）
`Tools/CodeMetricsOutput/CodeMetrics_Report.md` の7章（2026-12-03）の14件は、`コード指標_例外台帳.md` の3章と、行数・場所とも一致する。GameScene関連: #4（16行。`SessionDamageFlow.cpp:33`）、#6（13行。`GameScene.h:18`）、#8（12行。`SessionDamageFlow.cpp:23`）、#10（11行。`EffectController.cpp:98`）、#11（10行。`SessionEconomyFlow.cpp:34`）。
- `Link`・`Unlink` の、参照先の検査と登録の並び: `ShopFlow`・`SessionEconomyFlow`・`SessionDamageFlow`・`PlayerCombatController`・`GameRenderer`（`GameDebugController` を含む）。
- 水平移動のループ: `ENEMY_APPROACH::MoveToward`・`ENEMY_RANGED::Move`・`ENEMY_AREA::Approach`。
- 同値の定数: `ns_MAX_STEP_DISTANCE`（0.15）・`ns_MAX_UPDATE_SECONDS`（0.1）が3つのnamespaceにある。`GameScene.cpp` の `ns_FADE_SECONDS` と `SceneManager.cpp` の `ns_SCENE_FADE_DURATION_SECONDS`（どちらも0.35）。`GAME_HUD_STYLE` の `ns_TITLE_TEXT_COLOR` と `ns_CURRENCY_TEXT_COLOR`（同じ色）。
- `GameScene.h` と `TitleScene.h`・`ResultScene.h` の、IScene実装の骨組み（コメントで例外としている。B7）。

### C7 命名（規約03の3節・6節。既存差異。改名は別タスク）
略語を大文字にしていない名前がある。M22のN8（warn。略語の一覧は、規約03になく、ツールの仮定）が、`GameHud.h` に4件、`HudCanvas`・`HudRenderer` など `Hud` を含む型を、検出している。
- HUD: `GameHud`、`GameHudScreenEffect`、`HudSpriteRenderer`、`HudTextRenderer`、`HudCanvas`、`HUD_` 以外の `Hud` を含む型・ファイル名。
- UI: `UiButton`、`UiLayout`。
- FOV: `CameraFovController`、`GetFovDegrees`、`m_cameraFov`。
- HP: `m_hpFrameTexture`、`m_hpFillTexture`、`m_lowHpWarningTexture`。
- BGM: `PlayGameBgm`（`AudioSystem` の関数。M22のN8は、`AudioSystem.cpp` 6件・`AudioSystem.h` 6件を検出している）。

### C8 構造の基準への近さ（規約02の13節）
基準内だが、次の追加で超える可能性が高い。
- `GameSession`: メンバー変数14個（上限15）、`GameSession.cpp` 479物理行（上限500）。
- `GameHud`: メンバー変数14個（上限15）。
- `EnemyController.cpp` 486行、`Enemy.cpp` 481行（GameScene外）。

### C9 Sceneの本番コードが `Debug/` に依存している
`GameSession.h`・`GameRenderer.h`・`SessionDamageFlow.cpp` が、`Debug/H/GameDebugController.h`（`GameRenderer.h` は `Debug/H/CollisionDebugView.h`）をincludeし、確認用の攻撃の判定・判定結果の記録・デバッグUIの描画を、通常の更新・描画の流れから呼ぶ（M22のD2が、この3件と、`Scene/Common` の `ShotController.cpp` の1件を、検出している）。13.10の例外は、`Debug/` 以下のコード自体に限る。リリース構成で、デバッグ機能を外せる構造かの判断が必要。

### C10 測定していない項目（実現済み）
初版は、行幅180、includeの用途コメント、`DirectX::`、`{}` 省略の網羅を、目視では漏れるとして、`Tools/CodeMetrics.py` の拡張を提案した。M22（2026-12-03）で、行幅・タブ・includeの用途コメントと並び・`{}` の省略・先頭コメント・命名・依存の向きを、機械で検査する。`DirectX::` の有無は、検査していない。

### C11 Sceneの遷移先のinclude（M22のD1。判断済み）
`GameScene.cpp` が、`ResultScene.h`・`TitleScene.h` をincludeする（`RequestSceneChange<T>()` が、テンプレートで、遷移先の完全な型を必要とするため）。M22のD1が、2件を検出していたが、ユーザーの判断（2026-12-03、M24の案A）で、cppによる遷移先のSceneのHeaderのincludeは、許可する。`RuleChecks.py` 第4版で、D1から除く。

## 4. 05_現状リファレンスへの反映が必要な点
- 読込の開始: 読込の完了後、スペースを押すか、10秒経つと、暗転へ進む（`GameScene.h` の記述。`LoadingScreen` は未読）。05の「スペースの確認の後」は、不完全。
- ショップの操作: 売買のページは、数字キー1〜8（武器4・弾薬4）、Uでページ切替、Enterで閉じる。強化のページは、数字キー1〜5。売却は、同じボタンを2回押して確定する。報酬選択は、数字キー1〜3。
- HUD: 照準（構え中は小さく描く）、HPバー（低HPの閾値25%以下で赤）、弾薬、回復アイテム数、通貨、リロード進捗、低HP警告、スライディングの速度線、被弾の赤いフラッシュ、報酬選択・ショップの暗幕。
- 演出: マズルフラッシュ、命中の火花、撃破の破片、ジャスト回避の広がり、スライディングの砂煙（粒の最大数は64）。
- 一人称の銃: 武器ごとのFBX、待機の姿勢を止めたまま描く。調整画面が、常に表示される（A1）。
- やり直し: 新しい `GameScene` を作り、読込をやり直す（A2）。

## 5. 推奨する進め方
1. 承認が必要な判断: A1（調整画面）、A2（やり直しの読込）、A3（ボスの転倒）、A6（ボスの報酬）、C1（数値の承認）、C9（Debug依存）。
2. 承認が不要な文書・コメントの修正: B1〜B5、B8〜B10、B14〜B15（コードの挙動を変えない）。コードファイルが5つ以上になる場合は、規約01の2章により、タスクを分ける。
3. 別タスク: C2〜C5（整形・コメント）、C4（Headerの整理）、C6（重複の解消。例外台帳R1〜R9と対応）、C7（改名）。

ユーザー記述
判断が必要な所
アニメーションありだとどんな挙動をするかわからないので調整画面は今は残す
やり直しのモデル読み込みはすべてを破棄して最初からモデル読み込みをしているので銃モデルは破棄しないなど深堀して考えないといけない
ボスの転倒はなしに変更する
ボスの撃破報酬はボス実装時に決めていなかったので後で追加する
仮値の数値は承認します
Debugの依存はよくわからないので深堀の必要あり

## 6. M22の規約チェックとの照合（2026-12-03。`rules.csv`、`RuleChecks.py` 第3版）

| 規則 | `GameScene/` の該当（一覧で確認できた分） | 本書 |
|---|---|---|
| B1 | `GameHudShop.cpp` 6件 | C2と一致 |
| C2（case） | `GameHudShop.cpp` 3件、`ShopFlow.cpp` 1件 | C3（今回追加） |
| T1 | `GameHudScreenEffect.cpp` 6件ほか | C1と一致 |
| T6・T7 | `GameScene.h:4`（将来）・`GameScene.h:23`（例外） | B9・B7と一致 |
| N8 | `GameHud.h` 4件ほか | C7と一致 |
| D1 | `GameScene.cpp:14・15`（`ResultScene.h`・`TitleScene.h`） | C11（遷移先のinclude。許可） |
| D2 | `GameSession.h:8`・`SessionDamageFlow.cpp:6`・`GameRenderer.h:8` | C9（`GameRenderer.h` は、今回追加） |
| I4 | `GameHudShop.cpp:1`（第1・第2版のみ） | 誤検出（対応Headerを、別の名前で呼ぶcpp）。第3版で解消 |
| F1・F2・I1〜I3 | 該当なし | 適合（未測定だった項目） |
