#pragma once

// 画像のHUDへ渡す状態（GAME_HUD_STATE）を、プレイヤー側・通貨と報酬・ショップの現在の値から組み立てる。
// 読み取りだけを行い、ゲームの状態は変更しない。描画・入力・ゲームの進行は担当しない。

//========= Scene インクルード=========
#include "Scene/GameScene/H/GameHUD.h" // HUDへ渡す状態（GAME_HUD_STATE）を使用する。

//========= 前方宣言=========
class EconomyController;
class PlayerSuite;
class ShopFlow;

// HUDの状態の組立に使う関数をまとめる。
namespace HUD_STATE_BUILDER
{
  //========= 組立関数=========
  // 現在の値から、HUDへ渡す状態を組み立てる。体力・回復アイテム・弾薬とリロード・構え・スライディング・通貨・報酬選択の値を集め、ショップと武器の所持に関する項目は、ショップが書き込む。
  // player: プレイヤー側一式。読み取りだけを行う。取得関数が非constのため、非constの参照で受け取る。
  // economy: 通貨と報酬選択。読み取りだけを行う。
  // shopFlow: ショップと武器の所持。読み取りだけを行う。
  // 戻り値: HUDへ渡す状態。参照は保持しない。
  [[nodiscard]] GAME_HUD_STATE Build(PlayerSuite& player,const EconomyController& economy,const ShopFlow& shopFlow);
}
