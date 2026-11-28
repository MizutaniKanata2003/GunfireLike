#pragma once

// 箱・板・円柱の、静的メッシュ（STATIC_MESH_DATA）を生成する。机・床・壁・柱など、簡単な形を、モデルファイルなしで作るために使う。
// 生成するのはCPU側のデータだけで、GPU Bufferの生成・描画は担当しない。原点を中心にした形を返し、位置・向き・大きさの変更は、描画時のWorld行列で行う。
// 全ての三角形は、外側から見て時計回りで、法線は面の外側を向く。引数が範囲外の場合は、空のメッシュを返す。

//========= Framework インクルード=========
#include "Framework/3D/H/StaticMeshData.h"
#include "Framework/Etc/H/MathTypes.h"

// 簡単な形のメッシュを生成する。
class PrimitiveMeshFactory final
{
public:
  //========= 生成関数=========
  // 原点を中心にした直方体を生成する。6面それぞれに、平らな法線と、0〜1のUVを持つ。24頂点・36Indexになる。
  // size: X・Y・Zの各辺の長さ。単位はワールド距離。全て0より大きいこと。1つでも0以下なら、空のメッシュを返す。
  [[nodiscard]] static STATIC_MESH_DATA CreateBox(const XMFLOAT3& size);
  // XZ平面（Y=0）に置く、原点を中心にした長方形の板を生成する。法線は+Y。4頂点・6Indexになる。向きを変える場合は、World行列で回転する。
  // size: X方向とZ方向の長さ。単位はワールド距離。両方とも0より大きいこと。
  // uvRepeat: UVを繰り返す回数。(1,1)で画像を1回貼る。床や壁の画像を、板全体へ何回並べるかに使う。両方とも0より大きいこと。
  [[nodiscard]] static STATIC_MESH_DATA CreatePlane(const XMFLOAT2& size,const XMFLOAT2& uvRepeat);
  // Y軸を中心にした、円柱を生成する。上下の面と、側面を持つ。側面は、滑らかな法線になる。
  // radius: 半径。単位はワールド距離。0より大きいこと。
  // height: 高さ。単位はワールド距離。0より大きいこと。原点が、高さの中央になる。
  // segmentCount: 円周の分割数。3未満の値は、3へ補正する。多いほど滑らかになる。
  [[nodiscard]] static STATIC_MESH_DATA CreateCylinder(float radius,float height,unsigned int segmentCount);

private:
  //========= 生成禁止関数=========
  // PrimitiveMeshFactoryのインスタンス生成を禁止する。
  PrimitiveMeshFactory() = delete;
};
