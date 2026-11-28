#pragma once

// 影の判定に使う、光から見た深度を保持するシャドウマップ（1枚の正方形の深度Texture）を所有する。
// 深度の書込用のDepth Stencil Viewと、本描画で深度を読む用のShader Resource Viewを、同じTextureから作る。
// 描画先の切替・Clear以外の描画State・比較Sampler・光の行列は担当しない。それらはShadowPassとShadowLightが担当する。
// 同じTextureを、書込（DSV）と読取（SRV）へ同時にBindしてはならない。深度パスの前に、読取側のBindを解除するのは、呼出側の責務。

//========= 外部ライブラリ インクルード=========
#include <d3d11.h> // Texture・DSV・SRVのCOM型と、Device・Contextの型、生成記述を使用する。

//========= Framework インクルード=========
#include "Framework/Etc/H/MathTypes.h"

// 光1灯分の深度Textureを所有するクラス。光の数だけ、このクラスのインスタンスを持つ。
class ShadowMap final
{
public:
  //========= ライフサイクル関数=========
  // 旧Resourceを先にUninitし、正方形の深度Textureと、書込用・読取用のViewを生成する。
  // device: 生成に使うDevice。呼出中だけ参照し、保持しない。
  // resolution: Textureの幅と高さ。pixel単位。1以上で、D3D11のTexture寸法の上限以下。1024・2048・4096などを想定する。
  // 戻り値: 全生成に成功すればtrue。失敗した場合は、ログへ記録し、部分生成したResourceを解放してfalse。旧状態へは復帰しない。
  [[nodiscard]] bool Initialize(ID3D11Device& device,unsigned int resolution);
  // メンバーの所有参照を解放し、解像度を0へ戻す。未初期化・解放済みでも呼出可能。ContextのBind解除・GPU完了待機は行わない。
  void Uninit();

  //========= 操作関数=========
  // 深度を、最も遠い値（1.0）で塗りつぶす。深度パスの開始前に、毎フレーム呼ぶ。
  // context: 描画に使う即時Context。nullptr、または未生成なら、何もしない。
  void Clear(ID3D11DeviceContext* context) const;

  //========= Getter関数=========
  // 深度パスで、書込先として設定するDepth Stencil Viewの借用ポインター。未生成ならnullptr。所有権は移さない。
  [[nodiscard]] ID3D11DepthStencilView* GetDepthStencilView() const { return m_depthStencilView.Get(); }
  // 本描画で、深度を読むために、Pixel Shaderへ設定するShader Resource Viewの借用ポインター。未生成ならnullptr。所有権は移さない。
  [[nodiscard]] ID3D11ShaderResourceView* GetShaderResourceView() const { return m_shaderResourceView.Get(); }
  // Textureの幅と高さ。pixel単位。未生成なら0。Viewportの設定に使う。
  [[nodiscard]] unsigned int GetResolution() const { return m_resolution; }
  // 1画素の大きさ。UV単位（1 / 解像度）。未生成なら0。ShadowLightの定数のshadowTexelSizeへ渡し、PCFで周囲を読む間隔に使う。
  [[nodiscard]] float GetTexelSize() const { return m_resolution == 0 ? 0.0f : 1.0f / static_cast<float>(m_resolution); }
  // 生成済みで、書込用・読取用の両方のViewを持つか。
  [[nodiscard]] bool IsValid() const { return m_depthStencilView != nullptr && m_shaderResourceView != nullptr; }

private:
  //========= 生成の補助関数=========
  // 深度Textureから、Depth Stencil ViewとShader Resource Viewを、この順に生成する。失敗はログへ記録する。
  // device: 生成に使うDevice。
  // texture: Viewの元になる深度Texture。TYPELESS形式で、DEPTH_STENCILとSHADER_RESOURCEの両方のBind Flagを持つこと。
  // 戻り値: 両方成功したらtrue。
  [[nodiscard]] bool CreateViews(ID3D11Device& device,ID3D11Texture2D& texture);

  //========= View関連=========
  // 深度の書込先として使うDepth Stencil Viewの所有参照。形式はD32_FLOAT。Textureは、このViewの参照で寿命を保持する。
  ComPtr<ID3D11DepthStencilView> m_depthStencilView{};
  // 深度の読取に使うShader Resource Viewの所有参照。形式はR32_FLOAT。同じTextureを指す。
  ComPtr<ID3D11ShaderResourceView> m_shaderResourceView{};

  //========= サイズ情報=========
  // Textureの幅と高さ。pixel単位。既定の0は未生成。生成成功後に確定する。
  unsigned int m_resolution{};
};
