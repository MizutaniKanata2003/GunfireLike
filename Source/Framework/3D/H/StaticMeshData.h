#pragma once

// 影付きの静的モデル（ボーンを持たないモデル）のCPU側のデータを定義する。頂点は位置・法線・UVの3つで、三角形のIndexと組にして保持する。
// 値を持つだけで、生成・読込・GPU Buffer・描画は担当しない。PrimitiveMeshFactoryが作る箱・板・円柱と、StaticModelLoaderが読み込む静的モデルが、この型へ変換して渡す。
// 座標系は、左手系（+Yが上、+Zが奥）。三角形は、外側から見て時計回りを表とする（Rasterizer Stateの背面Cullに合わせる）。

//========= C++標準ライブラリ インクルード=========
#include <vector> // 頂点とIndexを、可変長配列で保持する。

//========= Framework インクルード=========
#include "Framework/Etc/H/MathTypes.h"

// 静的モデルの頂点1個。ShadowLitVS.hlslの入力（POSITION・NORMAL・TEXCOORD0）と、フィールドの順・型を対応させる。
struct STATIC_MESH_VERTEX
{
  // モデルの空間での位置。
  XMFLOAT3 position{};
  // 法線。単位ベクトル。モデルの空間で、面の外側を向く。
  XMFLOAT3 normal{0.0f,1.0f,0.0f};
  // 画像のUV。左上が(0,0)で、下へ向かうほどVが大きい。
  XMFLOAT2 UV{};
};

// 静的モデル1つ分の、頂点とIndex。頂点を共有する三角形のリストとして保持する。
struct STATIC_MESH_DATA
{
  // 全ての頂点。
  std::vector<STATIC_MESH_VERTEX> vertices{};
  // 三角形のIndex。3個で1つの三角形。値は、verticesの添字。
  std::vector<unsigned int> indices{};
};