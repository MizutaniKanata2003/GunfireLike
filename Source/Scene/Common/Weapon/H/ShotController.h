#pragma once

// 射撃の更新（弾薬・連射・リロードの進行と、命中判定の結果の反映）と、命中表示を担当する。
// 武器1丁の状態はWeaponSystemが持ち、このクラスが所有する。弾道の終点をCollisionの可視化へ伝え（Debug構成だけ）、敵レイヤーへ命中した場合に、敵へダメージと怯みを与える。
// 発射した更新の結果（弾ごとの方向・命中点）は、演出などの呼出側が取り出せるよう、1回分だけ保持する。
// 武器の装備、購入した予備弾薬の加算、持ち替えた時の弾薬の復元、強化後の性能値への差し替えを受け付ける。装備中の武器の種類（WEAPON_TYPE）も保持し、呼出側が取り出せるようにする。武器の切替の入力・所持・購入・強化の段階の管理は担当しない（ShopFlowが行う）。
// 特殊強化の効果（敵へ与える怯み時間の倍率、ジャスト回避の後の射撃ダメージの増加）は、呼出側から受け取る。強化の取得数は管理しない。
// プレイヤーの動作の更新・視線の更新・近接攻撃・敵の行動・ヒットストップの管理は担当しない。

//========= Scene インクルード=========
#include "Scene/Common/Weapon/H/WeaponSystem.h"

//========= 前方宣言=========
#ifdef _DEBUG // Debug構成だけで使う型。
class CollisionDebugView;
#endif // _DEBUG
class CollisionWorld;
class EnemyManager;
class FpsCamera;
class InputSystem;
class PlayerCombatController;
class PlayerController;

// ShotControllerが借用する参照先をまとめる。参照先は、Uninitまで有効であること。
struct SHOT_CONTROLLER_LINKS
{
  // 構え・射撃の可否の読み取り元となるプレイヤー。読み取りだけを行う。
  const PlayerController* playerController{};
  // 発射の始点と方向の取得元で、発射時に反動を加える先となるカメラ。視線と位置を、先に更新しておくこと。
  FpsCamera* camera{};
  // 左クリック（射撃）とRキー（リロード）の取得元。読み取りだけを行う。
  const InputSystem* inputSystem{};
  // 命中判定を行うCollisionWorld。敵が死亡する際にColliderを解除するため、読み取り専用ではない。
  CollisionWorld* collisionWorld{};
  // 命中した敵の検索と、ダメージの反映先となる敵の所有者。
  EnemyManager* enemyManager{};
  // 一撃で倒す設定を反映した、プレイヤーの攻撃のダメージの取得元。読み取りだけを行う。
  const PlayerCombatController* playerCombat{};
#ifdef _DEBUG // Debug構成だけで使う通知先。
  // 弾道の終点の通知先。Debug構成では、1つでも欠けると登録に失敗する。
  CollisionDebugView* collisionDebugView{};
#endif // _DEBUG
};

// 射撃を更新し、命中した敵へダメージと怯みを与え、命中表示の時間を管理する。
class ShotController final
{
public:
  //========= 初期化・終了関数=========
  // 参照先を登録し、使用中の武器の反動の設定をカメラへ渡す。
  // links: 借用する参照先。1つでも欠けている場合は何も登録しない。
  // 戻り値: 全ての参照先が揃っていて登録できたらtrue。
  [[nodiscard]] bool Initialize(const SHOT_CONTROLLER_LINKS& links);
  // 参照先を手放す。未初期化でも、繰り返しても呼出可能。
  void Uninit();
  // 初期武器（拳銃）を、満タンの弾薬で装備し直し、命中表示を消し、取り出していない発射の結果を捨て、怯み時間の倍率とダメージの増加を通常へ戻す。参照先は変えない。
  void Reset();

  //========= 更新関数=========
  // ダメージの増加の残り時間を進め、射撃・リロードを更新して、弾が敵へ命中していればダメージと怯みを与える。Initialize成功後に呼ぶ。
  // 発射した更新では、その結果を、TryTakeShotResultで取り出せるよう保持する。
  // gameplayDeltaTime: ヒットストップを反映した経過時間。単位は秒。
  void Update(float gameplayDeltaTime);
  // 命中表示の残り時間を進める。Captureやヒットストップに関係なく毎フレーム呼ぶ。
  // deltaTime: この更新で進める経過時間。単位は秒。実時間。
  void UpdateHitMarker(float deltaTime);
  // リロードを途中でやめる。弾は補充しない。殴打など、リロードをキャンセルする動作から呼ぶ。
  void CancelReload() { m_weaponSystem.CancelReload(); }
  // 武器を、表の基本の性能値で装備する。武器の強化は反映されない。弾薬は、装備した武器の初期値になる。弾薬を消費しないデバッグ設定は、引き継ぐ。装備した種類を保持する。
  // weaponType: 装備する武器の種類。表の範囲内であること。
  void EquipWeapon(WEAPON_TYPE weaponType);
  // 武器を、指定した性能値（強化後の値など）で装備する。武器の性能値と、カメラの反動の設定を切り替える。弾薬は、渡した性能値の装弾数で満タンになり、予備弾薬は、性能値の初期値になる。弾薬を消費しないデバッグ設定は、引き継ぐ。装備した種類を保持する。
  // weaponType: 装備する武器の種類。表の範囲内であること。反動の設定は、この種類の表の値を使う。
  // weaponData: 装備する性能値。この武器の、強化を反映した値であること。値をコピーする。
  void EquipWeapon(WEAPON_TYPE weaponType,const WEAPON_DATA& weaponData);
  // 使用中の武器の性能値を、強化後の値へ差し替える。弾薬とリロードの進行は、引き継ぐ。装備中の種類は変わらない。
  // weaponData: 差し替える性能値。使用中の武器の、強化を反映した値であること。
  void ApplyUpgradedData(const WEAPON_DATA& weaponData) { m_weaponSystem.ReplaceWeaponData(weaponData); }
  // 使用中の武器の装填弾数と予備弾薬を、指定した値へ設定する。持ち替える前に保存した弾薬を、装備の直後に戻すために使う。
  // magazineAmmo: 設定する装填弾数。
  // reserveAmmo: 設定する予備弾薬の数。
  void SetAmmo(int magazineAmmo,int reserveAmmo) { m_weaponSystem.SetAmmo(magazineAmmo,reserveAmmo); }
  // 使用中の武器の予備弾薬を増やす。弾薬の購入の効果。上限を超える分は加えない。
  // amount: 増やす弾数。
  // maxReserve: 予備弾薬の上限。
  // 戻り値: 実際に加えた弾数。0以上。
  int AddReserveAmmo(int amount,int maxReserve) { return m_weaponSystem.AddReserveAmmo(amount,maxReserve); }
  // デバッグ用に、弾薬を消費しない設定を切り替える。
  void ToggleInfiniteAmmo() { m_weaponSystem.ToggleInfiniteAmmo(); }
  // 射撃で敵へ与える怯み時間の倍率を設定する。特殊強化（制圧射撃）の効果。ResetやUninitでは引き継がないため、呼出側が毎回の更新で渡す。
  // flinchScale: 怯み時間の倍率。1.0で通常。正の値であること。
  void SetFlinchScale(float flinchScale) { m_flinchScale = flinchScale; }
  // 一定時間、射撃のダメージを増やす。特殊強化（回避反撃）の効果で、ジャスト回避の時に呼ぶ。すでに増えている最中なら、倍率と時間を、新しい値へ置き換える（時間の延長ではない）。
  // damageScale: 射撃のダメージの倍率。1.0より大きい値。
  // durationSeconds: ダメージが増える時間。単位は秒。プレイヤー側の時間（ヒットストップを反映した時間）で数える。
  void ActivateDamageBoost(float damageScale,float durationSeconds)
  {
    m_damageBoostScale = damageScale;
    m_damageBoostRemainingSeconds = durationSeconds;
  }
  // 発射した更新の結果（弾ごとの方向・命中点）を、1回だけ取り出す。取り出すと、保持している結果は捨てる。演出の生成に使う。
  // outResult: 取り出した結果の書込み先。発射していない場合は、変更しない。
  // 戻り値: 前回の取り出しの後に、発射があったらtrue。なければfalse。
  [[nodiscard]] bool TryTakeShotResult(WEAPON_UPDATE_RESULT& outResult);

  //========= Getter関数=========
  // 武器の読み取り専用参照を返す。HUDの弾薬・リロード表示に使う。戻り値の参照は、このControllerの寿命を超えて保持しない。
  [[nodiscard]] const WeaponSystem& GetWeaponSystem() const { return m_weaponSystem; }
  // 装備中の武器の種類を返す。値は表（WEAPON_TABLE::ns_WEAPONS）の添字と同じ。強化で性能値が変わっても、種類は変わらない。
  [[nodiscard]] WEAPON_TYPE GetEquippedWeaponType() const { return m_equippedWeaponType; }
  // 直近の命中を表示中かを返す。
  [[nodiscard]] bool IsHitMarkerActive() const { return m_hitMarkerRemainingSeconds > 0.0f; }
  // 弾薬を消費しないデバッグ設定が有効かを返す。
  [[nodiscard]] bool IsInfiniteAmmoEnabled() const { return m_weaponSystem.IsInfiniteAmmoEnabled(); }
  // ジャスト回避の後の、射撃のダメージの増加が、効いている最中かを返す。
  [[nodiscard]] bool IsDamageBoostActive() const { return m_damageBoostRemainingSeconds > 0.0f; }

private:
  //========= 参照先=========
  // 構え・射撃の可否の読み取り元。非所有。未登録はnullptr。
  const PlayerController* m_playerController{};
  // 発射の始点・方向と、反動の加算先。非所有。未登録はnullptr。
  FpsCamera* m_camera{};
  // 射撃・リロードの入力の取得元。非所有。未登録はnullptr。
  const InputSystem* m_inputSystem{};
  // 命中判定とColliderの解除に使うCollisionWorld。非所有。未登録はnullptr。
  CollisionWorld* m_collisionWorld{};
  // 敵の検索とダメージの対象。非所有。未登録はnullptr。
  EnemyManager* m_enemyManager{};
  // ダメージの取得元。非所有。未登録はnullptr。
  const PlayerCombatController* m_playerCombat{};
#ifdef _DEBUG // Debug構成だけで使う通知先。
  // 弾道の終点の通知先。非所有。未登録はnullptr。
  CollisionDebugView* m_collisionDebugView{};
#endif // _DEBUG

  //========= 射撃の状態=========
  // 弾薬・連射・リロード・射撃判定を管理する武器。
  WeaponSystem m_weaponSystem{};
  // 装備中の武器の種類。Resetで拳銃になり、EquipWeaponで装備した種類になる。
  WEAPON_TYPE m_equippedWeaponType{WEAPON_TYPE::e_PISTOL};
  // 直近の命中を表示する残り時間。単位は秒。0より大きい間、命中した旨を表示する。
  float m_hitMarkerRemainingSeconds{};
  // 取り出していない、発射した更新の結果。didFireがtrueの間だけ有効で、TryTakeShotResultで取り出すと、発射なしの状態へ戻る。
  WEAPON_UPDATE_RESULT m_pendingShotResult{};

  //========= 特殊強化の効果=========
  // 射撃で敵へ与える怯み時間の倍率。1.0で通常。特殊強化（制圧射撃）で大きくなる。
  float m_flinchScale{1.0f};
  // ジャスト回避の後の、射撃のダメージの倍率。残り時間が0より大きい間だけ、使う。
  float m_damageBoostScale{1.0f};
  // ジャスト回避の後の、射撃のダメージの増加の残り時間。単位は秒。0以下なら、増えていない。
  float m_damageBoostRemainingSeconds{};
};