#include "../H/ShadowLampGlow.h"

// 光の演出（電球・光の筋）の、Shader・メッシュの生成と解放、向きの計算、描画を実装する。

//========= C++標準ライブラリ インクルード=========
#include <cmath> // std::acos・std::cos・std::sin・std::tanで、向きの回転と、円錐の頂点と、広がりを求める。
#include <vector> // CSOのバイナリデータを、連続領域へ保持する。

//========= Framework インクルード=========
#include "Framework/3D/H/PrimitiveMeshFactory.h"
#include "Framework/DirectX/H/GraphicsErrorLog.h"
#include "Framework/DirectX/H/ShaderBinaryLoader.h"

// 設定値と、メッシュ・向きの計算をまとめる。
namespace
{
  //========= Shaderファイルパス定数=========
  // 光の筋用のPixel ShaderのCSOファイルパス。
  constexpr char ns_BEAM_PIXEL_SHADER_CSO_PATH[] = "Shaders/ShadowBeamPS.cso";

  //========= 電球の設定=========
  // 電球の円盤の、半径。単位はワールド距離。かさの口の大きさに合わせる。
  constexpr float ns_BULB_RADIUS = 0.12f;
  // 円盤の厚み。単位はワールド距離。
  constexpr float ns_BULB_THICKNESS = 0.02f;
  // 円盤の円周の分割数。
  constexpr unsigned int ns_BULB_SEGMENT_COUNT = 24;
  // 円盤を、光の位置から、光の向きと逆（ライトの本体の側）へ下げる距離。光源の位置にある円盤が、光の筋の出発点を覆わないようにする。
  constexpr float ns_BULB_BACK_OFFSET = 0.03f;
  // 電球の自発光の強さ。光の色へ掛ける。1を超えると、白へ飽和して、まぶしく見える。
  constexpr float ns_BULB_EMISSIVE_STRENGTH = 3.0f;

  //========= 光の筋の設定=========
  // 円錐の長さ。単位はワールド距離。机・壁・床との深度の比較で、手前で切れる。
  constexpr float ns_BEAM_LENGTH = 6.0f;
  // 円錐の円周の分割数。
  constexpr unsigned int ns_BEAM_SEGMENT_COUNT = 32;
  // 殻の数。多いほど、縁がなめらかになる。
  constexpr unsigned int ns_BEAM_LAYER_COUNT = 6;
  // 最も内側の殻の、外側の殻に対する大きさの割合。
  constexpr float ns_BEAM_INNER_SCALE = 0.35f;
  // 殻1枚の、基本の濃さ（Alpha）。Pixel Shaderで、Spotの減衰・影・長さに沿った減衰を掛け、殻の数だけ重なる。
  constexpr float ns_BEAM_LAYER_ALPHA = 0.07f;
  // 円錐の向きと、光の向きが、ほぼ同じ・ほぼ逆とみなす、cosineの値。
  constexpr float ns_PARALLEL_COSINE = 0.9999f;
  // 度から、ラジアンへの変換の倍率。
  constexpr float ns_DEGREES_TO_RADIANS = 3.14159265f / 180.0f;

  // 単位の円錐のメッシュを作る。頂点（原点）から、底面（Y=-1、半径1）へ広がり、三角形は、外側から見て時計回り。UVのVは、頂点で0、底面で1。
  // segmentCount: 円周の分割数。
  STATIC_MESH_DATA MakeConeMesh(unsigned int segmentCount)
  {
    STATIC_MESH_DATA mesh{};

    // 底面の円周の頂点（継ぎ目の分、1つ多い）を作る。続けて、頂点を、分割ごとに作る（UVのUを、隣と揃えるため）。
    for(unsigned int index = 0; index <= segmentCount; ++index){
      const float ratio = static_cast<float>(index) / static_cast<float>(segmentCount);
      const float angle = ratio * 2.0f * 3.14159265f;
      mesh.vertices.push_back(STATIC_MESH_VERTEX{XMFLOAT3{std::cos(angle),-1.0f,std::sin(angle)},XMFLOAT3{0.0f,1.0f,0.0f},XMFLOAT2{ratio,1.0f}});
    }
    for(unsigned int index = 0; index < segmentCount; ++index){
      const float ratio = (static_cast<float>(index) + 0.5f) / static_cast<float>(segmentCount);
      mesh.vertices.push_back(STATIC_MESH_VERTEX{XMFLOAT3{0.0f,0.0f,0.0f},XMFLOAT3{0.0f,1.0f,0.0f},XMFLOAT2{ratio,0.0f}});
    }

    // 側面の三角形を、頂点・次の円周の頂点・今の円周の頂点の順に並べる（外側から見て時計回り）。
    const unsigned int apex_start = segmentCount + 1;
    for(unsigned int index = 0; index < segmentCount; ++index){
      mesh.indices.push_back(apex_start + index);
      mesh.indices.push_back(index + 1);
      mesh.indices.push_back(index);
    }
    return mesh;
  }

  // モデルの空間の-Y方向を、指定の向きへ合わせる回転行列を作る。
  // direction: 合わせる向き。長さが0でないこと。
  XMMATRIX MakeAlignMatrix(const XMFLOAT3& direction)
  {
    // 元の向き(0,-1,0)と、目標の向きの、内積と外積から、回転軸と角度を求める。ほぼ同じ向きなら、回転なし。ほぼ逆なら、X軸で180度。
    const XMVECTOR from = XMVectorSet(0.0f,-1.0f,0.0f,0.0f);
    const XMVECTOR to = XMVector3Normalize(XMLoadFloat3(&direction));
    const float cosine = XMVectorGetX(XMVector3Dot(from,to));
    if(cosine > ns_PARALLEL_COSINE)return XMMatrixIdentity();
    if(cosine < -ns_PARALLEL_COSINE)return XMMatrixRotationX(3.14159265f);

    return XMMatrixRotationAxis(XMVector3Normalize(XMVector3Cross(from,to)),std::acos(cosine));
  }
}

//========= ライフサイクル関数=========
// 光の筋のPixel Shaderと、電球・光の筋のメッシュを生成する。
bool ShadowLampGlow::Initialize(ID3D11Device* device)
{
  // 旧所有参照を先に解放する。以後の失敗でも、旧状態へは復帰しない。
  Uninit();
  if(device == nullptr)return false;

  // Pixel Shaderを読み込んで生成する。読込の失敗のログは、ShaderBinaryLoaderが記録する。
  std::vector<char> binary{};
  if(!ShaderBinaryLoader::Load(ns_BEAM_PIXEL_SHADER_CSO_PATH,binary))return false;
  const HRESULT shader_result = device->CreatePixelShader(binary.data(),binary.size(),nullptr,m_beamPixelShader.GetAddressOf());
  if(FAILED(shader_result)){
    GraphicsErrorLog::Write(L"ID3D11Device::CreatePixelShader(ShadowBeamPS)",shader_result);
    return false;
  }

  // 電球の円盤と、光の筋の円錐を生成する。最初に失敗した時点で、部分Resourceを解放してfalseを返す。
  if(!m_bulb.Initialize(device,PrimitiveMeshFactory::CreateCylinder(1.0f,ns_BULB_THICKNESS,ns_BULB_SEGMENT_COUNT))
     || !m_beam.Initialize(device,MakeConeMesh(ns_BEAM_SEGMENT_COUNT))){
    Uninit();
    return false;
  }
  return true;
}

// 所有参照を解放する。
void ShadowLampGlow::Uninit()
{
  m_beam.Uninit();
  m_bulb.Uninit();
  m_beamPixelShader.Reset();
}

//========= 描画関数=========
// 電球を描く。
void ShadowLampGlow::DrawBulb(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,const SHADOW_LIGHT_SETTINGS& light) const
{
  if(!IsValid())return;

  // 円盤を、光の向きへ向け、光の位置から、少しライトの側へ下げて置く。行ベクトルの順で、拡大、回転、移動の順に適用する。
  const XMVECTOR direction = XMVector3Normalize(XMLoadFloat3(&light.direction));
  XMFLOAT3 position{};
  XMStoreFloat3(&position,XMVectorSubtract(XMLoadFloat3(&light.position),XMVectorScale(direction,ns_BULB_BACK_OFFSET)));
  const XMMATRIX world = XMMatrixScaling(ns_BULB_RADIUS,1.0f,ns_BULB_RADIUS) * MakeAlignMatrix(light.direction)
    * XMMatrixTranslation(position.x,position.y,position.z);

  // 拡散色は黒にして、光の影響を消し、自発光だけで描く。
  SHADOW_DRAW_PARAMS params{};
  XMStoreFloat4x4(&params.worldMatrix,world);
  params.color = XMFLOAT4{0.0f,0.0f,0.0f,1.0f};
  params.emissiveColor = light.color;
  params.emissiveStrength = ns_BULB_EMISSIVE_STRENGTH;
  m_bulb.Draw(context,pipeline,params);
}

// 光の筋を描く。
void ShadowLampGlow::DrawBeam(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,const SHADOW_LIGHT_SETTINGS& light) const
{
  if(!IsValid())return;

  // Pixel Shaderを、光の筋用へ入れ替える。外側の殻の半径は、長さと、円錐の外側の半角から求める。
  context.PSSetShader(m_beamPixelShader.Get(),nullptr,0);
  const float outer_radius = ns_BEAM_LENGTH * std::tan(light.outerConeDegrees * ns_DEGREES_TO_RADIANS);
  const XMMATRIX align = MakeAlignMatrix(light.direction);
  const XMMATRIX move = XMMatrixTranslation(light.position.x,light.position.y,light.position.z);

  // 内側の殻から外側の殻まで、半径を少しずつ変えて、同じ円錐を重ねて描く。濃さは、殻1枚分。
  for(unsigned int layer = 0; layer < ns_BEAM_LAYER_COUNT; ++layer){
    const float ratio = static_cast<float>(layer) / static_cast<float>(ns_BEAM_LAYER_COUNT - 1);
    const float radius = outer_radius * (ns_BEAM_INNER_SCALE + (1.0f - ns_BEAM_INNER_SCALE) * ratio);

    SHADOW_DRAW_PARAMS params{};
    XMStoreFloat4x4(&params.worldMatrix,XMMatrixScaling(radius,ns_BEAM_LENGTH,radius) * align * move);
    params.color = XMFLOAT4{1.0f,1.0f,1.0f,ns_BEAM_LAYER_ALPHA};
    m_beam.Draw(context,pipeline,params);
  }
}