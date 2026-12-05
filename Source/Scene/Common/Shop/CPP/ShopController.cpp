#include "../H/ShopController.h"

// ショップの開閉、ボタンのホバーとクリックの判定、各行の購入・売却・強化の状態の決定を実装する。

// 各行の状態を決める補助関数をまとめる。
namespace
{
  //========= 状態の判定関数=========
  // 武器の行の、購入と売却の状態を決める。所持している行は、売却できるか（確認中か）で分け、所持していない行は、上限、通貨不足の順に調べる。
  // rowIndex: 調べる行の添字。WEAPON_TYPEの値と同じ。
  // context: 現在の通貨の所持額。
  // inventory: 現在の武器の所持。
  // armedSellIndex: 売却の確認中の行の添字。確認中でなければ-1。
  SHOP_ROW_STATE DecideRowState(int rowIndex,const SHOP_CONTEXT& context,const WeaponInventory& inventory,int armedSellIndex)
  {
    const WEAPON_TYPE weapon_type = static_cast<WEAPON_TYPE>(rowIndex);

    // 所持していない行は、上限、通貨不足の順に調べる。
    if(!inventory.IsOwned(weapon_type)){
      // 所持数が上限に達している場合は、購入できない。
      if(inventory.IsFull())return SHOP_ROW_STATE::e_INVENTORY_FULL;

      // 通貨が価格に足りない場合は、購入できない。
      if(context.balance < SHOP_TABLE::ns_WEAPON_PRICES[rowIndex])return SHOP_ROW_STATE::e_TOO_EXPENSIVE;
      return SHOP_ROW_STATE::e_AVAILABLE;
    }

    // 最後の1丁は、売却できない。
    if(!inventory.CanRemove(weapon_type))return SHOP_ROW_STATE::e_OWNED;

    // 売却できる行は、確認中なら確認の状態、それ以外は売却できる状態にする。
    return (armedSellIndex == rowIndex) ? SHOP_ROW_STATE::e_SELL_CONFIRM : SHOP_ROW_STATE::e_SELLABLE;
  }

  // 弾薬の行の、購入の状態を決める。未所持、上限、通貨不足の順に調べる。装備の有無は問わない。
  // rowIndex: 調べる行の添字。WEAPON_TYPEの値と同じ。
  // context: 現在の通貨の所持額と、武器ごとの予備弾薬。
  // inventory: 現在の武器の所持。
  SHOP_AMMO_STATE DecideAmmoState(int rowIndex,const SHOP_CONTEXT& context,const WeaponInventory& inventory)
  {
    // 武器を所持していない場合は、購入できない。
    if(!inventory.IsOwned(static_cast<WEAPON_TYPE>(rowIndex)))return SHOP_AMMO_STATE::e_NOT_OWNED;

    // 予備弾薬が上限に達している場合は、購入できない。
    if(context.reserveAmmo[rowIndex] >= SHOP_TABLE::ns_AMMO_RESERVE_CAPS[rowIndex])return SHOP_AMMO_STATE::e_AMMO_FULL;

    // 通貨が価格に足りない場合は、購入できない。
    if(context.balance < SHOP_TABLE::ns_AMMO_PRICES[rowIndex])return SHOP_AMMO_STATE::e_TOO_EXPENSIVE;
    return SHOP_AMMO_STATE::e_AVAILABLE;
  }

  // 強化の項目の、購入の状態を決める。装備中の武器の段階を調べる。上限、通貨不足の順に調べる。
  // itemIndex: 調べる強化の項目の添字。
  // context: 現在の通貨の所持額と、装備中の武器。
  // inventory: 現在の強化の段階。
  SHOP_UPGRADE_STATE DecideUpgradeState(int itemIndex,const SHOP_CONTEXT& context,const WeaponInventory& inventory)
  {
    // 装備中の武器が判別できない場合は、強化できない。
    if(context.equippedWeaponIndex < 0)return SHOP_UPGRADE_STATE::e_NO_WEAPON;

    const int level = inventory.GetUpgradeLevel(context.equippedWeaponIndex,itemIndex);

    // 段階が上限に達している場合は、強化できない。
    if(level >= WEAPON_UPGRADE_TABLE::ns_MAX_LEVEL)return SHOP_UPGRADE_STATE::e_MAX_LEVEL;

    // 通貨が価格に足りない場合は、強化できない。
    if(context.balance < WEAPON_UPGRADE_TABLE::GetPrice(itemIndex,level))return SHOP_UPGRADE_STATE::e_TOO_EXPENSIVE;
    return SHOP_UPGRADE_STATE::e_AVAILABLE;
  }
}

//========= 初期化関数=========
// ボタンの矩形を配置表から設定し、ショップを閉じる。
void ShopController::Initialize()
{
  // 配置表のボタンの位置と大きさを、ボタンへ設定する。
  for(int button_index = 0; button_index < SHOP_TABLE::ns_BUTTON_COUNT; ++button_index)
    m_buttons[button_index].Initialize(SHOP_LAYOUT::ns_BUTTON_POSITIONS[button_index],SHOP_LAYOUT::ns_BUTTON_SIZE);
  m_lastPurchaseIndex = -1;
  m_rowStates.fill(SHOP_ROW_STATE::e_AVAILABLE);
  m_sellPrices.fill(0);
  m_ammoStates.fill(SHOP_AMMO_STATE::e_AVAILABLE);
  m_upgradeStates.fill(SHOP_UPGRADE_STATE::e_NO_WEAPON);
  Close();
}

// ショップを閉じ、ホバーと売却の確認を解除する。購入の記録は消さない。
void ShopController::Close()
{
  m_isOpen = false;
  m_isJustOpened = false;
  m_hoveredIndex = -1;
  m_armedSellIndex = -1;

  // 全てのボタンのホバーを解除する。
  for(UIButton& button : m_buttons)button.ClearHover();
}

// ショップを開く。売買のページから始める。
void ShopController::Open()
{
  m_isOpen = true;
  m_isJustOpened = true;
  m_page = SHOP_PAGE::e_TRADE;
  m_hoveredIndex = -1;
  m_armedSellIndex = -1;
}

//========= 更新関数=========
// 各行の状態を更新し、ボタンのホバーとクリックから、購入・売却・強化・ページ切替・閉じる操作を判定する。
SHOP_UPDATE_RESULT ShopController::Update(const SHOP_INPUT& input,const SHOP_CONTEXT& context,const WeaponInventory& inventory)
{
  // 閉じている間は、何も更新しない。
  if(!m_isOpen)return SHOP_UPDATE_RESULT::e_NONE;

  // 表示のために、各行の状態は、開いた更新から更新する。
  UpdateStates(context,inventory);

  // 開いた更新は、その更新で押されていた操作（カードを選んだクリックや数字キー）を使わず、ここで戻る。
  if(m_isJustOpened){
    m_isJustOpened = false;
    return SHOP_UPDATE_RESULT::e_NONE;
  }

  // 範囲内で、現在のページにあるボタンのキーの選択があれば、それを選ばれたボタンとして始める。
  int chosen_index = (input.keyChoiceIndex >= 0 && input.keyChoiceIndex < SHOP_TABLE::ns_BUTTON_COUNT &&
                      SHOP_TABLE::IsButtonOnPage(input.keyChoiceIndex,m_page)) ? input.keyChoiceIndex : -1;

  // ホバーを解除してから、現在のページのボタンを更新する。
  m_hoveredIndex = -1;

  // 現在のページのボタンのホバーを更新する。他のページのボタンは、判定しない。複数のボタンが同時にクリックされた場合や、キーとクリックが同時の場合は、先に決まった選択を残す。
  for(int button_index = 0; button_index < SHOP_TABLE::ns_BUTTON_COUNT; ++button_index){
    // 現在のページにないボタンは、ホバーを解除して、判定しない。
    if(!SHOP_TABLE::IsButtonOnPage(button_index,m_page)){
      m_buttons[button_index].ClearHover();
      continue;
    }

    const bool is_clicked = m_buttons[button_index].Update(input.cursorCanvasPosition,input.isClickTriggered);

    // カーソルが乗っているボタンの添字を記録する。
    if(m_buttons[button_index].IsHovered())m_hoveredIndex = button_index;

    // クリックされ、まだ選択が決まっていなければ、このボタンを選ぶ。
    if(is_clicked && chosen_index < 0)chosen_index = button_index;
  }

  // 売却の確認中の行以外が選ばれた場合や、ボタンのない所をクリックした場合は、売却の確認を解除する。
  if(chosen_index != m_armedSellIndex && (chosen_index >= 0 || input.isClickTriggered))m_armedSellIndex = -1;

  // 選ばれたボタンがなければ、何も起こさない。
  if(chosen_index < 0)return SHOP_UPDATE_RESULT::e_NONE;
  return HandleButton(chosen_index);
}

//========= 補助関数=========
// 選ばれたボタンの種類に応じて、動作を決める。
SHOP_UPDATE_RESULT ShopController::HandleButton(int buttonIndex)
{
  // 閉じるボタンなら、ショップを閉じる。
  if(buttonIndex == SHOP_TABLE::ns_CLOSE_INDEX){
    Close();
    return SHOP_UPDATE_RESULT::e_CLOSED;
  }

  // ページ切替ボタンなら、ページを切り替える。ホバーは、ボタンの配置が変わるため、次の更新まで解除する。
  if(buttonIndex == SHOP_TABLE::ns_SWITCH_INDEX){
    m_page = (m_page == SHOP_PAGE::e_TRADE) ? SHOP_PAGE::e_UPGRADE : SHOP_PAGE::e_TRADE;
    m_armedSellIndex = -1;
    m_hoveredIndex = -1;
    return SHOP_UPDATE_RESULT::e_NONE;
  }

  // 強化のボタンは、強化できる状態の時だけ、強化の操作として受け取る。
  if(buttonIndex >= SHOP_TABLE::ns_UPGRADE_BUTTON_OFFSET){
    const int item_index = buttonIndex - SHOP_TABLE::ns_UPGRADE_BUTTON_OFFSET;

    // 強化できない状態の項目は、何も起こさない。
    if(m_upgradeStates[item_index] != SHOP_UPGRADE_STATE::e_AVAILABLE)return SHOP_UPDATE_RESULT::e_NONE;

    m_lastPurchaseIndex = item_index;
    return SHOP_UPDATE_RESULT::e_UPGRADE_REQUESTED;
  }

  // 武器のボタンは、行の状態に応じて、購入・売却の確認・売却の確定に分ける。
  if(buttonIndex < SHOP_TABLE::ns_AMMO_BUTTON_OFFSET)return HandleWeaponButton(buttonIndex);

  // 弾薬のボタンは、購入できる状態の時だけ、購入の操作として受け取る。
  const int ammo_row_index = buttonIndex - SHOP_TABLE::ns_AMMO_BUTTON_OFFSET;

  // 購入できない状態の行は、何も起こさない。
  if(m_ammoStates[ammo_row_index] != SHOP_AMMO_STATE::e_AVAILABLE)return SHOP_UPDATE_RESULT::e_NONE;

  m_lastPurchaseIndex = ammo_row_index;
  return SHOP_UPDATE_RESULT::e_AMMO_PURCHASE_REQUESTED;
}

// 武器のボタンが選ばれた時の、状態ごとの動作を決める。
SHOP_UPDATE_RESULT ShopController::HandleWeaponButton(int rowIndex)
{
  // 行の状態に応じて、購入・売却の確認・売却の確定に分ける。
  switch(m_rowStates[rowIndex]){
    // 購入できる行は、購入の操作として受け取る。
  case SHOP_ROW_STATE::e_AVAILABLE:
  m_lastPurchaseIndex = rowIndex;
  return SHOP_UPDATE_RESULT::e_PURCHASE_REQUESTED;

  // 売却できる行は、まず確認の状態にする。続けて、同じボタンを押した時に、売却が確定する。
  case SHOP_ROW_STATE::e_SELLABLE:
  m_armedSellIndex = rowIndex;
  m_rowStates[rowIndex] = SHOP_ROW_STATE::e_SELL_CONFIRM;
  return SHOP_UPDATE_RESULT::e_NONE;

  // 売却の確認中の行は、売却を確定する。
  case SHOP_ROW_STATE::e_SELL_CONFIRM:
  m_armedSellIndex = -1;
  m_lastPurchaseIndex = rowIndex;
  return SHOP_UPDATE_RESULT::e_SELL_REQUESTED;

  // 他の状態は、何も起こさない。
  case SHOP_ROW_STATE::e_OWNED:
  case SHOP_ROW_STATE::e_INVENTORY_FULL:
  case SHOP_ROW_STATE::e_TOO_EXPENSIVE:
  break;
  }
  return SHOP_UPDATE_RESULT::e_NONE;
}

// 武器・弾薬・強化の、各行の状態と、売却の価格を決める。
void ShopController::UpdateStates(const SHOP_CONTEXT& context,const WeaponInventory& inventory)
{
  // 全ての武器の行について、売却の価格と、武器・弾薬の状態を決める。
  for(int row_index = 0; row_index < SHOP_TABLE::ns_ROW_COUNT; ++row_index){
    // 売却の価格。購入の価格の半分に、強化に使った費用の一部を足す。
    m_sellPrices[row_index] = SHOP_TABLE::GetSellPrice(row_index,inventory.GetUpgradeSpent(row_index));
    m_rowStates[row_index] = DecideRowState(row_index,context,inventory,m_armedSellIndex);
    m_ammoStates[row_index] = DecideAmmoState(row_index,context,inventory);
  }

  // 全ての強化の項目について、購入の状態を決める。
  for(int item_index = 0; item_index < SHOP_TABLE::ns_UPGRADE_COUNT; ++item_index)m_upgradeStates[item_index] = DecideUpgradeState(item_index,context,inventory);
}
