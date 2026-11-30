#pragma once

// 影のジオラマの調整用のImGuiウィンドウを表示し、影・光・カメラの調整値を編集する。部屋の光の今の状態（種類・LEDの明るさ・ON/OFF）も、表示する（編集はできない。切替はキー操作）。
// 調整値はSHADOW_DEBUG_SETTINGSとして呼出側（ShadowDioramaScene）が所有し、このクラスは状態を持たない。値の適用（光・カメラ・Stateへの反映）は呼出側が行う。
// 影の縞（Shadow acne）・影の浮き（Peter Panning）・縁のぼけを見ながら、値を確定するために使う。

//========= Scene インクルード=========
#include "Scene/ShadowDioramaScene/H/ShadowDioramaRoomLight.h"

//========= Framework インクルード=========
#include "Framework/DirectX/H/ShadowLight.h"
#include "Framework/Etc/H/MathTypes.h"

// 調整できる値の組。ShadowDioramaSceneが所有し、ShadowDioramaDebugUiが編集する。既定値は、ShadowDioramaSceneの初期値で上書きされる。
struct SHADOW_DEBUG_SETTINGS
{
  //========= 光0の設定=========
  // 光0の位置・向き・円錐・射程・色・強さ。範囲外の値は、ShadowLightが補正する。
  SHADOW_LIGHT_SETTINGS light{};

  //========= 影の判定=========
  // 影の判定で、画素の深度から引くバイアス。シャドウマップの深度の単位（0〜1）。小さすぎると縞、大きすぎると影が浮く。
  float depthBias{0.0005f};
  // PCFで周囲を読む間隔の倍率。シャドウマップの1画素の大きさへ掛ける。0で補間だけ、大きいほど縁がぼける。単位なし。
  float pcfSpread{1.0f};
  // 光0で影を落とすか。falseなら、影なしで、光だけを確認できる。
  bool isShadowEnabled{true};
  // 深度パスで前面を切り捨てるか。trueなら前面Cull（影の浮きを抑える場合がある）、falseなら背面Cull。
  bool isFrontFaceCull{};

  //========= 環境光とカメラ=========
  // 影の中も含めた、全体に加える環境光のRGB色。
  XMFLOAT3 ambientColor{0.02f,0.02f,0.04f};
  // FreeCameraの通常の移動速度。単位は、1秒あたりのワールド距離。
  float cameraMoveSpeed{6.0f};
};

// 調整用のウィンドウを表示する静的関数。
class ShadowDioramaDebugUi final
{
public:
  //========= 描画関数=========
  // 調整用のウィンドウを開き、操作案内・状態・部屋の光の状態・調整値の入力欄を表示する。ImGuiのフレーム開始後、描画データ確定前に呼ぶ。
  // マウス操作が有効（Capture中）の間は、ウィンドウを操作できない。Tabでマウス操作を解除する。
  // settings: 編集する調整値。値の変更は、この引数へ直接反映される。参照は保持しない。
  // cameraPosition: 表示するカメラの位置。
  // isCaptureEnabled: マウス操作が有効か。表示と、案内の切替に使う。
  // roomLight: 表示する、部屋の光の今の設定（目標）。種類・LEDの明るさ（%）・ON/OFFを表示する。編集はしない。
  static void Draw(SHADOW_DEBUG_SETTINGS& settings,const XMFLOAT3& cameraPosition,bool isCaptureEnabled,const ROOM_LIGHT_SETTINGS& roomLight);

private:
  //========= 生成禁止関数=========
  // 状態を持たず、静的関数だけを使用するため構築を禁止する。
  ShadowDioramaDebugUi() = delete;
};