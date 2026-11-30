#include "../H/ShadowDioramaGhost.h"

// 人の形の板の、メッシュの生成と、往復する位置の計算、深度パスでの描画を実装する。

//========= C++標準ライブラリ インクルード=========
#include <cmath> // std::sin・std::cos・std::fmod・std::fabsで、円周・往復・揺れを求める。
#include <vector> // 多角形の頂点を、可変長配列で渡す。

//========= Framework インクルード=========
#include "Framework/3D/H/StaticMeshData.h"

// 人影の寸法・動きの設定と、メッシュの組立てをまとめる。
namespace
{
  //========= 動きの設定=========
  // 板の拡大。単位なし。モデルは実寸（高さ約1.7）で、他のモデルが実寸の2倍のため、同じ倍率にする。
  constexpr float ns_GHOST_SCALE = 2.0f;
  // 往復する範囲の、中心からの片側の幅（X）と、床の上の奥行き（Z）。単位はワールド距離。机の手前の縁の少し手前で、デスクライトの円錐に入る位置。
  constexpr float ns_GHOST_RANGE_X = 1.8f;
  constexpr float ns_GHOST_Z = 2.1f;
  // 1往復にかかる時間。単位は秒。
  constexpr float ns_GHOST_ROUND_TRIP_SECONDS = 20.0f;
  // 歩く時の、上下の揺れの高さ（ワールド距離）と、速さ（ラジアン毎秒）。
  constexpr float ns_GHOST_BOB_HEIGHT = 0.04f;
  constexpr float ns_GHOST_STEP_SPEED = 7.0f;

  //========= 形の設定=========
  // 頭の円の、中心の高さと、半径と、円周の分割数。単位はモデルの空間の長さ。
  constexpr float ns_HEAD_CENTER_Y = 1.62f;
  constexpr float ns_HEAD_RADIUS = 0.11f;
  constexpr unsigned int ns_HEAD_SEGMENT_COUNT = 16;
  // 円周率。
  constexpr float ns_PI = 3.14159265f;

  // 凸多角形を、扇状に三角形へ分け、表と裏の両面で、メッシュへ追加する。法線は、板の正面（-Z）に固定し、UVは使わない。
  // mesh: 追加先のメッシュ。
  // points: 多角形の頂点。XYの順に、周回する。3つ以上で、凸であること。
  void AppendConvexPolygon(STATIC_MESH_DATA& mesh,const std::vector<XMFLOAT2>& points)
  {
    // 頂点を追加し、この多角形の先頭の添字を記録する。
    const unsigned int first_index = static_cast<unsigned int>(mesh.vertices.size());
    for(const XMFLOAT2& point : points){
      mesh.vertices.push_back(STATIC_MESH_VERTEX{XMFLOAT3{point.x,point.y,0.0f},XMFLOAT3{0.0f,0.0f,-1.0f},XMFLOAT2{}});
    }

    // 先頭の頂点を中心に、扇状の三角形を、2つの向きで追加する。
    for(unsigned int index = 1; index + 1 < points.size(); ++index){
      mesh.indices.insert(mesh.indices.end(),{first_index,first_index + index,first_index + index + 1});
      mesh.indices.insert(mesh.indices.end(),{first_index,first_index + index + 1,first_index + index});
    }
  }

  // 左右対称の四角形（腕・脚）の頂点を、左側として作る。右側は、Xの符号を反転して作る。
  // isRight: trueなら、Xの符号を反転する。
  // points: 左側の4つの頂点。
  std::vector<XMFLOAT2> MakeSidePolygon(bool isRight,const std::vector<XMFLOAT2>& points)
  {
    std::vector<XMFLOAT2> result{};
    for(const XMFLOAT2& point : points){
      result.push_back(XMFLOAT2{isRight ? -point.x : point.x,point.y});
    }
    return result;
  }

  // 人の形の板のメッシュを作る。頭（円）・胴・腕2本・脚2本。足元が原点。
  STATIC_MESH_DATA MakeSilhouetteMesh()
  {
    STATIC_MESH_DATA mesh{};

    // 頭は、円周の頂点を、周回する順に並べる。
    std::vector<XMFLOAT2> head{};
    for(unsigned int index = 0; index < ns_HEAD_SEGMENT_COUNT; ++index){
      const float angle = 2.0f * ns_PI * static_cast<float>(index) / static_cast<float>(ns_HEAD_SEGMENT_COUNT);
      head.push_back(XMFLOAT2{ns_HEAD_RADIUS * std::cos(angle),ns_HEAD_CENTER_Y + ns_HEAD_RADIUS * std::sin(angle)});
    }
    AppendConvexPolygon(mesh,head);

    // 胴は、首から肩、腰へ広がる形。
    AppendConvexPolygon(mesh,{XMFLOAT2{-0.06f,1.52f},XMFLOAT2{0.06f,1.52f},XMFLOAT2{0.23f,1.46f},XMFLOAT2{0.20f,0.92f},XMFLOAT2{-0.20f,0.92f},XMFLOAT2{-0.23f,1.46f}});

    // 腕と脚は、左側の形から、左右の2つを作る。
    const std::vector<XMFLOAT2> arm{XMFLOAT2{-0.23f,1.44f},XMFLOAT2{-0.31f,1.42f},XMFLOAT2{-0.34f,0.90f},XMFLOAT2{-0.26f,0.90f}};
    const std::vector<XMFLOAT2> leg{XMFLOAT2{-0.20f,0.92f},XMFLOAT2{-0.01f,0.92f},XMFLOAT2{-0.03f,0.0f},XMFLOAT2{-0.20f,0.0f}};
    for(const bool is_right : {false,true}){
      AppendConvexPolygon(mesh,MakeSidePolygon(is_right,arm));
      AppendConvexPolygon(mesh,MakeSidePolygon(is_right,leg));
    }
    return mesh;
  }
}

//========= ライフサイクル関数=========
// 人の形の板のBufferを生成する。
bool ShadowDioramaGhost::Initialize(ID3D11Device* device)
{
  // 旧所有参照を先に解放する。以後の失敗でも、旧状態へは復帰しない。
  Uninit();
  if(device == nullptr)return false;

  return m_renderer.Initialize(device,MakeSilhouetteMesh());
}

// 所有参照を解放する。
void ShadowDioramaGhost::Uninit()
{
  m_renderer.Uninit();
}

//========= 描画関数=========
// 人の形の板を、往復する位置へ描く。
void ShadowDioramaGhost::DrawDepth(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,float seconds) const
{
  if(!m_renderer.IsValid())return;

  // 1往復の前半は右へ、後半は左へ、一定の速さで進む。進む向きに合わせて、板を左右反転する（両面のため、反転しても影は落ちる）。
  const float phase = std::fmod(seconds / ns_GHOST_ROUND_TRIP_SECONDS,1.0f);
  const bool is_forward = phase < 0.5f;
  const float ratio = is_forward ? phase * 2.0f : 2.0f - phase * 2.0f;
  const float position_x = -ns_GHOST_RANGE_X + 2.0f * ns_GHOST_RANGE_X * ratio;
  const float facing = is_forward ? 1.0f : -1.0f;

  // 歩く時の上下の揺れを加えて、拡大・移動の順に、変換行列を作る。
  const float bob = ns_GHOST_BOB_HEIGHT * std::fabs(std::sin(seconds * ns_GHOST_STEP_SPEED));
  SHADOW_DRAW_PARAMS params{};
  XMStoreFloat4x4(&params.worldMatrix,XMMatrixScaling(ns_GHOST_SCALE * facing,ns_GHOST_SCALE,ns_GHOST_SCALE) * XMMatrixTranslation(position_x,bob,ns_GHOST_Z));
  m_renderer.Draw(context,pipeline,params);
}