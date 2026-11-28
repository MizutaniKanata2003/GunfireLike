#include "../H/ShadowPass.h"

// 影の深度パスの開始・終了（Stateの保存と復元）と、深度パス用Rasterizer State・比較Samplerの生成・解放を実装する。

//========= Framework インクルード=========
#include "Framework/DirectX/H/GraphicsErrorLog.h"
#include "Framework/DirectX/H/ShadowConstants.h"

// 深度のBias設定と、Samplerの設定をまとめる。
namespace
{
  //========= 深度Biasの設定=========
  // 深度に加える固定のBias。単位は、深度Bufferの最小刻みの整数倍。D32_FLOATでは、深度の指数部に応じた刻みになる。
  // 値を大きくすると、影の縞は減るが、影が物体から離れて見える（Peter Panning）。
  constexpr INT ns_DEPTH_BIAS = 1000;
  // 面の傾きに比例して加えるBiasの倍率。傾きが大きい面ほど、深度のずれが大きくなる縞を抑える。単位なし。
  constexpr FLOAT ns_SLOPE_SCALED_DEPTH_BIAS = 1.5f;
  // Biasの上限。0は上限なしを表す。
  constexpr FLOAT ns_DEPTH_BIAS_CLAMP = 0.0f;

  //========= 比較Samplerの設定=========
  // シャドウマップの範囲外を読んだ時の値。白（1.0）は最も遠い深度を表し、比較すると、必ず光が当たる側になる。
  constexpr FLOAT ns_BORDER_COLOR[4]{1.0f,1.0f,1.0f,1.0f};
}

//========= ライフサイクル関数=========
// 旧Resourceを解放した後、深度パス用Rasterizer Stateと比較Samplerを生成する。
bool ShadowPass::Initialize(ID3D11Device& device,D3D11_CULL_MODE cullMode)
{
  // 旧所有参照を先に解放する。以後の失敗でも、旧状態へは復帰しない。
  Uninit();

  // Rasterizer State、比較Samplerの順に生成する。最初に失敗した時点で、全て解放して失敗を返す。失敗のログは、各生成関数が記録する。
  if(!CreateRasterizerState(device,cullMode) || !CreateComparisonSampler(device)){
    Uninit();
    return false;
  }
  return true;
}

// 所有参照と保存済みの状態を解放する。
void ShadowPass::Uninit()
{
  m_savedRasterizerState.Reset();
  m_savedDepthStencilState.Reset();
  m_savedDepthStencilView.Reset();
  m_savedRenderTargetView.Reset();
  m_savedViewport = D3D11_VIEWPORT{};
  m_hasSavedViewport = false;
  m_isActive = false;
  m_comparisonSampler.Reset();
  m_depthRasterizerState.Reset();
}

//========= 深度パス制御関数=========
// 現在のStateを保存し、シャドウマップへの書込へ切り替える。
bool ShadowPass::Begin(ID3D11DeviceContext& context,const ShadowMap& shadowMap)
{
  // 未初期化、シャドウマップ未生成、または開始済みなら、状態を変更せず失敗とする。開始済みのまま保存し直すと、元の状態を失う。
  if(!m_depthRasterizerState || !shadowMap.IsValid() || m_isActive)return false;

  // 同じTextureを書込と読取に同時にBindできないため、先にシャドウマップ用のSRVを解除する。
  UnbindShadowMaps(context);

  // 現在の描画先（色と深度）、Depth Stencil State、Rasterizer State、Viewportを保存する。Getで取得した参照は、保存用のComPtrが所有する。
  context.OMGetRenderTargets(1,m_savedRenderTargetView.ReleaseAndGetAddressOf(),m_savedDepthStencilView.ReleaseAndGetAddressOf());
  context.OMGetDepthStencilState(m_savedDepthStencilState.ReleaseAndGetAddressOf(),&m_savedStencilRef);
  context.RSGetState(m_savedRasterizerState.ReleaseAndGetAddressOf());
  UINT viewport_count = 1;
  context.RSGetViewports(&viewport_count,&m_savedViewport);
  m_hasSavedViewport = viewport_count > 0;

  // 色の描画先を持たず、シャドウマップの書込用Viewだけを、描画先にする。Pixel Shaderもなしにして、深度だけを書く。
  ID3D11DepthStencilView* depth_view = shadowMap.GetDepthStencilView();
  context.OMSetRenderTargets(0,nullptr,depth_view);
  context.PSSetShader(nullptr,nullptr,0);

  // Viewportをシャドウマップ全体へ合わせる。Depth Stateは既定（LESS比較・書込あり）、Rasterizerは深度Bias付きにする。
  const float resolution = static_cast<float>(shadowMap.GetResolution());
  const D3D11_VIEWPORT shadow_viewport{0.0f,0.0f,resolution,resolution,0.0f,1.0f};
  context.RSSetViewports(1,&shadow_viewport);
  context.OMSetDepthStencilState(nullptr,0);
  context.RSSetState(m_depthRasterizerState.Get());

  // 前のフレームの深度を消す。ここまでの設定が済んでから、Clearする。
  shadowMap.Clear(&context);
  m_isActive = true;
  return true;
}

// 保存したStateへ戻し、保存した参照を解放する。
void ShadowPass::End(ID3D11DeviceContext& context)
{
  // 開始していなければ、保存したStateがないため、何もしない。
  if(!m_isActive)return;

  // 描画先（色と深度）、Depth Stencil State、Rasterizer Stateを、保存した値へ戻す。nullptrの保存値は、既定Stateとして戻る。
  ID3D11RenderTargetView* render_target_views[]{m_savedRenderTargetView.Get()};
  context.OMSetRenderTargets(1,render_target_views,m_savedDepthStencilView.Get());
  context.OMSetDepthStencilState(m_savedDepthStencilState.Get(),m_savedStencilRef);
  context.RSSetState(m_savedRasterizerState.Get());

  // Viewportを保存できていた場合だけ、戻す。
  if(m_hasSavedViewport){
    context.RSSetViewports(1,&m_savedViewport);
  }

  // 保存した参照を解放し、次のBeginを許可する。
  m_savedRasterizerState.Reset();
  m_savedDepthStencilState.Reset();
  m_savedDepthStencilView.Reset();
  m_savedRenderTargetView.Reset();
  m_hasSavedViewport = false;
  m_isActive = false;
}

// シャドウマップ用のSRV slotを、全て解除する。
void ShadowPass::UnbindShadowMaps(ID3D11DeviceContext& context)
{
  // 光の最大数だけ、連続したslotを、nullptrで埋める。
  ID3D11ShaderResourceView* null_views[SHADOW_LIGHT::ns_MAX_LIGHT_COUNT]{};
  context.PSSetShaderResources(SHADOW_PASS::ns_FIRST_SHADOW_TEXTURE_SLOT,SHADOW_LIGHT::ns_MAX_LIGHT_COUNT,null_views);
}

//========= 本描画用の設定関数=========
// 比較Samplerを、Pixel Shaderの比較用slotへ設定する。
void ShadowPass::BindComparisonSampler(ID3D11DeviceContext& context) const
{
  // 未生成なら、nullptrをBindして既存の設定を消すことは避け、何もしない。
  if(!m_comparisonSampler)return;

  ID3D11SamplerState* samplers[]{m_comparisonSampler.Get()};
  context.PSSetSamplers(SHADOW_PASS::ns_SHADOW_SAMPLER_SLOT,1,samplers);
}

//========= 生成の補助関数=========
// 深度パス用のRasterizer Stateを生成する。
bool ShadowPass::CreateRasterizerState(ID3D11Device& device,D3D11_CULL_MODE cullMode)
{
  // SOLID・指定のCull・DepthClip有効。DepthBiasとSlopeScaledDepthBiasで、影の縞を抑える。FrontCounterClockwiseは既存と同じくFALSE。
  D3D11_RASTERIZER_DESC rasterizer_desc{};
  rasterizer_desc.FillMode = D3D11_FILL_SOLID;
  rasterizer_desc.CullMode = cullMode;
  rasterizer_desc.DepthBias = ns_DEPTH_BIAS;
  rasterizer_desc.DepthBiasClamp = ns_DEPTH_BIAS_CLAMP;
  rasterizer_desc.SlopeScaledDepthBias = ns_SLOPE_SCALED_DEPTH_BIAS;
  rasterizer_desc.DepthClipEnable = TRUE;
  const HRESULT rasterizer_result = device.CreateRasterizerState(&rasterizer_desc,m_depthRasterizerState.GetAddressOf());

  // 生成失敗なら、API名とHRESULTを記録して失敗を返す。解放は、呼出側のUninitが行う。
  if(FAILED(rasterizer_result)){
    GraphicsErrorLog::Write(L"ID3D11Device::CreateRasterizerState(ShadowDepth)",rasterizer_result);
    return false;
  }
  return true;
}

// 比較Samplerを生成する。
bool ShadowPass::CreateComparisonSampler(ID3D11Device& device)
{
  // 比較付きのLinear補間。周囲4画素の比較結果を補間し、縁が滑らかになる（ハードウェアPCF）。範囲外は白で、影なしになる。
  // 比較はLESS_EQUAL。画素の深度がシャドウマップの深度以下なら1（光が当たる）、より遠ければ0（影）を返す。
  D3D11_SAMPLER_DESC sampler_desc{};
  sampler_desc.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
  sampler_desc.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
  sampler_desc.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
  sampler_desc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
  sampler_desc.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
  sampler_desc.MaxLOD = D3D11_FLOAT32_MAX;
  for(int color_index = 0; color_index < 4; ++color_index){
    sampler_desc.BorderColor[color_index] = ns_BORDER_COLOR[color_index];
  }
  const HRESULT sampler_result = device.CreateSamplerState(&sampler_desc,m_comparisonSampler.GetAddressOf());

  // 生成失敗なら、API名とHRESULTを記録して失敗を返す。
  if(FAILED(sampler_result)){
    GraphicsErrorLog::Write(L"ID3D11Device::CreateSamplerState(ShadowComparison)",sampler_result);
    return false;
  }
  return true;
}
