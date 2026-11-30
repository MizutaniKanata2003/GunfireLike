#pragma once

// 影のジオラマの部屋（床1枚と壁4枚）を、テクスチャ付きの板として所有して描く。部屋は、原点を床の中心にした、直方体の内側。奥の壁はZ=+奥行き/2、手前の壁はZ=-奥行き/2、左の壁はX=-幅/2、右の壁はX=+幅/2に立つ。
// 床の画像と壁の画像は、ファイルから読み込み、板1枚の大きさと1枚の画像の実寸（タイルの大きさ）から、UVを繰り返す回数を求める。画像が読めない場合は、色だけで描く。
// Shader・定数Bufferは、ShadowLitPipelineを借りて使う。深度パスにも本描画にも、同じDrawで描ける。壁は、部屋の内側から見た面だけ描く（外側からは見えない）。
// 描画先・Render Pass・Viewportは、呼出側が設定する。

//========= C++標準ライブラリ インクルード=========
#include <array> // 4枚の壁のWorld行列を、固定長の配列で保持する。

//========= 外部ライブラリ インクルード=========
#include <d3d11.h> // Device・Context・SRVの型を使用する。

//========= Framework インクルード=========
#include "Framework/3D/H/ShadowLitPipeline.h"
#include "Framework/3D/H/ShadowModelRenderer.h"
#include "Framework/Etc/H/MathTypes.h"

// 部屋の生成に使う設定の束。Initializeの引数の数を減らす。
struct SHADOW_ROOM_PARAMS
{
  // 部屋の大きさ。X=幅、Y=高さ、Z=奥行き。単位はワールド距離。全て0より大きいこと。
  XMFLOAT3 size{8.0f,3.2f,8.0f};
  // 床の画像1枚の、実際の大きさ（正方形の1辺）。単位はワールド距離。0より大きいこと。小さいほど、画像が細かく繰り返される。
  float floorTileSize{1.6f};
  // 壁の画像1枚の、実際の大きさ（正方形の1辺）。単位はワールド距離。0より大きいこと。
  float wallTileSize{2.0f};
  // 床の画像のファイルのパス。作業ディレクトリ基準。nullptrまたは読めない場合は、色だけで描く。
  const wchar_t* floorTexturePath{};
  // 壁の画像のファイルのパス。作業ディレクトリ基準。nullptrまたは読めない場合は、色だけで描く。
  const wchar_t* wallTexturePath{};
  // 床へ乗算するRGBA色。画像の明るさの調整に使う。
  XMFLOAT4 floorColor{1.0f,1.0f,1.0f,1.0f};
  // 壁へ乗算するRGBA色。
  XMFLOAT4 wallColor{1.0f,1.0f,1.0f,1.0f};
};

// 部屋のGPU Resourceを所有して描くクラス。
class ShadowDioramaRoom final
{
public:
  //========= ライフサイクル関数=========
  // 旧ResourceをUninitした後、床と壁の板のBufferと、画像を生成し、4枚の壁のWorld行列を求める。
  // device: 生成に使うDeviceの借用ポインター。nullptrなら生成せずfalse。参照は保持しない。
  // params: 部屋の大きさ・画像・色。呼出中だけ有効であればよい。
  // 戻り値: 床と壁のBufferを生成できたらtrue。検査・生成の失敗は、ログへ記録し、部分Resourceを解放してfalse。画像の失敗は、色だけで描き、全体の失敗にはしない。
  [[nodiscard]] bool Initialize(ID3D11Device* device,const SHADOW_ROOM_PARAMS& params);
  // メンバーの所有参照を解放する。未初期化・解放済みでも呼出可能。ContextのBind解除・GPU完了待機は行わない。
  void Uninit();

  //========= 描画関数=========
  // 床と、4枚の壁を描く。未初期化なら、何もしない。PipelineのBegin系で、Shader・定数Bufferを設定済みであること。
  // context: 描画に使う即時Context。
  // pipeline: Objectの定数を転送するPipeline。借用し、保持しない。
  void Draw(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline) const;

  //========= Getter関数=========
  // 描画に必要なBufferが揃っているかを返す。
  [[nodiscard]] bool IsValid() const { return m_floor.IsValid() && m_frontBackWall.IsValid() && m_sideWall.IsValid(); }

private:
  //========= 生成の補助関数=========
  // 4枚の壁の、モデルの空間からワールドへの変換行列を求めて、保持する。板は、Y=0の水平な板のため、回転で立て、部屋の内側へ向ける。
  // size: 部屋の大きさ。
  void MakeWallWorlds(const XMFLOAT3& size);

  //========= 板のRenderer=========
  // 床の板。
  ShadowModelRenderer m_floor{};
  // 奥の壁と手前の壁に使う板。幅×高さ。
  ShadowModelRenderer m_frontBackWall{};
  // 左の壁と右の壁に使う板。高さ×奥行き。
  ShadowModelRenderer m_sideWall{};

  //========= 画像関連=========
  // 床の画像のSRV。読めなかった場合は空。
  ComPtr<ID3D11ShaderResourceView> m_floorTexture{};
  // 壁の画像のSRV。読めなかった場合は空。
  ComPtr<ID3D11ShaderResourceView> m_wallTexture{};

  //========= 配置・色=========
  // 壁4枚のWorld行列。奥・手前・左・右の順。奥と手前は、m_frontBackWallを、左と右は、m_sideWallを使う。
  std::array<XMFLOAT4X4,4> m_wallWorlds{};
  // 床へ乗算する色。
  XMFLOAT4 m_floorColor{1.0f,1.0f,1.0f,1.0f};
  // 壁へ乗算する色。
  XMFLOAT4 m_wallColor{1.0f,1.0f,1.0f,1.0f};
};