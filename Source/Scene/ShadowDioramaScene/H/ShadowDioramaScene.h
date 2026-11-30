#pragma once

// 影のジオラマの最小デモ（部屋・Spot光4灯・机の上に並べた静的モデル・デスクライトの光の演出・ほこり・影だけの人影）を描くSceneを担当する。ゲームの本編とは独立して、リアルタイムの深度バッファシャドウを確認するために使う。
// 影の機能（ShadowMap・ShadowPass・ShadowLight・ShadowLitPipeline・ShadowModelRenderer・ShadowModel）と、デバッグ用のFreeCameraを組み合わせる。
// 光は、デスクライトの頭から出る光（光0。ImGuiの調整値が基準）と、2つのモニターの画面から出る光（光1・2）と、部屋の光（最後の光。天井の白いLEDまたは常夜灯の光、または窓から差す夜空の光）の4灯。光ごとに、シャドウマップを持ち、深度パスを繰り返す。
// デスクライトは、向きを変えず、ときどき明滅する。モニターは、わずかに青い白の、広くやわらかい光で、机・壁・床を照らす。部屋の光が強いほど、モニターの光は弱まる。画面の色は、光と同じ色で固定する。環境光は、暗い青に、部屋の光の回り込みを足した色。
// 部屋の光は、ON/OFF・明るさ（100%・50%・30%）・種類（白いLED・常夜灯・夜空）を、キーで切り替える。切り替えは、時間をかけて滑らかに変わり、変わっている間は、次の切替を受け付けない。既定はOFF。光の値は、ShadowDioramaRoomLightが決める。
// 影だけの人影（ShadowDioramaGhost）は、深度パスだけに描く。本体は画面に出ず、人の形の影が、机の手前の床で、わずかに揺れる。ほこり（ShadowDust）は、光の根本の、暗い所で、光って見える。
// 部屋（床と4枚の壁。ShadowDioramaRoom）の中に、読み込んだ6つのモデル（机・モニター・キーボード・マウス・PC・ライト）を、置く。置き方と光の位置は、ShadowDioramaLayoutが決める。
// ライトのモデルを読み込めない場合は、光0を、机の手前の斜め上の、仮の位置へ置く。光0の位置には、電球と光の筋（ShadowLampGlow）を描く。
// Scene切替とフェード進行はSceneManagerへ任せ、共有Systemは所有しない。操作: マウス=視線、W/A/S/D=移動、Q/E=下降・上昇、Shift=加速、Tab=マウス操作の切替、H=光0の深度マップの表示、L=デスクライトのON/OFF、M=モニターのON/OFF、R=部屋の光のON/OFF、B=部屋の光の明るさ（白いLEDのみ。100→50→30%）、N=部屋の光の種類（白いLED・常夜灯・夜空）、F2=タイトルへ戻る。

//========= C++標準ライブラリ インクルード=========
#include <array> // 光ごとの光・シャドウマップ・色を、固定長の配列で保持する。
#include <cstddef> // std::size_tで、モデル・光の数を表す。

//========= Scene インクルード=========
#include "Scene/Common/Core/H/IScene.h"
#include "Scene/ShadowDioramaScene/H/ShadowDioramaDebugUi.h"
#include "Scene/ShadowDioramaScene/H/ShadowDioramaGhost.h"
#include "Scene/ShadowDioramaScene/H/ShadowDioramaLayout.h"
#include "Scene/ShadowDioramaScene/H/ShadowDioramaRoom.h"
#include "Scene/ShadowDioramaScene/H/ShadowDioramaRoomLight.h"

//========= Framework インクルード=========
#include "Debug/H/FreeCamera.h"
#include "Debug/H/ShadowDepthViewer.h"
#include "Framework/3D/H/ShadowDust.h"
#include "Framework/3D/H/ShadowLampGlow.h"
#include "Framework/3D/H/ShadowLitPipeline.h"
#include "Framework/3D/H/ShadowModel.h"
#include "Framework/DirectX/H/ShadowLight.h"
#include "Framework/DirectX/H/ShadowMap.h"
#include "Framework/DirectX/H/ShadowPass.h"

//========= 前方宣言=========
class AudioSystem;
class GraphicsSystem;
class InputSystem;
class SceneManager;

// 影のジオラマのSceneとして、光ごとの深度パス→本描画の順で、影付きの部屋と静的モデルを描くクラス。
class ShadowDioramaScene final: public IScene
{
public:
  //========= 生成関数=========
  // 使用するManagerとSystemへの非所有参照を登録する。Resource生成は行わない。
  // sceneManager: タイトルへの遷移予約先。Sceneの使用期間中は有効であること。
  // inputSystem: キー入力・マウス差分の取得先とマウスキャプチャ設定先。Sceneより長く生存すること。
  // graphicsSystem: Resource生成・描画先サイズ取得・Render Pass設定先。Resource終了まで有効であること。
  // 第4引数: AudioSystem。SceneManagerの生成の契約を満たすために受け取るが、このSceneでは音を扱わないため、使用しない。
  ShadowDioramaScene(SceneManager& sceneManager,InputSystem& inputSystem,GraphicsSystem& graphicsSystem,AudioSystem&);

  //========= Sceneライフサイクル関数=========
  // Resource生成前の初期状態を準備する。このSceneの現行実装では処理を行わない。
  void Initialize() override;
  // 影のResourceと部屋と光の演出とほこりと人影を生成し、調整値・光・カメラの初期値を設定し、静的モデルを読み込んで配置して、光をデスクライトの頭とモニターの画面へ移し、部屋の光を最後の光として加え、マウスキャプチャを有効にする。
  // 戻り値: 影のResourceと部屋を生成できたらtrue。静的モデル・光の演出・ほこり・人影の失敗は、ログに残し、そのモデル・演出だけを描かず、全体の失敗にはしない。失敗した場合は、Finalize後にfalse。
  bool Init() override;
  // F2でタイトルへの遷移を予約し、Tabでマウス操作を、Hで深度マップの表示を、L・M・R・B・Nで光の状態を切り替え、時間を進めて光を更新し、調整値を適用して、Capture中だけFreeCameraを更新する。
  // deltaTime: 経過時間。単位は秒。デスクライトの明滅・部屋の光の補間・人影とほこりの動き・カメラの移動量に使う。
  void Update(float deltaTime) override;
  // 調整ウィンドウを表示し、光ごとの深度パスで、光から見た深度を描いた後に、通常の描画先へ、影付きで描く。表示中なら、深度マップも描く。描画先の幅または高さが0なら、モデルは描かない。
  void Draw() override;
  // 所有するResourceを、生成の逆順に解放する。繰り返し呼出可能。CaptureやBGMの設定は変更しない。
  void Finalize() override;

private:
  //========= 定数=========
  // 光の最大数。デスクライト1灯と、モニター2灯と、部屋の光1灯。ShadowConstants.hのSHADOW_LIGHT::ns_MAX_LIGHT_COUNTと同じ。
  static constexpr std::size_t ns_MAX_LIGHT_COUNT = 4;

  //========= 生成の補助関数=========
  // 影付きの描画に必要な、Pipeline・光ごとのシャドウマップ・深度パス・深度表示を、この順に生成する。失敗はログへ記録される。
  // device: 生成に使うDevice。
  // 戻り値: 全て成功したらtrue。
  [[nodiscard]] bool CreateShadowResources(ID3D11Device& device);
  // 部屋（床と4枚の壁）と、光の演出（電球・光の筋）と、ほこりと、影だけの人影を、生成する。部屋は、画像が読めなかった場合も、色だけで描くため、成功とする。光の演出・ほこり・人影の失敗は、ログへ記録して、無視する。
  // device: 生成に使うDevice。
  // 戻り値: 部屋を生成できたらtrue。
  [[nodiscard]] bool CreateModels(ID3D11Device& device);
  // 6つの静的モデルを、ファイルから読み込む。読込または生成に失敗したモデルは、描かない。失敗はログへ記録される。
  // device: 生成に使うDevice。
  void LoadStaticModels(ID3D11Device& device);
  // 読み込んだ静的モデルの変換行列を求め、光の基準の設定を、デスクライトの頭と、モニターの画面へ置く。読み込めなかったモデルの光は、使わない（光の数を減らす）。最後に、部屋の光を、最後の光として加える。
  void PlaceStaticModels();
  // 調整値の初期値（光0・環境光・カメラの移動速度）と、FreeCameraの初期の位置・向きを設定する。
  void SetupLightAndCamera();

  //========= 更新の補助関数=========
  // 調整値のうち、FreeCameraの移動速度と、深度パスのCullを反映する。Cullの設定が変わった場合は、深度パスを作り直す。
  void ApplyDebugSettings();
  // 部屋の光の切替キー（R・B・N）を処理し、補間を進める。補間の途中は、切替を受け付けない。
  // deltaTime: 経過時間。単位は秒。
  void UpdateRoomLight(float deltaTime);
  // 経過時間と、ON/OFFの状態から、光ごとの今の設定を求めて、光へ反映する。デスクライト（光0）は、調整値の設定を基準に、強さを明滅させる。モニターは、基準の設定を、部屋の光の強さに応じて弱める（OFFなら黒）。部屋の光は、補間の今の設定。画面の色も、ここで求める。
  void AnimateLights();

  //========= 描画の補助関数=========
  // 光ごとに、光から見た深度を、その光のシャドウマップへ描く。モデルの後に、影だけの人影も描く。開始できない光は、飛ばす。
  // context: 描画に使う即時Context。
  void RenderShadowDepth(ID3D11DeviceContext& context);
  // 通常の描画先へ、全ての光のシャドウマップを読みながら、影付きで描く。モデルを描いた後に、電球と、光の筋と、ほこりを描く（電球と光の筋は、デスクライトがOFFの間は描かない）。人影は描かない。
  // context: 描画に使う即時Context。
  // aspectRatio: 描画領域の幅 / 高さ。透視投影に使う。
  void RenderLit(ID3D11DeviceContext& context,float aspectRatio);
  // 光0のシャドウマップを、描画領域の右下へ、濃淡の画像として描く。Render Passを画面UIへ切り替える。
  // context: 描画に使う即時Context。
  // renderWidth: 描画領域の幅。単位はpixel。
  // renderHeight: 描画領域の高さ。単位はpixel。
  void RenderDepthMapView(ID3D11DeviceContext& context,unsigned int renderWidth,unsigned int renderHeight);
  // 部屋と、配置した静的モデルを、それぞれの位置・色で描く。モニターは、画面の色を、今の色へ置き換える。深度パスと本描画の、両方で使う。PipelineのBegin系で、Shader・定数Bufferを設定済みであること。
  // context: 描画に使う即時Context。
  void DrawModels(ID3D11DeviceContext& context) const;

  //========= System・Scene参照=========
  // Scene遷移の予約先となる非所有参照。
  SceneManager& m_sceneManager;
  // 入力取得とCapture設定に使用する非所有参照。
  InputSystem& m_inputSystem;
  // Resource生成・描画先サイズ取得・Render Pass設定に使用する非所有参照。
  GraphicsSystem& m_graphicsSystem;

  //========= カメラ・光=========
  // 自由に飛び回る視点。
  FreeCamera m_freeCamera{};
  // 影を落とすSpot光。0=デスクライト、続く最大2つ=モニター、最後=部屋の光。毎フレーム、AnimateLightsが、今の設定を入れる。
  std::array<ShadowLight,ns_MAX_LIGHT_COUNT> m_lights{};
  // 有効な光の数。2〜4。ライトのモデルを読み込めなくても、光0は、仮の位置で使う。モニターを置けた分だけ、モニターの光を足し、最後に、部屋の光を足す。
  unsigned int m_lightCount{1};
  // 部屋の光の、光の番号。PlaceStaticModelsが決める。モニターの光は、1から、この番号の手前まで。
  std::size_t m_roomLightIndex{};
  // モニターの光の、基準の設定。位置・向き・円錐・射程・色・強さ。添字は、モニターの番号（光の番号-1）。配置の時に、1回だけ入れる。
  std::array<SHADOW_LIGHT_SETTINGS,2> m_monitorLightBases{};

  //========= 光の状態=========
  // Sceneの経過時間。単位は秒。デスクライトの明滅と、人影・ほこりの動きの基準。
  float m_elapsedSeconds{};
  // デスクライトがONか。Lキーで切り替える。
  bool m_isLampOn{true};
  // モニター（画面と光）がONか。Mキーで切り替える。
  bool m_isMonitorOn{true};
  // 部屋の光の設定（ON/OFF・明るさ・種類）の、目標。R・B・Nキーで切り替える。
  ROOM_LIGHT_SETTINGS m_roomLight{};
  // 部屋の光の、切り替え中の補間の状態。ShadowLightへは、この今の設定を渡す。
  ROOM_LIGHT_BLEND m_roomLightBlend{};
  // デスクライトの今の明るさ。0〜1。ONの間は、明滅で下がる。OFFなら0。電球の明るさに使う。
  float m_lampBrightness{1.0f};
  // モニターの画面の今の色。添字は、モニターの番号。ONなら、モニターの光と同じ色。OFFなら黒。モニターの描画で、画面の自発光の色になる。
  std::array<XMFLOAT3,2> m_monitorScreenColors{};

  //========= 調整値=========
  // ImGuiで編集する調整値。Initで初期値を設定し、Updateで適用する。光の設定は、光0の基準の値。
  SHADOW_DEBUG_SETTINGS m_debugSettings{};
  // 現在の深度パスに適用済みの、前面Cullの設定。調整値との差で、深度パスの作り直しを判断する。
  bool m_isFrontFaceCullApplied{};
  // 深度マップを表示中か。Hキーで切り替える。既定は非表示。
  bool m_isDepthMapVisible{};

  //========= 影のResource=========
  // 影付きの描画のShader・定数Buffer・Samplerを持つPipeline。全モデルで共用する。
  ShadowLitPipeline m_pipeline{};
  // 光ごとの深度Texture。添字は、光の番号と同じ。
  std::array<ShadowMap,ns_MAX_LIGHT_COUNT> m_shadowMaps{};
  // 深度パスの開始・終了と、比較Samplerを持つ。光ごとに、使い回す。
  ShadowPass m_shadowPass{};
  // 光0の深度Textureを、画面の隅へ濃淡で描く、デバッグ用の表示。
  ShadowDepthViewer m_depthViewer{};

  //========= モデル=========
  // 部屋。床と4枚の壁。
  ShadowDioramaRoom m_room{};
  // 読み込んだ静的モデル。机・モニター・キーボード・マウス・PC・ライトの順。読込に失敗したモデルは、未初期化のまま。
  ShadowDioramaLayout::MODEL_ARRAY m_staticModels{};
  // 置く静的モデルごとの、モデルの空間からワールドへの変換行列。置く順（机・モニター2つ・キーボード・マウス・PC・ライト）。
  ShadowDioramaLayout::WORLD_ARRAY m_placementWorlds{};
  // デスクライトの光の演出。電球と、光の筋。生成に失敗した場合は、描かない。
  ShadowLampGlow m_glow{};
  // 漂うほこり。光の根本の、暗い所で、光って見える。生成に失敗した場合は、描かない。
  ShadowDust m_dust{};
  // 影だけの人影。深度パスにだけ描く。生成に失敗した場合は、描かない。
  ShadowDioramaGhost m_ghost{};
};