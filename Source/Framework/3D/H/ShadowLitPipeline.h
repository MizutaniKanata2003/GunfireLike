#pragma once

// 影付きの静的モデルの描画に必要な、Shader（深度用VS・影付きVS・影付きPS）・Input Layout・定数Buffer・画像用Samplerを所有する。
// 深度パス（光から見た深度の描画）と、本描画（影付きの描画）の開始時の設定と、1つのObject（World行列・色・自発光）の定数の転送を行う。
// 頂点Buffer・画像・Draw呼出しは担当しない（ShadowModelRendererが担当する）。描画先・Render Pass・Viewportは、呼出側が設定する（深度パスはShadowPassが設定する）。
// 全てのモデルが共用する前提で、1つのシーンに1つだけ持つ。定数Bufferの割当: VS b0=Camera、VS/PS b1=Object、VS/PS b2=Material、PS b6=影付きの光、PS b7=自発光。

//========= C++標準ライブラリ インクルード=========
#include <array> // 光ごとのシャドウマップのSRVを、固定長の配列で受け取る。

//========= 外部ライブラリ インクルード=========
#include <d3d11.h> // Shader・Layout・Sampler・ContextのCOM型を使用する。

//========= Framework インクルード=========
#include "Framework/3D/H/CameraMatrices.h"
#include "Framework/DirectX/H/ConstantBuffer.h"
#include "Framework/DirectX/H/GraphicsConstants.h"
#include "Framework/DirectX/H/ShadowConstants.h"
#include "Framework/Etc/H/MathTypes.h"

// 自発光の転送データ。ShadowLitPS.hlslのcbuffer ShadowMaterialConstants（b7）に対応する16バイト。
struct SHADOW_MATERIAL_CONSTANTS final
{
  // 自発光のRGB色。光や影の影響を受けずに、そのまま加える。既定は黒（発光なし）。
  XMFLOAT3 emissiveColor{};
  // 自発光の強さの倍率。単位なし。0なら、自発光なし。
  float emissiveStrength{};
};

// 1回の描画に使う、変換・見た目・自発光の束。UpdateObjectの引数の数を減らす。
struct SHADOW_DRAW_PARAMS
{
  // モデルの空間から、ワールドへの変換行列。転置前の値。既定は単位行列。
  XMFLOAT4X4 worldMatrix{1.0f,0.0f,0.0f,0.0f,0.0f,1.0f,0.0f,0.0f,0.0f,0.0f,1.0f,0.0f,0.0f,0.0f,0.0f,1.0f};
  // 乗算するRGBA色。画像を使う場合は、画像の色との積になる。既定は白。
  XMFLOAT4 color{1.0f,1.0f,1.0f,1.0f};
  // U・Vへ掛ける倍率。単位なし。既定(1,1)は、元のUVのまま。
  XMFLOAT2 UVTiling{1.0f,1.0f};
  // 画像を使うか。trueなら、t0のSRVの色を使う。falseなら、色の単色。
  bool useTexture{};
  // 自発光のRGB色。
  XMFLOAT3 emissiveColor{};
  // 自発光の強さの倍率。0なら、自発光なし。
  float emissiveStrength{};
};

// 影付きの描画のPipelineを所有し、深度パス・本描画の開始設定と、Objectごとの定数の転送を行うクラス。
class ShadowLitPipeline final
{
public:
  //========= ライフサイクル関数=========
  // 旧ResourceをUninitした後、Shader・Input Layout・定数Buffer・Samplerを、この順に生成する。
  // device: 生成に使うDeviceの借用ポインター。nullptrなら生成せずfalse。参照は保持しない。
  // 戻り値: 全生成に成功すればtrue。検出した失敗は、API名とHRESULTをログへ記録し、部分Resourceを解放してfalse。旧状態へは復帰しない。
  [[nodiscard]] bool Initialize(ID3D11Device* device);
  // メンバーの所有参照を解放する。未初期化・部分初期化・終了済みでも呼出可能。ContextのBind解除・GPU完了待機は行わない。
  void Uninit();
  // 描画に必要なResourceが全て揃っているかを返す。揃っていなければ、Begin系・UpdateObjectは何もしない。
  [[nodiscard]] bool IsValid() const
  {
    return m_depthVertexShader && m_litVertexShader && m_litPixelShader && m_inputLayout && m_textureSampler && m_cameraBuffer.IsValid()
      && m_objectBuffer.IsValid() && m_materialBuffer.IsValid() && m_shadowMaterialBuffer.IsValid() && m_shadowSceneBuffer.IsValid();
  }

  //========= 描画開始関数=========
  // 深度パスの設定を行う。光のView・Projectionを、カメラの定数（b0）へ転送し、深度用VS・Input Layoutを設定する。Pixel Shaderはnullptrにする。
  // ShadowPass::Beginの後に呼ぶ。描画先・Viewport・Rasterizer Stateは、ShadowPassが設定済みである前提。
  // context: 設定先の即時Context。
  // lightCamera: 光から見たView行列とProjection行列。ShadowLightのGetViewMatrix・GetProjectionMatrixの値。
  void BeginDepthPass(ID3D11DeviceContext& context,const CAMERA_MATRICES& lightCamera) const;
  // 本描画の設定を行う。カメラの定数（b0）と、光の定数（b6）を転送し、影付きのVS・PS・Input Layout・Samplerを設定する。
  // 描画先・Render Pass・Viewportは、呼出側が先に設定する。シャドウマップのSRVは、BindShadowMapsで別に設定する。
  // context: 設定先の即時Context。
  // camera: 視点のView行列とProjection行列。
  // scene: 光の配列・環境光・光の数。ShadowLight::MakeConstantsの値を並べたもの。
  void BeginLitPass(ID3D11DeviceContext& context,const CAMERA_MATRICES& camera,const SHADOW_SCENE_CONSTANTS& scene) const;
  // 光ごとのシャドウマップのSRVを、Pixel Shaderのシャドウマップ用slot（t4〜）へ設定する。使わない光は、nullptrにする。
  // context: 設定先の即時Context。
  // views: 光0〜2のSRVの借用ポインター。
  void BindShadowMaps(ID3D11DeviceContext& context,const std::array<ID3D11ShaderResourceView*,SHADOW_LIGHT::ns_MAX_LIGHT_COUNT>& views) const;

  //========= 定数転送関数=========
  // 1つのObjectの、Object・Material・自発光の定数を転送する。World行列は転置して保存する。更新だけではBindされない（Begin系でBind済み）。
  // context: 更新に使う即時Context。
  // params: 変換・色・UV倍率・画像の使用・自発光。
  void UpdateObject(ID3D11DeviceContext& context,const SHADOW_DRAW_PARAMS& params) const;

private:
  //========= 生成の補助関数=========
  // 深度用のVertex Shaderを生成する。失敗はログへ記録する。
  // device: 生成に使うDevice。
  // 戻り値: 成功したらtrue。
  [[nodiscard]] bool CreateDepthShader(ID3D11Device& device);
  // 影付きのVertex Shader・Input Layout・Pixel Shaderを、この順に生成する。失敗はログへ記録する。
  // device: 生成に使うDevice。
  // 戻り値: 全て成功したらtrue。
  [[nodiscard]] bool CreateLitShaders(ID3D11Device& device);
  // Camera・Object・Material・自発光・光の、5つの定数Bufferを、この順に生成する。失敗はログへ記録する。
  // device: 生成に使うDevice。
  // 戻り値: 全て成功したらtrue。
  [[nodiscard]] bool CreateConstantBuffers(ID3D11Device& device);

  //========= Shader関連=========
  // 深度パス用のVertex Shaderの所有参照。位置だけを使い、Pixel Shaderは使わない。
  ComPtr<ID3D11VertexShader> m_depthVertexShader{};
  // 影付きの描画用のVertex Shaderの所有参照。
  ComPtr<ID3D11VertexShader> m_litVertexShader{};
  // 影付きの描画用のPixel Shaderの所有参照。
  ComPtr<ID3D11PixelShader> m_litPixelShader{};
  // STATIC_MESH_VERTEXと、影付きVertex Shaderの入力を対応付けるInput Layoutの所有参照。深度用のVertex Shaderにも共用する。
  ComPtr<ID3D11InputLayout> m_inputLayout{};

  //========= 定数Buffer関連=========
  // Camera転送型（64バイト）。VS b0。深度パスでは光の行列、本描画では視点の行列を入れる。
  ConstantBuffer<CAMERA_CONSTANTS> m_cameraBuffer{};
  // Object転送型（80バイト）。VS/PS b1。
  ConstantBuffer<OBJECT_CONSTANTS> m_objectBuffer{};
  // Material転送型（32バイト）。VS/PS b2。UV倍率と画像の使用を入れる。
  ConstantBuffer<MATERIAL_CONSTANTS> m_materialBuffer{};
  // 自発光の転送型（16バイト）。PS b7。
  ConstantBuffer<SHADOW_MATERIAL_CONSTANTS> m_shadowMaterialBuffer{};
  // 影付きの光の転送型（400バイト）。PS b6。
  ConstantBuffer<SHADOW_SCENE_CONSTANTS> m_shadowSceneBuffer{};

  //========= Sampler関連=========
  // 画像用のSamplerの所有参照。Linear補間・WRAP。PS s0。
  ComPtr<ID3D11SamplerState> m_textureSampler{};
};

static_assert(sizeof(SHADOW_MATERIAL_CONSTANTS) == 16,"SHADOW_MATERIAL_CONSTANTSは16バイトである必要があります。");