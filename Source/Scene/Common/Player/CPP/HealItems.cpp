#include "../H/HealItems.h"

// 回復アイテムの所持数の設定、連続使用の待ち時間の進行、使用、入手を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::maxで待ち時間を0未満にせず、std::minで所持数を上限以下にする。

//========= 初期化関数=========
// 所持数と上限を設定し、連続使用の待ち時間を解除する。
void HealItems::Initialize(int initialCount,int maxCount)
{
  m_maxCount = maxCount;
  m_count = std::min(initialCount,maxCount);
  m_cooldownRemainingSeconds = 0.0f;
}

//========= 更新関数=========
// 連続使用の待ち時間を進める。
void HealItems::Update(float deltaTime)
{
  // 待ち時間が残っている場合だけ減らし、0未満にならないようにする。
  if(m_cooldownRemainingSeconds > 0.0f)m_cooldownRemainingSeconds = std::max(0.0f,m_cooldownRemainingSeconds - deltaTime);
}

// 1個使う。
bool HealItems::TryUse(float cooldownSeconds)
{
  // 所持数がない、または待ち時間が残っている場合は、使えない。
  if(m_count <= 0 || m_cooldownRemainingSeconds > 0.0f)return false;

  // 1個減らし、次に使えるまでの待ち時間を設定する。
  --m_count;
  m_cooldownRemainingSeconds = cooldownSeconds;
  return true;
}

// 所持数を増やす。上限を超えない。
void HealItems::Add(int count)
{
  // 負の個数は所持数を減らしてしまうため、何もしない。
  if(count < 0)return;

  // 個数を足し、上限を超えたら、上限へ丸める。
  m_count = std::min(m_count + count,m_maxCount);
}
