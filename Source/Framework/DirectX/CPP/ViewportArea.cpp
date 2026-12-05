#include "../H/ViewportArea.h"

// 16:9の描画領域の計算を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::maxで、領域の幅と高さを1pixel以上にする。

//========= 計算関数=========
// BackBuffer全体へ収まる最大の16:9の領域を計算する。
VIEWPORT_AREA ViewportFit::Calculate(unsigned int targetWidth,unsigned int targetHeight)
{
  // 幅いっぱいに使った場合の高さを求める。幅 × 9 ÷ 16。
  const unsigned int height_by_width = targetWidth * m_ASPECT_HEIGHT / m_ASPECT_WIDTH;

  // 領域の出力先。
  VIEWPORT_AREA area{};

  // 幅いっぱいで高さが収まるなら、幅を基準にする。
  if(height_by_width <= targetHeight){
    area.width = targetWidth;
    area.height = std::max(1u,height_by_width);
  }
  // 収まらない（縦が足りない）なら、高さを基準にして、左右へ黒帯を作る。
  else{
    area.height = targetHeight;
    area.width = std::max(1u,targetHeight * m_ASPECT_WIDTH / m_ASPECT_HEIGHT);
  }

  // 余白を半分ずつ、左右と上下へ配り、領域を中央へ置く。
  area.left = (targetWidth - area.width) / 2;
  area.top = (targetHeight - area.height) / 2;
  return area;
}
