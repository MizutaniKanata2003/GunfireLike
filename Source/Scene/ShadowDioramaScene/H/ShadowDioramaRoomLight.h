#pragma once

// 部屋の光（天井の白いLEDの光・天井の常夜灯の光・窓から差す夜空の光）の、設定値の型と、光の設定を求める関数と、切り替え時の補間を提供する。
// 部屋の光は、影を落とすSpot光1灯として扱い、ON/OFF・種類（白いLED・常夜灯・夜空）を切り替えられる。明るさ（100%・50%・30%）を変えられるのは、白いLEDだけ。常夜灯と夜空は、明るさ固定。
// 光の強さの関係は、次の順で固定する: 白いLED100% > 白いLED50% > 白いLED30% > デスクライト > モニター（PCの光） > 常夜灯 > 夜空。
// 光が弱いほど、光の届く範囲（射程と円錐）も狭くなる。白いLED100%は、部屋全体と壁の上まで届き、30%は、床と壁の下のほうまで届く。
// 切り替えは、時間をかけて滑らかに変わる（ROOM_LIGHT_BLEND）。明るさ・ON/OFFの切替は、同じ光の強さと範囲が、変わる。種類の切替は、今の光が消えてから、新しい光が点く（2段階）。強さは、見た目の変化が一定になるよう、明るさの平方根で補間する。
// 変わっている間は、IsBlendingがtrueになり、呼出側は、次の切替を受け付けない。
// 部屋の光が強いほど、部屋の壁・床・机で光が回り込み、他の光の影が薄くなる。この回り込みの量（CalculateBounce）と、モニターの光を弱める倍率（CalculateMonitorScale）も、ここで求める。
// 値から、光の設定を計算して返すだけで、光への反映・影のResource・描画・入力は担当しない。状態は、呼出側が持つROOM_LIGHT_BLENDだけ。

//========= Framework インクルード=========
#include "Framework/DirectX/H/ShadowLight.h"
#include "Framework/Etc/H/MathTypes.h"

// 部屋の光の種類。
enum class e_ROOM_LIGHT_MODE
{
  e_WHITE_LED, // 部屋の中心の天井から、真下へ広がる、白いLEDの光。既定。明るさを、100%・50%・30%に変えられる。
  e_WARM,      // 同じ天井の位置から、日本の家庭で、寝る時に点ける、常夜灯（橙色の、暗い光）。明るさは固定。
  e_NIGHT_SKY  // 入口側（カメラの後ろ側）の壁の窓から、机へ向かって差す、青白い夜空の光。明るさは固定。
};

// 部屋の光の、切り替えられる設定。切り替えの目標の値。
struct ROOM_LIGHT_SETTINGS
{
  // 光がONか。falseなら、部屋の光は何も照らさない。既定はOFF（暗い部屋を基準にするため）。
  bool isOn{};
  // 光の種類。
  e_ROOM_LIGHT_MODE mode{e_ROOM_LIGHT_MODE::e_WHITE_LED};
  // 白いLEDの明るさの割合。単位は百分率。100・50・30のいずれか。他の値は、近い段（30以下は30、50以下は50、それ以外は100）として扱う。常夜灯と夜空では、使わない。
  int brightnessPercent{100};
};

// 光の設定の切り替え中の補間の状態。呼出側が所有し、Reset・Start・Advanceで更新する。
struct ROOM_LIGHT_BLEND
{
  // 補間の開始の設定。Startの時点の、今の設定。
  SHADOW_LIGHT_SETTINGS from{};
  // 補間の目標の設定。
  SHADOW_LIGHT_SETTINGS to{};
  // 今の設定。fromとtoの間を、補間した値。ShadowLightへ渡す。
  SHADOW_LIGHT_SETTINGS current{};
  // 補間の進み具合。0〜1。1で、補間が終わり、currentはtoと同じ。
  float progress{1.0f};
  // 今の（または目標の）光の種類。種類が変わる切替かの判断に使う。
  e_ROOM_LIGHT_MODE mode{e_ROOM_LIGHT_MODE::e_WHITE_LED};
  // 2段階の補間か。trueなら、前半で今の光を消し、後半で新しい光を点ける。種類が変わる切替の時だけ、true。
  bool isTwoPhase{};
};

// 部屋の光の設定から、光の設定を求める静的関数と、補間の関数。
class ShadowDioramaRoomLight final
{
public:
  //========= 計算関数=========
  // 部屋の光の設定から、ShadowLightへ渡す設定を求める。強さ・射程・円錐は、種類（白いLEDは、明るさの段）ごとに決まった値。OFFなら、強さは0。
  // settings: 部屋の光の設定。
  // 戻り値: 光の設定。位置・向き・円錐・射程・色・強さを、全て埋めた値。
  [[nodiscard]] static SHADOW_LIGHT_SETTINGS Calculate(const ROOM_LIGHT_SETTINGS& settings);
  // 部屋の光が、部屋の中で回り込んで、全体に加える明るさ（環境光へ足す色）を求める。光の色に、強さと、一定の割合を掛けた値。光が強いほど、他の光の影の中が、明るくなる。OFFなら、黒。
  // roomLight: ShadowLightへ渡している、部屋の光の設定（補間中なら、補間の途中の値）。
  // 戻り値: 環境光へ足す、RGBの色。
  [[nodiscard]] static XMFLOAT3 CalculateBounce(const SHADOW_LIGHT_SETTINGS& roomLight);
  // 部屋の光の強さに応じた、モニターの光へ掛ける倍率（0〜1）を求める。部屋の光が弱い間は1（そのまま）で、白いLED30%程度で、少し弱め、50%以上で、ほとんど壁を照らさない値になる。
  // roomIntensity: 部屋の光の今の強さ（補間中なら、途中の値）。
  // 戻り値: モニターの光の強さへ掛ける倍率。
  [[nodiscard]] static float CalculateMonitorScale(float roomIntensity);
  // 明るさの割合を、100→50→30→100の順に、1つ進めた値を返す。キー操作で切り替える時に使う。
  // brightnessPercent: 今の割合。100・50以外の値は、100として扱う。
  [[nodiscard]] static int GetNextBrightnessPercent(int brightnessPercent);
  // 光の種類を、白いLED→常夜灯→夜空→白いLEDの順に、1つ進めた種類を返す。キー操作で切り替える時に使う。
  // mode: 今の種類。
  [[nodiscard]] static e_ROOM_LIGHT_MODE GetNextMode(e_ROOM_LIGHT_MODE mode);

  //========= 補間の関数=========
  // 補間なしで、設定を、今の設定にする。補間は終わった状態。最初の設定に使う。
  // blend: 更新する補間の状態。
  // settings: 設定する、部屋の光の設定。
  static void Reset(ROOM_LIGHT_BLEND& blend,const ROOM_LIGHT_SETTINGS& settings);
  // 今の設定から、新しい目標へ、補間を始める。進み具合は0へ戻る。種類が変わる場合は、2段階の補間になる。
  // blend: 更新する補間の状態。
  // target: 目標の、部屋の光の設定。
  static void Start(ROOM_LIGHT_BLEND& blend,const ROOM_LIGHT_SETTINGS& target);
  // 補間を、経過時間の分だけ進め、今の設定を求める。補間が終わっていれば、何もしない。
  // blend: 更新する補間の状態。
  // deltaTime: 経過時間。単位は秒。
  static void Advance(ROOM_LIGHT_BLEND& blend,float deltaTime);
  // 補間の途中かを返す。途中の間は、次の切替を受け付けない。
  // blend: 確認する補間の状態。
  [[nodiscard]] static bool IsBlending(const ROOM_LIGHT_BLEND& blend);

private:
  //========= 生成禁止関数=========
  // 状態を持たず、静的関数だけを使用するため構築を禁止する。
  ShadowDioramaRoomLight() = delete;
};