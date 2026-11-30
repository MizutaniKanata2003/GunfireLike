#include "../H/ShadowDioramaRoomLight.h"

// 部屋の光の、種類ごとの設定値と、回り込み・モニターの倍率の計算と、明るさの割合・種類の切替と、設定の補間を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::min・std::clampで、補間の進み具合と、倍率を、範囲内へ収める。
#include <cmath> // std::sqrtで、強さを、明るさの平方根へ変換して補間する。

// 部屋の光の種類ごとの設定値をまとめる。
namespace
{
  //========= 光の強さと範囲の関係=========
  // 天井の光1つ分の、強さ・円錐・射程。弱い光ほど、円錐が狭く、射程が短い（遠くまで届かない）。
  struct CEILING_LEVEL
  {
    // 光の強さ。
    float intensity{};
    // 円錐の内側と外側の半角。単位は度。
    float innerConeDegrees{};
    float outerConeDegrees{};
    // 光の射程。単位はワールド距離。
    float range{};
  };

  // 光の強さは、次の順で固定する。値を変える時も、この順を守ること。
  // 白いLED100%(3.4) > 白いLED50%(2.1) > 白いLED30%(1.6) > デスクライト(1.5。ShadowDioramaScene) > モニター(0.5。ShadowDioramaLayout) > 常夜灯(0.3) > 夜空(0.2)。
  // 100%は、部屋全体と壁の上まで、届く。50%は、床と壁の中ほどまで。30%は、床と壁の下のほうまで届き、光から遠いほど、暗くなる。
  const CEILING_LEVEL ns_WHITE_LED_100_LEVEL{2.1f,30.0f,62.0f,20.0f};
  const CEILING_LEVEL ns_WHITE_LED_50_LEVEL{1.6f,25.0f,55.0f,17.0f};
  const CEILING_LEVEL ns_WHITE_LED_30_LEVEL{1.2f,20.0f,48.0f,15.0f};
  //常夜灯は、円錐と射程は、LED 50%と同じ広さで、光の強さが、とても低い。
  const CEILING_LEVEL ns_NIGHT_LAMP_LEVEL{0.3f,30.0f,62.0f,20.0f};
  // 白いLEDの明るさの段の、境目。単位は百分率。この値以下は、その段。
  constexpr int ns_BRIGHTNESS_MAX_PERCENT = 100;
  constexpr int ns_BRIGHTNESS_MEDIUM_PERCENT = 50;
  constexpr int ns_BRIGHTNESS_LOW_PERCENT = 30;

  //========= 回り込み・モニターの倍率の設定=========
  // 部屋の光の、色×強さへ掛ける、回り込みの割合。大きいほど、部屋の光が強い時に、影の中が明るくなり、他の光の影が薄くなる。
  constexpr float ns_BOUNCE_RATIO = 0.22f;
  // モニターの光を弱め始める部屋の光の強さと、最も弱める強さ。この範囲で、倍率が、1から最小の倍率へ、滑らかに下がる。白いLED30%（1.6）は、中ほど。
  constexpr float ns_MONITOR_DIM_START_INTENSITY = 0.8f;
  constexpr float ns_MONITOR_DIM_END_INTENSITY = 2.1f;
  // モニターの光の倍率の最小。部屋の光が、終わりの強さ以上の時の値。
  constexpr float ns_MONITOR_MINIMUM_SCALE = 0.1f;

  //========= 補間の設定=========
  // 明るさ・ON/OFFの切り替えにかかる時間と、種類の切り替え（消えてから点く）にかかる時間。単位は秒。
  constexpr float ns_BLEND_SECONDS = 4.0f;
  constexpr float ns_MODE_BLEND_SECONDS = 6.0f;
  // 2段階の補間で、前半（消える）と後半（点く）の境目。進み具合の、この値まで、前半。
  constexpr float ns_PHASE_BOUNDARY = 0.5f;

  //========= 天井の光の設定（白いLED・常夜灯で共通）=========
  // 光の位置。部屋の中心の、天井の少し下。部屋の高さは、ShadowDioramaSceneの設定（8）で、そのすぐ下に置く。
  const XMFLOAT3 ns_CEILING_POSITION{0.0f,7.8f,0.0f};
  // 光の向き。ほぼ真下。真下に近い向きの計算が不安定にならないよう、わずかに傾ける。
  const XMFLOAT3 ns_CEILING_DIRECTION{0.0f,-1.0f,0.05f};
  // 白いLEDの色。昼白色〜昼光色のLED。わずかに青みのある白。
  const XMFLOAT3 ns_WHITE_LED_COLOR{0.96f,0.98f,1.0f};
  // 常夜灯の色。寝る時に点ける、橙色の、暗い光。
  const XMFLOAT3 ns_NIGHT_LAMP_COLOR{1.0f,0.60f,0.28f};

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
  // 光の強さ（固定）と、色。青白い、月明かり。
  constexpr float ns_NIGHT_SKY_INTENSITY = 0.2f;
  const XMFLOAT3 ns_NIGHT_COLOR{0.55f,0.68f,1.0f};

  // 白いLEDの、明るさの段に対応する、強さと範囲を返す。
  // brightnessPercent: 明るさの割合。30以下は30%の段、50以下は50%の段、それ以外は100%の段。
  const CEILING_LEVEL& GetWhiteLedLevel(int brightnessPercent)
  {
    if(brightnessPercent <= ns_BRIGHTNESS_LOW_PERCENT)return ns_WHITE_LED_30_LEVEL;
    if(brightnessPercent <= ns_BRIGHTNESS_MEDIUM_PERCENT)return ns_WHITE_LED_50_LEVEL;
    return ns_WHITE_LED_100_LEVEL;
  }

  // 天井の光（白いLED・常夜灯）の設定を作る。
  // color: 光の色。
  // level: 光の強さ・円錐・射程。
  SHADOW_LIGHT_SETTINGS MakeCeilingLight(const XMFLOAT3& color,const CEILING_LEVEL& level)
  {
    SHADOW_LIGHT_SETTINGS light{};
    light.position = ns_CEILING_POSITION;
    light.direction = ns_CEILING_DIRECTION;
    light.innerConeDegrees = level.innerConeDegrees;
    light.outerConeDegrees = level.outerConeDegrees;
    light.range = level.range;
    light.color = color;
    light.intensity = level.intensity;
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

  // 2つの値を、割合で補間する。
  // from: 割合0の値。
  // to: 割合1の値。
  // ratio: 割合。0〜1。
  float Lerp(float from,float to,float ratio)
  {
    return from + (to - from) * ratio;
  }

  // 2つの3次元ベクトルを、割合で補間する。
  XMFLOAT3 LerpVector(const XMFLOAT3& from,const XMFLOAT3& to,float ratio)
  {
    return XMFLOAT3{Lerp(from.x,to.x,ratio),Lerp(from.y,to.y,ratio),Lerp(from.z,to.z,ratio)};
  }

  // 光の強さを、見た目の変化が一定になるよう、明るさの平方根で補間する。直接、強さを補間すると、明るい間は変化が分かりにくく、暗い所で急に変わって見えるため。
  // from: 割合0の強さ。
  // to: 割合1の強さ。
  // ratio: 割合。0〜1。
  float LerpIntensity(float from,float to,float ratio)
  {
    const float root = Lerp(std::sqrt(from),std::sqrt(to),ratio);
    return root * root;
  }

  // 補間の進み具合を、始まりと終わりをゆるやかにした割合へ変える（smoothstep）。
  // progress: 進み具合。0〜1。
  float Ease(float progress)
  {
    return progress * progress * (3.0f - 2.0f * progress);
  }

  // 2つの光の設定を、割合で補間する。位置・向き・円錐・射程・色・強さを、それぞれ補間する。向きは、補間後に、ShadowLightが正規化する。近方Clip距離は、目標の値。
  // from: 割合0の設定。
  // to: 割合1の設定。
  // ratio: 割合。0〜1。
  SHADOW_LIGHT_SETTINGS LerpLight(const SHADOW_LIGHT_SETTINGS& from,const SHADOW_LIGHT_SETTINGS& to,float ratio)
  {
    SHADOW_LIGHT_SETTINGS light = to;
    light.position = LerpVector(from.position,to.position,ratio);
    light.direction = LerpVector(from.direction,to.direction,ratio);
    light.innerConeDegrees = Lerp(from.innerConeDegrees,to.innerConeDegrees,ratio);
    light.outerConeDegrees = Lerp(from.outerConeDegrees,to.outerConeDegrees,ratio);
    light.range = Lerp(from.range,to.range,ratio);
    light.color = LerpVector(from.color,to.color,ratio);
    light.intensity = LerpIntensity(from.intensity,to.intensity,ratio);
    return light;
  }
}

//========= 計算関数=========
// 部屋の光の設定から、光の設定を求める。
SHADOW_LIGHT_SETTINGS ShadowDioramaRoomLight::Calculate(const ROOM_LIGHT_SETTINGS& settings)
{
  // 種類ごとの設定を求める。常夜灯と夜空は、固定。白いLEDは、明るさの段で、強さと範囲が決まる。
  SHADOW_LIGHT_SETTINGS light{};
  switch(settings.mode){
  case e_ROOM_LIGHT_MODE::e_WARM:
  light = MakeCeilingLight(ns_NIGHT_LAMP_COLOR,ns_NIGHT_LAMP_LEVEL);
  break;
  case e_ROOM_LIGHT_MODE::e_NIGHT_SKY:
  light = MakeNightSkyLight();
  break;
  default:
  light = MakeCeilingLight(ns_WHITE_LED_COLOR,GetWhiteLedLevel(settings.brightnessPercent));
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

// 部屋の光の強さに応じた、モニターの光の倍率を求める。
float ShadowDioramaRoomLight::CalculateMonitorScale(float roomIntensity)
{
  // 範囲の中の位置を、滑らかな割合にして、1から最小の倍率まで、下げる。
  const float ratio = std::clamp((roomIntensity - ns_MONITOR_DIM_START_INTENSITY) / (ns_MONITOR_DIM_END_INTENSITY - ns_MONITOR_DIM_START_INTENSITY),0.0f,1.0f);
  return Lerp(1.0f,ns_MONITOR_MINIMUM_SCALE,Ease(ratio));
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

//========= 補間の関数=========
// 補間なしで、設定を、今の設定にする。
void ShadowDioramaRoomLight::Reset(ROOM_LIGHT_BLEND& blend,const ROOM_LIGHT_SETTINGS& settings)
{
  blend.to = Calculate(settings);
  blend.from = blend.to;
  blend.current = blend.to;
  blend.progress = 1.0f;
  blend.mode = settings.mode;
  blend.isTwoPhase = false;
}

// 今の設定から、新しい目標へ、補間を始める。
void ShadowDioramaRoomLight::Start(ROOM_LIGHT_BLEND& blend,const ROOM_LIGHT_SETTINGS& target)
{
  // 種類が変わる切替は、今の光が消えてから、新しい光が点く、2段階にする。
  blend.from = blend.current;
  blend.to = Calculate(target);
  blend.progress = 0.0f;
  blend.isTwoPhase = target.mode != blend.mode;
  blend.mode = target.mode;
}

// 補間を進め、今の設定を求める。
void ShadowDioramaRoomLight::Advance(ROOM_LIGHT_BLEND& blend,float deltaTime)
{
  if(!IsBlending(blend))return;

  // 進み具合を、経過時間の分だけ進め、1までに収める。
  blend.progress = std::min(blend.progress + deltaTime / (blend.isTwoPhase ? ns_MODE_BLEND_SECONDS : ns_BLEND_SECONDS),1.0f);

  // 1段階: 位置・向き・色・範囲・強さを、今の設定から目標へ、同時に補間する。
  if(!blend.isTwoPhase){
    blend.current = LerpLight(blend.from,blend.to,Ease(blend.progress));
    return;
  }

  // 2段階の前半: 今の設定のまま、強さだけを、0へ下げる。後半: 新しい設定へ入れ替え、強さを、0から目標へ上げる。
  if(blend.progress < ns_PHASE_BOUNDARY){
    blend.current = blend.from;
    blend.current.intensity = LerpIntensity(blend.from.intensity,0.0f,Ease(blend.progress / ns_PHASE_BOUNDARY));
    return;
  }
  blend.current = blend.to;
  blend.current.intensity = LerpIntensity(0.0f,blend.to.intensity,Ease((blend.progress - ns_PHASE_BOUNDARY) / (1.0f - ns_PHASE_BOUNDARY)));
}

// 補間の途中かを返す。
bool ShadowDioramaRoomLight::IsBlending(const ROOM_LIGHT_BLEND& blend)
{
  return blend.progress < 1.0f;
}