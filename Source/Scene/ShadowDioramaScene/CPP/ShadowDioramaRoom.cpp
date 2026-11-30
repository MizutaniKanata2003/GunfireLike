#include "../H/ShadowDioramaRoom.h"

// 部屋の板のBuffer・画像の生成と解放、壁の配置、床と壁の描画を実装する。
// ファイルの中身を読む補助関数は、StaticModelLoader.cppと同じ作りになり、重複として検出されるが、例外とする（規約02の13.8）。共通化は、Framework整理（S22）で扱う。

//========= C++標準ライブラリ インクルード=========
#include <cstdint> // std::uint8_tで、画像のファイルの中身を、バイト列として扱う。
#include <filesystem> // std::filesystem::pathで、ワイド文字のパスから、ファイルを開く。
#include <fstream> // std::ifstreamで、画像のファイルを、バイト列として読む。
#include <iterator> // std::istreambuf_iteratorで、ファイルの中身を、バイト列へ読み込む。
#include <vector> // 画像のバイト列を、可変長配列で保持する。

//========= Framework インクルード=========
#include "Framework/3D/H/PrimitiveMeshFactory.h"
#include "Framework/DirectX/H/TextureLoader.h"
#include "Framework/Etc/H/Logger.h"

// 部屋の画像の読込と、板の大きさ・UVの繰り返しの計算をまとめる。
namespace
{
  // 壁を立てる時の、90度。単位はラジアン。
  constexpr float ns_RIGHT_ANGLE = 1.57079633f;

  // ファイルの中身を、バイト列として読む。開けない場合は、空を返す。
  std::vector<std::uint8_t> ReadFileBytes(const std::filesystem::path& filePath)
  {
    std::ifstream stream(filePath,std::ios::binary);
    if(!stream)return std::vector<std::uint8_t>{};

    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>());
  }

  // 画像のファイルを読み込み、Mip付きのTextureとSRVを生成する。パスがない・読めない場合は、ログへ記録して、falseを返す。
  // device: 生成に使うDevice。
  // path: 画像のファイルのパス。nullptrなら、何もせずfalse（色だけで描く指定）。
  // textureView: SRVの出力先。
  // 戻り値: 生成できたらtrue。
  bool LoadRoomTexture(ID3D11Device& device,const wchar_t* path,ComPtr<ID3D11ShaderResourceView>& textureView)
  {
    if(path == nullptr)return false;

    // ファイルが読めなければ、色だけで描く。理由は、ログへ残す。
    const std::vector<std::uint8_t> bytes = ReadFileBytes(std::filesystem::path{path});
    if(bytes.empty()){
      Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_ASSET,std::wstring{L"部屋の画像を読めませんでした: "} + path);
      return false;
    }

    // 縮小表示のちらつきを防ぐため、Mip付きで生成する。生成の失敗のログは、TextureLoaderが記録する。
    const ENCODED_IMAGE_VIEW image{bytes.data(),bytes.size(),path,true};
    return TextureLoader::LoadWicTextureFromMemory(&device,image,textureView);
  }

  // 板の大きさから、画像を繰り返す回数を求める。画像1枚の実際の大きさで、板の長さを割る。
  // size: 板のX方向とZ方向の長さ。
  // tileSize: 画像1枚の実際の大きさ。
  XMFLOAT2 MakeUvRepeat(const XMFLOAT2& size,float tileSize)
  {
    return XMFLOAT2{size.x / tileSize,size.y / tileSize};
  }

  // 設定が、生成できる値かを調べる。大きさと、画像の実際の大きさが、全て0より大きければtrue。
  bool IsValidParams(const SHADOW_ROOM_PARAMS& params)
  {
    return params.size.x > 0.0f && params.size.y > 0.0f && params.size.z > 0.0f && params.floorTileSize > 0.0f && params.wallTileSize > 0.0f;
  }
}

//========= ライフサイクル関数=========
// 床と壁の板・画像を生成する。
bool ShadowDioramaRoom::Initialize(ID3D11Device* device,const SHADOW_ROOM_PARAMS& params)
{
  // 旧所有参照を先に解放する。以後の失敗でも、旧状態へは復帰しない。
  Uninit();

  // Deviceがない、または設定が不正なら、生成できない。
  if(device == nullptr || !IsValidParams(params))return false;

  // 3枚の板を生成する。床は、幅×奥行き。奥と手前の壁は、幅×高さ。左と右の壁は、高さ×奥行き。最初に失敗した時点で、部分Resourceを解放してfalseを返す。
  const XMFLOAT3& size = params.size;
  const XMFLOAT2 floor_size{size.x,size.z};
  const XMFLOAT2 front_back_size{size.x,size.y};
  const XMFLOAT2 side_size{size.y,size.z};
  if(!m_floor.Initialize(device,PrimitiveMeshFactory::CreatePlane(floor_size,MakeUvRepeat(floor_size,params.floorTileSize)))
     || !m_frontBackWall.Initialize(device,PrimitiveMeshFactory::CreatePlane(front_back_size,MakeUvRepeat(front_back_size,params.wallTileSize)))
     || !m_sideWall.Initialize(device,PrimitiveMeshFactory::CreatePlane(side_size,MakeUvRepeat(side_size,params.wallTileSize)))){
    Uninit();
    return false;
  }

  // 画像を読み込み、板へ設定する。読めなかった場合は、空のSRVのまま、色だけで描く。
  static_cast<void>(LoadRoomTexture(*device,params.floorTexturePath,m_floorTexture));
  static_cast<void>(LoadRoomTexture(*device,params.wallTexturePath,m_wallTexture));
  m_floor.SetTexture(m_floorTexture);
  m_frontBackWall.SetTexture(m_wallTexture);
  m_sideWall.SetTexture(m_wallTexture);

  // 色と、壁の配置を保持する。
  m_floorColor = params.floorColor;
  m_wallColor = params.wallColor;
  MakeWallWorlds(size);
  return true;
}

// 所有参照を解放する。
void ShadowDioramaRoom::Uninit()
{
  m_wallTexture.Reset();
  m_floorTexture.Reset();
  m_sideWall.Uninit();
  m_frontBackWall.Uninit();
  m_floor.Uninit();
}

//========= 描画関数=========
// 床と、4枚の壁を描く。
void ShadowDioramaRoom::Draw(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline) const
{
  if(!IsValid())return;

  // 床は、原点に置く。画像があれば使い、なければ色だけで描く。
  SHADOW_DRAW_PARAMS floor_params{};
  floor_params.color = m_floorColor;
  floor_params.useTexture = m_floorTexture != nullptr;
  m_floor.Draw(context,pipeline,floor_params);

  // 壁は、奥・手前・左・右の順に、それぞれのWorld行列で描く。奥と手前は同じ板、左と右は同じ板を使う。
  for(std::size_t wall_index = 0; wall_index < m_wallWorlds.size(); ++wall_index){
    SHADOW_DRAW_PARAMS wall_params{};
    wall_params.worldMatrix = m_wallWorlds[wall_index];
    wall_params.color = m_wallColor;
    wall_params.useTexture = m_wallTexture != nullptr;

    const ShadowModelRenderer& wall = wall_index < 2 ? m_frontBackWall : m_sideWall;
    wall.Draw(context,pipeline,wall_params);
  }
}

//========= 生成の補助関数=========
// 4枚の壁の、World行列を求める。
void ShadowDioramaRoom::MakeWallWorlds(const XMFLOAT3& size)
{
  // 板は、Y=0の水平な板で、法線は+Y。回転で、法線を、部屋の内側へ向ける。行ベクトルの順で、回転の後に移動する。壁の中心の高さは、高さの半分。
  const float half_width = size.x * 0.5f;
  const float half_height = size.y * 0.5f;
  const float half_depth = size.z * 0.5f;

  // 奥の壁は、X軸で-90度回すと、法線が-Zを向く。手前の壁は、+90度で、法線が+Zを向く。
  XMStoreFloat4x4(&m_wallWorlds[0],XMMatrixRotationX(-ns_RIGHT_ANGLE) * XMMatrixTranslation(0.0f,half_height,half_depth));
  XMStoreFloat4x4(&m_wallWorlds[1],XMMatrixRotationX(ns_RIGHT_ANGLE) * XMMatrixTranslation(0.0f,half_height,-half_depth));

  // 左の壁は、Z軸で-90度回すと、法線が+Xを向く。右の壁は、+90度で、法線が-Xを向く。
  XMStoreFloat4x4(&m_wallWorlds[2],XMMatrixRotationZ(-ns_RIGHT_ANGLE) * XMMatrixTranslation(-half_width,half_height,0.0f));
  XMStoreFloat4x4(&m_wallWorlds[3],XMMatrixRotationZ(ns_RIGHT_ANGLE) * XMMatrixTranslation(half_width,half_height,0.0f));
}