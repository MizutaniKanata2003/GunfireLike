// 影付きの静的モデル用のPixel Shader。拡散色に、環境光と、最大4灯のSpot光（Lambert・円錐と距離の減衰・影）を掛け、自発光を加えて、不透明な色を返す。
// 影は、ShadowCommon.hlslのCalcShadowFactorで、光ごとのシャドウマップ（t4〜t7）を、3x3のPCFで読んで求める。
// 光に背を向けた面は、Lambertで0になる。影の中は、環境光だけが残る。暗い部屋の表現のため、環境光は小さな値にする。
// 法線の画像・鏡面反射は、まだ扱わない。

//========= 共通Shaderインクルード=========
#include "ShaderCommon.hlsl"
#include "ShadowCommon.hlsl"

//========= Material（自発光）定数バッファ=========
// 光る面（モニターの画面など）の自発光を指定する。CPU側のSHADOW_MATERIAL_CONSTANTS（16バイト）に対応する。b7は、影付きの光（b6）の次の割当。
cbuffer ShadowMaterialConstants : register( b7 )
{
  // 自発光のRGB色。光や影の影響を受けずに、そのまま加える色。
  float3 emissiveColor;
  // 自発光の強さの倍率。0なら、自発光なし。
  float emissiveStrength;
};

//========= 切り抜きの設定=========
// 画像のAlphaが、この値より低い画素は、描かずに捨てる。透明な部分を描かないための値。SkinnedPSと同じ値を使う。
static const float alphaCutoff = 0.5f;

//========= Texture・Sampler=========
// Rendererがt0へ設定する、拡散色の2D Texture。
Texture2D diffuseTexture : register( t0 );
// Rendererがs0へ設定する、Texture参照用のSampler。
SamplerState textureSampler : register( s0 );

//========= Pixel Shader入力=========
// ShadowLitVSの出力と対応する。
struct ShadowLitPSInput
{
  // ラスタライズ後の画面座標。
  float4 position : SV_POSITION;
  // ObjectのRGBA色。
  float4 color : COLOR0;
  // タイリング倍率が反映されたUV。
  float2 uv : TEXCOORD0;
  // ワールド空間の法線。
  float3 worldNormal : TEXCOORD1;
  // ワールド空間の位置。
  float3 worldPosition : TEXCOORD2;
};

//========= Pixel Shaderエントリーポイント=========
// 拡散色に、環境光と4灯の光を掛け、自発光を加えた色を返す。
// input: ラスタライズにより補間された色・UV・法線・位置。
// 戻り値: Render Targetへ出力する、不透明なRGBA色。
float4 main( ShadowLitPSInput input ) : SV_TARGET
{
  // 画像を使う場合は、画像のRGBにObject色を掛ける。Alphaが低い画素は、描かずに捨てる。
  float3 albedo = input.color.rgb;
  if ( useTexture >= 0.5f )
  {
    const float4 textureColor = diffuseTexture.Sample( textureSampler, input.uv );
    clip( textureColor.a - alphaCutoff );
    albedo *= textureColor.rgb;
  }

  // 補間で長さが変わる法線を、正規化し直す。環境光は、影の中にも加える全体の明るさ。
  const float3 normal = normalize( input.worldNormal );
  float3 lighting = ambientColor;

  // 有効な光の数だけ、Spot光の寄与を足す。ループは展開し、光の番号を定数にして、シャドウマップの選択を確定させる。
  [unroll]
  for ( int lightIndex = 0; lightIndex < 4; ++lightIndex )
  {
    // 有効な光の数を超える番号は、使わない。
    if ( lightIndex >= (int)lightCount )
    {
      continue;
    }

    // Lambert: 画素から光へ向かうベクトルと法線の内積。光に背を向けた面（負の値）は0にする。
    const ShadowLightData light = lights[lightIndex];
    const float lambert = saturate( dot( normal, GetDirectionToLight( light, input.worldPosition ) ) );

    // 円錐と距離による減衰と、影（光が当たる割合）を掛け、光の色と強さを掛けて、足す。影の中では、影の係数が0になり、この光の寄与は0になる。
    const float attenuation = CalcSpotAttenuation( light, input.worldPosition );
    const float shadowFactor = CalcShadowFactor( lightIndex, input.worldPosition );
    lighting += light.color * light.intensity * lambert * attenuation * shadowFactor;
  }

  // 拡散色に、光の合計を掛け、自発光は、光や影の影響を受けずに、そのまま加える。
  const float3 emissive = emissiveColor * emissiveStrength;
  return float4( saturate( albedo * lighting + emissive ), 1.0f );
}