#include "../H/ShadowModel.h"

// 静的モデルの、部品ごとのBufferと、材質ごとの画像の生成・解放と、全部品の描画を実装する。

//========= C++標準ライブラリ インクルード=========
#include <string> // 画像の名前を、ログ用の文字列へ変換する。

//========= Framework インクルード=========
#include "Framework/DirectX/H/TextureLoader.h"

// 材質ごとの画像の生成をまとめる。
namespace
{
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
      if(material.diffuseImageData.empty())continue;

      // ログ用の名前は、画像のパスを、そのまま広い文字へ並べ替える。
      const std::wstring name(material.diffuseTexturePath.begin(),material.diffuseTexturePath.end());
      const ENCODED_IMAGE_VIEW image{material.diffuseImageData.data(),material.diffuseImageData.size(),name,true};
      static_cast<void>(TextureLoader::LoadWicTextureFromMemory(&device,image,textures[material_index]));
    }
    return textures;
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
    if(!draw_part.renderer.Initialize(device,part.mesh)){
      Uninit();
      return false;
    }

    // 材質の番号が範囲内なら、色と画像を反映する。画像は、Rendererの生成後に設定する（生成時に、画像が解放されるため）。
    if(part.materialIndex < data.materials.size()){
      draw_part.color = data.materials[part.materialIndex].diffuseColor;
      draw_part.renderer.SetTexture(textures[part.materialIndex]);
      draw_part.hasTexture = textures[part.materialIndex] != nullptr;
    }
    m_parts.push_back(std::move(draw_part));
  }

  // 全ての部品を生成できたら、境界の箱を保持する。
  m_boundsMin = data.boundsMin;
  m_boundsMax = data.boundsMax;
  return true;
}

// 所有参照を解放する。
void ShadowModel::Uninit()
{
  m_parts.clear();
  m_boundsMin = XMFLOAT3{};
  m_boundsMax = XMFLOAT3{};
}

//========= 描画関数=========
// 全ての部品を描く。
void ShadowModel::Draw(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,const SHADOW_DRAW_PARAMS& params) const
{
  // 部品ごとに、材質の色を、乗算色へ掛け、画像の使用を、部品の画像の有無で決めて描く。
  for(const DRAW_PART& part : m_parts){
    SHADOW_DRAW_PARAMS part_params = params;
    part_params.color = XMFLOAT4{params.color.x * part.color.x,params.color.y * part.color.y,params.color.z * part.color.z,params.color.w * part.color.w};
    part_params.useTexture = part.hasTexture;
    part.renderer.Draw(context,pipeline,part_params);
  }
}