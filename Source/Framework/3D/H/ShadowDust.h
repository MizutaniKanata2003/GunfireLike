#pragma once

// 部屋に漂う、ほこり（光の粒）を所有して描く。光の当たる所だけ、粒が光って見える、チンダル現象の見た目を作る。
// 粒は、カメラの方を向く小さな丸い板（ビルボード）で、半透明に描く。各粒の明るさは、Pixel Shader（ShadowDustPS.hlsl）が、その位置の、全ての光のSpotの減衰と、シャドウマップの影の判定から求める。
// そのため、光の筋の中の粒は光り、光が届かない所や、影の中の粒は、見えない。光の筋（ShadowLampGlow）と合わせて、光の通り道が、浮かび上がる。
// 粒の位置は、種になる位置の回りを、ゆっくり漂う（時間だけで決まる）。粒の数・分布・大きさ・漂いは、Initializeの乱数で、1回だけ決める。
// 描くには、PipelineのBeginLitPassと、BindShadowMapsの後、半透明のRender Passで、Drawを呼ぶこと。Pixel Shaderを、粒用へ入れ替えるため、この呼出の後に、他のモデルを描かないこと（次のBeginLitPassで戻る）。

//========= C++標準ライブラリ インクルード=========
#include <vector> // 粒の情報を、可変長配列で保持する。

//========= 外部ライブラリ インクルード=========
#include <d3d11.h> // Device・Context・Pixel Shaderの型を使用する。

//========= Framework インクルード=========
#include "Framework/3D/H/ShadowLitPipeline.h"
#include "Framework/3D/H/ShadowModelRenderer.h"
#include "Framework/Etc/H/MathTypes.h"

// 漂うほこりを描くクラス。
class ShadowDust final
{
public:
  //========= ライフサイクル関数=========
  // 旧ResourceをUninitした後、粒用のPixel Shaderと、粒の板のBufferを生成し、粒の位置・大きさ・漂いを、乱数で決める。
  // device: 生成に使うDeviceの借用ポインター。nullptrなら生成せずfalse。参照は保持しない。
  // 戻り値: 全て生成できたらtrue。失敗は、ログへ記録し、部分Resourceを解放してfalse。失敗した場合、Drawは何もしない。
  [[nodiscard]] bool Initialize(ID3D11Device* device);
  // メンバーの所有参照と、粒の情報を解放する。未初期化・解放済みでも呼出可能。ContextのBind解除・GPU完了待機は行わない。
  void Uninit();

  //========= 描画関数=========
  // 全ての粒を、今の位置へ描く。未初期化なら、何もしない。
  // context: 描画に使う即時Context。
  // pipeline: Objectの定数を転送するPipeline。借用し、保持しない。
  // viewMatrix: 視点のView行列。粒の板を、カメラへ向けるために使う。
  // seconds: Sceneの経過時間。単位は秒。漂いと、またたきの基準。
  void Draw(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,const XMMATRIX& viewMatrix,float seconds) const;

  //========= Getter関数=========
  // 描画に必要なResourceが揃っているかを返す。
  [[nodiscard]] bool IsValid() const { return m_pixelShader && m_quad.IsValid() && !m_particles.empty(); }

private:
  //========= 粒の情報=========
  // 粒1つの情報。Initializeで決め、以後は変えない。
  struct DUST_PARTICLE
  {
    // 漂いの中心の位置。ワールド座標。
    XMFLOAT3 center{};
    // 漂いの振れ幅。軸ごと。単位はワールド距離。
    XMFLOAT3 amplitude{};
    // 漂いの速さ。軸ごと。単位はラジアン毎秒。
    XMFLOAT3 speed{};
    // 漂いの位相。軸ごと。単位はラジアン。粒ごとに、動きをずらす。
    XMFLOAT3 phase{};
    // 板の1辺の長さ。単位はワールド距離。
    float size{};
    // またたきの速さ（ラジアン毎秒）と、位相（ラジアン）。
    float twinkleSpeed{};
    float twinklePhase{};
  };

  //========= Shader関連=========
  // 粒用のPixel Shaderの所有参照。ShadowDustPS.hlslから生成する。
  ComPtr<ID3D11PixelShader> m_pixelShader{};

  //========= メッシュ・粒関連=========
  // 粒の板。1辺1の正方形で、XY平面にある。両面の三角形。大きさと向きは、描画時の変換で決める。
  ShadowModelRenderer m_quad{};
  // 全ての粒。
  std::vector<DUST_PARTICLE> m_particles{};
};