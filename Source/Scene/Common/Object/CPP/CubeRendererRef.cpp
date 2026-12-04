#include "../H/CubeRendererRef.h"

// Cube用Rendererの借用の取得を実装する。

//========= Scene インクルード=========
#include "Scene/Common/Object/H/ModelRegistry.h"

//========= 取得・手放し関数=========
// ModelRegistryからCube用Rendererを借用する。
bool CubeRendererRef::Acquire(ModelRegistry& registry)
{
  // 共有のCube Rendererを借用する。Registryが未初期化ならnullptrが返り、保持も空になる。
  m_renderer = registry.GetCubeRenderer();
  // 借用できたかを返す。nullptrなら借用できなかったため、失敗とする。
  return m_renderer != nullptr;
}
