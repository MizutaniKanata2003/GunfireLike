// シャドウマップ（R32_FLOATの深度）を、見える濃淡の画像として表示するPixel Shader。
// 透視投影の深度は1.0付近に集中して、そのままでは差が見えない。そのため、深度を光からの距離へ戻し、遠方距離で割って、0〜1の濃さにする。近いほど暗く、遠いほど明るい。
// 何も描かれていない画素（深度が1.0）は、区別のために、青で表示する。

//========= 定数Buffer=========
// 深度を距離へ戻すための、光の近・遠のClip距離。CPU側のDEPTH_VIEW_CONSTANTS（16バイト）に対応する。
cbuffer DepthViewConstants: register(b0)
{
  // 光のProjectionの近方Clip距離。ShadowLightの設定の値。
  float nearPlane;
  // 光のProjectionの遠方Clip距離。ShadowLightの設定の射程の値。
  float farPlane;
  // 16バイト境界へ合わせる詰め物。
  float2 padding;
};

//========= Texture=========
// 表示するシャドウマップ。R32_FLOATの深度。Loadで読むため、Samplerは使わない。
Texture2D<float> depthTexture: register(t0);

//========= Pixel Shader入力=========
// DepthViewVSの出力と対応する。
struct DepthViewPSInput
{
  // ラスタライズ後の画面座標。
  float4 position: SV_POSITION;
  // Viewport内の0〜1のUV。
  float2 uv: TEXCOORD0;
};

//========= Pixel Shaderエントリーポイント=========
// 深度を読み、光からの距離に応じた灰色（何も描かれていない画素は青）を返す。
// input: ラスタライズにより補間されたUV。
// 戻り値: 表示する不透明なRGBA色。
float4 main(DepthViewPSInput input): SV_TARGET
{
  // UVを、Textureの画素の位置へ変換して、深度を1画素読む。範囲外に出ないよう、UVを0〜1へ収める。
  uint width;
  uint height;
  depthTexture.GetDimensions(width,height);
  const int2 pixel = int2(saturate(input.uv) * float2(width - 1,height - 1));
  const float depth = depthTexture.Load(int3(pixel,0));

  // 何も描かれていない画素（深度がクリア値の1.0）は、青で表示する。
  if(depth >= 1.0f)
  {
    return float4(0.0f,0.15f,0.35f,1.0f);
  }

  // 透視投影の深度を、光からの距離へ戻し、遠方距離で割って0〜1にする。中間の差を見やすくするため、平方根で明るさを持ち上げる。
  const float linearDistance = nearPlane * farPlane / (farPlane - depth * (farPlane - nearPlane));
  const float brightness = sqrt(saturate(linearDistance / farPlane));
  return float4(brightness,brightness,brightness,1.0f);
}