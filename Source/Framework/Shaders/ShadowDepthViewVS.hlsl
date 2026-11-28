// 深度表示用の全画面三角形のVertex Shader。頂点Bufferを使わず、頂点番号（SV_VertexID）だけから、Viewport全体を覆う1つの三角形と、UVを作る。
// 3頂点で、Viewportの外まで広がる大きな三角形を描き、範囲外をClipすることで、Viewport全体を塗る。Viewportを小さく設定すれば、画面の隅への表示になる。
// 入力を持たないため、Input Layoutは不要（nullptrを設定する）。

//========= Vertex Shader出力=========
// Pixel Shaderへ渡す、Clip座標とUV。
struct DepthViewVSOutput
{
  // Clip空間の同次座標。
  float4 position: SV_POSITION;
  // Viewport内の0〜1のUV。左上が(0,0)、下へ向かうほどVが大きい。
  float2 uv: TEXCOORD0;
};

//========= Vertex Shaderエントリーポイント=========
// 頂点番号0・1・2から、UV (0,0)・(2,0)・(0,2) を作り、Clip座標へ変換する。
// vertexId: 頂点番号。0〜2。
// 戻り値: Clip座標と、UV。
DepthViewVSOutput main(uint vertexId: SV_VertexID)
{
  DepthViewVSOutput output;

  // 頂点番号のbitから、UVの0または2を作る。(0,0)、(2,0)、(0,2)の順。
  const float2 uv = float2((vertexId << 1) & 2,vertexId & 2);

  // UVを、Clip座標へ変換する。Xは-1〜3、Yは上下を反転して1〜-3。Viewport内は、UVが0〜1になる。
  output.position = float4(uv * float2(2.0f,-2.0f) + float2(-1.0f,1.0f),0.0f,1.0f);
  output.uv = uv;
  return output;
}