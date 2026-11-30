#include "../H/ShadowDioramaRoomLight.h"

// 部屋の光の、種類ごとの設定値と、明るさの割合・種類の切替の計算を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::clampで、明るさの割合を0〜100へ収める。

// 部屋の光の種類ごとの設定値をまとめる。
namespace
{
  //========= 天井の光の設定（白いLED・常夜灯で共通）=========
  // 光の位置。部屋の中心の、天井の少し下。部屋の高さは、ShadowDioramaSceneの設定（8）で、そのすぐ下に置く。
  const XMFLOAT3 ns_CEILING_POSITION{0.0f,7.8f,0.0f};
  // 光の向き。ほぼ真下。真下に近い向きの計算が不安定にならないよう、わずかに傾ける。
  const XMFLOAT3 ns_CEILING_DIRECTION{0.0f,-1.0f,0.05f};
  // 円錐の内側と外側の半角。単位は度。部屋全体の床と机を、広く照らす。
  constexpr float ns_CEILING_INNER_CONE_DEGREES = 30.0f;
  constexpr float ns_CEILING_OUTER_CONE_DEGREES = 65.0f;
  // 光の射程。単位はワールド距離。
  constexpr float ns_CEILING_RANGE = 20.0f;
  // 白いLEDの色と、明るさ100%の時の強さ。昼白色〜昼光色のLED。わずかに青みのある白。
  const XMFLOAT3 ns_WHITE_LED_COLOR{0.96f,0.98f,1.0f};
  constexpr float ns_WHITE_LED_INTENSITY = 1.4f;
  // 常夜灯の色と強さ（固定）。寝る時に点ける、橙色の、暗い光。部屋の形が、うっすら分かる程度。
  const XMFLOAT3 ns_NIGHT_LAMP_COLOR{1.0f,0.55f,0.22f};
  constexpr float ns_NIGHT_LAMP_INTENSITY = 0.3f;

  //========= 夜空の光の設定=========
  // 光の位置。入口側（カメラの後ろ側）の壁の、高い位置にある窓の想定。部屋の奥行き（8）の半分より、少し内側。
  const XMFLOAT3 ns_NIGHT_POSITION{0.0f,5.5f,-3.8f};
  // 光の向き。窓から、奥の机のあたりへ、斜め下に差す。
  const XMFLOAT3 ns_NIGHT_DIRECTION{0.0f,-4.1f,6.3f};
  // 円錐の内側と外側の半角。単位は度。
  constexpr float ns_NIGHT_INNER_CONE_DEGREES = 20.0f;
  constexpr float ns_NIGHT_OUTER_CONE_DEGREES = 45.0f;
  // 光の射程。単位はワールド距離。
  constexpr float ns_NIGHT_RANGE = 20.0f;
  // 光の色と強さ（固定）。青白い、月明かり。
  const XMFLOAT3 ns_NIGHT_COLOR{0.55f,0.68f,1.0f};
  constexpr float ns_NIGHT_INTENSITY = 1.0f;

  //========= 明るさの設定=========
  // 白いLEDの明るさの割合の、最大値と、2段目・3段目の値。単位は百分率。
  constexpr int ns_BRIGHTNESS_MAX_PERCENT = 100;
  constexpr int ns_BRIGHTNESS_MEDIUM_PERCENT = 50;
  constexpr int ns_BRIGHTNESS_LOW_PERCENT = 30;

  // 天井の光（白いLED・常夜灯）の設定を作る。
  // color: 光の色。
  // intensity: 光の強さ。
  SHADOW_LIGHT_SETTINGS MakeCeilingLight(const XMFLOAT3& color,float intensity)
  {
    SHADOW_LIGHT_SETTINGS light{};
    light.position = ns_CEILING_POSITION;
    light.direction = ns_CEILING_DIRECTION;
    light.innerConeDegrees = ns_CEILING_INNER_CONE_DEGREES;
    light.outerConeDegrees = ns_CEILING_OUTER_CONE_DEGREES;
    light.range = ns_CEILING_RANGE;
    light.color = color;
    light.intensity = intensity;
    return light;
  }

  // 夜空の光の設定を作る。
  SHADOW_LIGHT_SETTINGS MakeNightSkyLight()
  {
    SHADOW_LIGHT_SETTINGS light{};
    light.position = ns_NIGHT_POSITION;
    light.direction = ns_NIGHT_DIRECTION;
    light.innerConeDegrees = ns_NIGHT_INNER_CONE_DEGREES;
    light.outerConeDegrees = ns_NIGHT_OUTER_CONE_DEGREES;
    light.range = ns_NIGHT_RANGE;
    light.color = ns_NIGHT_COLOR;
    light.intensity = ns_NIGHT_INTENSITY;
    return light;
  }
}

//========= 計算関数=========
// 部屋の光の設定から、光の設定を求める。
SHADOW_LIGHT_SETTINGS ShadowDioramaRoomLight::Calculate(const ROOM_LIGHT_SETTINGS& settings)
{
  // OFFなら、強さ0の光を返す。
  SHADOW_LIGHT_SETTINGS light{};
  switch(settings.mode){
    // 常夜灯と夜空は、明るさ固定。
  case e_ROOM_LIGHT_MODE::e_WARM:
  light = MakeCeilingLight(ns_NIGHT_LAMP_COLOR,ns_NIGHT_LAMP_INTENSITY);
  break;
  case e_ROOM_LIGHT_MODE::e_NIGHT_SKY:
  light = MakeNightSkyLight();
  break;

  // 白いLEDだけ、基準の強さへ、明るさの割合を掛ける。
  default:
  light = MakeCeilingLight(ns_WHITE_LED_COLOR,ns_WHITE_LED_INTENSITY
                           * static_cast<float>(std::clamp(settings.brightnessPercent,0,ns_BRIGHTNESS_MAX_PERCENT)) / static_cast<float>(ns_BRIGHTNESS_MAX_PERCENT));
  break;
  }
  if(!settings.isOn){
    light.intensity = 0.0f;
  }
  return light;
}

// 明るさの割合を、100→50→30→100の順に、1つ進める。
int ShadowDioramaRoomLight::GetNextBrightnessPercent(int brightnessPercent)
{
  if(brightnessPercent == ns_BRIGHTNESS_MAX_PERCENT)return ns_BRIGHTNESS_MEDIUM_PERCENT;
  if(brightnessPercent == ns_BRIGHTNESS_MEDIUM_PERCENT)return ns_BRIGHTNESS_LOW_PERCENT;
  return ns_BRIGHTNESS_MAX_PERCENT;
}

// 光の種類を、白いLED→常夜灯→夜空→白いLEDの順に、1つ進める。
e_ROOM_LIGHT_MODE ShadowDioramaRoomLight::GetNextMode(e_ROOM_LIGHT_MODE mode)
{
  if(mode == e_ROOM_LIGHT_MODE::e_WHITE_LED)return e_ROOM_LIGHT_MODE::e_WARM;
  if(mode == e_ROOM_LIGHT_MODE::e_WARM)return e_ROOM_LIGHT_MODE::e_NIGHT_SKY;
  return e_ROOM_LIGHT_MODE::e_WHITE_LED;
}