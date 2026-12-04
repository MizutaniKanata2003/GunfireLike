#pragma once

// 影の深度パス（光から見た深度だけをシャドウマップへ描く描画）の、開始と終了を担当する。
// 開始時に、現在の描画先・Viewport・Depth State・Rasterizer Stateを保存し、シャドウマップの書込用へ切り替える。終了時に、保存した状態へ戻す。
// 深度パス用のRasterizer State（DepthBias付き）と、本描画でシャドウマップを読むための比較Samplerも所有する。
// Vertex Shader・Input Layout・頂点Buffer・定数Bufferの設定と、描画の呼出は、呼出側の責務。光の行列の計算はShadowLightが担当する。

//========= 外部ライブラリ インクルード=========
#include <d3d11.h> // Context・Sampler・各State・View・Viewportの型と、状態の取得・設定APIを使用する。

//========= Framework インクルード=========
#include "Framework/DirectX/H/ShadowMap.h"
#include "Framework/Etc/H/MathTypes.h"

// 影のShaderが使うslot番号をまとめる。HLSL（ShadowCommon.hlsl）の宣言と同じ値にする。
namespace SHADOW_PASS
{
  // シャドウマップのShader Resource Viewを設定する、Pixel Shaderの先頭のslot。光iのシャドウマップは、t(この値+i)に設定する。
  inline constexpr unsigned int ns_FIRST_SHADOW_TEXTURE_SLOT = 4;
  // 比較SamplerをBindするPixel Shaderのslot。s0（画像用）と衝突しないよう、4を使う。
  inline constexpr unsigned int ns_SHADOW_SAMPLER_SLOT = 4;
}

// 影の深度パスの開始・終了と、影に関わるStateの所有を行うクラス。
class ShadowPass final
{
public:
  //========= ライフサイクル関数=========
  // 旧Resourceを先にUninitし、深度パス用のRasterizer Stateと、比較Samplerを生成する。
  // device: 生成に使うDevice。呼出中だけ参照し、保持しない。
  // cullMode: 深度パスで切り捨てる面。D3D11_CULL_BACKなら背面を、D3D11_CULL_FRONTなら前面を描かない。前面を切り捨てると、影の浮き（Peter Panning）を抑えられる場合がある。
  // 戻り値: 両方成功したらtrue。失敗はログへ記録し、部分Resourceを解放してfalse。
  [[nodiscard]] bool Initialize(ID3D11Device& device,D3D11_CULL_MODE cullMode);
  // 所有参照と保存済みの状態を解放する。未初期化・解放済みでも呼出可能。ContextのBind解除は行わない。
  void Uninit();

  //========= 深度パス制御関数=========
  // 現在のStateを保存し、シャドウマップへの深度書込へ切り替えて、深度をClearする。Pixel Shaderはnullptrにし、色は出力しない。
  // 設定: 描画先は深度のみ、Viewportはシャドウマップ全体、Depth Stateは既定（比較・書込あり）、Rasterizerは深度パス用。
  // 併せて、Pixel Shaderのシャドウマップ用slotのSRVを解除する。同じTextureを、書込と読取に同時にBindできないため。
  // context: 描画に使う即時Context。借用し、保持しない。
  // shadowMap: 書込先のシャドウマップ。生成済みであること。参照は、End までの間、呼出側が有効に保つ。
  // 戻り値: 開始できたらtrue。未初期化、生成前のシャドウマップ、既に開始済み、のいずれかなら、何も変更せずfalse。
  [[nodiscard]] bool Begin(ID3D11DeviceContext& context,const ShadowMap& shadowMap);
  // Beginで保存した描画先・Viewport・Depth State・Rasterizer Stateへ戻し、保存した参照を解放する。開始していなければ、何もしない。
  // Vertex Shader・Pixel Shader・Input Layoutは復元しない。呼出側が、次の描画の前に設定し直す。
  // context: Beginで使ったものと同じ即時Context。
  void End(ID3D11DeviceContext& context);
  // Pixel Shaderのシャドウマップ用slot（光の最大数だけ）のSRVを解除する。深度パスの前と、シャドウマップを書き換える前に呼ぶ。
  // context: 設定先の即時Context。
  static void UnbindShadowMaps(ID3D11DeviceContext& context);

  //========= 本描画用の設定関数=========
  // 比較Samplerを、Pixel Shaderの比較用slot（s4）へ設定する。本描画の前に呼ぶ。未生成なら、何もしない。
  // context: 設定先の即時Context。
  void BindComparisonSampler(ID3D11DeviceContext& context) const;

  //========= Getter関数=========
  // 深度パスを開始済みで、まだEndしていないか。
  [[nodiscard]] bool IsActive() const
  {
    return m_isActive;
  }

private:
  //========= 生成の補助関数=========
  // 深度パス用のRasterizer Stateを生成する。SOLID、DepthBias・SlopeScaledDepthBias付き、DepthClip有効。失敗はログへ記録する。
  // device: 生成に使うDevice。
  // cullMode: 切り捨てる面。
  // 戻り値: 成功したらtrue。
  [[nodiscard]] bool CreateRasterizerState(ID3D11Device& device,D3D11_CULL_MODE cullMode);
  // 比較Samplerを生成する。2x2のLinear比較（ハードウェアPCF）、範囲外は白（影なし）、比較はLESS_EQUAL。失敗はログへ記録する。
  // device: 生成に使うDevice。
  // 戻り値: 成功したらtrue。
  [[nodiscard]] bool CreateComparisonSampler(ID3D11Device& device);

  //========= 所有するState=========
  // 深度パス用のRasterizer Stateの所有参照。深度の傾きに応じたBiasを加え、影の縞を抑える。
  ComPtr<ID3D11RasterizerState> m_depthRasterizerState{};
  // 本描画で、シャドウマップを比較しながら読む比較Samplerの所有参照。
  ComPtr<ID3D11SamplerState> m_comparisonSampler{};

  //========= 保存したState（Begin〜End）=========
  // 保存した描画先（色）のView。Beginで取得し、Endで戻して解放する。nullptrの場合もある。
  ComPtr<ID3D11RenderTargetView> m_savedRenderTargetView{};
  // 保存した深度のView。Beginで取得し、Endで戻して解放する。
  ComPtr<ID3D11DepthStencilView> m_savedDepthStencilView{};
  // 保存したDepth Stencil State。nullptrは既定Stateを表す。
  ComPtr<ID3D11DepthStencilState> m_savedDepthStencilState{};
  // 保存したRasterizer State。nullptrは既定Stateを表す。
  ComPtr<ID3D11RasterizerState> m_savedRasterizerState{};
  // 保存したStencil参照値。Depth Stencil Stateを戻す時に使う。
  UINT m_savedStencilRef{};
  // 保存したViewport。単位はpixel。m_hasSavedViewportがtrueの時だけ有効。
  D3D11_VIEWPORT m_savedViewport{};
  // Viewportを保存できたか。取得できなかった場合は、Endで復元しない。
  bool m_hasSavedViewport{};
  // Beginした後、Endしていないか。二重のBeginを防ぐ。
  bool m_isActive{};
};