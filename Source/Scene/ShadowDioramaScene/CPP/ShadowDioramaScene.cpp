#include "../H/ShadowDioramaScene.h"

// 影のジオラマの最小デモの、Resource生成・静的モデルの読込と配置・光の動き・調整値の適用・更新・光ごとの深度パス・本描画・光の演出・深度マップの表示・終了を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::clampで、光の動きの値を範囲内へ収める。
#include <array> // 光ごとのシャドウマップのSRVを、固定長の配列で渡す。
#include <cmath> // std::sin・std::fmod・std::floorで、光の動きを求める。
#include <string> // 光の位置を、ログの文字列へ変換する。

//========= Windows インクルード=========
#include <windows.h> // VK_F2・VK_TAB・'H'・'L'・'M'の仮想キーコードを使用する。

//========= Framework インクルード=========
#include "Framework/3D/H/StaticModelLoader.h"
#include "Framework/DirectX/H/GraphicsSystem.h"
#include "Framework/Etc/H/Logger.h"
#include "Framework/Input/H/InputSystem.h"

//========= Scene インクルード=========
#include "Scene/Common/Core/H/SceneManager.h"
#include "Scene/TitleScene/H/TitleScene.h"

// 場面の寸法・色・光・カメラ・光の動きの値と、描画パラメーターの組立てをまとめる。
namespace
{
  //========= 影の設定=========
  // 光0（デスクライト）と、光1・2（モニター）の、シャドウマップの解像度。pixel単位。デスクライトは、広い範囲を照らすため、高くする。
  constexpr unsigned int ns_SHADOW_MAP_RESOLUTION = 2048;
  constexpr unsigned int ns_MONITOR_SHADOW_MAP_RESOLUTION = 1024;
  // 調整値の、影の判定のバイアスの初期値。ImGuiで調整して、確定する。
  constexpr float ns_DEFAULT_DEPTH_BIAS = 0.0005f;
  // 環境光の色。暗い青。影の中にも加わる、全体の明るさ。
  const XMFLOAT3 ns_AMBIENT_COLOR{0.025f,0.035f,0.08f};

  //========= キー操作の設定=========
  // 深度マップの表示、デスクライトのON/OFF、モニターのON/OFFを切り替えるキー。
  constexpr unsigned char ns_DEPTH_VIEW_KEY = 'H';
  constexpr unsigned char ns_LAMP_TOGGLE_KEY = 'L';
  constexpr unsigned char ns_MONITOR_TOGGLE_KEY = 'M';

  //========= 深度マップ表示の設定=========
  // 深度マップを表示する正方形の1辺の長さ。単位はpixel。
  constexpr float ns_DEPTH_VIEW_SIZE = 256.0f;
  // 深度マップの表示と、描画領域の端との余白。単位はpixel。
  constexpr float ns_DEPTH_VIEW_MARGIN = 16.0f;

  //========= 光0の設定=========
  // 光0の仮の位置と向き。ライトのモデルを読み込めなかった時だけ使う。部屋の中の、机の手前の斜め上から、机の上の中央を向く。正規化は、ShadowLightが行う。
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

  //========= 光の動きの設定=========
  // デスクライトの首振り。光の向きを、鉛直軸（Y軸）の回りに、振る。振れ幅（ラジアン）と、速さ（ラジアン毎秒）。
  constexpr float ns_LAMP_SWING_AMPLITUDE = 0.2f;
  constexpr float ns_LAMP_SWING_SPEED = 0.9f;
  // デスクライトの明滅。ゆっくり変わる2つの波の積が、しきい値を超えた時に、明るさが下がる。下がる深さ（0〜1）と、下がっている間の細かい震えの速さ（ラジアン毎秒）。
  constexpr float ns_LAMP_FLICKER_DEPTH = 0.6f;
  constexpr float ns_LAMP_FLICKER_THRESHOLD = 0.5f;
  constexpr float ns_LAMP_FLICKER_JITTER_SPEED = 60.0f;
  // モニターの画面と光の色の、見本（青・赤・緑）。この順に、ゆっくり変わる。
  constexpr std::size_t ns_SCREEN_COLOR_COUNT = 3;
  const XMFLOAT3 ns_SCREEN_COLORS[ns_SCREEN_COLOR_COUNT]{XMFLOAT3{0.45f,0.65f,0.95f},XMFLOAT3{0.95f,0.35f,0.30f},XMFLOAT3{0.35f,0.90f,0.50f}};
  // 色が1周する時間（秒）。色ごとに、この時間の3分の1。
  constexpr float ns_SCREEN_COLOR_PERIOD = 18.0f;
  // 1つの色の時間のうち、色を保つ割合。残りの時間で、次の色へ変わる。
  constexpr float ns_SCREEN_COLOR_HOLD_RATIO = 0.6f;
  // 2枚目のモニターの色の変化を、1枚目より遅らせる時間（秒）。
  constexpr float ns_SCREEN_COLOR_OFFSET = 4.0f;
  // モニターの光の明滅の、深さ（強さに対する割合）と、速さ（ラジアン毎秒）。
  constexpr float ns_MONITOR_PULSE_DEPTH = 0.12f;
  constexpr float ns_MONITOR_PULSE_SPEED = 5.0f;
  // 配置の順（机・モニター2つ・…）の中の、最初のモニターの番号と、モニターの数。ShadowDioramaLayoutの置く順と同じ。
  constexpr std::size_t ns_FIRST_MONITOR_PLACEMENT = 1;
  constexpr std::size_t ns_MONITOR_COUNT = 2;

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
  // 部屋の幅・高さ・奥行き。単位はワールド距離。原点が、床の中心。高さは、天井を作らない前提で、机の約5倍の高い壁にする。奥行きの半分が、奥の壁のZ座標で、ShadowDioramaLayoutの机の位置と合わせる。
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
  // 静的モデルへ掛ける乗算色。白で、モデルの材質の色のまま描く。
  const XMFLOAT4 ns_STATIC_MODEL_COLOR{1.0f,1.0f,1.0f,1.0f};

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

  // デスクライトの明るさ（0〜1）を、経過時間から求める。普段は1で、ときどき、速い震えを伴って、下がる。
  // seconds: Sceneの経過時間。単位は秒。
  float CalculateLampBrightness(float seconds)
  {
    // ゆっくり変わる2つの波の積が、しきい値を超えた分だけ、下がる量を決める（滑らかに増え、自乗で立ち上がる）。
    const float slow_wave = std::sin(seconds * 0.7f) * std::sin(seconds * 1.9f + 0.6f);
    const float dip = std::clamp((slow_wave - ns_LAMP_FLICKER_THRESHOLD) / (1.0f - ns_LAMP_FLICKER_THRESHOLD),0.0f,1.0f);

    // 下がっている間は、細かく震わせる。
    const float jitter = 0.6f + 0.4f * std::sin(seconds * ns_LAMP_FLICKER_JITTER_SPEED);
    return 1.0f - ns_LAMP_FLICKER_DEPTH * dip * dip * jitter;
  }

  // モニターの画面と光の色を、経過時間から求める。青→赤→緑の順に、1つの色を保ってから、次の色へ滑らかに変わる。
  // seconds: 色の変化の経過時間。単位は秒。
  XMFLOAT3 CalculateScreenColor(float seconds)
  {
    // 1周を色の数で分けた位置から、今の色と次の色と、その間の割合を求める。割合は、保つ時間の後だけ増える。
    const float position = std::fmod(seconds / ns_SCREEN_COLOR_PERIOD,1.0f) * static_cast<float>(ns_SCREEN_COLOR_COUNT);
    const std::size_t from = static_cast<std::size_t>(position) % ns_SCREEN_COLOR_COUNT;
    const std::size_t to = (from + 1) % ns_SCREEN_COLOR_COUNT;
    const float ratio = std::clamp((position - std::floor(position) - ns_SCREEN_COLOR_HOLD_RATIO) / (1.0f - ns_SCREEN_COLOR_HOLD_RATIO),0.0f,1.0f);

    // 割合を、滑らかにして、2色の間を補間する。
    XMFLOAT3 color{};
    XMStoreFloat3(&color,XMVectorLerp(XMLoadFloat3(&ns_SCREEN_COLORS[from]),XMLoadFloat3(&ns_SCREEN_COLORS[to]),ratio * ratio * (3.0f - 2.0f * ratio)));
    return color;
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

// 影のResourceと部屋を生成し、調整値を設定してから、静的モデルを配置し、光を移す。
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

  // 調整値・光0・カメラの初期値を設定してから、モデルを配置し、光の基準を、デスクライトの頭とモニターの画面へ置く。最後に、最初の光の設定を、光へ反映する。
  SetupLightAndCamera();
  PlaceStaticModels();
  AnimateLights();

  // マウス操作を有効にする。解除は、遷移先のSceneが行う。
  m_inputSystem.SetMouseCaptureEnabled(true);
  return true;
}

// 遷移・マウス操作と、表示・光のON/OFFの切替・光の動き・調整値の適用・カメラの更新を行う。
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

  // Hで深度マップの表示を、Lでデスクライトを、Mでモニターを、それぞれ切り替える。
  if(m_inputSystem.IsKeyTriggered(ns_DEPTH_VIEW_KEY)){
    m_isDepthMapVisible = !m_isDepthMapVisible;
  }
  if(m_inputSystem.IsKeyTriggered(ns_LAMP_TOGGLE_KEY)){
    m_isLampOn = !m_isLampOn;
  }
  if(m_inputSystem.IsKeyTriggered(ns_MONITOR_TOGGLE_KEY)){
    m_isMonitorOn = !m_isMonitorOn;
  }

  // 前フレームまでにImGuiで編集された調整値を反映し、時間を進めて、光を動かす。
  ApplyDebugSettings();
  m_elapsedSeconds += deltaTime;
  AnimateLights();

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

  // 光ごとに深度を描いてから、通常の描画先へ、影付きで描く。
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
  for(ShadowMap& shadow_map : m_shadowMaps){
    shadow_map.Uninit();
  }
  m_pipeline.Uninit();
}

//========= 生成の補助関数=========
// Pipeline・光ごとのシャドウマップ・深度パス・深度表示を生成する。
bool ShadowDioramaScene::CreateShadowResources(ID3D11Device& device)
{
  // 最初に失敗した時点で、falseを返す。深度パスのCullは、調整値の既定（背面）で作る。
  m_isFrontFaceCullApplied = m_debugSettings.isFrontFaceCull;
  if(!m_pipeline.Initialize(&device))return false;

  // 光0は高い解像度、光1・2（モニター）は低い解像度で、シャドウマップを作る。
  for(std::size_t light_index = 0; light_index < m_shadowMaps.size(); ++light_index){
    const unsigned int resolution = light_index == 0 ? ns_SHADOW_MAP_RESOLUTION : ns_MONITOR_SHADOW_MAP_RESOLUTION;
    if(!m_shadowMaps[light_index].Initialize(device,resolution))return false;
  }
  return m_shadowPass.Initialize(device,GetDepthCullMode(m_isFrontFaceCullApplied)) && m_depthViewer.Initialize(&device);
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
  for(std::size_t index = 0; index < ShadowDioramaLayout::ns_MODEL_COUNT; ++index){
    STATIC_MODEL_DATA data{};
    if(!loader.Load(ShadowDioramaLayout::GetModelPath(index),data))continue;

    static_cast<void>(m_staticModels[index].Initialize(&device,data));
  }
}

// 静的モデルの変換行列を求め、光の基準の設定を、デスクライトの頭と、モニターの画面へ置く。
void ShadowDioramaScene::PlaceStaticModels()
{
  // 変換行列を求める。デスクライトの光を向ける位置も、同時に求まる。
  XMFLOAT3 lamp_target{};
  ShadowDioramaLayout::CalculateWorlds(m_staticModels,m_placementWorlds,lamp_target);

  // 光0の基準を、デスクライトの頭へ移す。ライトを置けなければ、仮の位置のまま。位置は、ログへ出して、確認できるようにする。
  SHADOW_LIGHT_SETTINGS& lamp_light = m_debugSettings.light;
  if(ShadowDioramaLayout::CalculateLampLight(m_staticModels,m_placementWorlds,lamp_target,lamp_light)){
    Logger::Write(e_LogLevel::e_INFO,e_LogCategory::e_GRAPHICS,L"光0を、デスクライトの頭へ移しました: " + std::to_wstring(lamp_light.position.x)
                  + L", " + std::to_wstring(lamp_light.position.y) + L", " + std::to_wstring(lamp_light.position.z));
  }

  // モニターを置けた分だけ、光1・2の基準を、画面の位置へ置く。置けなかったモニターの光は、使わない（光の数を、詰める）。
  m_lightCount = 1;
  for(std::size_t monitor_number = 0; monitor_number < ns_MONITOR_COUNT; ++monitor_number){
    SHADOW_LIGHT_SETTINGS& monitor_light = m_monitorLightBases[m_lightCount - 1];
    if(!ShadowDioramaLayout::CalculateMonitorLight(m_staticModels,m_placementWorlds,monitor_number,monitor_light))continue;

    ++m_lightCount;
  }
}

// 調整値の初期値と、カメラの初期値を設定する。
void ShadowDioramaScene::SetupLightAndCamera()
{
  // 光0の位置・向き・円錐・射程・色・強さを、調整値へ入れる。位置と向きは、仮の値で、ライトを置けた時は、PlaceStaticModelsが置き換える。範囲外の値は、ShadowLightが補正する。
  SHADOW_LIGHT_SETTINGS& light_settings = m_debugSettings.light;
  light_settings.position = ns_LIGHT_POSITION;
  light_settings.direction = ns_LIGHT_DIRECTION;
  light_settings.innerConeDegrees = ns_LIGHT_INNER_CONE_DEGREES;
  light_settings.outerConeDegrees = ns_LIGHT_OUTER_CONE_DEGREES;
  light_settings.range = ns_LIGHT_RANGE;
  light_settings.color = ns_LIGHT_COLOR;
  light_settings.intensity = ns_LIGHT_INTENSITY;
  m_debugSettings.depthBias = ns_DEFAULT_DEPTH_BIAS;
  m_debugSettings.ambientColor = ns_AMBIENT_COLOR;

  // カメラは、机の手前から、机の上を見る。調整値を、カメラへ反映する。
  m_freeCamera.SetPosition(ns_CAMERA_POSITION);
  m_freeCamera.SetRotation(0.0f,ns_CAMERA_PITCH_RADIANS);
  ApplyDebugSettings();
}

//========= 更新の補助関数=========
// 調整値のうち、FreeCameraの移動速度と、深度パスのCullを反映する。
void ShadowDioramaScene::ApplyDebugSettings()
{
  // カメラの移動速度を反映する。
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

// 経過時間から、光ごとの今の設定を求めて、光へ反映する。
void ShadowDioramaScene::AnimateLights()
{
  // デスクライト: 調整値の設定を基準に、向きを鉛直軸の回りに振り、強さへ、明滅の明るさを掛ける。OFFなら、明るさ0。
  SHADOW_LIGHT_SETTINGS lamp = m_debugSettings.light;
  m_lampBrightness = m_isLampOn ? CalculateLampBrightness(m_elapsedSeconds) : 0.0f;
  const float swing = ns_LAMP_SWING_AMPLITUDE * std::sin(m_elapsedSeconds * ns_LAMP_SWING_SPEED);
  XMStoreFloat3(&lamp.direction,XMVector3TransformNormal(XMLoadFloat3(&lamp.direction),XMMatrixRotationY(swing)));
  lamp.intensity *= m_lampBrightness;
  m_lights[0].SetSettings(lamp);

  // モニター: 基準の設定に、画面の色（2枚目は、遅らせる）と、強さの明滅を加える。OFFなら、画面も光も黒（光の色が0）。
  for(unsigned int light_index = 1; light_index < m_lightCount; ++light_index){
    const std::size_t monitor_index = light_index - 1;
    const float monitor_seconds = m_elapsedSeconds + ns_SCREEN_COLOR_OFFSET * static_cast<float>(monitor_index);
    const XMFLOAT3 screen_color = m_isMonitorOn ? CalculateScreenColor(monitor_seconds) : XMFLOAT3{};

    SHADOW_LIGHT_SETTINGS monitor = m_monitorLightBases[monitor_index];
    monitor.color = screen_color;
    monitor.intensity *= 1.0f + ns_MONITOR_PULSE_DEPTH * std::sin(monitor_seconds * ns_MONITOR_PULSE_SPEED);
    m_lights[light_index].SetSettings(monitor);
    m_monitorScreenColors[monitor_index] = screen_color;
  }
}

//========= 描画の補助関数=========
// 光ごとに、光から見た深度を、その光のシャドウマップへ描く。
void ShadowDioramaScene::RenderShadowDepth(ID3D11DeviceContext& context)
{
  for(unsigned int light_index = 0; light_index < m_lightCount; ++light_index){
    // 深度パスを開始できなければ、この光は飛ばす。開始時に、描画先・Viewport・Stateを保存し、深度をClearする。
    if(!m_shadowPass.Begin(context,m_shadowMaps[light_index]))continue;

    // この光のView・Projectionを使って、全モデルを描く。描き終えたら、保存した描画先とStateへ戻す。
    const CAMERA_MATRICES light_camera{m_lights[light_index].GetViewMatrix(),m_lights[light_index].GetProjectionMatrix()};
    m_pipeline.BeginDepthPass(context,light_camera);
    DrawModels(context);
    m_shadowPass.End(context);
  }
}

// 通常の描画先へ、影付きで描く。
void ShadowDioramaScene::RenderLit(ID3D11DeviceContext& context,float aspectRatio)
{
  // 深度パスで変わったStateを戻すため、不透明の設定へ、改めて切り替える。
  m_graphicsSystem.SetRenderPass(e_RenderPass::e_OPAQUE);

  // 視点のView・Projectionを作る。
  const CAMERA_MATRICES camera{m_freeCamera.GetViewMatrix(),
    XMMatrixPerspectiveFovLH(XMConvertToRadians(ns_FIELD_OF_VIEW_DEGREES),aspectRatio,ns_NEAR_PLANE,ns_FAR_PLANE)};

  // 有効な光ごとに、定数と、シャドウマップのSRVを入れる。PCFの間隔は、その光のシャドウマップの1画素の大きさへ、調整値の倍率を掛ける。使わない光のSRVは、nullptrのまま。
  SHADOW_SCENE_CONSTANTS scene{};
  std::array<ID3D11ShaderResourceView*,SHADOW_LIGHT::ns_MAX_LIGHT_COUNT> shadow_views{};
  for(unsigned int light_index = 0; light_index < m_lightCount; ++light_index){
    scene.lights[light_index] = m_lights[light_index].MakeConstants(m_debugSettings.depthBias,
                                                                    m_shadowMaps[light_index].GetTexelSize() * m_debugSettings.pcfSpread,m_debugSettings.isShadowEnabled);
    shadow_views[light_index] = m_shadowMaps[light_index].GetShaderResourceView();
  }
  scene.ambientColor = m_debugSettings.ambientColor;
  scene.lightCount = m_lightCount;

  // 影付きの描画の設定をして、光ごとのシャドウマップと比較Samplerを接続する。
  m_pipeline.BeginLitPass(context,camera,scene);
  m_pipeline.BindShadowMaps(context,shadow_views);
  m_shadowPass.BindComparisonSampler(context);

  // 全モデルを描いた後に、デスクライトがONなら、電球を、今の明るさで描く。
  DrawModels(context);
  SHADOW_LIGHT_SETTINGS bulb_light = m_lights[0].GetSettings();
  bulb_light.color = XMFLOAT3{bulb_light.color.x * m_lampBrightness,bulb_light.color.y * m_lampBrightness,bulb_light.color.z * m_lampBrightness};
  if(m_isLampOn){
    m_glow.DrawBulb(context,m_pipeline,bulb_light);
  }

  // 半透明の設定へ切り替えて、光0の光の筋を、最後に描く（光の筋は、シャドウマップを読むため、SRVの解除の前に描く）。
  m_graphicsSystem.SetRenderPass(e_RenderPass::e_TRANSPARENT);
  if(m_isLampOn){
    m_glow.DrawBeam(context,m_pipeline,m_lights[0].GetSettings());
  }

  // シャドウマップのSRVを解除する。次の深度パスで、同じTextureを書き込めるようにする。
  ShadowPass::UnbindShadowMaps(context);
}

// 光0のシャドウマップを、描画領域の右下へ、濃淡の画像として描く。
void ShadowDioramaScene::RenderDepthMapView(ID3D11DeviceContext& context,unsigned int renderWidth,unsigned int renderHeight)
{
  // 深度の比較・書込をしない、画面UIの設定へ切り替える。
  m_graphicsSystem.SetRenderPass(e_RenderPass::e_SCREEN_UI);

  // 描画領域の右下へ、余白を空けて置く。距離の範囲は、補正済みの光0の近方Clip距離と射程を使う（Projectionの遠方Clipと同じ値）。
  const SHADOW_LIGHT_SETTINGS& light_settings = m_lights[0].GetSettings();
  DEPTH_VIEW_PARAMS params{};
  params.size = ns_DEPTH_VIEW_SIZE;
  params.left = static_cast<float>(renderWidth) - ns_DEPTH_VIEW_SIZE - ns_DEPTH_VIEW_MARGIN;
  params.top = static_cast<float>(renderHeight) - ns_DEPTH_VIEW_SIZE - ns_DEPTH_VIEW_MARGIN;
  params.nearPlane = light_settings.nearPlane;
  params.farPlane = light_settings.range;
  m_depthViewer.Draw(context,m_shadowMaps[0].GetShaderResourceView(),params);
}

// 部屋と、配置した静的モデルを、それぞれの位置・色で描く。
void ShadowDioramaScene::DrawModels(ID3D11DeviceContext& context) const
{
  // 床と4枚の壁を描く。
  m_room.Draw(context,m_pipeline);

  // 置く順に、静的モデルを描く。読込に失敗したモデルは、描かない。色は、モデルの材質のまま。
  for(std::size_t index = 0; index < ShadowDioramaLayout::ns_PLACEMENT_COUNT; ++index){
    const ShadowModel& model = m_staticModels[ShadowDioramaLayout::GetPlacementModelIndex(index)];
    if(!model.IsValid())continue;

    SHADOW_DRAW_PARAMS params{};
    params.worldMatrix = m_placementWorlds[index];
    params.color = ns_STATIC_MODEL_COLOR;

    // モニターは、画面の色を、今の色（OFFなら黒）へ置き換える。
    if(index >= ns_FIRST_MONITOR_PLACEMENT && index < ns_FIRST_MONITOR_PLACEMENT + ns_MONITOR_COUNT){
      params.emissiveColor = m_monitorScreenColors[index - ns_FIRST_MONITOR_PLACEMENT];
      params.emissiveStrength = 1.0f;
    }
    model.Draw(context,m_pipeline,params);
  }
}