#include "../H/UIButton.h"

// 矩形のボタンの設定と、ホバー・クリックの判定を実装する。

//========= 初期化関数=========
// ボタンの矩形を設定し、ホバーを解除する。
void UIButton::Initialize(const XMFLOAT2& position,const XMFLOAT2& size)
{
  m_position = position;
  m_size = size;
  m_isHovered = false;
}

//========= 更新関数=========
// カーソルが矩形の中にあるかを調べて、ホバーの状態を更新し、クリックされたかを返す。
bool UIButton::Update(const XMFLOAT2& cursorPosition,bool isClickTriggered)
{
  // 矩形の内側の条件を、左・上・右・下の順に調べる。大きさが0以下の場合は、条件が成り立たない。
  m_isHovered = cursorPosition.x >= m_position.x && cursorPosition.x < m_position.x + m_size.x &&
    cursorPosition.y >= m_position.y && cursorPosition.y < m_position.y + m_size.y;
  return m_isHovered && isClickTriggered;
}
