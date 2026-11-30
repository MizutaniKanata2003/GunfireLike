#include "../H/ShadowDioramaScene.h"

// 影のジオラマの最小デモの、Resource生成・静的モデルの読込と配置・光の移動・調整値の適用・更新・深度パス・本描画・光の演出・深度マップの表示・終了を実装する。

//========= C++標準ライブラリ インクルード=========
#include <array> // 光ごとのシャドウマップのSRVを、固定長の配列で渡す。
#include <string> // 光の位置を、ログの文字列へ変換する。

//========= Windows インクルード=========
#include <windows.h> // VK_F2・VK_TAB・'H'の仮想キーコードを使用する。

//========= Framework インクルード=========
#include "Framework/3D/H/StaticModelLoader.h"
#include "Framework/DirectX/H/GraphicsSystem.h"
#include "Framework/Etc/H/Logger.h"
#include "Framework/Input/H/InputSystem.h"

//========= Scene インクルード=========
#include "Scene/Common/Core/H/SceneManager.h"
#include "Scene/TitleScene/H/TitleScene.h"

// 場面の寸法・色・光・カメラ・モデルの配置の値と、描画パラメーターの組立てをまとめる。
namespace
{
  //========= 影の設定=========
  // シャドウマップの解像度。pixel単位。2048で、床の影の輪郭が見える。
  constexpr unsigned int ns_SHADOW_MAP_RESOLUTION = 2048;
  // 調整値の、影の判定のバイアスの初期値。ImGuiで調整して、確定する。
  constexpr float ns_DEFAULT_DEPTH_BIAS = 0.0005f;

  //========= 深度マップ表示の設定=========
  // 深度マップを表示する正方形の1辺の長さ。単位はpixel。
  constexpr float ns_DEPTH_VIEW_SIZE = 256.0f;
  // 深度マップの表示と、描画領域の端との余白。単位はpixel。
  constexpr float ns_DEPTH_VIEW_MARGIN = 16.0f;
  // 深度マップの表示を切り替えるキー。
  constexpr unsigned char ns_DEPTH_VIEW_KEY = 'H';

  //========= 光の設定=========
  // 光の仮の位置と向き。ライトのモデルを読み込めなかった時だけ使う。部屋の中の、机の手前の斜め上から、机の上の中央を向く。正規化は、ShadowLightが行う。
  const XMFLOAT3 ns_LIGHT_POSITION{0.8f,3.0f,1.0f};
  const XMFLOAT3 ns_LIGHT_DIRECTION{-0.8f,-1.54f,2.25f};
  // 円錐の内側と外側の半角。単位は度。
  constexpr float ns_LIGHT_INNER_CONE_DEGREES = 25.0f;
  constexpr float ns_LIGHT_OUTER_CONE_DEGREES = 42.0f;
  // 光の射程。単位はワールド距離。
  constexpr float ns_LIGHT_RANGE = 25.0f;
  // 光の色と強さ。暖色の光。
  const XMFLOAT3 ns_LIGHT_COLOR{1.0f,0.85f,0.65f};
  constexpr float ns_LIGHT_INTENSITY = 1.5f;
  // デスクライトの頭の位置を、ライトのモデルの最も高い頂点から、下げる割合。モデルの高さに対する割合。頭（かさ）の縁より少し下にして、かさの内側に光源が入らないようにする。
  constexpr float ns_LAMP_HEAD_DROP_RATIO = 0.33f;
  // 光を向ける位置の、机の中心からのXとZ。天板の上の、キーボードとモニターの間あたり。
  const XMFLOAT2 ns_LIGHT_TARGET_OFFSET{-0.10f,-0.15f};

  //========= カメラの設定=========
  // カメラの初期位置。部屋の中の、机の手前で、机の上の高さより上。
  const XMFLOAT3 ns_CAMERA_POSITION{0.0f,2.4f,-1.5f};
  // カメラの初期のPitch。単位はラジアン。負で、下向き。
  constexpr float ns_CAMERA_PITCH_RADIANS = -0.25f;
  // 垂直視野角。単位は度。
  constexpr float ns_FIELD_OF_VIEW_DEGREES = 60.0f;
  // 近・遠のClip距離。単位はワールド距離。
  constexpr float ns_NEAR_PLANE = 0.05f;
  constexpr float ns_FAR_PLANE = 100.0f;

  //========= 部屋の設定=========
  // 部屋の幅・高さ・奥行き。単位はワールド距離。原点が、床の中心。高さは、天井を作らない前提で、机の約5倍の高い壁にする。
  constexpr float ns_ROOM_WIDTH = 8.0f;
  constexpr float ns_ROOM_HEIGHT = 8.0f;
  constexpr float ns_ROOM_DEPTH = 8.0f;
  // 床の画像1枚の実際の大きさ（複合フローリング。板の幅が約0.2）と、壁の画像1枚の実際の大きさ（スタッコ仕上げ）。
  constexpr float ns_FLOOR_TILE_SIZE = 1.6f;
  constexpr float ns_WALL_TILE_SIZE = 2.0f;
  // 床と壁の画像のファイル。作業ディレクトリ基準。
  constexpr wchar_t ns_FLOOR_TEXTURE_PATH[] = L"Assets/Textures/Floor.png";
  constexpr wchar_t ns_WALL_TEXTURE_PATH[] = L"Assets/Textures/Wall.png";
  // 床と壁へ乗算する色。白で、画像の色のまま描く。
  const XMFLOAT4 ns_ROOM_COLOR{1.0f,1.0f,1.0f,1.0f};
  // 奥の壁のZ座標。机とPCの背面を、この壁へ付ける。
  constexpr float ns_BACK_WALL_Z = ns_ROOM_DEPTH * 0.5f;
  // 机の中心の、ワールド座標のX。
  constexpr float ns_DESK_CENTER_X = 0.0f;

  //========= 静的モデルのファイル=========
  // 読み込む静的モデルのファイル。机・モニター・キーボード・マウス・PC・ライトの順。作業ディレクトリ基準。
  const wchar_t* const ns_STATIC_MODEL_PATHS[ShadowDioramaScene::ns_STATIC_MODEL_COUNT]
  {
    L"Assets/Models/ShadowDiorama/Desk/desk.obj",
    L"Assets/Models/ShadowDiorama/Monitor/computerScreen.obj",
    L"Assets/Models/ShadowDiorama/Keyboard/computerKeyboard.obj",
    L"Assets/Models/ShadowDiorama/Mouse/Mouse.obj",
    L"Assets/Models/ShadowDiorama/PC/Case.obj",
    L"Assets/Models/ShadowDiorama/Light/Model/lamp.fbx"
  };
  // 静的モデルの、配列の添字。ns_STATIC_MODEL_PATHSの並びと同じ。
  constexpr std::size_t ns_MODEL_DESK = 0;
  constexpr std::size_t ns_MODEL_MONITOR = 1;
  constexpr std::size_t ns_MODEL_KEYBOARD = 2;
  constexpr std::size_t ns_MODEL_MOUSE = 3;
  constexpr std::size_t ns_MODEL_PC = 4;
  constexpr std::size_t ns_MODEL_LIGHT = 5;
  // 配置の表の中の、デスクライトの添字。
  constexpr std::size_t ns_PLACEMENT_LIGHT = 6;

  //========= 静的モデルの配置=========
  // 静的モデル1つの置き方。モデルごとに、元の大きさが違う（机とモニターとPCはメートル、マウスは約3cmが1単位、ライトはミリメートル）ため、倍率で、そろえる。全体は、実寸の2倍の大きさ。
  struct STATIC_MODEL_PLACEMENT
  {
    // 使うモデルの添字。
    std::size_t modelIndex{};
    // 机の中心からの位置。X=机の右（机に座った人から見て右）、Z=机の奥。単位はワールド距離。机の上に置くモデルは、接地面が天板の外へ出る場合、天板の内側へ寄せられる。
    XMFLOAT2 deskOffset{};
    // 机の上に置くか。trueなら、机の天板の高さに置く。falseなら、床に置く。
    bool isOnDesk{};
    // モデルの空間から、そろえる、一様な倍率。
    float scale{1.0f};
    // Y軸の回転角。単位はラジアン。モデルの正面（+Z側）を、手前（-Z側）へ向けるため、全て180度。
    float yawRadians{};
  };

  // 机のモデルを読み込めなかった時に使う、机の天板の高さ・幅・奥行き。
  constexpr float ns_FALLBACK_DESK_TOP = 1.46f;
  constexpr float ns_FALLBACK_DESK_WIDTH = 2.8f;
  constexpr float ns_FALLBACK_DESK_DEPTH = 1.5f;
  // 天板の縁から、接地面を内側へ離す距離。単位はワールド距離。
  constexpr float ns_DESK_EDGE_MARGIN = 0.05f;
  // モデルの正面を、手前へ向ける回転角。180度。
  constexpr float ns_FACE_FRONT_YAW = 3.14159265f;

  // 置く静的モデルの表。机・モニター2つ・キーボード・マウス・PC・ライトの順。倍率は、モデルの境界の箱の大きさ（読込のログ）から、実寸の2倍になるよう決めた値。
  // モニターは、奥側の端へ寄せる（奥行き約0.29、机の中心から奥へ0.58）。ライトは、奥行き約0.4の薄い形のため、モニターと重ならないよう、モニターの手前（机の中心から奥へ0.18）に置く。
  // PCは、壁へ背面を付ける（机の中心から奥へ0.3）。
  const STATIC_MODEL_PLACEMENT ns_PLACEMENTS[ShadowDioramaScene::ns_PLACEMENT_COUNT]
  {
    {ns_MODEL_DESK,XMFLOAT2{0.0f,0.0f},false,3.8f,ns_FACE_FRONT_YAW},
    {ns_MODEL_MONITOR,XMFLOAT2{-0.60f,0.58f},true,2.8f,ns_FACE_FRONT_YAW},
    {ns_MODEL_MONITOR,XMFLOAT2{0.60f,0.58f},true,2.8f,ns_FACE_FRONT_YAW},
    {ns_MODEL_KEYBOARD,XMFLOAT2{-0.10f,-0.30f},true,3.12f,ns_FACE_FRONT_YAW},
    {ns_MODEL_MOUSE,XMFLOAT2{0.60f,-0.30f},true,0.066f,ns_FACE_FRONT_YAW},
    {ns_MODEL_PC,XMFLOAT2{1.96f,0.30f},false,1.44f,ns_FACE_FRONT_YAW},
    {ns_MODEL_LIGHT,XMFLOAT2{-1.28f,0.18f},true,0.002f,ns_FACE_FRONT_YAW}
  };
  // 静的モデルへ掛ける乗算色。白で、モデルの材質の色のまま描く。
  const XMFLOAT4 ns_STATIC_MODEL_COLOR{1.0f,1.0f,1.0f,1.0f};

  // 変換行列と色から、画像・自発光を使わない、描画パラメーターを作る。
  // worldMatrix: モデルの空間から、ワールドへの変換行列。
  // color: 乗算するRGBA色。
  SHADOW_DRAW_PARAMS MakeDrawParams(const XMMATRIX& worldMatrix,const XMFLOAT4& color)
  {
    SHADOW_DRAW_PARAMS params{};
    XMStoreFloat4x4(&params.worldMatrix,worldMatrix);
    params.color = color;
    return params;
  }

  // 前面Cullの設定を、深度パスのCull Modeへ変換する。
  // isFrontFaceCull: trueなら前面を切り捨てる。
  D3D11_CULL_MODE GetDepthCullMode(bool isFrontFaceCull)
  {
    return isFrontFaceCull ? D3D11_CULL_FRONT : D3D11_CULL_BACK;
  }

  // 部屋の生成に使う設定を作る。フィールドの順は、SHADOW_ROOM_PARAMSの宣言順（大きさ・床と壁の画像1枚の大きさ・画像のパス・色）。
  SHADOW_ROOM_PARAMS MakeRoomParams()
  {
    return SHADOW_ROOM_PARAMS{XMFLOAT3{ns_ROOM_WIDTH,ns_ROOM_HEIGHT,ns_ROOM_DEPTH},ns_FLOOR_TILE_SIZE,ns_WALL_TILE_SIZE,
      ns_FLOOR_TEXTURE_PATH,ns_WALL_TEXTURE_PATH,ns_ROOM_COLOR,ns_ROOM_COLOR};
  }

  // 静的モデルを、底面の中心を原点へ合わせ、倍率と回転を掛けて、指定の位置へ置く変換行列を作る。
  // model: 境界の箱を持つモデル。
  // placement: 倍率・回転・机からの位置。
  // deskCenter: 机の中心の、ワールド座標のXとZ。
  // baseHeight: 底面を置くY座標。机の上なら、机の天板の高さ。
  XMMATRIX MakePlacementWorld(const ShadowModel& model,const STATIC_MODEL_PLACEMENT& placement,const XMFLOAT2& deskCenter,float baseHeight)
  {
    // 底面（最小Y）の中心を、原点へ移す。行ベクトルの順で、移動、拡大、回転、移動の順に適用する。
    const XMFLOAT3& minimum = model.GetBoundsMin();
    const XMFLOAT3& maximum = model.GetBoundsMax();
    const float center_x = (minimum.x + maximum.x) * 0.5f;
    const float center_z = (minimum.z + maximum.z) * 0.5f;
    return XMMatrixTranslation(-center_x,-minimum.y,-center_z)
      * XMMatrixScaling(placement.scale,placement.scale,placement.scale)
      * XMMatrixRotationRollPitchYaw(0.0f,placement.yawRadians,0.0f)
      * XMMatrixTranslation(deskCenter.x + placement.deskOffset.x,baseHeight,deskCenter.y + placement.deskOffset.y);
  }
}

//========= 生成関数=========
// 共有SystemとManagerの所有権を受け取らず、各操作に使う参照だけを登録する。
ShadowDioramaScene::ShadowDioramaScene(SceneManager& sceneManager,InputSystem& inputSystem,GraphicsSystem& graphicsSystem,AudioSystem&)
  : m_sceneManager(sceneManager),m_inputSystem(inputSystem),m_graphicsSystem(graphicsSystem)
{}

//========= Sceneライフサイクル関数=========
// Resource生成前に初期化すべき状態がないため、現行実装では何もしない。
void ShadowDioramaScene::Initialize()
{
  // 初期化処理の共通呼出順を維持し、Resource生成はInitで行う。
}

// 影のResourceと部屋を生成し、調整値を設定してから、静的モデルを配置し、光をデスクライトの頭へ移す。
bool ShadowDioramaScene::Init()
{
  // Deviceがなければ、Resourceを生成できない。
  ID3D11Device* device = m_graphicsSystem.GetDevice();
  if(device == nullptr){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_GRAPHICS,L"ShadowDioramaSceneの初期化に失敗しました。Deviceがありません。");
    return false;
  }

  // 影のResourceと部屋を生成する。失敗した対象のログは、各生成が記録する。部分Resourceを解放して、管理側へ失敗を返す。
  if(!CreateShadowResources(*device) || !CreateModels(*device)){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_GRAPHICS,L"ShadowDioramaSceneの初期化に失敗しました。");
    Finalize();
    return false;
  }

  // 静的モデルを読み込む。失敗したモデルは、描かないだけで、Sceneは続ける。
  LoadStaticModels(*device);

  // 調整値・光・カメラの初期値を設定してから、モデルを配置する。配置の最後に、光を、デスクライトの頭へ移す（ライトを置けなければ、仮の光のまま）。
  SetupLightAndCamera();
  PlaceStaticModels();

  // マウス操作を有効にする。解除は、遷移先のSceneが行う。
  m_inputSystem.SetMouseCaptureEnabled(true);
  return true;
}

// 遷移・マウス操作と深度マップ表示の切替・調整値の適用・カメラの更新を行う。
void ShadowDioramaScene::Update(float deltaTime)
{
  // F2が押されたフレームで、タイトルへの遷移を予約し、このフレームの更新を終える。
  if(m_inputSystem.IsKeyTriggered(VK_F2)){
    m_sceneManager.RequestSceneChange<TitleScene>();
    return;
  }

  // Tabが押されたフレームで、マウス操作を切り替える。解除中は、カーソルが使え、カメラは動かない。
  if(m_inputSystem.IsKeyTriggered(VK_TAB)){
    m_inputSystem.SetMouseCaptureEnabled(!m_inputSystem.IsMouseCaptureEnabled());
  }

  // Hが押されたフレームで、深度マップの表示を切り替える。
  if(m_inputSystem.IsKeyTriggered(ns_DEPTH_VIEW_KEY)){
    m_isDepthMapVisible = !m_isDepthMapVisible;
  }

  // 前フレームまでにImGuiで編集された調整値を、光・カメラ・深度パスへ反映する。
  ApplyDebugSettings();

  // Capture中だけ、FreeCameraが向きと位置を更新する。
  m_freeCamera.Update(m_inputSystem,deltaTime);
}

// 調整ウィンドウの表示と、深度パス・本描画・深度マップの表示を、この順に行う。
void ShadowDioramaScene::Draw()
{
  // 調整ウィンドウを表示する。値の変更は、次のフレームのUpdateで反映する。
  ShadowDioramaDebugUi::Draw(m_debugSettings,m_freeCamera.GetPosition(),m_inputSystem.IsMouseCaptureEnabled());

  // Contextがない、または描画領域が0なら、モデルは描かない。
  ID3D11DeviceContext* context = m_graphicsSystem.GetContext();
  const unsigned int render_width = m_graphicsSystem.GetRenderWidth();
  const unsigned int render_height = m_graphicsSystem.GetRenderHeight();
  if(context == nullptr || !m_pipeline.IsValid() || render_width == 0 || render_height == 0)return;

  // 光から見た深度を描いてから、通常の描画先へ、影付きで描く。
  RenderShadowDepth(*context);
  RenderLit(*context,static_cast<float>(render_width) / static_cast<float>(render_height));

  // 表示中なら、深度マップを、モデルの上へ重ねて描く。
  if(m_isDepthMapVisible){
    RenderDepthMapView(*context,render_width,render_height);
  }
}

// 所有するResourceを、生成の逆順に解放する。
void ShadowDioramaScene::Finalize()
{
  // 共有SystemのCapture・BGMは、遷移先が設定するため、変更しない。
  m_glow.Uninit();
  for(ShadowModel& model : m_staticModels){
    model.Uninit();
  }
  m_room.Uninit();
  m_depthViewer.Uninit();
  m_shadowPass.Uninit();
  m_shadowMap.Uninit();
  m_pipeline.Uninit();
}

//========= 生成の補助関数=========
// Pipeline・シャドウマップ・深度パス・深度表示を生成する。
bool ShadowDioramaScene::CreateShadowResources(ID3D11Device& device)
{
  // 最初に失敗した時点で、falseを返す。深度パスのCullは、調整値の既定（背面）で作る。
  m_isFrontFaceCullApplied = m_debugSettings.isFrontFaceCull;
  return m_pipeline.Initialize(&device) && m_shadowMap.Initialize(device,ns_SHADOW_MAP_RESOLUTION)
    && m_shadowPass.Initialize(device,GetDepthCullMode(m_isFrontFaceCullApplied)) && m_depthViewer.Initialize(&device);
}

// 部屋（床と4枚の壁）と、光の演出を生成する。
bool ShadowDioramaScene::CreateModels(ID3D11Device& device)
{
  // 光の演出は、飾りのため、生成に失敗しても続ける（失敗のログは、生成が記録する）。部屋は、板のBufferを生成できなければ失敗。画像が読めなかった場合は、色だけで描く。
  static_cast<void>(m_glow.Initialize(&device));
  return m_room.Initialize(&device,MakeRoomParams());
}

// 6つの静的モデルを、読み込む。
void ShadowDioramaScene::LoadStaticModels(ID3D11Device& device)
{
  const StaticModelLoader loader{};

  // モデルごとに、読込とBufferの生成を行う。失敗の理由は、各処理がログへ記録し、失敗したモデルは、未初期化のまま残す。
  for(std::size_t index = 0; index < ns_STATIC_MODEL_COUNT; ++index){
    STATIC_MODEL_DATA data{};
    if(!loader.Load(ns_STATIC_MODEL_PATHS[index],data))continue;

    static_cast<void>(m_staticModels[index].Initialize(&device,data));
  }
}

// 静的モデルの変換行列を、配置の表から求め、光を、デスクライトの頭へ移す。
void ShadowDioramaScene::PlaceStaticModels()
{
  // 机の天板の高さ・幅・奥行きを、机の境界の箱と、机の倍率から求める。机を読み込めなかった場合は、既定の値を使う。
  const ShadowModel& desk = m_staticModels[ns_MODEL_DESK];
  const float desk_scale = ns_PLACEMENTS[0].scale;
  const float desk_top = desk.IsValid() ? desk.GetBoundsMax().y * desk_scale : ns_FALLBACK_DESK_TOP;
  const float desk_width = desk.IsValid() ? (desk.GetBoundsMax().x - desk.GetBoundsMin().x) * desk_scale : ns_FALLBACK_DESK_WIDTH;
  const float desk_depth = desk.IsValid() ? (desk.GetBoundsMax().z - desk.GetBoundsMin().z) * desk_scale : ns_FALLBACK_DESK_DEPTH;

  // 机の中心は、背面が奥の壁へ付く位置にする。天板の範囲は、机の中心から、縁の余白だけ内側にした範囲。
  const XMFLOAT2 desk_center{ns_DESK_CENTER_X,ns_BACK_WALL_Z - desk_depth * 0.5f};
  const XMFLOAT2 top_minimum{desk_center.x - desk_width * 0.5f + ns_DESK_EDGE_MARGIN,desk_center.y - desk_depth * 0.5f + ns_DESK_EDGE_MARGIN};
  const XMFLOAT2 top_maximum{desk_center.x + desk_width * 0.5f - ns_DESK_EDGE_MARGIN,desk_center.y + desk_depth * 0.5f - ns_DESK_EDGE_MARGIN};

  // 表の順に、読み込めたモデルだけ、変換行列を求める。机の上に置くモデルは、天板の高さへ置き、接地面を天板の内側へ寄せる。それ以外は、床へ置く。
  for(std::size_t index = 0; index < ns_PLACEMENT_COUNT; ++index){
    const STATIC_MODEL_PLACEMENT& placement = ns_PLACEMENTS[index];
    const ShadowModel& model = m_staticModels[placement.modelIndex];
    if(!model.IsValid())continue;

    XMMATRIX world = MakePlacementWorld(model,placement,desk_center,placement.isOnDesk ? desk_top : 0.0f);
    if(placement.isOnDesk){
      const XMFLOAT2 shift = model.CalculateFootprintShift(world,top_minimum,top_maximum);
      world = world * XMMatrixTranslation(shift.x,0.0f,shift.y);
    }
    XMStoreFloat4x4(&m_placementWorlds[index],world);
  }

  // 光を、デスクライトの頭から、天板の上の目標へ向ける。
  AimDeskLight(XMFLOAT3{desk_center.x + ns_LIGHT_TARGET_OFFSET.x,desk_top,desk_center.y + ns_LIGHT_TARGET_OFFSET.y});
}

// 光を、デスクライトの頭へ移し、目標へ向ける。
void ShadowDioramaScene::AimDeskLight(const XMFLOAT3& target)
{
  const ShadowModel& lamp = m_staticModels[ns_MODEL_LIGHT];
  if(!lamp.IsValid())return;

  // 頭の位置を、最も高い頂点から、モデルの高さの一定の割合だけ下げた位置にして、ワールドへ変換する。
  const XMFLOAT3& top = lamp.GetTopPoint();
  const float height = lamp.GetBoundsMax().y - lamp.GetBoundsMin().y;
  const XMVECTOR head_local = XMVectorSet(top.x,top.y - height * ns_LAMP_HEAD_DROP_RATIO,top.z,1.0f);
  XMFLOAT3 head{};
  XMStoreFloat3(&head,XMVector3TransformCoord(head_local,XMLoadFloat4x4(&m_placementWorlds[ns_PLACEMENT_LIGHT])));

  // 調整値の光の位置と向きを置き換え、光へ反映する。位置は、ログへ出して、確認できるようにする。
  SHADOW_LIGHT_SETTINGS& light_settings = m_debugSettings.light;
  light_settings.position = head;
  light_settings.direction = XMFLOAT3{target.x - head.x,target.y - head.y,target.z - head.z};
  ApplyDebugSettings();
  Logger::Write(e_LogLevel::e_INFO,e_LogCategory::e_GRAPHICS,
                L"光を、デスクライトの頭へ移しました: " + std::to_wstring(head.x) + L", " + std::to_wstring(head.y) + L", " + std::to_wstring(head.z));
}

// 調整値の初期値と、カメラの初期値を設定する。
void ShadowDioramaScene::SetupLightAndCamera()
{
  // Spot光の位置・向き・円錐・射程・色・強さを、調整値へ入れる。位置と向きは、仮の値で、ライトを置けた時は、PlaceStaticModelsが置き換える。範囲外の値は、ShadowLightが補正する。
  SHADOW_LIGHT_SETTINGS& light_settings = m_debugSettings.light;
  light_settings.position = ns_LIGHT_POSITION;
  light_settings.direction = ns_LIGHT_DIRECTION;
  light_settings.innerConeDegrees = ns_LIGHT_INNER_CONE_DEGREES;
  light_settings.outerConeDegrees = ns_LIGHT_OUTER_CONE_DEGREES;
  light_settings.range = ns_LIGHT_RANGE;
  light_settings.color = ns_LIGHT_COLOR;
  light_settings.intensity = ns_LIGHT_INTENSITY;
  m_debugSettings.depthBias = ns_DEFAULT_DEPTH_BIAS;

  // カメラは、机の手前から、机の上を見る。調整値を、光とカメラへ反映する。
  m_freeCamera.SetPosition(ns_CAMERA_POSITION);
  m_freeCamera.SetRotation(0.0f,ns_CAMERA_PITCH_RADIANS);
  ApplyDebugSettings();
}

//========= 更新の補助関数=========
// 調整値を、光・FreeCamera・深度パスのCullへ反映する。
void ShadowDioramaScene::ApplyDebugSettings()
{
  // 光の設定と、カメラの移動速度を反映する。
  m_light.SetSettings(m_debugSettings.light);
  m_freeCamera.SetMoveSpeed(m_debugSettings.cameraMoveSpeed);

  // 前面Cullの設定が、適用済みと同じなら、深度パスは作り直さない。
  if(m_debugSettings.isFrontFaceCull == m_isFrontFaceCullApplied)return;

  // 深度パスを、新しいCullで作り直す。失敗時は、ログに残り、深度パスを開始できなくなる。同じ失敗の繰り返しを避けるため、適用済みの値は更新する。
  m_isFrontFaceCullApplied = m_debugSettings.isFrontFaceCull;
  ID3D11Device* device = m_graphicsSystem.GetDevice();
  if(device != nullptr && !m_shadowPass.Initialize(*device,GetDepthCullMode(m_isFrontFaceCullApplied))){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_GRAPHICS,L"ShadowDioramaSceneの深度パスの作り直しに失敗しました。");
  }
}

//========= 描画の補助関数=========
// 光から見た深度を、シャドウマップへ描く。
void ShadowDioramaScene::RenderShadowDepth(ID3D11DeviceContext& context)
{
  // 深度パスを開始できなければ、描かない。開始時に、描画先・Viewport・Stateを保存し、深度をClearする。
  if(!m_shadowPass.Begin(context,m_shadowMap))return;

  // 光のView・Projectionを使って、全モデルを描く。描き終えたら、保存した描画先とStateへ戻す。
  const CAMERA_MATRICES light_camera{m_light.GetViewMatrix(),m_light.GetProjectionMatrix()};
  m_pipeline.BeginDepthPass(context,light_camera);
  DrawModels(context);
  m_shadowPass.End(context);
}

// 通常の描画先へ、影付きで描く。
void ShadowDioramaScene::RenderLit(ID3D11DeviceContext& context,float aspectRatio)
{
  // 深度パスで変わったStateを戻すため、不透明の設定へ、改めて切り替える。
  m_graphicsSystem.SetRenderPass(e_RenderPass::e_OPAQUE);

  // 視点のView・Projectionを作る。
  const CAMERA_MATRICES camera{m_freeCamera.GetViewMatrix(),
    XMMatrixPerspectiveFovLH(XMConvertToRadians(ns_FIELD_OF_VIEW_DEGREES),aspectRatio,ns_NEAR_PLANE,ns_FAR_PLANE)};

  // 光0の定数と環境光を入れる。PCFの間隔は、シャドウマップの1画素の大きさへ、調整値の倍率を掛ける。光の数は1。
  SHADOW_SCENE_CONSTANTS scene{};
  scene.lights[0] = m_light.MakeConstants(m_debugSettings.depthBias,m_shadowMap.GetTexelSize() * m_debugSettings.pcfSpread,m_debugSettings.isShadowEnabled);
  scene.ambientColor = m_debugSettings.ambientColor;
  scene.lightCount = 1;

  // 影付きの描画の設定をして、光0のシャドウマップと比較Samplerを接続する。光1・2は、使わない。
  const std::array<ID3D11ShaderResourceView*,SHADOW_LIGHT::ns_MAX_LIGHT_COUNT> shadow_views{m_shadowMap.GetShaderResourceView()};
  m_pipeline.BeginLitPass(context,camera,scene);
  m_pipeline.BindShadowMaps(context,shadow_views);
  m_shadowPass.BindComparisonSampler(context);

  // 全モデルを描いた後に、電球を描く。続けて、半透明の設定へ切り替えて、光の筋を、最後に描く（光の筋は、シャドウマップを読むため、SRVの解除の前に描く）。
  DrawModels(context);
  m_glow.DrawBulb(context,m_pipeline,m_light.GetSettings());
  m_graphicsSystem.SetRenderPass(e_RenderPass::e_TRANSPARENT);
  m_glow.DrawBeam(context,m_pipeline,m_light.GetSettings());

  // シャドウマップのSRVを解除する。次の深度パスで、同じTextureを書き込めるようにする。
  ShadowPass::UnbindShadowMaps(context);
}

// シャドウマップを、描画領域の右下へ、濃淡の画像として描く。
void ShadowDioramaScene::RenderDepthMapView(ID3D11DeviceContext& context,unsigned int renderWidth,unsigned int renderHeight)
{
  // 深度の比較・書込をしない、画面UIの設定へ切り替える。
  m_graphicsSystem.SetRenderPass(e_RenderPass::e_SCREEN_UI);

  // 描画領域の右下へ、余白を空けて置く。距離の範囲は、補正済みの光の近方Clip距離と射程を使う（Projectionの遠方Clipと同じ値）。
  const SHADOW_LIGHT_SETTINGS& light_settings = m_light.GetSettings();
  DEPTH_VIEW_PARAMS params{};
  params.size = ns_DEPTH_VIEW_SIZE;
  params.left = static_cast<float>(renderWidth) - ns_DEPTH_VIEW_SIZE - ns_DEPTH_VIEW_MARGIN;
  params.top = static_cast<float>(renderHeight) - ns_DEPTH_VIEW_SIZE - ns_DEPTH_VIEW_MARGIN;
  params.nearPlane = light_settings.nearPlane;
  params.farPlane = light_settings.range;
  m_depthViewer.Draw(context,m_shadowMap.GetShaderResourceView(),params);
}

// 部屋と、配置した静的モデルを、それぞれの位置・色で描く。
void ShadowDioramaScene::DrawModels(ID3D11DeviceContext& context) const
{
  // 床と4枚の壁を描く。
  m_room.Draw(context,m_pipeline);

  // 配置の表の順に、静的モデルを描く。読込に失敗したモデルは、描かない。色は、モデルの材質のまま。
  for(std::size_t index = 0; index < ns_PLACEMENT_COUNT; ++index){
    const ShadowModel& model = m_staticModels[ns_PLACEMENTS[index].modelIndex];
    if(!model.IsValid())continue;

    model.Draw(context,m_pipeline,MakeDrawParams(XMLoadFloat4x4(&m_placementWorlds[index]),ns_STATIC_MODEL_COLOR));
  }
}