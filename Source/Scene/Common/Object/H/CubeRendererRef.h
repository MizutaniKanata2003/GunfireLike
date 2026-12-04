#pragma once

// ModelRegistryが所有するCube用のBasicMeshRendererを、借用して保持する小さな部品。
// 取得（null検査を含む）・参照・手放しだけを担当し、Rendererの生成・解放・描画は担当しない。
// 借用の元のModelRegistryがUninitされると、保持する参照は無効になる。呼出側は、先にReleaseを呼ぶこと。

//========= 前方宣言=========
class BasicMeshRenderer;
class ModelRegistry;

// Cube用の共有Rendererへの借用ポインターを保持する。所有はしない。
class CubeRendererRef final
{
public:
  //========= 取得・手放し関数=========
  // ModelRegistryからCube用Rendererを借用する。借用できなかった場合は、保持を空にする。
  // registry: 借用元。Initialize済みであること。
  // 戻り値: 借用できたらtrue。Registryが未初期化ならfalse。
  [[nodiscard]] bool Acquire(ModelRegistry& registry);
  // 借用を手放す。未取得でも、繰り返しても呼出可能。
  void Release()
  {
    m_renderer = nullptr;
  }

  //========= 参照関数=========
  // 借用しているRendererを返す。所有権は移さない。
  // 戻り値: 借用中ならRendererへのポインター。未取得または手放した後はnullptr。
  [[nodiscard]] BasicMeshRenderer* Get() const
  {
    return m_renderer;
  }

private:
  //========= 借用状態=========
  // 借用しているCube用Renderer。非所有で、ModelRegistryが所有する。未取得はnullptr。
  BasicMeshRenderer* m_renderer{};
};
