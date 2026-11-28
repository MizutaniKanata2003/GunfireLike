#pragma once

// 影付きの静的モデル1つ分（STATIC_MESH_DATA）の、頂点Buffer・Index Bufferと、任意の拡散色の画像を所有し、描画する。
// Shader・定数Buffer・Samplerは、ShadowLitPipelineを借りて使う。Bind済みのPipelineで、深度パスにも本描画にも、同じDrawで描ける。
// World行列・色・自発光は、Drawのたびに引数で受け取る。同じモデルを、違う位置へ複数回描くことができる。
// 描画先・Render Pass・Viewportは、呼出側が設定する。

//========= 外部ライブラリ インクルード=========
#include <d3d11.h> // Buffer・SRV・ContextのCOM型を使用する。

//========= Framework インクルード=========
#include "Framework/3D/H/ShadowLitPipeline.h"
#include "Framework/3D/H/StaticMeshData.h"
#include "Framework/Etc/H/MathTypes.h"

// 静的モデル1つ分のGPU Resourceを所有して描くクラス。
class ShadowModelRenderer final
{
public:
  //========= ライフサイクル関数=========
  // 旧ResourceをUninitした後、メッシュから、頂点Bufferと、Index Bufferを生成する。
  // device: 生成に使うDeviceの借用ポインター。nullptrなら生成せずfalse。参照は保持しない。
  // mesh: 変換するメッシュ。頂点・Indexが空でなく、Indexの数が3の倍数で、全てのIndexが頂点の範囲内であること。呼出中だけ有効であればよい（Bufferへ複製する）。
  // 戻り値: 全生成に成功すればtrue。検査・生成の失敗は、ログへ記録し、部分Resourceを解放してfalse。旧状態へは復帰しない。
  [[nodiscard]] bool Initialize(ID3D11Device* device,const STATIC_MESH_DATA& mesh);
  // メンバーの所有参照を解放する。未初期化・解放済みでも呼出可能。ContextのBind解除・GPU完了待機は行わない。
  void Uninit();

  //========= 設定関数=========
  // 拡散色の画像のSRVを設定する。nullptrなら、画像なしになる。参照カウントを共有し、同じ画像を複数のモデルで使える。
  // textureView: 設定するSRV。呼出後に引数への参照は保持しない。
  void SetTexture(const ComPtr<ID3D11ShaderResourceView>& textureView) { m_textureView = textureView; }

  //========= 描画関数=========
  // Objectの定数を転送し、頂点Buffer・Index Buffer・画像を設定して描く。PipelineのBegin系で、Shader・定数Bufferを設定済みであること。
  // 未初期化、またはPipelineが未初期化なら、何もしない。
  // context: 描画に使う即時Context。
  // pipeline: Objectの定数を転送するPipeline。借用し、保持しない。
  // params: World行列・色・UV倍率・画像の使用・自発光。画像を使うかは、params.useTextureで決める（SRVがない場合は、nullptrが設定される）。
  void Draw(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,const SHADOW_DRAW_PARAMS& params) const;

  //========= Getter関数=========
  // 描画に必要なBufferが揃っているかを返す。
  [[nodiscard]] bool IsValid() const { return m_vertexBuffer && m_indexBuffer && m_indexCount > 0; }

private:
  //========= Buffer関連=========
  // 静的な頂点（STATIC_MESH_VERTEX）を格納するBufferの所有参照。生成後に内容を変えない。
  ComPtr<ID3D11Buffer> m_vertexBuffer{};
  // 三角形のIndexを格納するBufferの所有参照。unsigned intの要素幅。
  ComPtr<ID3D11Buffer> m_indexBuffer{};
  // Indexの総数。3の倍数。DrawIndexedの引数に使う。
  UINT m_indexCount{};

  //========= 画像関連=========
  // 拡散色の画像のSRV。なければ空。ShadowModelRenderer以外でも共有してよい。
  ComPtr<ID3D11ShaderResourceView> m_textureView{};
};