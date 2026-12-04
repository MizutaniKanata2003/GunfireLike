#include "../H/ShadowDepthViewer.h"

// シャドウマップの深度表示の、Shader・定数Bufferの生成と解放、画面の隅への描画を実装する。

//========= C++標準ライブラリ インクルード=========
#include <vector> // std::vector<char>で、CSOのバイナリデータを連続領域へ保持する。

//========= Framework インクルード=========
#include "Framework/DirectX/H/GraphicsErrorLog.h"
#include "Framework/DirectX/H/ShaderBinaryLoader.h"

// 深度表示のShaderパスと、定数Bufferのslotをまとめる。
namespace
{
  //========= Shaderファイルパス定数=========
  // 深度表示用のVertex ShaderのCSOファイルパス。
  constexpr char ns_VERTEX_SHADER_CSO_PATH[] = "Shaders/ShadowDepthViewVS.cso";
  // 深度表示用のPixel ShaderのCSOファイルパス。
  constexpr char ns_PIXEL_SHADER_CSO_PATH[] = "Shaders/ShadowDepthViewPS.cso";

  //========= Slot定数=========
  // 近・遠のClip距離を、Bindするパイプラインのslot。ShadowDepthViewPS.hlslのb0。
  constexpr UINT ns_CONSTANT_SLOT = 0;
  // 深度のTextureを、Bindするパイプラインのslot。ShadowDepthViewPS.hlslのt0。
  constexpr UINT ns_TEXTURE_SLOT = 0;
  // 全画面三角形の頂点数。頂点Bufferは使わず、頂点番号で作る。
  constexpr UINT ns_VERTEX_COUNT = 3;
}

//========= ライフサイクル関数=========
// VS・PS・定数Bufferを生成する。
bool ShadowDepthViewer::Initialize(ID3D11Device* device)
{
  // 旧所有参照を先に解放する。以後の生成失敗でも、旧状態へは復帰しない。
  Uninit();

  // Deviceがなければ、生成できない。
  if(device == nullptr)return false;

  // 定数Bufferの生成結果を受け取る変数。
  HRESULT buffer_result{};

  // Shaderと定数Bufferを、この順に生成する。最初に失敗した時点で、部分Resourceを解放してfalseを返す。
  if(!CreateShaders(*device) || !m_constantBuffer.Init(device,buffer_result)){
    // 定数Bufferの生成に失敗した場合だけ、結果を記録する。Shaderの失敗は、生成側が記録済み。
    if(FAILED(buffer_result))GraphicsErrorLog::Write(L"ID3D11Device::CreateBuffer(DEPTH_VIEW_CONSTANTS)",buffer_result);
    Uninit();
    return false;
  }
  return true;
}

// 所有参照を解放する。
void ShadowDepthViewer::Uninit()
{
  m_constantBuffer.Uninit();
  m_pixelShader.Reset();
  m_vertexShader.Reset();
}

//========= 描画関数=========
// シャドウマップを、指定した正方形の範囲へ描く。
void ShadowDepthViewer::Draw(ID3D11DeviceContext& context,ID3D11ShaderResourceView* depthView,const DEPTH_VIEW_PARAMS& params) const
{
  // 未初期化、または表示するSRVがなければ、何も描かない。
  if(!IsValid() || depthView == nullptr)return;

  // 現在のViewport（描画領域）を取得する。
  UINT viewport_count = 1;
  D3D11_VIEWPORT saved_viewport{};
  context.RSGetViewports(&viewport_count,&saved_viewport);

  // Viewportを取得できなければ、描かない。
  if(viewport_count == 0)return;

  // 近・遠のClip距離を転送し、描画領域の左上を原点にした、正方形のViewportへ切り替える。
  DEPTH_VIEW_CONSTANTS constants{};
  constants.nearPlane = params.nearPlane;
  constants.farPlane = params.farPlane;
  m_constantBuffer.Update(&context,constants);
  const D3D11_VIEWPORT view_viewport{saved_viewport.TopLeftX + params.left,saved_viewport.TopLeftY + params.top,params.size,params.size,0.0f,1.0f};
  context.RSSetViewports(1,&view_viewport);

  // 頂点Bufferなしの全画面三角形を、VS・PS・定数Buffer・深度のSRVを設定して描く。
  ID3D11Buffer* constant_buffers[]{m_constantBuffer.Get()};
  ID3D11ShaderResourceView* views[]{depthView};
  context.IASetInputLayout(nullptr);
  context.IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  context.VSSetShader(m_vertexShader.Get(),nullptr,0);
  context.PSSetShader(m_pixelShader.Get(),nullptr,0);
  context.PSSetConstantBuffers(ns_CONSTANT_SLOT,1,constant_buffers);
  context.PSSetShaderResources(ns_TEXTURE_SLOT,1,views);
  context.Draw(ns_VERTEX_COUNT,0);

  // t0のSRVを外し、Viewportを描画前の状態へ戻す。次の描画や、深度パスで、同じTextureを書き込めるようにする。
  ID3D11ShaderResourceView* null_views[]{nullptr};
  context.PSSetShaderResources(ns_TEXTURE_SLOT,1,null_views);
  context.RSSetViewports(1,&saved_viewport);
}

//========= 生成の補助関数=========
// VSとPSを、CSOの読込から順に生成する。
bool ShadowDepthViewer::CreateShaders(ID3D11Device& device)
{
  // Vertex ShaderのCSOを読み込む。読込の失敗のログは、ShaderBinaryLoaderが記録する。
  std::vector<char> vertex_binary{};

  // 読込に失敗したら、Vertex Shaderを生成せず、失敗を返す。
  if(!ShaderBinaryLoader::Load(ns_VERTEX_SHADER_CSO_PATH,vertex_binary))return false;

  // Vertex Shaderを生成する。Input Layoutは、入力がないため作らない。
  const HRESULT vertex_result = device.CreateVertexShader(vertex_binary.data(),vertex_binary.size(),nullptr,m_vertexShader.GetAddressOf());

  // 生成に失敗したら、API名とHRESULTを記録して失敗を返す。
  if(FAILED(vertex_result)){
    GraphicsErrorLog::Write(L"ID3D11Device::CreateVertexShader(ShadowDepthViewVS)",vertex_result);
    return false;
  }

  // Pixel ShaderのCSOを読み込む。読込の失敗のログは、ShaderBinaryLoaderが記録する。
  std::vector<char> pixel_binary{};

  // 読込に失敗したら、Pixel Shaderを生成せず、失敗を返す。
  if(!ShaderBinaryLoader::Load(ns_PIXEL_SHADER_CSO_PATH,pixel_binary))return false;

  // Pixel Shaderを生成する。
  const HRESULT pixel_result = device.CreatePixelShader(pixel_binary.data(),pixel_binary.size(),nullptr,m_pixelShader.GetAddressOf());

  // 生成に失敗したら、API名とHRESULTを記録して失敗を返す。
  if(FAILED(pixel_result)){
    GraphicsErrorLog::Write(L"ID3D11Device::CreatePixelShader(ShadowDepthViewPS)",pixel_result);
    return false;
  }
  return true;
}