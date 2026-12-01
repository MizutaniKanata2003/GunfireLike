#include "../H/ShadowLitPipeline.h"

// 影付きの静的モデルの描画Pipelineの、Shader・Input Layout・定数Buffer・Samplerの生成と解放、深度パス・本描画の開始設定、Objectごとの定数の転送を実装する。

//========= C++標準ライブラリ インクルード=========
#include <cstddef> // offsetofで、頂点属性のOffsetをInput Layoutへ指定する。
#include <vector> // std::vector<char>で、CSOのバイナリデータを連続領域へ保持する。

//========= Framework インクルード=========
#include "Framework/3D/H/StaticMeshData.h"
#include "Framework/DirectX/H/GraphicsErrorLog.h"
#include "Framework/DirectX/H/SamplerFactory.h"
#include "Framework/DirectX/H/ShaderBinaryLoader.h"
#include "Framework/DirectX/H/ShadowPass.h"

// Shaderのパス、定数Bufferのslot、頂点属性名と、定数の組立てをまとめる。
namespace
{
  //========= Shaderファイルパス定数=========
  // 深度パス用のVertex ShaderのCSOファイルパス。
  constexpr char ns_DEPTH_VERTEX_SHADER_CSO_PATH[] = "Shaders/ShadowDepthVS.cso";
  // 影付きの描画用のVertex ShaderのCSOファイルパス。
  constexpr char ns_LIT_VERTEX_SHADER_CSO_PATH[] = "Shaders/ShadowLitVS.cso";
  // 影付きの描画用のPixel ShaderのCSOファイルパス。
  constexpr char ns_LIT_PIXEL_SHADER_CSO_PATH[] = "Shaders/ShadowLitPS.cso";

  //========= 定数Bufferのslot=========
  // Camera定数をBindするVertex Shaderのslot。ShaderCommon.hlslのb0。
  constexpr UINT ns_CAMERA_SLOT = 0;
  // Object定数をBindするslot。ShaderCommon.hlslのb1。
  constexpr UINT ns_OBJECT_SLOT = 1;
  // Material定数をBindするslot。ShaderCommon.hlslのb2。
  constexpr UINT ns_MATERIAL_SLOT = 2;
  // 影付きの光の定数をBindするPixel Shaderのslot。ShadowCommon.hlslのb6。
  constexpr UINT ns_SHADOW_SCENE_SLOT = 6;
  // 自発光の定数をBindするPixel Shaderのslot。ShadowLitPS.hlslのb7。
  constexpr UINT ns_SHADOW_MATERIAL_SLOT = 7;
  // 画像用SamplerをsetするPixel Shaderのslot。ShadowLitPS.hlslのs0。
  constexpr UINT ns_TEXTURE_SAMPLER_SLOT = 0;

  //========= Input Layout定数=========
  // 頂点属性のセマンティック名。ShadowLitVS.hlslの入力と対応する。
  constexpr char ns_POSITION_SEMANTIC_NAME[] = "POSITION";
  constexpr char ns_NORMAL_SEMANTIC_NAME[] = "NORMAL";
  constexpr char ns_TEXCOORD_SEMANTIC_NAME[] = "TEXCOORD";

  //========= Shaderの指定=========
  // 生成するShaderのCSOのパスと、生成失敗のログに使うAPI名。補助関数の引数の数を減らすためにまとめる。
  struct SHADER_SOURCE
  {
    // CSOファイルのパス。
    const char* path{};
    // 生成失敗のログに使うAPI名。
    const wchar_t* apiName{};
  };

  // CSOを読み込み、Vertex Shaderを生成する。読込の失敗のログは、ShaderBinaryLoaderが記録する。
  // device: 生成に使うDevice。
  // source: CSOのパスと、失敗のログに使うAPI名。
  // binary: 読み込んだバイナリの出力先。Input Layoutの生成に使うため、呼出側が保持する。
  // output: 生成したShaderの出力先。
  // 戻り値: 成功したらtrue。
  bool CreateVertexShader(ID3D11Device& device,const SHADER_SOURCE& source,std::vector<char>& binary,ComPtr<ID3D11VertexShader>& output)
  {
    // CSOの読込に失敗したら、falseを返す。
    if(!ShaderBinaryLoader::Load(source.path,binary))return false;

    // CSOの先頭とバイト長を使って、Vertex Shaderを生成する。失敗したら、API名とHRESULTを記録して失敗を返す。
    const HRESULT shader_result = device.CreateVertexShader(binary.data(),binary.size(),nullptr,output.GetAddressOf());
    if(FAILED(shader_result)){
      GraphicsErrorLog::Write(source.apiName,shader_result);
      return false;
    }
    return true;
  }

  // CSOを読み込み、Pixel Shaderを生成する。読込の失敗のログは、ShaderBinaryLoaderが記録する。
  // device: 生成に使うDevice。
  // source: CSOのパスと、失敗のログに使うAPI名。
  // output: 生成したShaderの出力先。
  // 戻り値: 成功したらtrue。
  bool CreatePixelShader(ID3D11Device& device,const SHADER_SOURCE& source,ComPtr<ID3D11PixelShader>& output)
  {
    // CSOの読込に失敗したら、falseを返す。バイナリは、生成後に不要になる。
    std::vector<char> binary{};
    if(!ShaderBinaryLoader::Load(source.path,binary))return false;

    // Pixel Shaderを生成する。失敗したら、API名とHRESULTを記録して失敗を返す。
    const HRESULT shader_result = device.CreatePixelShader(binary.data(),binary.size(),nullptr,output.GetAddressOf());
    if(FAILED(shader_result)){
      GraphicsErrorLog::Write(source.apiName,shader_result);
      return false;
    }
    return true;
  }

  // 定数Bufferを1つ生成する。失敗したら、API名とHRESULTを記録する。
  // device: 生成に使うDevice。
  // buffer: 生成する定数Buffer。
  // apiName: 失敗のログに使うAPI名。
  // 戻り値: 成功したらtrue。
  template<class TValue>
  bool InitConstantBuffer(ID3D11Device& device,ConstantBuffer<TValue>& buffer,const wchar_t* apiName)
  {
    HRESULT buffer_result{};

    // 生成に失敗したら、API名とHRESULTを記録して失敗を返す。
    if(!buffer.Init(&device,buffer_result)){
      GraphicsErrorLog::Write(apiName,buffer_result);
      return false;
    }
    return true;
  }

  // 視点のView・Projection行列から、Camera定数を作る。View*Projectionの順に合成し、転置して保存する（HLSLの行列の格納に合わせる）。
  // camera: View行列とProjection行列。
  CAMERA_CONSTANTS MakeCameraConstants(const CAMERA_MATRICES& camera)
  {
    CAMERA_CONSTANTS constants{};
    XMStoreFloat4x4(&constants.viewProjectionMatrix,XMMatrixTranspose(camera.view * camera.projection));
    return constants;
  }
}

//========= ライフサイクル関数=========
// Shader・定数Buffer・Samplerを生成する。
bool ShadowLitPipeline::Initialize(ID3D11Device* device)
{
  // 旧所有参照を先に解放する。以後の生成失敗でも、旧状態へは復帰しない。
  Uninit();

  // Deviceがなければ、生成できない。
  if(device == nullptr)return false;

  // Shader、定数Buffer、Samplerを、この順に生成する。最初に失敗した時点で、部分Resourceを解放してfalseを返す。
  if(!CreateDepthShader(*device) || !CreateLitShaders(*device) || !CreateConstantBuffers(*device)
     || !SamplerFactory::CreateLinear(device,D3D11_TEXTURE_ADDRESS_WRAP,m_textureSampler)){
    Uninit();
    return false;
  }
  return true;
}

// 所有参照を解放する。
void ShadowLitPipeline::Uninit()
{
  m_textureSampler.Reset();
  m_shadowSceneBuffer.Uninit();
  m_shadowMaterialBuffer.Uninit();
  m_materialBuffer.Uninit();
  m_objectBuffer.Uninit();
  m_cameraBuffer.Uninit();
  m_inputLayout.Reset();
  m_litPixelShader.Reset();
  m_litVertexShader.Reset();
  m_depthVertexShader.Reset();
}

// 描画に必要なResourceが全て揃っているかを返す。
bool ShadowLitPipeline::IsValid() const
{
  return m_depthVertexShader && m_litVertexShader && m_litPixelShader && m_inputLayout && m_textureSampler && m_cameraBuffer.IsValid()
    && m_objectBuffer.IsValid() && m_materialBuffer.IsValid() && m_shadowMaterialBuffer.IsValid() && m_shadowSceneBuffer.IsValid();
}

//========= 描画開始関数=========
// 深度パスの設定を行う。
void ShadowLitPipeline::BeginDepthPass(ID3D11DeviceContext& context,const CAMERA_MATRICES& lightCamera) const
{
  // 未初期化なら、何も設定しない。
  if(!IsValid())return;

  // 光のView*Projectionを、カメラの定数として転送する。深度用VSは、通常のVSと同じb0を読む。
  m_cameraBuffer.Update(&context,MakeCameraConstants(lightCamera));
  ID3D11Buffer* camera_buffers[]{m_cameraBuffer.Get()};
  ID3D11Buffer* object_buffers[]{m_objectBuffer.Get()};

  // Input Layout・Topology・深度用VSを設定し、Pixel Shaderは外す。深度だけを書くため、色は出力しない。
  context.IASetInputLayout(m_inputLayout.Get());
  context.IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  context.VSSetShader(m_depthVertexShader.Get(),nullptr,0);
  context.PSSetShader(nullptr,nullptr,0);

  // 深度用VSが読む、CameraとObjectの定数を接続する。
  context.VSSetConstantBuffers(ns_CAMERA_SLOT,1,camera_buffers);
  context.VSSetConstantBuffers(ns_OBJECT_SLOT,1,object_buffers);
}

// 本描画の設定を行う。
void ShadowLitPipeline::BeginLitPass(ID3D11DeviceContext& context,const CAMERA_MATRICES& camera,const SHADOW_SCENE_CONSTANTS& scene) const
{
  // 未初期化なら、何も設定しない。
  if(!IsValid())return;

  // 視点のカメラ定数と、光の定数を転送する。
  m_cameraBuffer.Update(&context,MakeCameraConstants(camera));
  m_shadowSceneBuffer.Update(&context,scene);

  // 定数Bufferの借用ポインターを、設定用の配列へまとめる。
  ID3D11Buffer* camera_buffers[]{m_cameraBuffer.Get()};
  ID3D11Buffer* object_buffers[]{m_objectBuffer.Get()};
  ID3D11Buffer* material_buffers[]{m_materialBuffer.Get()};
  ID3D11Buffer* shadow_material_buffers[]{m_shadowMaterialBuffer.Get()};
  ID3D11Buffer* shadow_scene_buffers[]{m_shadowSceneBuffer.Get()};
  ID3D11SamplerState* samplers[]{m_textureSampler.Get()};

  // Input Layout・Topology・影付きのVS/PSを設定する。
  context.IASetInputLayout(m_inputLayout.Get());
  context.IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  context.VSSetShader(m_litVertexShader.Get(),nullptr,0);
  context.PSSetShader(m_litPixelShader.Get(),nullptr,0);

  // Vertex Shaderの定数（Camera・Object・Material）を接続する。
  context.VSSetConstantBuffers(ns_CAMERA_SLOT,1,camera_buffers);
  context.VSSetConstantBuffers(ns_OBJECT_SLOT,1,object_buffers);
  context.VSSetConstantBuffers(ns_MATERIAL_SLOT,1,material_buffers);

  // Pixel Shaderの定数（Object・Material・光・自発光）と、画像用Samplerを接続する。
  context.PSSetConstantBuffers(ns_OBJECT_SLOT,1,object_buffers);
  context.PSSetConstantBuffers(ns_MATERIAL_SLOT,1,material_buffers);
  context.PSSetConstantBuffers(ns_SHADOW_SCENE_SLOT,1,shadow_scene_buffers);
  context.PSSetConstantBuffers(ns_SHADOW_MATERIAL_SLOT,1,shadow_material_buffers);
  context.PSSetSamplers(ns_TEXTURE_SAMPLER_SLOT,1,samplers);
}

// 光ごとのシャドウマップのSRVを、Pixel Shaderのシャドウマップ用slotへ設定する。
void ShadowLitPipeline::BindShadowMaps(ID3D11DeviceContext& context,const std::array<ID3D11ShaderResourceView*,SHADOW_LIGHT::ns_MAX_LIGHT_COUNT>& views) const
{
  context.PSSetShaderResources(SHADOW_PASS::ns_FIRST_SHADOW_TEXTURE_SLOT,SHADOW_LIGHT::ns_MAX_LIGHT_COUNT,views.data());
}

//========= 定数転送関数=========
// 1つのObjectの、Object・Material・自発光の定数を転送する。
void ShadowLitPipeline::UpdateObject(ID3D11DeviceContext& context,const SHADOW_DRAW_PARAMS& params) const
{
  // 未初期化なら、何も転送しない。
  if(!IsValid())return;

  // World行列を、HLSLの格納に合わせて転置して保存し、色と合わせてObject定数にする。
  OBJECT_CONSTANTS object_constants{};
  XMStoreFloat4x4(&object_constants.worldMatrix,XMMatrixTranspose(XMLoadFloat4x4(&params.worldMatrix)));
  object_constants.color = params.color;

  // UV倍率と、画像の使用（使う場合は1、使わない場合は0）をMaterial定数にする。baseColorとpaddingは、既定値のまま残す。
  MATERIAL_CONSTANTS material_constants{};
  material_constants.uvTiling = params.uvTiling;
  material_constants.useTexture = params.useTexture ? 1.0f : 0.0f;

  // 自発光の色と強さを、自発光の定数にする。
  SHADOW_MATERIAL_CONSTANTS shadow_material_constants{};
  shadow_material_constants.emissiveColor = params.emissiveColor;
  shadow_material_constants.emissiveStrength = params.emissiveStrength;

  // 3つの定数Bufferへ転送する。Bindは、Begin系で済んでいる。
  m_objectBuffer.Update(&context,object_constants);
  m_materialBuffer.Update(&context,material_constants);
  m_shadowMaterialBuffer.Update(&context,shadow_material_constants);
}

//========= 生成の補助関数=========
// 深度用のVertex Shaderを生成する。
bool ShadowLitPipeline::CreateDepthShader(ID3D11Device& device)
{
  // Input Layoutは、影付きのVSで作る。深度用のVSのバイナリは、生成後に不要になる。
  std::vector<char> binary{};
  return CreateVertexShader(device,SHADER_SOURCE{ns_DEPTH_VERTEX_SHADER_CSO_PATH,L"ID3D11Device::CreateVertexShader(ShadowDepthVS)"},binary,m_depthVertexShader);
}

// 影付きのVertex Shader・Input Layout・Pixel Shaderを生成する。
bool ShadowLitPipeline::CreateLitShaders(ID3D11Device& device)
{
  // 影付きのVertex Shaderを生成する。Input Layoutの生成に、バイナリを使うため、保持する。
  std::vector<char> vertex_binary{};
  if(!CreateVertexShader(device,SHADER_SOURCE{ns_LIT_VERTEX_SHADER_CSO_PATH,L"ID3D11Device::CreateVertexShader(ShadowLitVS)"},vertex_binary,m_litVertexShader))return false;

  // 位置・法線・UVを、Slot0の頂点単位データとして読む。offsetofは、構造体の先頭からのバイト位置。
  const D3D11_INPUT_ELEMENT_DESC input_elements[]
  {
    {ns_POSITION_SEMANTIC_NAME,0,DXGI_FORMAT_R32G32B32_FLOAT,0,offsetof(STATIC_MESH_VERTEX,position),D3D11_INPUT_PER_VERTEX_DATA,0},
    {ns_NORMAL_SEMANTIC_NAME,0,DXGI_FORMAT_R32G32B32_FLOAT,0,offsetof(STATIC_MESH_VERTEX,normal),D3D11_INPUT_PER_VERTEX_DATA,0},
    {ns_TEXCOORD_SEMANTIC_NAME,0,DXGI_FORMAT_R32G32_FLOAT,0,offsetof(STATIC_MESH_VERTEX,uv),D3D11_INPUT_PER_VERTEX_DATA,0}
  };
  const HRESULT layout_result = device.CreateInputLayout(input_elements,ARRAYSIZE(input_elements),vertex_binary.data(),vertex_binary.size(),
                                                         m_inputLayout.GetAddressOf());

  // Layout生成失敗なら、API名とHRESULTを記録して失敗を返す。
  if(FAILED(layout_result)){
    GraphicsErrorLog::Write(L"ID3D11Device::CreateInputLayout(STATIC_MESH_VERTEX)",layout_result);
    return false;
  }

  // 影付きのPixel Shaderを、読込から生成まで行う。
  return CreatePixelShader(device,SHADER_SOURCE{ns_LIT_PIXEL_SHADER_CSO_PATH,L"ID3D11Device::CreatePixelShader(ShadowLitPS)"},m_litPixelShader);
}

// 5つの定数Bufferを生成する。
bool ShadowLitPipeline::CreateConstantBuffers(ID3D11Device& device)
{
  // Camera・Object・Material・自発光・光の順に生成する。最初に失敗した時点で、falseを返す。失敗のログは、補助関数が記録する。
  return InitConstantBuffer(device,m_cameraBuffer,L"ID3D11Device::CreateBuffer(CAMERA_CONSTANTS)")
    && InitConstantBuffer(device,m_objectBuffer,L"ID3D11Device::CreateBuffer(OBJECT_CONSTANTS)")
    && InitConstantBuffer(device,m_materialBuffer,L"ID3D11Device::CreateBuffer(MATERIAL_CONSTANTS)")
    && InitConstantBuffer(device,m_shadowMaterialBuffer,L"ID3D11Device::CreateBuffer(SHADOW_MATERIAL_CONSTANTS)")
    && InitConstantBuffer(device,m_shadowSceneBuffer,L"ID3D11Device::CreateBuffer(SHADOW_SCENE_CONSTANTS)");
}