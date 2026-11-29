#pragma once

// 影のジオラマで使う、静的モデル（ボーンを持たないモデル）の、CPU側のデータを定義する。
// モデルは、材質ごとの部品（STATIC_MODEL_PART）と、材質（STATIC_MODEL_MATERIAL）の配列として保持する。部品は、STATIC_MESH_DATAを持ち、1つの材質を使う。
// 値を持つだけで、読込・GPU Buffer・描画は担当しない。Assimpのヘッダーには依存しない。座標系は、読込側で左手系へ変換し、ノードの変換を頂点へ反映した値を入れる。

//========= C++標準ライブラリ インクルード=========
#include <cstdint> // std::uint8_tで、画像のファイルの中身を、バイト列として保持する。
#include <string> // std::stringで、画像のパスを保持する。
#include <vector> // 部品・材質・画像のバイト列を、可変長配列で保持する。

//========= Framework インクルード=========
#include "Framework/3D/H/StaticMeshData.h"
#include "Framework/Etc/H/MathTypes.h"

// 静的モデルの材質1つ。色と、拡散色の画像の情報を持つ。
struct STATIC_MODEL_MATERIAL
{
  // 拡散色。RGBA。画像がある場合は、画像の色との積になる。読込側は、画像が取り出せた場合、白(1,1,1,1)にする。
  XMFLOAT4 diffuseColor{1.0f,1.0f,1.0f,1.0f};
  // 自発光のRGB色。光や影の影響を受けずに、そのまま加える色。材質に指定がなければ、黒。
  XMFLOAT3 emissiveColor{};
  // 拡散色の画像のパス。モデルのファイルに書かれた元のパス。画像がなければ空。
  std::string diffuseTexturePath{};
  // 拡散色の画像のファイルの中身。PNG・JPEGなどの、圧縮された形式のまま。取り出せなければ空。
  std::vector<std::uint8_t> diffuseImageData{};
};

// 静的モデルの部品1つ。1つの材質で描く、メッシュ。
struct STATIC_MODEL_PART
{
  // 部品のメッシュ。頂点とIndexは、この部品の中で、閉じている（Indexは、この部品の頂点の添字）。
  STATIC_MESH_DATA mesh{};
  // 使う材質の番号。STATIC_MODEL_DATAのmaterialsの添字。
  unsigned int materialIndex{};
};

// ファイル1つから読み込んだ、静的モデルのデータ。
struct STATIC_MODEL_DATA
{
  // 描画する部品。全て描くと、モデル全体になる。
  std::vector<STATIC_MODEL_PART> parts{};
  // 材質。部品のmaterialIndexが、この配列を参照する。
  std::vector<STATIC_MODEL_MATERIAL> materials{};
  // 全ての頂点を囲む、軸に平行な箱の、最小の角。縮尺と、置く高さの確認に使う。頂点がなければ、(0,0,0)。
  XMFLOAT3 boundsMin{};
  // 全ての頂点を囲む、軸に平行な箱の、最大の角。頂点がなければ、(0,0,0)。
  XMFLOAT3 boundsMax{};
};