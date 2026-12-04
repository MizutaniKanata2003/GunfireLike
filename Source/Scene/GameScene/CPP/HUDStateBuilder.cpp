#include "../H/HUDStateBuilder.h"

// HUDへ渡す状態の組立を実装する。

//========= Scene インクルード=========
#include "Scene/Common/Player/H/PlayerSuite.h"
#include "Scene/GameScene/H/EconomyController.h"
#include "Scene/GameScene/H/ShopFlow.h"

//========= 組立関数=========
// 現在の値から、HUDへ渡す状態を組み立てる。
GAME_HUD_STATE HUD_STATE_BUILDER::Build(PlayerSuite& player,const EconomyController& economy,const ShopFlow& shopFlow)
{
  // 現在の値をHUDの状態へ集める。弾薬とリロードの値は、射撃を担当するShotControllerの武器から読み取る。
  // ショップと武器の所持に関する項目は、ShopFlowが書き込む。
  const WeaponSystem& weapon = player.GetShotController().GetWeaponSystem();
  const RewardController& reward = economy.GetReward();
  GAME_HUD_STATE hud_state{};
  hud_state.vitals.currentHP = player.GetPlayerHealth().GetCurrentHP();
  hud_state.vitals.maxHP = player.GetPlayerHealth().GetMaxHP();
  hud_state.vitals.healItemCount = player.GetHealItems().GetCount();
  hud_state.ammo.magazineAmmo = weapon.GetMagazineAmmo();
  hud_state.ammo.magazineSize = weapon.GetMagazineSize();
  hud_state.ammo.reserveAmmo = weapon.GetReserveAmmo();
  hud_state.ammo.isReloading = weapon.IsReloading();
  hud_state.ammo.reloadProgress = weapon.GetReloadProgress();
  hud_state.isAiming = player.GetPlayerController().IsAiming();
  hud_state.isSliding = player.GetPlayerController().GetActionState() == PLAYER_ACTION_STATE::e_SLIDE;
  hud_state.currency = economy.GetWallet().GetBalance();
  hud_state.reward.isSelecting = reward.IsSelecting();
  hud_state.reward.hoveredIndex = reward.GetHoveredIndex();
  hud_state.reward.ownedCounts = reward.GetAcquiredCounts();
  shopFlow.FillHUDState(hud_state);
  return hud_state;
}
