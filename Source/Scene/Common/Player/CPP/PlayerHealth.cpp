#include "../H/PlayerHealth.h"

// プレイヤーのHPの設定と、ダメージ・回復による増減を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::maxでHPを0未満にせず、std::minでHPを最大HP以下にする。

//========= 初期化関数=========
// 最大HPを設定し、HPを満タンにする。
void PlayerHealth::Initialize(float maxHP)
{
  m_maxHP = maxHP;
  m_currentHP = maxHP;
}

//========= 更新関数=========
// HPを減らす。0未満にはならない。
void PlayerHealth::ApplyDamage(float damage)
{
  // 負のダメージはHPを増やしてしまうため、回復はHealに任せて、ここでは何もしない。
  if(damage < 0.0f)return;

  // ダメージ分を引き、負になる場合は、HPが0未満にならないよう0へ丸める。
  m_currentHP = std::max(0.0f,m_currentHP - damage);
}

// HPを増やす。最大HPを超えない。
void PlayerHealth::Heal(float amount)
{
  // 負の回復はHPを減らしてしまうため、ダメージはApplyDamageに任せて、ここでは何もしない。
  if(amount < 0.0f)return;

  // 回復分を足し、最大HPを超える場合は、最大HPへ丸める。
  m_currentHP = std::min(m_currentHP + amount,m_maxHP);
}
