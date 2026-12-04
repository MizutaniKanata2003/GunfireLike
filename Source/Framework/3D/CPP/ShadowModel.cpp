#include "../H/ShadowModel.h"

// 静的モデルの、部品ごとのBufferと、材質ごとの画像の生成・解放と、接地面・最上点の計算と、全部品の描画を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::min・std::maxで、接地面の範囲を更新する。
#include <string> // 画像の名前を、ログ用の文字列へ変換する。
#include <utility> // std::moveで、部品を、配列へ移す。

//========= Framework インクルード=========
#include "Framework/DirectX/H/TextureLoader.h"

// 材質ごとの画像の生成と、接地面・最上点の計算をまとめる。
namespace
{
  // 接地面とみなす、底面からの高さ。モデルの高さに対する割合。底面（最小Y）からこの高さまでの頂点を、接地面とする。
  constexpr float ns_FOOTPRINT_HEIGHT_RATIO = 0.02f;

  // 全ての材質の画像を、1材質につき1回だけ生成する。同じ材質を使う部品は、同じSRVを共有する。
  // device: 生成に使うDevice。
  // data: 材質を持つモデル。
  // 戻り値: 材質と同じ数の、SRVの配列。画像がない、または生成に失敗した材質は、空のSRV。失敗のログは、TextureLoaderが記録する。
  std::vector<ComPtr<ID3D11ShaderResourceView>> CreateMaterialTextures(ID3D11Device& device,const STATIC_MODEL_DATA& data)
  {
    std::vector<ComPtr<ID3D11ShaderResourceView>> textures(data.materials.size());

    // 画像の中身がある材質だけ、メモリ上の画像から、Mip付きのTextureとSRVを生成する。
    for(std::size_t material_index = 0; material_index < data.materials.size(); ++material_index){
      const STATIC_MODEL_MATERIAL& material = data.materials[material_index];

      // 画像の中身がない材質は、生成を省く。
      if(material.diffuseImageData.empty())continue;

      // ログ用の名前は、画像のパスを、そのまま広い文字へ並べ替える。
      const std::wstring name(material.diffuseTexturePath.begin(),material.diffuseTexturePath.end());
      const ENCODED_IMAGE_VIEW image{material.diffuseImageData.data(),material.diffuseImageData.size(),name,true};
      static_cast<void>(TextureLoader::LoadWicTextureFromMemory(&device,image,textures[material_index]));
    }
    return textures;
  }

  // 1つの軸の、範囲の外へはみ出した分を戻す移動量を求める。両端がはみ出す場合は、下限を優先する。
  // low: 接地面の最小の位置。
  // high: 接地面の最大の位置。
  // limitLow: 範囲の最小の位置。
  // limitHigh: 範囲の最大の位置。
  float CalculateAxisShift(float low,float high,float limitLow,float limitHigh)
  {
    // 下限より小さければ、下限まで戻す量を返す。
    if(low < limitLow)return limitLow - low;

    // 上限より大きければ、上限まで戻す量を返す。
    if(high > limitHigh)return limitHigh - high;
    return 0.0f;
  }

  // 接地面（底面に近い頂点）の、XZの範囲を求める。底面からの高さは、モデルの高さの一定の割合まで。該当する頂点がなければ、境界の箱のXZの範囲にする。
  // data: 頂点と境界の箱を持つモデル。
  // minimum: XZの最小の角の出力先。X=x、Y=z。
  // maximum: XZの最大の角の出力先。X=x、Y=z。
  void CalculateFootprint(const STATIC_MODEL_DATA& data,XMFLOAT2& minimum,XMFLOAT2& maximum)
  {
    // 底面からの高さの上限を求め、範囲の初期値を、反転した最大値にする。
    const float base_height = data.boundsMin.y;
    const float limit_height = base_height + (data.boundsMax.y - data.boundsMin.y) * ns_FOOTPRINT_HEIGHT_RATIO;
    minimum = XMFLOAT2{data.boundsMax.x,data.boundsMax.z};
    maximum = XMFLOAT2{data.boundsMin.x,data.boundsMin.z};
    bool is_found = false;

    // 全ての頂点から、底面に近いものだけを選び、XZの範囲を広げる。
    for(const STATIC_MODEL_PART& part : data.parts){
      // 部品の全ての頂点を調べる。
      for(const STATIC_MESH_VERTEX& vertex : part.mesh.vertices){
        // 底面から離れた頂点は、接地面に含めない。
        if(vertex.position.y > limit_height)continue;

        minimum = XMFLOAT2{std::min(minimum.x,vertex.position.x),std::min(minimum.y,vertex.position.z)};
        maximum = XMFLOAT2{std::max(maximum.x,vertex.position.x),std::max(maximum.y,vertex.position.z)};
        is_found = true;
      }
    }

    // 該当する頂点があれば、求めた範囲を使う。
    if(is_found)return;

    // 該当する頂点がなければ、境界の箱のXZの範囲を使う。
    minimum = XMFLOAT2{data.boundsMin.x,data.boundsMin.z};
    maximum = XMFLOAT2{data.boundsMax.x,data.boundsMax.z};
  }

  // 最も高い（Yが最大の）頂点の位置を求める。頂点がなければ、境界の箱の最大の角を返す。
  // data: 頂点と境界の箱を持つモデル。
  XMFLOAT3 FindTopPoint(const STATIC_MODEL_DATA& data)
  {
    XMFLOAT3 top = data.boundsMax;
    float top_height = data.boundsMin.y;

    // 全ての部品の、全ての頂点から、最も高いものを探す。
    for(const STATIC_MODEL_PART& part : data.parts){
      // 部品の全ての頂点を調べる。
      for(const STATIC_MESH_VERTEX& vertex : part.mesh.vertices){
        // これまでの最高の高さ以下の頂点は、更新しない。
        if(vertex.position.y <= top_height)continue;

        top_height = vertex.position.y;
        top = vertex.position;
      }
    }
    return top;
  }
}

//========= ライフサイクル関数=========
// 部品ごとのBufferと、材質ごとの画像を生成する。
bool ShadowModel::Initialize(ID3D11Device* device,const STATIC_MODEL_DATA& data)
{
  // 旧所有参照を先に解放する。以後の失敗でも、旧状態へは復帰しない。
  Uninit();

  // Deviceがない、または部品がなければ、生成できない。
  if(device == nullptr || data.parts.empty())return false;

  // 材質ごとの画像を先に生成し、部品が共有する。
  const std::vector<ComPtr<ID3D11ShaderResourceView>> textures = CreateMaterialTextures(*device,data);
  m_parts.reserve(data.parts.size());

  // 部品ごとに、Bufferを生成し、材質の色と画像を設定する。最初に失敗した時点で、部分Resourceを解放して失敗を返す。
  for(const STATIC_MODEL_PART& part : data.parts){
    DRAW_PART draw_part{};

    // 部品のBufferの生成に失敗したら、生成済みの部品を解放して失敗を返す。
    if(!draw_part.renderer.Initialize(device,part.mesh)){
      Uninit();
      return false;
    }

    // 材質の番号が範囲内なら、色と画像を反映する。画像は、Rendererの生成後に設定する（生成時に、画像が解放されるため）。
    if(part.materialIndex < data.materials.size()){
      const STATIC_MODEL_MATERIAL& material = data.materials[part.materialIndex];
      draw_part.color = material.diffuseColor;
      draw_part.renderer.SetTexture(textures[part.materialIndex]);
      draw_part.hasTexture = textures[part.materialIndex] != nullptr;

      // 自発光色は、画像を持たない材質だけ使う。画像つきの材質の自発光は、扱わない。黒でなければ、光る面とする。
      if(material.diffuseImageData.empty()){
        draw_part.emissive = material.emissiveColor;
        draw_part.isEmissive = material.emissiveColor.x + material.emissiveColor.y + material.emissiveColor.z > 0.0f;
      }
    }
    m_parts.push_back(std::move(draw_part));
  }

  // 全ての部品を生成できたら、境界の箱と、接地面の範囲と、最上点を保持する。
  m_boundsMin = data.boundsMin;
  m_boundsMax = data.boundsMax;
  CalculateFootprint(data,m_footprintMin,m_footprintMax);
  m_topPoint = FindTopPoint(data);
  return true;
}

// 所有参照を解放する。
void ShadowModel::Uninit()
{
  m_parts.clear();
  m_boundsMin = XMFLOAT3{};
  m_boundsMax = XMFLOAT3{};
  m_footprintMin = XMFLOAT2{};
  m_footprintMax = XMFLOAT2{};
  m_topPoint = XMFLOAT3{};
}

//========= 接地面の確認関数=========
// 接地面を、範囲の内側へ入れるための、XZ方向の移動量を求める。
XMFLOAT2 ShadowModel::CalculateFootprintShift(const XMMATRIX& world,const XMFLOAT2& limitMinimum,const XMFLOAT2& limitMaximum) const
{
  // 接地面の4つの角を、ワールドへ変換して、ワールドのXZの範囲を求める。
  const XMFLOAT2 corners[4]{m_footprintMin,XMFLOAT2{m_footprintMax.x,m_footprintMin.y},m_footprintMax,XMFLOAT2{m_footprintMin.x,m_footprintMax.y}};
  XMFLOAT2 world_min{};
  XMFLOAT2 world_max{};

  // 4つの角を順に変換し、最初の角を初期値として、範囲を広げる。
  for(std::size_t corner_index = 0; corner_index < 4; ++corner_index){
    XMFLOAT3 point{};
    XMStoreFloat3(&point,XMVector3TransformCoord(XMVectorSet(corners[corner_index].x,m_boundsMin.y,corners[corner_index].y,1.0f),world));
    world_min = corner_index == 0 ? XMFLOAT2{point.x,point.z} : XMFLOAT2{std::min(world_min.x,point.x),std::min(world_min.y,point.z)};
    world_max = corner_index == 0 ? XMFLOAT2{point.x,point.z} : XMFLOAT2{std::max(world_max.x,point.x),std::max(world_max.y,point.z)};
  }

  // はみ出した分だけ、範囲の内側へ戻す。
  return XMFLOAT2{CalculateAxisShift(world_min.x,world_max.x,limitMinimum.x,limitMaximum.x),CalculateAxisShift(world_min.y,world_max.y,limitMinimum.y,limitMaximum.y)};
}

//========= 描画関数=========
// 全ての部品を描く。
void ShadowModel::Draw(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,const SHADOW_DRAW_PARAMS& params) const
{
  // 引数の自発光が有効（強さが0より大きい）なら、光る面の色を、引数の色へ置き換える。
  const bool is_override = params.emissiveStrength > 0.0f;
  const XMFLOAT3 override_emissive{params.emissiveColor.x * params.emissiveStrength,params.emissiveColor.y * params.emissiveStrength,
    params.emissiveColor.z * params.emissiveStrength};

  // 部品ごとに、材質の色を、乗算色へ掛け、画像の使用を、部品の画像の有無で決めて描く。自発光は、強さ1で渡す。
  for(const DRAW_PART& part : m_parts){
    SHADOW_DRAW_PARAMS part_params = params;
    part_params.color = XMFLOAT4{params.color.x * part.color.x,params.color.y * part.color.y,params.color.z * part.color.z,params.color.w * part.color.w};
    part_params.useTexture = part.hasTexture;
    part_params.emissiveColor = (is_override && part.isEmissive) ? override_emissive : part.emissive;
    part_params.emissiveStrength = 1.0f;
    part.renderer.Draw(context,pipeline,part_params);
  }
}