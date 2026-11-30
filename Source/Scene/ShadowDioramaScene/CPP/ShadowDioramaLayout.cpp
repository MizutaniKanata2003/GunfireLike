#include "../H/ShadowDioramaLayout.h"

// 静的モデルのファイル・置き方の表と、配置・光の位置の計算を実装する。

// 配置の表と、配置・光の計算に使う設定値と補助関数をまとめる。
namespace
{
  //========= 部屋の設定=========
  // 奥の壁のZ座標。机とPCの背面を、この壁へ付ける。部屋の奥行き（8）の半分。部屋の大きさは、ShadowDioramaSceneの設定と合わせる。
  constexpr float ns_BACK_WALL_Z = 4.0f;
  // 机の中心の、ワールド座標のX。
  constexpr float ns_DESK_CENTER_X = 0.0f;

  //========= 静的モデルのファイル=========
  // 読み込む静的モデルのファイル。机・モニター・キーボード・マウス・PC・ライトの順。作業ディレクトリ基準。
  const wchar_t* const ns_MODEL_PATHS[ShadowDioramaLayout::ns_MODEL_COUNT]
  {
    L"Assets/Models/ShadowDiorama/Desk/desk.obj",
    L"Assets/Models/ShadowDiorama/Monitor/computerScreen.obj",
    L"Assets/Models/ShadowDiorama/Keyboard/computerKeyboard.obj",
    L"Assets/Models/ShadowDiorama/Mouse/Mouse.obj",
    L"Assets/Models/ShadowDiorama/PC/Case.obj",
    L"Assets/Models/ShadowDiorama/Light/Model/lamp.fbx"
  };
  // 静的モデルの、配列の添字。ns_MODEL_PATHSの並びと同じ。
  constexpr std::size_t ns_MODEL_DESK = 0;
  constexpr std::size_t ns_MODEL_MONITOR = 1;
  constexpr std::size_t ns_MODEL_KEYBOARD = 2;
  constexpr std::size_t ns_MODEL_MOUSE = 3;
  constexpr std::size_t ns_MODEL_PC = 4;
  constexpr std::size_t ns_MODEL_LIGHT = 5;
  // 置く順の中の、最初のモニターと、デスクライトの添字。
  constexpr std::size_t ns_FIRST_MONITOR_PLACEMENT = 1;
  constexpr std::size_t ns_LAMP_PLACEMENT = 6;

  //========= 静的モデルの置き方=========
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

  // モデルの正面を、手前へ向ける回転角。180度。
  constexpr float ns_FACE_FRONT_YAW = 3.14159265f;

  // 置く静的モデルの表。机・モニター2つ・キーボード・マウス・PC・ライトの順。倍率は、モデルの境界の箱の大きさ（読込のログ）から、実寸の2倍になるよう決めた値。
  // モニターは、奥側の端へ寄せる（奥行き約0.29、机の中心から奥へ0.58）。ライトは、奥行き約0.4の薄い形のため、モニターと重ならないよう、モニターの手前（机の中心から奥へ0.18）に置く。
  // PCは、壁へ背面を付ける（机の中心から奥へ0.3）。
  const STATIC_MODEL_PLACEMENT ns_PLACEMENTS[ShadowDioramaLayout::ns_PLACEMENT_COUNT]
  {
    {ns_MODEL_DESK,XMFLOAT2{0.0f,0.0f},false,3.8f,ns_FACE_FRONT_YAW},
    {ns_MODEL_MONITOR,XMFLOAT2{-0.60f,0.58f},true,2.8f,ns_FACE_FRONT_YAW},
    {ns_MODEL_MONITOR,XMFLOAT2{0.60f,0.58f},true,2.8f,ns_FACE_FRONT_YAW},
    {ns_MODEL_KEYBOARD,XMFLOAT2{-0.10f,-0.30f},true,3.12f,ns_FACE_FRONT_YAW},
    {ns_MODEL_MOUSE,XMFLOAT2{0.60f,-0.30f},true,0.066f,ns_FACE_FRONT_YAW},
    {ns_MODEL_PC,XMFLOAT2{1.96f,0.30f},false,1.44f,ns_FACE_FRONT_YAW},
    {ns_MODEL_LIGHT,XMFLOAT2{-1.28f,0.18f},true,0.002f,ns_FACE_FRONT_YAW}
  };

  //========= 机の設定=========
  // 机のモデルを読み込めなかった時に使う、机の天板の高さ・幅・奥行き。
  constexpr float ns_FALLBACK_DESK_TOP = 1.46f;
  constexpr float ns_FALLBACK_DESK_WIDTH = 2.8f;
  constexpr float ns_FALLBACK_DESK_DEPTH = 1.5f;
  // 天板の縁から、接地面を内側へ離す距離。単位はワールド距離。
  constexpr float ns_DESK_EDGE_MARGIN = 0.05f;

  //========= デスクライトの光の設定=========
  // デスクライトの頭の位置を、ライトのモデルの最も高い頂点から、下げる割合。モデルの高さに対する割合。頭（かさ）の縁より少し下にして、かさの内側に光源が入らないようにする。
  constexpr float ns_LAMP_HEAD_DROP_RATIO = 0.33f;
  // 光を向ける位置の、机の中心からのXとZ。天板の上の、キーボードとモニターの間あたり。
  const XMFLOAT2 ns_LAMP_TARGET_OFFSET{-0.10f,-0.15f};

  //========= モニターの光の設定=========
  // 光の位置を置く、画面の高さ。モニターのモデルの高さに対する割合（画面の中央あたり）。
  constexpr float ns_MONITOR_SCREEN_HEIGHT_RATIO = 0.58f;
  // 光の位置を、画面の手前へ離す距離。単位はワールド距離。画面自身が、光を遮らないようにする。
  constexpr float ns_MONITOR_LIGHT_FRONT_OFFSET = 0.12f;
  // 光の向きを、画面の向きから、下へ傾ける量。画面の向き（水平な単位ベクトル）のYへ加える値。ほぼ水平にして、机・壁・床へ、広く光を届かせる。
  constexpr float ns_MONITOR_LIGHT_TILT = 0.1f;
  // 円錐の内側と外側の半角。単位は度。画面の前の部屋を、広く、やわらかく照らす。
  constexpr float ns_MONITOR_LIGHT_INNER_CONE_DEGREES = 35.0f;
  constexpr float ns_MONITOR_LIGHT_OUTER_CONE_DEGREES = 80.0f;
  // 光の射程。単位はワールド距離。部屋の壁・床まで届く長さ。
  constexpr float ns_MONITOR_LIGHT_RANGE = 12.0f;
  // 光の色と強さ。画面と同じ、わずかに青い白。デスクライトの強さ（1.5）より、弱い。この色が、画面の色にもなる。
  const XMFLOAT3 ns_MONITOR_LIGHT_COLOR{0.75f,0.85f,1.0f};
  constexpr float ns_MONITOR_LIGHT_INTENSITY = 0.8f;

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

//========= Getter関数=========
// 静的モデルのファイルのパスを返す。
const wchar_t* ShadowDioramaLayout::GetModelPath(std::size_t modelIndex)
{
  return modelIndex < ns_MODEL_COUNT ? ns_MODEL_PATHS[modelIndex] : L"";
}

// 置く順の番号から、使うモデルの番号を返す。
std::size_t ShadowDioramaLayout::GetPlacementModelIndex(std::size_t placementIndex)
{
  return placementIndex < ns_PLACEMENT_COUNT ? ns_PLACEMENTS[placementIndex].modelIndex : 0;
}

//========= 配置の計算関数=========
// 読み込めたモデルの変換行列を、置く順に求める。
void ShadowDioramaLayout::CalculateWorlds(const MODEL_ARRAY& models,WORLD_ARRAY& worlds,XMFLOAT3& lampTarget)
{
  // 机の天板の高さ・幅・奥行きを、机の境界の箱と、机の倍率から求める。机を読み込めなかった場合は、既定の値を使う。
  const ShadowModel& desk = models[ns_MODEL_DESK];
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
    const ShadowModel& model = models[placement.modelIndex];
    if(!model.IsValid())continue;

    XMMATRIX world = MakePlacementWorld(model,placement,desk_center,placement.isOnDesk ? desk_top : 0.0f);
    if(placement.isOnDesk){
      const XMFLOAT2 shift = model.CalculateFootprintShift(world,top_minimum,top_maximum);
      world = world * XMMatrixTranslation(shift.x,0.0f,shift.y);
    }
    XMStoreFloat4x4(&worlds[index],world);
  }

  // デスクライトの光を向ける位置は、天板の上の、机の中心から、決まった量だけずらした位置。
  lampTarget = XMFLOAT3{desk_center.x + ns_LAMP_TARGET_OFFSET.x,desk_top,desk_center.y + ns_LAMP_TARGET_OFFSET.y};
}

//========= 光の計算関数=========
// デスクライトの光の、位置と向きを求める。
bool ShadowDioramaLayout::CalculateLampLight(const MODEL_ARRAY& models,const WORLD_ARRAY& worlds,const XMFLOAT3& target,SHADOW_LIGHT_SETTINGS& light)
{
  const ShadowModel& lamp = models[ns_MODEL_LIGHT];
  if(!lamp.IsValid())return false;

  // 頭の位置を、最も高い頂点から、モデルの高さの一定の割合だけ下げた位置にして、ワールドへ変換する。
  const XMFLOAT3& top = lamp.GetTopPoint();
  const float height = lamp.GetBoundsMax().y - lamp.GetBoundsMin().y;
  const XMVECTOR head_local = XMVectorSet(top.x,top.y - height * ns_LAMP_HEAD_DROP_RATIO,top.z,1.0f);
  XMFLOAT3 head{};
  XMStoreFloat3(&head,XMVector3TransformCoord(head_local,XMLoadFloat4x4(&worlds[ns_LAMP_PLACEMENT])));

  // 位置と向きだけを置き換える。向きは、頭から目標へ。
  light.position = head;
  light.direction = XMFLOAT3{target.x - head.x,target.y - head.y,target.z - head.z};
  return true;
}

// モニターの画面から、手前へ向ける、広くやわらかい光の設定を求める。
bool ShadowDioramaLayout::CalculateMonitorLight(const MODEL_ARRAY& models,const WORLD_ARRAY& worlds,std::size_t monitorNumber,SHADOW_LIGHT_SETTINGS& light)
{
  const ShadowModel& monitor = models[ns_MODEL_MONITOR];
  const std::size_t placement_index = ns_FIRST_MONITOR_PLACEMENT + monitorNumber;
  if(!monitor.IsValid() || monitorNumber > 1)return false;

  // 画面の中央の位置（モデルの空間）と、画面の向き（モデルの+Z）を、ワールドへ変換する。画面の向きは、水平な単位ベクトルにして、位置を手前へ離し、向きを少し下へ傾ける。
  const XMMATRIX world = XMLoadFloat4x4(&worlds[placement_index]);
  const XMFLOAT3& minimum = monitor.GetBoundsMin();
  const XMFLOAT3& maximum = monitor.GetBoundsMax();
  const XMVECTOR screen_local = XMVectorSet((minimum.x + maximum.x) * 0.5f,minimum.y + (maximum.y - minimum.y) * ns_MONITOR_SCREEN_HEIGHT_RATIO,maximum.z,1.0f);
  const XMVECTOR front = XMVector3Normalize(XMVector3TransformNormal(XMVectorSet(0.0f,0.0f,1.0f,0.0f),world));
  XMStoreFloat3(&light.position,XMVectorAdd(XMVector3TransformCoord(screen_local,world),XMVectorScale(front,ns_MONITOR_LIGHT_FRONT_OFFSET)));
  XMStoreFloat3(&light.direction,XMVectorAdd(front,XMVectorSet(0.0f,-ns_MONITOR_LIGHT_TILT,0.0f,0.0f)));

  // 円錐・射程・色・強さは、モニターの光の共通の値。
  light.innerConeDegrees = ns_MONITOR_LIGHT_INNER_CONE_DEGREES;
  light.outerConeDegrees = ns_MONITOR_LIGHT_OUTER_CONE_DEGREES;
  light.range = ns_MONITOR_LIGHT_RANGE;
  light.color = ns_MONITOR_LIGHT_COLOR;
  light.intensity = ns_MONITOR_LIGHT_INTENSITY;
  return true;
}