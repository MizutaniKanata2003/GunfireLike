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
  GAME_HUD_STATE HUD_state{};
  HUD_state.vitals.currentHP = player.GetPlayerHealth().GetCurrentHP();
  HUD_state.vitals.maxHP = player.GetPlayerHealth().GetMaxHP();
  HUD_state.vitals.healItemCount = player.GetHealItems().GetCount();
  HUD_state.ammo.magazineAmmo = weapon.GetMagazineAmmo();
  HUD_state.ammo.magazineSize = weapon.GetMagazineSize();
  HUD_state.ammo.reserveAmmo = weapon.GetReserveAmmo();
  HUD_state.ammo.isReloading = weapon.IsReloading();
  HUD_state.ammo.reloadProgress = weapon.GetReloadProgress();
  HUD_state.isAiming = player.GetPlayerController().IsAiming();
  HUD_state.isSliding = player.GetPlayerController().GetActionState() == PLAYER_ACTION_STATE::e_SLIDE;
  HUD_state.currency = economy.GetWallet().GetBalance();
  HUD_state.reward.isSelecting = reward.IsSelecting();
  HUD_state.reward.hoveredIndex = reward.GetHoveredIndex();
  HUD_state.reward.ownedCounts = reward.GetAcquiredCounts();
  shopFlow.FillHUDState(HUD_state);
  return HUD_state;
}
