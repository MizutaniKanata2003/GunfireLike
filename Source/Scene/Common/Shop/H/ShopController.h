#pragma once

// 武器と弾薬の購入・武器の売却・武器の強化を行う画面（ショップ）の、開閉・ページ・ボタンの当たりとホバー・各操作ができる状態の判定を管理する。価格の表も持つ。
// 通貨の増減・武器の所持と強化の記録・武器の装備・弾薬の加算・画面の表示・時間の停止は担当しない。購入・売却・強化が決まったことを、結果として呼出側へ返す。
// 画面は、売買のページと、装備中の武器の強化のページの2つで、切替ボタンで行き来する。武器の売却は、誤操作を防ぐため、同じボタンを2回押して確定する。

//========= C++標準ライブラリ インクルード=========
#include <array> // std::arrayで、ボタンと各行の状態を固定長で保持する。

//========= Framework インクルード=========
#include "Framework/Etc/H/MathTypes.h"

//========= Scene インクルード=========
#include "Scene/Common/UI/H/UIButton.h"
#include "Scene/Common/UI/H/UILayout.h"
#include "Scene/Common/Weapon/H/WeaponInventory.h"
#include "Scene/Common/Weapon/H/WeaponTable.h"
#include "Scene/Common/Weapon/H/WeaponUpgrade.h"

// ショップの画面のページ。
enum class SHOP_PAGE
{
  e_TRADE,  // 武器の購入と売却、弾薬の購入のページ。
  e_UPGRADE // 装備中の武器の強化のページ。
};

// ショップの表をまとめる。文字は、HUDのFontで描ける英字にする。
namespace SHOP_TABLE
{
  //========= 行とボタン=========
  // 武器の行の数。武器の種類の数と同じで、全ての武器を並べる。弾薬も、武器ごとに1系統で、同じ数になる。
  inline constexpr int ns_ROW_COUNT = WEAPON_TABLE::ns_WEAPON_COUNT;
  // 強化の行の数。強化の項目の数と同じ。
  inline constexpr int ns_UPGRADE_COUNT = WEAPON_UPGRADE_TABLE::ns_ITEM_COUNT;
  // 弾薬の購入ボタンの、最初の添字。武器のボタン（添字0から）の次。行の添字へ足して使う。
  inline constexpr int ns_AMMO_BUTTON_OFFSET = ns_ROW_COUNT;
  // 強化のボタンの、最初の添字。弾薬の購入ボタンの次。強化の項目の添字へ足して使う。
  inline constexpr int ns_UPGRADE_BUTTON_OFFSET = ns_ROW_COUNT * 2;
  // ページ切替ボタンの添字。強化のボタンの次。
  inline constexpr int ns_SWITCH_INDEX = ns_UPGRADE_BUTTON_OFFSET + ns_UPGRADE_COUNT;
  // 閉じるボタンの添字。ページ切替ボタンの次。
  inline constexpr int ns_CLOSE_INDEX = ns_SWITCH_INDEX + 1;
  // ボタンの数。武器、弾薬、強化、ページ切替、閉じるボタン。
  inline constexpr int ns_BUTTON_COUNT = ns_CLOSE_INDEX + 1;

  //========= 武器の価格と名前=========
  // 武器ごとの購入の価格。添字は、WEAPON_TYPEの値と同じ。価格の順は、拳銃 ＜ 散弾銃 ＝ 連射銃 ＜ 単発高威力銃。拳銃は、最初から所持しているが、売却した後に買い戻せるよう、価格を決める。通貨の獲得（敵1体あたり10〜20）に対する値。
  inline constexpr int ns_WEAPON_PRICES[ns_ROW_COUNT]{40,100,100,150};
  // 武器ごとの売却の基本の価格。添字は、WEAPON_TYPEの値と同じ。購入の価格の半分。強化に使った費用は、別に回収する（GetSellPriceを参照）。
  inline constexpr int ns_WEAPON_SELL_PRICES[ns_ROW_COUNT]{20,50,50,75};
  // 武器ごとの表示名。添字は、WEAPON_TYPEの値と同じ。静的な文字列定数を指し、所有しない。
  inline constexpr const wchar_t* ns_WEAPON_NAMES[ns_ROW_COUNT]{L"SPARROW",L"HAILSTORM",L"VIPER",L"BEHEMOTH"};

  //========= 売却の価格=========
  // 武器の売却で得る通貨を返す。購入の価格の半分に、強化に使った費用の半分を足した値。企画書の「売却時に購入・強化費用の一部を回収する」に当たる。
  // weaponIndex: 武器の種類の値（表の添字）。範囲内であること。
  // upgradeSpent: その武器の強化に使った費用の合計。
  [[nodiscard]] inline constexpr int GetSellPrice(int weaponIndex,int upgradeSpent)
  {
    return ns_WEAPON_SELL_PRICES[weaponIndex] + upgradeSpent / 2;
  }

  //========= 弾薬の価格と数=========
  // 弾薬1回の購入で増える予備弾薬の数。添字は、WEAPON_TYPEの値と同じ。装弾数と同じか、およそ2倍。
  inline constexpr int ns_AMMO_PACK_SIZES[ns_ROW_COUNT]{24,12,40,6};
  // 弾薬1回の購入の価格。添字は、WEAPON_TYPEの値と同じ。
  inline constexpr int ns_AMMO_PRICES[ns_ROW_COUNT]{15,25,20,30};
  // 予備弾薬の上限。添字は、WEAPON_TYPEの値と同じ。初期の予備弾薬（60・36・120・30）のおよそ2倍。
  inline constexpr int ns_AMMO_RESERVE_CAPS[ns_ROW_COUNT]{120,72,240,60};

  //========= ページごとのボタン=========
  // ボタンが、指定したページで使われるかを返す。ページ切替と閉じるボタンは、どちらのページでも使う。
  // buttonIndex: ボタンの添字。
  // page: 調べるページ。
  [[nodiscard]] inline constexpr bool IsButtonOnPage(int buttonIndex,SHOP_PAGE page)
  {
    // ページ切替と閉じるボタンは、どちらのページでも使う。
    if(buttonIndex >= ns_SWITCH_INDEX)return true;
    return page == SHOP_PAGE::e_UPGRADE ? buttonIndex >= ns_UPGRADE_BUTTON_OFFSET : buttonIndex < ns_UPGRADE_BUTTON_OFFSET;
  }
}

// 武器の行の、購入と売却の状態。
enum class SHOP_ROW_STATE
{
  e_AVAILABLE,      // 購入できる。
  e_OWNED,          // 所持していて、売却できない（最後の1丁）。
  e_SELLABLE,       // 所持していて、売却できる。
  e_SELL_CONFIRM,   // 売却の確認中。もう1度押すと、売却が確定する。
  e_INVENTORY_FULL, // 所持していなくて、所持数が上限に達している。
  e_TOO_EXPENSIVE   // 所持していなくて、通貨が足りない。
};

// 弾薬の行の、購入の状態。弾薬は、所持している全ての武器について購入できる（装備していない武器は、保存した予備弾薬へ加える）。
enum class SHOP_AMMO_STATE
{
  e_AVAILABLE,     // 購入できる。
  e_NOT_OWNED,     // 武器を所持していない。
  e_NOT_EQUIPPED,  // 現在は発生しない。HUDの文字の整理（GameHud.cpp）で、この値の参照を外してから、削除する。
  e_AMMO_FULL,     // 予備弾薬が上限に達している。
  e_TOO_EXPENSIVE  // 通貨が足りない。
};

// 強化の行の、購入の状態。強化は、装備している武器にだけ行う。
enum class SHOP_UPGRADE_STATE
{
  e_AVAILABLE,     // 強化できる。
  e_MAX_LEVEL,     // 段階が上限に達している。
  e_TOO_EXPENSIVE, // 通貨が足りない。
  e_NO_WEAPON      // 装備中の武器が判別できない。
};

// ショップの更新で起きた出来事。
enum class SHOP_UPDATE_RESULT
{
  e_NONE,                    // 状態の変化はない。
  e_PURCHASE_REQUESTED,      // 武器の購入の操作があった。購入する行は、GetLastPurchaseIndexで取得する。通貨の支払いと所持の記録は、呼出側が行う。
  e_SELL_REQUESTED,          // 武器の売却が確定した。売却する行は、GetLastPurchaseIndexで取得する。通貨の加算と所持の削除は、呼出側が行う。
  e_AMMO_PURCHASE_REQUESTED, // 弾薬の購入の操作があった。購入する行は、GetLastPurchaseIndexで取得する。通貨の支払いと弾薬の加算は、呼出側が行う。
  e_UPGRADE_REQUESTED,       // 強化の購入の操作があった。強化の項目は、GetLastPurchaseIndexで取得する。通貨の支払いと段階の記録は、呼出側が行う。
  e_CLOSED                   // ショップを閉じた。
};

// ショップの更新に渡す入力。
struct SHOP_INPUT
{
  // カーソルの位置。基準Canvas上の座標。ボタンのホバーとクリックの判定に使う。
  XMFLOAT2 cursorCanvasPosition{};
  // クリックが、この更新で押されたか。
  bool isClickTriggered{};
  // この更新で押された、キーに対応するボタンの添字。押されていなければ-1。範囲外の値は無視する。
  int keyChoiceIndex{-1};
};

// ショップの更新に渡す、ゲームの状態。購入できるかの判定に使う。
struct SHOP_CONTEXT
{
  // 現在の通貨の所持額。
  int balance{};
  // 装備している武器の種類の値（表の添字）。判別できない場合は-1。強化の対象を決めるために使う。
  int equippedWeaponIndex{-1};
  // 武器ごとの予備弾薬の数。添字は、WEAPON_TYPEの値と同じ。装備中の武器は現在の値、装備していない武器は保存した値。所持していない武器は、使わない。
  std::array<int,SHOP_TABLE::ns_ROW_COUNT> reserveAmmo{};
};

// 武器と弾薬の購入、武器の売却、武器の強化の画面の状態を持つ。
class ShopController final
{
public:
  //========= 初期化関数=========
  // ボタンの矩形を配置表から設定し、ショップを閉じる。新しいプレイの開始の時に呼ぶ。
  void Initialize();
  // ショップを閉じ、ホバーと売却の確認を解除する。購入の記録は消さない。
  void Close();
  // ショップを開く。売買のページから始める。開いた更新では、押されていた操作を、購入や閉じる操作として受け取らない。
  void Open();

  //========= 更新関数=========
  // 各行の状態を更新し、ボタンのホバーとクリックから、購入・売却・強化・ページ切替・閉じる操作を判定する。ショップが開いている間だけ、毎回の更新で呼ぶ。
  // input: カーソルの位置・クリック・キーの入力。
  // context: 通貨・装備中の武器・武器ごとの予備弾薬。購入できるかの判定に使う。
  // inventory: 現在の武器の所持と強化の段階。所持済み・上限・売却・強化の判定に使う。
  // 戻り値: この更新で起きた出来事。閉じている場合は、e_NONE。
  [[nodiscard]] SHOP_UPDATE_RESULT Update(const SHOP_INPUT& input,const SHOP_CONTEXT& context,const WeaponInventory& inventory);

  //========= Getter関数=========
  // ショップが開いているかを返す。開いている間は、時間とプレイヤーの操作が止まる。
  [[nodiscard]] bool IsOpen() const { return m_isOpen; }
  // 現在のページを返す。
  [[nodiscard]] SHOP_PAGE GetPage() const { return m_page; }
  // カーソルが乗っているボタンの添字を返す。どのボタンにも乗っていなければ-1。
  [[nodiscard]] int GetHoveredIndex() const { return m_hoveredIndex; }
  // 直近に購入・売却・強化が求められた行や項目の添字を返す。まだなければ-1。武器・弾薬は、WEAPON_TYPEの値、強化は、強化の項目の添字と同じ。
  [[nodiscard]] int GetLastPurchaseIndex() const { return m_lastPurchaseIndex; }
  // 各行の武器の状態を返す。添字は、WEAPON_TYPEの値と同じ。戻り値の参照は、このShopControllerの寿命を超えて保持しない。
  [[nodiscard]] const std::array<SHOP_ROW_STATE,SHOP_TABLE::ns_ROW_COUNT>& GetRowStates() const { return m_rowStates; }
  // 各行の武器を売却した時に得る通貨を返す。強化に使った費用の回収を含む。添字は、WEAPON_TYPEの値と同じ。戻り値の参照は、このShopControllerの寿命を超えて保持しない。
  [[nodiscard]] const std::array<int,SHOP_TABLE::ns_ROW_COUNT>& GetSellPrices() const { return m_sellPrices; }
  // 各行の弾薬の購入の状態を返す。添字は、WEAPON_TYPEの値と同じ。戻り値の参照は、このShopControllerの寿命を超えて保持しない。
  [[nodiscard]] const std::array<SHOP_AMMO_STATE,SHOP_TABLE::ns_ROW_COUNT>& GetAmmoStates() const { return m_ammoStates; }
  // 各強化の項目の購入の状態を返す。添字は、強化の項目の添字と同じ。戻り値の参照は、このShopControllerの寿命を超えて保持しない。
  [[nodiscard]] const std::array<SHOP_UPGRADE_STATE,SHOP_TABLE::ns_UPGRADE_COUNT>& GetUpgradeStates() const { return m_upgradeStates; }

private:
  //========= 補助関数=========
  // 選ばれたボタンの種類に応じて、動作を決める。
  // buttonIndex: 選ばれたボタンの添字。範囲内で、現在のページにあること。
  // 戻り値: この操作で起きた出来事。
  [[nodiscard]] SHOP_UPDATE_RESULT HandleButton(int buttonIndex);
  // 武器のボタンが選ばれた時の、状態ごとの動作を決める。
  // rowIndex: 選ばれた行の添字。
  // 戻り値: この操作で起きた出来事。
  [[nodiscard]] SHOP_UPDATE_RESULT HandleWeaponButton(int rowIndex);
  // 武器・弾薬・強化の、各行の状態と、売却の価格を決める。
  // context: 通貨・装備中の武器・武器ごとの予備弾薬。
  // inventory: 現在の武器の所持と強化の段階。
  void UpdateStates(const SHOP_CONTEXT& context,const WeaponInventory& inventory);

  //========= 状態=========
  // ショップが開いているか。
  bool m_isOpen{};
  // 開いた直後の更新か。その更新では、押されていた操作を受け取らない。
  bool m_isJustOpened{};
  // 現在のページ。開くたびに、売買のページへ戻る。
  SHOP_PAGE m_page{SHOP_PAGE::e_TRADE};
  // カーソルが乗っているボタンの添字。乗っていなければ-1。
  int m_hoveredIndex{-1};
  // 直近に購入・売却・強化が求められた行や項目の添字。まだなければ-1。
  int m_lastPurchaseIndex{-1};
  // 売却の確認中の行の添字。確認中でなければ-1。他のボタンを押す、何もない所をクリックする、ページを切り替える、閉じる、のいずれかで解除する。
  int m_armedSellIndex{-1};

  //========= ボタンと行=========
  // ボタンごとの当たり。並びは、武器、弾薬の購入、強化、ページ切替、閉じるボタンの順。
  std::array<UIButton,SHOP_TABLE::ns_BUTTON_COUNT> m_buttons{};
  // 武器の行ごとの状態。
  std::array<SHOP_ROW_STATE,SHOP_TABLE::ns_ROW_COUNT> m_rowStates{};
  // 武器の行ごとの、売却した時に得る通貨。
  std::array<int,SHOP_TABLE::ns_ROW_COUNT> m_sellPrices{};
  // 弾薬の行ごとの購入の状態。
  std::array<SHOP_AMMO_STATE,SHOP_TABLE::ns_ROW_COUNT> m_ammoStates{};
  // 強化の項目ごとの購入の状態。
  std::array<SHOP_UPGRADE_STATE,SHOP_TABLE::ns_UPGRADE_COUNT> m_upgradeStates{};
};

// 配置表のボタンの数と、ショップの表のボタンの数が、一致していることを確認する。
static_assert(SHOP_TABLE::ns_BUTTON_COUNT == SHOP_LAYOUT::ns_BUTTON_COUNT,"ショップの表のボタンの数と、配置表のボタンの数を一致させること。");
// 配置表の武器の行と強化の行の数が、ショップの表と一致していることを確認する。
static_assert(SHOP_TABLE::ns_ROW_COUNT == SHOP_LAYOUT::ns_ROW_COUNT && SHOP_TABLE::ns_UPGRADE_COUNT == SHOP_LAYOUT::ns_UPGRADE_COUNT,
              "ショップの表の行の数と、配置表の行の数を一致させること。");