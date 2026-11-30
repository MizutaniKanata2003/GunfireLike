#pragma once

// 影のジオラマの最小デモ（部屋・Spot光1灯・机の上に並べた静的モデル・デスクライトの光の演出）を描くSceneを担当する。ゲームの本編とは独立して、リアルタイムの深度バッファシャドウを確認するために使う。
// 影の機能（ShadowMap・ShadowPass・ShadowLight・ShadowLitPipeline・ShadowModelRenderer・ShadowModel）と、デバッグ用のFreeCameraを組み合わせる。
// 影・光・カメラの調整値は、ImGuiの調整ウィンドウ（ShadowDioramaDebugUi）で編集し、このSceneが毎フレーム適用する。Hキーで、シャドウマップを画面の右下へ表示する（ShadowDepthViewer）。
// 部屋（床と4枚の壁。ShadowDioramaRoom）の中に、読み込んだ6つのモデル（机・モニター・キーボード・マウス・PC・ライト）を、実寸の2倍の大きさで置く。机とPCは、奥の壁へ背面を付ける。モニターは同じモデルを2回置く。
// Spot光1灯は、デスクライトのモデルの頭の位置から、机の上へ向ける。ライトのモデルを読み込めない場合は、机の手前の斜め上の、仮の位置を使う。光の位置には、電球と光の筋（ShadowLampGlow）を描く。
// Scene切替とフェード進行はSceneManagerへ任せ、共有Systemは所有しない。操作: マウス=視線、W/A/S/D=移動、Q/E=下降・上昇、Shift=加速、Tab=マウス操作の切替、H=深度マップの表示、F2=タイトルへ戻る。

//========= C++標準ライブラリ インクルード=========
#include <array> // 読み込んだモデルと、その配置を、固定長の配列で保持する。
#include <cstddef> // std::size_tで、モデルの数を表す。

//========= Scene インクルード=========
#include "Scene/Common/Core/H/IScene.h"
#include "Scene/ShadowDioramaScene/H/ShadowDioramaDebugUi.h"
#include "Scene/ShadowDioramaScene/H/ShadowDioramaRoom.h"

//========= Framework インクルード=========
#include "Debug/H/FreeCamera.h"
#include "Debug/H/ShadowDepthViewer.h"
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

// 影のジオラマのSceneとして、深度パス→本描画の順で、影付きの部屋と静的モデルを描くクラス。
class ShadowDioramaScene final: public IScene
{
public:
  //========= 定数=========
  // 読み込む静的モデルの数。机・モニター・キーボード・マウス・PC・ライトの6つ。
  static constexpr std::size_t ns_STATIC_MODEL_COUNT = 6;
  // 置く静的モデルの数。モニターを2回置くため、モデルの数より1つ多い。
  static constexpr std::size_t ns_PLACEMENT_COUNT = 7;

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
  // 影のResourceと部屋と光の演出を生成し、調整値・光・カメラの初期値を設定し、静的モデルを読み込んで配置して、光をデスクライトの頭へ移し、マウスキャプチャを有効にする。
  // 戻り値: 影のResourceと部屋を生成できたらtrue。静的モデルと光の演出の失敗は、ログに残し、そのモデル・演出だけを描かず、全体の失敗にはしない。失敗した場合は、Finalize後にfalse。
  bool Init() override;
  // F2でタイトルへの遷移を予約し、Tabでマウス操作を、Hで深度マップの表示を切り替え、調整値を適用して、Capture中だけFreeCameraを更新する。
  // deltaTime: 経過時間。単位は秒。カメラの移動量に使う。
  void Update(float deltaTime) override;
  // 調整ウィンドウを表示し、深度パスで、光から見た深度を描いた後に、通常の描画先へ、影付きで描く。表示中なら、深度マップも描く。描画先の幅または高さが0なら、モデルは描かない。
  void Draw() override;
  // 所有するResourceを、生成の逆順に解放する。繰り返し呼出可能。CaptureやBGMの設定は変更しない。
  void Finalize() override;

private:
  //========= 生成の補助関数=========
  // 影付きの描画に必要な、Pipeline・シャドウマップ・深度パス・深度表示を、この順に生成する。失敗はログへ記録される。
  // device: 生成に使うDevice。
  // 戻り値: 全て成功したらtrue。
  [[nodiscard]] bool CreateShadowResources(ID3D11Device& device);
  // 部屋（床と4枚の壁）と、光の演出（電球・光の筋）を、生成する。部屋は、画像が読めなかった場合も、色だけで描くため、成功とする。光の演出の失敗は、ログへ記録して、無視する。
  // device: 生成に使うDevice。
  // 戻り値: 部屋を生成できたらtrue。
  [[nodiscard]] bool CreateModels(ID3D11Device& device);
  // 6つの静的モデルを、ファイルから読み込む。読込または生成に失敗したモデルは、描かない。失敗はログへ記録される。
  // device: 生成に使うDevice。
  void LoadStaticModels(ID3D11Device& device);
  // 読み込んだ静的モデルの、倍率・向き・位置を決め、変換行列を求める。机の上の高さは、机の境界の箱から求め、机の位置は、背面が奥の壁へ付くように決める。読み込めなかったモデルは、飛ばす。最後に、光をデスクライトの頭へ移す。
  void PlaceStaticModels();
  // 光の位置を、デスクライトの頭の位置へ移し、向きを、指定の目標へ向ける。頭の位置は、ライトのモデルの最も高い頂点から、一定の割合だけ下げた位置。ライトを置けていなければ、何もしない。
  // target: 光を向ける、ワールドの位置。
  void AimDeskLight(const XMFLOAT3& target);
  // 調整値の初期値（光・カメラの移動速度）と、FreeCameraの初期の位置・向きを設定し、光へ反映する。
  void SetupLightAndCamera();

  //========= 更新の補助関数=========
  // 調整値を、光・FreeCamera・深度パスのCullへ反映する。Cullの設定が変わった場合は、深度パスを作り直す。
  void ApplyDebugSettings();

  //========= 描画の補助関数=========
  // 光から見た深度を、シャドウマップへ描く。開始できなければ、何も描かない。
  // context: 描画に使う即時Context。
  void RenderShadowDepth(ID3D11DeviceContext& context);
  // 通常の描画先へ、シャドウマップを読みながら、影付きで描く。モデルを描いた後に、電球と、光の筋を描く。
  // context: 描画に使う即時Context。
  // aspectRatio: 描画領域の幅 / 高さ。透視投影に使う。
  void RenderLit(ID3D11DeviceContext& context,float aspectRatio);
  // シャドウマップを、描画領域の右下へ、濃淡の画像として描く。Render Passを画面UIへ切り替える。
  // context: 描画に使う即時Context。
  // renderWidth: 描画領域の幅。単位はpixel。
  // renderHeight: 描画領域の高さ。単位はpixel。
  void RenderDepthMapView(ID3D11DeviceContext& context,unsigned int renderWidth,unsigned int renderHeight);
  // 部屋と、配置した静的モデルを、それぞれの位置・色で描く。深度パスと本描画の、両方で使う。PipelineのBegin系で、Shader・定数Bufferを設定済みであること。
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
  // 影を落とすSpot光1灯。設定は、調整値から、毎フレーム反映する。
  ShadowLight m_light{};

  //========= 調整値=========
  // ImGuiで編集する調整値。Initで初期値を設定し、Updateで適用する。
  SHADOW_DEBUG_SETTINGS m_debugSettings{};
  // 現在の深度パスに適用済みの、前面Cullの設定。調整値との差で、深度パスの作り直しを判断する。
  bool m_isFrontFaceCullApplied{};
  // 深度マップを表示中か。Hキーで切り替える。既定は非表示。
  bool m_isDepthMapVisible{};

  //========= 影のResource=========
  // 影付きの描画のShader・定数Buffer・Samplerを持つPipeline。全モデルで共用する。
  ShadowLitPipeline m_pipeline{};
  // 光0の深度Texture。
  ShadowMap m_shadowMap{};
  // 深度パスの開始・終了と、比較Samplerを持つ。
  ShadowPass m_shadowPass{};
  // 光0の深度Textureを、画面の隅へ濃淡で描く、デバッグ用の表示。
  ShadowDepthViewer m_depthViewer{};

  //========= モデル=========
  // 部屋。床と4枚の壁。
  ShadowDioramaRoom m_room{};
  // 読み込んだ静的モデル。机・モニター・キーボード・マウス・PC・ライトの順。読込に失敗したモデルは、未初期化のまま。
  std::array<ShadowModel,ns_STATIC_MODEL_COUNT> m_staticModels{};
  // 置く静的モデルごとの、モデルの空間からワールドへの変換行列。配置の表の順。
  std::array<XMFLOAT4X4,ns_PLACEMENT_COUNT> m_placementWorlds{};
  // デスクライトの光の演出。電球と、光の筋。生成に失敗した場合は、描かない。
  ShadowLampGlow m_glow{};
};