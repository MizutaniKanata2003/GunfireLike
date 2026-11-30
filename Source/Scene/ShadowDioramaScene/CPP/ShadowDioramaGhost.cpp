#include "../H/ShadowDioramaGhost.h"

// 人の形の板の、メッシュの生成と、揺れの計算、深度パスでの描画を実装する。

//========= C++標準ライブラリ インクルード=========
#include <cmath> // std::sin・std::cosで、円周と揺れを求める。
#include <vector> // 多角形の頂点を、可変長配列で渡す。

//========= Framework インクルード=========
#include "Framework/3D/H/StaticMeshData.h"

// 人影の寸法・揺れの設定と、メッシュの組立てをまとめる。
namespace
{
  //========= 位置と揺れの設定=========
  // 板の拡大。単位なし。モデルは実寸（高さ約1.7）で、他のモデルが実寸の2倍のため、同じ倍率にする。
  constexpr float ns_GHOST_SCALE = 2.0f;
  // 立つ位置。単位はワールド距離。机の手前の縁の少し手前で、デスクライトの円錐に入る位置。
  constexpr float ns_GHOST_POSITION_X = 0.6f;
  constexpr float ns_GHOST_POSITION_Z = 2.1f;
  // 左右への傾き（足元を軸に、頭が揺れる）の振れ幅（ラジアン）と、速さ（ラジアン毎秒）。約1.7度。
  constexpr float ns_GHOST_LEAN_AMPLITUDE = 0.03f;
  constexpr float ns_GHOST_LEAN_SPEED = 0.8f;
  // 向きの揺れの振れ幅（ラジアン）と、速さ（ラジアン毎秒）。傾きと、周期をずらして、単調に見えないようにする。
  constexpr float ns_GHOST_TURN_AMPLITUDE = 0.05f;
  constexpr float ns_GHOST_TURN_SPEED = 0.5f;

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
    for(const XMFLOAT2& point : points)mesh.vertices.push_back(STATIC_MESH_VERTEX{XMFLOAT3{point.x,point.y,0.0f},XMFLOAT3{0.0f,0.0f,-1.0f},XMFLOAT2{}});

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
    for(const XMFLOAT2& point : points)result.push_back(XMFLOAT2{isRight ? -point.x : point.x,point.y});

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
// 人の形の板を、揺れを加えて、決まった位置へ描く。
void ShadowDioramaGhost::DrawDepth(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,float seconds) const
{
  if(!m_renderer.IsValid())return;

  // 足元を軸に、左右へ傾け（Z軸の回転）、向きを揺らす（Y軸の回転）。拡大、回転、移動の順に、変換行列を作る。
  const float lean = ns_GHOST_LEAN_AMPLITUDE * std::sin(seconds * ns_GHOST_LEAN_SPEED);
  const float turn = ns_GHOST_TURN_AMPLITUDE * std::sin(seconds * ns_GHOST_TURN_SPEED);
  SHADOW_DRAW_PARAMS params{};
  XMStoreFloat4x4(&params.worldMatrix,XMMatrixScaling(ns_GHOST_SCALE,ns_GHOST_SCALE,ns_GHOST_SCALE) * XMMatrixRotationRollPitchYaw(0.0f,turn,lean)
                  * XMMatrixTranslation(ns_GHOST_POSITION_X,0.0f,ns_GHOST_POSITION_Z));
  m_renderer.Draw(context,pipeline,params);
}