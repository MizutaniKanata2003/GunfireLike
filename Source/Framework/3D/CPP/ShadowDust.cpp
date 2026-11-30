#include "../H/ShadowDust.h"

// 粒用のPixel Shader・板のBufferの生成と解放、粒の情報の乱数による決定、粒の位置の計算、描画を実装する。

//========= C++標準ライブラリ インクルード=========
#include <cmath> // std::sinで、粒の漂いとまたたきを求める。
#include <random> // std::mt19937・std::uniform_real_distributionで、粒の情報を決める。

//========= Framework インクルード=========
#include "Framework/3D/H/StaticMeshData.h"
#include "Framework/DirectX/H/GraphicsErrorLog.h"
#include "Framework/DirectX/H/ShaderBinaryLoader.h"

// 設定値と、板・粒の組立てをまとめる。
namespace
{
  //========= Shaderファイルパス定数=========
  // 粒用のPixel ShaderのCSOファイルパス。
  constexpr char ns_DUST_PIXEL_SHADER_CSO_PATH[] = "Shaders/ShadowDustPS.cso";

  //========= 粒の数と分布の設定=========
  // 粒の総数。多いほど、光の筋の中が、にぎやかに見える。1粒ごとに描画を呼ぶため、増やしすぎない。
  constexpr std::size_t ns_PARTICLE_COUNT = 500;
  // 机の周り（デスクライトとモニターの光が当たる範囲）に集める粒の割合。残りは、部屋全体に散らす。
  constexpr float ns_DESK_ZONE_RATIO = 0.85f;
  // 机の周りの範囲。最小の角と、最大の角。単位はワールド距離。
  const XMFLOAT3 ns_DESK_ZONE_MINIMUM{-2.8f,0.8f,0.0f};
  const XMFLOAT3 ns_DESK_ZONE_MAXIMUM{2.8f,4.5f,3.8f};
  // 部屋全体の範囲。最小の角と、最大の角。単位はワールド距離。部屋の幅・奥行き（8）の内側で、天井の高さ（8）の手前。
  const XMFLOAT3 ns_ROOM_ZONE_MINIMUM{-3.8f,0.3f,-3.8f};
  const XMFLOAT3 ns_ROOM_ZONE_MAXIMUM{3.8f,6.5f,3.8f};

  //========= 粒の見た目と動きの設定=========
  // 粒の板の1辺の長さの、最小と最大。単位はワールド距離。実寸の2倍の世界で、数mm〜1cm程度の粒。
  constexpr float ns_SIZE_MINIMUM = 0.008f;
  constexpr float ns_SIZE_MAXIMUM = 0.018f;
  // 漂いの振れ幅の、最小と最大。単位はワールド距離。
  constexpr float ns_DRIFT_AMPLITUDE_MINIMUM = 0.12f;
  constexpr float ns_DRIFT_AMPLITUDE_MAXIMUM = 0.30f;
  // 漂いの速さの、最小と最大。単位はラジアン毎秒。ゆっくり漂う。
  constexpr float ns_DRIFT_SPEED_MINIMUM = 0.15f;
  constexpr float ns_DRIFT_SPEED_MAXIMUM = 0.5f;
  // またたきの速さの、最小と最大。単位はラジアン毎秒。
  constexpr float ns_TWINKLE_SPEED_MINIMUM = 0.6f;
  constexpr float ns_TWINKLE_SPEED_MAXIMUM = 2.0f;
  // またたきの、明るさの下限と、振れ幅。明るさは、下限〜下限+振れ幅の間で変わる（1以下）。
  constexpr float ns_TWINKLE_BASE = 0.6f;
  constexpr float ns_TWINKLE_RANGE = 0.4f;
  // 乱数の種。固定にして、起動のたびに、同じ粒の配置にする。
  constexpr unsigned int ns_RANDOM_SEED = 20261130;
  // 円周率の2倍。位相の範囲に使う。
  constexpr float ns_TWO_PI = 6.2831853f;

  // 1辺1の正方形の板のメッシュを作る。XY平面の、中心が原点。三角形は、表と裏の両面。UVは、左上が(0,0)。
  STATIC_MESH_DATA MakeQuadMesh()
  {
    STATIC_MESH_DATA mesh{};
    mesh.vertices.push_back(STATIC_MESH_VERTEX{XMFLOAT3{-0.5f,-0.5f,0.0f},XMFLOAT3{0.0f,0.0f,-1.0f},XMFLOAT2{0.0f,1.0f}});
    mesh.vertices.push_back(STATIC_MESH_VERTEX{XMFLOAT3{0.5f,-0.5f,0.0f},XMFLOAT3{0.0f,0.0f,-1.0f},XMFLOAT2{1.0f,1.0f}});
    mesh.vertices.push_back(STATIC_MESH_VERTEX{XMFLOAT3{0.5f,0.5f,0.0f},XMFLOAT3{0.0f,0.0f,-1.0f},XMFLOAT2{1.0f,0.0f}});
    mesh.vertices.push_back(STATIC_MESH_VERTEX{XMFLOAT3{-0.5f,0.5f,0.0f},XMFLOAT3{0.0f,0.0f,-1.0f},XMFLOAT2{0.0f,0.0f}});
    mesh.indices = {0,1,2,0,2,3,0,2,1,0,3,2};
    return mesh;
  }

  // 範囲の中の、一様な乱数の位置を作る。
  // random: 乱数の生成器。
  // minimum: 範囲の最小の角。
  // maximum: 範囲の最大の角。
  XMFLOAT3 RandomPosition(std::mt19937& random,const XMFLOAT3& minimum,const XMFLOAT3& maximum)
  {
    std::uniform_real_distribution<float> x_range(minimum.x,maximum.x);
    std::uniform_real_distribution<float> y_range(minimum.y,maximum.y);
    std::uniform_real_distribution<float> z_range(minimum.z,maximum.z);
    return XMFLOAT3{x_range(random),y_range(random),z_range(random)};
  }
}

//========= ライフサイクル関数=========
// 粒用のPixel Shaderと、板のBufferを生成し、粒の情報を決める。
bool ShadowDust::Initialize(ID3D11Device* device)
{
  // 旧所有参照を先に解放する。以後の失敗でも、旧状態へは復帰しない。
  Uninit();
  if(device == nullptr)return false;

  // Pixel Shaderを読み込んで生成する。読込の失敗のログは、ShaderBinaryLoaderが記録する。
  std::vector<char> binary{};
  if(!ShaderBinaryLoader::Load(ns_DUST_PIXEL_SHADER_CSO_PATH,binary))return false;
  const HRESULT shader_result = device->CreatePixelShader(binary.data(),binary.size(),nullptr,m_pixelShader.GetAddressOf());
  if(FAILED(shader_result)){
    GraphicsErrorLog::Write(L"ID3D11Device::CreatePixelShader(ShadowDustPS)",shader_result);
    return false;
  }

  // 粒の板を生成する。失敗した場合は、部分Resourceを解放してfalseを返す。
  if(!m_quad.Initialize(device,MakeQuadMesh())){
    Uninit();
    return false;
  }

  // 粒の情報を、決まった種の乱数で決める。机の周りの範囲と、部屋全体の範囲に、割合に応じて分ける。
  std::mt19937 random(ns_RANDOM_SEED);
  std::uniform_real_distribution<float> unit(0.0f,1.0f);
  std::uniform_real_distribution<float> size_range(ns_SIZE_MINIMUM,ns_SIZE_MAXIMUM);
  std::uniform_real_distribution<float> amplitude_range(ns_DRIFT_AMPLITUDE_MINIMUM,ns_DRIFT_AMPLITUDE_MAXIMUM);
  std::uniform_real_distribution<float> speed_range(ns_DRIFT_SPEED_MINIMUM,ns_DRIFT_SPEED_MAXIMUM);
  std::uniform_real_distribution<float> twinkle_speed_range(ns_TWINKLE_SPEED_MINIMUM,ns_TWINKLE_SPEED_MAXIMUM);
  std::uniform_real_distribution<float> phase_range(0.0f,ns_TWO_PI);
  m_particles.reserve(ns_PARTICLE_COUNT);
  for(std::size_t index = 0; index < ns_PARTICLE_COUNT; ++index){
    DUST_PARTICLE particle{};
    const bool is_desk_zone = unit(random) < ns_DESK_ZONE_RATIO;
    particle.center = is_desk_zone ? RandomPosition(random,ns_DESK_ZONE_MINIMUM,ns_DESK_ZONE_MAXIMUM) : RandomPosition(random,ns_ROOM_ZONE_MINIMUM,ns_ROOM_ZONE_MAXIMUM);
    particle.amplitude = XMFLOAT3{amplitude_range(random),amplitude_range(random),amplitude_range(random)};
    particle.speed = XMFLOAT3{speed_range(random),speed_range(random),speed_range(random)};
    particle.phase = XMFLOAT3{phase_range(random),phase_range(random),phase_range(random)};
    particle.size = size_range(random);
    particle.twinkleSpeed = twinkle_speed_range(random);
    particle.twinklePhase = phase_range(random);
    m_particles.push_back(particle);
  }
  return true;
}

// 所有参照と、粒の情報を解放する。
void ShadowDust::Uninit()
{
  m_particles.clear();
  m_quad.Uninit();
  m_pixelShader.Reset();
}

//========= 描画関数=========
// 全ての粒を、今の位置へ描く。
void ShadowDust::Draw(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,const XMMATRIX& viewMatrix,float seconds) const
{
  if(!IsValid())return;

  // Pixel Shaderを、粒用へ入れ替える。板をカメラへ向ける回転は、View行列の回転部分の逆（転置）。
  context.PSSetShader(m_pixelShader.Get(),nullptr,0);
  XMMATRIX view_rotation = viewMatrix;
  view_rotation.r[3] = XMVectorSet(0.0f,0.0f,0.0f,1.0f);
  const XMMATRIX billboard = XMMatrixTranspose(view_rotation);

  // 粒ごとに、漂いの位置と、またたきの明るさを求めて、描く。明るさは、色のAlphaで、Pixel Shaderへ渡す。
  for(const DUST_PARTICLE& particle : m_particles){
    const XMMATRIX world = XMMatrixScaling(particle.size,particle.size,particle.size) * billboard * XMMatrixTranslation(
      particle.center.x + particle.amplitude.x * std::sin(seconds * particle.speed.x + particle.phase.x),
      particle.center.y + particle.amplitude.y * std::sin(seconds * particle.speed.y + particle.phase.y),
      particle.center.z + particle.amplitude.z * std::sin(seconds * particle.speed.z + particle.phase.z));

    SHADOW_DRAW_PARAMS params{};
    XMStoreFloat4x4(&params.worldMatrix,world);
    params.color = XMFLOAT4{1.0f,1.0f,1.0f,ns_TWINKLE_BASE + ns_TWINKLE_RANGE * std::sin(seconds * particle.twinkleSpeed + particle.twinklePhase)};
    m_quad.Draw(context,pipeline,params);
  }
}