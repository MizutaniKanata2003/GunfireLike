#pragma once

// シャドウマップ（R32_FLOATの深度Texture）を、画面の隅に、見える濃淡の画像として表示するデバッグ用の描画を担当する。
// Shader（ShadowDepthViewVS・ShadowDepthViewPS）と、近・遠のClip距離を渡す定数Bufferを所有する。深度を光からの距離へ戻し、近いほど暗く、遠いほど明るく表示する。
// 描画先・Render Passの設定は、呼出側が行う（画面UIのPassを想定する）。Viewportは、描画中だけ変更して、終了時に戻す。
// 影のアクネ・浮き・投影範囲のずれを、目で確認するために使う。ゲームの状態は変更しない。

//========= 外部ライブラリ インクルード=========
#include <d3d11.h> // Shader・Viewport・ContextのCOM型を使用する。

//========= Framework インクルード=========
#include "Framework/DirectX/H/ConstantBuffer.h"
#include "Framework/Etc/H/MathTypes.h"

// 深度表示の定数Buffer。ShadowDepthViewPS.hlslのcbuffer DepthViewConstants（b0）に対応する16バイト。
struct DEPTH_VIEW_CONSTANTS final
{
  // 光のProjectionの近方Clip距離。単位はワールド距離。
  float nearPlane{0.1f};
  // 光のProjectionの遠方Clip距離。単位はワールド距離。
  float farPlane{20.0f};
  // 16バイト境界へ合わせる詰め物。使用しない。
  float padding[2]{};
};

// 表示する位置と大きさ、深度を距離へ戻す範囲。Drawの引数の数を減らす。
struct DEPTH_VIEW_PARAMS
{
  // 表示する正方形の左端。描画領域（16:9のViewport）の左上を原点にした位置。単位はpixel。
  float left{};
  // 表示する正方形の上端。描画領域の左上を原点にした位置。単位はpixel。
  float top{};
  // 表示する正方形の1辺の長さ。単位はpixel。
  float size{256.0f};
  // 光のProjectionの近方Clip距離。ShadowLightの設定の近方Clip距離と同じ値。
  float nearPlane{0.1f};
  // 光のProjectionの遠方Clip距離。ShadowLightの設定の射程と同じ値。
  float farPlane{20.0f};
};

// シャドウマップを、画面の隅へ、濃淡の画像として描くクラス。
class ShadowDepthViewer final
{
public:
  //========= ライフサイクル関数=========
  // 旧ResourceをUninitした後、VS・PS・定数Bufferを、この順に生成する。
  // device: 生成に使うDeviceの借用ポインター。nullptrなら生成せずfalse。参照は保持しない。
  // 戻り値: 全生成に成功すればtrue。失敗は、API名とHRESULTをログへ記録し、部分Resourceを解放してfalse。旧状態へは復帰しない。
  [[nodiscard]] bool Initialize(ID3D11Device* device);
  // メンバーの所有参照を解放する。未初期化・部分初期化・終了済みでも呼出可能。ContextのBind解除・GPU完了待機は行わない。
  void Uninit();
  // 描画に必要なResourceが全て揃っているかを返す。
  [[nodiscard]] bool IsValid() const { return m_vertexShader && m_pixelShader && m_constantBuffer.IsValid(); }

  //========= 描画関数=========
  // シャドウマップを、指定した正方形の範囲へ、濃淡の画像として描く。描き終えたら、Viewportと、t0のSRVを元に戻す。
  // 呼出前に、描画先を通常の描画先へ戻し、Render PassをScreen UIへ設定すること（深度の比較・書込を行わないため）。
  // 未初期化、またはdepthViewがnullptrなら、何もしない。
  // context: 描画に使う即時Context。
  // depthView: 表示するシャドウマップのSRV。ShadowMap::GetShaderResourceViewの値。借用し、保持しない。
  // params: 表示する位置・大きさと、近・遠のClip距離。
  void Draw(ID3D11DeviceContext& context,ID3D11ShaderResourceView* depthView,const DEPTH_VIEW_PARAMS& params) const;

private:
  //========= 生成の補助関数=========
  // VSとPSを、CSOの読込から順に生成する。失敗はログへ記録する。
  // device: 生成に使うDevice。
  // 戻り値: 両方成功したらtrue。
  [[nodiscard]] bool CreateShaders(ID3D11Device& device);

  //========= Shader関連=========
  // 全画面三角形を作るVertex Shaderの所有参照。
  ComPtr<ID3D11VertexShader> m_vertexShader{};
  // 深度を濃淡へ変換するPixel Shaderの所有参照。
  ComPtr<ID3D11PixelShader> m_pixelShader{};

  //========= 定数Buffer関連=========
  // 近・遠のClip距離を渡す定数Buffer（16バイト）。PS b0。
  ConstantBuffer<DEPTH_VIEW_CONSTANTS> m_constantBuffer{};
};

static_assert(sizeof(DEPTH_VIEW_CONSTANTS) == 16,"DEPTH_VIEW_CONSTANTSは16バイトである必要があります。");