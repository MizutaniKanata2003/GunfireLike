#pragma once

// 影を落とすSpot光1灯の、位置・向き・円錐の角度・射程・色・強さを保持し、光から見たView行列・Projection行列と、Shaderへ転送する定数を生成する。
// 光の動き（軌道・首振り・明滅）の決定、深度Textureの生成、描画は担当しない。動きは呼出側がSetSettingsで毎フレーム渡す。
// 行列は、DirectXMathと同じ向き（行ベクトル、左手系）で計算する。Shaderへ渡す定数では、転置して格納する。

//========= Framework インクルード=========
#include "Framework/DirectX/H/ShadowConstants.h"
#include "Framework/Etc/H/MathTypes.h"

// Spot光1灯の設定値。ShadowLight::SetSettingsで受け取り、範囲外の値は補正される。
struct SHADOW_LIGHT_SETTINGS
{
  //========= 位置と向き=========
  // 光のワールド座標。単位はワールド距離。
  XMFLOAT3 position{0.0f,3.0f,0.0f};
  // 光が進む向き。ワールド座標。正規化されていなくてよい。長さが0に近い場合は、真下(0,-1,0)へ置き換える。
  XMFLOAT3 direction{0.0f,-1.0f,0.0f};

  //========= 円錐=========
  // 円錐の内側の半角。単位は度。中心からこの角度までは、減衰なしで最大の明るさになる。外側の角度より大きい場合は、外側へ揃える。
  float innerConeDegrees{20.0f};
  // 円錐の外側の半角。単位は度。この角度より外は、光が届かない。影のProjectionの視野も、この角度から決める。範囲は1〜85度へ補正する。
  float outerConeDegrees{35.0f};

  //========= 射程と投影範囲=========
  // 光が届く最大距離。単位はワールド距離。影のProjectionの遠方Clip距離にも使う。近Clip距離より大きい値へ補正する。
  float range{20.0f};
  // 影のProjectionの近方Clip距離。単位はワールド距離。小さすぎると深度の精度が落ちる。0.01未満は0.01へ補正する。
  float nearPlane{0.1f};

  //========= 色と強さ=========
  // 光のRGB色。各成分は0以上。
  XMFLOAT3 color{1.0f,1.0f,1.0f};
  // 光の強さの倍率。単位なし。
  float intensity{1.0f};
};

// 影を落とすSpot光1灯を表すクラス。光の数だけ、このクラスのインスタンスを持つ。
class ShadowLight final
{
public:
  //========= 設定関数=========
  // 設定を受け取り、範囲外の値を補正して保持する。呼出後に引数への参照は保持しない。
  // 補正: 向きの正規化、円錐の角度の範囲と大小関係、近Clip距離の下限、射程が近Clip距離より大きいこと。
  // settings: 設定する光の値。
  void SetSettings(const SHADOW_LIGHT_SETTINGS& settings);

  //========= Getter関数=========
  // 補正済みの設定への読み取り専用参照を返す。参照先の寿命はこのクラスの寿命まで。
  [[nodiscard]] const SHADOW_LIGHT_SETTINGS& GetSettings() const { return m_settings; }
  // ワールド座標を、光から見た座標へ変換する左手系View行列を返す。光の位置から、向きの方向を見る。Roll回転は加えない。
  [[nodiscard]] XMMATRIX GetViewMatrix() const;
  // 光から見た座標を、Clip座標へ変換する透視投影行列を返す。垂直・水平の視野角は、円錐の外側の角度の2倍。縦横比は1。
  [[nodiscard]] XMMATRIX GetProjectionMatrix() const;
  // View行列とProjection行列を、view*projectionの順で合成した行列を返す。転置していない値。
  [[nodiscard]] XMMATRIX GetViewProjectionMatrix() const;

  //========= 転送データ生成関数=========
  // Shaderへ転送する、光1灯分の定数を作る。行列は転置し、円錐の角度はcosineへ変換して格納する。
  // depthBias: 影の判定で画素の深度から引く値。シャドウマップの深度の単位（0〜1）。
  // shadowTexelSize: シャドウマップの1画素の大きさ。UV単位（ShadowMap::GetTexelSizeの値）。
  // isShadowEnabled: この光で影を落とすか。trueなら定数のisShadowEnabledを1、falseなら0にする。
  [[nodiscard]] SHADOW_LIGHT_CONSTANTS MakeConstants(float depthBias,float shadowTexelSize,bool isShadowEnabled) const;

private:
  //========= 光の設定=========
  // 補正済みの光の設定。SetSettingsで更新する。既定値は、SHADOW_LIGHT_SETTINGSの既定値。
  SHADOW_LIGHT_SETTINGS m_settings{};
};
