#pragma once

// デスクライトの光の演出を所有して描く。電球（かさの口で光る円盤）と、光の筋（霧の中の光のように見える、半透明の円錐の重なり）の2つ。
// 光の位置・向き・円錐の角度・色は、ShadowLightの設定（SHADOW_LIGHT_SETTINGS）から毎回受け取り、ImGuiで光を動かすと、演出も一緒に動く。
// 光の筋は、円錐を、内側から外側へ向かう、大きさの違う複数枚の殻として描く。各画素の濃さは、Pixel Shader（ShadowBeamPS.hlsl）が、その位置のSpotの減衰と、シャドウマップの影の判定から求める。
// そのため、光が届かない所や、影の中には、光の筋が出ない。シャドウマップのSRVが、Pixel Shaderへ接続されている間に、DrawBeamを呼ぶこと。
// Shader・定数Bufferは、ShadowLitPipelineを借りて使う。描画先・Render Passは、呼出側が設定する。電球は不透明、光の筋は半透明（e_TRANSPARENT）の設定で描く。深度パスには描かない（電球が、光を遮るため）。

//========= 外部ライブラリ インクルード=========
#include <d3d11.h> // Device・Context・Pixel Shaderの型を使用する。

//========= Framework インクルード=========
#include "Framework/3D/H/ShadowLitPipeline.h"
#include "Framework/3D/H/ShadowModelRenderer.h"
#include "Framework/DirectX/H/ShadowLight.h"
#include "Framework/Etc/H/MathTypes.h"

// デスクライトの光の演出（電球・光の筋）を描くクラス。
class ShadowLampGlow final
{
public:
  //========= ライフサイクル関数=========
  // 旧ResourceをUninitした後、光の筋のPixel Shaderと、電球・光の筋のメッシュのBufferを生成する。
  // device: 生成に使うDeviceの借用ポインター。nullptrなら生成せずfalse。参照は保持しない。
  // 戻り値: 全て生成できたらtrue。失敗は、ログへ記録し、部分Resourceを解放してfalse。失敗した場合、Drawは何もしない。
  [[nodiscard]] bool Initialize(ID3D11Device* device);
  // メンバーの所有参照を解放する。未初期化・解放済みでも呼出可能。ContextのBind解除・GPU完了待機は行わない。
  void Uninit();

  //========= 描画関数=========
  // 電球を描く。光の位置に、光の向きへ向けた、光る円盤を置く。光や影の影響を受けない、自発光の色で描く。未初期化なら、何もしない。
  // PipelineのBeginLitPassの後、不透明のRender Passで呼ぶこと。
  // context: 描画に使う即時Context。
  // pipeline: Objectの定数を転送するPipeline。借用し、保持しない。
  // light: 光の設定。位置・向き・色を使う。
  void DrawBulb(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,const SHADOW_LIGHT_SETTINGS& light) const;
  // 光の筋を描く。光の位置から、光の向きへ伸びる円錐を、複数の殻として重ねる。Pixel Shaderを、光の筋用へ入れ替えるため、この呼出の後に、他のモデルを描かないこと（次のBeginLitPassで戻る）。未初期化なら、何もしない。
  // PipelineのBeginLitPassと、BindShadowMapsの後、半透明のRender Passで呼ぶこと。
  // context: 描画に使う即時Context。
  // pipeline: Objectの定数を転送するPipeline。借用し、保持しない。
  // light: 光の設定。位置・向き・外側の角度を使う。
  void DrawBeam(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,const SHADOW_LIGHT_SETTINGS& light) const;

  //========= Getter関数=========
  // 描画に必要なResourceが揃っているかを返す。
  [[nodiscard]] bool IsValid() const { return m_beamPixelShader && m_bulb.IsValid() && m_beam.IsValid(); }

private:
  //========= Shader関連=========
  // 光の筋用のPixel Shaderの所有参照。ShadowBeamPS.hlslから生成する。
  ComPtr<ID3D11PixelShader> m_beamPixelShader{};

  //========= メッシュ関連=========
  // 電球の円盤。半径1・厚み約0.02の円柱。大きさは、描画時の拡大で決める。
  ShadowModelRenderer m_bulb{};
  // 光の筋の円錐。頂点（光の位置）が原点で、底面（半径1）がY=-1にある、単位の円錐。長さと広がりは、描画時の拡大で決める。
  ShadowModelRenderer m_beam{};
};