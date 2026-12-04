#pragma once

// 3D Objectの生成設定を表す型を定義する。設定表の各行から、SceneObjectFactoryが共有Rendererと組み合わせてObjectを生成する。
// Resourceの読込・生成・描画は担当しない。

//========= C++標準ライブラリ インクルード=========
#include <cstdint> // std::uint32_tでCollisionレイヤーのbitを保持する。

//========= Framework インクルード=========
#include "Framework/3D/H/BasicMeshRenderer.h"
#include "Framework/Etc/H/MathTypes.h"

// 3D Object1個分の生成設定。設定表の1行として並べ、追加する物が増えてもFrameworkを編集しない。Objectは、1辺1のCubeで描く。
struct OBJECT_CONFIG
{
  //========= 描画する形状=========
  // Cubeの画像選択。既定は画像なしの単色。
  BasicMeshRenderer::TEXTURE_TYPE cubeTexture{BasicMeshRenderer::TEXTURE_TYPE::e_COLOR};

  //========= 初期Transform=========
  // 初期位置。ワールド座標のX・Y・Z。
  XMFLOAT3 position{};
  // 初期回転。X=Pitch、Y=Yaw、Z=Rollで、単位はラジアン。
  XMFLOAT3 rotation{};
  // 各軸の倍率。1辺1のCubeではそのまま各軸の寸法になる。既定は等倍。
  XMFLOAT3 scale{1.0f,1.0f,1.0f};

  //========= 見た目=========
  // 乗算するRGBA色。既定は不透明な白で、画像本来の色を維持する。
  XMFLOAT4 color{1.0f,1.0f,1.0f,1.0f};
  // UVのU・Vへ掛ける倍率。画像を面の上で何回繰り返すかを表す。
  XMFLOAT2 UVTiling{1.0f,1.0f};

  //========= Collision=========
  // 属するCollisionレイヤーのbit。0ならColliderを登録しない。0以外ならCollisionWorldへAABBを登録する。
  // AABBはposition±scale/2から作り、rotationは反映しない。
  std::uint32_t collisionLayer{};
};