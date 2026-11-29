#include "../H/ShadowDioramaScene.h"

// 影のジオラマの最小デモの、Resource生成・静的モデルの読込と配置・調整値の適用・更新・深度パス・本描画・深度マップの表示・終了を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::maxで、モデルの最大の辺を求める。
#include <array> // 光ごとのシャドウマップのSRVを、固定長の配列で渡す。

//========= Windows インクルード=========
#include <windows.h> // VK_F2・VK_TAB・'H'の仮想キーコードを使用する。

//========= Framework インクルード=========
#include "Framework/3D/H/PrimitiveMeshFactory.h"
#include "Framework/3D/H/StaticModelLoader.h"
#include "Framework/DirectX/H/GraphicsSystem.h"
#include "Framework/Etc/H/Logger.h"
#include "Framework/Input/H/InputSystem.h"

//========= Scene インクルード=========
#include "Scene/Common/Core/H/SceneManager.h"
#include "Scene/TitleScene/H/TitleScene.h"

// 場面の寸法・色・光・カメラの値と、描画パラメーターの組立てをまとめる。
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
  // 光の位置。床の斜め上から、中央を照らす。
  const XMFLOAT3 ns_LIGHT_POSITION{3.0f,5.0f,-2.0f};
  // 光が進む向き。原点を向く。正規化は、ShadowLightが行う。
  const XMFLOAT3 ns_LIGHT_DIRECTION{-3.0f,-5.0f,2.0f};
  // 円錐の内側と外側の半角。単位は度。
  constexpr float ns_LIGHT_INNER_CONE_DEGREES = 25.0f;
  constexpr float ns_LIGHT_OUTER_CONE_DEGREES = 42.0f;
  // 光の射程。単位はワールド距離。
  constexpr float ns_LIGHT_RANGE = 25.0f;
  // 光の色と強さ。暖色の光。
  const XMFLOAT3 ns_LIGHT_COLOR{1.0f,0.85f,0.65f};
  constexpr float ns_LIGHT_INTENSITY = 1.5f;

  //========= カメラの設定=========
  // カメラの初期位置。床の手前の上から、中央を見る。
  const XMFLOAT3 ns_CAMERA_POSITION{0.0f,3.5f,-8.0f};
  // カメラの初期のPitch。単位はラジアン。負で、下向き。
  constexpr float ns_CAMERA_PITCH_RADIANS = -0.3f;
  // 垂直視野角。単位は度。
  constexpr float ns_FIELD_OF_VIEW_DEGREES = 60.0f;
  // 近・遠のClip距離。単位はワールド距離。
  constexpr float ns_NEAR_PLANE = 0.1f;
  constexpr float ns_FAR_PLANE = 100.0f;

  //========= プリミティブの寸法=========
  // 床の板の、X方向とZ方向の長さ。
  const XMFLOAT2 ns_FLOOR_SIZE{12.0f,12.0f};
  // 床のUVの繰り返し回数。画像は使わないが、板の標準値として、1にする。
  const XMFLOAT2 ns_FLOOR_UV_REPEAT{1.0f,1.0f};
  // 中央の箱の、各辺の長さ。
  const XMFLOAT3 ns_CUBE_SIZE{1.0f,1.0f,1.0f};
  // 柱の各辺の長さ。細長い。
  const XMFLOAT3 ns_PILLAR_SIZE{0.6f,1.8f,0.6f};
  // 円柱の半径・高さ・円周の分割数。
  constexpr float ns_CYLINDER_RADIUS = 0.4f;
  constexpr float ns_CYLINDER_HEIGHT = 1.2f;
  constexpr unsigned int ns_CYLINDER_SEGMENT_COUNT = 32;

  //========= プリミティブの配置・色=========
  // 中央の箱の位置と、Y軸の回転角（ラジアン）。斜めに置いて、影の形を分かりやすくする。
  const XMFLOAT3 ns_CUBE_POSITION{0.0f,0.5f,0.0f};
  constexpr float ns_CUBE_YAW_RADIANS = 0.6f;
  // 柱の位置。底面が床に接する高さ。
  const XMFLOAT3 ns_PILLAR_POSITION{-2.0f,0.9f,1.0f};
  // 円柱の位置。底面が床に接する高さ。
  const XMFLOAT3 ns_CYLINDER_POSITION{1.8f,0.6f,1.2f};
  // 各モデルの色。
  const XMFLOAT4 ns_FLOOR_COLOR{0.6f,0.6f,0.6f,1.0f};
  const XMFLOAT4 ns_CUBE_COLOR{0.8f,0.3f,0.2f,1.0f};
  const XMFLOAT4 ns_PILLAR_COLOR{0.3f,0.5f,0.8f,1.0f};
  const XMFLOAT4 ns_CYLINDER_COLOR{0.4f,0.75f,0.4f,1.0f};

  //========= 静的モデルの設定=========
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
  // 並べた時の、各モデルの最大の辺の長さ。縮尺の違いを問わず、同じ大きさに見えるよう揃える。実際の大きさは、読込のログで確認する。
  constexpr float ns_LINEUP_MODEL_SIZE = 1.5f;
  // 並べた時の、モデルの中心どうしの間隔。
  constexpr float ns_LINEUP_SPACING = 1.8f;
  // 並べた列の、Z座標。床の手前側。
  constexpr float ns_LINEUP_Z = -2.5f;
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

  // 静的モデルを、最大の辺を揃え、底面を床に合わせて、横一列の指定の位置へ置く変換行列を作る。
  // model: 境界の箱を持つモデル。
  // index: 並べる順番。0〜ns_STATIC_MODEL_COUNT-1。列の中央が、X=0になる。
  XMMATRIX MakeLineupWorld(const ShadowModel& model,std::size_t index)
  {
    // 境界の箱の大きさから、最大の辺が、揃えた長さになる倍率を求める。大きさが0なら、倍率は1。
    const XMFLOAT3& minimum = model.GetBoundsMin();
    const XMFLOAT3& maximum = model.GetBoundsMax();
    const float largest_side = std::max({maximum.x - minimum.x,maximum.y - minimum.y,maximum.z - minimum.z});
    const float scale = largest_side > 0.0f ? ns_LINEUP_MODEL_SIZE / largest_side : 1.0f;

    // 底面（最小Y）を床に合わせ、XとZの中心を、並べる位置へ置く。行ベクトルの順で、拡大の後に移動する。
    const float center_x = (minimum.x + maximum.x) * 0.5f;
    const float center_z = (minimum.z + maximum.z) * 0.5f;
    const float lineup_x = (static_cast<float>(index) - static_cast<float>(ShadowDioramaScene::ns_STATIC_MODEL_COUNT - 1) * 0.5f) * ns_LINEUP_SPACING;
    return XMMatrixScaling(scale,scale,scale) * XMMatrixTranslation(lineup_x - center_x * scale,-minimum.y * scale,ns_LINEUP_Z - center_z * scale);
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

// 影のResourceとモデルを生成し、調整値・光・カメラ・マウスキャプチャを設定する。
bool ShadowDioramaScene::Init()
{
  // Deviceがなければ、Resourceを生成できない。
  ID3D11Device* device = m_graphicsSystem.GetDevice();
  if(device == nullptr){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_GRAPHICS,L"ShadowDioramaSceneの初期化に失敗しました。Deviceがありません。");
    return false;
  }

  // 影のResourceとプリミティブを生成する。失敗した対象のログは、各生成が記録する。部分Resourceを解放して、管理側へ失敗を返す。
  if(!CreateShadowResources(*device) || !CreateModels(*device)){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_GRAPHICS,L"ShadowDioramaSceneの初期化に失敗しました。");
    Finalize();
    return false;
  }

  // 静的モデルを読み込む。失敗したモデルは、描かないだけで、Sceneは続ける。
  LoadStaticModels(*device);

  // 調整値・光・カメラの初期値を設定し、マウス操作を有効にする。解除は、遷移先のSceneが行う。
  SetupLightAndCamera();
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
  for(ShadowModel& model : m_staticModels){
    model.Uninit();
  }
  m_cylinder.Uninit();
  m_pillar.Uninit();
  m_cube.Uninit();
  m_floor.Uninit();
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

// 床・箱2個・円柱を生成する。
bool ShadowDioramaScene::CreateModels(ID3D11Device& device)
{
  // 4つのモデルを、メッシュの生成と同時に作る。最初に失敗した時点で、falseを返す。空のメッシュは、Renderer側が失敗として扱う。
  return m_floor.Initialize(&device,PrimitiveMeshFactory::CreatePlane(ns_FLOOR_SIZE,ns_FLOOR_UV_REPEAT))
    && m_cube.Initialize(&device,PrimitiveMeshFactory::CreateBox(ns_CUBE_SIZE))
    && m_pillar.Initialize(&device,PrimitiveMeshFactory::CreateBox(ns_PILLAR_SIZE))
    && m_cylinder.Initialize(&device,PrimitiveMeshFactory::CreateCylinder(ns_CYLINDER_RADIUS,ns_CYLINDER_HEIGHT,ns_CYLINDER_SEGMENT_COUNT));
}

// 6つの静的モデルを、読み込み、並べる配置を求める。
void ShadowDioramaScene::LoadStaticModels(ID3D11Device& device)
{
  const StaticModelLoader loader{};

  // モデルごとに、読込とBufferの生成を行い、成功したモデルだけ、並べる配置を求める。失敗の理由は、各処理がログへ記録する。
  for(std::size_t index = 0; index < ns_STATIC_MODEL_COUNT; ++index){
    STATIC_MODEL_DATA data{};
    if(!loader.Load(ns_STATIC_MODEL_PATHS[index],data) || !m_staticModels[index].Initialize(&device,data))continue;

    XMStoreFloat4x4(&m_staticModelWorlds[index],MakeLineupWorld(m_staticModels[index],index));
  }
}

// 調整値の初期値と、カメラの初期値を設定する。
void ShadowDioramaScene::SetupLightAndCamera()
{
  // Spot光の位置・向き・円錐・射程・色・強さを、調整値へ入れる。範囲外の値は、ShadowLightが補正する。
  SHADOW_LIGHT_SETTINGS& light_settings = m_debugSettings.light;
  light_settings.position = ns_LIGHT_POSITION;
  light_settings.direction = ns_LIGHT_DIRECTION;
  light_settings.innerConeDegrees = ns_LIGHT_INNER_CONE_DEGREES;
  light_settings.outerConeDegrees = ns_LIGHT_OUTER_CONE_DEGREES;
  light_settings.range = ns_LIGHT_RANGE;
  light_settings.color = ns_LIGHT_COLOR;
  light_settings.intensity = ns_LIGHT_INTENSITY;
  m_debugSettings.depthBias = ns_DEFAULT_DEPTH_BIAS;

  // カメラは、床の手前の上から、中央を見る。調整値を、光とカメラへ反映する。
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

  // 全モデルを描いてから、シャドウマップのSRVを解除する。次の深度パスで、同じTextureを書き込めるようにする。
  DrawModels(context);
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

// 床・箱・円柱と、読み込んだ静的モデルを、それぞれの位置・色で描く。
void ShadowDioramaScene::DrawModels(ID3D11DeviceContext& context) const
{
  // 床は、原点に置く。
  m_floor.Draw(context,m_pipeline,MakeDrawParams(XMMatrixIdentity(),ns_FLOOR_COLOR));

  // 中央の箱は、Y軸を回して、斜めに置く。行ベクトルの順で、回転の後に移動する。
  const XMMATRIX cube_world = XMMatrixRotationRollPitchYaw(0.0f,ns_CUBE_YAW_RADIANS,0.0f)
    * XMMatrixTranslation(ns_CUBE_POSITION.x,ns_CUBE_POSITION.y,ns_CUBE_POSITION.z);
  m_cube.Draw(context,m_pipeline,MakeDrawParams(cube_world,ns_CUBE_COLOR));

  // 柱と円柱は、回転なしで、位置だけ指定する。
  m_pillar.Draw(context,m_pipeline,MakeDrawParams(XMMatrixTranslation(ns_PILLAR_POSITION.x,ns_PILLAR_POSITION.y,ns_PILLAR_POSITION.z),ns_PILLAR_COLOR));
  m_cylinder.Draw(context,m_pipeline,MakeDrawParams(XMMatrixTranslation(ns_CYLINDER_POSITION.x,ns_CYLINDER_POSITION.y,ns_CYLINDER_POSITION.z),ns_CYLINDER_COLOR));

  // 読み込んだ静的モデルを、並べた位置へ描く。読込に失敗したモデルは、描かない。色は、モデルの材質のまま。
  for(std::size_t index = 0; index < ns_STATIC_MODEL_COUNT; ++index){
    if(!m_staticModels[index].IsValid())continue;

    m_staticModels[index].Draw(context,m_pipeline,MakeDrawParams(XMLoadFloat4x4(&m_staticModelWorlds[index]),ns_STATIC_MODEL_COLOR));
  }
}