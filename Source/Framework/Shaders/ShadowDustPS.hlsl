// ほこり（光の粒）用のPixel Shader。粒の板を、丸く柔らかい光の粒として、半透明に描く。チンダル現象の見た目を作る。
// 粒の明るさは、粒の位置で、全ての光（最大4灯）のSpotの減衰と、シャドウマップの影の判定を掛けて、足し合わせて求める。光が届かない所や、影の中では、粒は見えない。
// 粒の色は、届いた光の色（複数の光が混ざる時は、その混ざった色）。光を受けた粒が、光を散らす様子を、Lambertを使わずに、全方向へ同じ強さで散らす近似にする。
// ShadowLitVSの出力を使う。b6（影付きの光の定数）とt4〜t7（シャドウマップ）が、接続されている前提。

//========= 共通Shaderインクルード=========
#include "ShaderCommon.hlsl"
#include "ShadowCommon.hlsl"

//========= 粒の設定=========
// 届いた光の強さへ掛ける倍率。大きいほど、光の弱い所の粒も、はっきり見える。
static const float dustGain = 1.2f;
// 光の強さが、この値以下の粒は、描かずに捨てる。暗闇の粒を、無駄に重ねないための値。
static const float dustMinimumLight = 0.002f;

//========= Pixel Shader入力=========
// ShadowLitVSの出力と対応する。
struct ShadowDustPSInput
{
  // ラスタライズ後の画面座標。
  float4 position : SV_POSITION;
  // ObjectのRGBA色。Alphaが、またたきの明るさ（0〜1）。
  float4 color : COLOR0;
  // UV。板の中の位置（0〜1）。中心が(0.5,0.5)。
  float2 uv : TEXCOORD0;
  // ワールド空間の法線。使わない。
  float3 worldNormal : TEXCOORD1;
  // ワールド空間の位置。光の判定に使う。
  float3 worldPosition : TEXCOORD2;
};

//========= Pixel Shaderエントリーポイント=========
// 届いた光の色と、粒の丸い形・またたきを掛けた、半透明の色を返す。
// input: ラスタライズにより補間された色・UV・位置。
// 戻り値: 光の色と、半透明の濃さ。
float4 main( ShadowDustPSInput input ) : SV_TARGET
{
  // 有効な光の数だけ、その位置に届く光（色×強さ×Spotの減衰×影）を足す。ループは展開し、光の番号を定数にして、シャドウマップの選択を確定させる。
  float3 scattered = float3( 0.0f, 0.0f, 0.0f );
  [unroll]
  for ( int lightIndex = 0; lightIndex < 4; ++lightIndex )
  {
    if ( lightIndex >= (int)lightCount )
    {
      continue;
    }
    const ShadowLightData light = lights[lightIndex];
    scattered += light.color * light.intensity * CalcSpotAttenuation( light, input.worldPosition ) * CalcShadowFactor( lightIndex, input.worldPosition );
  }

  // 光が届いていない粒は、描かない。届いていれば、混ざった光の色（最大成分を1にそろえた色）と、強さ（最大成分）へ分ける。
  const float peak = max( max( scattered.r, scattered.g ), scattered.b );
  clip( peak - dustMinimumLight );
  const float3 color = scattered / peak;

  // 板の中心ほど濃い、丸く柔らかい形にする。粒の濃さは、光の強さと、またたきの明るさを掛けた値。
  const float2 centered = input.uv * 2.0f - 1.0f;
  const float roundness = saturate( 1.0f - dot( centered, centered ) );
  const float alpha = saturate( peak * dustGain ) * roundness * roundness * input.color.a;
  return float4( color, alpha );
}