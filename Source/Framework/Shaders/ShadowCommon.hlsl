// 影付きの描画に共通する、光の定数バッファ・シャドウマップ・比較Samplerの宣言と、Spot光の減衰・影の判定の関数を定義する。
// CPU側のSHADOW_SCENE_CONSTANTS（ShadowConstants.h）と、フィールド順・型・バイト幅を合わせる。slot番号は、ShadowPass.hのSHADOW_PASSの定数と同じ。
// Pixel Shaderから、include後に、CalcSpotAttenuation・GetDirectionToLight・CalcShadowFactorを呼んで使う。

#ifndef SHADOW_COMMON_HLSLI
#define SHADOW_COMMON_HLSLI

//========= Slot規約=========
// b6: 影付きの光の定数バッファ（SHADOW_SCENE_CONSTANTS）。b3はSkinned用のLight、b5はボーン用のため、b6を使う。
// t4〜t7: 光0〜3のシャドウマップ。t0（拡散色の画像）と衝突しない。
// s4: シャドウマップの比較Sampler。s0（画像用）と衝突しない。

//========= 光の定数=========
// 影付きのSpot光1灯の設定。CPU側のSHADOW_LIGHT_CONSTANTS（128バイト）に対応する。
struct ShadowLightData
{
  // ワールド座標を、光から見たClip座標へ変換する、View*Projection行列。CPU側で転置して転送される。
  matrix lightViewProjectionMatrix;
  // 光のワールド座標。
  float3 position;
  // 光が届く最大距離。0以下なら、距離による減衰を行わない。
  float range;
  // 光が進む向きの単位ベクトル。
  float3 direction;
  // 円錐の内側の角度のcosine。この値以上では、減衰なしで最大の明るさ。
  float innerConeCos;
  // 光のRGB色。
  float3 color;
  // 光の強さの倍率。
  float intensity;
  // 円錐の外側の角度のcosine。この値未満には、光が届かない。
  float outerConeCos;
  // 影の判定で、画素の深度から引くバイアス。シャドウマップの深度の単位（0〜1）。
  float depthBias;
  // シャドウマップの1画素の大きさ。UV単位。PCFで周囲を読む間隔に使う。
  float shadowTexelSize;
  // この光で影を落とすか。0なら影なし、1なら影あり。
  uint isShadowEnabled;
};

// CPU側のSHADOW_SCENE_CONSTANTS（528バイト）に対応する。光の配列は、4灯分で固定。
cbuffer ShadowSceneConstants : register( b6 )
{
  // 光の設定。添字は、シャドウマップの番号（t4 + 添字）と対応する。
  ShadowLightData lights[4];
  // 影の中も含めた、全体に加える環境光のRGB色。
  float3 ambientColor;
  // lightsのうち、有効な光の数。0〜4。
  uint lightCount;
};

//========= シャドウマップと比較Sampler=========
// 光0のシャドウマップ。R32_FLOATの深度。ShadowPassが、深度パスの後に、Pixel Shaderのt4へ設定する。
Texture2D<float> shadowMap0 : register( t4 );
// 光1のシャドウマップ。t5。
Texture2D<float> shadowMap1 : register( t5 );
// 光2のシャドウマップ。t6。
Texture2D<float> shadowMap2 : register( t6 );
// 光3のシャドウマップ。t7。
Texture2D<float> shadowMap3 : register( t7 );
// シャドウマップの比較Sampler。LESS_EQUAL比較。画素の深度が保存された深度以下なら1（光が当たる）、より遠ければ0（影）を返す。範囲外は1。
SamplerComparisonState shadowSampler : register( s4 );

//========= Spotの減衰=========
// 光から画素への距離と、円錐の内外の角度から、Spot光の届き具合（0〜1）を返す。影は含まない。
// light: 対象の光。
// worldPosition: 画素のワールド座標。
// 戻り値: 0なら光が届かない。1なら、円錐の内側で、距離による減衰もない。
float CalcSpotAttenuation( ShadowLightData light, float3 worldPosition )
{
  // 光から画素へのベクトルと距離を求める。距離が0に近い場合の0除算を避けるため、下限を設ける。
  const float3 toPixel = worldPosition - light.position;
  const float distanceToPixel = max( length( toPixel ), 0.0001f );

  // 光の向きと、画素の方向のなす角のcosineを求め、外側から内側へ向かって、0から1へ滑らかに変化させる。内外が同じ値でも、0除算にならないよう下限を設ける。
  const float cosAngle = dot( toPixel / distanceToPixel, normalize( light.direction ) );
  const float coneFactor = smoothstep( 0.0f, 1.0f, saturate( ( cosAngle - light.outerConeCos ) / max( light.innerConeCos - light.outerConeCos, 0.0001f ) ) );

  // 射程が正なら、距離が射程へ近づくほど、2乗で暗くする。射程が0以下なら、距離による減衰はない。
  float rangeFactor = 1.0f;
  if ( light.range > 0.0f )
  {
    const float rangeRatio = saturate( 1.0f - distanceToPixel / light.range );
    rangeFactor = rangeRatio * rangeRatio;
  }
  return coneFactor * rangeFactor;
}

// 画素から光へ向かう、単位ベクトルを返す。拡散光の計算（法線との内積）に使う。
// light: 対象の光。
// worldPosition: 画素のワールド座標。
float3 GetDirectionToLight( ShadowLightData light, float3 worldPosition )
{
  // 光の位置から画素へのベクトルの逆。画素と光が同じ位置の場合の0除算を避けるため、長さに下限を設ける。
  const float3 toLight = light.position - worldPosition;
  return toLight / max( length( toLight ), 0.0001f );
}

//========= 影の判定=========
// シャドウマップ1枚から、3x3の範囲を比較して、光が当たる割合（0〜1）を返す。各サンプルが、ハードウェアの2x2補間を含むため、縁が滑らかになる。
// shadowMap: 読むシャドウマップ。
// uv: シャドウマップ上のUV座標。0〜1の範囲内であること。
// depth: 比較する、画素の深度（バイアス適用済み）。
// texelSize: シャドウマップの1画素の大きさ。UV単位。
float SamplePcf( Texture2D<float> shadowMap, float2 uv, float depth, float texelSize )
{
  // 中心とその周囲の9点を、画素の大きさの間隔で読み、比較結果を足す。
  float lit = 0.0f;
  [unroll]
  for ( int offsetY = -1; offsetY <= 1; ++offsetY )
  {
    [unroll]
    for ( int offsetX = -1; offsetX <= 1; ++offsetX )
    {
      lit += shadowMap.SampleCmpLevelZero( shadowSampler, uv + float2( offsetX, offsetY ) * texelSize, depth );
    }
  }

  // 9点の平均。全て光が当たれば1、全て影なら0。
  return lit / 9.0f;
}

// 指定した光について、画素に光が当たる割合（0〜1）を返す。1は影なし、0は完全な影。
// 戻り値は、1箇所の変数へ集めて、最後に1回だけ返す（途中のreturnが、未初期化の警告X4000の原因になるため）。
// lightIndex: 光の番号（0〜3）。Texture slotの選択に使うため、呼出側でループを展開して、定数として渡すこと。
// worldPosition: 画素のワールド座標。
float CalcShadowFactor( int lightIndex, float3 worldPosition )
{
  // 既定は、影なし（1）。影を落とさない光、光の後ろ、シャドウマップの範囲外、光の遠方クリップより奥の画素は、影を判定できないため、このまま返す。
  const ShadowLightData light = lights[lightIndex];
  float shadowFactor = 1.0f;

  // 影を落とす光だけ、光から見たClip座標へ変換する。同次座標をwで割り、NDCにする。UVは、Xを0〜1へ、Yを上下反転して0〜1へ変換する。深度は、バイアスを引いて、影の縞を抑える。
  if ( light.isShadowEnabled != 0 )
  {
    const float4 lightClip = mul( float4( worldPosition, 1.0f ), light.lightViewProjectionMatrix );
    const float3 ndc = lightClip.xyz / lightClip.w;
    const float2 shadowUv = float2( ndc.x * 0.5f + 0.5f, -ndc.y * 0.5f + 0.5f );
    const float depth = ndc.z - light.depthBias;
    const bool isInsideMap = lightClip.w > 0.0f && shadowUv.x >= 0.0f && shadowUv.x <= 1.0f && shadowUv.y >= 0.0f && shadowUv.y <= 1.0f && depth <= 1.0f;

    // シャドウマップの範囲内なら、光の番号に対応するシャドウマップを選び、3x3のPCFで、光が当たる割合を求める。
    if ( isInsideMap )
    {
      if ( lightIndex == 0 )
      {
        shadowFactor = SamplePcf( shadowMap0, shadowUv, depth, light.shadowTexelSize );
      }
      else if ( lightIndex == 1 )
      {
        shadowFactor = SamplePcf( shadowMap1, shadowUv, depth, light.shadowTexelSize );
      }
      else if ( lightIndex == 2 )
      {
        shadowFactor = SamplePcf( shadowMap2, shadowUv, depth, light.shadowTexelSize );
      }
      else
      {
        shadowFactor = SamplePcf( shadowMap3, shadowUv, depth, light.shadowTexelSize );
      }
    }
  }
  return shadowFactor;
}

#endif
