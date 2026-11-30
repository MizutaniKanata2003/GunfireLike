// 光の筋用のPixel Shader。デスクライトのSpot光（光0）の光の筋を、半透明の円錐の殻として描く。霧の中で、光が見えるような見た目にする。
// 殻の各画素の濃さは、その位置の、Spotの減衰（円錐の内外・射程）と、シャドウマップの影の判定を掛けて求める。光が届かない所や、影の中には、光の筋が出ない。
// 円錐の頂点（光の位置）から底面へ向かうにつれて、少しずつ薄くする（UVのVが、頂点で0、底面で1）。色は、光の色。
// ShadowLitVSの出力を使う。b6（影付きの光の定数）とt4（光0のシャドウマップ）が、接続されている前提。

//========= 共通Shaderインクルード=========
#include "ShaderCommon.hlsl"
#include "ShadowCommon.hlsl"

//========= 光の筋の設定=========
// 円錐の底面での、濃さの割合。頂点での濃さを1とした時の値。
static const float beamEndRatio = 0.2f;

//========= Pixel Shader入力=========
// ShadowLitVSの出力と対応する。
struct ShadowBeamPSInput
{
  // ラスタライズ後の画面座標。
  float4 position: SV_POSITION;
  // ObjectのRGBA色。Alphaが、殻1枚分の基本の濃さ。
  float4 color: COLOR0;
  // UV。Vが、円錐の頂点から底面への位置（0〜1）。
  float2 uv: TEXCOORD0;
  // ワールド空間の法線。使わない。
  float3 worldNormal: TEXCOORD1;
  // ワールド空間の位置。減衰と、影の判定に使う。
  float3 worldPosition: TEXCOORD2;
};

//========= Pixel Shaderエントリーポイント=========
// 光の色と、減衰・影・長さに沿った減衰を掛けた濃さを返す。
// input: ラスタライズにより補間された色・UV・位置。
// 戻り値: 光の色と、半透明の濃さ。
float4 main(ShadowBeamPSInput input): SV_TARGET
{
  // 光0の、Spotの減衰と、影（光が当たる割合）を求める。
  const ShadowLightData light = lights[0];
  const float attenuation = CalcSpotAttenuation(light,input.worldPosition);
  const float shadowFactor = CalcShadowFactor(0,input.worldPosition);

  // 頂点から底面へ向かって、1から一定の割合へ、薄くする。殻1枚分の濃さに、全てを掛ける。
  const float lengthFade = lerp(1.0f,beamEndRatio,saturate(input.uv.y));
  return float4(light.color,input.color.a * attenuation * shadowFactor * lengthFade);
}
