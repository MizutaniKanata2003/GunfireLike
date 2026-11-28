#include "../H/ShadowModelRenderer.h"

// 影付きの静的モデルの、頂点Buffer・Index Bufferの生成・解放と、描画を実装する。

//========= C++標準ライブラリ インクルード=========
#include <algorithm> // std::all_ofで、全てのIndexが頂点の範囲内かを確認する。
#include <cstddef> // std::size_tで、頂点とIndexの数を扱う。

//========= Framework インクルード=========
#include "Framework/DirectX/H/MeshBuffers.h"
#include "Framework/Etc/H/Logger.h"

// メッシュの検査に使う関数をまとめる。
namespace
{
  // メッシュを、Bufferへ変換できる形か確認する。
  // mesh: 検査するメッシュ。
  // 戻り値: 頂点・Indexが空でなく、Indexの数が3の倍数で、全てのIndexが頂点の範囲内なら、true。
  bool IsMeshValid(const STATIC_MESH_DATA& mesh)
  {
    // 頂点またはIndexが空、またはIndexの数が3の倍数でなければ、三角形のリストにならない。
    if(mesh.vertices.empty() || mesh.indices.empty() || mesh.indices.size() % 3 != 0)return false;

    // 全てのIndexが、頂点の数より小さいことを確認する。範囲外のIndexは、描画時に不正な読込になる。
    const std::size_t vertex_count = mesh.vertices.size();
    return std::all_of(mesh.indices.begin(),mesh.indices.end(),[vertex_count](unsigned int index){ return index < vertex_count; });
  }
}

//========= ライフサイクル関数=========
// メッシュから、頂点BufferとIndex Bufferを生成する。
bool ShadowModelRenderer::Initialize(ID3D11Device* device,const STATIC_MESH_DATA& mesh)
{
  // 旧所有参照を先に解放する。以後の失敗でも、旧状態へは復帰しない。
  Uninit();

  // Deviceがない場合は、生成できない。
  if(device == nullptr)return false;

  // メッシュが、Bufferへ変換できない形なら、ログへ記録して失敗とする。
  if(!IsMeshValid(mesh)){
    Logger::Write(e_LogLevel::e_ERROR,e_LogCategory::e_GRAPHICS,L"ShadowModelRendererの初期化に失敗しました。メッシュの頂点またはIndexが不正です。");
    return false;
  }

  // 頂点BufferとIndex Bufferの指定。生成後に内容を変えないため、IMMUTABLEにする。
  const MESH_BUFFER_SOURCE vertex_source{mesh.vertices.data(),sizeof(STATIC_MESH_VERTEX) * mesh.vertices.size(),D3D11_USAGE_IMMUTABLE,
    D3D11_BIND_VERTEX_BUFFER,L"ID3D11Device::CreateBuffer(ShadowVertexBuffer)"};
  const MESH_BUFFER_SOURCE index_source{mesh.indices.data(),sizeof(unsigned int) * mesh.indices.size(),D3D11_USAGE_IMMUTABLE,
    D3D11_BIND_INDEX_BUFFER,L"ID3D11Device::CreateBuffer(ShadowIndexBuffer)"};

  // 頂点→Indexの順に生成し、最初の失敗で、部分Resourceを解放して失敗を返す。失敗のログは、MeshBuffersが記録する。
  if(!MeshBuffers::Create(device,vertex_source,m_vertexBuffer) || !MeshBuffers::Create(device,index_source,m_indexBuffer)){
    Uninit();
    return false;
  }

  // 全生成後にだけ、Indexの総数を確定する。
  m_indexCount = static_cast<UINT>(mesh.indices.size());
  return true;
}

// 所有参照を解放する。
void ShadowModelRenderer::Uninit()
{
  m_textureView.Reset();
  m_indexBuffer.Reset();
  m_vertexBuffer.Reset();
  m_indexCount = 0;
}

//========= 描画関数=========
// Objectの定数を転送し、Bufferと画像を設定して描く。
void ShadowModelRenderer::Draw(ID3D11DeviceContext& context,const ShadowLitPipeline& pipeline,const SHADOW_DRAW_PARAMS& params) const
{
  // 描画に必要なBufferがない、またはPipelineが未初期化なら、何も描かない。
  if(!IsValid() || !pipeline.IsValid())return;

  // このObjectの定数（World・色・UV倍率・自発光）を転送する。Bindは、PipelineのBegin系で済んでいる。
  pipeline.UpdateObject(context,params);

  // 頂点Bufferのstrideと、設定用の配列をまとめる。
  const UINT vertex_stride = sizeof(STATIC_MESH_VERTEX);
  const UINT vertex_offset{};
  ID3D11Buffer* vertex_buffers[]{m_vertexBuffer.Get()};
  ID3D11ShaderResourceView* texture_views[]{m_textureView.Get()};

  // Slot0の頂点1本と、32bit Indexを接続し、画像のSRVを設定する。画像がなければ、nullptrを設定し、直前のSRVを残さない。
  context.IASetVertexBuffers(0,1,vertex_buffers,&vertex_stride,&vertex_offset);
  context.IASetIndexBuffer(m_indexBuffer.Get(),DXGI_FORMAT_R32_UINT,0);
  context.PSSetShaderResources(0,1,texture_views);

  // 全てのIndexを、三角形のリストとして描く。
  context.DrawIndexed(m_indexCount,0,0);
}