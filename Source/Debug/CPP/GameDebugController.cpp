#include "../H/GameDebugController.h"

// デバッグ操作の反映、直近の判定結果の記録、デバッグUIの情報の組立と描画を実装する。

//========= Windows インクルード=========
#include <windows.h> // VK_F3・VK_F5・VK_F6・VK_F9・VK_F11・VK_INSERTの仮想キーコードで、デバッグ操作のキーを指定する。

//========= Debug インクルード=========
#include "Debug/H/CollisionDebugView.h"
#include "Debug/H/GameDebugUI.h"

//========= Framework インクルード=========
#include "Framework/Etc/H/Logger.h"
#include "Framework/Input/H/InputSystem.h"

//========= Scene インクルード=========
#include "Scene/Common/Combat/H/CombatTable.h"
#include "Scene/Common/Combat/H/PlayerCombatController.h"
#include "Scene/Common/Combat/H/TimeScaleController.h"
#include "Scene/Common/Enemy/H/Enemy.h"
#include "Scene/Common/Enemy/H/EnemyController.h"
#include "Scene/Common/Enemy/H/EnemyManager.h"
#include "Scene/Common/Player/H/HealItems.h"
#include "Scene/Common/Player/H/PlayerController.h"
#include "Scene/Common/Player/H/PlayerHealth.h"
#include "Scene/Common/Stage/H/RoomController.h"
#include "Scene/Common/Weapon/H/ShotController.h"

// 参照先の検査に使う補助関数をまとめる。
namespace
{
  //========= 参照先の検査=========
  // 参照先が全て揃っているかを調べる。欠けている場合は、以後の更新で空の参照を使ってしまう。
  // links: 調べる参照先。
  // 戻り値: 全て揃っていればtrue。
  bool HasAllLinks(const GAME_DEBUG_CONTROLLER_LINKS& links)
  {
    return links.inputSystem != nullptr && links.collisionDebugView != nullptr && links.playerController != nullptr && links.playerHealth != nullptr &&
      links.healItems != nullptr && links.playerCombat != nullptr && links.roomController != nullptr && links.enemyController != nullptr &&
      links.shotController != nullptr && links.timeScale != nullptr;
  }
}

//========= 初期化・終了関数=========
// 参照先を登録する。
bool GameDebugController::Initialize(const GAME_DEBUG_CONTROLLER_LINKS& links)
{
  // 参照先が1つでも欠けている場合は、何も登録せず失敗を返す。
  if(!HasAllLinks(links)){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_SCENE,L"GameDebugControllerの参照先の登録に失敗しました。");
    return false;
  }

  // 参照先を、まとめて登録する。以後の更新と描画は、この参照先を使う。
  m_links = links;
  return true;
}

// 参照先を手放す。
void GameDebugController::Uninit()
{
  m_links = GAME_DEBUG_CONTROLLER_LINKS{};
}

// 直近の判定結果を、初期状態へ戻す。
void GameDebugController::Reset()
{
  m_lastJudgeResult = DODGE_JUDGE_RESULT::e_NONE;
}

//========= 更新関数=========
// F3・F5・F6・F9・Insertのデバッグ操作を反映し、F11が押されたかを返す。
bool GameDebugController::UpdateCommands()
{
  // F3が押された瞬間は、Collision可視化の表示を反転する。Capture解除中も切り替えられるよう、呼出側はCaptureの判定より前に呼ぶ。
  if(m_links.inputSystem->IsKeyTriggered(VK_F3)) m_links.collisionDebugView->ToggleVisible();

  // F5が押された瞬間は、HPバーと低HP警告の確認のため、プレイヤーへ確認用のダメージを与える。ヒットストップや怯みは与えない。
  if(m_links.inputSystem->IsKeyTriggered(VK_F5)) m_links.playerHealth->ApplyDamage(COMBAT_TABLE::ns_DEBUG_DAMAGE);

  // F6が押された瞬間は、プレイヤーのHPを満タンへ戻す。
  if(m_links.inputSystem->IsKeyTriggered(VK_F6)) m_links.playerHealth->HealFull();

  // F9が押された瞬間は、デバッグ用に、一撃で敵を倒す設定を切り替える。Capture解除中も切り替えられるよう、呼出側はCaptureの判定より前に呼ぶ。
  if(m_links.inputSystem->IsKeyTriggered(VK_F9)) m_links.playerCombat->ToggleOneHitKill();

  // Insertが押された瞬間は、デバッグ用に、弾薬を消費せずに撃ち続けられる設定を切り替え、切替後の状態をログへ記録する。
  // F10はWindowsのメニュー操作、F12はデバッガーの中断に使われるため、割り当てない。
  if(m_links.inputSystem->IsKeyTriggered(VK_INSERT)){
    m_links.shotController->ToggleInfiniteAmmo();
    Logger::Write(e_LogLevel::e_INFO,e_LogCategory::e_SCENE,
                  m_links.shotController->IsInfiniteAmmoEnabled() ? L"弾薬を消費しない設定を有効にしました。" : L"弾薬を消費しない設定を無効にしました。");
  }

  // F11が押された瞬間かを返す。現在のウェーブの敵を倒す処理は、敵の処理を持つ呼出側が行う。
  return m_links.inputSystem->IsKeyTriggered(VK_F11);
}

//========= 描画関数=========
// デバッグUIに表示する値を集めて描画する。
void GameDebugController::DrawUI(bool hasWaveSpawnFailed)
{
  // 表示する先頭の敵を取得し、プレイヤー・回復アイテム・部屋の状態を集める。
  auto& first_enemy = m_links.enemyController->GetEnemyManager().GetFirstEnemy();
  GAME_DEBUG_INFO debug_info{};
  debug_info.playerPosition = m_links.playerController->GetPosition();
  debug_info.playerHP = m_links.playerHealth->GetCurrentHP();
  debug_info.playerMaxHP = m_links.playerHealth->GetMaxHP();
  debug_info.actionState = m_links.playerController->GetActionState();
  debug_info.isInvincible = m_links.playerController->IsInvincible();
  debug_info.isPlayerFlinching = m_links.playerController->IsFlinching();
  debug_info.healItemCount = m_links.healItems->GetCount();
  debug_info.roomNumber = m_links.roomController->GetRoomNumber();
  debug_info.waveNumber = m_links.roomController->GetWaveNumber();
  debug_info.roomPhase = m_links.roomController->GetPhase();
  debug_info.hasWaveSpawnFailed = hasWaveSpawnFailed;
  debug_info.isOneHitKillEnabled = m_links.playerCombat->IsOneHitKillEnabled();

  // 先頭の敵の状態と、命中表示・ヒットストップ・スロー・直近の判定結果の状態を集める。
  debug_info.isEnemyAlive = first_enemy.IsAlive();
  debug_info.enemyHP = first_enemy.GetCurrentHP();
  debug_info.enemyMaxHP = first_enemy.GetMaxHP();
  debug_info.isEnemyFlinching = first_enemy.IsFlinching();
  debug_info.isEnemyKnockedDown = first_enemy.IsKnockedDown();
  debug_info.isHitMarkerActive = m_links.shotController->IsHitMarkerActive();
  debug_info.isCaptureEnabled = m_links.inputSystem->IsMouseCaptureEnabled();
  debug_info.isHitStopActive = m_links.timeScale->IsHitStopActive();
  debug_info.isSlowMotionActive = m_links.timeScale->IsSlowMotionActive();
  debug_info.lastJudgeResult = m_lastJudgeResult;

  // Collision可視化の状態を集め、デバッグUIへ渡す。
  debug_info.isCollisionDebugVisible = m_links.collisionDebugView->IsVisible();
  debug_info.hasRayHit = m_links.collisionDebugView->HasRayHit();
  debug_info.rayHitLayer = m_links.collisionDebugView->GetRayHitInfo().layer;
  debug_info.rayHitDistance = m_links.collisionDebugView->GetRayHit().distance;
  GameDebugUI::Draw(debug_info);
}