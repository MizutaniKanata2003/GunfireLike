#include "../H/Wallet.h"

// 通貨の所持額の増加と、使用を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::minで、加算後の所持額を上限内に収める。

//========= 増減関数=========
// 所持額を増やす。上限を超える分は切り捨てる。
void Wallet::Add(int amount)
{
  // 増やす額が正でない場合は、所持額を変えない。
  if(amount <= 0)return;

  // 加算でint型の範囲を超えないよう、上限との差の内に収めてから足す。
  m_balance += std::min(amount,ECONOMY_TABLE::ns_MAX_BALANCE - m_balance);
}

// 所持額を使う。足りない場合は、何も変えない。
bool Wallet::TrySpend(int amount)
{
  // 負の額や、所持額を超える額は、使わない。
  if(amount < 0 || amount > m_balance)return false;

  m_balance -= amount;
  return true;
}
