// 影付きの静的モデル用のVertex Shader。頂点と法線を、Local空間からWorld空間、光と同じ座標系のClip空間へ変換する。
// 出力は、Pixel Shader（ShadowLitPS）が、光の計算・影の判定に使う、ワールド空間の位置と法線を含む。
// 頂点入力は、位置・法線・UVの3つ。ボーンによる変形はしない（スキニングのモデルは、SkinnedVSを使う）。

//========= 共通Shaderインクルード=========
#include "ShaderCommon.hlsl"

//========= Vertex Shader入力=========
// 影付きの静的モデルの頂点入力。位置・法線・UVを、Slot0の頂点単位データとして読む。
struct ShadowLitVSInput
{
  // Local空間の3成分頂点座標。
  float3 position: POSITION;
  // Local空間の法線。単位ベクトル。
  float3 normal: NORMAL;
  // 頂点の2成分Texture座標。
  float2 uv: TEXCOORD0;
};

//========= Vertex Shader出力=========
// Pixel Shaderへ渡す、座標・色・UV・ワールド空間の法線と位置。
struct ShadowLitVSOutput
{
  // Clip空間の同次座標。
  float4 position: SV_POSITION;
  // ObjectのRGBA色。
  float4 color: COLOR0;
  // タイリング倍率を反映したUV。
  float2 uv: TEXCOORD0;
  // ワールド空間の法線。補間されるため、Pixel Shaderで、正規化し直す。
  float3 worldNormal: TEXCOORD1;
  // ワールド空間の位置。Pixel Shaderで、光との距離・角度・影の判定に使う。
  float3 worldPosition: TEXCOORD2;
};

//========= Vertex Shaderエントリーポイント=========
// Local頂点と法線を、World、Clipの順に変換する。色とタイリング済みUVを返す。
// input: 影付きの静的モデルの頂点情報。
// 戻り値: ラスタライズに使う座標と、Pixel Shaderへ渡す色・UV・ワールドの法線と位置。
ShadowLitVSOutput main(ShadowLitVSInput input)
{
  ShadowLitVSOutput output;

  // 行ベクトル形式の既存mul順を保ち、Local座標をWorld座標、Clip座標へ変換する。
  const float4 worldPosition = mul(float4(input.position,1.0f),worldMatrix);
  output.position = mul(worldPosition,viewProjectionMatrix);
  output.worldPosition = worldPosition.xyz;

  // 法線は、移動を含めず、Worldの回転だけを掛けて正規化する（拡大は、全軸同じ前提。SkinnedVSと同じ）。
  output.worldNormal = normalize(mul(float4(input.normal,0.0f),worldMatrix).xyz);

  // Object色はそのまま渡し、UVだけMaterialのタイリング倍率を反映する。
  output.color = color;
  output.uv = input.uv * uvTiling;
  return output;
}
