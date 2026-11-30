#pragma once

// 影付きの描画で使う、複数の光の位置・向き・色・影の設定を、Shaderへ転送するCPU側のデータ型を定義する。
// ShadowLitPS.hlslのcbuffer（b6）と、フィールドの順・型・バイト幅を対応させる。
// 値の計算・Resource生成・更新・Bindは行わない。利用側が値を準備し、行列は転置して格納する。
// GraphicsConstants.hの既存の型（CAMERA_CONSTANTS・LIGHT_CONSTANTSなど）は、変更せず、ここへ新しい型を分けて定義する。

//========= C++標準ライブラリ インクルード=========
#include <cstddef> // offsetofで、各フィールドのバイト位置を、HLSLの配置と照合する。

//========= Framework インクルード=========
#include "Framework/Etc/H/MathTypes.h"

// 影付きの光の数の上限をまとめる。
namespace SHADOW_LIGHT
{
  // 1つの場面で、同時に扱える影付きの光の最大数。デスクライト1灯とモニター2灯と、部屋の光1灯の、計4灯。
  // 変更すると、ShadowCommon.hlslとShadowLitPS.hlslの配列・繰り返しの数と、シャドウマップ用のSRVのslot（t4〜）の数も、同時に変える必要がある。
  inline constexpr unsigned int ns_MAX_LIGHT_COUNT = 4;
}

//========= 光1灯の転送データ=========
// 影付きのSpot光1灯の設定。128バイト。HLSLでは、16バイトの行4つ + 行列1つ（行4つ）として並ぶ。
// Spotの円錐の内外は、角度ではなく、角度のcosineで受け取り、Shaderの角度計算を省く。
struct SHADOW_LIGHT_CONSTANTS final
{
  //========= 光の空間への変換=========
  // ワールド座標を、光から見たClip座標へ変換する、View*Projectionの合成行列。転置して格納する契約。
  // 本描画で、画素の位置をシャドウマップのUVと深度へ変換するために使う。{}は全成分0で、単位行列ではない。
  XMFLOAT4X4 lightViewProjectionMatrix{};

  //========= 位置と射程=========
  // 光のワールド座標。単位はワールド距離。Spotの減衰計算と、画素への向きの計算に使う。
  XMFLOAT3 position{};
  // 光が届く最大距離。単位はワールド距離。この距離で、明るさが0になるように減衰させる。0以下は、減衰計算を行わない。
  float range{};

  //========= 向きと円錐の内側=========
  // 光が進む向きの単位ベクトル。ワールド座標。利用側が正規化して渡す。
  XMFLOAT3 direction{0.0f,-1.0f,0.0f};
  // 円錐の内側の角度のcosine。この値以上（中心に近い）の範囲では、減衰なしで最大の明るさになる。
  float innerConeCos{1.0f};

  //========= 色と強さ=========
  // 光のRGB色。各成分は0以上。色空間変換や範囲制限は行わない。
  XMFLOAT3 color{1.0f,1.0f,1.0f};
  // 光の強さの倍率。単位なし。色へ掛ける。0なら、この光は何も照らさない。
  float intensity{1.0f};

  //========= 円錐の外側と影の設定=========
  // 円錐の外側の角度のcosine。この値未満の範囲は、光が届かない。innerConeCos以下の値にする。
  float outerConeCos{0.0f};
  // 影の判定で、画素の深度から引くバイアス。シャドウマップの深度の単位（0〜1）。影の縞（Shadow acne）を抑える。
  float depthBias{0.0005f};
  // シャドウマップの1画素の大きさ。UV単位（1 / 解像度）。PCFで、周囲の画素を読む間隔に使う。
  float shadowTexelSize{1.0f / 2048.0f};
  // この光が影を落とすか。0で影なし、1で影あり。HLSLのuintと同じ4バイト。boolへ変えると転送型が変わるため、この型を維持する。
  unsigned int isShadowEnabled{};
};

//========= 場面全体の光の転送データ=========
// 影付きの光の配列と、環境光、有効な光の数。528バイト。ShadowLitPS.hlslのcbuffer（b6）に対応する。
struct SHADOW_SCENE_CONSTANTS final
{
  //========= 光の配列=========
  // 光の設定。添字は、シャドウマップのSRVの番号（t4 + 添字）と対応する。lightCountを超える要素は、使わない。
  SHADOW_LIGHT_CONSTANTS lights[SHADOW_LIGHT::ns_MAX_LIGHT_COUNT]{};

  //========= 環境光と光の数=========
  // 影の中も含めた、全体に加える環境光のRGB色。暗い部屋では、小さな値にする。
  XMFLOAT3 ambientColor{0.02f,0.02f,0.04f};
  // lights配列のうち、有効な光の数。0〜ns_MAX_LIGHT_COUNT。Shaderは、この数だけ繰り返す。
  unsigned int lightCount{};
};

//========= 転送サイズ・配置の検証=========
// 総サイズとフィールドの位置を、コンパイル時に検証する。HLSLの配置との照合は、ShadowLitPS.hlslの宣言側でも行う。
// 条件不成立は、実行時の失敗分岐ではなく、コンパイル時のエラー。
static_assert(sizeof(SHADOW_LIGHT_CONSTANTS) == 128,"SHADOW_LIGHT_CONSTANTSは128バイトである必要があります。");
static_assert(offsetof(SHADOW_LIGHT_CONSTANTS,position) == 64,"positionは行列の直後（64バイト目）である必要があります。");
static_assert(offsetof(SHADOW_LIGHT_CONSTANTS,direction) == 80,"directionは80バイト目である必要があります。");
static_assert(offsetof(SHADOW_LIGHT_CONSTANTS,color) == 96,"colorは96バイト目である必要があります。");
static_assert(offsetof(SHADOW_LIGHT_CONSTANTS,outerConeCos) == 112,"outerConeCosは112バイト目である必要があります。");
static_assert(sizeof(SHADOW_SCENE_CONSTANTS) == 528,"SHADOW_SCENE_CONSTANTSは528バイトである必要があります。");
static_assert(offsetof(SHADOW_SCENE_CONSTANTS,ambientColor) == 512,"ambientColorは光の配列の直後（512バイト目）である必要があります。");