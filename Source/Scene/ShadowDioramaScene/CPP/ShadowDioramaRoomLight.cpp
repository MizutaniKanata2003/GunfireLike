#include "../H/ShadowDioramaRoomLight.h"

// 部屋の光の、種類ごとの設定値と、回り込みの計算と、明るさの割合・種類の切替の計算を実装する。

// 部屋の光の種類ごとの設定値をまとめる。
namespace
{
  //========= 光の強さの関係=========
  // 光の強さは、次の順で固定する。値を変える時も、この順を守ること。
  // 白いLED100%(4.8) > 白いLED50%(3.4) > 白いLED30%(2.4) > デスクライト(1.5。ShadowDioramaScene) > モニター(0.8。ShadowDioramaLayout) > 常夜灯(0.3) > 夜空(0.2)。
  // 白いLED30%は、部屋全体が明るく、光から遠い所が、少し暗い程度。
  constexpr float ns_WHITE_LED_100_INTENSITY = 4.8f;
  constexpr float ns_WHITE_LED_50_INTENSITY = 3.4f;
  constexpr float ns_WHITE_LED_30_INTENSITY = 2.4f;
  constexpr float ns_NIGHT_LAMP_INTENSITY = 0.3f;
  constexpr float ns_NIGHT_SKY_INTENSITY = 0.2f;
  // 白いLEDの明るさの段の、境目。単位は百分率。この値以下は、その段。
  constexpr int ns_BRIGHTNESS_MAX_PERCENT = 100;
  constexpr int ns_BRIGHTNESS_MEDIUM_PERCENT = 50;
  constexpr int ns_BRIGHTNESS_LOW_PERCENT = 30;

  //========= 回り込みの設定=========
  // 部屋の光の、色×強さへ掛ける、回り込みの割合。大きいほど、部屋の光が強い時に、影の中が明るくなり、他の光の影が薄くなる。
  constexpr float ns_BOUNCE_RATIO = 0.12f;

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
  // 白いLEDの色。昼白色〜昼光色のLED。わずかに青みのある白。
  const XMFLOAT3 ns_WHITE_LED_COLOR{0.96f,0.98f,1.0f};
  // 常夜灯の色。寝る時に点ける、橙色の、暗い光。
  const XMFLOAT3 ns_NIGHT_LAMP_COLOR{1.0f,0.55f,0.22f};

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
  // 光の色。青白い、月明かり。
  const XMFLOAT3 ns_NIGHT_COLOR{0.55f,0.68f,1.0f};

  // 白いLEDの、明るさの段に対応する強さを返す。
  // brightnessPercent: 明るさの割合。30以下は30%の段、50以下は50%の段、それ以外は100%の段。
  float GetWhiteLedIntensity(int brightnessPercent)
  {
    if(brightnessPercent <= ns_BRIGHTNESS_LOW_PERCENT)return ns_WHITE_LED_30_INTENSITY;
    if(brightnessPercent <= ns_BRIGHTNESS_MEDIUM_PERCENT)return ns_WHITE_LED_50_INTENSITY;
    return ns_WHITE_LED_100_INTENSITY;
  }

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
    light.intensity = ns_NIGHT_SKY_INTENSITY;
    return light;
  }
}

//========= 計算関数=========
// 部屋の光の設定から、光の設定を求める。
SHADOW_LIGHT_SETTINGS ShadowDioramaRoomLight::Calculate(const ROOM_LIGHT_SETTINGS& settings)
{
  // 種類ごとの設定を求める。常夜灯と夜空は、強さ固定。白いLEDは、明るさの段で、強さが決まる。
  SHADOW_LIGHT_SETTINGS light{};
  switch(settings.mode){
  case e_ROOM_LIGHT_MODE::e_WARM:
  light = MakeCeilingLight(ns_NIGHT_LAMP_COLOR,ns_NIGHT_LAMP_INTENSITY);
  break;
  case e_ROOM_LIGHT_MODE::e_NIGHT_SKY:
  light = MakeNightSkyLight();
  break;
  default:
  light = MakeCeilingLight(ns_WHITE_LED_COLOR,GetWhiteLedIntensity(settings.brightnessPercent));
  break;
  }

  // OFFなら、強さ0。
  if(!settings.isOn){
    light.intensity = 0.0f;
  }
  return light;
}

// 部屋の光の回り込みの明るさを求める。
XMFLOAT3 ShadowDioramaRoomLight::CalculateBounce(const SHADOW_LIGHT_SETTINGS& roomLight)
{
  const float scale = roomLight.intensity * ns_BOUNCE_RATIO;
  return XMFLOAT3{roomLight.color.x * scale,roomLight.color.y * scale,roomLight.color.z * scale};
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