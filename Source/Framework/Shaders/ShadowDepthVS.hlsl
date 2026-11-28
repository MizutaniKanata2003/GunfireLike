// 影の深度パス用のVertex Shader。頂点を、光から見たClip空間へ変換するだけで、色・UV・法線は出力しない。
// Pixel Shaderは使わず、深度だけをシャドウマップへ書く（ShadowPass::BeginがPixel Shaderをnullptrにする）。
// 光のView*Projection行列は、カメラ用のb0（CameraConstants）へ、呼出側が書き込んで渡す。Object用のb1のワールド行列は、通常の描画と同じ。
// 頂点入力は、位置のPOSITIONだけを使う。Input Layoutは、法線・UVを含む本描画用と共用してよい（使わない属性は無視される）。

//========= 共通Shaderインクルード=========
#include "ShaderCommon.hlsl"

//========= Vertex Shader入力=========
// 深度パスで使う、頂点の位置だけの入力。
struct ShadowDepthVSInput
{
  // Local空間の3成分頂点座標。
  float3 position: POSITION;
};

//========= Vertex Shaderエントリーポイント=========
// Local頂点を、World、光のClipの順に変換する。行ベクトル形式の既存mul順を保つ。
// input: 頂点の位置。
// 戻り値: 光から見たClip空間の同次座標。ラスタライズ後の深度が、シャドウマップへ書き込まれる。
float4 main(ShadowDepthVSInput input): SV_POSITION
{
  // Local座標を、Object行列でWorld座標へ変換し、b0に入っている光のView*Projection行列でClip座標へ変換する。
  const float4 worldPosition = mul(float4(input.position,1.0f),worldMatrix);
  return mul(worldPosition,viewProjectionMatrix);
}
