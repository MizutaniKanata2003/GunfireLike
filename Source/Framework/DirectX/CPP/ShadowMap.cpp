#include "../H/ShadowMap.h"

// シャドウマップ（深度Texture）と、書込用・読取用のViewの、生成・Clear・解放を実装する。

//========= Framework インクルード=========
#include "Framework/DirectX/H/GraphicsErrorLog.h"
#include "Framework/Etc/H/Logger.h"

// 深度Textureの形式をまとめる。TextureはTYPELESSで作り、書込用と読取用のViewで、別の形式として解釈する。
namespace
{
  //========= 形式定数=========
  // Textureそのものの形式。32bitで、型を決めない。DSVとSRVが、それぞれ別の型で解釈するために必要。
  constexpr DXGI_FORMAT ns_TEXTURE_FORMAT = DXGI_FORMAT_R32_TYPELESS;
  // 深度の書込用Viewの形式。32bitのfloatの深度。精度が高く、Stencilは持たない。
  constexpr DXGI_FORMAT ns_DEPTH_VIEW_FORMAT = DXGI_FORMAT_D32_FLOAT;
  // 深度の読取用Viewの形式。32bitのfloat。Shaderは、この値の深度を、比較Samplerで読む。
  constexpr DXGI_FORMAT ns_SHADER_VIEW_FORMAT = DXGI_FORMAT_R32_FLOAT;

  //========= Clear定数=========
  // 深度のClear値。最も遠い値の1.0。何も描かれていない場所は、影なしとして扱われる。
  constexpr float ns_CLEAR_DEPTH = 1.0f;
}

//========= ライフサイクル関数=========
// 旧Resourceを解放した後、正方形の深度Textureと、2種類のViewを生成する。
bool ShadowMap::Initialize(ID3D11Device& device,unsigned int resolution)
{
  // 旧所有参照を先に解放する。以後の失敗でも、旧状態へは復帰しない。
  Uninit();

  // 解像度が0、またはD3D11のTexture寸法の上限を超える場合は、生成できない。ログへ記録して失敗とする。
  if(resolution == 0 || resolution > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_GRAPHICS,L"ShadowMapの初期化に失敗しました。解像度が範囲外です。");
    return false;
  }

  // 正方形の深度Textureを生成する。Mipなし・配列なし・マルチサンプルなし。GPUだけが読み書きするため、DEFAULTを使う。
  // DEPTH_STENCILは深度パスの書込用、SHADER_RESOURCEは本描画の読取用で、両方のBind Flagが必要になる。
  D3D11_TEXTURE2D_DESC texture_desc{};
  texture_desc.Width = resolution;
  texture_desc.Height = resolution;
  texture_desc.MipLevels = 1;
  texture_desc.ArraySize = 1;
  texture_desc.Format = ns_TEXTURE_FORMAT;
  texture_desc.SampleDesc.Count = 1;
  texture_desc.Usage = D3D11_USAGE_DEFAULT;
  texture_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
  ComPtr<ID3D11Texture2D> texture;
  const HRESULT texture_result = device.CreateTexture2D(&texture_desc,nullptr,texture.GetAddressOf());

  // Texture生成失敗なら、API名とHRESULTを記録して失敗を返す。まだViewは生成していないため、解放する対象はない。
  if(FAILED(texture_result)){
    GraphicsErrorLog::Write(L"ID3D11Device::CreateTexture2D(ShadowMap)",texture_result);
    return false;
  }

  // 2種類のViewを生成する。失敗した場合は、先に生成したViewも解放して、未初期化へ戻す。
  if(!CreateViews(device,*texture.Get())){
    Uninit();
    return false;
  }

  // 全生成に成功した後にだけ、解像度を確定する。TextureはViewの参照で保持されるため、ローカルのComPtrは破棄してよい。
  m_resolution = resolution;
  return true;
}

// 所有参照を解放し、解像度を未生成の0へ戻す。
void ShadowMap::Uninit()
{
  m_shaderResourceView.Reset();
  m_depthStencilView.Reset();
  m_resolution = 0;
}

//========= 操作関数=========
// 書込用Viewの深度を、最も遠い値で塗りつぶす。
void ShadowMap::Clear(ID3D11DeviceContext* context) const
{
  // Contextまたは書込用Viewがなければ、APIを呼ばず戻る。有効性は、ポインターの有無だけを確認する。
  if(context == nullptr || !m_depthStencilView)return;

  // 深度だけをClearする。Stencilは持たないため、Clear値0を渡しても使われない。
  context->ClearDepthStencilView(m_depthStencilView.Get(),D3D11_CLEAR_DEPTH,ns_CLEAR_DEPTH,0);
}

//========= 生成の補助関数=========
// 深度Textureから、書込用と読取用のViewを、この順に生成する。
bool ShadowMap::CreateViews(ID3D11Device& device,ID3D11Texture2D& texture)
{
  // 書込用のViewを、D32_FLOAT形式のTexture2Dとして生成する。Mip 0だけを対象にする。
  D3D11_DEPTH_STENCIL_VIEW_DESC depth_view_desc{};
  depth_view_desc.Format = ns_DEPTH_VIEW_FORMAT;
  depth_view_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
  depth_view_desc.Texture2D.MipSlice = 0;
  const HRESULT depth_view_result = device.CreateDepthStencilView(&texture,&depth_view_desc,m_depthStencilView.GetAddressOf());

  // 書込用View生成失敗なら、API名とHRESULTを記録して失敗を返す。読取用Viewは生成しない。
  if(FAILED(depth_view_result)){
    GraphicsErrorLog::Write(L"ID3D11Device::CreateDepthStencilView(ShadowMap)",depth_view_result);
    return false;
  }

  // 読取用のViewを、R32_FLOAT形式のTexture2Dとして生成する。Mipは1段だけで、先頭から読む。
  D3D11_SHADER_RESOURCE_VIEW_DESC shader_view_desc{};
  shader_view_desc.Format = ns_SHADER_VIEW_FORMAT;
  shader_view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
  shader_view_desc.Texture2D.MostDetailedMip = 0;
  shader_view_desc.Texture2D.MipLevels = 1;
  const HRESULT shader_view_result = device.CreateShaderResourceView(&texture,&shader_view_desc,m_shaderResourceView.GetAddressOf());

  // 読取用View生成失敗なら、API名とHRESULTを記録して失敗を返す。先に生成した書込用Viewの解放は、呼出側が行う。
  if(FAILED(shader_view_result)){
    GraphicsErrorLog::Write(L"ID3D11Device::CreateShaderResourceView(ShadowMap)",shader_view_result);
    return false;
  }
  return true;
}
