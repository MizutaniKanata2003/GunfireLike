#include "../H/WeaponInventory.h"

// 所持している武器の追加・削除・強化の記録、保存した弾薬の記録、所持数の集計を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::minとstd::maxで保存した予備弾薬の加算を上限内に収め、std::countで所持数を数える。

//========= 初期化関数=========
// 所持・強化・保存した弾薬を初期状態へ戻す。初期武器の拳銃だけを、所持している状態にする。
void WeaponInventory::Initialize()
{
  m_isOwned.fill(false);
  m_isOwned[static_cast<int>(WEAPON_TYPE::e_PISTOL)] = true;

  // 全ての武器の強化の段階を、0へ戻す。
  for(WEAPON_UPGRADE_LEVELS& levels : m_upgradeLevels)levels.fill(0);
  m_upgradeSpent.fill(0);
  m_hasSavedAmmo.fill(false);
  m_savedAmmo.fill(WEAPON_AMMO_RECORD{});
}

//========= 更新関数=========
// 武器を所持に加える。強化の段階は、0から始まる。
bool WeaponInventory::TryAdd(WEAPON_TYPE weaponType)
{
  const int weapon_index = static_cast<int>(weaponType);

  // 範囲外の種類は、加えない。
  if(weapon_index < 0 || weapon_index >= WEAPON_TABLE::ns_WEAPON_COUNT)return false;

  // 所持済み、または所持数が上限に達している場合は、加えない。
  if(m_isOwned[weapon_index] || IsFull())return false;

  m_isOwned[weapon_index] = true;
  return true;
}

// 武器を所持から外す。その武器の強化の段階・強化に使った費用・保存した弾薬も、消す。
bool WeaponInventory::TryRemove(WEAPON_TYPE weaponType)
{
  // 外せない場合は、何も変えない。
  if(!CanRemove(weaponType))return false;

  const int weapon_index = static_cast<int>(weaponType);
  m_isOwned[weapon_index] = false;
  m_upgradeLevels[weapon_index].fill(0);
  m_upgradeSpent[weapon_index] = 0;
  m_hasSavedAmmo[weapon_index] = false;
  m_savedAmmo[weapon_index] = WEAPON_AMMO_RECORD{};
  return true;
}

// 所持している武器の、1項目の強化を、1段階上げる。
bool WeaponInventory::TryUpgrade(WEAPON_TYPE weaponType,int itemIndex,int price)
{
  const int weapon_index = static_cast<int>(weaponType);

  // 所持していない、項目が範囲外、価格が負の場合は、上げない。
  if(!IsOwned(weaponType) || itemIndex < 0 || itemIndex >= WEAPON_UPGRADE_TABLE::ns_ITEM_COUNT || price < 0)return false;

  int& level = m_upgradeLevels[weapon_index][itemIndex];

  // 段階が上限に達している場合は、上げない。
  if(level >= WEAPON_UPGRADE_TABLE::ns_MAX_LEVEL)return false;

  ++level;
  m_upgradeSpent[weapon_index] += price;
  return true;
}

// 持ち替える前の武器の弾薬を、保存する。同じ武器へ持ち替えた時に、この弾薬を戻す。
void WeaponInventory::SaveAmmo(int weaponIndex,int magazineAmmo,int reserveAmmo)
{
  // 所持していない武器や、範囲外の武器は、保存しない。
  if(!IsOwned(static_cast<WEAPON_TYPE>(weaponIndex)))return;

  m_savedAmmo[weaponIndex] = WEAPON_AMMO_RECORD{std::max(0,magazineAmmo),std::max(0,reserveAmmo)};
  m_hasSavedAmmo[weaponIndex] = true;
}

// 保存した予備弾薬を増やす。上限を超える分は加えない。
int WeaponInventory::AddSavedReserve(int weaponIndex,int amount,int maxReserve)
{
  // 保存した弾薬がない武器や、増やす数が正でない場合は、何も加えない。
  if(!HasSavedAmmo(weaponIndex) || amount <= 0)return 0;

  WEAPON_AMMO_RECORD& record = m_savedAmmo[weaponIndex];
  const int added_ammo = std::min(amount,std::max(0,maxReserve - record.reserveAmmo));
  record.reserveAmmo += added_ammo;
  return added_ammo;
}

//========= Getter関数=========
// 武器を所持しているかを返す。範囲外の種類は、所持していないとして扱う。
bool WeaponInventory::IsOwned(WEAPON_TYPE weaponType) const
{
  const int weapon_index = static_cast<int>(weaponType);
  return weapon_index >= 0 && weapon_index < WEAPON_TABLE::ns_WEAPON_COUNT && m_isOwned[weapon_index];
}

// 所持している武器のうち、表の並びで最も先の武器の種類の値を返す。
int WeaponInventory::FindFirstOwnedIndex() const
{
  // 表の並びで先頭から調べる。
  for(int weapon_index = 0; weapon_index < WEAPON_TABLE::ns_WEAPON_COUNT; ++weapon_index)
    // 所持している武器が見つかれば、その添字を返す。
    if(m_isOwned[weapon_index])return weapon_index;
  return -1;
}

// 所持している武器の数を返す。
int WeaponInventory::GetCount() const
{
  return static_cast<int>(std::count(m_isOwned.begin(),m_isOwned.end(),true));
}
